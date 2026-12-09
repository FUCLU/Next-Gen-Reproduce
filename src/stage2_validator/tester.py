"""
tester.py: Functional equivalence verification against baseline or test cases.
Discards variants that alter program logic, exit codes, or crash.
"""
import os
import csv
import glob
import json
import time
import shutil
import signal
import hashlib
import tempfile
import threading
import urllib.request
import urllib.error
import subprocess

try:
    import resource
except ImportError:
    resource = None


_DEFAULT_MAX_OUTPUT_BYTES = 1024 * 1024  # 1 MiB cap prevents OOM on infinite-printf variants


def _kill_proc_tree(proc: subprocess.Popen):
    """Terminate a child process and its POSIX process group safely."""
    if proc is None or proc.poll() is not None:
        return
    if os.name == "posix":
        try:
            os.killpg(proc.pid, signal.SIGKILL)
            return
        except ProcessLookupError:
            return
        except Exception:
            pass
    try:
        proc.kill()
    except Exception:
        pass


def _apply_child_limits():
    """Bound child memory, file size, and core dumps on POSIX to protect the host runner."""
    if resource is None:
        return
    limits = [
        (resource.RLIMIT_AS, 1024 * 1024 * 1024),   # 1 GiB virtual memory cap
        (resource.RLIMIT_FSIZE, 64 * 1024 * 1024),   # 64 MiB max file write
        (resource.RLIMIT_CORE, 0),                   # Disable core dumps on crash
    ]
    for res_id, cap in limits:
        try:
            _, hard = resource.getrlimit(res_id)
            target = cap if hard == resource.RLIM_INFINITY else min(cap, hard)
            resource.setrlimit(res_id, (target, target))
        except Exception:
            pass


def run_process(
    binary_path: str,
    args: list = None,
    stdin_data: str = "",
    timeout: int = 20,
    max_output_bytes: int = _DEFAULT_MAX_OUTPUT_BYTES,
) -> tuple:
    """Run binary with bounded output/memory/timeout and return (stdout, returncode, status)."""
    cmd = [binary_path] + (args or [])
    stdin_bytes = (stdin_data or "").encode("utf-8", errors="replace")
    popen_kwargs = {
        "stdin": subprocess.PIPE,
        "stdout": subprocess.PIPE,
        "stderr": subprocess.DEVNULL,
    }
    if os.name == "posix":
        popen_kwargs["start_new_session"] = True
        popen_kwargs["preexec_fn"] = _apply_child_limits

    proc = None
    timer = None
    feeder = None
    timed_out = threading.Event()
    overflowed = threading.Event()

    try:
        proc = subprocess.Popen(cmd, **popen_kwargs)

        def _on_timeout():
            timed_out.set()
            _kill_proc_tree(proc)

        timer = threading.Timer(timeout, _on_timeout)
        timer.daemon = True
        timer.start()

        if stdin_bytes:
            def _feed_stdin():
                try:
                    proc.stdin.write(stdin_bytes)
                    proc.stdin.flush()
                except (BrokenPipeError, OSError):
                    pass
                finally:
                    try:
                        proc.stdin.close()
                    except Exception:
                        pass

            feeder = threading.Thread(target=_feed_stdin, daemon=True)
            feeder.start()
        else:
            try:
                proc.stdin.close()
            except Exception:
                pass

        chunks = []
        total_bytes = 0
        read_fn = getattr(proc.stdout, "read1", proc.stdout.read)
        while True:
            chunk = read_fn(65536)
            if not chunk:
                break
            total_bytes += len(chunk)
            if total_bytes > max_output_bytes:
                overflowed.set()
                _kill_proc_tree(proc)
                break
            chunks.append(chunk)

        if timer is not None:
            timer.cancel()
        try:
            proc.stdout.close()
        except Exception:
            pass
        if feeder is not None:
            feeder.join(timeout=0.5)

        try:
            rc = proc.wait(timeout=2)
        except subprocess.TimeoutExpired:
            _kill_proc_tree(proc)
            rc = proc.wait()

        if overflowed.is_set():
            return "", -1, "output_limit"
        if timed_out.is_set():
            return "", -1, "timeout"

        stdout_text = b"".join(chunks).decode("utf-8", errors="replace").replace("\r\n", "\n")
        return stdout_text, rc, "ok"
    except Exception as e:
        _kill_proc_tree(proc)
        return "", -1, f"crash:{str(e)}"
    finally:
        if timer is not None:
            timer.cancel()


