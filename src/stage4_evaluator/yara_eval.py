"""
yara_eval.py: Offline signature rule detector harness.
Evaluates compiled binaries against strict (AND) and loose (OR) signature rules
to empirically test the OR-logic flaw highlighted in the academic critique of Coppolino et al. (2026).
Features native fallback scanning if the system 'yara' CLI is not installed.
"""
import os
import csv
import subprocess

SKIP_EXTS = (".csv", ".json", ".jsonl", ".yar", ".gitkeep", ".log", ".md", ".txt", ".png")

SAMPLE_YARA_RULES = """
rule Detect_Calcolatrice_Strict {
    meta:
        description = "Detects calcolatrice signature strings (AND logic)"
        mode = "STRICT"
    strings:
        $s1 = "=== Calcolatrice ===" ascii
        $s2 = "1. Addizione" ascii
        $s3 = "2. Sottrazione" ascii
        $s4 = "Risultato:" ascii
    condition:
        all of them
}

rule Paper_OR_Calcolatrice_Critique {
    meta:
        description = "Demonstrates author's flawed OR logic in KBS 2026 paper"
        mode = "OR_CRITIQUE"
    strings:
        $s1 = "Addizione" ascii
        $s2 = "Sottrazione" ascii
        $s3 = "Moltiplicazione" ascii
        $s4 = "Divisione" ascii
        $s5 = "Potenza" ascii
    condition:
        1 of them
}

rule Detect_Crypto_AES_Strict {
    meta:
        description = "Detects AES file processor artifacts (AND/multi logic)"
        mode = "STRICT"
    strings:
        $c1 = "Salted__" ascii
        $c2 = "EVP_aes_256_cbc" ascii
        $c3 = "Errore" ascii
    condition:
        all of them
}

rule Paper_OR_Crypto_AES_Critique {
    meta:
        description = "OR logic signature rule for crypto_aes"
        mode = "OR_CRITIQUE"
    strings:
        $c1 = "Salted__" ascii
        $c2 = "EVP_aes_256_cbc" ascii
        $c3 = "EVP_BytesToKey" ascii
    condition:
        1 of them
}

rule Detect_RestAPI_Strict {
    meta:
        description = "Detects rest_api endpoints & microhttpd artifacts (AND logic)"
        mode = "STRICT"
    strings:
        $r1 = "/items" ascii
        $r2 = "Item added" ascii
        $r3 = "Item deleted" ascii
    condition:
        all of them
}

rule Paper_OR_RestAPI_Critique {
    meta:
        description = "OR logic signature rule for rest_api"
        mode = "OR_CRITIQUE"
    strings:
        $r1 = "/items" ascii
        $r2 = "MHD_start_daemon" ascii
        $r3 = "Item not found" ascii
    condition:
        1 of them
}

rule Detect_Algorithms_Strict {
    meta:
        description = "Detects algorithms benchmark output strings"
        mode = "STRICT"
    strings:
        $a1 = "Fibonacci(10)" ascii
        $a2 = "Sorted array:" ascii
        $a3 = "Factorial(6)" ascii
    condition:
        all of them
}
"""

RULES_DEF = [
    {
        "name": "Detect_Calcolatrice_Strict",
        "source": "calcolatrice",
        "mode": "STRICT",
        "strings": [b"=== Calcolatrice ===", b"1. Addizione", b"2. Sottrazione", b"Risultato:"],
        "logic": "ALL"
    },
    {
        "name": "Paper_OR_Calcolatrice_Critique",
        "source": "calcolatrice",
        "mode": "OR_CRITIQUE",
        "strings": [b"Addizione", b"Sottrazione", b"Moltiplicazione", b"Divisione", b"Potenza"],
        "logic": "ANY"
    },
    {
        "name": "Detect_Crypto_AES_Strict",
        "source": "crypto_aes",
        "mode": "STRICT",
        "strings": [b"Salted__", b"EVP_aes_256_cbc", b"Errore"],
        "logic": "ALL"
    },
    {
        "name": "Paper_OR_Crypto_AES_Critique",
        "source": "crypto_aes",
        "mode": "OR_CRITIQUE",
        "strings": [b"Salted__", b"EVP_aes_256_cbc", b"EVP_BytesToKey"],
        "logic": "ANY"
    },
    {
        "name": "Detect_RestAPI_Strict",
        "source": "rest_api",
        "mode": "STRICT",
        "strings": [b"/items", b"Item added", b"Item deleted"],
        "logic": "ALL"
    },
    {
        "name": "Paper_OR_RestAPI_Critique",
        "source": "rest_api",
        "mode": "OR_CRITIQUE",
        "strings": [b"/items", b"MHD_start_daemon", b"Item not found"],
        "logic": "ANY"
    },
    {
        "name": "Detect_Algorithms_Strict",
        "source": "algorithms",
        "mode": "STRICT",
        "strings": [b"Fibonacci(10)", b"Sorted array:", b"Factorial(6)"],
        "logic": "ALL"
    }
]


