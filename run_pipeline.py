#!/usr/bin/env python3
"""
run_pipeline.py: Master CLI orchestration script for Next-Gen.
Coordinates the 4 phases:
  Phase 1: Generation (LLM prompt & code mutation)
  Phase 2: Validation (GCC -O2 compilation & test suite verification)
  Phase 3: Analysis (Radare2 8 metrics & strace syscalls)
  Phase 4: Evaluation (Euclidean divergence, YARA evasion & report)
"""
import os
import sys
import argparse

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, BASE_DIR)

SOURCE_DIR = os.path.join(BASE_DIR, "source")
VARIANTS_DIR = os.path.join(BASE_DIR, "variants")
BINARIES_DIR = os.path.join(BASE_DIR, "binaries")
TESTS_DIR = os.path.join(BASE_DIR, "tests")
RESULTS_DIR = os.path.join(BASE_DIR, "results")


def show_status():
    """Print current counts across all workspace directories."""
    print("=" * 65)
    print("        NEXT-GEN METAMORPHISM FRAMEWORK STATUS")
    print("=" * 65)
    sources = [f for f in os.listdir(SOURCE_DIR) if f.endswith(".c")] if os.path.exists(SOURCE_DIR) else []
    variants = [f for f in os.listdir(VARIANTS_DIR) if f.endswith(".c")] if os.path.exists(VARIANTS_DIR) else []
    binaries = [f for f in os.listdir(BINARIES_DIR) if os.path.isfile(os.path.join(BINARIES_DIR, f)) and not f.endswith((".csv", ".json"))] if os.path.exists(BINARIES_DIR) else []
    results = os.listdir(RESULTS_DIR) if os.path.exists(RESULTS_DIR) else []

    print(f"  [+] source/   : {len(sources)} benchmark C files (Original inputs)")
    print(f"  [+] tests/    : {len(os.listdir(TESTS_DIR)) if os.path.exists(TESTS_DIR) else 0} test suite JSONs (Validation rules)")
    print(f"  [*] variants/ : {len(variants)} LLM-generated variants (EMPTY - waiting for LLM)")
    print(f"  [*] binaries/ : {len(binaries)} compiled ELF binaries (EMPTY - waiting for compiler)")
    print(f"  [*] results/  : {len(results)} output reports / CSVs (EMPTY - waiting for run)")
    print("=" * 65)


def run_stage_validate():
    from src.stage2_validator.compiler import compile_all
    from src.stage2_validator.tester import test_all_binaries
    print("\n>>> [STAGE 2] VALIDATION: Compiling with GCC -O2...")
    compile_all(SOURCE_DIR, VARIANTS_DIR, BINARIES_DIR, RESULTS_DIR)
    print("\n>>> [STAGE 2] VALIDATION: Running Functional Equivalence Tests...")
    test_all_binaries(BINARIES_DIR, TESTS_DIR, RESULTS_DIR)


def run_stage_analyze():
    from src.stage3_analyzer.metrics_r2 import analyze_all_binaries
    from src.stage3_analyzer.tracer_strace import trace_all_binaries
    meta_path = os.path.join(VARIANTS_DIR, "metadata.jsonl")
    print("\n>>> [STAGE 3] ANALYSIS: Extracting 8 Metrics via Radare2...")
    analyze_all_binaries(BINARIES_DIR, RESULTS_DIR, meta_path)
    print("\n>>> [STAGE 3] ANALYSIS: Tracing Syscalls via strace...")
    trace_all_binaries(BINARIES_DIR, RESULTS_DIR)


def run_stage_evaluate():
    from src.stage4_evaluator.distance import compute_distances
    from src.stage4_evaluator.yara_eval import evaluate_yara
    from src.stage4_evaluator.reporter import generate_summary
    metrics_csv = os.path.join(RESULTS_DIR, "metrics.csv")
    dist_csv = os.path.join(RESULTS_DIR, "distance_matrix.csv")
    summary_md = os.path.join(RESULTS_DIR, "FINAL_SUMMARY.md")

    print("\n>>> [STAGE 4] EVALUATION: Computing Distance Divergence Matrices...")
    compute_distances(metrics_csv, dist_csv)
    print("\n>>> [STAGE 4] EVALUATION: Testing Offline YARA Rule Evasion...")
    evaluate_yara(BINARIES_DIR, RESULTS_DIR)
    print("\n>>> [STAGE 4] EVALUATION: Generating Final Summary Report...")
    generate_summary(RESULTS_DIR, summary_md)


def main():
    parser = argparse.ArgumentParser(description="Next-Gen Metamorphism Pipeline Runner")
    parser.add_argument("--step", choices=["status", "validate", "analyze", "evaluate", "all"], default="status",
                        help="Pipeline phase to execute (default: status)")
    args = parser.parse_args()

    if args.step == "status":
        show_status()
    elif args.step == "validate":
        run_stage_validate()
    elif args.step == "analyze":
        run_stage_analyze()
    elif args.step == "evaluate":
        run_stage_evaluate()
    elif args.step == "all":
        run_stage_validate()
        run_stage_analyze()
        run_stage_evaluate()
        show_status()


if __name__ == "__main__":
    main()
