"""
yara_eval.py: Dynamic per-benchmark signature rule generator & offline YARA evaluator.

Generates per-source YARA rules dynamically from each compiled `*__ORIGINAL` binary:
  1. String/Import Rules (`Str_Strict` = ALL, `Str_OR` = ANY):
     Extracts non-boilerplate `.rodata` strings and non-libc `.dynstr` API imports.
  2. Machine-Code Byte/Opcode Rules (`Byte_Strict` = ALL, `Byte_OR` = ANY):
     Extracts instruction byte windows from the largest user functions in `.text` (`.symtab`).
  3. Mandatory Self-Check Gate:
     Every generated rule is verified to detect its own `*__ORIGINAL` binary before scoring variants.

Features native Python fallback scanning if the system `yara` CLI is not installed.
"""
import os
import re
import csv
import struct
import subprocess

SKIP_EXTS = (".csv", ".json", ".jsonl", ".yar", ".gitkeep", ".log", ".md", ".txt", ".png")

LIBC_COMMON = {
    "printf", "fprintf", "sprintf", "snprintf", "vsnprintf", "scanf", "sscanf", "fscanf",
    "fgets", "fputs", "puts", "putchar", "getchar", "getc", "putc",
    "malloc", "calloc", "realloc", "free", "memcpy", "memset", "memmove", "memcmp",
    "strlen", "strcpy", "strncpy", "strcat", "strncat", "strcmp", "strncmp", "strstr", "strchr", "strrchr",
    "atoi", "atol", "atof", "strtol", "strtoul", "strtod",
    "fopen", "fclose", "fread", "fwrite", "fseek", "ftell", "fflush", "perror", "exit", "abort",
    "pow", "sqrt", "opendir", "readdir", "closedir", "stdin", "stdout", "stderr", "OPENSSL_3.0.0",
}

NOISE_PREFIXES = ("__", "libc", "GLIBC", "_ITM", "_fini", "_init", "lib", "GCC:", "/lib", ".gnu", "crt")


def _safe_rule_ident(name: str) -> str:
    cleaned = re.sub(r"[^A-Za-z0-9_]", "_", name)
    return f"r_{cleaned}" if cleaned and cleaned[0].isdigit() else (cleaned or "r_unknown")


def _yara_escape(text: str) -> str:
    return text.replace("\\", "\\\\").replace('"', '\\"')


def _parse_elf64_sections(data: bytes) -> dict:
    """Parse ELF64 section headers into {name: (sh_type, sh_flags, sh_addr, sh_offset, sh_size)}."""
    if len(data) < 64 or data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
        return {}
    try:
        e_shoff = struct.unpack_from("<Q", data, 40)[0]
        e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 58)
        if e_shoff == 0 or e_shnum == 0 or e_shstrndx >= e_shnum:
            return {}
        raw_secs = []
        for i in range(e_shnum):
            off = e_shoff + i * e_shentsize
            if off + 64 > len(data):
                return {}
            raw_secs.append(struct.unpack_from("<IIQQQQIIQQ", data, off))
        shstr_off, shstr_size = raw_secs[e_shstrndx][4], raw_secs[e_shstrndx][5]
        shstr = data[shstr_off : shstr_off + shstr_size]
        sections = {}
        for sec in raw_secs:
            nm_off = sec[0]
            end = shstr.find(b"\x00", nm_off)
            nm = shstr[nm_off:end].decode("ascii", "ignore") if end != -1 else ""
            sections[nm] = (sec[1], sec[2], sec[3], sec[4], sec[5])
        return sections
    except Exception:
        return {}


def _is_informative_string(s: str, min_len: int = 5) -> bool:
    if len(s) < min_len:
        return False
    if not all(32 <= ord(c) <= 126 for c in s):
        return False
    if s.startswith(NOISE_PREFIXES):
        return False
    if re.fullmatch(r"[%\d.\s\-/+:=*,()\[\]]+", s):
        return False
    return True


