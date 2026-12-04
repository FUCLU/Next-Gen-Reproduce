"""
binary_llm_mutator.py: Exploratory Binary-Level LLM Metamorphism (Paper Section 4.4 & 5.3).
Pipeline:
  1. Disassemble compiled ELF binary at function level via objdump (Intel syntax).
  2. Prompt LLM (local Ollama or Commercial API) to propose semantic-preserving
     in-place x86-64 assembly substitutions.
  3. Reassemble instructions via Keystone (with rasm2 fallback) enforcing size <= old_size.
  4. Apply each patch with NOP padding and immediate functional-test verification + rollback.
  5. Log full patch audit trail (applied, size-rejected, assemble-failed, test-rolled-back).
"""
import os
import re
import sys
import json
import time
import shutil
import subprocess
import requests
from datetime import datetime

from src.stage2_validator.tester import test_binary

SKIP_FUNCS = {
    "_init", "_fini", "_start", "deregister_tm_clones", "register_tm_clones",
    "__do_global_dtors_aux", "frame_dummy", "__libc_csu_init", "__libc_csu_fini",
}

UNSAFE_ASM_PATTERNS = ("endbr64", "endbr32", "@plt", "<", ">")


def _get_section_offsets(binary_path: str) -> list:
    """Parse ELF section VMA -> file offset mappings via objdump -h."""
    res = subprocess.run(["objdump", "-h", binary_path], capture_output=True, text=True, timeout=15)
    sections = []
    if res.returncode != 0:
        return sections
    pat = re.compile(
        r"^\s*\d+\s+(\S+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+([0-9a-fA-F]+)"
    )
    for line in res.stdout.splitlines():
        m = pat.match(line)
        if m:
            name, size_h, vma_h, _, foff_h = m.groups()
            sections.append({
                "name": name,
                "size": int(size_h, 16),
                "vma": int(vma_h, 16),
                "file_off": int(foff_h, 16),
            })
    return sections


def vma_to_file_offset(sections: list, vaddr: int) -> int:
    """Translate virtual address to raw file offset using ELF section table."""
    for s in sections:
        if s["vma"] <= vaddr < s["vma"] + s["size"]:
            return s["file_off"] + (vaddr - s["vma"])
    return -1


def disassemble_functions(binary_path: str) -> dict:
    """Disassemble ELF binary via objdump -d -M intel and extract user functions & instructions."""
    res = subprocess.run(["objdump", "-d", "-M", "intel", binary_path], capture_output=True, text=True, timeout=30)
    if res.returncode != 0:
        raise RuntimeError(f"objdump failed on {binary_path}: {res.stderr.strip()}")

    func_hdr = re.compile(r"^([0-9a-fA-F]+)\s+<([^>]+)>:\s*$")
    insn_re = re.compile(r"^\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2}\s)+)\s*(.*)$")

    functions = {}
    cur = None
    for line in res.stdout.splitlines():
        mh = func_hdr.match(line)
        if mh:
            addr_hex, fname = mh.groups()
            if fname in SKIP_FUNCS or "@plt" in fname or fname.startswith("."):
                cur = None
                continue
            cur = {
                "name": fname,
                "start_vma": int(addr_hex, 16),
                "instructions": [],
            }
            functions[fname] = cur
            continue

        if cur is None:
            continue

        mi = insn_re.match(line)
        if mi:
            addr_h, raw_hex, asm_str = mi.groups()
            raw_bytes = bytes.fromhex(raw_hex.strip())
            # Strip trailing '# 0x...' objdump comment for clean assembly display
            asm_clean = asm_str.split("#")[0].strip()
            if not asm_clean:
                continue
            cur["instructions"].append({
                "addr": int(addr_h, 16),
                "addr_hex": f"0x{addr_h.lower()}",
                "size": len(raw_bytes),
                "raw_hex": raw_bytes.hex(),
                "asm": asm_clean,
            })

    # Keep only non-trivial functions with >= 3 instructions
    return {k: v for k, v in functions.items() if len(v["instructions"]) >= 3}


