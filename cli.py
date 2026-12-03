#!/usr/bin/env python3
"""
Next-Gen Metamorphism Framework CLI
Engineered with Claude Code & Antigravity (AGY) aesthetic.
"""
import os
import re
import sys
import glob
import json
import time
import shutil
import argparse
import subprocess
from typing import Optional, List

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, BASE_DIR)

try:
    from rich.console import Console
    from rich.panel import Panel
    from rich.table import Table
    from rich.text import Text
    from rich.prompt import Prompt, Confirm
    from rich import box
    from rich.align import Align
    from rich.rule import Rule
    from rich.progress import Progress, SpinnerColumn, TextColumn, BarColumn, TimeRemainingColumn
except ImportError:
    subprocess.run([sys.executable, "-m", "pip", "install", "rich", "kaggle", "six", "requests", "numpy", "pandas", "r2pipe", "tqdm"], check=True)
    from rich.console import Console
    from rich.panel import Panel
    from rich.table import Table
    from rich.text import Text
    from rich.prompt import Prompt, Confirm
    from rich import box
    from rich.align import Align
    from rich.rule import Rule
    from rich.progress import Progress, SpinnerColumn, TextColumn, BarColumn, TimeRemainingColumn

console = Console()

# File paths
CONFIG_PATH = os.path.join(BASE_DIR, "config.json")
SOURCE_DIR = os.path.join(BASE_DIR, "source")
PROMPTS_DIR = os.path.join(BASE_DIR, "prompts")
VARIANTS_DIR = os.path.join(BASE_DIR, "variants")
BINARIES_DIR = os.path.join(BASE_DIR, "binaries")
TESTS_DIR = os.path.join(BASE_DIR, "tests")
RESULTS_DIR = os.path.join(BASE_DIR, "results")
NOTEBOOKS_DIR = os.path.join(BASE_DIR, "notebooks")
KERNEL_META = os.path.join(NOTEBOOKS_DIR, "kernel-metadata.json")


def get_all_variant_files() -> List[str]:
    """Retrieve all .c variant files recursively from VARIANTS_DIR (prefer flat/newest copy)."""
    if not os.path.exists(VARIANTS_DIR):
        return []
    all_c = glob.glob(os.path.join(VARIANTS_DIR, "**", "*.c"), recursive=True)
    all_c.sort(key=lambda p: (0 if os.path.dirname(os.path.abspath(p)) == os.path.abspath(VARIANTS_DIR) else 1, -os.path.getmtime(p), p))
    seen = set()
    result = []
    for f in all_c:
        b = os.path.basename(f)
        if "__f" in b and b not in seen:
            seen.add(b)
            result.append(f)
    return sorted(result, key=lambda p: os.path.basename(p))


def get_all_binary_files() -> List[str]:
    """Retrieve compiled executable binaries from BINARIES_DIR (prefer flat/newest copy)."""
    if not os.path.exists(BINARIES_DIR):
        return []
    skip_exts = (".csv", ".json", ".jsonl", ".gitkeep", ".yar", ".log", ".md", ".txt", ".png")
    all_bins = glob.glob(os.path.join(BINARIES_DIR, "**", "*"), recursive=True)
    all_bins.sort(key=lambda p: (0 if os.path.dirname(os.path.abspath(p)) == os.path.abspath(BINARIES_DIR) else 1, -os.path.getmtime(p) if os.path.isfile(p) else 0, p))
    seen = set()
    result = []
    for f in all_bins:
        if not os.path.isfile(f) or f.endswith(skip_exts):
            continue
        b = os.path.basename(f)
        if not b.startswith(".") and b not in seen:
            seen.add(b)
            result.append(f)
    return sorted(result, key=lambda p: os.path.basename(p))


def load_config() -> dict:
    """Load configuration from config.json with robust defaults."""
    default_cfg = {
        "kaggle": {
            "username": "luhngfuc",
            "key": ""
        },
        "engine": "kaggle_gpu",  # 'kaggle_gpu' or 'commercial_api'
        "model": "qwen2.5-coder:7b",
        "api_provider": "openrouter",  # 'openrouter', 'openai', 'anthropic', 'gemini'
        "api_key": "",
        "prompt_profile": "codegenome",  # 'codegenome' or 'cot_strict'
        "seeds": [42, 100, 202, 303, 404]
    }
    if os.path.exists(CONFIG_PATH):
        try:
            with open(CONFIG_PATH, "r", encoding="utf-8") as f:
                saved = json.load(f)
                default_cfg.update(saved)
        except Exception:
            pass
    return default_cfg


def save_config(cfg: dict):
    """Save configuration to config.json (ignored by git)."""
    with open(CONFIG_PATH, "w", encoding="utf-8") as f:
        json.dump(cfg, f, indent=2)


def get_kaggle_cmd() -> list:
    """Return command list to invoke Kaggle CLI (supports virtualenv, python -m kaggle, or binary)."""
    import shutil
    k = shutil.which("kaggle")
    if k:
        return [k]
    scripts_k = os.path.join(os.path.dirname(sys.executable), "Scripts", "kaggle.exe")
    if os.path.exists(scripts_k):
        return [scripts_k]
    exe_k = os.path.join(os.path.dirname(sys.executable), "kaggle.exe")
    if os.path.exists(exe_k):
        return [exe_k]
    try:
        r = subprocess.run([sys.executable, "-m", "kaggle", "-v"], capture_output=True, text=True)
        if r.returncode == 0:
            return [sys.executable, "-m", "kaggle"]
    except Exception:
        pass
    return ["kaggle"]


def get_kaggle_env(cfg: dict = None) -> dict:
    """Ensure ~/.kaggle credentials exist and return os.environ supporting both New and Legacy Kaggle CLI."""
    if cfg is None:
        cfg = load_config()
    env = os.environ.copy()
    user = cfg.get("kaggle", {}).get("username", "")
    key = cfg.get("kaggle", {}).get("key", "").strip()
    if key:
        env["KAGGLE_API_TOKEN"] = key
        env["KAGGLE_KEY"] = key
        if user:
            env["KAGGLE_USERNAME"] = user
        try:
            k_dir = os.path.expanduser("~/.kaggle")
            os.makedirs(k_dir, exist_ok=True)
            # Legacy kaggle.json
            if user:
                k_file = os.path.join(k_dir, "kaggle.json")
                with open(k_file, "w", encoding="utf-8") as f:
                    json.dump({"username": user, "key": key}, f, indent=2)
                os.chmod(k_file, 0o600)
            # Modern Kaggle CLI access_token
            token_file = os.path.join(k_dir, "access_token")
            with open(token_file, "w", encoding="utf-8") as f:
                f.write(key)
            os.chmod(token_file, 0o600)
        except Exception:
            pass
    return env


def sync_kernel_metadata(cfg: dict = None) -> str:
    """Ensure kernel-metadata.json dynamically matches current Kaggle username and valid schema."""
    if cfg is None:
        cfg = load_config()
    user = cfg.get("kaggle", {}).get("username", "").strip() or "luhngfuc"
    kernel_id = f"{user}/nextgen-generator"

    os.makedirs(NOTEBOOKS_DIR, exist_ok=True)
    meta = {
        "id": kernel_id,
        "title": "nextgen-generator",
        "code_file": "kaggle_generator.ipynb",
        "language": "python",
        "kernel_type": "notebook",
        "is_private": True,
        "enable_gpu": True,
        "enable_tpu": False,
        "enable_internet": True,
        "dataset_sources": [],
        "competition_sources": [],
        "kernel_sources": [],
        "model_sources": []
    }

    if os.path.exists(KERNEL_META):
        try:
            with open(KERNEL_META, "r", encoding="utf-8") as f:
                loaded = json.load(f)
            loaded["id"] = kernel_id
            loaded["title"] = "nextgen-generator"
            for b_field in ["is_private", "enable_gpu", "enable_tpu", "enable_internet"]:
                if b_field in loaded and isinstance(loaded[b_field], str):
                    loaded[b_field] = (loaded[b_field].lower() == "true")
            meta.update(loaded)
            meta["id"] = kernel_id
            meta["title"] = "nextgen-generator"
        except Exception:
            pass

    with open(KERNEL_META, "w", encoding="utf-8") as f:
        json.dump(meta, f, indent=2)

    return kernel_id


def render_header():
    """Render authentic Claude Code ANSI Shadow block banner centered."""
    banner = """
███╗   ██╗███████╗██╗  ██╗████████╗       ██████╗ ███████╗███╗   ██╗
████╗  ██║██╔════╝╚██╗██╔╝╚══██╔══╝█████╗██╔════╝ ██╔════╝████╗  ██║
██╔██╗ ██║█████╗   ╚███╔╝    ██║   ╚════╝██║  ███╗█████╗  ██╔██╗ ██║
██║╚██╗██║██╔══╝   ██╔██╗    ██║         ██║   ██║██╔══╝  ██║╚██╗██║
██║ ╚████║███████╗██╔╝ ██╗   ██║         ╚██████╔╝███████╗██║ ╚████║
╚═╝  ╚═══╝╚══════╝╚═╝  ╚═╝   ╚═╝          ╚═════╝ ╚══════╝╚═╝  ╚═══╝

█▄ ▄█ █▀▀ ▀█▀ ▄▀█ █▄ ▄█ █▀█ █▀█ █▀█ █ █ █ █▀ █▄ ▄█
█ ▀ █ ██▄  █  █▀█ █ ▀ █ █▄█ █▀▄ █▀▀ █▀█ █ ▄█ █ ▀ █
""".strip("\n")

    rendered_banner = Text(banner, justify="center", style="bold cyan")
    console.print(Panel(
        Align.center(rendered_banner),
        box=box.ROUNDED,
        border_style="bright_cyan",
        padding=(0, 2)
    ))


def _read_csv_rows(path: str) -> List[dict]:
    import csv
    if not os.path.exists(path) or os.path.getsize(path) == 0:
        return []
    try:
        with open(path, "r", encoding="utf-8") as f:
            return list(csv.DictReader(f))
    except Exception:
        return []


def _read_jsonl_rows(path: str) -> List[dict]:
    if not os.path.exists(path) or os.path.getsize(path) == 0:
        return []
    rows = []
    try:
        with open(path, "r", encoding="utf-8") as f:
            for line in f:
                if line.strip():
                    rows.append(json.loads(line))
    except Exception:
        pass
    return rows


def cmd_status():
    """Render comprehensive, beautifully-styled system status dashboard synchronized with current pipeline."""
    render_header()
    cfg = load_config()

    # Section 1: Runtime Configuration
    info_table = Table(box=box.SIMPLE, show_header=False, padding=(0, 2))
    info_table.add_column("Key", style="dim cyan", width=22)
    info_table.add_column("Value", style="bold white")

    engine_badge = (
        "[bold green on #12281a] ☁ KAGGLE GPU T4 [/]"
        if cfg.get("engine") == "kaggle_gpu"
        else f"[bold magenta on #2a1428] ⚡ COMMERCIAL API ({cfg.get('api_provider', '').upper()}) [/]"
    )
    info_table.add_row("Execution Engine", engine_badge)
    info_table.add_row("Selected Model", f"[bold yellow]{cfg.get('model')}[/]")
    info_table.add_row("Active Kaggle User", f"[cyan]{cfg.get('kaggle', {}).get('username') or '[italic dim]Not set[/]'}[/]")
    k_has_key = bool(cfg.get("kaggle", {}).get("key"))
    info_table.add_row("Kaggle Auth Key", "[green]Configured (Protected)[/]" if k_has_key else "[red]Missing[/]")

    if cfg.get("engine") == "commercial_api":
        has_api_key = bool(cfg.get("api_key"))
        info_table.add_row("API Provider Key", "[green]Configured[/]" if has_api_key else "[red]Missing[/]")

    info_table.add_row("Random Seeds", f"[dim white]{cfg.get('seeds')}[/]")
    p_prof = cfg.get("prompt_profile", "codegenome")
    p_label = "[cyan]codegenome[/] [dim](Repo 5-Focus)[/]" if p_prof == "codegenome" else "[magenta]cot_strict[/] [dim](Paper CoT + Strict C99)[/]"
    info_table.add_row("Default Prompt", p_label)

    # Toolchain readiness check (WSL/Linux vs Windows)
    tools_chk = []
    for t_name, t_cmd in [("gcc", "gcc"), ("r2", "r2"), ("strace", "strace"), ("objdump", "objdump"), ("yara", "yara")]:
        ok_t = bool(shutil.which(t_cmd))
        tools_chk.append(f"[green]{t_name}[/]" if ok_t else f"[red]{t_name}[/]")
    try:
        from src.stage1_generator.traditional_baselines import is_metame_available
        tools_chk.append("[green]metame[/]" if is_metame_available() else "[yellow]metame[/]")
    except Exception:
        pass
    info_table.add_row("Toolchain", " | ".join(tools_chk))

    console.print(Panel(info_table, title="[bold]Active Environment[/]", box=box.ROUNDED, border_style="blue"))

    # Section 2: Current Full Pipeline Status (1a/1b/1c -> 2 -> 3 -> 4)
    variant_files = get_all_variant_files()
    binary_files = get_all_binary_files()
    n_var = len(variant_files)
    n_bin = len(binary_files)

    bin_names = [os.path.basename(b) for b in binary_files]
    n_orig = sum(1 for b in bin_names if "__ORIGINAL" in b)
    n_comp_flag = sum(1 for b in bin_names if "__compiler__" in b)
    n_metame = sum(1 for b in bin_names if "__metame__" in b)
    n_binllm_bin = sum(1 for b in bin_names if "__binllm__" in b)
    n_llmsrc_bin = sum(1 for b in bin_names if "__f" in b and "__compiler__" not in b and "__metame__" not in b and "__binllm__" not in b)

    trad_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "traditional_baselines.csv"))
    binllm_rows = _read_jsonl_rows(os.path.join(RESULTS_DIR, "binary_llm_patches.jsonl"))
    comp_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "compile_status.csv"))
    test_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "test_status.csv"))
    check_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "phase2_checklist.csv"))
    metric_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "metrics.csv"))
    strace_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "syscall_traces.csv"))
    dist_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "distance_matrix.csv"))
    yara_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "yara_detection.csv"))
    eval_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "consolidated_evaluation.csv"))
    has_summary = os.path.exists(os.path.join(RESULTS_DIR, "FINAL_SUMMARY.md"))

    pipe_table = Table(box=box.ROUNDED, header_style="bold cyan", border_style="dim", expand=True)
    pipe_table.add_column("Pipeline Step", style="bold white", width=23)
    pipe_table.add_column("Method & Tools", style="cyan", width=31)
    pipe_table.add_column("Key Artifacts", style="dim", width=26)
    pipe_table.add_column("Current Status", justify="center", width=24)

    # Phase 1a: LLM Source Generation
    st1a = f"[bold green]DONE ({n_var} .c)[/]" if n_var > 0 else "[dim]NOT RUN[/]"
    pipe_table.add_row(
        "1a · generate (LLM Src)",
        "LLM 5-Focus / Dual Profile (CoT)",
        "variants/**/*.c + metadata",
        st1a
    )

    # Phase 1b: Binary-Level LLM Mutation
    if binllm_rows:
        bl_ok = sum(1 for r in binllm_rows if r.get("success"))
        if bl_ok > 0:
            st1b = f"[bold green]PATCHED ({bl_ok}/{len(binllm_rows)})[/]"
        else:
            st1b = f"[yellow]0 PATCHED ({len(binllm_rows)} tried)[/]"
    elif n_binllm_bin > 0:
        st1b = f"[bold green]BUILT ({n_binllm_bin} bins)[/]"
    else:
        st1b = "[dim]NOT RUN[/]"
    pipe_table.add_row(
        "1b · bin-llm (ASM Patch)",
        "objdump + LLM + Keystone/rasm2",
        "*__binllm__* + patches.jsonl",
        st1b
    )

    # Phase 1c: Traditional Baselines
    if trad_rows:
        tr_ok = sum(1 for r in trad_rows if r.get("status") == "ok")
        tr_tot = len(trad_rows)
        st1c = f"[bold green]BUILT ({tr_ok}/{tr_tot} ok)[/]" if tr_ok == tr_tot else f"[yellow]PARTIAL ({tr_ok}/{tr_tot} ok)[/]"
    elif (n_comp_flag + n_metame) > 0:
        st1c = f"[bold green]BUILT ({n_comp_flag + n_metame} bins)[/]"
    else:
        st1c = "[dim]NOT RUN[/]"
    pipe_table.add_row(
        "1c · baselines (Trad.)",
        "GCC Flags (-O0..Os) + MetaMe",
        "*__compiler__/*__metame__",
        st1c
    )

    # Phase 2: Validation & Gate
    if check_rows:
        ret_n = sum(1 for r in check_rows if r.get("c5_gate") == "RETAIN")
        noop_n = sum(1 for r in check_rows if r.get("c5_gate") == "RETAIN (No-Op)")
        drop_n = sum(1 for r in check_rows if r.get("c5_gate") == "DROP")
        if drop_n == 0 and (ret_n + noop_n) > 0:
            st2 = f"[bold green]RETAIN {ret_n + noop_n}/{len(check_rows)}[/]" + (f" [dim]({noop_n} no-op)[/]" if noop_n else "")
        elif (ret_n + noop_n) > 0:
            st2 = f"[cyan]RETAIN {ret_n + noop_n} | [red]DROP {drop_n}[/]"
        else:
            st2 = f"[bold red]ALL DROPPED ({drop_n})[/]"
    elif test_rows:
        pass_n = sum(1 for r in test_rows if r.get("status") == "pass")
        st2 = f"[cyan]TESTED ({pass_n}/{len(test_rows)} pass)[/]"
    elif comp_rows:
        ok_c = sum(1 for r in comp_rows if r.get("status") == "ok")
        st2 = f"[yellow]COMPILED ({ok_c}/{len(comp_rows)})[/]"
    elif n_bin > 0:
        st2 = f"[bold yellow]NEEDS VALIDATE ({n_bin} bins)[/]"
    else:
        st2 = "[yellow]PENDING[/]"
    pipe_table.add_row(
        "2  · validate (Gate)",
        "GCC -O2, Test Suites & C1..C5",
        "phase2_checklist + test_status",
        st2
    )

    # Phase 3: Static & Dynamic Analysis
    if metric_rows and strace_rows:
        st3 = f"[bold green]EXTRACTED ({len(metric_rows)} r2 / {len(strace_rows)} strace)[/]"
    elif metric_rows or strace_rows:
        st3 = f"[yellow]PARTIAL ({len(metric_rows)} r2 / {len(strace_rows)} strace)[/]"
    else:
        st3 = "[yellow]PENDING[/]"
    pipe_table.add_row(
        "3  · analyze (Metrics)",
        "Radare2 (m1..m8) + strace 3-gram",
        "metrics.csv + syscall_traces",
        st3
    )

    # Phase 4: Evaluation & Reporting
    if has_summary and eval_rows:
        st4 = f"[bold green]READY ({len(eval_rows)} rows)[/]"
    elif has_summary or dist_rows or yara_rows:
        st4 = "[yellow]PARTIAL[/]"
    else:
        st4 = "[yellow]PENDING[/]"
    pipe_table.add_row(
        "4  · evaluate (Report)",
        "Euclidean, Charts & YARA (S/OR)",
        "FINAL_SUMMARY.md + CSVs",
        st4
    )

    console.print(Panel(pipe_table, title="[bold]Current Research Pipeline (Coppolino et al., KBS 2026)[/]", box=box.ROUNDED, border_style="cyan"))
    console.print(
        f"[dim]Binaries on disk ([bold white]{n_bin}[/]): "
        f"ORIGINAL=[cyan]{n_orig}[/] | LLM_SRC=[cyan]{n_llmsrc_bin}[/] | BIN_LLM=[cyan]{n_binllm_bin}[/] | "
        f"COMPILER_FLAG=[cyan]{n_comp_flag}[/] | METAME=[cyan]{n_metame}[/][/]"
    )
    console.print("[dim]Run [bold cyan]python cli.py[/] to enter interactive session, or [bold cyan]clean[/] to inspect & prune outputs.[/]\n")


