"""
tester.py: Functional equivalence verification against baseline or test cases.
Discards variants that alter program logic, exit codes, or crash.
"""
import os
import csv
import json
import subprocess


def run_process(binary_path: str, args: list = None, stdin_data: str = "", timeout: int = 20) -> tuple:
    """Run binary with input and return (stdout, returncode, status)."""
    cmd = [binary_path] + (args or [])
    try:
        p = subprocess.run(cmd, input=stdin_data, capture_output=True, text=True, timeout=timeout)
        return p.stdout, p.returncode, "ok"
    except subprocess.TimeoutExpired:
        return "", -1, "timeout"
    except Exception as e:
        return "", -1, f"crash:{str(e)}"


def test_binary(binary_path: str, tests_json_path: str, baseline_path: str = None) -> dict:
    """Verify binary against test suite JSON, or against baseline."""
    b_name = os.path.basename(binary_path)
    source_name = b_name.split("__")[0]

    # Load test cases if available
    cases = []
    is_weak = 0
    if tests_json_path and os.path.exists(tests_json_path):
        with open(tests_json_path, "r", encoding="utf-8") as f:
            cases = json.load(f)
    elif baseline_path and os.path.exists(baseline_path):
        # Fallback to no-arg run vs baseline
        base_out, base_rc, _ = run_process(baseline_path, [], "")
        cases = [{"args": [], "stdin": "", "stdout": base_out, "code": base_rc}]
        is_weak = 1

    if not cases:
        return {"binary": b_name, "source": source_name, "passed": 0, "total": 0, "status": "no_tests", "weak": 1}

    passed = 0
    failure_reason = ""
    for c in cases:
        stdout, rc, status = run_process(binary_path, c.get("args", []), c.get("stdin", ""))
        if status == "timeout":
            failure_reason = "timeout"
            break
        elif status.startswith("crash"):
            failure_reason = "crash"
            break
        elif stdout == c.get("stdout", "") and rc == c.get("code", 0):
            passed += 1
        else:
            if not failure_reason:
                failure_reason = "wrong_output"

    final_status = "pass" if passed == len(cases) else (failure_reason or "fail")
    return {
        "binary": b_name,
        "source": source_name,
        "passed": passed,
        "total": len(cases),
        "status": final_status,
        "weak": is_weak
    }


def test_all_binaries(binaries_dir: str, tests_dir: str, results_dir: str, date_str: str = None) -> list:
    """Run tests for all compiled variants, supporting recursive tree binaries and archiving by date."""
    import glob
    from datetime import datetime
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    date_res_dir = os.path.join(results_dir, date_str)
    os.makedirs(results_dir, exist_ok=True)
    os.makedirs(date_res_dir, exist_ok=True)
    results = []

    seen = set()
    bin_targets = []
    # Search all binaries recursively
    for f in sorted(glob.glob(os.path.join(binaries_dir, "**", "*"), recursive=True)):
        if not os.path.isfile(f) or f.endswith((".csv", ".json", ".gitkeep", ".yar", ".log")):
            continue
        b = os.path.basename(f)
        if "__ORIGINAL" in b or b.startswith(".") or b in seen:
            continue
        seen.add(b)
        bin_targets.append((b, f))

    for b, bin_path in bin_targets:
        src_name = b.split("__")[0]
        test_file = os.path.join(tests_dir, f"{src_name}.json")
        baseline = os.path.join(binaries_dir, f"{src_name}__ORIGINAL")
        if not os.path.exists(baseline):
            # Check baseline inside date_bin_dir/baseline
            cands = glob.glob(os.path.join(binaries_dir, "**", f"{src_name}__ORIGINAL"), recursive=True)
            if cands:
                baseline = cands[0]

        res = test_binary(bin_path, test_file, baseline)
        results.append(res)

    for target_dir in [results_dir, date_res_dir]:
        csv_path = os.path.join(target_dir, "test_status.csv")
        try:
            with open(csv_path, "w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=["binary", "source", "passed", "total", "status", "weak"])
                writer.writeheader()
                writer.writerows(results)
        except Exception:
            pass

    passed_count = sum(1 for r in results if r["status"] == "pass")
    print(f"[Tester] Evaluated {len(results)} variants ({passed_count} passed). Reports -> {results_dir}/test_status.csv & {date_res_dir}/")
    return results
