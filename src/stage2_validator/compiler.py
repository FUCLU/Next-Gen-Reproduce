"""
compiler.py: Standardized GCC -O2 compilation across baseline and variants.
Ensures identical compiler optimizations and flags for fair measurement.
"""
import os
import glob
import csv
import subprocess

# Specific linking libraries required per benchmark
LIB_FLAGS = {
    "calcolatrice": ["-lm"],
    "crypto_aes": ["-lssl", "-lcrypto"],
    "rest_api": ["-lmicrohttpd"],
    "testapi": ["-lcurl"],
    "algorithms": ["-lm"],
    "hello": []
}


def compile_single(c_file: str, out_bin: str, extra_flags: list = None) -> dict:
    """Compile a single C file with gcc -O2."""
    flags = ["gcc", "-O2", "-std=c99", "-w", c_file, "-o", out_bin]
    if extra_flags:
        flags.extend(extra_flags)

    try:
        res = subprocess.run(flags, capture_output=True, text=True, timeout=60)
        return {
            "file": os.path.basename(c_file),
            "binary": os.path.basename(out_bin),
            "status": "ok" if res.returncode == 0 else "compile_error",
            "returncode": res.returncode,
            "error_msg": res.stderr.strip() if res.returncode != 0 else ""
        }
    except Exception as e:
        return {
            "file": os.path.basename(c_file),
            "binary": os.path.basename(out_bin),
            "status": "exception",
            "returncode": -1,
            "error_msg": str(e)
        }


def compile_all(source_dir: str, variants_dir: str, binaries_dir: str, results_dir: str, date_str: str = None) -> list:
    """Compile all originals from source/ and all variants from variants/ into both flat and date-based tree."""
    from datetime import datetime
    import shutil
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    date_bin_dir = os.path.join(binaries_dir, date_str)
    date_res_dir = os.path.join(results_dir, date_str)
    os.makedirs(date_bin_dir, exist_ok=True)
    os.makedirs(date_res_dir, exist_ok=True)
    os.makedirs(binaries_dir, exist_ok=True)
    os.makedirs(results_dir, exist_ok=True)
    records = []

    # 1. Compile originals as Baselines
    base_sub = os.path.join(date_bin_dir, "baseline")
    os.makedirs(base_sub, exist_ok=True)
    for src in sorted(glob.glob(os.path.join(source_dir, "*.c"))):
        name = os.path.basename(src)[:-2]
        out_bin = os.path.join(binaries_dir, f"{name}__ORIGINAL")
        tree_bin = os.path.join(base_sub, f"{name}__ORIGINAL")
        extra = LIB_FLAGS.get(name, [])
        rec = compile_single(src, out_bin, extra)
        if rec["status"] == "ok" and os.path.exists(out_bin):
            try:
                shutil.copy2(out_bin, tree_bin)
            except Exception:
                pass
        rec["type"] = "ORIGINAL"
        records.append(rec)

    # 2. Compile LLM variants (recursively traverse tree)
    seen_binaries = set()
    for var in sorted(glob.glob(os.path.join(variants_dir, "**", "*.c"), recursive=True)):
        base_name = os.path.basename(var)[:-2]
        if "__f" not in base_name:
            continue
        if base_name in seen_binaries:
            continue
        seen_binaries.add(base_name)

        source_name = base_name.split("__")[0]
        out_bin = os.path.join(binaries_dir, base_name)
        extra = LIB_FLAGS.get(source_name, [])
        rec = compile_single(var, out_bin, extra)

        # Mirror relative directory structure under binaries/
        rel_dir = os.path.dirname(os.path.relpath(var, variants_dir))
        is_dated = any(p.startswith("20") for p in rel_dir.split(os.sep))
        target_tree_dir = os.path.join(binaries_dir, rel_dir if is_dated else os.path.join(date_str, rel_dir))
        os.makedirs(target_tree_dir, exist_ok=True)
        tree_bin = os.path.join(target_tree_dir, base_name)
        if rec["status"] == "ok" and os.path.exists(out_bin):
            try:
                shutil.copy2(out_bin, tree_bin)
            except Exception:
                pass

        rec["type"] = "VARIANT"
        records.append(rec)

    # Export compilation report to both results/ and results/<date>/
    for target_dir in [results_dir, date_res_dir]:
        csv_path = os.path.join(target_dir, "compile_status.csv")
        try:
            with open(csv_path, "w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=["file", "binary", "type", "status", "returncode", "error_msg"])
                writer.writeheader()
                writer.writerows(records)
        except Exception:
            pass

    print(f"[Compiler] Compiled {len(records)} targets. Reports -> {results_dir}/compile_status.csv & {date_res_dir}/")
    return records