def cmd_config(username: Optional[str] = None, key: Optional[str] = None):
    """Unified configuration for Engine (Kaggle GPU vs Commercial API), Model, and Credentials."""
    render_header()
    cfg = load_config()

    console.print("[bold cyan]Cấu Hình Môi Trường & Xác Thực (Environment & Credentials Setup)[/]\n")
    
    cur_engine = cfg.get("engine", "kaggle_gpu")
    cur_model = cfg.get("model", "qwen2.5-coder:7b")
    cur_k_user = cfg.get("kaggle", {}).get("username", "luhngfuc")
    has_k_key = bool(cfg.get("kaggle", {}).get("key"))
    cur_provider = cfg.get("api_provider", "openrouter")
    has_api_key = bool(cfg.get("api_key"))

    summary_tbl = Table(box=box.SIMPLE, show_header=False)
    summary_tbl.add_column("Key", style="dim cyan", width=20)
    summary_tbl.add_column("Value", style="bold white")
    summary_tbl.add_row("Current Engine", f"[bold green]{cur_engine}[/]")
    summary_tbl.add_row("Current Model", f"[bold yellow]{cur_model}[/]")
    if cur_engine == "kaggle_gpu":
        summary_tbl.add_row("Kaggle User", f"{cur_k_user} ({'[green]Key Configured[/]' if has_k_key else '[red]Key Missing[/]'})")
    else:
        summary_tbl.add_row("API Provider", f"{cur_provider.upper()} ({'[green]Key Configured[/]' if has_api_key else '[red]Key Missing[/]'})")
    console.print(Panel(summary_tbl, title="[bold]Hiện trạng môi trường[/]", box=box.ROUNDED, border_style="dim"))

    engine = Prompt.ask(
        "\nChọn Execution Engine ([dim]'back' để hủy[/])",
        choices=["kaggle_gpu", "commercial_api", "back"],
        default=cur_engine
    )
    if engine in ["back", "b"]:
        console.print("[yellow]Đã hủy. Quay lại menu chính...[/]")
        return
    cfg["engine"] = engine

    if engine == "kaggle_gpu":
        console.print("")
        console.print(Rule("[bold yellow]Kaggle GPU T4 & Ollama Setup[/]", align="left", style="yellow"))
        models = [
            "qwen2.5-coder:7b",
            "gemma3:12b",
            "deepseek-coder:6.7b",
            "codellama:7b",
            "custom",
            "back"
        ]
        chosen_m = Prompt.ask("Chọn Model trên Kaggle GPU", choices=models, default=cfg.get("model", "qwen2.5-coder:7b"))
        if chosen_m in ["back", "b"]:
            return
        if chosen_m == "custom":
            chosen_m = Prompt.ask("Nhập tên custom Ollama model")
        cfg["model"] = chosen_m

        # Kaggle Credentials
        k_user = username or Prompt.ask("Kaggle Username", default=cur_k_user)
        cfg["kaggle"]["username"] = k_user

        if has_k_key and not key:
            change_k = Confirm.ask(f"Tài khoản '{k_user}' đã có Key. Bạn có muốn đổi Key mới?", default=False)
        else:
            change_k = True

        k_key = key
        if change_k and not k_key:
            k_key = Prompt.ask("Nhập Kaggle API Key / Token", password=True)

        if k_key and k_key.lower() not in ["back", "b"]:
            cfg["kaggle"]["key"] = k_key.strip()

        # Save ~/.kaggle/kaggle.json & dynamically sync kernel-metadata.json
        get_kaggle_env(cfg)
        sync_kernel_metadata(cfg)

    else:
        console.print("")
        console.print(Rule("[bold magenta]Commercial LLM API Setup[/]", align="left", style="magenta"))
        provider = Prompt.ask("Chọn nhà cung cấp API", choices=["openrouter", "openai", "anthropic", "gemini", "back"], default=cur_provider)
        if provider in ["back", "b"]:
            return
        cfg["api_provider"] = provider

        default_models = {
            "openrouter": "anthropic/claude-3.5-sonnet",
            "openai": "gpt-4o-mini",
            "anthropic": "claude-3-5-sonnet-20241022",
            "gemini": "gemini-2.0-flash"
        }
        chosen_m = Prompt.ask("Model Identifier", default=default_models.get(provider, "gpt-4o-mini"))
        cfg["model"] = chosen_m

        if has_api_key and cur_provider == provider:
            change_api = Confirm.ask(f"Đã có Key cho {provider.upper()}. Bạn có muốn nhập Key mới?", default=False)
        else:
            change_api = True

        if change_api:
            api_token = Prompt.ask(f"Nhập {provider.upper()} API Key", password=True)
            if api_token and api_token.lower() not in ["back", "b"]:
                cfg["api_key"] = api_token.strip()

    cur_prof = cfg.get("prompt_profile", "codegenome")
    prof_choice = Prompt.ask(
        "\nChọn Default Prompt Profile ([cyan]codegenome[/] = Repo gốc 5-Focus | [magenta]cot_strict[/] = Paper CoT + Chặt C99)",
        choices=["codegenome", "cot_strict", "back"],
        default=cur_prof if cur_prof in ["codegenome", "cot_strict"] else "codegenome"
    )
    if prof_choice not in ["back", "b"]:
        cfg["prompt_profile"] = prof_choice

    save_config(cfg)
    console.print(f"\n[bold green]✔ Thiết lập thành công![/] Engine: [bold cyan]{cfg['engine']}[/] | Model: [bold yellow]{cfg['model']}[/] | Prompt: [magenta]{cfg.get('prompt_profile')}[/]\n")


def cmd_auth(username: Optional[str] = None, key: Optional[str] = None):
    """Alias pointing directly to the unified cmd_config."""
    cmd_config(username, key)


def _get_benchmark_sources() -> List[dict]:
    """Dynamically scan SOURCE_DIR, TESTS_DIR, and BINARIES_DIR for standalone C benchmarks."""
    if not os.path.exists(SOURCE_DIR):
        return []
    core_set = {"calcolatrice", "crypto_aes", "rest_api"}
    existing_bins = {os.path.basename(b) for b in get_all_binary_files()}
    items = []
    for fname in sorted(os.listdir(SOURCE_DIR)):
        if not fname.endswith(".c") or fname == "testapi.c":
            continue
        stem = fname[:-2]
        fpath = os.path.join(SOURCE_DIR, fname)
        test_json = os.path.join(TESTS_DIR, f"{stem}.json")
        if os.path.exists(test_json):
            try:
                with open(test_json, "r", encoding="utf-8") as tf:
                    n_cases = len(json.load(tf))
                test_info = f"{n_cases} cases (.json)"
            except Exception:
                test_info = "JSON test"
        elif stem == "crypto_aes":
            test_info = "3 cases (AES roundtrip)"
        elif stem == "rest_api":
            test_info = "6 cases (HTTP CRUD)"
        else:
            test_info = "Weak fallback"

        has_orig = (f"{stem}__ORIGINAL" in existing_bins) or (f"{stem}__ORIGINAL.exe" in existing_bins)
        items.append({
            "file": fname,
            "stem": stem,
            "size_bytes": os.path.getsize(fpath),
            "is_core": stem in core_set,
            "test_info": test_info,
            "has_orig": has_orig,
        })
    return items


def _get_prompt_focuses() -> List[tuple]:
    """Dynamically load focus strategies from prompts/focuses/codegenome.json."""
    found = []
    json_p = os.path.join(PROMPTS_DIR, "focuses", "codegenome.json")
    if os.path.exists(json_p):
        try:
            with open(json_p, "r", encoding="utf-8") as f:
                data = json.load(f)
            for fid, desc in data.items():
                found.append((str(fid), str(desc)))
        except Exception:
            pass
    found.sort(key=lambda x: (0, int(x[0])) if x[0].isdigit() else (1, x[0]))
    if not found:
        found = [
            ("1", "Change for->while loops, int->long variables, rename all variables"),
            ("2", "Use backward iteration, arrays instead of scalars, different math"),
            ("3", "Recursive approach, helper functions, reorganize computation"),
        ]
    return found


def _collect_prompts_payload() -> dict:
    """Recursively collect all prompt profiles, focuses, contracts, and schemas for Kaggle payload."""
    out = {}
    if not os.path.exists(PROMPTS_DIR):
        return out
    for root, _, files in os.walk(PROMPTS_DIR):
        if "__pycache__" in root:
            continue
        for fn in sorted(files):
            if fn.endswith((".txt", ".json", ".py")):
                full = os.path.join(root, fn)
                rel = os.path.relpath(full, PROMPTS_DIR).replace("\\", "/")
                with open(full, "r", encoding="utf-8") as pf:
                    out[rel] = pf.read()
    return out


def _parse_multi_selection(
    raw_input: str,
    items: List[str],
    core_items: Optional[List[str]] = None,
    alias_map: Optional[dict] = None,
) -> Optional[List[str]]:
    """
    Parse flexible list selection: '1,2,3', '1-3', 'all', 'paper_core', or item names.
    Returns None when user cancels ('0'/'back'/'b'), [] on invalid input, or ordered unique items.
    """
    cleaned = raw_input.strip()
    low = cleaned.lower()
    if low in ["back", "b", "0", "cancel", "q"]:
        return None
    if low in ["all", "*"]:
        return list(items)
    if low in ["paper_core", "core"] and core_items is not None:
        return list(core_items)

    tokens = [t.strip() for t in re.split(r"[,\s]+", cleaned) if t.strip()]
    if not tokens:
        return []

    selected: List[str] = []
    seen = set()

    def _add(val: str):
        if val not in seen:
            seen.add(val)
            selected.append(val)

    for tok in tokens:
        t_low = tok.lower()
        if t_low in ["all", "*"]:
            for it in items:
                _add(it)
            continue
        if t_low in ["paper_core", "core"] and core_items is not None:
            for it in core_items:
                _add(it)
            continue
        m_range = re.match(r"^(\d+)-(\d+)$", tok)
        if m_range:
            lo_idx, hi_idx = int(m_range.group(1)), int(m_range.group(2))
            if 1 <= lo_idx <= len(items) and 1 <= hi_idx <= len(items):
                step = 1 if lo_idx <= hi_idx else -1
                for idx in range(lo_idx, hi_idx + step, step):
                    _add(items[idx - 1])
                continue
            return []
        if tok.isdigit():
            idx = int(tok)
            if 1 <= idx <= len(items):
                _add(items[idx - 1])
                continue
            return []
        if tok in items:
            _add(tok)
            continue
        if alias_map and t_low in alias_map:
            _add(alias_map[t_low])
            continue
        return []

    return selected


def _prompt_benchmark_selection(
    table_title: str,
    default_choice: str = "paper_core",
    show_orig_col: bool = False,
) -> Optional[List[dict]]:
    """Render dynamic source benchmark table and let user select a single item or list (e.g. 1,2,3)."""
    benchmarks = _get_benchmark_sources()
    if not benchmarks:
        console.print(f"[bold red]✘ No standalone C benchmark files found in {SOURCE_DIR}![/]")
        return None

    tbl = Table(box=box.ROUNDED, title=f"[bold cyan]{table_title}[/]")
    tbl.add_column("STT", style="bold yellow", justify="center", width=4, no_wrap=True)
    tbl.add_column("Benchmark (.c)", style="bold white", no_wrap=True)
    tbl.add_column("Nhóm", justify="center", width=11, no_wrap=True)
    tbl.add_column("Test Suite", style="cyan")
    tbl.add_column("Size", justify="right", style="magenta", width=8, no_wrap=True)
    if show_orig_col:
        tbl.add_column("Original Bin", justify="center", width=13, no_wrap=True)

    for idx, bm in enumerate(benchmarks, 1):
        grp = "[green]Paper Core[/]" if bm["is_core"] else "[dim]Extra[/]"
        row = [str(idx), bm["file"], grp, bm["test_info"], _fmt_size(bm["size_bytes"])]
        if show_orig_col:
            row.append("[green]✔ Ready[/]" if bm["has_orig"] else "[yellow]Auto-compile[/]")
        tbl.add_row(*row)

    console.print(tbl)
    console.print(
        "[dim]Chọn nhanh: [bold cyan]paper_core[/] (3 bài paper) | [bold cyan]all[/] (tất cả) | "
        "hoặc nhập list STT/tên (vd: [bold yellow]1,2,3[/], [bold yellow]1-3[/], [bold yellow]calcolatrice,hello[/]) | [dim]0/back để hủy[/][/]"
    )

    files = [bm["file"] for bm in benchmarks]
    core_files = [bm["file"] for bm in benchmarks if bm["is_core"]]
    alias_map = {}
    for bm in benchmarks:
        alias_map[bm["file"].lower()] = bm["file"]
        alias_map[bm["stem"].lower()] = bm["file"]
    by_file = {bm["file"]: bm for bm in benchmarks}

    while True:
        raw = Prompt.ask("Chọn benchmark(s)", default=default_choice).strip()
        picked = _parse_multi_selection(raw, files, core_items=core_files, alias_map=alias_map)
        if picked is None:
            return None
        if picked:
            return [by_file[f] for f in picked]
        console.print(f"[bold red]✘ Lựa chọn không hợp lệ:[/] '{raw}'. Hãy nhập [yellow]1..{len(benchmarks)}[/], dạng list [yellow]1,2,3[/], [cyan]paper_core[/], [cyan]all[/], hoặc [dim]0[/].")


