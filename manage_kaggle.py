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
KAGGLE_STAGING_DIR = os.path.join(NOTEBOOKS_DIR, ".kaggle_build")
VARIANTS_DIR = os.path.join(BASE_DIR, "variants")
BINARIES_DIR = os.path.join(BASE_DIR, "binaries")
RESULTS_DIR = os.path.join(BASE_DIR, "results")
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


def get_checkpoint_dataset_id(cfg: dict = None) -> str:
    """Return Kaggle Dataset ID used for persistent variant checkpoints."""
    if cfg is None:
        cfg = load_config()
    custom_ds = (cfg.get("checkpoint_dataset") or "").strip()
    if custom_ds and "/" in custom_ds:
        return custom_ds
    cfg_user = cfg.get("kaggle", {}).get("username", "luhngfuc").strip() or "luhngfuc"
    return f"{cfg_user}/nextgen-variants-checkpoint"


def ensure_checkpoint_dataset(cfg: dict = None) -> tuple:
    """
    Ensure the private checkpoint dataset exists on Kaggle so kernel-metadata.json
    can mount it and notebook runs can push new versions to it.
    Returns (dataset_id, exists_on_kaggle).
    """
    if cfg is None:
        cfg = load_config()
    dataset_id = get_checkpoint_dataset_id(cfg)
    has_key = bool((cfg.get("kaggle", {}).get("key") or "").strip())
    if not has_key:
        return dataset_id, False

    env = get_kaggle_env(cfg)
    k_cmd = get_kaggle_cmd()

    try:
        st = subprocess.run(k_cmd + ["datasets", "status", dataset_id], capture_output=True, text=True, env=env, timeout=30)
        if st.returncode == 0:
            return dataset_id, True
    except Exception:
        pass

    import tempfile
    try:
        with tempfile.TemporaryDirectory() as tmp_dir:
            meta = {
                "title": "Next-Gen Variants Checkpoint",
                "id": dataset_id,
                "licenses": [{"name": "CC0-1.0"}],
                "isPrivate": True,
            }
            with open(os.path.join(tmp_dir, "dataset-metadata.json"), "w", encoding="utf-8") as f:
                json.dump(meta, f, indent=2)
            with open(os.path.join(tmp_dir, "checkpoint_manifest.json"), "w", encoding="utf-8") as f:
                json.dump({"initialized": True, "dataset_id": dataset_id}, f, indent=2)

            cr = subprocess.run(k_cmd + ["datasets", "create", "-p", tmp_dir, "-q"], capture_output=True, text=True, env=env, timeout=60)
            if cr.returncode == 0:
                return dataset_id, True
            # Verify once more in case dataset existed despite status error
            st2 = subprocess.run(k_cmd + ["datasets", "status", dataset_id], capture_output=True, text=True, env=env, timeout=30)
            return dataset_id, (st2.returncode == 0)
    except Exception:
        return dataset_id, False


def sync_kernel_metadata(cfg: dict = None, extra_dataset_sources: list = None) -> str:
    """Read/write kernel-metadata.json synchronized with config.json and checkpoint dataset."""
    if cfg is None:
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

    if extra_dataset_sources:
        ds_list = list(meta.get("dataset_sources") or [])
        for ds in extra_dataset_sources:
            if ds and ds not in ds_list:
                ds_list.append(ds)
        meta["dataset_sources"] = ds_list

    meta["id"] = expected_id
    try:
        with open(METADATA_PATH, "w", encoding="utf-8") as f:
            json.dump(meta, f, indent=2)
    except Exception:
        pass

    return expected_id


def get_kernel_id() -> str:
    """Read kernel id from kernel-metadata.json, dynamically synchronized with config.json."""
    return sync_kernel_metadata()


def compute_notebook_logic_sha256(nb: dict) -> str:
    """
    Compute deterministic SHA-256 of notebook execution logic (Cell 1 after BASE_DIR + Cells 2..N),
    excluding PAYLOAD and JOB_CONFIG so config/source updates do not cause circular hash changes.
    """
    import hashlib
    h = hashlib.sha256()
    for idx, cell in enumerate(nb.get("cells", [])):
        if cell.get("cell_type") != "code":
            continue
        text = "".join(cell.get("source", []))
        if idx == 1 or "PAYLOAD = {" in text or "JOB_CONFIG = {" in text:
            anchor = 'BASE_DIR = "/kaggle/working"'
            pos = text.find(anchor)
            if pos != -1:
                text = text[pos:]
        normalized = "\n".join(line.rstrip("\r\n") for line in text.splitlines())
        h.update(f"cell:{idx}\n{normalized}\n".encode("utf-8"))
    return h.hexdigest()[:16]