def test_crypto_aes(binary_path: str) -> dict:
    """Functional equivalence test for crypto_aes (enc -> dec roundtrip + bad-password check)."""
    b_name = os.path.basename(binary_path)
    total = 3
    passed = 0
    failure_reason = ""
    sample_content = b"Next-Gen AES-256-CBC functional verification payload 12345!\n"

    with tempfile.TemporaryDirectory() as tmpdir:
        plain_path = os.path.join(tmpdir, "sample.txt")
        with open(plain_path, "wb") as f:
            f.write(sample_content)

        # Case 1: Encrypt directory
        _, rc_enc, st_enc = run_process(binary_path, ["enc", tmpdir, "SecretPass42"], timeout=15)
        enc_path = plain_path + ".enc"
        if st_enc != "ok":
            return {"binary": b_name, "source": "crypto_aes", "passed": 0, "total": total, "status": st_enc, "weak": 0}
        if rc_enc == 0 and os.path.exists(enc_path):
            with open(enc_path, "rb") as f:
                enc_bytes = f.read()
            if enc_bytes.startswith(b"Salted__") and enc_bytes != sample_content:
                passed += 1
            else:
                failure_reason = "invalid_ciphertext"
        else:
            failure_reason = "encrypt_failed"

        # Case 2: Decrypt in isolated folder with correct password
        if passed == 1:
            dec_dir = os.path.join(tmpdir, "dec_ok")
            os.makedirs(dec_dir, exist_ok=True)
            shutil.copy2(enc_path, os.path.join(dec_dir, "sample.txt.enc"))
            _, rc_dec, st_dec = run_process(binary_path, ["dec", dec_dir, "SecretPass42"], timeout=15)
            dec_path = os.path.join(dec_dir, "sample.txt.dec")
            if st_dec == "ok" and rc_dec == 0 and os.path.exists(dec_path):
                with open(dec_path, "rb") as f:
                    if f.read() == sample_content:
                        passed += 1
                    else:
                        failure_reason = "roundtrip_mismatch"
            else:
                failure_reason = st_dec if st_dec != "ok" else "decrypt_failed"

        # Case 3: Missing args should exit with non-zero code
        _, rc_bad, st_bad = run_process(binary_path, [], timeout=10)
        if st_bad == "ok" and rc_bad != 0:
            passed += 1
        elif not failure_reason:
            failure_reason = "bad_arg_handling"

    status = "pass" if passed == total else (failure_reason or "fail")
    return {"binary": b_name, "source": "crypto_aes", "passed": passed, "total": total, "status": status, "weak": 0}


def _http_req(method: str, url: str, body: bytes = None) -> tuple:
    """Send HTTP request and return (status_code, body_text)."""
    req = urllib.request.Request(url, data=body, method=method)
    if body is not None:
        req.add_header("Content-Type", "application/x-www-form-urlencoded")
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status, resp.read().decode("utf-8", errors="replace")
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode("utf-8", errors="replace")


