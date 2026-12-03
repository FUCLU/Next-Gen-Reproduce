#!/usr/bin/env python3
"""
manage_kaggle.py: Professional Kaggle Automation Bridge for Next-Gen.
Features:
  - Secure credential setup (writes ~/.kaggle/kaggle.json with chmod 600)
  - Beautiful, real-time colored output using 'rich'
  - Real progress bars (NO fake delays, tracks actual byte transfer / tasks)
  - Pushes notebook to Kaggle GPU
  - Live watcher that monitors kernel execution state
  - Pulls generated variants directly into variants/ directory
"""
import os
import sys
import json
import time
import zipfile
import subprocess
import argparse

try:
    from rich.console import Console
    from rich.panel import Panel
    from rich.progress import Progress, SpinnerColumn, TextColumn, BarColumn, DownloadColumn, TimeRemainingColumn
    from rich.table import Table
    from rich import box
except ImportError:
    # Graceful fallback if rich is not yet installed in venv
    print("[!] Installing 'rich', 'kaggle', 'six' for beautiful UI output...")
    subprocess.run([sys.executable, "-m", "pip", "install", "rich", "kaggle", "six", "tqdm"], check=True)
    from rich.console import Console
    from rich.panel import Panel
    from rich.progress import Progress, SpinnerColumn, TextColumn, BarColumn, DownloadColumn, TimeRemainingColumn
    from rich.table import Table
    from rich import box

console = Console()

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
NOTEBOOKS_DIR = os.path.join(BASE_DIR, "notebooks")
VARIANTS_DIR = os.path.join(BASE_DIR, "variants")
METADATA_PATH = os.path.join(NOTEBOOKS_DIR, "kernel-metadata.json")
CONFIG_PATH = os.path.join(BASE_DIR, "config.json")


def load_config() -> dict:
    """Load configuration from config.json."""
    if os.path.exists(CONFIG_PATH):
        try:
            with open(CONFIG_PATH, "r", encoding="utf-8") as f:
                return json.load(f)
        except Exception:
            pass
    return {}


def save_config(cfg: dict):
    """Save configuration to config.json."""
    with open(CONFIG_PATH, "w", encoding="utf-8") as f:
        json.dump(cfg, f, indent=2)