def _find_keystone_python() -> str:
    """Check if keystone is importable in current python or sibling CodeGenome venv."""
    try:
        import keystone  # noqa: F401
        return sys.executable
    except ImportError:
        pass
    project_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
    cg_py = os.path.join(project_root, "CodeGenome", "venv", "bin", "python")
    if os.path.exists(cg_py):
        try:
            r = subprocess.run([cg_py, "-c", "import keystone"], capture_output=True, text=True, timeout=10)
            if r.returncode == 0:
                return cg_py
        except Exception:
            pass
    return ""


def assemble_x86_64(asm_text: str, addr: int, ks_python: str = None) -> bytes:
    """Assemble a single x86-64 Intel instruction using Keystone (direct/venv) or rasm2 fallback."""
    cleaned = asm_text.strip()
    if not cleaned or any(p in cleaned.lower() for p in UNSAFE_ASM_PATTERNS):
        raise ValueError("Unsupported or symbolic instruction pattern")

    if ks_python == sys.executable:
        from keystone import Ks, KS_ARCH_X86, KS_MODE_64
        ks = Ks(KS_ARCH_X86, KS_MODE_64)
        enc, _ = ks.asm(cleaned, addr)
        return bytes(enc)

    if ks_python:
        code = (
            "import sys; from keystone import Ks, KS_ARCH_X86, KS_MODE_64; "
            f"ks = Ks(KS_ARCH_X86, KS_MODE_64); enc, _ = ks.asm({cleaned!r}, {addr}); "
            "print(bytes(enc).hex())"
        )
        r = subprocess.run([ks_python, "-c", code], capture_output=True, text=True, timeout=10)
        if r.returncode == 0 and r.stdout.strip():
            return bytes.fromhex(r.stdout.strip())
        raise ValueError(r.stderr.strip() or "Keystone assembly failed")

    rasm2 = shutil.which("rasm2")
    if rasm2:
        r = subprocess.run(
            [rasm2, "-a", "x86", "-b", "64", "-o", hex(addr), cleaned],
            capture_output=True,
            text=True,
            timeout=10,
        )
        hex_out = r.stdout.strip()
        if r.returncode == 0 and hex_out and not hex_out.startswith("Cannot"):
            return bytes.fromhex(hex_out)
        raise ValueError(r.stderr.strip() or hex_out or "rasm2 failed")

    raise RuntimeError("Neither keystone-engine nor rasm2 is available")


def _build_asm_prompt(func_name: str, insns: list) -> str:
    listing = "\n".join(f"{i['addr_hex']} ({i['size']}B): {i['asm']}" for i in insns)
    return (
        f"You are analyzing x86-64 Intel assembly for function `{func_name}`.\n"
        "Propose safe, semantic-preserving metamorphic instruction substitutions conforming to schema `nextgen.binary_patch.v1`.\n"
        "Strict Rules:\n"
        "1. Size limit: replacement MUST assemble to <= the original byte size shown in parentheses.\n"
        "2. Do NOT alter call/jump targets, stack frame balance (`rsp`/`rbp`), or instructions referencing `[rip+...]` / `endbr64`.\n"
        "3. Preserve CPU flags (`ZF/CF/SF/OF`) whenever a subsequent conditional jump (`j*`), `cmov*`, or `set*` may read them "
        "(e.g., `mov reg, 0` -> `xor reg, reg` modifies flags; `add reg, 1` -> `inc reg` does NOT set `CF`).\n"
        "4. Good safe examples: `mov reg, 0` <-> `xor reg, reg` (when flags dead), `test reg, reg` <-> `or reg, reg`, "
        "`add reg, 1` <-> `inc reg` / `sub reg, -1`, `sub reg, 1` <-> `dec reg`, equivalent register/zeroing ops.\n"
        "5. Output ONLY a valid JSON array matching schema `nextgen.binary_patch.v1` (no markdown prose):\n"
        '[{"addr": "0x...", "new": "xor eax, eax", "reason": "...", "preserves_flags": true}]\n\n'
        f"Assembly:\n{listing}\n\nJSON:"
    )


