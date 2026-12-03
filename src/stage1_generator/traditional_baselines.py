"""
traditional_baselines.py: Generates non-LLM traditional baselines for empirical comparison:
  1. Compiler Optimization Flag Baselines (-O0, -O1, -O3, -Os, -O2 -fno-inline)
  2. MetaMe Binary-Level Metamorphic Engine (when installed in Linux/WSL)
  3. Tigress Source-Level Obfuscator (optional, when installed)
"""
import os
import sys
import csv
import glob
import json
import time
import shutil
import tempfile
import subprocess
from datetime import datetime

from src.stage2_validator.compiler import LIB_FLAGS, compile_single

# Compiler flag presets (comparing against the standard -O2 baseline)
COMPILER_PRESETS = {
    "O0": ["-O0", "-std=c99", "-w"],
    "O1": ["-O1", "-std=c99", "-w"],
    "O3": ["-O3", "-std=c99", "-w"],
    "Os": ["-Os", "-std=c99", "-w"],
    "O2_noinline": ["-O2", "-fno-inline", "-std=c99", "-w"],
}


def _compile_with_flags(c_file: str, out_bin: str, base_flags: list, extra_libs: list) -> dict:
    """Compile a C source file with explicit GCC optimization flags."""
    cmd = ["gcc"] + base_flags + [c_file, "-o", out_bin] + (extra_libs or [])
    t0 = time.time()
    try:
        res = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
        return {
            "status": "ok" if res.returncode == 0 else "compile_error",
            "returncode": res.returncode,
            "duration_seconds": round(time.time() - t0, 3),
            "error_msg": res.stderr.strip() if res.returncode != 0 else "",
            "cmd": " ".join(cmd),
        }
    except Exception as e:
        return {
            "status": "exception",
            "returncode": -1,
            "duration_seconds": round(time.time() - t0, 3),
            "error_msg": str(e),
            "cmd": " ".join(cmd),
        }


def _find_metame_runner() -> list:
    """Locate a working MetaMe command (PATH, current python, or sibling CodeGenome venv)."""
    m_bin = shutil.which("metame")
    if m_bin:
        return [m_bin]

    candidates = [sys.executable]
    project_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
    cg_py = os.path.join(project_root, "CodeGenome", "venv", "bin", "python")
    if os.path.exists(cg_py):
        candidates.append(cg_py)

    for py_exe in candidates:
        try:
            res = subprocess.run([py_exe, "-c", "import metame"], capture_output=True, text=True, timeout=10)
            if res.returncode == 0:
                return [py_exe, "-c"]
        except Exception:
            continue
    return []


def is_metame_available() -> bool:
    """Check whether MetaMe CLI or Python package is available in the current environment."""
    return bool(_find_metame_runner())


def _run_metame(in_bin: str, out_bin: str) -> dict:
    """Invoke MetaMe on a compiled ELF binary."""
    t0 = time.time()
    runner = _find_metame_runner()
    if not runner:
        return {
            "status": "metame_not_found",
            "returncode": -1,
            "duration_seconds": 0.0,
            "error_msg": "MetaMe not installed",
        }
    if len(runner) == 1:
        cmd = [runner[0], "-i", in_bin, "-o", out_bin]
    else:
        cmd = [
            runner[0],
            "-c",
            f"import sys, metame; sys.argv = ['metame', '-i', {in_bin!r}, '-o', {out_bin!r}]; metame.main()",
        ]
    try:
        res = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
        ok = res.returncode == 0 and os.path.exists(out_bin) and os.path.getsize(out_bin) > 0
        if ok:
            try:
                os.chmod(out_bin, 0o755)
            except Exception:
                pass
        return {
            "status": "ok" if ok else "metame_error",
            "returncode": res.returncode,
            "duration_seconds": round(time.time() - t0, 3),
            "error_msg": (res.stderr.strip() or res.stdout.strip()) if not ok else "",
        }
    except Exception as e:
        return {
            "status": "exception",
            "returncode": -1,
            "duration_seconds": round(time.time() - t0, 3),
            "error_msg": str(e),
        }


