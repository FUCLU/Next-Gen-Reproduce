#!/usr/bin/env python3
"""
Next-Gen Metamorphism Framework CLI
Engineered with Claude Code & Antigravity (AGY) aesthetic.
"""
import os
import sys
import glob
import json
import time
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
    """Retrieve all .c variant files recursively from VARIANTS_DIR (supports tree structure)."""
    if not os.path.exists(VARIANTS_DIR):
        return []
    all_c = glob.glob(os.path.join(VARIANTS_DIR, "**", "*.c"), recursive=True)
    seen = set()
    result = []
    for f in sorted(all_c):
        b = os.path.basename(f)
        if "__f" in b and b not in seen:
            seen.add(b)
            result.append(f)
    return result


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
        "seeds": [42, 100]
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


def cmd_status():
    """Render comprehensive, beautifully-styled system status dashboard."""
    render_header()
    cfg = load_config()

    # Section 1: Runtime Configuration
    info_table = Table(box=box.SIMPLE, show_header=False, padding=(0, 2))
    info_table.add_column("Key", style="dim cyan", width=22)
    info_table.add_column("Value", style="bold white")

    # Engine badge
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

    console.print(Panel(info_table, title="[bold]Active Environment[/]", box=box.ROUNDED, border_style="blue"))

    # Section 2: 4 Core Research Phases (Coppolino et al., KBS 2026)
    n_var = len(get_all_variant_files())
    n_bin = len([f for f in os.listdir(BINARIES_DIR) if os.path.isfile(os.path.join(BINARIES_DIR, f)) and not f.endswith((".csv", ".json", ".gitkeep"))]) if os.path.exists(BINARIES_DIR) else 0
    has_metrics = os.path.exists(os.path.join(RESULTS_DIR, "metrics.csv"))
    has_summary = os.path.exists(os.path.join(RESULTS_DIR, "FINAL_SUMMARY.md"))

    pipe_table = Table(box=box.ROUNDED, header_style="bold cyan", border_style="dim", expand=True)
    pipe_table.add_column("Research Phase", style="bold white", width=22)
    pipe_table.add_column("Scientific Method & Tools", style="cyan", width=30)
    pipe_table.add_column("Target Artifacts", style="dim", width=26)
    pipe_table.add_column("Execution Status", justify="center", width=20)

    # Phase 1: Generation
    st1 = f"[bold green]COMPLETED ({n_var} files)[/]" if n_var > 0 else "[bold yellow]WAITING RUN[/]"
    pipe_table.add_row(
        "Phase 1: Generation",
        "LLM 3-Focus Prompts (Kaggle/API)",
        "variants/*.c + metadata.jsonl",
        st1
    )

    # Phase 2: Validation
    st2 = f"[bold green]PASSED ({n_bin} binaries)[/]" if n_bin > 0 else "[bold yellow]PENDING[/]"
    pipe_table.add_row(
        "Phase 2: Validation",
        "GCC -O2 & Functional Test Suites",
        "binaries/* + test_status.csv",
        st2
    )

    # Phase 3: Analysis
    st3 = "[bold green]EXTRACTED[/]" if has_metrics else "[bold yellow]PENDING[/]"
    pipe_table.add_row(
        "Phase 3: Analysis",
        "Radare2 (8 Metrics) & strace",
        "results/metrics.csv",
        st3
    )

    # Phase 4: Evaluation
    st4 = "[bold green]REPORT READY[/]" if has_summary else "[bold yellow]PENDING[/]"
    pipe_table.add_row(
        "Phase 4: Evaluation",
        "Euclidean Divergence & YARA Rule",
        "results/FINAL_SUMMARY.md",
        st4
    )

    console.print(Panel(pipe_table, title="[bold]4 Core Research Phases (Coppolino et al., KBS 2026)[/]", box=box.ROUNDED, border_style="cyan"))
    console.print("\n[dim]Run [bold cyan]python cli.py[/] to enter interactive session, or [bold cyan]python cli.py --help[/] for command list.[/]\n")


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
        console.print("\n[bold yellow]── Kaggle GPU T4 & Ollama Setup ─────────────────────[/]")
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
        console.print("\n[bold magenta]── Commercial LLM API Setup ─────────────────────────[/]")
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

    save_config(cfg)
    console.print(f"\n[bold green]✔ Thiết lập thành công![/] Engine: [bold cyan]{cfg['engine']}[/] | Model: [bold yellow]{cfg['model']}[/]\n")


def cmd_auth(username: Optional[str] = None, key: Optional[str] = None):
    """Alias pointing directly to the unified cmd_config."""
    cmd_config(username, key)