def _call_llm_raw(prompt: str, cfg: dict, base_url: str = "http://localhost:11434") -> str:
    """Query either Ollama or Commercial API based on config.json."""
    engine = cfg.get("engine", "kaggle_gpu")
    model = cfg.get("model", "qwen2.5-coder:7b")
    temperature = 0.4

    if engine == "commercial_api":
        provider = cfg.get("api_provider", "openrouter").lower()
        api_key = cfg.get("api_key", "")
        if not api_key:
            raise ValueError(f"Missing api_key for {provider}")
        if provider == "openrouter":
            r = requests.post(
                "https://openrouter.ai/api/v1/chat/completions",
                headers={"Authorization": f"Bearer {api_key}", "Content-Type": "application/json"},
                json={"model": model, "messages": [{"role": "user", "content": prompt}], "temperature": temperature},
                timeout=120,
            )
            r.raise_for_status()
            return r.json()["choices"][0]["message"]["content"]
        if provider == "openai":
            r = requests.post(
                "https://api.openai.com/v1/chat/completions",
                headers={"Authorization": f"Bearer {api_key}", "Content-Type": "application/json"},
                json={"model": model, "messages": [{"role": "user", "content": prompt}], "temperature": temperature},
                timeout=120,
            )
            r.raise_for_status()
            return r.json()["choices"][0]["message"]["content"]
        if provider == "anthropic":
            r = requests.post(
                "https://api.anthropic.com/v1/messages",
                headers={"x-api-key": api_key, "anthropic-version": "2023-06-01", "content-type": "application/json"},
                json={"model": model, "max_tokens": 2048, "temperature": temperature, "messages": [{"role": "user", "content": prompt}]},
                timeout=120,
            )
            r.raise_for_status()
            return r.json()["content"][0]["text"]
        if provider == "gemini":
            r = requests.post(
                f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent?key={api_key}",
                headers={"Content-Type": "application/json"},
                json={"contents": [{"parts": [{"text": prompt}]}], "generationConfig": {"temperature": temperature}},
                timeout=120,
            )
            r.raise_for_status()
            return r.json()["candidates"][0]["content"]["parts"][0]["text"]
        raise ValueError(f"Unsupported provider: {provider}")

    # Default: Ollama (local WSL/Windows)
    r = requests.post(
        f"{base_url}/api/generate",
        json={"model": model, "prompt": prompt, "stream": False, "options": {"temperature": temperature, "num_predict": 2048}},
        timeout=180,
    )
    r.raise_for_status()
    return r.json().get("response", "")


def _parse_patch_json(raw_text: str) -> list:
    text = raw_text or ""
    for close_tag in ("</think>", "</thinking>", "</reasoning>"):
        idx = text.lower().rfind(close_tag)
        if idx != -1:
            text = text[idx + len(close_tag):].strip()
            break
    m = re.search(r"\[.*\]", text, re.DOTALL)
    if not m:
        return []
    try:
        items = json.loads(m.group(0))
        return [x for x in items if isinstance(x, dict) and "addr" in x and "new" in x]
    except Exception:
        return []


