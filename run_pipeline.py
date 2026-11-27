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
    cmd_status, cmd_generate, cmd_validate,
    cmd_analyze, cmd_evaluate, cmd_interactive,
    get_all_variant_files
)


def main():
    parser = argparse.ArgumentParser(
        description="Next-Gen Metamorphism Pipeline Runner (Batch / Non-Interactive)",
        formatter_class=argparse.RawTextHelpFormatter
    )
    parser.add_argument(
        "--step",
        choices=["status", "generate", "validate", "analyze", "evaluate", "all"],
        default="status",
        help="Pipeline phase to execute (default: status)\n"
             "  status   : View system & research phase dashboard\n"
             "  generate : Phase 1 - Metamorphic variant generation\n"
             "  validate : Phase 2 - GCC -O2 & functional testing\n"
             "  analyze  : Phase 3 - Radare2 metrics & strace syscalls\n"
             "  evaluate : Phase 4 - Euclidean divergence & YARA report\n"
             "  all      : Execute 1 ➔ 2 ➔ 3 ➔ 4 sequentially"
    )
    args = parser.parse_args()

    if args.step == "status":
        cmd_status()
    elif args.step == "generate":
        cmd_generate()
    elif args.step == "validate":
        cmd_validate()
    elif args.step == "analyze":
        cmd_analyze()
    elif args.step == "evaluate":
        cmd_evaluate()
    elif args.step == "all":
        cmd_generate()
        var_files = get_all_variant_files()
        if not var_files:
            print("\n[!] Tạm dừng pipeline: Stage 1 chưa có biến thể trong variants/.")
            print("[!] Vui lòng hoàn thành Stage 1 trên Kaggle và kéo biến thể về trước khi chạy Stage 2, 3, 4.")
        else:
            cmd_validate()
            cmd_analyze()
            cmd_evaluate()
            cmd_status()

    # Tự động duy trì phiên làm việc tương tác (REPL) cho người dùng
    try:
        cmd_interactive()
    except (KeyboardInterrupt, EOFError):
        pass


if __name__ == "__main__":
    main()
