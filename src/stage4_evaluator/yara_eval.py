"""
yara_eval.py: Offline YARA rule evaluator.
Evaluates binary against signature rules and explicitly tests the
OR-logic flaw highlighted in the academic critique.
"""
import os
import csv
import subprocess

SAMPLE_YARA_RULES = """
rule Detect_Calcolatrice_Basic {
    meta:
        description = "Detects calcolatrice strings"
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
        description = "Demonstrates author's OR logic vs strict AND logic"
    strings:
        $s1 = "Addizione" ascii
        $s2 = "Sottrazione" ascii
        $s3 = "Moltiplicazione" ascii
        $s4 = "Divisione" ascii
        $s5 = "Potenza" ascii
    condition:
        // Author's paper used OR logic across patterns:
        // Even if 1 or 2 strings are evaded, ANY match triggers detected = true
        1 of them
}
"""


def evaluate_yara(binaries_dir: str, results_dir: str) -> list:
    """Run YARA rules on compiled binaries and report detection results."""
    os.makedirs(results_dir, exist_ok=True)
    rule_file = os.path.join(results_dir, "benchmark_rules.yar")
    with open(rule_file, "w", encoding="utf-8") as f:
        f.write(SAMPLE_YARA_RULES)

    records = []
    bin_files = sorted([f for f in os.listdir(binaries_dir) if not f.endswith(".csv") and not f.endswith(".json") and not f.endswith(".yar")])

    for b in bin_files:
        bin_path = os.path.join(binaries_dir, b)
        if not os.path.isfile(bin_path):
            continue

        try:
            res = subprocess.run(["yara", "-m", rule_file, bin_path], capture_output=True, text=True, timeout=10)
            matched_rules = [line.split()[0] for line in res.stdout.splitlines() if line.strip()]
            is_detected = len(matched_rules) > 0
        except Exception:
            # If YARA tool not found, record skipped
            matched_rules = ["yara_not_installed"]
            is_detected = False

        records.append({
            "binary": b,
            "detected": is_detected,
            "matched_rules_count": len(matched_rules),
            "matched_rules": ";".join(matched_rules)
        })

    out_csv = os.path.join(results_dir, "yara_detection.csv")
    with open(out_csv, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=["binary", "detected", "matched_rules_count", "matched_rules"])
        writer.writeheader()
        writer.writerows(records)

    print(f"[YARA] Evaluated {len(records)} binaries. Report -> {out_csv}")
    return records