def mutate_binary_with_llm(
    original_binary: str,
    out_binary: str,
    tests_dir: str,
    cfg: dict,
    max_functions: int = 8,
    ollama_url: str = "http://localhost:11434",
) -> dict:
    """
    Perform function-level assembly mutation on an ELF binary with per-patch
    functional verification and rollback.
    """
    t0 = time.time()
    src_name = os.path.basename(original_binary).split("__")[0]
    test_json = os.path.join(tests_dir, f"{src_name}.json")
    sections = _get_section_offsets(original_binary)
    funcs = disassemble_functions(original_binary)
    ks_python = _find_keystone_python()

    # Build lookup by address
    insn_by_addr = {}
    for finfo in funcs.values():
        for insn in finfo["instructions"]:
            insn_by_addr[insn["addr"]] = insn

    shutil.copy2(original_binary, out_binary)
    try:
        os.chmod(out_binary, 0o755)
    except Exception:
        pass

    stats = {
        "binary": os.path.basename(out_binary),
        "source": src_name,
        "model": cfg.get("model", "unknown"),
        "functions_scanned": 0,
        "patches_proposed": 0,
        "patches_applied": 0,
        "rejected_asm_or_unsafe": 0,
        "rejected_size": 0,
        "rolled_back_semantic_fail": 0,
        "patch_events": [],
    }

    target_funcs = list(funcs.items())[:max_functions]
    with open(out_binary, "r+b") as bf:
        for fname, finfo in target_funcs:
            stats["functions_scanned"] += 1
            prompt = _build_asm_prompt(fname, finfo["instructions"])
            raw_resp = _call_llm_raw(prompt, cfg, base_url=ollama_url)
            proposals = _parse_patch_json(raw_resp)
            stats["patches_proposed"] += len(proposals)

            for p in proposals:
                try:
                    addr = int(str(p["addr"]).strip(), 16)
                except Exception:
                    stats["rejected_asm_or_unsafe"] += 1
                    continue

                orig_insn = insn_by_addr.get(addr)
                if not orig_insn:
                    stats["rejected_asm_or_unsafe"] += 1
                    continue

                new_asm = str(p["new"]).strip()
                if "rip" in orig_insn["asm"].lower() or orig_insn["asm"].lower().startswith(("j", "call", "ret", "endbr")):
                    stats["rejected_asm_or_unsafe"] += 1
                    continue

                try:
                    new_bytes = assemble_x86_64(new_asm, addr, ks_python=ks_python)
                except Exception as e:
                    stats["rejected_asm_or_unsafe"] += 1
                    stats["patch_events"].append({"addr": hex(addr), "old": orig_insn["asm"], "new": new_asm, "outcome": f"asm_error:{e}"})
                    continue

                old_size = orig_insn["size"]
                if len(new_bytes) > old_size:
                    stats["rejected_size"] += 1
                    stats["patch_events"].append({"addr": hex(addr), "old": orig_insn["asm"], "new": new_asm, "outcome": "rejected_size"})
                    continue

                foff = vma_to_file_offset(sections, addr)
                if foff < 0:
                    stats["rejected_asm_or_unsafe"] += 1
                    continue

                bf.seek(foff)
                orig_bytes = bf.read(old_size)
                padded = new_bytes + (b"\x90" * (old_size - len(new_bytes)))
                bf.seek(foff)
                bf.write(padded)
                bf.flush()
                os.fsync(bf.fileno())

                t_res = test_binary(out_binary, test_json, original_binary)
                if t_res.get("status") == "pass":
                    stats["patches_applied"] += 1
                    stats["patch_events"].append({"addr": hex(addr), "old": orig_insn["asm"], "new": new_asm, "outcome": "applied"})
                else:
                    bf.seek(foff)
                    bf.write(orig_bytes)
                    bf.flush()
                    os.fsync(bf.fileno())
                    stats["rolled_back_semantic_fail"] += 1
                    stats["patch_events"].append({"addr": hex(addr), "old": orig_insn["asm"], "new": new_asm, "outcome": f"rollback:{t_res.get('status')}"})

    stats["duration_seconds"] = round(time.time() - t0, 2)
    stats["success"] = stats["patches_applied"] > 0
    return stats


def _load_existing_patch_stats(results_dir: str) -> dict:
    """Load existing binary_llm_patches.jsonl keyed by binary name for incremental resume."""
    existing = {}
    log_path = os.path.join(results_dir, "binary_llm_patches.jsonl")
    if not os.path.exists(log_path):
        return existing
    try:
        with open(log_path, "r", encoding="utf-8") as f:
            for line in f:
                if not line.strip():
                    continue
                rec = json.loads(line)
                b_name = rec.get("binary")
                if b_name:
                    existing[b_name] = rec
    except Exception:
        pass
    return existing