def stage_kaggle_push_bundle(
    cfg: dict = None,
    payload_data: dict = None,
    job_data: dict = None,
    dataset_id: str = None,
) -> tuple:
    """
    Build an isolated, gitignored staging folder (notebooks/.kaggle_build/) containing
    per-user kernel-metadata.json + rendered kaggle_generator.ipynb without mutating the
    tracked template notebook in notebooks/.
    Returns (staging_dir, logic_hash, run_signature).
    """
    import re
    import shutil

    if cfg is None:
        cfg = load_config()
    src_nb_path = os.path.join(NOTEBOOKS_DIR, "kaggle_generator.ipynb")
    if not os.path.exists(src_nb_path):
        return NOTEBOOKS_DIR, "", ""

    ds_id = dataset_id or get_checkpoint_dataset_id(cfg)
    sync_kernel_metadata(cfg, extra_dataset_sources=[ds_id] if ds_id else None)

    with open(src_nb_path, "r", encoding="utf-8") as f:
        nb = json.load(f)

    logic_hash = compute_notebook_logic_sha256(nb)
    user = cfg.get("kaggle", {}).get("username", "luhngfuc").strip() or "luhngfuc"
    interval_sec = int(cfg.get("checkpoint_interval_seconds", 180))
    every_n = int(cfg.get("checkpoint_every_n", 5))
    run_signature = ""

    for cell in nb.get("cells", []):
        joined = "".join(cell.get("source", []))
        if "PAYLOAD = {" not in joined and "JOB_CONFIG = {" not in joined:
            continue

        if payload_data is not None and job_data is not None:
            full_job = dict(job_data)
            full_job.update({
                "kaggle_username": user,
                "checkpoint_dataset": ds_id,
                "checkpoint_interval_seconds": interval_sec,
                "checkpoint_every_n": every_n,
                "notebook_logic_sha256": logic_hash,
            })
            run_signature = compute_run_signature(payload_data, full_job)
            repl_payload = f"PAYLOAD = {json.dumps(payload_data, indent=2)}\n\n"
            repl_job = f"JOB_CONFIG = {json.dumps(full_job, indent=2)}\n\n"
            anchor_top = "console = Console()\n"
            anchor_bot = 'BASE_DIR = "/kaggle/working"'
            top_idx = joined.find(anchor_top)
            bot_idx = joined.find(anchor_bot)
            if top_idx != -1 and bot_idx != -1:
                head = joined[:top_idx + len(anchor_top)] + "\n"
                tail = joined[bot_idx:]
                joined = head + repl_payload + repl_job + tail
            else:
                joined = re.sub(r"PAYLOAD\s*=\s*\{.*?\n\}\n", lambda m: repl_payload, joined, flags=re.DOTALL)
                joined = re.sub(r"JOB_CONFIG\s*=\s*\{.*?\n\}\n", lambda m: repl_job, joined, flags=re.DOTALL)
            cell["source"] = [l + "\n" for l in joined.splitlines()]
        else:
            m_job = re.search(r"JOB_CONFIG\s*=\s*(\{.*?\n\})", joined, flags=re.DOTALL)
            if m_job:
                try:
                    existing_job = json.loads(m_job.group(1))
                    existing_job["kaggle_username"] = user
                    existing_job["checkpoint_dataset"] = ds_id
                    existing_job["checkpoint_interval_seconds"] = interval_sec
                    existing_job["checkpoint_every_n"] = every_n
                    existing_job["notebook_logic_sha256"] = logic_hash
                    new_job_str = f"JOB_CONFIG = {json.dumps(existing_job, indent=2)}"
                    joined = joined[:m_job.start()] + new_job_str + joined[m_job.end():]
                    cell["source"] = [l + "\n" for l in joined.splitlines()]
                except Exception:
                    pass
        break

    os.makedirs(KAGGLE_STAGING_DIR, exist_ok=True)
    if os.path.exists(METADATA_PATH):
        shutil.copy2(METADATA_PATH, os.path.join(KAGGLE_STAGING_DIR, "kernel-metadata.json"))
    with open(os.path.join(KAGGLE_STAGING_DIR, "kaggle_generator.ipynb"), "w", encoding="utf-8") as f:
        json.dump(nb, f, indent=1)
    return KAGGLE_STAGING_DIR, logic_hash, run_signature