def scan_native(binary_path: str) -> tuple:
    """Fallback scanner reading binary bytes directly without external dependencies."""
    matched = []
    matched_strings = 0
    try:
        with open(binary_path, "rb") as f:
            data = f.read()

        for r in RULES_DEF:
            hits = sum(1 for s in r["strings"] if s in data)
            if r["logic"] == "ALL" and hits == len(r["strings"]):
                matched.append(r["name"])
                matched_strings += hits
            elif r["logic"] == "ANY" and hits >= 1:
                matched.append(r["name"])
                matched_strings += hits
    except Exception:
        pass
    return matched, matched_strings


def evaluate_yara(binaries_dir: str, results_dir: str, date_str: str = None) -> list:
    """Run offline signature detector harness on all compiled binaries recursively and archive by date."""
    import glob
    from datetime import datetime
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    date_res_dir = os.path.join(results_dir, date_str)
    os.makedirs(results_dir, exist_ok=True)
    os.makedirs(date_res_dir, exist_ok=True)

    rule_file = os.path.join(results_dir, "benchmark_rules.yar")
    with open(rule_file, "w", encoding="utf-8") as f:
        f.write(SAMPLE_YARA_RULES)

    records = []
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

    strict_names = {r["name"] for r in RULES_DEF if r["mode"] == "STRICT"}
    or_names = {r["name"] for r in RULES_DEF if r["mode"] == "OR_CRITIQUE"}

    for b, bin_path in bin_targets:
        matched_rules = []
        matched_str_cnt = 0
        try:
            res = subprocess.run(["yara", "-m", rule_file, bin_path], capture_output=True, text=True, timeout=10)
            if res.returncode == 0:
                matched_rules = [line.split()[0] for line in res.stdout.splitlines() if line.strip()]
                _, matched_str_cnt = scan_native(bin_path)
            else:
                matched_rules, matched_str_cnt = scan_native(bin_path)
        except Exception:
            matched_rules, matched_str_cnt = scan_native(bin_path)

        strict_hit = any(r in strict_names for r in matched_rules)
        or_hit = any(r in or_names for r in matched_rules)
        is_detected = len(matched_rules) > 0

        records.append({
            "binary": b,
            "source": b.split("__")[0],
            "detected": is_detected,
            "strict_detected": strict_hit,
            "or_critique_detected": or_hit,
            "matched_rules_count": len(matched_rules),
            "matched_strings_count": matched_str_cnt,
            "matched_rules": ";".join(matched_rules)
        })

    fieldnames = [
        "binary", "source", "detected", "strict_detected",
        "or_critique_detected", "matched_rules_count",
        "matched_strings_count", "matched_rules"
    ]
    for target_dir in [results_dir, date_res_dir]:
        out_csv = os.path.join(target_dir, "yara_detection.csv")
        try:
            with open(out_csv, "w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=fieldnames)
                writer.writeheader()
                writer.writerows(records)
        except Exception:
            pass

    print(f"[YARA] Evaluated {len(records)} binaries (Strict + OR critique). Reports -> {results_dir}/yara_detection.csv & {date_res_dir}/")
    return records