def test_rest_api(binary_path: str) -> dict:
    """Functional equivalence test for rest_api (live HTTP CRUD lifecycle on port 8888)."""
    b_name = os.path.basename(binary_path)
    base_url = "http://127.0.0.1:8888"
    total = 6
    passed = 0
    failure_reason = ""

    proc = None
    try:
        popen_kwargs = {
            "stdin": subprocess.PIPE,
            "stdout": subprocess.DEVNULL,
            "stderr": subprocess.DEVNULL,
            "text": True,
        }
        if os.name == "posix":
            popen_kwargs["start_new_session"] = True
            popen_kwargs["preexec_fn"] = _apply_child_limits
        proc = subprocess.Popen([binary_path], **popen_kwargs)
        # Wait briefly for MHD daemon to bind port 8888
        ready = False
        for _ in range(25):
            if proc.poll() is not None:
                return {"binary": b_name, "source": "rest_api", "passed": 0, "total": total, "status": "crash_on_start", "weak": 0}
            try:
                code, body = _http_req("GET", f"{base_url}/items")
                if code == 200:
                    ready = True
                    break
            except Exception:
                time.sleep(0.15)

        if not ready:
            return {"binary": b_name, "source": "rest_api", "passed": 0, "total": total, "status": "server_unresponsive", "weak": 0}

        # 1. GET /items initially empty
        code, body = _http_req("GET", f"{base_url}/items")
        if code == 200 and "Items:" in body:
            passed += 1
        else:
            failure_reason = failure_reason or "get_list_failed"

        # 2. POST /items
        code, body = _http_req("POST", f"{base_url}/items", b"id=1&data=SampleData")
        if code == 200 and "Item added" in body:
            passed += 1
        else:
            failure_reason = failure_reason or "post_failed"

        # 3. GET /items/1
        code, body = _http_req("GET", f"{base_url}/items/1")
        if code == 200 and "SampleData" in body:
            passed += 1
        else:
            failure_reason = failure_reason or "get_item_failed"

        # 4. PUT /items/1
        code, body = _http_req("PUT", f"{base_url}/items/1", b"data=UpdatedData")
        if code == 200 and "Item updated" in body:
            passed += 1
        else:
            failure_reason = failure_reason or "put_failed"

        # 5. GET /items/1 reflects update
        code, body = _http_req("GET", f"{base_url}/items/1")
        if code == 200 and "UpdatedData" in body:
            passed += 1
        else:
            failure_reason = failure_reason or "get_updated_failed"

        # 6. DELETE /items/1 and verify 404 afterwards
        code_del, body_del = _http_req("DELETE", f"{base_url}/items/1")
        code_after, _ = _http_req("GET", f"{base_url}/items/1")
        if code_del == 200 and "Item deleted" in body_del and code_after == 404:
            passed += 1
        else:
            failure_reason = failure_reason or "delete_failed"

    except Exception as e:
        failure_reason = f"exception:{e}"
    finally:
        if proc is not None and proc.poll() is None:
            try:
                proc.communicate(input="\n", timeout=3)
            except Exception:
                _kill_proc_tree(proc)
                try:
                    proc.wait(timeout=2)
                except Exception:
                    pass

    status = "pass" if passed == total else (failure_reason or "fail")
    return {"binary": b_name, "source": "rest_api", "passed": passed, "total": total, "status": status, "weak": 0}


def test_binary(binary_path: str, tests_json_path: str, baseline_path: str = None) -> dict:
    """Verify binary against test suite JSON, dedicated harness, or baseline fallback."""
    b_name = os.path.basename(binary_path)
    source_name = b_name.split("__")[0]

    if source_name == "crypto_aes" and not (tests_json_path and os.path.exists(tests_json_path)):
        return test_crypto_aes(binary_path)
    if source_name == "rest_api" and not (tests_json_path and os.path.exists(tests_json_path)):
        return test_rest_api(binary_path)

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
        if status in ("timeout", "output_limit"):
            failure_reason = status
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
    # Search all binaries recursively (prefer flat root copy, then newest mtime)
    all_bin_files = glob.glob(os.path.join(binaries_dir, "**", "*"), recursive=True)
    all_bin_files.sort(key=lambda p: (0 if os.path.dirname(os.path.abspath(p)) == os.path.abspath(binaries_dir) else 1, -os.path.getmtime(p) if os.path.isfile(p) else 0, p))
    for f in all_bin_files:
        if not os.path.isfile(f) or f.endswith((".csv", ".json", ".jsonl", ".gitkeep", ".yar", ".log", ".md", ".txt", ".png")):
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
    failed_count = len(results) - passed_count
    print(f"[Tester] Evaluated {len(results)} variants ({passed_count} passed, {failed_count} filtered out). Reports -> {results_dir}/test_status.csv & {date_res_dir}/")
    return results


