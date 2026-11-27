"""
tracer_strace.py: Dynamic syscall tracing via strace.
Collects syscall sequences, extracts n-grams (default 3-gram),
and checks behavioral consistency between variants and baseline.
"""
import os
import csv
import subprocess
from collections import Counter


def trace_syscalls(binary_path: str, args: list = None, stdin_data: str = "", timeout: int = 20) -> list:
    """Run binary under strace and capture syscall names."""
    cmd = ["strace", "-f", "-q", binary_path] + (args or [])
    try:
        proc = subprocess.run(
            cmd,
            input=stdin_data,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.PIPE,
            text=True,
            timeout=timeout
        )
        calls = []
        for line in proc.stderr.splitlines():
            # Format: 'write(1, "...", 10) = 10'
            line = line.strip()
            if "(" in line:
                sc_name = line.split("(")[0].split()[-1]
                if sc_name.isidentifier():
                    calls.append(sc_name)
        return calls
    except Exception as e:
        print(f"[Strace] Error tracing {binary_path}: {e}")
        return []


def get_ngrams(sequence: list, n: int = 3) -> Counter:
    """Generate n-gram frequency counter from list of syscalls."""
    if len(sequence) < n:
        return Counter()
    return Counter(tuple(sequence[i:i+n]) for i in range(len(sequence) - n + 1))


def trace_all_binaries(binaries_dir: str, results_dir: str) -> list:
    """Collect syscall traces for all binaries and compute similarity to baseline."""
    os.makedirs(results_dir, exist_ok=True)
    bin_files = sorted([f for f in os.listdir(binaries_dir) if not f.endswith(".csv") and not f.endswith(".json")])
    
    traces = {}
    for b in bin_files:
        bin_path = os.path.join(binaries_dir, b)
        if os.path.isfile(bin_path):
            traces[b] = trace_syscalls(bin_path)

    # Compute baseline comparison
    records = []
    for b, sc_list in traces.items():
        src = b.split("__")[0]
        orig_key = f"{src}__ORIGINAL"
        orig_sc = traces.get(orig_key, [])
        
        orig_ngrams = get_ngrams(orig_sc, 3)
        var_ngrams = get_ngrams(sc_list, 3)

        # Jaccard / Overlap of 3-grams
        all_keys = set(orig_ngrams.keys()).union(set(var_ngrams.keys()))
        intersect = set(orig_ngrams.keys()).intersection(set(var_ngrams.keys()))
        jaccard = round(len(intersect) / len(all_keys), 4) if all_keys else 1.0

        records.append({
            "binary": b,
            "source": src,
            "total_syscalls": len(sc_list),
            "unique_syscalls": len(set(sc_list)),
            "ngram_3_count": sum(var_ngrams.values()),
            "ngram_3_similarity_to_base": jaccard
        })

    out_csv = os.path.join(results_dir, "syscall_traces.csv")
    with open(out_csv, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(records[0].keys()))
        writer.writeheader()
        writer.writerows(records)

    print(f"[Strace] Traced {len(records)} binaries. Report -> {out_csv}")
    return records
