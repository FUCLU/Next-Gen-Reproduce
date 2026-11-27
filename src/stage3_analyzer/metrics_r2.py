"""
metrics_r2.py: Radare2 static binary analysis engine.
Computes the 8 structural metrics (m1 to m8) in two modes:
  1. Paper Mode: Replicates author's original extraction logic (for direct paper comparison).
  2. Fixed Mode: Correct, bug-fixed extraction using precise instruction types & proper CC.
"""
import os
import csv
import json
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
        # Author only counted basic blocks with jump edge != -1
        P["cc"] += max(sum(1 for b in bb if b.get("jump", -1) != -1) - len(bb) + 2, 0)
        # Author disassembled per-function window without size limit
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


def analyze_all_binaries(binaries_dir: str, results_dir: str, metadata_path: str = None) -> list:
    """Analyze all compiled binaries in binaries/ and export metrics.csv."""
    os.makedirs(results_dir, exist_ok=True)
    rows = []

    # Read generation metadata if exists
    meta = {}
    if metadata_path and os.path.exists(metadata_path):
        with open(metadata_path, "r", encoding="utf-8") as f:
            for line in f:
                if line.strip():
                    item = json.loads(line)
                    meta[item.get("file", "")[:-2]] = item

    bin_files = sorted([f for f in os.listdir(binaries_dir) if not f.endswith(".csv") and not f.endswith(".json")])
    for b in bin_files:
        bin_path = os.path.join(binaries_dir, b)
        if not os.path.isfile(bin_path):
            continue

        p_vec, f_vec = extract_metrics(bin_path)
        m_info = meta.get(b, {})
        source_name = b.split("__")[0]

        row = {
            "binary": b,
            "source": source_name,
            "type": "ORIGINAL" if "__ORIGINAL" in b else "VARIANT",
            "model": m_info.get("model", "ORIGINAL" if "__ORIGINAL" in b else ""),
            "focus": m_info.get("focus", ""),
            "seed": m_info.get("seed", ""),
            # 8 metrics (paper logic)
            **{f"paper_m{i+1}": p_vec[i] for i in range(8)},
            # 8 metrics (fixed logic)
            **{f"fixed_m{i+1}": f_vec[i] for i in range(8)}
        }
        rows.append(row)

    out_csv = os.path.join(results_dir, "metrics.csv")
    if rows:
        with open(out_csv, "w", newline="", encoding="utf-8") as f:
            writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
            writer.writeheader()
            writer.writerows(rows)
        print(f"[Analyzer] Measured 8 metrics on {len(rows)} binaries -> {out_csv}")

    return rows