def _extract_original_signatures(orig_path: str) -> dict:
    """Extract clean String/Import tokens and `.text` function byte windows from an ORIGINAL binary."""
    with open(orig_path, "rb") as f:
        data = f.read()

    secs = _parse_elf64_sections(data)
    ro_tokens = []
    dyn_tokens = []
    byte_chunks = []

    if ".rodata" in secs:
        _, _, _, off, sz = secs[".rodata"]
        ro_raw = data[off : off + sz]
        for chunk in ro_raw.split(b"\x00"):
            s = chunk.decode("ascii", "ignore").rstrip("\r\n")
            if _is_informative_string(s, min_len=6) and s.encode("ascii") in data:
                if s not in ro_tokens:
                    ro_tokens.append(s)

    if ".dynstr" in secs:
        _, _, _, off, sz = secs[".dynstr"]
        dyn_raw = data[off : off + sz]
        for chunk in dyn_raw.split(b"\x00"):
            s = chunk.decode("ascii", "ignore")
            if _is_informative_string(s, min_len=5) and s not in LIBC_COMMON and s.encode("ascii") in data:
                if s not in dyn_tokens and s not in ro_tokens:
                    dyn_tokens.append(s)

    if not ro_tokens and not dyn_tokens:
        # Generic fallback for non-ELF or stripped binaries without .rodata
        for m in re.findall(rb"[\x20-\x7e]{6,}", data):
            s = m.decode("ascii", "ignore").rstrip("\r\n")
            if _is_informative_string(s, min_len=6) and s not in ro_tokens:
                ro_tokens.append(s)
                if len(ro_tokens) >= 6:
                    break

    # Prioritize domain imports (up to 2) + representative .rodata strings (total up to 5)
    combined_tokens = []
    combined_tokens.extend(dyn_tokens[:2])
    for t in ro_tokens:
        if t not in combined_tokens:
            combined_tokens.append(t)
        if len(combined_tokens) >= 5:
            break
    if len(combined_tokens) < 5:
        for t in dyn_tokens[2:]:
            if t not in combined_tokens:
                combined_tokens.append(t)
            if len(combined_tokens) >= 5:
                break

    if ".symtab" in secs and ".strtab" in secs and ".text" in secs:
        _, _, text_vaddr, text_off, text_sz = secs[".text"]
        _, _, _, sym_off, sym_sz = secs[".symtab"]
        _, _, _, str_off, str_sz = secs[".strtab"]
        sym = data[sym_off : sym_off + sym_sz]
        strtab = data[str_off : str_off + str_sz]
        funcs = []
        for i in range(0, len(sym) - (len(sym) % 24), 24):
            st_name, st_info, _, _, st_value, st_size = struct.unpack_from("<IBBHQQ", sym, i)
            if (st_info & 0xF) == 2 and st_size >= 24 and text_vaddr <= st_value < text_vaddr + text_sz:
                end = strtab.find(b"\x00", st_name)
                fn = strtab[st_name:end].decode("ascii", "ignore") if end != -1 else ""
                if fn and not fn.startswith(("_", "deregister", "register", "frame_dummy")) and ".cold" not in fn:
                    foff = text_off + (st_value - text_vaddr)
                    funcs.append((st_size, fn, foff))
        funcs.sort(reverse=True)
        for fsize, fn, foff in funcs[:4]:
            skip = 8 if fsize >= 40 else 4
            wlen = min(16, fsize - skip)
            if wlen >= 12 and foff + skip + wlen <= len(data):
                chunk = data[foff + skip : foff + skip + wlen]
                # Reject trivial NOP/zero padding
                if len(set(chunk)) >= 4 and chunk in data:
                    byte_chunks.append((fn, chunk))

    return {
        "strict_strings": combined_tokens[:3],
        "or_strings": combined_tokens[:5],
        "byte_chunks": byte_chunks,
        "orig_bytes": data,
    }