def _write_patch_logs(stats_by_binary: dict, results_dir: str, date_res_dir: str):
    """Persist binary_llm_patches.jsonl incrementally so interrupted runs preserve progress."""
    rows = list(stats_by_binary.values())
    for td in [results_dir, date_res_dir]:
        os.makedirs(td, exist_ok=True)
        log_path = os.path.join(td, "binary_llm_patches.jsonl")
        try:
            with open(log_path, "w", encoding="utf-8") as f:
                for st in rows:
                    f.write(json.dumps(st) + "\n")
        except Exception:
            pass


def run_binary_llm_campaign(
    binaries_dir: str,
    tests_dir: str,
    results_dir: str,
    cfg: dict,
    targets: list = None,
    variants_per_target: int = 1,
    ollama_url: str = "http://localhost:11434",
    date_str: str = None,
    resume_existing: bool = True,
    on_item=None,
) -> list:
    """Run Exploratory Binary-Level LLM mutation across target ORIGINAL binaries with incremental checkpointing."""
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    date_bin_dir = os.path.join(binaries_dir, date_str)
    date_res_dir = os.path.join(results_dir, date_str)
    os.makedirs(date_res_dir, exist_ok=True)

    safe_model = cfg.get("model", "qwen2.5-coder:7b").replace(":", "-").replace("/", "_")
    targets = targets or ["calcolatrice", "crypto_aes", "rest_api"]
    existing_map = _load_existing_patch_stats(results_dir) if resume_existing else {}
    merged_map = dict(existing_map)
    all_stats = []

    planned = []
    for tgt in targets:
        stem = tgt[:-2] if tgt.endswith(".c") else tgt
        orig_bin = os.path.join(binaries_dir, f"{stem}__ORIGINAL")
        if not os.path.exists(orig_bin):
            print(f"[BinaryLLM] Missing ORIGINAL binary for {stem}. Compile/build baselines first.")
            continue
        tree_dir = os.path.join(date_bin_dir, "binary_llm", safe_model, stem)
        os.makedirs(tree_dir, exist_ok=True)
        for v_idx in range(1, variants_per_target + 1):
            planned.append((stem, orig_bin, tree_dir, v_idx))

    total_items = len(planned)
    for idx, (stem, orig_bin, tree_dir, v_idx) in enumerate(planned, 1):
        b_name = f"{stem}__binllm__{safe_model}__v{v_idx}"
        out_bin = os.path.join(binaries_dir, b_name)

        prev = existing_map.get(b_name)
        if (
            resume_existing
            and prev
            and not prev.get("error")
            and (not prev.get("success") or os.path.exists(out_bin))
        ):
            all_stats.append(prev)
            if on_item:
                on_item(idx, total_items, prev, skipped=True)
            continue

        try:
            st = mutate_binary_with_llm(orig_bin, out_bin, tests_dir, cfg, ollama_url=ollama_url)
            if st["patches_applied"] > 0 and os.path.exists(out_bin):
                shutil.copy2(out_bin, os.path.join(tree_dir, b_name))
            else:
                # Keep failed zero-patch binary out of binaries/ unless applied
                if os.path.exists(out_bin):
                    os.remove(out_bin)
        except Exception as e:
            if os.path.exists(out_bin):
                os.remove(out_bin)
            st = {
                "binary": b_name,
                "source": stem,
                "model": cfg.get("model", ""),
                "success": False,
                "error": str(e),
                "patches_proposed": 0,
                "patches_applied": 0,
            }

        all_stats.append(st)
        merged_map[b_name] = st
        _write_patch_logs(merged_map, results_dir, date_res_dir)
        if on_item:
            on_item(idx, total_items, st, skipped=False)

    return all_stats
