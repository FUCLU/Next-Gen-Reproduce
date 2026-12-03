"""
tracer_strace.py: Dynamic syscall tracing via strace.
Collects syscall sequences, extracts 3-grams, and computes Cosine Similarity (Paper Section 4.3).
Also profiles a minimal empty C binary (int main(){return 0;}) to separate dynamic-loader noise
from actual application-level syscalls.
"""
import os
import csv
import math
import json
import tempfile
import subprocess
from collections import Counter

SKIP_EXTS = (".csv", ".json", ".jsonl", ".gitkeep", ".yar", ".log", ".md", ".txt", ".png")


def trace_syscalls(binary_path: str, args: list = None, stdin_data: str = "", timeout: int = 10) -> list:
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


def cosine_similarity_counters(c1: Counter, c2: Counter) -> float:
    """Compute cosine similarity between two n-gram frequency vectors (Paper Section 4.3)."""
    if not c1 and not c2:
        return 1.0
    if not c1 or not c2:
        return 0.0
    dot = sum(c1[k] * c2[k] for k in c1.keys() & c2.keys())
    norm1 = math.sqrt(sum(v * v for v in c1.values()))
    norm2 = math.sqrt(sum(v * v for v in c2.values()))
    if norm1 == 0.0 or norm2 == 0.0:
        return 0.0
    return round(dot / (norm1 * norm2), 4)


def _measure_empty_loader_profile() -> Counter:
    """Compile and trace a minimal empty C program to isolate ld.so/libc startup syscalls."""
    with tempfile.TemporaryDirectory() as tmpdir:
        src = os.path.join(tmpdir, "empty.c")
        exe = os.path.join(tmpdir, "empty")
        with open(src, "w", encoding="utf-8") as f:
            f.write("int main(void) { return 0; }\n")
        try:
            comp = subprocess.run(["gcc", "-O2", src, "-o", exe], capture_output=True, text=True, timeout=15)
            if comp.returncode == 0 and os.path.exists(exe):
                return Counter(trace_syscalls(exe, timeout=5))
        except Exception:
            pass
    return Counter()


def _subtract_loader_syscalls(sc_list: list, loader_counts: Counter) -> list:
    """Remove one baseline ld.so/libc startup count per syscall to highlight application syscalls."""
    if not loader_counts:
        return list(sc_list)
    rem = Counter(loader_counts)
    app_calls = []
    for sc in sc_list:
        if rem[sc] > 0:
            rem[sc] -= 1
        else:
            app_calls.append(sc)
    return app_calls


def _trace_with_workload(binary_path: str, src_name: str, tests_dir: str = None) -> list:
    """Run binary under strace using realistic workload so interactive/CLI benchmarks do not hang."""
    if src_name == "crypto_aes":
        with tempfile.TemporaryDirectory() as tmpdir:
            sample = os.path.join(tmpdir, "sample.txt")
            with open(sample, "wb") as f:
                f.write(b"Next-Gen strace sample payload")
            return trace_syscalls(binary_path, args=["enc", tmpdir, "tracepass"], timeout=10)

    if src_name == "rest_api":
        return trace_syscalls(binary_path, stdin_data="\n", timeout=10)

    if tests_dir:
        test_json = os.path.join(tests_dir, f"{src_name}.json")
        if os.path.exists(test_json):
            try:
                with open(test_json, "r", encoding="utf-8") as f:
                    cases = json.load(f)
                if cases:
                    return trace_syscalls(
                        binary_path,
                        args=cases[0].get("args", []),
                        stdin_data=cases[0].get("stdin", ""),
                        timeout=10
                    )
            except Exception:
                pass

    if src_name == "calcolatrice":
        return trace_syscalls(binary_path, stdin_data="1\n2 3\n", timeout=10)

    return trace_syscalls(binary_path, timeout=5)


def trace_all_binaries(binaries_dir: str, results_dir: str, date_str: str = None, tests_dir: str = None) -> list:
    """Collect syscall traces for all binaries recursively and archive to root and date folder."""
    import glob
    from datetime import datetime
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    date_res_dir = os.path.join(results_dir, date_str)
    os.makedirs(results_dir, exist_ok=True)
    os.makedirs(date_res_dir, exist_ok=True)
    if tests_dir is None:
        candidate_tests = os.path.join(os.path.dirname(os.path.abspath(binaries_dir)), "tests")
        if os.path.isdir(candidate_tests):
            tests_dir = candidate_tests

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
    bin_targets, _ = filter_binaries_by_phase2(bin_targets, results_dir)

    loader_profile = _measure_empty_loader_profile()
    loader_total = sum(loader_profile.values())

    traces = {}
    app_traces = {}
    for b, bin_path in bin_targets:
        src = b.split("__")[0]
        sc_list = _trace_with_workload(bin_path, src, tests_dir)
        traces[b] = sc_list
        app_traces[b] = _subtract_loader_syscalls(sc_list, loader_profile)

    records = []
    for b, sc_list in traces.items():
        src = b.split("__")[0]
        orig_key = f"{src}__ORIGINAL"
        orig_sc = traces.get(orig_key, [])
        orig_app_sc = app_traces.get(orig_key, [])
        var_app_sc = app_traces[b]

        orig_ngrams = get_ngrams(orig_sc, 3)
        var_ngrams = get_ngrams(sc_list, 3)
        cosine_sim = cosine_similarity_counters(orig_ngrams, var_ngrams)

        orig_app_ngrams = get_ngrams(orig_app_sc, 3)
        var_app_ngrams = get_ngrams(var_app_sc, 3)
        cosine_app = cosine_similarity_counters(orig_app_ngrams, var_app_ngrams)

        loader_pct = round(100.0 * min(loader_total, len(sc_list)) / max(len(sc_list), 1), 1) if sc_list else 0.0

        records.append({
            "binary": b,
            "source": src,
            "total_syscalls": len(sc_list),
            "app_syscalls_after_loader": len(var_app_sc),
            "loader_noise_pct": loader_pct,
            "unique_syscalls": len(set(sc_list)),
            "ngram_3_count": sum(var_ngrams.values()),
            "ngram_3_similarity_to_base": cosine_sim,
            "ngram_3_cosine_app_only": cosine_app,
        })

    fieldnames = [
        "binary", "source", "total_syscalls", "app_syscalls_after_loader",
        "loader_noise_pct", "unique_syscalls", "ngram_3_count",
        "ngram_3_similarity_to_base", "ngram_3_cosine_app_only"
    ]
    for target_dir in [results_dir, date_res_dir]:
        out_csv = os.path.join(target_dir, "syscall_traces.csv")
        try:
            with open(out_csv, "w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=fieldnames)
                writer.writeheader()
                if records:
                    writer.writerows(records)
        except Exception:
            pass

    print(f"[Strace] Traced {len(records)} binaries (Cosine 3-gram + Loader filter). Reports -> {results_dir}/syscall_traces.csv & {date_res_dir}/")
    return records
