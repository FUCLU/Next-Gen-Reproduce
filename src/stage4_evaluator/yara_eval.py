"""
yara_eval.py: Offline signature rule detector harness.
Evaluates compiled binaries against signature rules and explicitly tests the
OR-logic flaw highlighted in the academic critique.
Features native fallback scanning if the system 'yara' CLI is not installed.
"""
import os
import csv
import re
import subprocess

SAMPLE_YARA_RULES = """
rule Detect_Calcolatrice_Basic {
    meta:
        description = "Detects calcolatrice signature strings (AND logic)"
    strings:
        $s1 = "=== Calcolatrice ===" ascii
        $s2 = "1. Addizione" ascii
        $s3 = "2. Sottrazione" ascii
        $s4 = "Risultato:" ascii
    condition:
        all of them
}

rule Paper_OR_Logic_Critique {
    meta:
        description = "Demonstrates author's flawed OR logic in KBS 2026 paper"
    strings:
        $s1 = "Addizione" ascii
        $s2 = "Sottrazione" ascii
        $s3 = "Moltiplicazione" ascii
        $s4 = "Divisione" ascii
        $s5 = "Potenza" ascii
    condition:
        1 of them
}

rule Detect_Crypto_AES_Constants {
    meta:
        description = "Detects AES constants and key expansion artifacts"
    strings:
        $c1 = "AES-128" ascii
        $c2 = "Ciphertext" ascii
        $c3 = "Plaintext" ascii
    condition:
        2 of them
}
"""

# Native python rule definitions for 100% offline self-contained execution
RULES_DEF = [
    {
        "name": "Detect_Calcolatrice_Basic",
        "strings": [b"=== Calcolatrice ===", b"1. Addizione", b"2. Sottrazione", b"Risultato:"],
        "logic": "ALL"
    },
    {
        "name": "Paper_OR_Logic_Critique",
        "strings": [b"Addizione", b"Sottrazione", b"Moltiplicazione", b"Divisione", b"Potenza"],
        "logic": "ANY"
    },
    {
        "name": "Detect_Crypto_AES_Constants",
        "strings": [b"AES-128", b"Ciphertext", b"Plaintext"],
        "logic": "COUNT_2"
    }
]


def scan_native(binary_path: str) -> list:
    """Fallback scanner reading binary bytes directly without external dependencies."""
    matched = []
    try:
        with open(binary_path, "rb") as f:
            data = f.read()

        for r in RULES_DEF:
            hits = sum(1 for s in r["strings"] if s in data)
            if r["logic"] == "ALL" and hits == len(r["strings"]):
                matched.append(r["name"])
            elif r["logic"] == "ANY" and hits >= 1:
                matched.append(r["name"])
            elif r["logic"] == "COUNT_2" and hits >= 2:
                matched.append(r["name"])
    except Exception:
        pass
    return matched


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
    for f in sorted(glob.glob(os.path.join(binaries_dir, "**", "*"), recursive=True)):
        if not os.path.isfile(f) or f.endswith((".csv", ".json", ".yar", ".gitkeep", ".log")):
            continue
        b = os.path.basename(f)
        if b.startswith(".") or b in seen:
            continue
        seen.add(b)
        bin_targets.append((b, f))

    for b, bin_path in bin_targets:
        matched_rules = []
        # 1. Try external YARA binary if present
        try:
            res = subprocess.run(["yara", "-m", rule_file, bin_path], capture_output=True, text=True, timeout=10)
            if res.returncode == 0:
                matched_rules = [line.split()[0] for line in res.stdout.splitlines() if line.strip()]
            else:
                matched_rules = scan_native(bin_path)
        except Exception:
            # 2. Seamless native python byte scanning fallback
            matched_rules = scan_native(bin_path)

        is_detected = len(matched_rules) > 0
        records.append({
            "binary": b,
            "detected": is_detected,
            "matched_rules_count": len(matched_rules),
            "matched_rules": ";".join(matched_rules)
        })

    for target_dir in [results_dir, date_res_dir]:
        out_csv = os.path.join(target_dir, "yara_detection.csv")
        try:
            with open(out_csv, "w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=["binary", "detected", "matched_rules_count", "matched_rules"])
                writer.writeheader()
                writer.writerows(records)
        except Exception:
            pass

    print(f"[YARA] Evaluated {len(records)} binaries. Reports -> {results_dir}/yara_detection.csv & {date_res_dir}/")
    return records