def filter_binaries_by_phase2(bin_targets: list, results_dir: str) -> tuple:
    """
    Phase 2 functional-equivalence gate (Paper Section 4.4):
    Retain all __ORIGINAL baselines plus variants passing test_status.csv and not marked DROP in phase2_checklist.csv.
    Returns (retained_targets, excluded_names).
    """
    test_csv = os.path.join(results_dir, "test_status.csv")
    checklist_csv = os.path.join(results_dir, "phase2_checklist.csv")

    status_map = {}
    if os.path.exists(test_csv) and os.path.getsize(test_csv) > 0:
        with open(test_csv, "r", encoding="utf-8") as f:
            for row in csv.DictReader(f):
                status_map[row["binary"]] = row.get("status", "")

    gate_map = {}
    if os.path.exists(checklist_csv) and os.path.getsize(checklist_csv) > 0:
        with open(checklist_csv, "r", encoding="utf-8") as f:
            for row in csv.DictReader(f):
                gate_map[row["sample"]] = row.get("c5_gate", "")

    if not status_map and not gate_map:
        return bin_targets, []

    retained = []
    excluded = []
    for b_name, path in bin_targets:
        if "__ORIGINAL" in b_name:
            retained.append((b_name, path))
        elif gate_map.get(b_name) == "DROP":
            excluded.append(b_name)
        elif b_name in status_map and status_map[b_name] != "pass":
            excluded.append(b_name)
        else:
            retained.append((b_name, path))
    return retained, excluded


def _sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def _is_valid_executable(path: str) -> bool:
    if not path or not os.path.isfile(path) or os.path.getsize(path) < 64:
        return False
    try:
        with open(path, "rb") as f:
            magic = f.read(4)
        return magic == b"\x7fELF" or magic[:2] == b"MZ"
    except Exception:
        return False


def _infer_sample_method(b_name: str) -> str:
    parts = b_name.split("__")
    if len(parts) >= 3 and parts[1] == "compiler":
        return "COMPILER_FLAG"
    if len(parts) >= 3 and parts[1] == "metame":
        return "METAME"
    if len(parts) >= 4 and parts[1] == "binllm":
        return "BINARY_LLM"
    return "LLM_SOURCE"


