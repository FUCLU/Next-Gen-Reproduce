"""
metrics_r2.py: Radare2 static binary analysis engine.
Computes the 8 structural metrics (m1 to m8) in two modes:
  1. Paper Mode: Replicates author's original extraction logic (for direct paper comparison).
  2. Fixed Mode: Correct, bug-fixed extraction using precise instruction types & proper CC.
Also computes binary file size, SHA-256 fingerprint, r2 magnification ratio, and deltas vs ORIGINAL.
"""
import os
import csv
import json
import hashlib
import r2pipe

# Paper's substring sets (has substring match bugs like "or" in "mov dword")
CATS_PAPER = {
    "cf": {"jmp", "je", "jne", "jz", "jnz", "call", "ret"},
    "mov": {"mov", "lea", "push", "pop"},
    "alu": {"add", "sub", "mul", "div", "inc", "dec", "and", "or", "xor", "shl", "shr", "cmp", "test"},
    "mem": {"mov", "lea", "push", "pop", "["}
}

# Fixed opcode type sets (matching radare2 official opcode type taxonomy)
T_CF = {"jmp", "cjmp", "ujmp", "call", "ucall", "ret", "rjmp", "icall", "ircall"}
T_MOV = {"mov", "lea", "push", "upush", "rpush", "pop", "load", "store", "xchg", "cmov"}
T_ALU = {"add", "sub", "mul", "div", "mod", "and", "or", "xor", "shl", "shr", "sar", "not", "neg", "cmp", "acmp", "abs"}

SKIP_EXTS = (".csv", ".json", ".jsonl", ".gitkeep", ".yar", ".log", ".md", ".txt", ".png")


