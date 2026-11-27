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


def test_all_binaries(binaries_dir: str, tests_dir: str, results_dir: str) -> list:
    """Run tests for all compiled variants."""
    os.makedirs(results_dir, exist_ok=True)
    results = []

    bin_files = sorted([f for f in os.listdir(binaries_dir) if not f.endswith(".csv") and not f.endswith(".json")])
    for b in bin_files:
        if "__ORIGINAL" in b:
            continue
        bin_path = os.path.join(binaries_dir, b)
        if not os.path.isfile(bin_path):
            continue

        src_name = b.split("__")[0]
        test_file = os.path.join(tests_dir, f"{src_name}.json")
        baseline = os.path.join(binaries_dir, f"{src_name}__ORIGINAL")

        res = test_binary(bin_path, test_file, baseline)
        results.append(res)

    csv_path = os.path.join(results_dir, "test_status.csv")
    with open(csv_path, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=["binary", "source", "passed", "total", "status", "weak"])
        writer.writeheader()
        writer.writerows(results)

    passed_count = sum(1 for r in results if r["status"] == "pass")
    print(f"[Tester] Evaluated {len(results)} variants ({passed_count} passed). Report -> {csv_path}")
    return results