def get_kernel_id() -> str:
    """Read kernel id from kernel-metadata.json, dynamically synchronized with config.json."""
    cfg = load_config()
    cfg_user = cfg.get("kaggle", {}).get("username", "luhngfuc").strip() or "luhngfuc"
    expected_id = f"{cfg_user}/nextgen-generator"

    os.makedirs(NOTEBOOKS_DIR, exist_ok=True)
    meta = {
        "id": expected_id,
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

    if os.path.exists(METADATA_PATH):
        try:
            with open(METADATA_PATH, "r", encoding="utf-8") as f:
                loaded = json.load(f)
            loaded["id"] = expected_id
            loaded["title"] = "nextgen-generator"
            for b_field in ["is_private", "enable_gpu", "enable_tpu", "enable_internet"]:
                if b_field in loaded and isinstance(loaded[b_field], str):
                    loaded[b_field] = (loaded[b_field].lower() == "true")
            meta.update(loaded)
            meta["id"] = expected_id
            meta["title"] = "nextgen-generator"
        except Exception:
            pass

    meta["id"] = expected_id
    try:
        with open(METADATA_PATH, "w", encoding="utf-8") as f:
            json.dump(meta, f, indent=2)
    except Exception:
        pass

    return expected_id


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


def setup_auth(key: str, username: str = None):
    """Write ~/.kaggle/kaggle.json and synchronize config.json."""
    cfg = load_config()
    username = username or cfg.get("kaggle", {}).get("username", "luhngfuc")

    kaggle_dir = os.path.expanduser("~/.kaggle")
    os.makedirs(kaggle_dir, exist_ok=True)
    json_path = os.path.join(kaggle_dir, "kaggle.json")

    payload = {"username": username, "key": key.strip()}
    with open(json_path, "w", encoding="utf-8") as f:
        json.dump(payload, f, indent=2)

    # Set Unix permissions 600 (owner read/write only)
    try:
        os.chmod(json_path, 0o600)
    except Exception:
        pass

    # Synchronize config.json
    if "kaggle" not in cfg:
        cfg["kaggle"] = {}
    cfg["kaggle"]["username"] = username
    cfg["kaggle"]["key"] = key.strip()
    save_config(cfg)

    # Synchronize kernel-metadata.json
    get_kernel_id()

    console.print(Panel(
        f"[bold green]✔ Kaggle credentials saved securely![/]\n"
        f"Location: [cyan]{json_path}[/]\n"
        f"Username: [yellow]{username}[/]\n"
        f"Permissions: [magenta]0600 (Private)[/]",
        title="Authentication Configured",
        border_style="green"
    ))


def push_notebook():
    """Push notebook to Kaggle GPU via Kaggle CLI."""
    kernel_id = get_kernel_id()
    console.print(Panel(
        f"[bold cyan]Pushing Notebook to Kaggle GPU...[/]\n"
        f"Target Kernel: [yellow]{kernel_id}[/]\n"
        f"Source: [cyan]{NOTEBOOKS_DIR}[/]",
        title="Kaggle Kernels Push",
        border_style="cyan"
    ))

    with console.status("[bold green]Uploading code and metadata to Kaggle...", spinner="dots"):
        res = subprocess.run(get_kaggle_cmd() + ["kernels", "push", "-p", NOTEBOOKS_DIR], capture_output=True, text=True, env=get_kaggle_env())

    if res.returncode == 0:
        console.print(f"[bold green]✔ Kernel pushed successfully![/]\n[dim]{res.stdout.strip()}[/]")
        return True
    else:
        err = res.stderr.strip() or res.stdout.strip() or f"Process exited with code {res.returncode}"
        console.print(f"[bold red]✘ Failed to push kernel:[/] {err}", style="red")
        return False


def watch_kernel(kernel_id: str = None, poll_interval: int = 15):
    """Monitor live kernel execution status on Kaggle until complete or error."""
    kernel_id = kernel_id or get_kernel_id()
    console.print(f"\n[bold yellow]Monitoring Kernel Execution:[/] [cyan]{kernel_id}[/]")

    start_time = time.time()
    last_status = ""

    with Progress(
        SpinnerColumn(),
        TextColumn("[progress.description]{task.description}"),
        TimeRemainingColumn(),
        console=console
    ) as progress:
        task = progress.add_task("[yellow]Querying initial status...", total=None)

        while True:
            res = subprocess.run(get_kaggle_cmd() + ["kernels", "status", kernel_id], capture_output=True, text=True, env=get_kaggle_env())
            status_text = res.stdout.strip() if res.returncode == 0 else (res.stderr.strip() or res.stdout.strip() or "unknown")

            # Parse status
            elapsed = round(time.time() - start_time)
            mins, secs = divmod(elapsed, 60)
            time_str = f"{mins}m {secs}s"

            progress.update(task, description=f"[bold cyan]Status:[/] [yellow]{status_text}[/] | Elapsed: [green]{time_str}[/]")

            if "complete" in status_text.lower():
                progress.update(task, description="[bold green]✔ Execution Complete![/]")
                console.print(f"\n[bold green]✔ Job finished in {time_str}![/] Ready to download results.")
                break
            elif "error" in status_text.lower() or "cancel" in status_text.lower():
                progress.update(task, description=f"[bold red]✘ Job Failed: {status_text}[/]")
                console.print(f"\n[bold red]✘ Kaggle execution terminated with error: {status_text}[/]")
                return False

            time.sleep(poll_interval)


def pull_results(kernel_id: str = None):
    """Download output files from Kaggle and extract into variants/."""
    kernel_id = kernel_id or get_kernel_id()
    os.makedirs(VARIANTS_DIR, exist_ok=True)

    console.print(Panel(
        f"[bold cyan]Downloading output from Kaggle...[/]\n"
        f"Kernel: [yellow]{kernel_id}[/]\n"
        f"Destination: [cyan]{VARIANTS_DIR}[/]",
        title="Pull Results",
        border_style="cyan"
    ))

    with console.status("[bold green]Fetching artifacts from Kaggle...", spinner="arrow3"):
        res = subprocess.run(get_kaggle_cmd() + ["kernels", "output", kernel_id, "-p", VARIANTS_DIR], capture_output=True, text=True, env=get_kaggle_env())

    if res.returncode != 0:
        err = res.stderr.strip() or res.stdout.strip() or f"Process exited with code {res.returncode}"
        console.print(f"[bold red]✘ Error downloading output:[/] {err}")
        return False

    console.print(f"[dim]{res.stdout.strip()}[/]")

    # Check for zip archives and extract with progress bar
    zip_files = [f for f in os.listdir(VARIANTS_DIR) if f.endswith(".zip")]
    for zf in zip_files:
        zip_path = os.path.join(VARIANTS_DIR, zf)
        with zipfile.ZipFile(zip_path, 'r') as z:
            members = z.namelist()
            with Progress(
                TextColumn("[progress.description]{task.description}"),
                BarColumn(),
                TextColumn("[progress.percentage]{task.percentage:>3.0f}%"),
                console=console
            ) as progress:
                extract_task = progress.add_task(f"[cyan]Unpacking {zf}...", total=len(members))
                for member in members:
                    z.extract(member, VARIANTS_DIR)
                    progress.advance(extract_task)

    # Clean up non-variant temporary noise pulled from Kaggle root if any
    for noisy in ["source", "prompts", "variants"]:
        noisy_dir = os.path.join(VARIANTS_DIR, noisy)
        if os.path.isdir(noisy_dir):
            import shutil
            shutil.rmtree(noisy_dir, ignore_errors=True)

    # Summary tree of pulled variants
    from rich.tree import Tree
    import glob
    variants = sorted(glob.glob(os.path.join(VARIANTS_DIR, "**", "*.c"), recursive=True))
    if variants:
        root_tree = Tree(f"[bold cyan]{VARIANTS_DIR}[/] ([bold green]{len(variants)} total variants[/])")
        tree_dict = {}
        for v in variants:
            rel = os.path.relpath(v, VARIANTS_DIR)
            parts = rel.replace("\\", "/").split("/")
            if len(parts) >= 5:
                d_name, m_name, s_name, f_name, fname = parts[0], parts[1], parts[2], parts[3], parts[4]
                tree_dict.setdefault(d_name, {}).setdefault(m_name, {}).setdefault(s_name, {}).setdefault(f_name, []).append((fname, os.path.getsize(v)))
            elif len(parts) == 4:
                m_name, s_name, f_name, fname = parts[0], parts[1], parts[2], parts[3]
                tree_dict.setdefault("archive", {}).setdefault(m_name, {}).setdefault(s_name, {}).setdefault(f_name, []).append((fname, os.path.getsize(v)))
            elif len(parts) == 3:
                m_name, s_name, fname = parts[0], parts[1], parts[2]
                tree_dict.setdefault("archive", {}).setdefault(m_name, {}).setdefault(s_name, {}).setdefault("general", []).append((fname, os.path.getsize(v)))
            else:
                tree_dict.setdefault("root", {}).setdefault("general", {}).setdefault("general", {}).setdefault("flat", []).append((parts[-1], os.path.getsize(v)))

        for d, models in tree_dict.items():
            d_branch = root_tree.add(f"[bold magenta]📅 {d}/[/]")
            for m, srcs in models.items():
                m_branch = d_branch.add(f"[bold yellow]🤖 {m}/[/]")
                for s, focuses in srcs.items():
                    s_branch = m_branch.add(f"[bold green]📄 {s}/[/]")
                    for f, f_list in focuses.items():
                        f_branch = s_branch.add(f"[cyan]🎯 {f}/[/] [dim]({len(f_list)} files)[/]")
                        for fname, fsize in f_list:
                            f_branch.add(f"[white]{fname}[/] [dim magenta]({fsize} B)[/]")
        console.print(Panel(root_tree, title="[bold green]Extracted Dynamic Variants Tree[/]", box=box.ROUNDED))
    else:
        console.print(f"[yellow]No .c variants found in {VARIANTS_DIR}[/]")
    console.print(f"\n[bold green]✔ All variants ready in {VARIANTS_DIR}![/]")
    console.print("[yellow]Next step: Run 'python run_pipeline.py --step all' to validate and measure![/]")


def pull_dataset_checkpoint(dataset_id: str = "luhngfuc/nextgen-variants-checkpoint"):
    """Download checkpoint dataset directly from Kaggle Datasets."""
    os.makedirs(VARIANTS_DIR, exist_ok=True)
    console.print(Panel(
        f"[bold cyan]Pulling Checkpoint Dataset from Kaggle...[/]\n"
        f"Dataset: [yellow]{dataset_id}[/]\n"
        f"Destination: [cyan]{VARIANTS_DIR}[/]",
        title="Pull Dataset Checkpoint",
        border_style="cyan"
    ))

    with console.status("[bold green]Downloading checkpoint dataset...", spinner="dots"):
        res = subprocess.run(get_kaggle_cmd() + ["datasets", "download", "-d", dataset_id, "-p", VARIANTS_DIR, "--unzip"], capture_output=True, text=True, env=get_kaggle_env())

    if res.returncode == 0:
        console.print(f"[bold green]✔ Checkpoint dataset downloaded and unzipped successfully![/]")
        pull_results()
    else:
        console.print(f"[bold red]✘ Failed to pull dataset:[/] {res.stderr.strip()}", style="red")


def main():
    parser = argparse.ArgumentParser(description="Next-Gen Kaggle Automation Manager")
    subparsers = parser.add_subparsers(dest="action")

    # auth
    auth_parser = subparsers.add_parser("auth", help="Setup Kaggle API token")
    auth_parser.add_argument("--key", required=True, help="Your Kaggle API Token Key")
    auth_parser.add_argument("--username", default="luhngfuc", help="Kaggle username")

    # push
    subparsers.add_parser("push", help="Push notebook to Kaggle GPU")

    # watch
    subparsers.add_parser("watch", help="Monitor live execution status")

    # pull
    subparsers.add_parser("pull", help="Download and extract results from kernel")

    # pull_dataset
    subparsers.add_parser("pull_dataset", help="Download from permanent checkpoint dataset")

    # all
    subparsers.add_parser("run_all", help="Push, watch until complete, and pull results automatically")

    args = parser.parse_args()

    if args.action == "auth":
        setup_auth(args.key, args.username)
    elif args.action == "push":
        push_notebook()
    elif args.action == "watch":
        watch_kernel()
    elif args.action == "pull":
        pull_results()
    elif args.action == "pull_dataset":
        pull_dataset_checkpoint()
    elif args.action == "run_all":
        push_notebook()
        watch_kernel()
        pull_results()
    else:
        parser.print_help()


if __name__ == "__main__":
    main()