def generate_traditional_baselines(
    source_dir: str,
    binaries_dir: str,
    results_dir: str,
    targets: list = None,
    enable_compiler_flags: bool = True,
    enable_metame: bool = True,
    metame_variants: int = 2,
    date_str: str = None,
) -> list:
    """
    Generate non-LLM traditional baselines:
      - Ensures <source>__ORIGINAL (-O2) exists in binaries/
      - Compiles Compiler Optimization Flag baselines (-O0, -O1, -O3, -Os, -O2 -fno-inline)
      - Runs MetaMe binary-level metamorphism (if installed) on -O2 -no-pie ELF targets
    Returns list of provenance records and writes baseline_status.csv + metadata.
    """
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    os.makedirs(binaries_dir, exist_ok=True)
    os.makedirs(results_dir, exist_ok=True)
    date_bin_dir = os.path.join(binaries_dir, date_str)
    date_res_dir = os.path.join(results_dir, date_str)
    os.makedirs(date_bin_dir, exist_ok=True)
    os.makedirs(date_res_dir, exist_ok=True)

    c_files = sorted(glob.glob(os.path.join(source_dir, "*.c")))
    if targets:
        target_set = {t if t.endswith(".c") else f"{t}.c" for t in targets}
        c_files = [f for f in c_files if os.path.basename(f) in target_set]

    records = []
    meta_entries = []
    metame_ready = enable_metame and is_metame_available()

    if enable_metame and not metame_ready:
        print("[Baseline] MetaMe not detected in environment (install via 'pip install metame' in WSL). Skipping MetaMe.")

    for src_path in c_files:
        src_name = os.path.basename(src_path)[:-2]
        extra_libs = LIB_FLAGS.get(src_name, [])

        # 0. Ensure standard -O2 ORIGINAL exists
        orig_bin = os.path.join(binaries_dir, f"{src_name}__ORIGINAL")
        orig_tree_dir = os.path.join(date_bin_dir, "baseline")
        os.makedirs(orig_tree_dir, exist_ok=True)
        orig_rec = compile_single(src_path, orig_bin, extra_libs)
        if orig_rec["status"] == "ok" and os.path.exists(orig_bin):
            shutil.copy2(orig_bin, os.path.join(orig_tree_dir, f"{src_name}__ORIGINAL"))
        records.append({
            "binary": f"{src_name}__ORIGINAL",
            "source": src_name,
            "method": "ORIGINAL",
            "variant_tag": "O2",
            "status": orig_rec["status"],
            "duration_seconds": 0.0,
            "error_msg": orig_rec.get("error_msg", ""),
        })

        # 1. Compiler Flag Baselines (non-LLM)
        if enable_compiler_flags:
            comp_tree_dir = os.path.join(date_bin_dir, "traditional", "compiler_flags", src_name)
            os.makedirs(comp_tree_dir, exist_ok=True)
            for tag, flags in COMPILER_PRESETS.items():
                bin_name = f"{src_name}__compiler__{tag}"
                out_bin = os.path.join(binaries_dir, bin_name)
                res = _compile_with_flags(src_path, out_bin, flags, extra_libs)
                if res["status"] == "ok" and os.path.exists(out_bin):
                    shutil.copy2(out_bin, os.path.join(comp_tree_dir, bin_name))
                records.append({
                    "binary": bin_name,
                    "source": src_name,
                    "method": "COMPILER_FLAG",
                    "variant_tag": tag,
                    "status": res["status"],
                    "duration_seconds": res["duration_seconds"],
                    "error_msg": res["error_msg"],
                })
                meta_entries.append({
                    "binary": bin_name,
                    "source": src_name,
                    "type": "COMPILER_FLAG",
                    "model": f"gcc-{tag}",
                    "focus": tag,
                    "seed": "deterministic",
                    "duration_seconds": res["duration_seconds"],
                })

        # 2. MetaMe Binary Metamorphic Engine Baseline (non-LLM, assembly/binary level)
        if metame_ready:
            metame_tree_dir = os.path.join(date_bin_dir, "traditional", "metame", src_name)
            os.makedirs(metame_tree_dir, exist_ok=True)
            # Run directly on ORIGINAL (-O2) first for an apples-to-apples comparison; fallback to -no-pie if needed
            with tempfile.TemporaryDirectory() as tmpdir:
                nopie_bin = os.path.join(tmpdir, f"{src_name}_nopie")
                for v_idx in range(1, metame_variants + 1):
                    bin_name = f"{src_name}__metame__v{v_idx}"
                    out_bin = os.path.join(binaries_dir, bin_name)
                    m_res = _run_metame(orig_bin, out_bin)
                    if m_res["status"] != "ok":
                        if not os.path.exists(nopie_bin):
                            _compile_with_flags(src_path, nopie_bin, ["-O2", "-no-pie", "-std=c99", "-w"], extra_libs)
                        if os.path.exists(nopie_bin):
                            m_res = _run_metame(nopie_bin, out_bin)
                    if m_res["status"] == "ok" and os.path.exists(out_bin):
                        shutil.copy2(out_bin, os.path.join(metame_tree_dir, bin_name))
                    records.append({
                        "binary": bin_name,
                        "source": src_name,
                        "method": "METAME",
                        "variant_tag": f"v{v_idx}",
                        "status": m_res["status"],
                        "duration_seconds": m_res["duration_seconds"],
                        "error_msg": m_res["error_msg"],
                    })
                    meta_entries.append({
                        "binary": bin_name,
                        "source": src_name,
                        "type": "METAME",
                        "model": "MetaMe",
                        "focus": "binary_asm",
                        "seed": f"v{v_idx}",
                        "duration_seconds": m_res["duration_seconds"],
                    })

    # Save traditional baseline metadata & CSV report in results/
    for target_dir in [results_dir, date_res_dir]:
        if meta_entries:
            meta_file = os.path.join(target_dir, "traditional_metadata.jsonl")
            try:
                with open(meta_file, "w", encoding="utf-8") as f:
                    for item in meta_entries:
                        f.write(json.dumps(item) + "\n")
            except Exception:
                pass

    fieldnames = ["binary", "source", "method", "variant_tag", "status", "duration_seconds", "error_msg"]
    for target_dir in [results_dir, date_res_dir]:
        csv_path = os.path.join(target_dir, "traditional_baselines.csv")
        try:
            with open(csv_path, "w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=fieldnames)
                writer.writeheader()
                writer.writerows(records)
        except Exception:
            pass

    ok_cnt = sum(1 for r in records if r["status"] == "ok")
    print(f"[Baseline] Prepared {ok_cnt}/{len(records)} traditional binaries -> {results_dir}/traditional_baselines.csv")
    return records