def cmd_generate():
    """Trigger generation via Kaggle GPU or Commercial API with full options and progress."""
    render_header()
    cfg = load_config()
    console.print(f"[bold cyan]Phase 1a: Source-Level Metamorphic Variant Generation[/]\n")

    # Step 1: Dynamic Benchmark Code Selection (supports list e.g. 1,2,3)
    picked_bms = _prompt_benchmark_selection(
        table_title="Available C Benchmarks (Input từ source/)",
        default_choice="paper_core",
        show_orig_col=False,
    )
    if not picked_bms:
        console.print("[yellow]Cancelled. Returning to main menu...[/]")
        return
    selected_files: List[str] = [bm["file"] for bm in picked_bms]

    # Step 2: Dynamic Focus Strategies Selection (supports list e.g. 1,2)
    focus_items = _get_prompt_focuses()
    f_tbl = Table(box=box.ROUNDED, title="[bold yellow]Focus Strategies (Loaded dynamically from prompts/)[/]")
    f_tbl.add_column("STT", style="bold cyan", justify="center", width=6)
    f_tbl.add_column("Focus ID", style="yellow", justify="center", width=10)
    f_tbl.add_column("Prompt Strategy", style="white")
    for idx, (fid, fdesc) in enumerate(focus_items, 1):
        f_tbl.add_row(str(idx), f"focus_{fid}", fdesc)
    console.print("")
    console.print(f_tbl)
    console.print("[dim]Chọn [bold cyan]all[/] hoặc nhập list (vd: [bold yellow]1,2[/], [bold yellow]1,3[/], [bold yellow]1-3[/]) | [dim]0/back để hủy[/][/]")

    focus_ids = [fid for fid, _ in focus_items]
    focus_alias = {f"focus_{fid}".lower(): fid for fid, _ in focus_items}
    focus_alias.update({f"f{fid}".lower(): fid for fid, _ in focus_items})
    while True:
        focus_choice = Prompt.ask("Chọn focus strategy", default="all").strip()
        picked_focus = _parse_multi_selection(focus_choice, focus_ids, alias_map=focus_alias)
        if picked_focus is None:
            return
        if picked_focus:
            selected_focuses = picked_focus
            break
        console.print(f"[bold red]✘ Focus không hợp lệ:[/] '{focus_choice}'.")

    # Step 3: Prompt Profile Selection (CodeGenome Repo vs Paper CoT + Strict vs Both)
    p_tbl = Table(box=box.ROUNDED, title="[bold magenta]Prompt Profiles (Hỗ Trợ Cả 2 Chuẩn)[/]")
    p_tbl.add_column("STT", style="bold cyan", justify="center", width=6)
    p_tbl.add_column("Profile", style="bold white", width=14)
    p_tbl.add_column("Mô Tả", style="white")
    p_tbl.add_row("1", "codegenome", "Prompt nguyên bản CodeGenome (agentic/merola, ngắn gọn)")
    p_tbl.add_row("2", "cot_strict", "Paper CoT (<think> từng bước) + khóa chuẩn C99/I/O/headers (file gắn hậu tố __cot.c)")
    p_tbl.add_row("both", "1,2 (cả 2)", "Chạy cả 2 profile để so sánh tỷ lệ đạt Phase 2 & độ lệch cấu trúc")
    console.print("")
    console.print(p_tbl)

    def_prof = cfg.get("prompt_profile", "codegenome")
    while True:
        prof_in = Prompt.ask("Chọn Prompt Profile ([dim]1/codegenome, 2/cot_strict, both, 0=hủy[/])", default=def_prof).strip().lower()
        if prof_in in ["0", "back", "b", "cancel"]:
            return
        if prof_in in ["1", "codegenome"]:
            selected_profiles = ["codegenome"]
            break
        if prof_in in ["2", "cot_strict", "cot"]:
            selected_profiles = ["cot_strict"]
            break
        if prof_in in ["both", "all", "1,2", "1 2", "1-2"]:
            selected_profiles = ["codegenome", "cot_strict"]
            break
        console.print(f"[bold red]✘ Profile không hợp lệ:[/] '{prof_in}'.")

    # Step 4: Seeds Selection (Preset or custom list)
    cfg_seeds = cfg.get("seeds", [42, 100, 202, 303, 404])
    seed_presets = {
        "quick": [42, 100],
        "standard": [42, 100, 202],
        "research": [42, 100, 202, 303, 404],
    }
    console.print(
        "\n[bold cyan]Số lượng Seeds (độ lặp thống kê cho mỗi Focus):[/]\n"
        "  [yellow]config[/]   : Dùng theo config.json " + f"([cyan]{len(cfg_seeds)} seeds: {cfg_seeds}[/])\n"
        "  [yellow]quick[/]    : 2 seeds [dim]([42, 100]) — chạy thử nhanh[/]\n"
        "  [yellow]standard[/] : 3 seeds [dim]([42, 100, 202]) — cân bằng[/]\n"
        "  [yellow]research[/] : 5 seeds [dim]([42, 100, 202, 303, 404]) — đủ Mean±Std & bù tỷ lệ rớt Phase 2[/]\n"
        "  [dim]Hoặc nhập danh sách số nguyên tùy chọn (vd: 11,22,33)[/]"
    )
    while True:
        s_in = Prompt.ask("Chọn seeds", default="config").strip().lower()
        if s_in in ["0", "back", "b", "cancel"]:
            return
        if s_in == "config":
            seeds = list(cfg_seeds)
            break
        if s_in in seed_presets:
            seeds = list(seed_presets[s_in])
            break
        toks = [t.strip() for t in re.split(r"[,\s]+", s_in) if t.strip()]
        if toks and all(t.lstrip("-").isdigit() for t in toks):
            seeds = [int(t) for t in toks]
            break
        console.print(f"[bold red]✘ Seeds không hợp lệ:[/] '{s_in}'.")

    per_file_1a = len(selected_focuses) * len(seeds) * len(selected_profiles)
    total_tasks = len(selected_files) * per_file_1a

    # Dispatch to Engine
    engine = cfg.get("engine", "kaggle_gpu")

    if engine == "kaggle_gpu":
        user = cfg.get("kaggle", {}).get("username", "luhngfuc")
        kernel_id = sync_kernel_metadata(cfg)

        summary_panel = (
            f"[bold cyan]Engine:[/] Kaggle GPU T4 (Cloud Runner)\n"
            f"[bold cyan]Kaggle Account:[/] [yellow]{user}[/]\n"
            f"[bold cyan]Model:[/] [bold yellow]{cfg.get('model')}[/]\n"
            f"[bold cyan]Prompt Profiles:[/] [magenta]{', '.join(selected_profiles)}[/]\n"
            f"[bold cyan]Targets:[/] {', '.join(selected_files)}\n"
            f"[bold cyan]Focuses:[/] {selected_focuses} | [bold cyan]Seeds:[/] {seeds} ([yellow]{per_file_1a}/file[/], tổng [bold green]{total_tasks} variants[/])\n"
            f"[dim]Quy trình: Đồng bộ cấu hình ➔ Xác nhận đẩy GitHub ➔ Chạy trên Kaggle GPU ➔ Tải kết quả về[/]"
        )
        console.print(Panel(summary_panel, title="[bold green]Phase 1: Metamorphic Variant Generation[/]", box=box.ROUNDED))

        # 1. Tự động đóng gói lại mã nguồn C và Prompt mới nhất vào Notebook
        try:
            nb_path = os.path.join(NOTEBOOKS_DIR, "kaggle_generator.ipynb")
            if os.path.exists(nb_path):
                latest_sources = {}
                for f in sorted(glob.glob(os.path.join(SOURCE_DIR, "*.c"))):
                    with open(f, "r", encoding="utf-8") as sf:
                        latest_sources[os.path.basename(f)] = sf.read()
                latest_prompts = _collect_prompts_payload()

                with open(nb_path, "r", encoding="utf-8") as f:
                    nb = json.load(f)

                for cell in nb.get("cells", []):
                    joined = "".join(cell.get("source", []))
                    if "PAYLOAD = {" in joined or "JOB_CONFIG = {" in joined:
                        payload_data = {"sources": latest_sources, "prompts": latest_prompts}
                        job_data = {
                            "targets": selected_files,
                            "focuses": selected_focuses,
                            "seeds": seeds,
                            "model": cfg.get("model", "qwen2.5-coder:7b"),
                            "prompt_profiles": selected_profiles,
                        }
                        repl_payload = f"PAYLOAD = {json.dumps(payload_data, indent=2)}\n\n"
                        repl_job = f"JOB_CONFIG = {json.dumps(job_data, indent=2)}\n\n"
                        anchor_top = "console = Console()\n"
                        anchor_bot = "BASE_DIR = \"/kaggle/working\""
                        top_idx = joined.find(anchor_top)
                        bot_idx = joined.find(anchor_bot)
                        if top_idx != -1 and bot_idx != -1:
                            head = joined[:top_idx + len(anchor_top)] + "\n"
                            tail = joined[bot_idx:]
                            joined = head + repl_payload + repl_job + tail
                            cell["source"] = [l + "\n" for l in joined.splitlines()]
                            break
                        else:
                            joined = re.sub(r'PAYLOAD\s*=\s*\{.*?\n\}\n', lambda m: repl_payload, joined, flags=re.DOTALL)
                            joined = re.sub(r'JOB_CONFIG\s*=\s*\{.*?\n\}\n', lambda m: repl_job, joined, flags=re.DOTALL)
                            cell["source"] = [l + "\n" for l in joined.splitlines()]
                            break

                with open(nb_path, "w", encoding="utf-8") as f:
                    json.dump(nb, f, indent=1)
                console.print(f"[bold green]✔ Đã cập nhật Notebook với targets:[/] [cyan]{selected_files}[/]")
        except Exception as e:
            console.print(f"[bold yellow]Lưu ý cập nhật notebook:[/] {e}")

        # 2. Tự động commit và đẩy mọi thay đổi lên GitHub
        console.print("")
        console.print(Rule("[bold cyan]Tự động đồng bộ lên GitHub & Kaggle GPU[/]", align="left", style="cyan"))
        try:
            git_st = subprocess.run(["git", "status", "--porcelain"], cwd=BASE_DIR, capture_output=True, text=True)
            if git_st.stdout.strip():
                with console.status("[bold green]Phát hiện thay đổi, đang tự động đẩy lên GitHub...", spinner="dots"):
                    subprocess.run(["git", "add", "."], cwd=BASE_DIR, check=True)
                    subprocess.run(["git", "commit", "-m", f"Auto-sync: update benchmarks ({', '.join(selected_files)}) and Kaggle notebook"], cwd=BASE_DIR, check=False)
                    p_push = subprocess.run(["git", "push"], cwd=BASE_DIR, capture_output=True, text=True)
                if p_push.returncode == 0:
                    console.print("[bold green]✔ Đã tự động đẩy các thay đổi mới nhất lên GitHub![/]")
                else:
                    console.print(f"[dim yellow]Lưu ý git push: {p_push.stderr.strip() or p_push.stdout.strip()}[/]")
            else:
                console.print("[bold green]✔ Mã nguồn trên GitHub đã ở trạng thái mới nhất![/]")
        except Exception as e:
            console.print(f"[dim yellow]Kiểm tra Git: {e}[/]")

        # 3. Tự động đẩy notebook mới nhất lên Kaggle GPU
        k_env = get_kaggle_env(cfg)
        k_cmd = get_kaggle_cmd() + ["kernels", "push", "-p", NOTEBOOKS_DIR]
        with console.status("[bold green]Đang tự động đẩy notebook mới nhất lên Kaggle GPU...", spinner="dots"):
            p = subprocess.run(k_cmd, capture_output=True, text=True, env=k_env)
        if p.returncode == 0:
            console.print("[bold green]✔ Đã tự động đẩy notebook mới nhất lên Kaggle GPU thành công![/]")
            if p.stdout.strip():
                console.print(f"[dim]{p.stdout.strip()}[/]")
        else:
            err_msg = p.stderr.strip() or p.stdout.strip()
            console.print(f"[yellow]Thông báo Kaggle push:[/] {err_msg}")

        # 4. Direct guide for Kaggle
        kaggle_url = f"https://www.kaggle.com/code/{user}/nextgen-generator"
        inst_text = (
            f"[bold green]1.[/] Mở notebook trên Kaggle: [bold cyan link={kaggle_url}]{kaggle_url}[/]\n"
            f"   [dim](Hoặc tạo Notebook mới trên Kaggle và import từ GitHub: https://github.com/FUCLU/Next-Gen-Reproduce)[/]\n"
            f"[bold green]2.[/] Trong Settings (cột phải): Chọn [bold yellow]Accelerator: GPU T4[/] và bật [bold yellow]Internet: On[/]\n"
            f"[bold green]3.[/] Bấm [bold white]Run All[/] để thực thi sinh biến thể trên Kaggle GPU\n"
            f"[bold green]4.[/] Khi hoàn tất, quay lại đây nhấn [bold yellow]Enter[/] (hoặc gõ [bold yellow]pull[/]) để tải biến thể về máy!"
        )
        console.print(Panel(inst_text, title="[bold cyan]Hướng dẫn thực thi trên Kaggle GPU[/]", box=box.ROUNDED))

        # 4. Pull variants when ready
        action = Prompt.ask("\nNhấn [bold green]Enter[/] (hoặc gõ 'pull') khi Kaggle chạy xong để tải variants ([dim]'skip' để bỏ qua[/])", default="pull").strip().lower()
        if action != "skip":
            try:
                subprocess.run([sys.executable, os.path.join(BASE_DIR, "manage_kaggle.py"), "pull"])
            except Exception as e:
                console.print(f"[yellow]Lưu ý kéo file:[/] {e}")

        # Check status of variants
        n_pulled = len(get_all_variant_files())
        if n_pulled > 0:
            console.print(f"\n[bold green]✔ Stage 1 hoàn tất: Đã có {n_pulled} biến thể mã C trong {VARIANTS_DIR}/ sẵn sàng cho Stage 2![/]")
        else:
            console.print(f"\n[yellow]Hiện tại {VARIANTS_DIR}/ chưa có file biến thể mã C (.c).[/]")
            console.print("[dim]Sau khi Kaggle chạy xong, bạn có thể gõ lệnh 'python manage_kaggle.py pull' bất cứ lúc nào để tải về.[/]\n")

    else:
        # Commercial API Engine
        provider = cfg.get("api_provider", "openrouter")
        model = cfg.get("model", "gpt-4o-mini")
        api_key = cfg.get("api_key", "")

        if not api_key:
            console.print(f"[bold red]✘ {provider.upper()} API Key is missing![/]")
            key_in = Prompt.ask(f"Enter {provider.upper()} API Key ([dim]'back' to cancel[/])", password=True)
            if key_in.lower() in ["back", "b"]:
                return
            cfg["api_key"] = key_in.strip()
            save_config(cfg)
            api_key = cfg["api_key"]

        from src.stage1_generator.llm_client import generate_variant_commercial, save_variant

        summary_panel = (
            f"[bold magenta]Engine:[/] Local Commercial API\n"
            f"[bold magenta]Provider:[/] [yellow]{provider.upper()}[/] | [bold magenta]Model:[/] [bold yellow]{model}[/]\n"
            f"[bold magenta]Prompt Profiles:[/] [cyan]{', '.join(selected_profiles)}[/]\n"
            f"[bold magenta]Targets:[/] {', '.join(selected_files)}\n"
            f"[bold magenta]Focuses:[/] {selected_focuses} | [bold magenta]Seeds:[/] {seeds}\n"
            f"[bold magenta]Total Variants to Generate:[/] [bold green]{total_tasks}[/]\n"
            f"[dim]Output Destination: {VARIANTS_DIR}/[/]"
        )
        console.print(Panel(summary_panel, title="[bold magenta]Commercial API Generation Plan[/]", box=box.ROUNDED))

        if not Confirm.ask("Proceed with API code generation?", default=True):
            console.print("[yellow]Cancelled.[/]")
            return

        # Build task list
        taskList = []
        for sf in selected_files:
            src_name = sf[:-2]
            src_full_path = os.path.join(SOURCE_DIR, sf)
            with open(src_full_path, "r", encoding="utf-8") as f:
                code_content = f.read()
            for prof in selected_profiles:
                for foc in selected_focuses:
                    for sd in seeds:
                        taskList.append((sf, src_name, code_content, foc, sd, prof))

        results_list = []
        with Progress(
            SpinnerColumn(),
            TextColumn("[bold cyan]{task.description}"),
            BarColumn(),
            TextColumn("[progress.percentage]{task.percentage:>3.0f}%"),
            TimeRemainingColumn(),
            console=console
        ) as progress:
            gen_task = progress.add_task(f"[bold magenta]Calling {provider.upper()}...", total=len(taskList))

            for sf, src_name, code_content, foc, sd, prof in taskList:
                progress.update(gen_task, description=f"[bold magenta]Generating:[/] {src_name} [{prof}] F{foc} S{sd}")
                res = generate_variant_commercial(
                    source_code=code_content,
                    focus_id=foc,
                    provider=provider,
                    model=model,
                    api_key=api_key,
                    seed=sd,
                    prompt_profile=prof,
                    source_name=src_name,
                )
                if res.get("success"):
                    saved_path = save_variant(res, src_name, VARIANTS_DIR)
                    s_flag = "OK" if res.get("sanity_ok", True) else f"WARN({','.join(res.get('sanity_warnings', []))[:18]})"
                    results_list.append((src_name, prof, foc, sd, "OK", s_flag, res["duration_seconds"], os.path.basename(saved_path) if saved_path else ""))
                else:
                    results_list.append((src_name, prof, foc, sd, f"ERROR: {res.get('error', '')[:25]}", "-", res.get("duration_seconds", 0), ""))
                progress.advance(gen_task)

        # Summary of generated variants
        summary_table = Table(title="Generated Variants Summary", box=box.ROUNDED)
        summary_table.add_column("Benchmark", style="cyan")
        summary_table.add_column("Profile", style="magenta", justify="center")
        summary_table.add_column("Focus", style="yellow", justify="center")
        summary_table.add_column("Seed", style="white", justify="center")
        summary_table.add_column("Status", justify="center")
        summary_table.add_column("Sanity", justify="center")
        summary_table.add_column("Duration (s)", justify="right")
        summary_table.add_column("Variant File", style="dim")

        for s_name, prof, foc, sd, st, san, dur, fname in results_list:
            st_badge = "[bold green]OK[/]" if st == "OK" else f"[bold red]{st}[/]"
            san_badge = "[green]PASS[/]" if san == "OK" else f"[yellow]{san}[/]"
            summary_table.add_row(s_name, prof, f"F{foc}", str(sd), st_badge, san_badge, str(dur), fname)

        console.print(summary_table)
        console.print(f"\n[bold green]✔ Generation finished! Variants saved in {VARIANTS_DIR}/[/]")
        console.print("[dim]Next Step: Run [bold yellow]4 (validate)[/] to compile and test functional equivalence.[/]\n")