def sync_notebook_checkpoint_config(nb_path: str = None, cfg: dict = None, dataset_id: str = None) -> str:
    """Stage notebook with current checkpoint config into notebooks/.kaggle_build/ without mutating tracked files."""
    if nb_path and os.path.abspath(nb_path) != os.path.abspath(os.path.join(NOTEBOOKS_DIR, "kaggle_generator.ipynb")):
        return compute_notebook_logic_sha256(json.load(open(nb_path, "r", encoding="utf-8"))) if os.path.exists(nb_path) else ""
    _, logic_hash, _ = stage_kaggle_push_bundle(cfg=cfg, dataset_id=dataset_id)
    return logic_hash


def compute_run_signature(payload_data: dict, job_data: dict) -> str:
    """Compute the exact same 16-char SHA-256 RUN_SIGNATURE used inside Cell 3 of the notebook."""
    import hashlib
    mode = (job_data.get("mode") or "source_gen").strip()
    raw_targets = job_data.get("targets", [])
    all_sources = payload_data.get("sources", {})
    if not raw_targets or raw_targets == ["all"]:
        targets = sorted([k for k in all_sources.keys() if k != "testapi.c"])
    else:
        targets = sorted(raw_targets)

    resolved_sources = {t: all_sources[t] for t in targets if t in all_sources}
    if mode == "binary_llm":
        sig_payload = {
            "logic_version": "v2_dataset_ckpt_binllm",
            "notebook_logic_sha256": job_data.get("notebook_logic_sha256", ""),
            "mode": "binary_llm",
            "model": job_data.get("model", "qwen2.5-coder:7b"),
            "targets": targets,
            "variants_per_target": int(job_data.get("variants_per_target", 3)),
            "max_functions": int(job_data.get("max_functions", 8)),
            "sources": resolved_sources,
            "tests": payload_data.get("tests", {}),
        }
    else:
        focuses = sorted([str(k) for k in job_data.get("focuses", ["1", "2", "3", "4", "5"])])
        seeds = list(job_data.get("seeds", [42, 100, 202, 303, 404]))
        profiles = sorted(job_data.get("prompt_profiles") or [job_data.get("prompt_profile", "codegenome")])

        sig_payload = {
            "logic_version": "v2_dataset_ckpt",
            "notebook_logic_sha256": job_data.get("notebook_logic_sha256", ""),
            "model": job_data.get("model", "qwen2.5-coder:7b"),
            "targets": targets,
            "focuses": focuses,
            "seeds": seeds,
            "prompt_profiles": profiles,
            "sources": resolved_sources,
            "prompts": payload_data.get("prompts", {}),
        }
    return hashlib.sha256(
        json.dumps(sig_payload, sort_keys=True, ensure_ascii=False).encode("utf-8")
    ).hexdigest()[:16]


def get_kernel_status(kernel_id: str = None, cfg: dict = None) -> dict:
    """Query Kaggle kernel execution status safely without raising."""
    if cfg is None:
        cfg = load_config()
    kernel_id = kernel_id or sync_kernel_metadata(cfg)
    has_key = bool((cfg.get("kaggle", {}).get("key") or "").strip())
    if not has_key:
        return {"kernel_id": kernel_id, "reachable": False, "status": "no_key", "raw": "Kaggle API key missing", "is_complete": False, "is_running": False, "is_error": False}
    try:
        res = subprocess.run(get_kaggle_cmd() + ["kernels", "status", kernel_id], capture_output=True, text=True, env=get_kaggle_env(cfg), timeout=25)
        raw = (res.stdout or res.stderr or "").strip()
        low = raw.lower()
        is_complete = "complete" in low
        is_running = ("running" in low) or ("queued" in low)
        is_error = ("error" in low) or ("cancel" in low)
        status = "complete" if is_complete else ("running" if is_running else ("error" if is_error else (raw or "unknown")))
        return {
            "kernel_id": kernel_id,
            "reachable": (res.returncode == 0),
            "status": status,
            "raw": raw,
            "is_complete": is_complete,
            "is_running": is_running,
            "is_error": is_error,
        }
    except Exception as e:
        return {"kernel_id": kernel_id, "reachable": False, "status": "unreachable", "raw": str(e), "is_complete": False, "is_running": False, "is_error": False}