def build_dynamic_rules(bin_targets: list) -> tuple:
    """
    Build dynamic per-source YARA rules from `*__ORIGINAL` binaries and self-check each rule.
    Returns (rules_def_list, yar_file_text, self_check_summary).
    """
    originals = {}
    for b_name, bin_path in bin_targets:
        if "__ORIGINAL" in b_name:
            src = b_name.split("__")[0]
            originals[src] = (b_name, bin_path)

    rules_def = []
    yar_blocks = [
        "// Auto-generated Dynamic Per-Benchmark YARA Rules (Self-Checked against ORIGINAL)",
        "// String/Import rules test static string survival; Byte rules test machine-code structural survival.\n",
    ]
    self_check = {"total_sources": len(originals), "passed_sources": 0, "failed_rules": []}

    for src in sorted(originals.keys()):
        _, orig_path = originals[src]
        sigs = _extract_original_signatures(orig_path)
        orig_data = sigs["orig_bytes"]
        src_id = _safe_rule_ident(src)

        str_strict = [s for s in sigs["strict_strings"] if s.encode("ascii") in orig_data]
        str_or = [s for s in sigs["or_strings"] if s.encode("ascii") in orig_data]
        b_chunks = [(fn, c) for fn, c in sigs["byte_chunks"] if c in orig_data]

        candidate_specs = []
        if str_strict:
            candidate_specs.append({
                "name": f"Auto_{src_id}_Str_Strict",
                "source": src,
                "mode": "STRICT",
                "kind": "ascii",
                "patterns": [s.encode("ascii") for s in str_strict],
                "raw_strings": str_strict,
                "logic": "ALL",
                "desc": f"Dynamic string/import Strict (AND) signature for {src}",
            })
        if str_or:
            candidate_specs.append({
                "name": f"Auto_{src_id}_Str_OR",
                "source": src,
                "mode": "OR_CRITIQUE",
                "kind": "ascii",
                "patterns": [s.encode("ascii") for s in str_or],
                "raw_strings": str_or,
                "logic": "ANY",
                "desc": f"Dynamic string/import OR signature for {src}",
            })
        if b_chunks:
            candidate_specs.append({
                "name": f"Auto_{src_id}_Byte_Strict",
                "source": src,
                "mode": "BYTE_STRICT",
                "kind": "bytes",
                "patterns": [c for _, c in b_chunks],
                "func_names": [fn for fn, _ in b_chunks],
                "logic": "ALL",
                "desc": f"Dynamic .text opcode/byte Strict (AND) signature for {src}",
            })
            candidate_specs.append({
                "name": f"Auto_{src_id}_Byte_OR",
                "source": src,
                "mode": "BYTE_OR",
                "kind": "bytes",
                "patterns": [c for _, c in b_chunks],
                "func_names": [fn for fn, _ in b_chunks],
                "logic": "ANY",
                "desc": f"Dynamic .text opcode/byte OR signature for {src}",
            })

        src_ok = True
        for spec in candidate_specs:
            hits = sum(1 for pat in spec["patterns"] if pat in orig_data)
            matched_orig = (hits == len(spec["patterns"])) if spec["logic"] == "ALL" else (hits >= 1)
            if not matched_orig:
                src_ok = False
                self_check["failed_rules"].append(spec["name"])
                continue

            rules_def.append(spec)
            cond = "all of them" if spec["logic"] == "ALL" else "1 of them"
            lines = [
                f'rule {spec["name"]} {{',
                "    meta:",
                f'        description = "{_yara_escape(spec["desc"])}"',
                f'        source = "{_yara_escape(src)}"',
                f'        mode = "{spec["mode"]}"',
                "    strings:",
            ]
            if spec["kind"] == "ascii":
                for idx, s in enumerate(spec["raw_strings"], 1):
                    lines.append(f'        $s{idx} = "{_yara_escape(s)}" ascii')
            else:
                for idx, (fn, chunk) in enumerate(zip(spec["func_names"], spec["patterns"]), 1):
                    hex_str = " ".join(f"{b:02X}" for b in chunk)
                    lines.append(f"        $b{idx} = {{ {hex_str} }} // {fn}")
            lines.extend([
                "    condition:",
                f"        {cond}",
                "}",
                "",
            ])
            yar_blocks.append("\n".join(lines))

        if src_ok and candidate_specs:
            self_check["passed_sources"] += 1

    return rules_def, "\n".join(yar_blocks), self_check


def scan_native(binary_path: str, rules_def: list) -> tuple:
    """Native Python byte/string scanner matching the generated dynamic YARA rules."""
    matched_rules = []
    matched_patterns = 0
    try:
        with open(binary_path, "rb") as f:
            data = f.read()
        for r in rules_def:
            hits = sum(1 for pat in r["patterns"] if pat in data)
            if (r["logic"] == "ALL" and hits == len(r["patterns"])) or (r["logic"] == "ANY" and hits >= 1):
                matched_rules.append(r["name"])
                matched_patterns += hits
    except Exception:
        pass
    return matched_rules, matched_patterns