def cmd_baselines(auto_confirm: bool = False, target_mode: str = "paper_core"):
    """Generate non-LLM traditional baselines (Compiler Flags -O0/-O1/-O3/-Os/-O2-noinline + MetaMe)."""
    render_header()
    from src.stage1_generator.traditional_baselines import (
        generate_traditional_baselines, is_metame_available, COMPILER_PRESETS
    )

    benchmarks = _get_benchmark_sources()
    if not benchmarks:
        console.print(f"[bold red]✘ No standalone C benchmark files found in {SOURCE_DIR}![/]")
        return

    if auto_confirm:
        if target_mode == "all":
            selected_files = [bm["file"] for bm in benchmarks]
        else:
            selected_files = [bm["file"] for bm in benchmarks if bm["is_core"]] or [bm["file"] for bm in benchmarks]
    else:
        console.print("[bold cyan]Phase 1c: Non-LLM Traditional Baselines (Compiler Flags & MetaMe)[/]\n")
        picked = _prompt_benchmark_selection(
            table_title="Available C Benchmarks for Traditional Baselines (Input từ source/)",
            default_choice="paper_core",
            show_orig_col=True,
        )
        if not picked:
            return
        selected_files = [bm["file"] for bm in picked]

    metame_ok = is_metame_available()
    metame_n = 3
    if metame_ok and not auto_confirm:
        m_in = Prompt.ask("Số biến thể MetaMe cho mỗi benchmark (khuyến nghị 3-5)", default="3").strip()
        if m_in.isdigit() and 1 <= int(m_in) <= 10:
            metame_n = int(m_in)

    per_file_1c = len(COMPILER_PRESETS) + (metame_n if metame_ok else 0)
    console.print(Panel(
        f"[bold cyan]Non-LLM Traditional Baseline Generation[/]\n"
        f"Targets ([yellow]{len(selected_files)}[/]): [yellow]{', '.join(selected_files)}[/]\n"
        f"Compiler Presets: [green]{', '.join(COMPILER_PRESETS.keys())}[/] (vs -O2 ORIGINAL)\n"
        f"MetaMe Binary Engine: {f'[bold green]Available ({metame_n} variants/file)[/]' if metame_ok else '[yellow]Not installed (will skip; pip install metame in WSL)[/]'}\n"
        f"Output/file: [bold cyan]{per_file_1c} variants[/] + [dim]1 __ORIGINAL (-O2)[/]",
        box=box.ROUNDED
    ))

    if not auto_confirm and not Confirm.ask("Generate traditional baselines now?", default=True):
        return

    with console.status("[bold green]Building non-LLM traditional baselines...", spinner="dots"):
        recs = generate_traditional_baselines(
            source_dir=SOURCE_DIR,
            binaries_dir=BINARIES_DIR,
            results_dir=RESULTS_DIR,
            targets=selected_files,
            enable_compiler_flags=True,
            enable_metame=True,
            metame_variants=metame_n,
        )

    ok_cnt = sum(1 for r in recs if r["status"] == "ok")
    console.print(f"\n[bold green]✔ Traditional baselines complete:[/] [cyan]{ok_cnt}/{len(recs)}[/] binaries built in [cyan]{BINARIES_DIR}/[/]\n")


def cmd_binary_llm(auto_confirm: bool = False, target_mode: str = "paper_core"):
    """Exploratory Binary-Level LLM Mutation (objdump -> LLM -> Keystone/rasm2 + per-patch rollback)."""
    render_header()
    from src.stage1_generator.binary_llm_mutator import run_binary_llm_campaign, _find_keystone_python
    from src.stage2_validator.compiler import compile_all

    cfg = load_config()
    engine = cfg.get("engine", "kaggle_gpu")
    model = cfg.get("model", "qwen2.5-coder:7b")

    # Pre-check binary disassembly & assembly tools
    has_objdump = bool(shutil.which("objdump"))
    has_asm = bool(_find_keystone_python() or shutil.which("rasm2"))
    if not has_objdump or not has_asm:
        console.print(Panel(
            f"[bold red]✘ Thiếu công cụ cho Phase 1b (bin-llm):[/]\n"
            f"  • objdump : {'[green]OK[/]' if has_objdump else '[red]Missing (binutils)[/]'}\n"
            f"  • Keystone / rasm2 : {'[green]OK[/]' if has_asm else '[red]Missing (pip install keystone-engine hoặc cài radare2/rasm2 trong WSL)[/]'}",
            box=box.ROUNDED, border_style="red"
        ))
        return

    benchmarks = _get_benchmark_sources()
    if not benchmarks:
        console.print(f"[bold red]✘ No standalone C benchmark files found in {SOURCE_DIR}![/]")
        return

    if auto_confirm:
        if target_mode == "all":
            targets = [bm["stem"] for bm in benchmarks]
        else:
            targets = [bm["stem"] for bm in benchmarks if bm["is_core"]] or [bm["stem"] for bm in benchmarks]
    else:
        console.print("[bold cyan]Phase 1b: Binary-Level LLM Mutation (Paper Section 5.3)[/]\n")
        picked = _prompt_benchmark_selection(
            table_title="Available Targets for Binary-Level LLM (Input từ source/ & binaries/)",
            default_choice="paper_core",
            show_orig_col=True,
        )
        if not picked:
            return
        targets = [bm["stem"] for bm in picked]

    ollama_url = cfg.get("ollama_url", "http://localhost:11434")
    llm_note = ""
    if engine == "kaggle_gpu":
        import requests as _req
        try:
            _req.get(f"{ollama_url}/api/tags", timeout=2)
            llm_note = f"[green]Ollama reachable ({ollama_url})[/]"
        except Exception:
            llm_note = f"[yellow]Ollama unreachable tại {ollama_url} (Phase 1b gọi Ollama trực tiếp hoặc Commercial API)[/]"
            if not auto_confirm:
                console.print(f"[yellow]⚠ Không kết nối được Ollama tại {ollama_url}.[/]")
                new_url = Prompt.ask("Nhập Ollama URL khác (hoặc Enter giữ nguyên, 'back' để hủy)", default=ollama_url).strip()
                if new_url.lower() in ["back", "b"]:
                    return
                if new_url != ollama_url:
                    ollama_url = new_url
                    cfg["ollama_url"] = ollama_url
                    save_config(cfg)
    elif engine == "commercial_api" and not cfg.get("api_key"):
        console.print(f"[bold red]✘ {cfg.get('api_provider', '').upper()} API Key is missing![/]")
        if auto_confirm:
            return
        key_in = Prompt.ask(f"Enter {cfg.get('api_provider', '').upper()} API Key ([dim]'back' to cancel[/])", password=True)
        if key_in.lower() in ["back", "b"]:
            return
        cfg["api_key"] = key_in.strip()
        save_config(cfg)

    binllm_n = 3
    if not auto_confirm:
        b_in = Prompt.ask("Số ứng viên Binary-LLM mỗi benchmark (Paper §5.3 dùng 3)", default="3").strip()
        if b_in.isdigit() and 1 <= int(b_in) <= 5:
            binllm_n = int(b_in)

    console.print(Panel(
        f"[bold cyan]Phase 1b: Binary-Level LLM Mutation (Paper Section 5.3)[/]\n"
        f"Pipeline: [white]ELF -O2 -> objdump -> LLM function patches -> Keystone/rasm2 -> Test + Rollback[/]\n"
        f"Engine: [yellow]{engine}[/] | Model: [bold yellow]{model}[/]"
        + (f"\nLLM Endpoint: {llm_note}" if llm_note else "") + "\n"
        f"Targets ([cyan]{len(targets)}[/]): [cyan]{', '.join(targets)}[/] ([yellow]{binllm_n} candidates/file[/], rollback if 0 patches)",
        box=box.ROUNDED
    ))

    if not auto_confirm and not Confirm.ask("Run exploratory binary-level LLM mutation now?", default=True):
        return

    # Ensure ORIGINAL binaries exist
    missing = [
        t for t in targets
        if not os.path.exists(os.path.join(BINARIES_DIR, f"{t}__ORIGINAL"))
        and not os.path.exists(os.path.join(BINARIES_DIR, f"{t}__ORIGINAL.exe"))
    ]
    if missing:
        with console.status("[bold green]Compiling ORIGINAL binaries first...", spinner="dots"):
            compile_all(SOURCE_DIR, VARIANTS_DIR, BINARIES_DIR, RESULTS_DIR)

    with console.status("[bold green]Running binary-level LLM disassembly/patching/verification...", spinner="dots"):
        stats = run_binary_llm_campaign(
            binaries_dir=BINARIES_DIR,
            tests_dir=TESTS_DIR,
            results_dir=RESULTS_DIR,
            cfg=cfg,
            targets=targets,
            variants_per_target=binllm_n,
            ollama_url=ollama_url,
        )

    tbl = Table(box=box.ROUNDED, title="[bold cyan]Binary-Level LLM Patch Audit[/]")
    tbl.add_column("Binary", style="cyan")
    tbl.add_column("Proposed", justify="right")
    tbl.add_column("Applied", justify="right", style="green")
    tbl.add_column("Size Rej", justify="right", style="yellow")
    tbl.add_column("ASM/Safe Rej", justify="right", style="dim")
    tbl.add_column("Rollback", justify="right", style="red")
    tbl.add_column("Status", justify="center")
    for s in stats:
        st_str = "[green]PASS[/]" if s.get("success") else f"[yellow]{s.get('error', '0 patches')[:24]}[/]"
        tbl.add_row(
            str(s.get("binary", "")),
            str(s.get("patches_proposed", 0)),
            str(s.get("patches_applied", 0)),
            str(s.get("rejected_size", 0)),
            str(s.get("rejected_asm_or_unsafe", 0)),
            str(s.get("rolled_back_semantic_fail", 0)),
            st_str,
        )
    console.print(tbl)


def _compact_badge(val: str) -> str:
    v = str(val)
    if v.startswith("PASS") or v == "RETAIN":
        return "[bold green]✔[/]"
    if v.startswith("RETAIN ("):
        return "[yellow]⚠[/]"
    if v.startswith("IDENTICAL"):
        return "[yellow]⚠[/]"
    if v == "SKIP":
        return "[dim]-[/]"
    return "[bold red]✘[/]"


def _badge_c(val: str) -> str:
    v = str(val)
    if v.startswith("PASS") or v == "RETAIN":
        return f"[bold green]✔ {v}[/]"
    if v.startswith("RETAIN ("):
        return f"[yellow]✔ {v}[/]"
    if v.startswith("IDENTICAL"):
        return f"[yellow]⚠ {v}[/]"
    if v == "SKIP":
        return "[dim]- SKIP[/]"
    return f"[bold red]✘ {v}[/]"


def cmd_validate(auto_confirm: bool = False):
    """Run GCC -O2 compilation, Functional Equivalence Tests, and per-sample 5-step Phase 2 Checklist."""
    render_header()
    from src.stage2_validator.compiler import compile_all
    from src.stage2_validator.tester import test_all_binaries, evaluate_phase2_checklist

    var_files = get_all_variant_files()
    bin_files = get_all_binary_files()
    n_var = len(var_files)
    n_src = len(_get_benchmark_sources())
    n_bin_existing = len(bin_files)
    bin_names = [os.path.basename(b) for b in bin_files]
    n_orig = sum(1 for b in bin_names if "__ORIGINAL" in b)
    n_comp_flag = sum(1 for b in bin_names if "__compiler__" in b)
    n_metame = sum(1 for b in bin_names if "__metame__" in b)
    n_binllm = sum(1 for b in bin_names if "__binllm__" in b)
    n_llmsrc_bin = sum(1 for b in bin_names if "__f" in b and "__compiler__" not in b and "__metame__" not in b and "__binllm__" not in b)

    console.print(Panel(
        f"[bold cyan]Stage 2: Compilation, Functional Testing & Method-Specific Checklists[/]\n"
        f"Inputs detected: [yellow]{n_src}[/] source benchmarks | [yellow]{n_var}[/] LLM .c variants | [yellow]{n_bin_existing}[/] binaries "
        f"[dim](ORIG={n_orig}, LLM_SRC={n_llmsrc_bin}, BIN_LLM={n_binllm}, FLAG={n_comp_flag}, METAME={n_metame})[/]\n\n"
        f"[bold white]Checklist riêng theo từng loại biến đổi trước khi qua Stage 3/4:[/]\n"
        f"  [bold magenta]1) LLM_SOURCE (3a)[/]    : C1 (Mã .c & SHA256 khác gốc) ➔ C2 (GCC -O2 + ELF) ➔ C3 (No Crash/Timeout) ➔ C4 (Test Suite) ➔ C5 (RETAIN/DROP)\n"
        f"  [bold magenta]2) BINARY_LLM (3b)[/]    : C1 (Patches>0 & SHA256 khác) ➔ C2 (Keystone/Size<=Old + ELF) ➔ C3 (No SIGILL/SEGV) ➔ C4 (Test Suite) ➔ C5 (RETAIN/DROP)\n"
        f"  [bold magenta]3) COMPILER_FLAG (3c)[/] : C1 (SHA256 khác -O2) ➔ C2 (GCC Flag -O0/-O1/-O3/-Os + ELF) ➔ C3 (Stability) ➔ C4 (Test Suite) ➔ C5 (RETAIN/No-Op)\n"
        f"  [bold magenta]4) METAME (3c)[/]        : C1 (Thay lệnh & SHA256 khác) ➔ C2 (MetaMe Exit0 + ELF) ➔ C3 (No Crash) ➔ C4 (Test Suite) ➔ C5 (RETAIN/DROP)",
        box=box.ROUNDED
    ))

    if n_var == 0 and n_bin_existing == 0 and not auto_confirm:
        if Confirm.ask("No LLM variants or baseline binaries yet. Generate traditional baselines (Compiler Flags + MetaMe) first?", default=True):
            cmd_baselines(auto_confirm=True)

    if not auto_confirm and not Confirm.ask("Execute compilation, tests, and Phase 2 checklist now? ([dim]'n' to cancel[/])", default=True):
        console.print("[yellow]Validation cancelled.[/]")
        return

    with console.status("[bold green]Compiling baseline and variants with GCC -O2...", spinner="dots"):
        comp_records = compile_all(SOURCE_DIR, VARIANTS_DIR, BINARIES_DIR, RESULTS_DIR)

    with console.status("[bold green]Running functional equivalence test suites...", spinner="dots"):
        test_records = test_all_binaries(BINARIES_DIR, TESTS_DIR, RESULTS_DIR)

    console.print("")
    console.print(Rule("[bold cyan]Phase 2 Per-Sample Checklist Trace[/]", align="left", style="cyan"))

    def _print_step_line(item: dict):
        console.print(
            f"  [white]{item['sample']:<36}[/] "
            f"[dim]({item['method']:<13})[/] "
            f"C1:{_badge_c(item['c1_diff'])} ➔ "
            f"C2:{_badge_c(item['c2_build_elf'])} ➔ "
            f"C3:{_badge_c(item['c3_stability'])} ➔ "
            f"C4:{_badge_c(item['c4_functional'])} ➔ "
            f"C5:{_badge_c(item['c5_gate'])}"
        )

    checklist = evaluate_phase2_checklist(
        source_dir=SOURCE_DIR,
        variants_dir=VARIANTS_DIR,
        binaries_dir=BINARIES_DIR,
        tests_dir=TESTS_DIR,
        results_dir=RESULTS_DIR,
        comp_records=comp_records,
        test_records=test_records,
        on_item=_print_step_line,
    )

    # Rich summary table (compact icons so columns never wrap on 80-col terminals)
    ck_tbl = Table(box=box.ROUNDED, title="[bold cyan]Phase 2 Verification Checklist Summary[/]")
    ck_tbl.add_column("Sample", style="white", no_wrap=True)
    ck_tbl.add_column("Method", style="cyan", no_wrap=True)
    ck_tbl.add_column("C1", justify="center", no_wrap=True)
    ck_tbl.add_column("C2", justify="center", no_wrap=True)
    ck_tbl.add_column("C3", justify="center", no_wrap=True)
    ck_tbl.add_column("C4", justify="center", no_wrap=True)
    ck_tbl.add_column("C5 Gate", justify="center", no_wrap=True)
    ck_tbl.add_column("Detail", style="dim")

    for item in checklist:
        ck_tbl.add_row(
            item["sample"],
            item["method"],
            _compact_badge(item["c1_diff"]),
            _compact_badge(item["c2_build_elf"]),
            _compact_badge(item["c3_stability"]),
            item["c4_functional"].replace("PASS ", "✔ ").replace("FAIL ", "✘ "),
            _badge_c(item["c5_gate"]),
            item["detail"],
        )
    console.print("")
    console.print(ck_tbl)

    retained_cnt = sum(1 for c in checklist if c["c5_gate"].startswith("RETAIN"))
    noop_cnt = sum(1 for c in checklist if c["c5_gate"] == "RETAIN (No-Op)")
    dropped_cnt = len(checklist) - retained_cnt
    ok_comp = sum(1 for r in comp_records if r.get("status") == "ok")
    fail_comp = len(comp_records) - ok_comp

    console.print(
        f"\n[bold green]✔ Compilation:[/] [cyan]{ok_comp}[/] ok, [red]{fail_comp}[/] failed | "
        f"[bold green]Checklist Gate:[/] [bold green]{retained_cnt} RETAIN[/] "
        f"([yellow]{noop_cnt} identical-to-base[/]), [bold red]{dropped_cnt} DROP[/]"
    )
    console.print(f"[dim]Saved -> {os.path.join(RESULTS_DIR, 'phase2_checklist.csv')}[/]")
    console.print("[dim]Next Step: Run [bold yellow]5 (analyze)[/] to extract Radare2 metrics and strace.[/]\n")