def inspect_checkpoint_sources(cfg: dict = None, pending_job: dict = None) -> dict:
    """
    Inspect lightweight metadata from Kaggle Kernel, Kaggle Checkpoint Dataset,
    and local variants/ so the user can pick the newest/best version before pulling.
    """
    import csv
    import glob
    import io
    import tempfile

    if cfg is None:
        cfg = load_config()

    kernel_id = (pending_job or {}).get("kernel_id") or sync_kernel_metadata(cfg)
    dataset_id = (pending_job or {}).get("checkpoint_dataset") or get_checkpoint_dataset_id(cfg)
    expected_sig = (pending_job or {}).get("run_signature", "")

    kernel_info = get_kernel_status(kernel_id=kernel_id, cfg=cfg)

    ds_info = {
        "dataset_id": dataset_id,
        "reachable": False,
        "has_checkpoint": False,
        "mode": "",
        "run_signature": "",
        "run_date": "",
        "completed_count": 0,
        "total_tasks": 0,
        "updated_at": "",
        "reason": "",
        "job_summary": {},
        "files": [],
        "matches_pending": None,
        "error": "",
    }

    has_key = bool((cfg.get("kaggle", {}).get("key") or "").strip())
    if has_key:
        env = get_kaggle_env(cfg)
        k_cmd = get_kaggle_cmd()
        try:
            with tempfile.TemporaryDirectory() as tmp_dir:
                dl = subprocess.run(
                    k_cmd + ["datasets", "download", "-d", dataset_id, "-f", "checkpoint_manifest.json", "-p", tmp_dir, "-o", "-q"],
                    capture_output=True, text=True, env=env, timeout=25
                )
                mf_path = os.path.join(tmp_dir, "checkpoint_manifest.json")
                if dl.returncode == 0 and os.path.exists(mf_path):
                    with open(mf_path, "r", encoding="utf-8") as mf:
                        m = json.load(mf)
                    ds_info["reachable"] = True
                    ds_info["mode"] = m.get("mode") or (m.get("job_summary") or {}).get("mode", "source_gen")
                    ds_info["run_signature"] = m.get("run_signature", "")
                    ds_info["run_date"] = m.get("run_date", "")
                    ds_info["completed_count"] = int(m.get("completed_count", 0) or 0)
                    ds_info["total_tasks"] = int(m.get("total_tasks", 0) or 0)
                    ds_info["updated_at"] = m.get("updated_at", "")
                    ds_info["reason"] = m.get("reason", "")
                    ds_info["job_summary"] = m.get("job_summary", {})
                    ds_info["has_checkpoint"] = bool(ds_info["run_signature"] or ds_info["completed_count"] > 0)
                    if expected_sig and ds_info["run_signature"]:
                        ds_info["matches_pending"] = (ds_info["run_signature"] == expected_sig)
                else:
                    ds_info["error"] = (dl.stderr or dl.stdout or "").strip()

                fl = subprocess.run(
                    k_cmd + ["datasets", "files", "-v", dataset_id],
                    capture_output=True, text=True, env=env, timeout=25
                )
                if fl.returncode == 0 and fl.stdout.strip():
                    ds_info["reachable"] = True
                    rows = list(csv.DictReader(io.StringIO(fl.stdout.strip())))
                    ds_info["files"] = rows
                    if not ds_info["updated_at"] and rows:
                        dates = [r.get("creationDate", "") for r in rows if r.get("creationDate")]
                        if dates:
                            ds_info["updated_at"] = max(dates)
                    if any(r.get("name") == "variants_checkpoint.zip" for r in rows):
                        ds_info["has_checkpoint"] = True
        except Exception as e:
            ds_info["error"] = str(e)
    else:
        ds_info["error"] = "Kaggle API key missing"

    local_c = sorted(glob.glob(os.path.join(VARIANTS_DIR, "**", "*.c"), recursive=True))
    local_binllm = sorted(glob.glob(os.path.join(BINARIES_DIR, "*__binllm__*")))
    local_info = {
        "c_count": len(local_c),
        "binllm_count": len(local_binllm),
        "mode": "",
        "run_signature": "",
        "completed_count": 0,
        "total_tasks": 0,
        "updated_at": "",
        "job_summary": {},
        "matches_pending": None,
    }
    for fname in ("checkpoint.json", "checkpoint_manifest.json"):
        lp = os.path.join(VARIANTS_DIR, fname)
        if os.path.exists(lp):
            try:
                with open(lp, "r", encoding="utf-8") as f:
                    ld = json.load(f)
                if not local_info["mode"]:
                    local_info["mode"] = ld.get("mode") or (ld.get("job_summary") or {}).get("mode", "")
                if not local_info["run_signature"]:
                    local_info["run_signature"] = ld.get("run_signature", "")
                if not local_info["updated_at"]:
                    local_info["updated_at"] = ld.get("updated_at", "")
                if not local_info["job_summary"]:
                    local_info["job_summary"] = ld.get("job_summary", {})
                if "completed" in ld and isinstance(ld["completed"], dict):
                    local_info["completed_count"] = len(ld["completed"])
                elif "completed_count" in ld:
                    local_info["completed_count"] = int(ld.get("completed_count", 0) or 0)
                if "total_tasks" in ld:
                    local_info["total_tasks"] = int(ld.get("total_tasks", 0) or 0)
            except Exception:
                pass
    if expected_sig and local_info["run_signature"]:
        local_info["matches_pending"] = (local_info["run_signature"] == expected_sig)

    # Determine recommended newest option
    recommended = "dataset"
    if kernel_info["is_complete"]:
        ds_done = (
            ds_info["has_checkpoint"]
            and ds_info["total_tasks"] > 0
            and ds_info["completed_count"] >= ds_info["total_tasks"]
            and (not expected_sig or ds_info["run_signature"] == expected_sig)
        )
        recommended = "dataset" if ds_done else "kernel"
    elif kernel_info["is_running"]:
        recommended = "watch"
    elif ds_info["has_checkpoint"]:
        recommended = "dataset"
    elif local_info["c_count"] > 0 or local_info["binllm_count"] > 0:
        recommended = "local"

    return {
        "kernel": kernel_info,
        "dataset": ds_info,
        "local": local_info,
        "recommended": recommended,
    }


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
    """Push notebook to Kaggle GPU via Kaggle CLI using isolated gitignored staging folder."""
    cfg = load_config()
    ds_id, ds_ok = ensure_checkpoint_dataset(cfg)
    kernel_id = sync_kernel_metadata(cfg, extra_dataset_sources=[ds_id] if ds_ok else None)
    push_dir, logic_hash, _ = stage_kaggle_push_bundle(cfg=cfg, dataset_id=ds_id)
    console.print(Panel(
        f"[bold cyan]Pushing Notebook to Kaggle GPU...[/]\n"
        f"Target Kernel: [yellow]{kernel_id}[/]\n"
        f"Checkpoint Dataset: [green]{ds_id}[/] ({'mounted' if ds_ok else 'will create on run'})\n"
        f"Logic Hash: [dim]{logic_hash or 'N/A'}[/]\n"
        f"Staged Source: [cyan]{push_dir}[/]",
        title="Kaggle Kernels Push",
        border_style="cyan"
    ))

    with console.status("[bold green]Uploading code and metadata to Kaggle...", spinner="dots"):
        res = subprocess.run(get_kaggle_cmd() + ["kernels", "push", "-p", push_dir], capture_output=True, text=True, env=get_kaggle_env())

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
                return True
            elif "error" in status_text.lower() or "cancel" in status_text.lower():
                progress.update(task, description=f"[bold red]✘ Job Failed: {status_text}[/]")
                console.print(f"\n[bold red]✘ Kaggle execution terminated with error: {status_text}[/]")
                return False

            time.sleep(poll_interval)