def evaluate_yara(binaries_dir: str, results_dir: str, date_str: str = None, date_res_dir: str = None) -> list:
    """Generate dynamic per-ORIGINAL YARA rules, archive them, and score all Phase-2 retained binaries."""
    import glob
    from datetime import datetime

    date_str = date_str or datetime.now().strftime("%Y-%m-%d_%H%M%S")
    date_res_dir = date_res_dir or os.path.join(results_dir, date_str)
    os.makedirs(results_dir, exist_ok=True)
    os.makedirs(date_res_dir, exist_ok=True)

    seen = set()
    bin_targets = []
    all_bin_files = glob.glob(os.path.join(binaries_dir, "**", "*"), recursive=True)
    all_bin_files.sort(
        key=lambda p: (
            0 if os.path.dirname(os.path.abspath(p)) == os.path.abspath(binaries_dir) else 1,
            -os.path.getmtime(p) if os.path.isfile(p) else 0,
            p,
        )
    )
    for f in all_bin_files:
        if not os.path.isfile(f) or f.endswith(SKIP_EXTS):
            continue
        b = os.path.basename(f)
        if b.startswith(".") or b in seen:
            continue
        seen.add(b)
        bin_targets.append((b, f))

    from src.stage2_validator.tester import filter_binaries_by_phase2
    bin_targets, _ = filter_binaries_by_phase2(bin_targets, results_dir)

    rules_def, yar_text, self_check = build_dynamic_rules(bin_targets)
    rule_by_name = {r["name"]: r for r in rules_def}

    rule_file = os.path.join(results_dir, "benchmark_rules.yar")
    for target_dir in [results_dir, date_res_dir]:
        try:
            with open(os.path.join(target_dir, "benchmark_rules.yar"), "w", encoding="utf-8") as f:
                f.write(yar_text)
        except Exception:
            pass

    use_cli = bool(rules_def)
    records = []
    for b, bin_path in bin_targets:
        src = b.split("__")[0]
        matched_rules = []
        matched_cnt = 0

        if use_cli:
            try:
                res = subprocess.run(["yara", "-m", rule_file, bin_path], capture_output=True, text=True, timeout=10)
                if res.returncode == 0:
                    matched_rules = [line.split()[0] for line in res.stdout.splitlines() if line.strip()]
                    _, matched_cnt = scan_native(bin_path, rules_def)
                else:
                    use_cli = False
                    matched_rules, matched_cnt = scan_native(bin_path, rules_def)
            except Exception:
                use_cli = False
                matched_rules, matched_cnt = scan_native(bin_path, rules_def)
        else:
            matched_rules, matched_cnt = scan_native(bin_path, rules_def)

        # Restrict hit flags to rules belonging to the binary's own source benchmark
        src_hits = [rule_by_name[rn] for rn in matched_rules if rn in rule_by_name and rule_by_name[rn]["source"] == src]
        strict_hit = any(r["mode"] == "STRICT" for r in src_hits)
        or_hit = any(r["mode"] == "OR_CRITIQUE" for r in src_hits)
        byte_strict_hit = any(r["mode"] == "BYTE_STRICT" for r in src_hits)
        byte_or_hit = any(r["mode"] == "BYTE_OR" for r in src_hits)
        is_detected = len(src_hits) > 0

        records.append({
            "binary": b,
            "source": src,
            "detected": is_detected,
            "strict_detected": strict_hit,
            "or_critique_detected": or_hit,
            "byte_strict_detected": byte_strict_hit,
            "byte_or_detected": byte_or_hit,
            "matched_rules_count": len(src_hits),
            "matched_strings_count": matched_cnt,
            "matched_rules": ";".join(r["name"] for r in src_hits),
            "rule_mode": "DYNAMIC_PER_ORIGINAL",
        })

    fieldnames = [
        "binary", "source", "detected", "strict_detected", "or_critique_detected",
        "byte_strict_detected", "byte_or_detected", "matched_rules_count",
        "matched_strings_count", "matched_rules", "rule_mode",
    ]
    for target_dir in [results_dir, date_res_dir]:
        out_csv = os.path.join(target_dir, "yara_detection.csv")
        try:
            with open(out_csv, "w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=fieldnames)
                writer.writeheader()
                writer.writerows(records)
        except Exception:
            pass

    print(
        f"[YARA] Dynamic rules self-check: {self_check['passed_sources']}/{self_check['total_sources']} ORIGINAL benchmarks PASS | "
        f"Evaluated {len(records)} binaries (Str Strict/OR + Byte Strict/OR) -> {results_dir}/ & {date_res_dir}/"
    )
    return records