def cmd_analyze(auto_confirm: bool = False):
    """Run Radare2 and strace analysis."""
    render_header()
    from src.stage3_analyzer.metrics_r2 import analyze_all_binaries
    from src.stage3_analyzer.tracer_strace import trace_all_binaries

    from src.stage2_validator.tester import filter_binaries_by_phase2
    bins = get_all_binary_files()
    if not bins:
        console.print(f"[bold red]✘ No compiled binaries found in {BINARIES_DIR}. Run Stage 2 (validate) or baselines first![/]")
        return

    bin_pairs = [(os.path.basename(b), b) for b in bins]
    retained_bins, excluded_bins = filter_binaries_by_phase2(bin_pairs, RESULTS_DIR)
    console.print(Panel(
        f"[bold cyan]Stage 3: Static & Dynamic Metric Extraction[/]\n"
        f"Binaries on disk: [yellow]{len(bins)}[/] | Retained by Phase 2 Gate: [bold green]{len(retained_bins)}[/]"
        + (f" ([red]{len(excluded_bins)} dropped[/])" if excluded_bins else "") + "\n"
        f"Engine 1: [cyan]Radare2[/] (Extracts both paper_m1..m8 & fixed_m1..m8 + magnification)\n"
        f"Engine 2: [cyan]strace[/] (3-gram Cosine similarity + loader-noise filtering)\n"
        f"Target output: [green]{RESULTS_DIR}/metrics.csv[/]",
        box=box.ROUNDED
    ))

    if not auto_confirm and not Confirm.ask("Execute metric extraction now? ([dim]'n' to cancel[/])", default=True):
        console.print("[yellow]Analysis cancelled.[/]")
        return

    meta_path = os.path.join(VARIANTS_DIR, "metadata.jsonl")

    with console.status("[bold green]Extracting 8 structural metrics via Radare2...", spinner="dots"):
        r2_rows = analyze_all_binaries(BINARIES_DIR, RESULTS_DIR, meta_path)

    with console.status("[bold green]Collecting 3-gram syscall traces via strace...", spinner="dots"):
        strace_rows = trace_all_binaries(BINARIES_DIR, RESULTS_DIR, tests_dir=TESTS_DIR)

    if r2_rows:
        r2_tbl = Table(box=box.ROUNDED, padding=(0, 1), title="[bold cyan]Stage 3a: Radare2 Static Metrics (Fixed vs Paper)[/]")
        r2_tbl.add_column("Binary", style="white")
        r2_tbl.add_column("Type", style="cyan", no_wrap=True)
        r2_tbl.add_column("H≠", justify="center", no_wrap=True)
        r2_tbl.add_column("Fix m1(Δ%)", justify="right", no_wrap=True)
        r2_tbl.add_column("Paper(Mag)", justify="right", no_wrap=True)
        r2_tbl.add_column("CF/MV/AL/MM", justify="right", no_wrap=True)
        r2_tbl.add_column("Fn", justify="right", no_wrap=True)
        r2_tbl.add_column("CC", justify="right", no_wrap=True)
        r2_tbl.add_column("Im", justify="right", no_wrap=True)

        for r in r2_rows:
            h_chg = "-" if r.get("type") == "ORIGINAL" else ("[green]✔[/]" if r.get("hash_changed_vs_base") else "[yellow]=[/]")
            dm1 = r.get("delta_fixed_m1_pct", 0.0)
            dm1_str = "base" if r.get("type") == "ORIGINAL" else f"{dm1:+.0f}%"
            mix = f"{r.get('fixed_m2', 0):.0f}/{r.get('fixed_m3', 0):.0f}/{r.get('fixed_m4', 0):.0f}/{r.get('fixed_m5', 0):.0f}"
            r2_tbl.add_row(
                str(r.get("binary", "")),
                str(r.get("type", "")),
                h_chg,
                f"{int(r.get('fixed_m1', 0))}({dm1_str})",
                f"{int(r.get('paper_m1', 0))}({r.get('r2_m1_magnification', 0):.1f}x)",
                mix,
                str(int(r.get("fixed_m6", 0))),
                str(int(r.get('fixed_m7', 0))),
                str(int(r.get('fixed_m8', 0))),
            )
        console.print("")
        console.print(r2_tbl)

    if strace_rows:
        st_tbl = Table(box=box.ROUNDED, padding=(0, 1), title="[bold cyan]Stage 3b: Dynamic strace Syscall Traces (3-gram Cosine)[/]")
        st_tbl.add_column("Binary", style="white")
        st_tbl.add_column("Total", justify="right", no_wrap=True)
        st_tbl.add_column("App", justify="right", no_wrap=True)
        st_tbl.add_column("Loader%", justify="right", no_wrap=True)
        st_tbl.add_column("Uniq", justify="right", no_wrap=True)
        st_tbl.add_column("Cos(Raw)", justify="right", no_wrap=True)
        st_tbl.add_column("Cos(App)", justify="right", no_wrap=True)

        for s in strace_rows:
            st_tbl.add_row(
                str(s.get("binary", "")),
                str(s.get("total_syscalls", 0)),
                str(s.get("app_syscalls_after_loader", 0)),
                f"{s.get('loader_noise_pct', 0):.1f}%",
                str(s.get("unique_syscalls", 0)),
                f"{s.get('ngram_3_similarity_to_base', 0):.3f}",
                f"{s.get('ngram_3_cosine_app_only', 0):.3f}",
            )
        console.print("")
        console.print(st_tbl)

    console.print(f"\n[bold green]✔ Analysis stage finished![/] Saved -> [cyan]{RESULTS_DIR}/metrics.csv[/] & [cyan]{RESULTS_DIR}/syscall_traces.csv[/]")
    console.print("[dim]Next Step: Run [bold yellow]6 (evaluate)[/] to compute divergence, charts & YARA report.[/]\n")


def cmd_evaluate(auto_confirm: bool = False):
    """Compute Euclidean Divergence, Charts, YARA reports, and Consolidated Table."""
    render_header()
    from datetime import datetime
    from src.stage4_evaluator.distance import compute_distances
    from src.stage4_evaluator.yara_eval import evaluate_yara
    from src.stage4_evaluator.visualizer import generate_charts
    from src.stage4_evaluator.reporter import generate_summary

    metrics_csv = os.path.join(RESULTS_DIR, "metrics.csv")
    if not os.path.exists(metrics_csv):
        console.print(f"[bold red]✘ {metrics_csv} not found. Run Stage 3 (analyze) first![/]")
        return

    m_rows = _read_csv_rows(metrics_csv)
    m_sources = sorted({r.get("source", "") for r in m_rows if r.get("source")})
    console.print(Panel(
        f"[bold cyan]Stage 4: Divergence Evaluation, Charts & Reporting[/]\n"
        f"Input: [green]{metrics_csv}[/] ([yellow]{len(m_rows)}[/] binaries across [cyan]{', '.join(m_sources) or 'none'}[/])\n"
        f"Metrics: Per-source Min-Max Euclidean, No-m1 Structural, Cosine, m1 Dominance%, Pairwise Matrices\n"
        f"Signatures: Offline YARA rules (Strict AND vs Paper OR-logic critique)\n"
        f"Visuals: Radar charts & Divergence bar chart (PNG)\n"
        f"Final Artifact: [yellow]{RESULTS_DIR}/FINAL_SUMMARY.md[/] + [yellow]consolidated_evaluation.csv[/]",
        box=box.ROUNDED
    ))

    if not auto_confirm and not Confirm.ask("Execute divergence calculation and generate summary? ([dim]'n' to cancel[/])", default=True):
        console.print("[yellow]Evaluation cancelled.[/]")
        return

    date_str = datetime.now().strftime("%Y-%m-%d")
    date_res_dir = os.path.join(RESULTS_DIR, date_str)
    os.makedirs(date_res_dir, exist_ok=True)

    dist_csv = os.path.join(RESULTS_DIR, "distance_matrix.csv")
    summary_md = os.path.join(RESULTS_DIR, "FINAL_SUMMARY.md")

    compute_distances(metrics_csv, dist_csv, date_res_dir=date_res_dir)
    evaluate_yara(BINARIES_DIR, RESULTS_DIR, date_str=date_str)
    generate_charts(RESULTS_DIR, date_res_dir=date_res_dir)
    merged_df = generate_summary(RESULTS_DIR, summary_md, date_res_dir=date_res_dir)

    if merged_df is not None and not merged_df.empty:
        tbl = Table(box=box.ROUNDED, title="[bold cyan]Consolidated Empirical Metrics Overview[/]", show_lines=False)
        tbl.add_column("Binary", style="white", no_wrap=True)
        tbl.add_column("Type", style="cyan")
        tbl.add_column("Test", justify="center")
        tbl.add_column("Fixed m1", justify="right")
        tbl.add_column("Paper m1", justify="right")
        tbl.add_column("Raw Euclid", justify="right")
        tbl.add_column("m1 Dom%", justify="right")
        tbl.add_column("Fixed Norm", justify="right")
        tbl.add_column("No-m1 Norm", justify="right")
        tbl.add_column("Sys Cos", justify="right")
        tbl.add_column("YARA(S/OR)", justify="center")

        import pandas as pd
        for _, r in merged_df.iterrows():
            t_st = str(r.get("test_status", "-")) if pd.notna(r.get("test_status")) else "-"
            sys_c = f"{r['ngram_3_similarity_to_base']:.3f}" if "ngram_3_similarity_to_base" in r and pd.notna(r["ngram_3_similarity_to_base"]) else "-"
            sd = r.get("strict_detected")
            od = r.get("or_critique_detected")
            ys = ("Y" if bool(sd) else "N") if pd.notna(sd) else "-"
            yo = ("Y" if bool(od) else "N") if pd.notna(od) else "-"
            fm1 = f"{int(r['fixed_m1'])}" if pd.notna(r.get("fixed_m1")) else "-"
            pm1 = f"{int(r['paper_m1'])}" if pd.notna(r.get("paper_m1")) else "-"
            tbl.add_row(
                str(r["binary"]),
                str(r.get("type", "")),
                t_st,
                fm1,
                pm1,
                f"{r.get('paper_euclid_raw', 0):.2f}" if pd.notna(r.get("paper_euclid_raw")) else "-",
                f"{r.get('paper_m1_dominance_pct', 0):.1f}%" if pd.notna(r.get("paper_m1_dominance_pct")) else "-",
                f"{r.get('fixed_euclid_norm', 0):.3f}" if pd.notna(r.get("fixed_euclid_norm")) else "-",
                f"{r.get('fixed_euclid_norm_no_m1', 0):.3f}" if pd.notna(r.get("fixed_euclid_norm_no_m1")) else "-",
                sys_c,
                f"{ys}/{yo}",
            )
        console.print(tbl)

    console.print(f"\n[bold green]✔ Final research summary generated successfully![/]")
    console.print(f"[bold yellow]➔ Report Path:[/] [cyan]{summary_md}[/]")
    console.print(f"[bold yellow]➔ Master CSV:[/]  [cyan]{os.path.join(RESULTS_DIR, 'consolidated_evaluation.csv')}[/]\n")


