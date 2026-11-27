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
    "testapi": ["-lmicrohttpd"],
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


def compile_all(source_dir: str, variants_dir: str, binaries_dir: str, results_dir: str) -> list:
    """Compile all originals from source/ and all variants from variants/."""
    os.makedirs(binaries_dir, exist_ok=True)
    os.makedirs(results_dir, exist_ok=True)
    records = []

    # 1. Compile originals as Baselines
    for src in sorted(glob.glob(os.path.join(source_dir, "*.c"))):
        name = os.path.basename(src)[:-2]
        out_bin = os.path.join(binaries_dir, f"{name}__ORIGINAL")
        extra = LIB_FLAGS.get(name, [])
        rec = compile_single(src, out_bin, extra)
        rec["type"] = "ORIGINAL"
        records.append(rec)

    # 2. Compile LLM variants
    for var in sorted(glob.glob(os.path.join(variants_dir, "*.c"))):
        base_name = os.path.basename(var)[:-2]
        source_name = base_name.split("__")[0]
        out_bin = os.path.join(binaries_dir, base_name)
        extra = LIB_FLAGS.get(source_name, [])
        rec = compile_single(var, out_bin, extra)
        rec["type"] = "VARIANT"
        records.append(rec)

    # Export compilation report
    csv_path = os.path.join(results_dir, "compile_status.csv")
    with open(csv_path, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=["file", "binary", "type", "status", "returncode", "error_msg"])
        writer.writeheader()
        writer.writerows(records)

    print(f"[Compiler] Compiled {len(records)} targets. Report -> {csv_path}")
    return records