def _render_variants_tree(title: str = "[bold green]Extracted Dynamic Variants Tree[/]"):
    """Render directory tree of pulled .c variants in VARIANTS_DIR."""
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
        console.print(Panel(root_tree, title=title, box=box.ROUNDED))
    else:
        console.print(f"[yellow]No .c variants found in {VARIANTS_DIR}[/]")
    console.print(f"\n[bold green]✔ All variants ready in {VARIANTS_DIR}![/]")
    console.print("[yellow]Next step: Run 'python run_pipeline.py --step all' to validate and measure![/]")


def sync_pulled_binllm_artifacts(variants_dir: str = VARIANTS_DIR, binaries_dir: str = BINARIES_DIR, results_dir: str = RESULTS_DIR) -> dict:
    """
    If pulled Kaggle artifacts contain Phase 1b (binary_llm) outputs inside variants/binllm_outputs/,
    route patched ELF binaries into binaries/ and patch audit logs into results/.
    """
    import glob
    import shutil
    from datetime import datetime

    binllm_stage = os.path.join(variants_dir, "binllm_outputs")
    if not os.path.isdir(binllm_stage):
        return {"detected": False, "binaries_copied": 0, "originals_copied": 0, "patches_logged": 0}

    os.makedirs(binaries_dir, exist_ok=True)
    os.makedirs(results_dir, exist_ok=True)

    run_date = datetime.now().strftime("%Y-%m-%d")
    for mf_name in ("checkpoint.json", "checkpoint_manifest.json"):
        mf_path = os.path.join(variants_dir, mf_name)
        if os.path.exists(mf_path):
            try:
                with open(mf_path, "r", encoding="utf-8") as f:
                    d = json.load(f)
                if d.get("run_date"):
                    run_date = d["run_date"]
                    break
            except Exception:
                pass

    date_bin_dir = os.path.join(binaries_dir, run_date)
    date_res_dir = os.path.join(results_dir, run_date)
    os.makedirs(date_bin_dir, exist_ok=True)
    os.makedirs(date_res_dir, exist_ok=True)

    bins_copied = 0
    origs_copied = 0
    for root, _, files in os.walk(binllm_stage):
        for fn in sorted(files):
            src_p = os.path.join(root, fn)
            if fn == "binary_llm_patches.jsonl":
                continue
            if "__binllm__" in fn:
                dst_flat = os.path.join(binaries_dir, fn)
                shutil.copy2(src_p, dst_flat)
                try:
                    os.chmod(dst_flat, 0o755)
                except Exception:
                    pass
                parts = fn.split("__")
                stem = parts[0] if len(parts) >= 3 else "unknown"
                safe_m = parts[2] if len(parts) >= 3 else "model"
                tree_dir = os.path.join(date_bin_dir, "binary_llm", safe_m, stem)
                os.makedirs(tree_dir, exist_ok=True)
                dst_tree = os.path.join(tree_dir, fn)
                shutil.copy2(src_p, dst_tree)
                try:
                    os.chmod(dst_tree, 0o755)
                except Exception:
                    pass
                bins_copied += 1
            elif "__ORIGINAL" in fn:
                dst_orig = os.path.join(binaries_dir, fn)
                if not os.path.exists(dst_orig):
                    shutil.copy2(src_p, dst_orig)
                    try:
                        os.chmod(dst_orig, 0o755)
                    except Exception:
                        pass
                    origs_copied += 1
                base_tree = os.path.join(date_bin_dir, "baseline")
                os.makedirs(base_tree, exist_ok=True)
                dst_base_tree = os.path.join(base_tree, fn)
                if not os.path.exists(dst_base_tree):
                    shutil.copy2(src_p, dst_base_tree)

    patch_logs = glob.glob(os.path.join(binllm_stage, "**", "binary_llm_patches.jsonl"), recursive=True)
    merged_rows = {}
    existing_res_log = os.path.join(results_dir, "binary_llm_patches.jsonl")
    for p in [existing_res_log] + patch_logs:
        if not os.path.exists(p):
            continue
        try:
            with open(p, "r", encoding="utf-8") as f:
                for line in f:
                    if line.strip():
                        rec = json.loads(line)
                        key = rec.get("binary") or line
                        merged_rows[key] = rec
        except Exception:
            pass

    if merged_rows:
        for td in (results_dir, date_res_dir):
            out_log = os.path.join(td, "binary_llm_patches.jsonl")
            try:
                with open(out_log, "w", encoding="utf-8") as f:
                    for rec in merged_rows.values():
                        f.write(json.dumps(rec) + "\n")
            except Exception:
                pass

    if merged_rows or bins_copied > 0:
        tbl = Table(box=box.ROUNDED, title="[bold cyan]Pulled Phase 1b (Binary-LLM) Artifacts[/]")
        tbl.add_column("Binary", style="cyan")
        tbl.add_column("Proposed", justify="right")
        tbl.add_column("Applied", justify="right", style="green")
        tbl.add_column("Status", justify="center")
        for rec in merged_rows.values():
            st_str = "[green]PASS[/]" if rec.get("success") else f"[yellow]{rec.get('error', '0 patches')[:24]}[/]"
            tbl.add_row(
                str(rec.get("binary", "")),
                str(rec.get("patches_proposed", 0)),
                str(rec.get("patches_applied", 0)),
                st_str,
            )
        console.print(tbl)
        console.print(
            f"[bold green]✔ Synced {bins_copied} Binary-LLM ELF(s) -> {binaries_dir}/ "
            f"and {len(merged_rows)} patch record(s) -> {results_dir}/binary_llm_patches.jsonl[/]"
        )

    return {
        "detected": True,
        "binaries_copied": bins_copied,
        "originals_copied": origs_copied,
        "patches_logged": len(merged_rows),
    }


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
    for noisy in ["source", "prompts", "variants", "src", "tests"]:
        noisy_dir = os.path.join(VARIANTS_DIR, noisy)
        if os.path.isdir(noisy_dir):
            import shutil
            shutil.rmtree(noisy_dir, ignore_errors=True)

    bl_sync = sync_pulled_binllm_artifacts()
    if not bl_sync.get("detected"):
        _render_variants_tree()
    return True