def evaluate_phase2_checklist(
    source_dir: str,
    variants_dir: str,
    binaries_dir: str,
    tests_dir: str,
    results_dir: str,
    comp_records: list = None,
    test_records: list = None,
    on_item=None,
    date_str: str = None,
) -> list:
    """
    Evaluate every variant/baseline sequentially against the 5-criterion Phase 2 checklist:
      [C1] Non-Trivial Change (Source/Binary differs from ORIGINAL)
      [C2] Build & ELF Integrity (Compiled cleanly / valid ELF executable)
      [C3] Runtime Stability (No crash, no timeout)
      [C4] Functional Equivalence (Passes full test suite)
      [C5] Phase 2 Gate Decision (RETAIN for Stage 3/4 vs DROP)
    """
    from datetime import datetime
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    date_res_dir = os.path.join(results_dir, date_str)
    os.makedirs(results_dir, exist_ok=True)
    os.makedirs(date_res_dir, exist_ok=True)

    # Load compilation map (especially failed .c variants that produced no binary)
    comp_map = {}
    if comp_records:
        for r in comp_records:
            comp_map[r["binary"]] = r
    else:
        comp_csv = os.path.join(results_dir, "compile_status.csv")
        if os.path.exists(comp_csv):
            with open(comp_csv, "r", encoding="utf-8") as f:
                for r in csv.DictReader(f):
                    comp_map[r["binary"]] = r

    # Load test map
    test_map = {}
    if test_records:
        for r in test_records:
            test_map[r["binary"]] = r
    else:
        test_csv = os.path.join(results_dir, "test_status.csv")
        if os.path.exists(test_csv):
            with open(test_csv, "r", encoding="utf-8") as f:
                for r in csv.DictReader(f):
                    test_map[r["binary"]] = r

    # Load traditional baseline & binary-llm logs for method-specific C1/C2 verification
    trad_map = {}
    trad_csv = os.path.join(results_dir, "traditional_baselines.csv")
    if os.path.exists(trad_csv):
        with open(trad_csv, "r", encoding="utf-8") as f:
            for r in csv.DictReader(f):
                trad_map[r["binary"]] = r

    binllm_map = {}
    binllm_jsonl = os.path.join(results_dir, "binary_llm_patches.jsonl")
    if os.path.exists(binllm_jsonl):
        with open(binllm_jsonl, "r", encoding="utf-8") as f:
            for line in f:
                if line.strip():
                    item = json.loads(line)
                    binllm_map[item.get("binary", "")] = item

    # Map source .c files & variant .c files for C1 source comparison
    orig_src_text = {}
    for sf in glob.glob(os.path.join(source_dir, "*.c")):
        stem = os.path.basename(sf)[:-2]
        with open(sf, "r", encoding="utf-8", errors="replace") as f:
            orig_src_text[stem] = f.read().strip()

    var_src_map = {}
    var_c_files = glob.glob(os.path.join(variants_dir, "**", "*.c"), recursive=True)
    var_c_files.sort(key=lambda p: (0 if os.path.dirname(os.path.abspath(p)) == os.path.abspath(variants_dir) else 1, -os.path.getmtime(p), p))
    for vf in var_c_files:
        bname = os.path.basename(vf)[:-2]
        if "__f" in bname and bname not in var_src_map:
            var_src_map[bname] = vf

    # Map compiled binaries & original hashes (prefer flat root copy, then newest mtime)
    bin_path_map = {}
    skip_exts = (".csv", ".json", ".jsonl", ".gitkeep", ".yar", ".log", ".md", ".txt", ".png")
    all_bin_files = glob.glob(os.path.join(binaries_dir, "**", "*"), recursive=True)
    all_bin_files.sort(key=lambda p: (0 if os.path.dirname(os.path.abspath(p)) == os.path.abspath(binaries_dir) else 1, -os.path.getmtime(p) if os.path.isfile(p) else 0, p))
    for bf in all_bin_files:
        if not os.path.isfile(bf) or bf.endswith(skip_exts):
            continue
        b = os.path.basename(bf)
        if not b.startswith(".") and b not in bin_path_map:
            bin_path_map[b] = bf

    orig_hashes = {}
    for b, bp in bin_path_map.items():
        if "__ORIGINAL" in b:
            orig_hashes[b.split("__")[0]] = _sha256_file(bp)

    # Union of all non-ORIGINAL samples (compiled + compile-failed LLM + failed traditional/binary-llm)
    sample_names = sorted(
        {b for b in bin_path_map if "__ORIGINAL" not in b}
        | {b for b, rec in comp_map.items() if rec.get("type") != "ORIGINAL" and "__ORIGINAL" not in b}
        | {b for b, rec in trad_map.items() if rec.get("method") != "ORIGINAL" and "__ORIGINAL" not in b}
        | {b for b in binllm_map if b and "__ORIGINAL" not in b}
    )

    checklist = []
    for b_name in sample_names:
        src_name = b_name.split("__")[0]
        method = _infer_sample_method(b_name)
        b_path = bin_path_map.get(b_name)
        comp_rec = comp_map.get(b_name, {})
        trad_rec = trad_map.get(b_name, {})
        bl_rec = binllm_map.get(b_name, {})

        bin_changed = False
        if b_path and src_name in orig_hashes:
            bin_changed = (_sha256_file(b_path) != orig_hashes[src_name])

        # Method-specific [C1] Diff & [C2] Build/Patch Integrity
        b_stem = b_name[:-4] if b_name.endswith(".exe") else b_name
        if method == "LLM_SOURCE":
            c1_rule = "Src!=Orig & ELF!=Orig"
            c2_rule = "GCC -O2 & ELF"
            src_changed = True
            if b_stem in var_src_map and src_name in orig_src_text:
                with open(var_src_map[b_stem], "r", encoding="utf-8", errors="replace") as f:
                    src_changed = (f.read().strip() != orig_src_text[src_name])
            if not src_changed:
                c1_status = "IDENTICAL_SRC"
            elif b_path and not bin_changed:
                c1_status = "IDENTICAL_BIN"
            else:
                c1_status = "PASS"

            if comp_rec and comp_rec.get("status") != "ok":
                c2_status = "FAIL"
                detail = f"gcc -O2: {comp_rec.get('status', 'compile_error')}"
            elif _is_valid_executable(b_path):
                c2_status = "PASS"
                detail = "GCC -O2 + ELF valid"
            else:
                c2_status = "FAIL"
                detail = "Missing/invalid ELF"

        elif method == "BINARY_LLM":
            c1_rule = "Patches>0 & ELF!=Orig"
            c2_rule = "Keystone/Size<=Old & ELF"
            applied = int(bl_rec.get("patches_applied", 0)) if bl_rec else (1 if bin_changed else 0)
            c1_status = "PASS" if (applied > 0 and bin_changed) else "IDENTICAL_BIN"
            if bl_rec and not bl_rec.get("success", False):
                c2_status = "FAIL"
                detail = f"bin-llm: 0 patches applied"
            elif _is_valid_executable(b_path):
                c2_status = "PASS"
                detail = f"Patched ({applied} insns) + ELF valid"
            else:
                c2_status = "FAIL"
                detail = "Missing/invalid patched ELF"

        elif method == "METAME":
            c1_rule = "InsnSub & ELF!=Orig"
            c2_rule = "MetaMe Exit0 & ELF"
            c1_status = "PASS" if bin_changed else "IDENTICAL_BIN"
            if trad_rec and trad_rec.get("status") != "ok":
                c2_status = "FAIL"
                detail = f"metame: {trad_rec.get('status')}"
            elif _is_valid_executable(b_path):
                c2_status = "PASS"
                detail = "MetaMe binary rewrite + ELF valid"
            else:
                c2_status = "FAIL"
                detail = "Missing/invalid MetaMe ELF"

        else:  # COMPILER_FLAG
            flag_tag = trad_rec.get("variant_tag", b_name.split("__")[-1])
            c1_rule = "ELF!=O2_Orig"
            c2_rule = f"GCC -{flag_tag} & ELF"
            c1_status = "PASS" if bin_changed else "IDENTICAL_BIN"
            if trad_rec and trad_rec.get("status") != "ok":
                c2_status = "FAIL"
                detail = f"gcc -{flag_tag}: {trad_rec.get('status')}"
            elif _is_valid_executable(b_path):
                c2_status = "PASS"
                detail = f"GCC -{flag_tag} + ELF valid"
            else:
                c2_status = "FAIL"
                detail = "Missing/invalid ELF"

        # [C3] Runtime Stability & [C4] Functional Equivalence
        if c2_status != "PASS":
            c3_status = "SKIP"
            c4_status = "SKIP"
            c5_gate = "DROP"
        else:
            t_rec = test_map.get(b_name)
            if t_rec is None:
                test_file = os.path.join(tests_dir, f"{src_name}.json")
                t_rec = test_binary(b_path, test_file, bin_path_map.get(f"{src_name}__ORIGINAL"))

            t_st = t_rec.get("status", "")
            passed_n = int(t_rec.get("passed", 0))
            total_n = int(t_rec.get("total", 0))
            is_weak = int(t_rec.get("weak", 0))

            if t_st in ("timeout", "output_limit", "crash", "crash_on_start", "server_unresponsive") or str(t_st).startswith("crash"):
                c3_status = "FAIL"
                c4_status = f"FAIL ({passed_n}/{total_n})"
                c5_gate = "DROP"
                detail = f"Runtime {t_st}"
            else:
                c3_status = "PASS"
                if t_st == "pass":
                    c4_status = f"PASS ({passed_n}/{total_n})" + (" [weak]" if is_weak else "")
                    c5_gate = "RETAIN" if c1_status == "PASS" else "RETAIN (No-Op)"
                    if c1_status != "PASS":
                        detail = f"Valid behavior ({c1_status})"
                else:
                    c4_status = f"FAIL ({passed_n}/{total_n})"
                    c5_gate = "DROP"
                    detail = f"Test mismatch: {t_st}"

        entry = {
            "sample": b_name,
            "source": src_name,
            "method": method,
            "c1_rule": c1_rule,
            "c1_diff": c1_status,
            "c2_rule": c2_rule,
            "c2_build_elf": c2_status,
            "c3_stability": c3_status,
            "c4_functional": c4_status,
            "c5_gate": c5_gate,
            "detail": detail,
        }
        checklist.append(entry)
        if on_item:
            on_item(entry)

    fieldnames = ["sample", "source", "method", "c1_rule", "c1_diff", "c2_rule", "c2_build_elf", "c3_stability", "c4_functional", "c5_gate", "detail"]
    for td in [results_dir, date_res_dir]:
        out_csv = os.path.join(td, "phase2_checklist.csv")
        try:
            with open(out_csv, "w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=fieldnames)
                writer.writeheader()
                writer.writerows(checklist)
        except Exception:
            pass

    return checklist