def cmd_report():
    """Render comprehensive evaluation report showing completed results and clearly marking unrun stages."""
    import pandas as pd

    render_header()

    def _df_csv(fname: str) -> pd.DataFrame:
        p = os.path.join(RESULTS_DIR, fname)
        if os.path.exists(p) and os.path.getsize(p) > 0:
            try:
                return pd.read_csv(p)
            except Exception:
                pass
        return pd.DataFrame()

    var_files = get_all_variant_files()
    bin_files = get_all_binary_files()
    binllm_rows = _read_jsonl_rows(os.path.join(RESULTS_DIR, "binary_llm_patches.jsonl"))
    df_trad = _df_csv("traditional_baselines.csv")
    df_comp = _df_csv("compile_status.csv")
    df_test = _df_csv("test_status.csv")
    df_ck = _df_csv("phase2_checklist.csv")
    df_m = _df_csv("metrics.csv")
    df_d = _df_csv("distance_matrix.csv")
    df_s = _df_csv("syscall_traces.csv")
    df_y = _df_csv("yara_detection.csv")
    df_eval = _df_csv("consolidated_evaluation.csv")
    summary_md = os.path.join(RESULTS_DIR, "FINAL_SUMMARY.md")
    png_files = sorted(glob.glob(os.path.join(RESULTS_DIR, "*.png")))

    # 1. Pipeline Execution Coverage Table (Đã chạy vs Chưa chạy)
    console.print("[bold cyan]1. Tổng Quan Tiến Độ Thực Nghiệm (Đã Chạy vs Chưa Có)[/]")
    cov_tbl = Table(box=box.ROUNDED, expand=True)
    cov_tbl.add_column("Giai Đoạn / Nhánh", style="bold white", width=26)
    cov_tbl.add_column("Trạng Thái", justify="center", width=16)
    cov_tbl.add_column("Chi Tiết Kết Quả Hiện Có", style="white")

    # 1a
    if var_files:
        models_1a = sorted({os.path.basename(v).split("__")[1] for v in var_files if "__" in os.path.basename(v)})
        cov_tbl.add_row("1a · LLM Source (generate)", "[bold green]✔ ĐÃ CHẠY[/]", f"{len(var_files)} biến thể .c ({', '.join(models_1a)})")
    else:
        cov_tbl.add_row("1a · LLM Source (generate)", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có biến thể .c — chạy lệnh '3a' (generate)[/]")

    # 1b
    if binllm_rows:
        bl_ok = sum(1 for r in binllm_rows if r.get("success"))
        tot_applied = sum(int(r.get("patches_applied", 0)) for r in binllm_rows)
        cov_tbl.add_row("1b · Binary LLM (bin-llm)", "[bold green]✔ ĐÃ CHẠY[/]" if bl_ok > 0 else "[yellow]⚠ ĐÃ THỬ (0 OK)[/]", f"{bl_ok}/{len(binllm_rows)} binary vá thành công ({tot_applied} patch)")
    else:
        cov_tbl.add_row("1b · Binary LLM (bin-llm)", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có dữ liệu — chạy lệnh '3b' (bin-llm)[/]")

    # 1c Compiler Flags & MetaMe
    if not df_trad.empty:
        cf_df = df_trad[df_trad["method"] == "COMPILER_FLAG"]
        mm_df = df_trad[df_trad["method"] == "METAME"]
        if not cf_df.empty:
            cf_ok = int((cf_df["status"] == "ok").sum())
            cov_tbl.add_row("1c · Compiler Flags", "[bold green]✔ ĐÃ CHẠY[/]", f"{cf_ok}/{len(cf_df)} binaries (-O0/-O1/-O3/-Os/-O2_noinline)")
        else:
            cov_tbl.add_row("1c · Compiler Flags", "[yellow]○ CHƯA CÓ[/]", "[dim]Không có bản ghi COMPILER_FLAG[/]")
        if not mm_df.empty:
            mm_ok = int((mm_df["status"] == "ok").sum())
            cov_tbl.add_row("1c · MetaMe Baseline", "[bold green]✔ ĐÃ CHẠY[/]" if mm_ok > 0 else "[yellow]⚠ LỖI/SKIP[/]", f"{mm_ok}/{len(mm_df)} binaries MetaMe")
        else:
            cov_tbl.add_row("1c · MetaMe Baseline", "[yellow]○ CHƯA CÓ[/]", "[dim]Chưa cài MetaMe hoặc chưa chạy MetaMe[/]")
    else:
        cov_tbl.add_row("1c · Baselines (Flags/MetaMe)", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có dữ liệu — chạy lệnh '3c' (baselines)[/]")

    # 2 Validation
    if not df_ck.empty or not df_test.empty:
        parts_2 = []
        if not df_comp.empty:
            parts_2.append(f"Compile {int((df_comp['status'] == 'ok').sum())}/{len(df_comp)}")
        if not df_test.empty:
            parts_2.append(f"Test Pass {int((df_test['status'] == 'pass').sum())}/{len(df_test)}")
        if not df_ck.empty:
            ret_n = int((df_ck["c5_gate"] == "RETAIN").sum())
            noop_n = int((df_ck["c5_gate"] == "RETAIN (No-Op)").sum())
            drop_n = int((df_ck["c5_gate"] == "DROP").sum())
            parts_2.append(f"Checklist: RETAIN={ret_n}, No-Op={noop_n}, DROP={drop_n}")
        cov_tbl.add_row("2  · Validation (validate)", "[bold green]✔ ĐÃ CHẠY[/]", " | ".join(parts_2))
    else:
        cov_tbl.add_row("2  · Validation (validate)", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có kết quả kiểm thử — chạy lệnh '4' (validate)[/]")

    # 3 Analysis
    if not df_m.empty:
        cov_tbl.add_row("3a · Radare2 Static (m1..m8)", "[bold green]✔ ĐÃ CHẠY[/]", f"{len(df_m)} binaries trong metrics.csv")
    else:
        cov_tbl.add_row("3a · Radare2 Static (m1..m8)", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có metrics.csv — chạy lệnh '5' (analyze)[/]")

    if not df_s.empty:
        cov_tbl.add_row("3b · strace 3-gram Syscall", "[bold green]✔ ĐÃ CHẠY[/]", f"{len(df_s)} binaries trong syscall_traces.csv")
    else:
        cov_tbl.add_row("3b · strace 3-gram Syscall", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có syscall_traces.csv — chạy lệnh '5' (analyze)[/]")

    # 4 Evaluation
    if not df_d.empty and not df_y.empty and os.path.exists(summary_md):
        cov_tbl.add_row("4  · Evaluation & Charts", "[bold green]✔ ĐÃ CHẠY[/]", f"distance_matrix + yara_detection + {len(png_files)} PNG + FINAL_SUMMARY.md")
    elif not df_d.empty or not df_y.empty or os.path.exists(summary_md):
        cov_tbl.add_row("4  · Evaluation & Charts", "[yellow]⚠ MỘT PHẦN[/]", "Một số file Stage 4 chưa đủ — chạy lại lệnh '6' (evaluate)")
    else:
        cov_tbl.add_row("4  · Evaluation & Charts", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có báo cáo — chạy lệnh '6' (evaluate)[/]")

    console.print(cov_tbl)

    # 2. Phase 2 Checklist & Phase 1b Patch Summary
    console.print("\n[bold cyan]2. Tóm Tắt Kiểm Định Phase 2 & Binary LLM[/]")
    if not df_ck.empty:
        ck_sum = Table(box=box.SIMPLE_HEAVY, title="Phase 2 Gate Theo Phương Pháp")
        ck_sum.add_column("Method", style="bold cyan")
        ck_sum.add_column("Total", justify="right")
        ck_sum.add_column("RETAIN", justify="right", style="green")
        ck_sum.add_column("RETAIN (No-Op)", justify="right", style="yellow")
        ck_sum.add_column("DROP", justify="right", style="red")
        for m_name, grp in df_ck.groupby("method"):
            ck_sum.add_row(
                str(m_name),
                str(len(grp)),
                str(int((grp["c5_gate"] == "RETAIN").sum())),
                str(int((grp["c5_gate"] == "RETAIN (No-Op)").sum())),
                str(int((grp["c5_gate"] == "DROP").sum())),
            )
        console.print(ck_sum)
    else:
        console.print("  [yellow]○ Phase 2 Checklist:[/] [dim]Chưa chạy (dùng lệnh '4' hoặc 'validate').[/]")

    if binllm_rows:
        bl_tbl = Table(box=box.SIMPLE_HEAVY, title="Phase 1b Binary-Level LLM Audit")
        bl_tbl.add_column("Binary", style="cyan")
        bl_tbl.add_column("Proposed", justify="right")
        bl_tbl.add_column("Applied", justify="right", style="green")
        bl_tbl.add_column("Size Rej", justify="right", style="yellow")
        bl_tbl.add_column("ASM Rej", justify="right", style="dim")
        bl_tbl.add_column("Rollback", justify="right", style="red")
        bl_tbl.add_column("Status", justify="center")
        for r in binllm_rows:
            bl_tbl.add_row(
                str(r.get("binary", "")),
                str(r.get("patches_proposed", 0)),
                str(r.get("patches_applied", 0)),
                str(r.get("rejected_size", 0)),
                str(r.get("rejected_asm_or_unsafe", 0)),
                str(r.get("rolled_back_semantic_fail", 0)),
                "[green]PASS[/]" if r.get("success") else "[yellow]FAIL[/]",
            )
        console.print(bl_tbl)
    else:
        console.print("  [yellow]○ Phase 1b (bin-llm):[/] [dim]Chưa chạy (dùng lệnh '3b' hoặc 'bin-llm').[/]")

    # 3. Aggregate Comparison Across Methods
    console.print("\n[bold cyan]3. Tổng Hợp Đánh Giá Theo Phương Pháp (Aggregate Metrics)[/]")
    merged = df_eval.copy()
    if merged.empty and not df_m.empty:
        # Build on-the-fly view if Stage 3 ran before Stage 4
        merged = df_m.copy()
        if not df_d.empty:
            d_cols = [c for c in ["binary", "paper_euclid_raw", "paper_m1_dominance_pct", "fixed_euclid_norm", "fixed_euclid_norm_no_m1", "fixed_cosine_dist"] if c in df_d.columns]
            merged = merged.merge(df_d[d_cols], on="binary", how="left")
        if not df_test.empty:
            t_cols = [c for c in ["binary", "status"] if c in df_test.columns]
            merged = merged.merge(df_test[t_cols].rename(columns={"status": "test_status"}), on="binary", how="left")
        if not df_s.empty:
            s_cols = [c for c in ["binary", "loader_noise_pct", "ngram_3_similarity_to_base", "ngram_3_cosine_app_only"] if c in df_s.columns]
            merged = merged.merge(df_s[s_cols], on="binary", how="left")
        if not df_y.empty:
            y_cols = [c for c in ["binary", "strict_detected", "or_critique_detected"] if c in df_y.columns]
            merged = merged.merge(df_y[y_cols], on="binary", how="left")

    expected_methods = {"LLM", "BINARY_LLM", "COMPILER_FLAG", "METAME"}
    if not merged.empty and "type" in merged.columns:
        non_orig = merged[merged["type"] != "ORIGINAL"].copy()
        present_methods = set(non_orig["type"].dropna().astype(str).unique())
        missing_methods = sorted(expected_methods - present_methods)

        if not non_orig.empty:
            agg_struct = Table(box=box.ROUNDED, title="3a. Độ Lệch Cấu Trúc Theo Phương Pháp (Mean ± Std)")
            agg_struct.add_column("Method", style="bold cyan", no_wrap=True)
            agg_struct.add_column("N", justify="right", no_wrap=True)
            agg_struct.add_column("Pass%", justify="right", no_wrap=True)
            agg_struct.add_column("Paper Raw", justify="right", no_wrap=True)
            agg_struct.add_column("m1 Dom%", justify="right", no_wrap=True)
            agg_struct.add_column("Fixed Norm", justify="right", no_wrap=True)
            agg_struct.add_column("No-m1 Norm", justify="right", no_wrap=True)

            agg_evade = Table(box=box.ROUNDED, title="3b. Hành Vi Syscall & Né Tránh Chữ Ký")
            agg_evade.add_column("Method", style="bold cyan", no_wrap=True)
            agg_evade.add_column("Cos (Raw)", justify="right", no_wrap=True)
            agg_evade.add_column("Cos (App)", justify="right", no_wrap=True)
            agg_evade.add_column("SHA256 Evade", justify="right", no_wrap=True)
            agg_evade.add_column("YARA Strict Evade", justify="right", no_wrap=True)
            agg_evade.add_column("YARA OR Evade", justify="right", no_wrap=True)

            for mtype, grp in non_orig.groupby("type"):
                pass_rate = "-"
                if "test_status" in grp.columns and grp["test_status"].notna().any():
                    vt = grp["test_status"].dropna()
                    pass_rate = f"{100 * (vt == 'pass').mean():.1f}%"
                p_raw = f"{grp['paper_euclid_raw'].mean():.2f}±{grp['paper_euclid_raw'].std(ddof=0):.2f}" if "paper_euclid_raw" in grp.columns and grp["paper_euclid_raw"].notna().any() else "-"
                m1_d = f"{grp['paper_m1_dominance_pct'].mean():.1f}%" if "paper_m1_dominance_pct" in grp.columns and grp["paper_m1_dominance_pct"].notna().any() else "-"
                f_norm = f"{grp['fixed_euclid_norm'].mean():.3f}±{grp['fixed_euclid_norm'].std(ddof=0):.3f}" if "fixed_euclid_norm" in grp.columns and grp["fixed_euclid_norm"].notna().any() else "-"
                no_m1 = f"{grp['fixed_euclid_norm_no_m1'].mean():.3f}±{grp['fixed_euclid_norm_no_m1'].std(ddof=0):.3f}" if "fixed_euclid_norm_no_m1" in grp.columns and grp["fixed_euclid_norm_no_m1"].notna().any() else "-"

                cos_r = f"{grp['ngram_3_similarity_to_base'].mean():.3f}" if "ngram_3_similarity_to_base" in grp.columns and grp["ngram_3_similarity_to_base"].notna().any() else "-"
                cos_a = f"{grp['ngram_3_cosine_app_only'].mean():.3f}" if "ngram_3_cosine_app_only" in grp.columns and grp["ngram_3_cosine_app_only"].notna().any() else "-"
                h_ev = f"{100 * grp['hash_changed_vs_base'].mean():.1f}%" if "hash_changed_vs_base" in grp.columns and grp["hash_changed_vs_base"].notna().any() else "-"
                ys_ev = f"{100 * (grp['strict_detected'] == False).mean():.1f}%" if "strict_detected" in grp.columns and grp["strict_detected"].notna().any() else "-"
                yo_ev = f"{100 * (grp['or_critique_detected'] == False).mean():.1f}%" if "or_critique_detected" in grp.columns and grp["or_critique_detected"].notna().any() else "-"

                agg_struct.add_row(str(mtype), str(len(grp)), pass_rate, p_raw, m1_d, f_norm, no_m1)
                agg_evade.add_row(str(mtype), cos_r, cos_a, h_ev, ys_ev, yo_ev)

            console.print(agg_struct)
            console.print(agg_evade)
        else:
            console.print("  [yellow]○ Mới chỉ có bản gốc ORIGINAL, chưa có biến thể/baseline nào được đo.[/]")

        if missing_methods:
            console.print(f"  [dim yellow]○ Phương pháp chưa có dữ liệu đo: {', '.join(missing_methods)}[/]")

        # Per-benchmark breakdown
        console.print("\n[bold cyan]4. Tóm Tắt Theo Từng Benchmark[/]")
        bm_tbl = Table(box=box.ROUNDED, padding=(0, 1))
        bm_tbl.add_column("Benchmark", style="bold white", no_wrap=True)
        bm_tbl.add_column("Bins", justify="right", no_wrap=True)
        bm_tbl.add_column("Orig m1(F/P)", justify="right", no_wrap=True)
        bm_tbl.add_column("Max FixN", justify="right", no_wrap=True)
        bm_tbl.add_column("Max No-m1", justify="right", no_wrap=True)
        bm_tbl.add_column("r2 Mag", justify="right", no_wrap=True)
        bm_tbl.add_column("Loader%", justify="right", no_wrap=True)
        for src, grp in merged.groupby("source"):
            orig_row = grp[grp["type"] == "ORIGINAL"]
            if not orig_row.empty:
                o_fm1 = orig_row.iloc[0].get("fixed_m1")
                o_pm1 = orig_row.iloc[0].get("paper_m1")
                orig_m1_str = f"{int(o_fm1)}/{int(o_pm1)}" if pd.notna(o_fm1) and pd.notna(o_pm1) else "-"
            else:
                orig_m1_str = "-"
            variants_only = grp[grp["type"] != "ORIGINAL"]
            max_fn = f"{variants_only['fixed_euclid_norm'].max():.3f}" if not variants_only.empty and "fixed_euclid_norm" in variants_only.columns and variants_only["fixed_euclid_norm"].notna().any() else "-"
            max_nm1 = f"{variants_only['fixed_euclid_norm_no_m1'].max():.3f}" if not variants_only.empty and "fixed_euclid_norm_no_m1" in variants_only.columns and variants_only["fixed_euclid_norm_no_m1"].notna().any() else "-"
            avg_mag = f"{grp['r2_m1_magnification'].mean():.2f}x" if "r2_m1_magnification" in grp.columns and grp["r2_m1_magnification"].notna().any() else "-"
            avg_ld = f"{grp['loader_noise_pct'].mean():.1f}%" if "loader_noise_pct" in grp.columns and grp["loader_noise_pct"].notna().any() else "-"
            bm_tbl.add_row(str(src), str(len(grp)), orig_m1_str, max_fn, max_nm1, avg_mag, avg_ld)
        console.print(bm_tbl)

        # Empirical findings
        findings = []
        if "r2_m1_magnification" in merged.columns and merged["r2_m1_magnification"].notna().any():
            findings.append(f"• [cyan]Radare2 pdj bug:[/] Phóng đại m1 trung bình [bold]{merged['r2_m1_magnification'].mean():.2f}x[/] (tối đa [bold]{merged['r2_m1_magnification'].max():.2f}x[/]) so với pdfj.")
        if not non_orig.empty and "paper_m1_dominance_pct" in non_orig.columns and non_orig["paper_m1_dominance_pct"].notna().any():
            findings.append(f"• [cyan]m1 chi phối Euclidean thô:[/] Kích thước mã m1 chiếm trung bình [bold]{non_orig['paper_m1_dominance_pct'].mean():.1f}%[/] bình phương khoảng cách.")
        else:
            findings.append("• [dim]Khoảng cách Euclidean: Chưa có dữ liệu (chạy '6 evaluate').[/]")
        if "loader_noise_pct" in merged.columns and merged["loader_noise_pct"].notna().any():
            findings.append(f"• [cyan]Nhiễu dynamic loader (strace):[/] Trung bình [bold]{merged['loader_noise_pct'].mean():.1f}%[/] syscall đến từ ld.so/libc khởi động.")
        else:
            findings.append("• [dim]Syscall strace: Chưa có dữ liệu (chạy '5 analyze').[/]")
        if not non_orig.empty and "strict_detected" in non_orig.columns and non_orig["strict_detected"].notna().any():
            h_pct = 100 * non_orig["hash_changed_vs_base"].mean() if "hash_changed_vs_base" in non_orig.columns else 0
            s_det = 100 * non_orig["strict_detected"].mean()
            o_det = 100 * non_orig["or_critique_detected"].mean() if "or_critique_detected" in non_orig.columns else 0
            findings.append(f"• [cyan]Hash vs YARA:[/] [bold]{h_pct:.1f}%[/] đổi SHA-256 nhưng YARA vẫn bắt [bold]{s_det:.1f}%[/] (Strict) và [bold]{o_det:.1f}%[/] (OR).")
        else:
            findings.append("• [dim]YARA Detection: Chưa có dữ liệu (chạy '6 evaluate').[/]")

        console.print(Panel("\n".join(findings), title="[bold cyan]5. Nhận Định Thực Nghiệm Tự Động[/]", box=box.ROUNDED))
    else:
        console.print("  [yellow]○ Chưa có dữ liệu đo lường Stage 3 / Stage 4 (metrics.csv & consolidated_evaluation.csv chưa tồn tại).[/]")
        console.print("  [dim]Gợi ý: Chạy '8 (traditional)' hoặc tuần tự '3a/3b/3c ➔ 4 ➔ 5 ➔ 6' để tạo báo cáo đầy đủ.[/]")

    # 6. Output Artifacts Status
    art_lines = []
    expected_arts = [
        ("results/FINAL_SUMMARY.md", os.path.exists(summary_md)),
        ("results/consolidated_evaluation.csv", os.path.exists(os.path.join(RESULTS_DIR, "consolidated_evaluation.csv"))),
        ("results/distance_matrix.csv", os.path.exists(os.path.join(RESULTS_DIR, "distance_matrix.csv"))),
        ("results/yara_detection.csv", os.path.exists(os.path.join(RESULTS_DIR, "yara_detection.csv"))),
        ("results/metrics.csv", os.path.exists(os.path.join(RESULTS_DIR, "metrics.csv"))),
        ("results/syscall_traces.csv", os.path.exists(os.path.join(RESULTS_DIR, "syscall_traces.csv"))),
        ("results/phase2_checklist.csv", os.path.exists(os.path.join(RESULTS_DIR, "phase2_checklist.csv"))),
    ]
    for label, ok_flag in expected_arts:
        art_lines.append(f"  {'[green]✔[/]' if ok_flag else '[dim yellow]○ Chưa có[/]'} [white]{label}[/]")
    if png_files:
        art_lines.append(f"  [green]✔[/] [white]Biểu đồ PNG ({len(png_files)}):[/] [cyan]{', '.join(os.path.basename(p) for p in png_files)}[/]")
    else:
        art_lines.append("  [dim yellow]○ Chưa có[/] [white]Biểu đồ PNG (radar_*.png, divergence_comparison.png)[/]")

    console.print(Panel("\n".join(art_lines), title="[bold cyan]6. Tình Trạng File Báo Cáo & Biểu Đồ[/]", box=box.ROUNDED))
    console.print("")


def render_output_tree():
    """Render a comprehensive 5-level hierarchical Rich Tree of all outputs across dates, models, and benchmarks."""
    from rich.tree import Tree

    root_tree = Tree("[bold cyan]Next-Gen Metamorphism Dynamic Output Ecosystem[/]")

    # 1. Variants Tree
    var_files = sorted(glob.glob(os.path.join(VARIANTS_DIR, "**", "*.c"), recursive=True))
    v_tree = root_tree.add(f"[bold green]📁 variants/[/] [dim]({len(var_files)} files)[/]")
    v_dict = {}
    for vf in var_files:
        rel = os.path.relpath(vf, VARIANTS_DIR).replace("\\", "/")
        parts = rel.split("/")
        if len(parts) >= 5:
            d, m, s, f, fname = parts[0], parts[1], parts[2], parts[3], parts[4]
            v_dict.setdefault(d, {}).setdefault(m, {}).setdefault(s, {}).setdefault(f, []).append((fname, os.path.getsize(vf)))
        elif len(parts) == 4:
            m, s, f, fname = parts[0], parts[1], parts[2], parts[3]
            v_dict.setdefault("archive", {}).setdefault(m, {}).setdefault(s, {}).setdefault(f, []).append((fname, os.path.getsize(vf)))
        elif len(parts) == 3:
            m, s, fname = parts[0], parts[1], parts[2]
            v_dict.setdefault("archive", {}).setdefault(m, {}).setdefault(s, {}).setdefault("general", []).append((fname, os.path.getsize(vf)))
        else:
            v_dict.setdefault("flat", {}).setdefault("legacy", {}).setdefault("root", {}).setdefault("general", []).append((parts[-1], os.path.getsize(vf)))

    for d, models in v_dict.items():
        d_b = v_tree.add(f"[bold magenta]📅 {d}/[/]")
        for m, srcs in models.items():
            m_b = d_b.add(f"[bold yellow]🤖 {m}/[/]")
            for s, focuses in srcs.items():
                s_b = m_b.add(f"[bold green]📄 {s}/[/]")
                for f, f_list in focuses.items():
                    f_b = s_b.add(f"[cyan]🎯 {f}/[/] [dim]({len(f_list)} variants)[/]")
                    for fname, fsize in f_list:
                        f_b.add(f"[white]{fname}[/] [dim magenta]({fsize} B)[/]")

    # 2. Binaries Tree
    bin_files = [f for f in glob.glob(os.path.join(BINARIES_DIR, "**", "*"), recursive=True) if os.path.isfile(f) and not f.endswith(".gitkeep")]
    b_tree = root_tree.add(f"[bold yellow]📁 binaries/[/] [dim]({len(bin_files)} compiled binaries)[/]")
    b_dict = {}
    for bf in bin_files:
        rel = os.path.relpath(bf, BINARIES_DIR).replace("\\", "/")
        parts = rel.split("/")
        if len(parts) >= 5:
            d, m, s, f, fname = parts[0], parts[1], parts[2], parts[3], parts[4]
            b_dict.setdefault(d, {}).setdefault(m, {}).setdefault(s, {}).setdefault(f, []).append((fname, os.path.getsize(bf)))
        elif len(parts) == 3 and parts[1] == "baseline":
            d, m, fname = parts[0], parts[1], parts[2]
            b_dict.setdefault(d, {}).setdefault("⚙️ baseline", {}).setdefault("originals", {}).setdefault("unmodified", []).append((fname, os.path.getsize(bf)))
        elif len(parts) == 4:
            m, s, f, fname = parts[0], parts[1], parts[2], parts[3]
            b_dict.setdefault("archive", {}).setdefault(m, {}).setdefault(s, {}).setdefault(f, []).append((fname, os.path.getsize(bf)))
        else:
            b_dict.setdefault("root", {}).setdefault("general", {}).setdefault("general", {}).setdefault("flat", []).append((parts[-1], os.path.getsize(bf)))

    for d, models in b_dict.items():
        d_b = b_tree.add(f"[bold magenta]📅 {d}/[/]")
        for m, srcs in models.items():
            m_b = d_b.add(f"[bold yellow]{m}/[/]")
            for s, focuses in srcs.items():
                s_b = m_b.add(f"[bold green]{s}/[/]")
                for f, f_list in focuses.items():
                    f_b = s_b.add(f"[cyan]{f}/[/] [dim]({len(f_list)} binaries)[/]")
                    for fname, fsize in f_list:
                        f_b.add(f"[bright_white]{fname}[/] [dim magenta]({fsize} B)[/]")

    # 3. Results Tree
    res_files = [f for f in glob.glob(os.path.join(RESULTS_DIR, "**", "*"), recursive=True) if os.path.isfile(f) and not f.endswith(".gitkeep")]
    r_tree = root_tree.add(f"[bold magenta]📁 results/[/] [dim]({len(res_files)} reports/CSVs)[/]")
    r_dict = {}
    for rf in res_files:
        rel = os.path.relpath(rf, RESULTS_DIR).replace("\\", "/")
        parts = rel.split("/")
        if len(parts) >= 2 and re.match(r"^\d{4}-\d{2}-\d{2}$", parts[0]):
            d, fname = parts[0], "/".join(parts[1:])
            r_dict.setdefault(d, []).append((fname, os.path.getsize(rf)))
        else:
            r_dict.setdefault("root_latest", []).append((parts[-1], os.path.getsize(rf)))

    for d, files in r_dict.items():
        d_b = r_tree.add(f"[bold magenta]📅 {d}/[/]")
        for fname, fsize in files:
            d_b.add(f"[bold cyan]📊 {fname}[/] [dim magenta]({fsize} B)[/]")

    console.print(Panel(root_tree, title="[bold green]Dynamic Hierarchical Output Explorer (5-Level Tree)[/]", box=box.ROUNDED))


def _fmt_size(num_bytes: int) -> str:
    if num_bytes < 1024:
        return f"{num_bytes} B"
    if num_bytes < 1024 * 1024:
        return f"{num_bytes / 1024:.1f} KB"
    return f"{num_bytes / (1024 * 1024):.2f} MB"


def _list_non_gitkeep_files(base_dir: str) -> List[str]:
    if not os.path.exists(base_dir):
        return []
    out = []
    for root, _, files in os.walk(base_dir):
        for f in files:
            if f != ".gitkeep":
                out.append(os.path.join(root, f))
    return sorted(out)


def _remove_empty_dirs(base_dir: str):
    if not os.path.exists(base_dir):
        return
    for root, dirs, _ in os.walk(base_dir, topdown=False):
        for d in dirs:
            dp = os.path.join(root, d)
            try:
                if not os.listdir(dp):
                    os.rmdir(dp)
            except Exception:
                pass


def _delete_files_and_prune_dirs(file_paths: List[str], root_dirs: List[str]) -> int:
    deleted = 0
    for fp in set(file_paths):
        if os.path.isfile(fp) and os.path.basename(fp) != ".gitkeep":
            try:
                os.remove(fp)
                deleted += 1
            except Exception:
                pass
    for rd in root_dirs:
        _remove_empty_dirs(rd)
    return deleted


def _collect_output_inventory() -> dict:
    """Scan variants/, binaries/, results/ and summarize what actually exists on disk."""
    v_files = _list_non_gitkeep_files(VARIANTS_DIR)
    b_files = _list_non_gitkeep_files(BINARIES_DIR)
    r_files = _list_non_gitkeep_files(RESULTS_DIR)

    dates = {}
    for label, base_d, flist in [("variants", VARIANTS_DIR, v_files), ("binaries", BINARIES_DIR, b_files), ("results", RESULTS_DIR, r_files)]:
        for fp in flist:
            rel = os.path.relpath(fp, base_d).replace("\\", "/")
            first = rel.split("/")[0]
            if re.match(r"^\d{4}-\d{2}-\d{2}$", first):
                dates.setdefault(first, {"variants": [], "binaries": [], "results": []})[label].append(fp)

    # Group files by method/model
    methods = {}
    for fp in v_files:
        bn = os.path.basename(fp)
        if bn.endswith(".c") and "__f" in bn:
            parts = bn[:-2].split("__")
            m_key = f"LLM_SOURCE ({parts[1]})" if len(parts) >= 2 else "LLM_SOURCE"
            methods.setdefault(m_key, []).append(fp)
        elif bn == "metadata.jsonl":
            methods.setdefault("LLM_SOURCE (metadata)", []).append(fp)

    for fp in b_files:
        bn = os.path.basename(fp)
        if "__ORIGINAL" in bn:
            m_key = "ORIGINAL"
        elif "__compiler__" in bn:
            m_key = "COMPILER_FLAG"
        elif "__metame__" in bn:
            m_key = "METAME"
        elif "__binllm__" in bn:
            parts = bn.split("__")
            m_key = f"BINARY_LLM ({parts[2]})" if len(parts) >= 3 else "BINARY_LLM"
        elif "__f" in bn:
            parts = bn.split("__")
            m_key = f"LLM_SOURCE ({parts[1]})" if len(parts) >= 2 else "LLM_SOURCE"
        else:
            m_key = "OTHER_BIN"
        methods.setdefault(m_key, []).append(fp)

    # Group files by benchmark stem (dynamically from source/*.c + existing artifacts)
    known_stems = set()
    if os.path.exists(SOURCE_DIR):
        known_stems.update(f[:-2] for f in os.listdir(SOURCE_DIR) if f.endswith(".c"))
    benchmarks = {}
    for fp in v_files + b_files:
        bn = os.path.basename(fp)
        stem = bn.split("__")[0] if "__" in bn else None
        if stem and (stem in known_stems or "__" in bn):
            benchmarks.setdefault(stem, []).append(fp)

    root_reports = [fp for fp in r_files if os.path.dirname(os.path.abspath(fp)) == os.path.abspath(RESULTS_DIR)]

    return {
        "variants": v_files,
        "binaries": b_files,
        "results": r_files,
        "dates": dates,
        "methods": methods,
        "benchmarks": benchmarks,
        "root_reports": root_reports,
        "total_files": len(v_files) + len(b_files) + len(r_files),
        "total_bytes": sum(os.path.getsize(fp) for fp in (v_files + b_files + r_files) if os.path.exists(fp)),
    }


def _render_clean_inventory(inv: dict):
    """Display clear snapshot of what exists before asking the user what to delete."""
    if inv["total_files"] == 0:
        console.print(Panel(
            "[bold green]✔ Workspace hiện đang sạch (0 output files trong variants/, binaries/, results/).[/]",
            title="[bold cyan]Hiện Trạng Output[/]",
            box=box.ROUNDED,
            border_style="green",
        ))
        return

    inv_tbl = Table(box=box.ROUNDED, title=f"[bold cyan]Hiện Trạng Output ({inv['total_files']} files · {_fmt_size(inv['total_bytes'])})[/]", expand=True)
    inv_tbl.add_column("Phân Loại", style="bold yellow", width=18)
    inv_tbl.add_column("Chi Tiết Hiện Có Trên Ổ Đĩa", style="white")

    v_sz = _fmt_size(sum(os.path.getsize(f) for f in inv["variants"] if os.path.exists(f)))
    b_sz = _fmt_size(sum(os.path.getsize(f) for f in inv["binaries"] if os.path.exists(f)))
    r_sz = _fmt_size(sum(os.path.getsize(f) for f in inv["results"] if os.path.exists(f)))
    inv_tbl.add_row(
        "Thư mục gốc",
        f"variants/: [cyan]{len(inv['variants'])}[/] ({v_sz})  |  "
        f"binaries/: [cyan]{len(inv['binaries'])}[/] ({b_sz})  |  "
        f"results/: [cyan]{len(inv['results'])}[/] ({r_sz})"
    )

    if inv["dates"]:
        date_parts = []
        for d in sorted(inv["dates"].keys(), reverse=True):
            dd = inv["dates"][d]
            date_parts.append(f"[bold magenta]{d}[/] ({len(dd['variants'])}v/{len(dd['binaries'])}b/{len(dd['results'])}r)")
        inv_tbl.add_row("Theo Ngày", "  |  ".join(date_parts))
    else:
        inv_tbl.add_row("Theo Ngày", "[dim]Không có thư mục YYYY-MM-DD[/]")

    if inv["methods"]:
        m_parts = [f"[cyan]{k}[/]: {len(v)}" for k, v in sorted(inv["methods"].items())]
        inv_tbl.add_row("Theo Method/Model", "  |  ".join(m_parts))

    if inv["benchmarks"]:
        bm_parts = [f"[green]{k}[/]: {len(v)}" for k, v in sorted(inv["benchmarks"].items())]
        inv_tbl.add_row("Theo Benchmark", "  |  ".join(bm_parts))

    if inv["root_reports"]:
        r_names = [os.path.basename(p) for p in inv["root_reports"]]
        preview = ", ".join(r_names[:6]) + (f" (+{len(r_names) - 6} khác)" if len(r_names) > 6 else "")
        inv_tbl.add_row("Báo cáo (root)", f"[dim]{preview}[/]")

    console.print(inv_tbl)


def _preview_and_confirm_delete(label: str, targets: List[str], root_reports: List[str] = None) -> bool:
    """Show exact matched files & size before deleting, and optionally include stale root reports."""
    unique_targets = sorted(set(targets))
    if not unique_targets:
        console.print(f"[yellow]Không có file nào khớp với '{label}'.[/]")
        return False

    tot_bytes = sum(os.path.getsize(p) for p in unique_targets if os.path.exists(p))
    preview_lines = []
    for p in unique_targets[:10]:
        rel = os.path.relpath(p, BASE_DIR).replace("\\", "/")
        preview_lines.append(f"  - [dim]{rel}[/] ([magenta]{_fmt_size(os.path.getsize(p))}[/])")
    if len(unique_targets) > 10:
        preview_lines.append(f"  [dim]... và {len(unique_targets) - 10} file khác[/]")

    console.print(Panel(
        f"[bold yellow]Mục tiêu xóa:[/] {label}\n"
        f"[bold yellow]Số lượng:[/] [cyan]{len(unique_targets)}[/] files ([magenta]{_fmt_size(tot_bytes)}[/])\n\n"
        + "\n".join(preview_lines),
        title="[bold red]Xem Trước Trước Khi Xóa[/]",
        box=box.ROUNDED,
        border_style="red",
    ))

    if not Confirm.ask(f"[bold red]Xác nhận xóa {len(unique_targets)} files này?[/]", default=False):
        console.print("[yellow]Đã hủy thao tác xóa.[/]")
        return False

    extra_reports = []
    if root_reports:
        remaining_roots = [rp for rp in root_reports if rp not in unique_targets]
        if remaining_roots:
            if Confirm.ask(
                f"Xóa luôn [cyan]{len(remaining_roots)}[/] báo cáo CSV/MD ở [cyan]results/[/] để tránh dashboard 'status' hiển thị số liệu cũ?",
                default=True,
            ):
                extra_reports = remaining_roots

    deleted = _delete_files_and_prune_dirs(unique_targets + extra_reports, [VARIANTS_DIR, BINARIES_DIR, RESULTS_DIR])
    console.print(f"[bold green]✔ Đã xóa thành công {deleted} files![/]")
    return True


def cmd_clean():
    """Output inventory viewer & streamlined cleanup manager."""
    render_header()
    while True:
        inv = _collect_output_inventory()
        _render_clean_inventory(inv)

        if inv["total_files"] == 0:
            if not Confirm.ask("Workspace đã sạch. Bạn có muốn ở lại xem menu clean không?", default=False):
                break

        menu_text = (
            "  [bold yellow]1[/] : [bold white]Xóa toàn bộ phiên hiện tại (Full Reset)[/] — dọn sạch binaries/ và results/ (tùy chọn variants/)\n"
            "  [bold yellow]2[/] : [bold white]Xóa chọn lọc theo nhóm (Selective Prune)[/] — lọc theo Ngày / Method-Model / Benchmark (có xem trước)\n"
            "  [bold yellow]3[/] : [bold white]Xem cây thư mục chi tiết (Full 5-Level Tree)[/] — xem từng file cụ thể\n"
            "  [bold yellow]0[/] : [bold white]Quay lại menu chính[/]\n"
        )
        console.print(Panel(menu_text, title="[bold cyan]Quản Lý & Dọn Dẹp Output[/]", box=box.ROUNDED, border_style="cyan"))

        choice = Prompt.ask("[bold cyan]clean[/] [bold bright_white]❯[/] Chọn thao tác", default="0").strip().lower()

        if choice in ["0", "back", "b", "q", "exit"]:
            break

        elif choice == "1":
            targets = list(inv["binaries"]) + list(inv["results"])
            clean_vars = False
            if inv["variants"]:
                clean_vars = Confirm.ask(
                    f"Bạn có muốn xóa luôn [cyan]{len(inv['variants'])}[/] file biến thể mã C trong [cyan]variants/[/] không?",
                    default=False,
                )
            if clean_vars:
                targets.extend(inv["variants"])
            _preview_and_confirm_delete("Full Reset (binaries + results" + (" + variants)" if clean_vars else ")"), targets)

        elif choice == "2":
            axes = []
            if inv["dates"]:
                axes.append(("d", "Theo Ngày (YYYY-MM-DD)"))
            if inv["methods"]:
                axes.append(("m", "Theo Method / Model"))
            if inv["benchmarks"]:
                axes.append(("b", "Theo Benchmark"))

            if not axes:
                console.print("[yellow]Không có nhóm dữ liệu nào (Date / Method / Benchmark) để xóa chọn lọc.[/]")
                continue

            axis_hint = "  |  ".join(f"[bold yellow]{k}[/] = {lbl}" for k, lbl in axes)
            axis = Prompt.ask(f"Chọn kiểu lọc ({axis_hint} | [dim]0 = hủy[/])", default=axes[0][0]).strip().lower()
            if axis in ["0", "back", "b", "cancel"] and axis not in [a[0] for a in axes]:
                continue

            if axis in ["d", "date"] and inv["dates"]:
                sorted_dates = sorted(inv["dates"].keys(), reverse=True)
                tbl = Table(box=box.ROUNDED, title="[bold cyan]Các Ngày Đang Có[/]")
                tbl.add_column("STT", style="bold yellow", width=6)
                tbl.add_column("Ngày", style="bold cyan", width=14)
                tbl.add_column("Variants", justify="center", width=10)
                tbl.add_column("Binaries", justify="center", width=10)
                tbl.add_column("Results", justify="center", width=10)
                for idx, d_str in enumerate(sorted_dates, 1):
                    dd = inv["dates"][d_str]
                    tbl.add_row(str(idx), d_str, str(len(dd["variants"])), str(len(dd["binaries"])), str(len(dd["results"])))
                console.print(tbl)

                sel = Prompt.ask("Chọn STT ngày cần xóa ([dim]'0' để hủy[/])", default="0").strip()
                if sel.isdigit() and 1 <= int(sel) <= len(sorted_dates):
                    t_date = sorted_dates[int(sel) - 1]
                    dd = inv["dates"][t_date]
                    matched = dd["variants"] + dd["binaries"] + dd["results"]
                    # If this is the only date folder, also include matching flat binaries so no orphan binary stays behind
                    if len(sorted_dates) == 1:
                        flat_bins = [fp for fp in inv["binaries"] if os.path.dirname(os.path.abspath(fp)) == os.path.abspath(BINARIES_DIR)]
                        matched.extend(flat_bins)
                    _preview_and_confirm_delete(f"Ngày {t_date}", matched, root_reports=inv["root_reports"])

            elif axis in ["m", "method", "model"] and inv["methods"]:
                sorted_m = sorted(inv["methods"].keys())
                tbl = Table(box=box.ROUNDED, title="[bold cyan]Các Method / Model Đang Có[/]")
                tbl.add_column("STT", style="bold yellow", width=6)
                tbl.add_column("Method / Model", style="bold cyan")
                tbl.add_column("Số File", justify="center", width=10)
                for idx, m_name in enumerate(sorted_m, 1):
                    tbl.add_row(str(idx), m_name, str(len(inv["methods"][m_name])))
                console.print(tbl)

                sel = Prompt.ask("Chọn STT Method/Model cần xóa ([dim]'0' để hủy[/])", default="0").strip()
                if sel.isdigit() and 1 <= int(sel) <= len(sorted_m):
                    t_m = sorted_m[int(sel) - 1]
                    _preview_and_confirm_delete(f"Method/Model: {t_m}", inv["methods"][t_m], root_reports=inv["root_reports"])

            elif axis in ["b", "benchmark", "bench"] and inv["benchmarks"]:
                sorted_bm = sorted(inv["benchmarks"].keys())
                tbl = Table(box=box.ROUNDED, title="[bold cyan]Các Benchmark Đang Có[/]")
                tbl.add_column("STT", style="bold yellow", width=6)
                tbl.add_column("Benchmark", style="bold cyan")
                tbl.add_column("Số File", justify="center", width=10)
                for idx, bm in enumerate(sorted_bm, 1):
                    tbl.add_row(str(idx), bm, str(len(inv["benchmarks"][bm])))
                console.print(tbl)

                sel = Prompt.ask("Chọn STT Benchmark cần xóa ([dim]'0' để hủy[/])", default="0").strip()
                if sel.isdigit() and 1 <= int(sel) <= len(sorted_bm):
                    t_bm = sorted_bm[int(sel) - 1]
                    _preview_and_confirm_delete(f"Benchmark: {t_bm}", inv["benchmarks"][t_bm], root_reports=inv["root_reports"])
            else:
                console.print("[yellow]Lựa chọn không hợp lệ hoặc nhóm đó đang trống.[/]")

        elif choice == "3":
            render_output_tree()


def cmd_interactive():
    """Launch interactive REPL session (Antigravity / Claude Code style)."""
    render_header()
    menu_text = (
        "[bold cyan]BƯỚC 1: THIẾT LẬP MÔI TRƯỜNG & KIỂM TRA[/]\n"
        "  [bold yellow]1[/] hoặc [bold white]config[/]    : Cấu hình Engine (Kaggle GPU vs API), Model & API Key/Token\n"
        "  [bold yellow]2[/] hoặc [bold white]status[/]    : Xem Dashboard trạng thái toàn bộ pipeline nghiên cứu\n\n"
        "[bold cyan]BƯỚC 2: CHẠY THỰC NGHIỆM THEO THỨ TỰ (GIAI ĐOẠN 1 ➔ 4)[/]\n"
        "  [bold yellow]3a[/] hoặc [bold white]generate[/]   : [Phase 1a] Sinh biến thể mã C bằng LLM (Source-level)\n"
        "  [bold yellow]3b[/] hoặc [bold white]bin-llm[/]    : [Phase 1b] Biến đổi LLM trực tiếp mức Binary/ASM (objdump + Keystone)\n"
        "  [bold yellow]3c[/] hoặc [bold white]baselines[/]  : [Phase 1c] Sinh baseline truyền thống (Compiler Flags + MetaMe, không LLM)\n"
        "  [bold yellow]4[/]  hoặc [bold white]validate[/]   : [Phase 2]  Biên dịch, Test chức năng & Checklist riêng từng loại\n"
        "  [bold yellow]5[/]  hoặc [bold white]analyze[/]    : [Phase 3]  Đo 8 chỉ số Radare2 & Vết Syscall strace\n"
        "  [bold yellow]6[/]  hoặc [bold white]evaluate[/]   : [Phase 4]  Tính khoảng cách Euclidean, Biểu đồ Radar & YARA\n\n"
        "[bold cyan]HOẶC CHẠY TỰ ĐỘNG 1 CHẠM[/]\n"
        "  [bold yellow]7[/]  hoặc [bold white]run-all[/]    : Tự động chạy toàn bộ chuỗi nghiên cứu (LLM + Traditional)\n"
        "  [bold yellow]8[/]  hoặc [bold white]traditional[/]: Chạy trọn gói Baseline truyền thống (3c ➔ 4 ➔ 5 ➔ 6, không cần LLM)\n\n"
        "[bold cyan]CÔNG CỤ QUẢN LÝ OUTPUT & BÁO CÁO (REPORT, TREE & CLEANUP)[/]\n"
        "  [bold yellow]9[/]  hoặc [bold white]clean[/]      : Xem hiện trạng output đang có, xem tree & xóa toàn bộ/chọn lọc\n"
        "  [bold yellow]10[/] hoặc [bold white]report[/]     : In báo cáo đánh giá tổng quát (đã chạy vs chưa có dữ liệu)\n\n"
        "[dim]TIỆN ÍCH:[/] [cyan]clear[/] (xóa màn hình)  |  [cyan]back[/] (quay lại)  |  [cyan]exit[/] (thoát)"
    )
    console.print(Panel(
        menu_text,
        title="[bold cyan]Interactive Shell (REPL) - Chọn mã lệnh (1, 2, 3a-3c, 4-10) hoặc gõ tên lệnh[/]",
        box=box.ROUNDED,
        border_style="cyan"
    ))

    while True:
        try:
            cmd = Prompt.ask("\n[bold cyan]nextgen[/] [bold bright_white]❯[/]").strip()
            if not cmd:
                continue

            parts = cmd.split()
            base_cmd = parts[0].lower()

            if base_cmd in ["exit", "quit", "q"]:
                console.print("[bold yellow]Session ended. Happy researching![/]")
                break
            elif base_cmd in ["back", "b"]:
                console.print("[yellow]Already at the main menu. Type 'exit' to quit.[/]")
            elif base_cmd in ["1", "config", "auth", "setup"]:
                cmd_config()
            elif base_cmd in ["2", "status"]:
                cmd_status()
            elif base_cmd in ["3a", "3", "generate"]:
                cmd_generate()
            elif base_cmd in ["3b", "bin-llm", "binary-llm"]:
                cmd_binary_llm()
            elif base_cmd in ["3c", "baselines", "baseline"]:
                cmd_baselines()
            elif base_cmd in ["4", "validate"]:
                cmd_validate()
            elif base_cmd in ["5", "analyze"]:
                cmd_analyze()
            elif base_cmd in ["6", "evaluate"]:
                cmd_evaluate()
            elif base_cmd in ["7", "run-all", "run_all"]:
                console.print("")
                console.print(Rule("[bold cyan]Chuỗi Nghiên Cứu Tự Động (Run-All Pipeline)[/]", align="left", style="cyan"))
                cmd_baselines(auto_confirm=True)
                cmd_generate()
                cmd_validate(auto_confirm=True)
                cmd_analyze(auto_confirm=True)
                cmd_evaluate(auto_confirm=True)
                cmd_status()
            elif base_cmd in ["8", "traditional", "trad"]:
                console.print("")
                console.print(Rule("[bold cyan]Trọn Gói Baseline Truyền Thống (No-LLM Pipeline)[/]", align="left", style="cyan"))
                cmd_baselines(auto_confirm=True)
                cmd_validate(auto_confirm=True)
                cmd_analyze(auto_confirm=True)
                cmd_evaluate(auto_confirm=True)
                cmd_status()
            elif base_cmd in ["9", "0", "clean", "tree", "prune"]:
                cmd_clean()
            elif base_cmd in ["10", "report", "summary"]:
                cmd_report()
            elif base_cmd == "clear":
                os.system('cls' if os.name == 'nt' else 'clear')
                render_header()
            elif base_cmd == "help":
                console.print(Panel(menu_text, box=box.ROUNDED))
            else:
                console.print(f"[bold red]Lệnh không hợp lệ:[/] '{cmd}'. Gõ [bold yellow]1-10[/] / [bold yellow]3a-3c[/] hoặc [bold cyan]help[/] để xem danh sách.", style="red")
        except (KeyboardInterrupt, EOFError):
            console.print("\n[bold yellow]Đã nhận lệnh thoát (Ctrl+C / EOF). Hẹn gặp lại![/]")
            break
        except Exception as e:
            console.print(f"\n[bold red]✘ Thông báo lỗi:[/] {e}")
            console.print("[dim yellow]Phiên tương tác vẫn được duy trì an toàn. Bạn có thể chọn bước tiếp theo hoặc gõ 'help'.[/]\n")


def main():
    parser = argparse.ArgumentParser(
        description="Next-Gen Metamorphism Framework CLI (AGY Style)",
        formatter_class=argparse.RawTextHelpFormatter
    )
    parser.add_argument("--batch", action="store_true", help="Exit after subcommand finishes without entering REPL")
    subparsers = parser.add_subparsers(dest="subcommand")

    # interactive
    subparsers.add_parser("interactive", help="Enter live interactive session (REPL)")

    # status
    subparsers.add_parser("status", help="Show pipeline dashboard & active environment")

    # auth
    auth_p = subparsers.add_parser("auth", help="Configure Kaggle or Commercial API credentials")
    auth_p.add_argument("--username", help="Kaggle username")
    auth_p.add_argument("--key", help="Kaggle API key")

    # config
    subparsers.add_parser("config", help="Select model and engine (Kaggle GPU vs Commercial API)")

    # generate
    subparsers.add_parser("generate", help="Launch LLM variant generation")

    # baselines
    subparsers.add_parser("baselines", help="Generate non-LLM traditional baselines (Compiler Flags + MetaMe)")

    # bin-llm
    subparsers.add_parser("bin-llm", help="Run exploratory binary-level LLM mutation (objdump + Keystone)")

    # validate
    subparsers.add_parser("validate", help="Run GCC compilation and functional tests")

    # analyze
    subparsers.add_parser("analyze", help="Extract Radare2 metrics and strace syscalls")

    # evaluate
    subparsers.add_parser("evaluate", help="Compute distance divergence, charts & YARA report")

    # report
    subparsers.add_parser("report", help="Print comprehensive evaluation report (completed vs unrun)")

    # traditional
    subparsers.add_parser("traditional", help="Execute complete non-LLM traditional baseline pipeline")

    # run-all
    subparsers.add_parser("run-all", help="Execute complete pipeline end-to-end")

    # clean
    subparsers.add_parser("clean", help="Manage and prune outputs, explore dynamic tree")

    args = parser.parse_args()

    if args.subcommand == "interactive" or not args.subcommand:
        cmd_interactive()
        return
    elif args.subcommand == "status":
        cmd_status()
    elif args.subcommand == "auth":
        cmd_auth(args.username, args.key)
    elif args.subcommand == "config":
        cmd_config()
    elif args.subcommand == "generate":
        cmd_generate()
    elif args.subcommand == "baselines":
        cmd_baselines()
    elif args.subcommand == "bin-llm":
        cmd_binary_llm()
    elif args.subcommand == "validate":
        cmd_validate()
    elif args.subcommand == "analyze":
        cmd_analyze()
    elif args.subcommand == "evaluate":
        cmd_evaluate()
    elif args.subcommand == "report":
        cmd_report()
    elif args.subcommand == "clean":
        cmd_clean()
    elif args.subcommand == "traditional":
        cmd_baselines(auto_confirm=True)
        cmd_validate(auto_confirm=True)
        cmd_analyze(auto_confirm=True)
        cmd_evaluate(auto_confirm=True)
        cmd_report()
    elif args.subcommand == "run-all":
        cmd_baselines(auto_confirm=True)
        cmd_generate()
        cmd_validate(auto_confirm=True)
        cmd_analyze(auto_confirm=True)
        cmd_evaluate(auto_confirm=True)
        cmd_report()

    if not args.batch:
        cmd_interactive()


if __name__ == "__main__":
    main()