def pull_dataset_checkpoint(dataset_id: str = None):
    """Download checkpoint dataset directly from Kaggle Datasets and unpack variants_checkpoint.zip."""
    cfg = load_config()
    dataset_id = dataset_id or get_checkpoint_dataset_id(cfg)
    os.makedirs(VARIANTS_DIR, exist_ok=True)
    console.print(Panel(
        f"[bold cyan]Pulling Checkpoint Dataset from Kaggle...[/]\n"
        f"Dataset: [yellow]{dataset_id}[/]\n"
        f"Destination: [cyan]{VARIANTS_DIR}[/]",
        title="Pull Dataset Checkpoint",
        border_style="cyan"
    ))

    with console.status("[bold green]Downloading checkpoint dataset...", spinner="dots"):
        res = subprocess.run(get_kaggle_cmd() + ["datasets", "download", "-d", dataset_id, "-p", VARIANTS_DIR, "--unzip"], capture_output=True, text=True, env=get_kaggle_env(cfg))

    if res.returncode == 0:
        console.print(f"[bold green]✔ Checkpoint dataset downloaded and unzipped successfully![/]")
        bundle_zip = os.path.join(VARIANTS_DIR, "variants_checkpoint.zip")
        if os.path.exists(bundle_zip):
            with zipfile.ZipFile(bundle_zip, "r") as z:
                z.extractall(VARIANTS_DIR)
            try:
                os.remove(bundle_zip)
            except Exception:
                pass
        manifest_path = os.path.join(VARIANTS_DIR, "checkpoint_manifest.json")
        if os.path.exists(manifest_path):
            try:
                with open(manifest_path, "r", encoding="utf-8") as mf:
                    m = json.load(mf)
                if m.get("run_signature"):
                    console.print(
                        f"[cyan]Checkpoint Signature:[/] [bold yellow]{m.get('run_signature')}[/] | "
                        f"Mode: [magenta]{m.get('mode') or (m.get('job_summary') or {}).get('mode', 'source_gen')}[/] | "
                        f"Progress: [green]{m.get('completed_count', '?')}/{m.get('total_tasks', '?')}[/] | "
                        f"Updated: [dim]{m.get('updated_at', '')}[/]"
                    )
            except Exception:
                pass
        bl_sync = sync_pulled_binllm_artifacts()
        if not bl_sync.get("detected"):
            _render_variants_tree(title="[bold green]Variants Restored from Checkpoint Dataset[/]")
        return True
    else:
        err = res.stderr.strip() or res.stdout.strip() or f"Exit {res.returncode}"
        console.print(f"[bold red]✘ Failed to pull dataset:[/] {err}", style="red")
        return False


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