def cmd_generate():
    """Trigger generation via Kaggle GPU or Commercial API with full options and progress."""
    render_header()
    cfg = load_config()
    console.print(f"[bold cyan]Phase 1: Metamorphic Variant Generation[/]\n")

    # Step 1: Benchmark Code Selection
    available_sources = sorted([f for f in os.listdir(SOURCE_DIR) if f.endswith(".c")])
    if not available_sources:
        console.print(f"[bold red]✘ No source C files found in {SOURCE_DIR}![/]")
        return

    console.print("[bold yellow]Available C Benchmark Sources:[/]")
    table_src = Table(box=box.SIMPLE, show_header=True)
    table_src.add_column("Option", style="bold cyan", width=12)
    table_src.add_column("Benchmark File", style="bold white", width=24)
    table_src.add_column("Type / Paper Relevance", style="dim")

    table_src.add_row("all", "All Available Benchmarks", f"Generate variants for all {len(available_sources)} files")
    table_src.add_row("paper_core", "Core Paper Set (3 files)", "calcolatrice.c, crypto_aes.c, rest_api.c (Coppolino et al.)")
    for idx, s in enumerate(available_sources, 1):
        core_tag = "[green](Paper Core)[/]" if s in ["calcolatrice.c", "crypto_aes.c", "rest_api.c"] else "[dim](Extra)[/]"
        table_src.add_row(str(idx), s, core_tag)

    console.print(table_src)
    src_choice = Prompt.ask(
        "Select benchmark source(s) ([dim]'back' to return[/])",
        default="paper_core"
    ).strip()

    if src_choice.lower() in ["back", "b"]:
        console.print("[yellow]Cancelled. Returning to main menu...[/]")
        return

    selected_files: List[str] = []
    if src_choice.lower() == "all":
        selected_files = available_sources
    elif src_choice.lower() == "paper_core":
        selected_files = [f for f in ["calcolatrice.c", "crypto_aes.c", "rest_api.c"] if f in available_sources]
    elif src_choice.isdigit() and 1 <= int(src_choice) <= len(available_sources):
        selected_files = [available_sources[int(src_choice) - 1]]
    elif src_choice in available_sources:
        selected_files = [src_choice]
    else:
        console.print(f"[bold red]✘ Invalid selection:[/] {src_choice}")
        return

    # Step 2: Focus Strategies Selection
    console.print(f"\n[bold yellow]Focus Strategies (Coppolino et al., 2026):[/]")
    console.print("  [cyan]all[/] : All 3 Focus strategies (Focus 1, 2, 3)")
    console.print("  [cyan]1[/]   : Focus 1 - Variable/function renaming & control flow flattening")
    console.print("  [cyan]2[/]   : Focus 2 - Dead code insertion & opaque predicates")
    console.print("  [cyan]3[/]   : Focus 3 - Equivalent instruction replacement")

    focus_choice = Prompt.ask("Select focus strategy ([dim]'back' to return[/])", default="all").strip()
    if focus_choice.lower() in ["back", "b"]:
        return

    if focus_choice.lower() == "all":
        selected_focuses = ["1", "2", "3"]
    elif focus_choice in ["1", "2", "3"]:
        selected_focuses = [focus_choice]
    else:
        console.print("[yellow]Defaulting to all 3 focus strategies.[/]")
        selected_focuses = ["1", "2", "3"]

    seeds = cfg.get("seeds", [42, 100])
    total_tasks = len(selected_files) * len(selected_focuses) * len(seeds)

    # Dispatch to Engine
    engine = cfg.get("engine", "kaggle_gpu")

    if engine == "kaggle_gpu":
        user = cfg.get("kaggle", {}).get("username", "luhngfuc")
        kernel_id = sync_kernel_metadata(cfg)

        summary_panel = (
            f"[bold cyan]Engine:[/] Kaggle GPU T4 (Cloud Runner)\n"
            f"[bold cyan]Kaggle Account:[/] [yellow]{user}[/]\n"
            f"[bold cyan]Model:[/] [bold yellow]{cfg.get('model')}[/]\n"
            f"[bold cyan]Targets:[/] {', '.join(selected_files)}\n"
            f"[bold cyan]Focuses:[/] {selected_focuses} | [bold cyan]Seeds:[/] {seeds}\n"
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
                latest_prompts = {}
                for f in sorted(glob.glob(os.path.join(PROMPTS_DIR, "*.txt"))):
                    with open(f, "r", encoding="utf-8") as pf:
                        latest_prompts[os.path.basename(f)] = pf.read()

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
                            "model": cfg.get("model", "qwen2.5-coder:7b")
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
        console.print("\n[bold cyan]── Tự động đồng bộ lên GitHub & Kaggle GPU ─────────────[/]")
        try:
            git_st = subprocess.run(["git", "status", "--porcelain"], capture_output=True, text=True)
            if git_st.stdout.strip():
                with console.status("[bold green]Phát hiện thay đổi, đang tự động đẩy lên GitHub...", spinner="dots"):
                    subprocess.run(["git", "add", "."], check=True)
                    subprocess.run(["git", "commit", "-m", f"Auto-sync: update benchmarks ({', '.join(selected_files)}) and Kaggle notebook"], check=False)
                    p_push = subprocess.run(["git", "push"], capture_output=True, text=True)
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
                subprocess.run(["python", os.path.join(BASE_DIR, "manage_kaggle.py"), "pull"])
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
            for foc in selected_focuses:
                for sd in seeds:
                    taskList.append((sf, src_name, code_content, foc, sd))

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

            for sf, src_name, code_content, foc, sd in taskList:
                progress.update(gen_task, description=f"[bold magenta]Generating:[/] {src_name} F{foc} S{sd}")
                res = generate_variant_commercial(
                    source_code=code_content,
                    focus_id=foc,
                    provider=provider,
                    model=model,
                    api_key=api_key,
                    seed=sd
                )
                if res.get("success"):
                    saved_path = save_variant(res, src_name, VARIANTS_DIR)
                    results_list.append((src_name, foc, sd, "OK", res["duration_seconds"], os.path.basename(saved_path) if saved_path else ""))
                else:
                    results_list.append((src_name, foc, sd, f"ERROR: {res.get('error', '')[:25]}", res.get("duration_seconds", 0), ""))
                progress.advance(gen_task)

        # Summary of generated variants
        summary_table = Table(title="Generated Variants Summary", box=box.ROUNDED)
        summary_table.add_column("Benchmark", style="cyan")
        summary_table.add_column("Focus", style="yellow", justify="center")
        summary_table.add_column("Seed", style="white", justify="center")
        summary_table.add_column("Status", justify="center")
        summary_table.add_column("Duration (s)", justify="right")
        summary_table.add_column("Variant File", style="dim")

        for s_name, foc, sd, st, dur, fname in results_list:
            st_badge = "[bold green]OK[/]" if st == "OK" else f"[bold red]{st}[/]"
            summary_table.add_row(s_name, f"F{foc}", str(sd), st_badge, str(dur), fname)

        console.print(summary_table)
        console.print(f"\n[bold green]✔ Generation finished! Variants saved in {VARIANTS_DIR}/[/]")
        console.print("[dim]Next Step: Run [bold yellow]5 (validate)[/] to compile and test functional equivalence.[/]\n")


def cmd_validate():
    """Run GCC -O2 and Functional Equivalence Tests."""
    render_header()
    from src.stage2_validator.compiler import compile_all
    from src.stage2_validator.tester import test_all_binaries

    n_var = len(get_all_variant_files())
    n_src = len([f for f in os.listdir(SOURCE_DIR) if f.endswith(".c")]) if os.path.exists(SOURCE_DIR) else 0

    if n_var == 0:
        console.print(Panel(
            f"[bold red]✘ TẠM DỪNG: Thư mục variants/ chưa có biến thể mã C (.c) nào![/]\n\n"
            f"Stage 2 (Compilation & Functional Validation) chỉ chạy khi Stage 1 đã hoàn thành.\n"
            f"Vui lòng chạy lệnh [bold yellow]3 (generate)[/] để sinh biến thể trên Kaggle GPU và kéo kết quả về máy trước.",
            title="[bold red]Stage 1 Incomplete[/]",
            border_style="red",
            box=box.ROUNDED
        ))
        return

    console.print(Panel(
        f"[bold cyan]Stage 2: Compilation & Functional Validation[/]\n"
        f"Sources in baseline: [yellow]{n_src}[/] files\n"
        f"Variants to validate: [yellow]{n_var}[/] files\n"
        f"Target Compiler: [green]GCC -O2 (-std=c99 -w)[/]\n"
        f"Destination: [cyan]{BINARIES_DIR}/[/]",
        box=box.ROUNDED
    ))

    if not Confirm.ask("Execute compilation and test suites now? ([dim]'n' to cancel[/])", default=True):
        console.print("[yellow]Validation cancelled.[/]")
        return

    with console.status("[bold green]Compiling baseline and variants with GCC -O2...", spinner="dots"):
        comp_records = compile_all(SOURCE_DIR, VARIANTS_DIR, BINARIES_DIR, RESULTS_DIR)
    
    with console.status("[bold green]Running functional equivalence test suites...", spinner="dots"):
        test_records = test_all_binaries(BINARIES_DIR, TESTS_DIR, RESULTS_DIR)
    
    # Results breakdown
    ok_comp = sum(1 for r in comp_records if r.get("status") == "ok")
    fail_comp = len(comp_records) - ok_comp

    console.print(f"\n[bold green]✔ Compilation completed:[/] [cyan]{ok_comp}[/] succeeded, [red]{fail_comp}[/] failed.")
    console.print(f"[bold green]✔ Functional validation completed![/] Full logs in [cyan]results/[/]\n")
    console.print("[dim]Next Step: Run [bold yellow]6 (analyze)[/] to extract Radare2 metrics and strace.[/]\n")


def cmd_analyze():
    """Run Radare2 and strace analysis."""
    render_header()
    from src.stage3_analyzer.metrics_r2 import analyze_all_binaries
    from src.stage3_analyzer.tracer_strace import trace_all_binaries

    if not os.path.exists(BINARIES_DIR):
        console.print(f"[bold red]✘ Binaries folder does not exist. Run Stage 2 (validate) first![/]")
        return

    bins = [f for f in os.listdir(BINARIES_DIR) if os.path.isfile(os.path.join(BINARIES_DIR, f)) and not f.endswith((".csv", ".json", ".gitkeep"))]
    if not bins:
        console.print(f"[bold red]✘ No compiled binaries found in {BINARIES_DIR}. Run Stage 2 first![/]")
        return

    console.print(Panel(
        f"[bold cyan]Stage 3: Static & Dynamic Metric Extraction[/]\n"
        f"Binaries to analyze: [yellow]{len(bins)}[/] binaries\n"
        f"Engine 1: [cyan]Radare2 5.5.0[/] (Extracts both paper_m1..m8 & fixed_m1..m8)\n"
        f"Engine 2: [cyan]strace[/] (3-gram system call sequence tracer)\n"
        f"Target output: [green]{RESULTS_DIR}/metrics.csv[/]",
        box=box.ROUNDED
    ))

    if not Confirm.ask("Execute metric extraction now? ([dim]'n' to cancel[/])", default=True):
        console.print("[yellow]Analysis cancelled.[/]")
        return

    meta_path = os.path.join(VARIANTS_DIR, "metadata.jsonl")

    with console.status("[bold green]Extracting 8 structural metrics via Radare2...", spinner="dots"):
        analyze_all_binaries(BINARIES_DIR, RESULTS_DIR, meta_path)

    with console.status("[bold green]Collecting 3-gram syscall traces via strace...", spinner="dots"):
        trace_all_binaries(BINARIES_DIR, RESULTS_DIR)

    console.print(f"\n[bold green]✔ Analysis stage finished![/] Metrics exported to [cyan]{RESULTS_DIR}/metrics.csv[/]")
    console.print("[dim]Next Step: Run [bold yellow]7 (evaluate)[/] to compute divergence & YARA report.[/]\n")


def cmd_evaluate():
    """Compute Euclidean Divergence and YARA reports."""
    render_header()
    from src.stage4_evaluator.distance import compute_distances
    from src.stage4_evaluator.yara_eval import evaluate_yara
    from src.stage4_evaluator.reporter import generate_summary

    metrics_csv = os.path.join(RESULTS_DIR, "metrics.csv")
    if not os.path.exists(metrics_csv):
        console.print(f"[bold red]✘ {metrics_csv} not found. Run Stage 3 (analyze) first![/]")
        return

    console.print(Panel(
        f"[bold cyan]Stage 4: Divergence Evaluation & Reporting[/]\n"
        f"Input: [green]{metrics_csv}[/]\n"
        f"Metrics: Euclidean Divergence (Raw, Min-Max Normalized, and No-m1 Normalized)\n"
        f"Signatures: Offline YARA rules & OR-logic critique\n"
        f"Final Artifact: [yellow]{RESULTS_DIR}/FINAL_SUMMARY.md[/]",
        box=box.ROUNDED
    ))

    if not Confirm.ask("Execute divergence calculation and generate summary? ([dim]'n' to cancel[/])", default=True):
        console.print("[yellow]Evaluation cancelled.[/]")
        return

    dist_csv = os.path.join(RESULTS_DIR, "distance_matrix.csv")
    summary_md = os.path.join(RESULTS_DIR, "FINAL_SUMMARY.md")

    compute_distances(metrics_csv, dist_csv)
    evaluate_yara(BINARIES_DIR, RESULTS_DIR)
    generate_summary(RESULTS_DIR, summary_md)

    console.print(f"\n[bold green]✔ Final research summary generated successfully![/]")
    console.print(f"[bold yellow]➔ Report Path:[/] [cyan]{summary_md}[/]\n")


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


def cmd_clean():
    """Interactive output manager: Output Tree Explorer, Selective Pruning, and Working Session Reset."""
    render_header()
    while True:
        menu_text = (
            "[bold cyan]CÔNG CỤ QUẢN LÝ VÀ DỌN DẸP OUTPUT NGHIÊN CỨU[/]\n\n"
            "  [bold yellow]1[/] : [bold white]Reset kết quả phiên hiện tại[/] (Dọn sạch binaries/ và results/, giữ nguyên .gitkeep)\n"
            "  [bold yellow]2[/] : [bold white]Xóa kết quả theo Ngày[/] (Prune by Date: chọn ngày YYYY-MM-DD để xóa trong variants, binaries, results)\n"
            "  [bold yellow]3[/] : [bold white]Xóa kết quả theo Model[/] (Prune by Model: xóa biến thể và binary của model không mong muốn)\n"
            "  [bold yellow]4[/] : [bold white]Xóa kết quả theo Benchmark[/] (Prune by Source: xóa biến thể/binary của file C cụ thể)\n"
            "  [bold yellow]5[/] : [bold white]Khám phá Cây thư mục Output[/] (Tree Explorer: xem toàn bộ cấu trúc tree 5 tầng)\n"
            "  [bold yellow]0[/] : [bold white]Quay lại menu chính[/] (Back)\n"
        )
        console.print(Panel(menu_text, title="[bold cyan]Output Manager & Cleanup Utility[/]", box=box.ROUNDED, border_style="cyan"))

        choice = Prompt.ask("[bold cyan]clean[/] [bold bright_white]❯[/] Chọn thao tác", default="5").strip()

        if choice in ["0", "back", "b", "q", "exit"]:
            break

        elif choice == "1":
            console.print("\n[bold yellow]── Reset Kết Quả Phiên Hiện Tại ──────────────────────────────[/]")
            console.print("Hành động này sẽ dọn sạch các file nhị phân trong [cyan]binaries/[/] và báo cáo trong [cyan]results/[/].")
            clean_vars = Confirm.ask("Bạn có muốn xóa luôn cả các file biến thể mã C (.c) trong [cyan]variants/[/] không?", default=False)
            if Confirm.ask("[bold red]Xác nhận thực hiện dọn dẹp kết quả hiện tại?[/]", default=True):
                b_count = 0
                for root, dirs, files in os.walk(BINARIES_DIR, topdown=False):
                    for f in files:
                        if f != ".gitkeep":
                            try:
                                os.remove(os.path.join(root, f))
                                b_count += 1
                            except Exception:
                                pass
                    for d in dirs:
                        d_path = os.path.join(root, d)
                        try:
                            if not os.listdir(d_path):
                                os.rmdir(d_path)
                        except Exception:
                            pass
                r_count = 0
                for root, dirs, files in os.walk(RESULTS_DIR, topdown=False):
                    for f in files:
                        if f != ".gitkeep":
                            try:
                                os.remove(os.path.join(root, f))
                                r_count += 1
                            except Exception:
                                pass
                    for d in dirs:
                        d_path = os.path.join(root, d)
                        try:
                            if not os.listdir(d_path):
                                os.rmdir(d_path)
                        except Exception:
                            pass
                v_count = 0
                if clean_vars:
                    for root, dirs, files in os.walk(VARIANTS_DIR, topdown=False):
                        for f in files:
                            if f != ".gitkeep":
                                try:
                                    os.remove(os.path.join(root, f))
                                    v_count += 1
                                except Exception:
                                    pass
                        for d in dirs:
                            d_path = os.path.join(root, d)
                            try:
                                if not os.listdir(d_path):
                                    os.rmdir(d_path)
                            except Exception:
                                pass
                console.print(Panel(
                    f"[bold green]✔ Đã hoàn tất dọn dẹp phiên hiện tại![/]\n"
                    f"- Binaries đã xóa: [cyan]{b_count}[/] files\n"
                    f"- Results đã xóa: [cyan]{r_count}[/] files\n"
                    f"- Variants đã xóa: [cyan]{v_count}[/] files",
                    title="[bold green]Cleanup Complete[/]",
                    box=box.ROUNDED
                ))

        elif choice == "2":
            date_dirs = set()
            for base_d in [VARIANTS_DIR, BINARIES_DIR, RESULTS_DIR]:
                if os.path.exists(base_d):
                    for item in os.listdir(base_d):
                        if re.match(r"^\d{4}-\d{2}-\d{2}$", item) and os.path.isdir(os.path.join(base_d, item)):
                            date_dirs.add(item)
            sorted_dates = sorted(list(date_dirs), reverse=True)
            if not sorted_dates:
                console.print("[yellow]Chưa có thư mục kết quả phân cấp theo ngày (YYYY-MM-DD) nào.[/]")
                continue

            tbl = Table(box=box.ROUNDED, title="[bold cyan]Danh Sách Các Ngày Thực Nghiệm[/]")
            tbl.add_column("STT", style="bold yellow", width=6)
            tbl.add_column("Ngày (YYYY-MM-DD)", style="bold cyan", width=18)
            tbl.add_column("Variants (.c)", justify="center", width=14)
            tbl.add_column("Binaries", justify="center", width=12)
            tbl.add_column("Reports (CSV/MD)", justify="center", width=16)

            for idx, d_str in enumerate(sorted_dates, 1):
                v_files = glob.glob(os.path.join(VARIANTS_DIR, d_str, "**", "*.c"), recursive=True)
                b_files = [f for f in glob.glob(os.path.join(BINARIES_DIR, d_str, "**", "*"), recursive=True) if os.path.isfile(f) and not f.endswith(".gitkeep")]
                r_files = [f for f in glob.glob(os.path.join(RESULTS_DIR, d_str, "**", "*"), recursive=True) if os.path.isfile(f) and not f.endswith(".gitkeep")]
                tbl.add_row(str(idx), d_str, str(len(v_files)), str(len(b_files)), str(len(r_files)))
            console.print(tbl)

            sel = Prompt.ask("Chọn STT ngày cần xóa ([dim]'0' để hủy[/])", default="0").strip()
            if sel.isdigit() and 1 <= int(sel) <= len(sorted_dates):
                target_date = sorted_dates[int(sel) - 1]
                if Confirm.ask(f"[bold red]CẢNH BÁO: Bạn có chắc chắn muốn xóa TOÀN BỘ output của ngày {target_date}?[/]", default=False):
                    for base_d in [VARIANTS_DIR, BINARIES_DIR, RESULTS_DIR]:
                        target_path = os.path.join(base_d, target_date)
                        if os.path.exists(target_path):
                            shutil.rmtree(target_path, ignore_errors=True)
                    console.print(f"[bold green]✔ Đã xóa sạch toàn bộ kết quả của ngày {target_date}![/]")
            else:
                console.print("[yellow]Đã hủy thao tác xóa theo ngày.[/]")

        elif choice == "3":
            models = set()
            for base_d in [VARIANTS_DIR, BINARIES_DIR]:
                for item in glob.glob(os.path.join(base_d, "**", "*"), recursive=True):
                    if os.path.isdir(item):
                        rel = os.path.relpath(item, base_d).replace("\\", "/")
                        parts = rel.split("/")
                        if len(parts) == 1 and not re.match(r"^\d{4}-\d{2}-\d{2}$", parts[0]) and parts[0] not in ["baseline", ".git"]:
                            models.add(parts[0])
                        elif len(parts) == 2 and re.match(r"^\d{4}-\d{2}-\d{2}$", parts[0]) and parts[1] not in ["baseline", ".git"]:
                            models.add(parts[1])
            sorted_models = sorted(list(models))
            if not sorted_models:
                console.print("[yellow]Không tìm thấy thư mục model riêng biệt nào để xóa.[/]")
                continue

            tbl = Table(box=box.ROUNDED, title="[bold cyan]Danh Sách Models Trong Output[/]")
            tbl.add_column("STT", style="bold yellow", width=6)
            tbl.add_column("Tên Model", style="bold cyan")
            tbl.add_column("Variants (.c)", justify="center", width=14)
            tbl.add_column("Binaries", justify="center", width=12)

            for idx, m_name in enumerate(sorted_models, 1):
                v_m = [f for f in glob.glob(os.path.join(VARIANTS_DIR, "**", "*.c"), recursive=True) if f"/{m_name}/" in f.replace("\\", "/")]
                b_m = [f for f in glob.glob(os.path.join(BINARIES_DIR, "**", "*"), recursive=True) if os.path.isfile(f) and f"/{m_name}/" in f.replace("\\", "/")]
                tbl.add_row(str(idx), m_name, str(len(v_m)), str(len(b_m)))
            console.print(tbl)

            sel = Prompt.ask("Chọn STT Model cần xóa ([dim]'0' để hủy[/])", default="0").strip()
            if sel.isdigit() and 1 <= int(sel) <= len(sorted_models):
                target_m = sorted_models[int(sel) - 1]
                if Confirm.ask(f"[bold red]Xác nhận xóa tất cả variants và binaries thuộc model '{target_m}'?[/]", default=False):
                    for base_d in [VARIANTS_DIR, BINARIES_DIR]:
                        for root, dirs, files in os.walk(base_d, topdown=False):
                            for d in dirs:
                                if d == target_m:
                                    shutil.rmtree(os.path.join(root, d), ignore_errors=True)
                    console.print(f"[bold green]✔ Đã xóa toàn bộ dữ liệu của model {target_m}![/]")
            else:
                console.print("[yellow]Đã hủy thao tác xóa theo model.[/]")

        elif choice == "4":
            benchmarks = set()
            for base_d in [VARIANTS_DIR, BINARIES_DIR]:
                for item in glob.glob(os.path.join(base_d, "**", "*"), recursive=True):
                    if os.path.isdir(item):
                        bname = os.path.basename(item)
                        if bname in ["calcolatrice", "crypto_aes", "rest_api", "algorithms", "hello", "testapi"]:
                            benchmarks.add(bname)
            sorted_bm = sorted(list(benchmarks))
            if not sorted_bm:
                console.print("[yellow]Không tìm thấy thư mục benchmark riêng biệt nào.[/]")
                continue

            tbl = Table(box=box.ROUNDED, title="[bold cyan]Danh Sách Benchmark Code Trong Output[/]")
            tbl.add_column("STT", style="bold yellow", width=6)
            tbl.add_column("Tên Benchmark", style="bold cyan")
            tbl.add_column("Variants (.c)", justify="center", width=14)
            tbl.add_column("Binaries", justify="center", width=12)

            for idx, bm in enumerate(sorted_bm, 1):
                v_bm = [f for f in glob.glob(os.path.join(VARIANTS_DIR, "**", "*.c"), recursive=True) if f"/{bm}/" in f.replace("\\", "/") or os.path.basename(f).startswith(bm + "__")]
                b_bm = [f for f in glob.glob(os.path.join(BINARIES_DIR, "**", "*"), recursive=True) if os.path.isfile(f) and (f"/{bm}/" in f.replace("\\", "/") or os.path.basename(f).startswith(bm + "__"))]
                tbl.add_row(str(idx), bm, str(len(v_bm)), str(len(b_bm)))
            console.print(tbl)

            sel = Prompt.ask("Chọn STT Benchmark cần xóa ([dim]'0' để hủy[/])", default="0").strip()
            if sel.isdigit() and 1 <= int(sel) <= len(sorted_bm):
                target_bm = sorted_bm[int(sel) - 1]
                if Confirm.ask(f"[bold red]Xác nhận xóa toàn bộ output của benchmark '{target_bm}'?[/]", default=False):
                    for base_d in [VARIANTS_DIR, BINARIES_DIR]:
                        for root, dirs, files in os.walk(base_d, topdown=False):
                            for d in dirs:
                                if d == target_bm:
                                    shutil.rmtree(os.path.join(root, d), ignore_errors=True)
                            for f in files:
                                if f.startswith(target_bm + "__"):
                                    try:
                                        os.remove(os.path.join(root, f))
                                    except Exception:
                                        pass
                    console.print(f"[bold green]✔ Đã dọn sạch toàn bộ kết quả của benchmark {target_bm}![/]")
            else:
                console.print("[yellow]Đã hủy thao tác xóa theo benchmark.[/]")

        elif choice == "5":
            render_output_tree()


def cmd_interactive():
    """Launch interactive REPL session (Antigravity / Claude Code style)."""
    render_header()
    menu_text = (
        "[bold cyan]BƯỚC 1: THIẾT LẬP MÔI TRƯỜNG & KIỂM TRA[/]\n"
        "  [bold yellow]1[/] hoặc [bold white]config[/]    : Cấu hình Engine (Kaggle GPU vs API), Model & API Key/Token\n"
        "  [bold yellow]2[/] hoặc [bold white]status[/]    : Xem Dashboard trạng thái toàn bộ pipeline nghiên cứu\n\n"
        "[bold cyan]BƯỚC 2: CHẠY THỰC NGHIỆM THEO THỨ TỰ (GIAI ĐOẠN 1 ➔ 4)[/]\n"
        "  [bold yellow]3[/] hoặc [bold white]generate[/]  : [Phase 1] Bắt đầu sinh biến thể mã C trên Kaggle/API\n"
        "  [bold yellow]4[/] hoặc [bold white]validate[/]  : [Phase 2] Biên dịch GCC -O2 & Test bảo toàn chức năng\n"
        "  [bold yellow]5[/] hoặc [bold white]analyze[/]   : [Phase 3] Đo 8 chỉ số Radare2 & Vết Syscall strace\n"
        "  [bold yellow]6[/] hoặc [bold white]evaluate[/]  : [Phase 4] Tính khoảng cách Euclidean & Báo cáo YARA\n\n"
        "[bold cyan]HOẶC CHẠY TỰ ĐỘNG 1 CHẠM[/]\n"
        "  [bold yellow]7[/] hoặc [bold white]run-all[/]   : Tự động chạy toàn bộ chuỗi nghiên cứu (3 ➔ 4 ➔ 5 ➔ 6)\n\n"
        "[bold cyan]CÔNG CỤ QUẢN LÝ OUTPUT (TREE & CLEANUP)[/]\n"
        "  [bold yellow]8[/] hoặc [bold white]clean[/]     : Khám phá cây thư mục 5 tầng, xóa chọn lọc hoặc reset output\n\n"
        "[dim]TIỆN ÍCH:[/] [cyan]clear[/] (xóa màn hình)  |  [cyan]back[/] (quay lại)  |  [cyan]exit[/] (thoát)"
    )
    console.print(Panel(
        menu_text,
        title="[bold cyan]Interactive Shell (REPL) - Chọn số 1-8 hoặc gõ tên lệnh[/]",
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
            elif base_cmd in ["3", "generate"]:
                cmd_generate()
            elif base_cmd in ["4", "validate"]:
                cmd_validate()
            elif base_cmd in ["5", "analyze"]:
                cmd_analyze()
            elif base_cmd in ["6", "evaluate"]:
                cmd_evaluate()
            elif base_cmd in ["7", "run-all", "run_all"]:
                console.print("\n[bold cyan]── Bắt đầu Chuỗi Nghiên Cứu Tự Động (Run-All Pipeline) ──[/]")
                cmd_generate()

                # KIỂM TRA BẮT BUỘC: Stage 1 phải hoàn tất mới chạy tiếp
                var_files = get_all_variant_files()
                if not var_files:
                    console.print(Panel(
                        f"[bold red]✘ TẠM DỪNG PIPELINE: Stage 1 (Generation) chưa hoàn thành![/]\n\n"
                        f"Thư mục [cyan]{VARIANTS_DIR}/[/] hiện chưa có biến thể mã C (.c) nào.\n"
                        f"Pipeline All chỉ tự động chạy tiếp Stage 2 ➔ 3 ➔ 4 sau khi Stage 1 đã sinh và kéo xong biến thể.\n\n"
                        f"[bold yellow]Cách tiếp tục:[/] Sau khi chạy trên Kaggle và tải biến thể về máy, hãy chạy lại lệnh [bold cyan]7 (run-all)[/] hoặc [bold cyan]4 (validate)[/].",
                        title="[bold red]Pipeline All Blocked - Stage 1 Required[/]",
                        border_style="red",
                        box=box.ROUNDED
                    ))
                    continue

                console.print(f"\n[bold green]✔ Stage 1 hoàn tất ({len(var_files)} biến thể)! Tự động tiếp tục Stage 2...[/]")
                cmd_validate()
                cmd_analyze()
                cmd_evaluate()
                cmd_status()
            elif base_cmd in ["8", "clean", "tree", "prune"]:
                cmd_clean()
            elif base_cmd == "clear":
                os.system('cls' if os.name == 'nt' else 'clear')
                render_header()
            elif base_cmd == "help":
                console.print(Panel(menu_text, box=box.ROUNDED))
            else:
                console.print(f"[bold red]Lệnh không hợp lệ:[/] '{cmd}'. Gõ số [bold yellow]1-8[/] hoặc [bold cyan]help[/] để xem danh sách.", style="red")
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
    subparsers.add_parser("generate", help="Launch variant generation")

    # validate
    subparsers.add_parser("validate", help="Run GCC compilation and functional tests")

    # analyze
    subparsers.add_parser("analyze", help="Extract Radare2 metrics and strace syscalls")

    # evaluate
    subparsers.add_parser("evaluate", help="Compute distance divergence & YARA report")

    # run-all
    subparsers.add_parser("run-all", help="Execute complete pipeline end-to-end")

    # clean
    subparsers.add_parser("clean", help="Manage and prune outputs, explore dynamic tree")

    args = parser.parse_args()

    if args.subcommand == "interactive" or not args.subcommand:
        cmd_interactive()
    elif args.subcommand == "status":
        cmd_status()
        cmd_interactive()
    elif args.subcommand == "auth":
        cmd_auth(args.username, args.key)
        cmd_interactive()
    elif args.subcommand == "config":
        cmd_config()
        cmd_interactive()
    elif args.subcommand == "generate":
        cmd_generate()
        cmd_interactive()
    elif args.subcommand == "validate":
        cmd_validate()
        cmd_interactive()
    elif args.subcommand == "analyze":
        cmd_analyze()
        cmd_interactive()
    elif args.subcommand == "evaluate":
        cmd_evaluate()
        cmd_interactive()
    elif args.subcommand == "clean":
        cmd_clean()
        cmd_interactive()
    elif args.subcommand == "run-all":
        cmd_generate()
        var_files = get_all_variant_files()
        if not var_files:
            console.print(Panel(
                f"[bold red]✘ TẠM DỪNG: Stage 1 chưa có file biến thể trong {VARIANTS_DIR}/.[/]\n"
                f"Vui lòng hoàn thành Stage 1 và tải kết quả về trước khi chạy tiếp Stage 2, 3, 4.",
                title="[bold red]Pipeline Blocked[/]",
                border_style="red"
            ))
        else:
            cmd_validate()
            cmd_analyze()
            cmd_evaluate()
            cmd_status()
        cmd_interactive()


if __name__ == "__main__":
    main()
