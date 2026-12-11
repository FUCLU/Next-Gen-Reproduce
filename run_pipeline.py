#!/usr/bin/env python3
"""
run_pipeline.py: Scriptable master runner for Next-Gen Metamorphism.
Fully synchronized with cli.py engine, configuration, and Rich output aesthetic.
"""
import os
import sys
import argparse

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, BASE_DIR)

from cli import (
    cmd_status, cmd_flow, cmd_benchmarks, cmd_inspect,
    cmd_baselines, cmd_binary_llm, cmd_generate, cmd_resume,
    cmd_validate, cmd_analyze, cmd_evaluate, cmd_report, cmd_sync, cmd_interactive,
)


def main():
    parser = argparse.ArgumentParser(
        description="Next-Gen Metamorphism Pipeline Runner (Batch / Non-Interactive)",
        formatter_class=argparse.RawTextHelpFormatter
    )
    parser.add_argument(
        "--step",
        choices=["status", "flow", "benchmarks", "inspect", "baselines", "bin-llm", "generate", "resume", "validate", "analyze", "evaluate", "report", "sync", "traditional", "all"],
        default="status",
        help="Pipeline phase to execute (default: status)\n"
             "  status      : View system & research phase dashboard\n"
             "  flow        : View 2D dataflow diagram & paper methodology explanations\n"
             "  benchmarks  : View C benchmark profiles, test contracts & 5 focus strategies\n"
             "  inspect     : Inspect sample-level code diff, Phase 2 gate, metrics & YARA\n"
             "  generate    : Phase 1a - LLM Metamorphic variant generation (Source-level)\n"
             "  bin-llm     : Phase 1b - Exploratory Binary-Level LLM Mutation (Kaggle GPU / Local)\n"
             "  baselines   : Phase 1c - Non-LLM Traditional Baselines (Compiler Flags + MetaMe)\n"
             "  resume      : Inspect interrupted stage (1a..4 / Kaggle) & continue pipeline\n"
             "  validate    : Phase 2  - Method-specific checklist, compile & functional testing\n"
             "  analyze     : Phase 3  - Radare2 metrics & strace syscalls\n"
             "  evaluate    : Phase 4  - Euclidean divergence, charts & YARA report\n"
             "  report      : View comprehensive evaluation summary (completed vs unrun)\n"
             "  sync        : Commit & push local repo changes to GitHub remote\n"
             "  traditional : Run full non-LLM baseline pipeline (baselines -> validate -> analyze -> evaluate)\n"
             "  all         : Run baselines + LLM generate -> validate -> analyze -> evaluate"
    )
    parser.add_argument(
        "--targets",
        choices=["paper_core", "all"],
        default="paper_core",
        help="Benchmark target set for baselines (default: paper_core)"
    )
    parser.add_argument(
        "--snapshot",
        help="Archive snapshot folder name, index (#), 'latest', or 'current' for --step report"
    )
    parser.add_argument(
        "--batch",
        action="store_true",
        help="Exit after step finishes without opening the interactive REPL"
    )
    args = parser.parse_args()

    if args.step == "status":
        cmd_status()
    elif args.step == "flow":
        cmd_flow()
    elif args.step == "benchmarks":
        cmd_benchmarks()
    elif args.step == "inspect":
        cmd_inspect(interactive=(not args.batch))
    elif args.step == "baselines":
        cmd_baselines(auto_confirm=True, target_mode=args.targets)
    elif args.step == "bin-llm":
        cmd_binary_llm(auto_confirm=True, target_mode=args.targets)
    elif args.step == "generate":
        cmd_generate()
    elif args.step == "resume":
        cmd_resume()
    elif args.step == "validate":
        cmd_validate(auto_confirm=True)
    elif args.step == "analyze":
        cmd_analyze(auto_confirm=True)
    elif args.step == "evaluate":
        cmd_evaluate(auto_confirm=True)
    elif args.step == "report":
        cmd_report(
            snapshot=args.snapshot,
            interactive=(not args.batch and not args.snapshot and sys.stdin.isatty()),
        )
    elif args.step == "sync":
        cmd_sync()
    elif args.step == "traditional":
        if cmd_baselines(auto_confirm=True, target_mode=args.targets):
            if cmd_validate(auto_confirm=True) and cmd_analyze(auto_confirm=True):
                if cmd_evaluate(auto_confirm=True):
                    cmd_report()
    elif args.step == "all":
        cmd_baselines(auto_confirm=True, target_mode=args.targets)
        if cmd_generate():
            if cmd_validate(auto_confirm=True) and cmd_analyze(auto_confirm=True):
                if cmd_evaluate(auto_confirm=True):
                    cmd_report()

    if not args.batch:
        try:
            cmd_interactive()
        except (KeyboardInterrupt, EOFError):
            pass


if __name__ == "__main__":
    main()