def _file_sha256(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def _parse_binary_identity(b_name: str, meta: dict) -> dict:
    """Infer type, model, focus, seed, and prompt_profile from metadata or standardized binary naming."""
    if "__ORIGINAL" in b_name:
        return {"type": "ORIGINAL", "model": "gcc-O2 (ORIGINAL)", "focus": "baseline", "seed": "-", "prompt_profile": "-"}

    parts = b_name.split("__")
    if len(parts) >= 3 and parts[1] == "compiler":
        tag = parts[2]
        return {"type": "COMPILER_FLAG", "model": f"gcc-{tag}", "focus": tag, "seed": "deterministic", "prompt_profile": "-"}
    if len(parts) >= 3 and parts[1] == "metame":
        tag = parts[2]
        return {"type": "METAME", "model": "MetaMe", "focus": "binary_asm", "seed": tag, "prompt_profile": "-"}
    if len(parts) >= 4 and parts[1] == "binllm":
        return {"type": "BINARY_LLM", "model": parts[2], "focus": "binary_asm", "seed": parts[3], "prompt_profile": "asm_patch_v1"}

    b_stem = b_name[:-4] if b_name.endswith(".exe") else b_name
    m_info = meta.get(b_name) or meta.get(b_stem, {})
    model = m_info.get("model", parts[1] if len(parts) >= 2 else "")
    focus = m_info.get("focus", "")
    seed = m_info.get("seed", "")
    if not focus and len(parts) >= 3 and parts[2].startswith("f"):
        focus = parts[2][1:]
    if not seed and len(parts) >= 4 and parts[3].startswith("s"):
        seed = parts[3][1:]
    prompt_profile = m_info.get("prompt_profile") or ("cot_strict" if b_stem.endswith("__cot") else "codegenome")
    vtype = m_info.get("type", "LLM")
    return {"type": vtype, "model": model, "focus": str(focus), "seed": str(seed), "prompt_profile": str(prompt_profile)}


def extract_metrics(binary_path: str) -> tuple:
    """Extract both (paper_vec, fixed_vec) for a compiled binary."""
    try:
        r2 = r2pipe.open(binary_path, flags=["-2"])
        r2.cmd("e bin.relocs.apply=true; e bin.cache=true; aaa")
    except Exception as e:
        print(f"[Metrics] Error opening {binary_path} with r2: {e}")
        zero_vec = [0.0] * 8
        return zero_vec, zero_vec

    # Filter out external library imports from function list
    raw_fns = r2.cmdj("aflj") or []
    fns = [f for f in raw_fns if not f["name"].startswith(("sym.imp.", "loc.imp."))]

    # 1. Author's Paper Logic (replicated)
    P = dict(n=0, cf=0, mov=0, alu=0, mem=0, cc=0)
    for f in fns:
        bb = r2.cmdj(f"afbj @ {f['offset']}") or []
        P["cc"] += max(sum(1 for b in bb if b.get("jump", -1) != -1) - len(bb) + 2, 0)
        disasm_list = r2.cmdj(f"pdj @ {f['offset']}") or []
        for item in disasm_list:
            if "opcode" in item:
                P["n"] += 1
                op_str = item["opcode"].lower()
                for cat, token_set in CATS_PAPER.items():
                    if any(tok in op_str for tok in token_set):
                        P[cat] += 1

    # 2. Fixed Scientific Logic (bounded by function boundaries, exact types)
    F = dict(n=0, cf=0, mov=0, alu=0, mem=0, cc=sum(f.get("cc", 0) for f in fns))
    for f in fns:
        fn_pdf = r2.cmdj(f"pdfj @ {f['offset']}") or {}
        for op in fn_pdf.get("ops", []):
            op_type = op.get("type", "")
            F["n"] += 1
            F["cf"] += int(op_type in T_CF)
            F["mov"] += int(op_type in T_MOV)
            F["alu"] += int(op_type in T_ALU)
            F["mem"] += int("[" in op.get("disasm", ""))

    imports_count = len(r2.cmdj("iij") or [])
    r2.quit()

    # Vector builder: [m1: size, m2: cf%, m3: mov%, m4: alu%, m5: mem%, m6: fns, m7: cc, m8: imports]
    build_vec = lambda d: [
        float(d["n"]),
        round(100.0 * d["cf"] / max(d["n"], 1), 3),
        round(100.0 * d["mov"] / max(d["n"], 1), 3),
        round(100.0 * d["alu"] / max(d["n"], 1), 3),
        round(100.0 * d["mem"] / max(d["n"], 1), 3),
        float(len(fns)),
        float(d["cc"]),
        float(imports_count)
    ]

    return build_vec(P), build_vec(F)


def analyze_all_binaries(binaries_dir: str, results_dir: str, metadata_path: str = None, date_str: str = None) -> list:
    """Analyze all compiled binaries in binaries/ recursively and export metrics.csv to root and date folder."""
    import glob
    from datetime import datetime
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    date_res_dir = os.path.join(results_dir, date_str)
    os.makedirs(results_dir, exist_ok=True)
    os.makedirs(date_res_dir, exist_ok=True)
    rows = []

    # Read LLM and traditional metadata if present
    meta = {}
    meta_candidates = [metadata_path, os.path.join(results_dir, "traditional_metadata.jsonl")]
    for mp in meta_candidates:
        if mp and os.path.exists(mp):
            with open(mp, "r", encoding="utf-8") as f:
                for line in f:
                    if line.strip():
                        item = json.loads(line)
                        key = item.get("binary") or (os.path.basename(item.get("file", ""))[:-2])
                        if key:
                            meta[key] = item

    seen = set()
    bin_targets = []
    all_bin_files = glob.glob(os.path.join(binaries_dir, "**", "*"), recursive=True)
    all_bin_files.sort(key=lambda p: (0 if os.path.dirname(os.path.abspath(p)) == os.path.abspath(binaries_dir) else 1, -os.path.getmtime(p) if os.path.isfile(p) else 0, p))
    for f in all_bin_files:
        if not os.path.isfile(f) or f.endswith(SKIP_EXTS):
            continue
        b = os.path.basename(f)
        if b.startswith(".") or b in seen:
            continue
        seen.add(b)
        bin_targets.append((b, f))

    from src.stage2_validator.tester import filter_binaries_by_phase2
    bin_targets, excluded = filter_binaries_by_phase2(bin_targets, results_dir)
    if excluded:
        print(f"[Filter] Phase 2 excluded {len(excluded)} failed binaries from Stage 3 metrics: {excluded}")

    for b, bin_path in bin_targets:
        p_vec, f_vec = extract_metrics(bin_path)
        ident = _parse_binary_identity(b, meta)
        source_name = b.split("__")[0]
        fsize = os.path.getsize(bin_path)
        sha16 = _file_sha256(bin_path)[:16]
        mag = round(p_vec[0] / max(f_vec[0], 1.0), 2)

        row = {
            "binary": b,
            "source": source_name,
            "type": ident["type"],
            "model": ident["model"],
            "prompt_profile": ident.get("prompt_profile", "-"),
            "focus": ident["focus"],
            "seed": ident["seed"],
            "file_size_bytes": fsize,
            "sha256_16": sha16,
            "r2_m1_magnification": mag,
            # 8 metrics (paper logic)
            **{f"paper_m{i+1}": p_vec[i] for i in range(8)},
            # 8 metrics (fixed logic)
            **{f"fixed_m{i+1}": f_vec[i] for i in range(8)},
        }
        rows.append(row)

    # Enrich rows with deltas relative to each source's ORIGINAL
    originals = {r["source"]: r for r in rows if r["type"] == "ORIGINAL"}
    for r in rows:
        base = originals.get(r["source"])
        if base:
            b_m1 = max(base["fixed_m1"], 1.0)
            r["delta_fixed_m1_pct"] = round(100.0 * (r["fixed_m1"] - base["fixed_m1"]) / b_m1, 2)
            r["delta_fixed_m6"] = int(r["fixed_m6"] - base["fixed_m6"])
            r["delta_fixed_m7"] = int(r["fixed_m7"] - base["fixed_m7"])
            r["hash_changed_vs_base"] = (r["sha256_16"] != base["sha256_16"])
        else:
            r["delta_fixed_m1_pct"] = 0.0
            r["delta_fixed_m6"] = 0
            r["delta_fixed_m7"] = 0
            r["hash_changed_vs_base"] = False

    for target_dir in [results_dir, date_res_dir]:
        out_csv = os.path.join(target_dir, "metrics.csv")
        if rows:
            try:
                with open(out_csv, "w", newline="", encoding="utf-8") as f:
                    writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
                    writer.writeheader()
                    writer.writerows(rows)
            except Exception:
                pass

    print(f"[Analyzer] Measured 8 metrics (Paper + Fixed) on {len(rows)} binaries -> {results_dir}/metrics.csv & {date_res_dir}/")
    return rows
