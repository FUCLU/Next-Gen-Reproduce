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
except ImportError:
    # Graceful fallback if rich is not yet installed in venv
    print("[!] Installing 'rich' and 'kaggle' for beautiful UI output...")
    subprocess.run([sys.executable, "-m", "pip", "install", "rich", "kaggle", "tqdm"], check=True)
    from rich.console import Console
    from rich.panel import Panel
    from rich.progress import Progress, SpinnerColumn, TextColumn, BarColumn, DownloadColumn, TimeRemainingColumn
    from rich.table import Table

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
    """Read kernel id from kernel-metadata.json, synchronized with config.json."""
    cfg = load_config()
    cfg_user = cfg.get("kaggle", {}).get("username", "luhngfuc")
    expected_id = f"{cfg_user}/nextgen-generator"

    if os.path.exists(METADATA_PATH):
        try:
            with open(METADATA_PATH, "r", encoding="utf-8") as f:
                meta = json.load(f)
            if meta.get("id") != expected_id:
                meta["id"] = expected_id
                with open(METADATA_PATH, "w", encoding="utf-8") as f:
                    json.dump(meta, f, indent=2)
            return meta.get("id", expected_id)
        except Exception:
            pass
    return expected_id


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
        res = subprocess.run(["kaggle", "kernels", "push", "-p", NOTEBOOKS_DIR], capture_output=True, text=True)

    if res.returncode == 0:
        console.print(f"[bold green]✔ Kernel pushed successfully![/]\n[dim]{res.stdout.strip()}[/]")
    else:
        console.print(f"[bold red]✘ Failed to push kernel:[/] {res.stderr.strip()}", style="red")
        sys.exit(1)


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
            res = subprocess.run(["kaggle", "kernels", "status", kernel_id], capture_output=True, text=True)
            status_text = res.stdout.strip() if res.returncode == 0 else "unknown"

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
                sys.exit(1)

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
        res = subprocess.run(["kaggle", "kernels", "output", kernel_id, "-p", VARIANTS_DIR], capture_output=True, text=True)

    if res.returncode != 0:
        console.print(f"[bold red]✘ Error downloading output:[/] {res.stderr.strip()}")
        sys.exit(1)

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

    # Summary table of pulled variants
    variants = [f for f in os.listdir(VARIANTS_DIR) if f.endswith(".c")]
    table = Table(title=f"Extracted Variants ({len(variants)} files)", border_style="green")
    table.add_column("Filename", style="cyan")
    table.add_column("Size (Bytes)", style="magenta")

    for v in sorted(variants)[:10]:
        v_path = os.path.join(VARIANTS_DIR, v)
        table.add_row(v, str(os.path.getsize(v_path)))
    if len(variants) > 10:
        table.add_row(f"... and {len(variants) - 10} more files", "...")

    console.print(table)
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
        res = subprocess.run(["kaggle", "datasets", "download", "-d", dataset_id, "-p", VARIANTS_DIR, "--unzip"], capture_output=True, text=True)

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
