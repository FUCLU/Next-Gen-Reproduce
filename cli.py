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
import tempfile
import hashlib
import argparse
import importlib
import importlib.metadata
import importlib.util
import threading
import contextlib
import subprocess
from datetime import datetime
from typing import Optional, List, Tuple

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
PENDING_JOB_PATH = os.path.join(RESULTS_DIR, "kaggle_pending_job.json")
LOCAL_API_1A_PENDING_PATH = os.path.join(RESULTS_DIR, "local_api_1a_pending.json")
LOCAL_BINLLM_PENDING_PATH = os.path.join(RESULTS_DIR, "local_binllm_pending.json")
PIPELINE_STATE_PATH = os.path.join(RESULTS_DIR, "pipeline_state.json")


def _load_json_dict(path: str) -> Optional[dict]:
    if not os.path.exists(path):
        return None
    try:
        with open(path, "r", encoding="utf-8") as f:
            data = json.load(f)
        return data if isinstance(data, dict) else None
    except Exception:
        return None


def _save_json_dict(path: str, data: dict):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=2)


def _remove_file_quiet(path: str):
    try:
        if os.path.exists(path):
            os.remove(path)
    except Exception:
        pass


def load_pending_job() -> Optional[dict]:
    """Load pending Kaggle generation job metadata from results/kaggle_pending_job.json."""
    return _load_json_dict(PENDING_JOB_PATH)


def save_pending_job(job: dict):
    """Persist pending Kaggle generation job metadata so user can exit/Ctrl+C and resume later."""
    _save_json_dict(PENDING_JOB_PATH, job)


def clear_pending_job():
    """Remove pending Kaggle job file once fully pulled/completed."""
    _remove_file_quiet(PENDING_JOB_PATH)


def load_local_binllm_pending() -> Optional[dict]:
    """Load interrupted local Phase 1b state from results/local_binllm_pending.json."""
    return _load_json_dict(LOCAL_BINLLM_PENDING_PATH)


def save_local_binllm_pending(data: dict):
    """Persist local Phase 1b targets/options so interrupted runs can resume remaining candidates."""
    _save_json_dict(LOCAL_BINLLM_PENDING_PATH, data)


def clear_local_binllm_pending():
    """Remove local Phase 1b pending file once completed."""
    _remove_file_quiet(LOCAL_BINLLM_PENDING_PATH)


def load_local_api_1a_pending() -> Optional[dict]:
    """Load interrupted Commercial API Phase 1a state from results/local_api_1a_pending.json."""
    return _load_json_dict(LOCAL_API_1A_PENDING_PATH)


def save_local_api_1a_pending(data: dict):
    """Persist Commercial API Phase 1a task parameters so interrupted runs can resume remaining variants."""
    _save_json_dict(LOCAL_API_1A_PENDING_PATH, data)


def clear_local_api_1a_pending():
    """Remove Commercial API Phase 1a pending file once completed."""
    _remove_file_quiet(LOCAL_API_1A_PENDING_PATH)


def load_pipeline_state() -> dict:
    """Load high-level pipeline execution state (active flow & last interrupted stage)."""
    return _load_json_dict(PIPELINE_STATE_PATH) or {}


def update_pipeline_state(stage: str, status: str, flow: Optional[str] = None, note: str = "", extra: Optional[dict] = None):
    """Record current pipeline stage & status to support stage-aware resume."""
    st = load_pipeline_state()
    if flow:
        st["flow"] = flow
    elif "flow" not in st:
        st["flow"] = "manual"
    completed = list(st.get("completed_stages") or [])
    if status == "done" and stage not in completed:
        completed.append(stage)
    elif status in ("in_progress", "interrupted", "awaiting_pull", "partial") and stage in completed:
        completed.remove(stage)
    st["current_stage"] = stage
    st["current_status"] = status
    st["completed_stages"] = completed
    st["note"] = note
    st["updated_at"] = time.strftime("%Y-%m-%dT%H:%M:%S")
    if extra:
        st.update(extra)
    _save_json_dict(PIPELINE_STATE_PATH, st)


def clear_pipeline_state():
    _remove_file_quiet(PIPELINE_STATE_PATH)


def _compute_stage4_code_hash() -> str:
    """Compute combined SHA-256 of Stage 4 evaluator source files to detect code updates."""
    h = hashlib.sha256()
    s4_dir = os.path.join(BASE_DIR, "src", "stage4_evaluator")
    for fname in ("yara_eval.py", "distance.py", "reporter.py", "visualizer.py"):
        fpath = os.path.join(s4_dir, fname)
        if os.path.exists(fpath):
            h.update(fname.encode("utf-8"))
            with open(fpath, "rb") as f:
                h.update(f.read())
    return h.hexdigest()[:16]


def _check_stage4_staleness() -> str:
    """
    Detect if Stage 4 outputs are stale relative to Stage 4 source code or Stage 2/3 inputs.
    Returns a human-readable reason string if re-running Stage 4 is recommended, else "".
    """
    metrics_csv = os.path.join(RESULTS_DIR, "metrics.csv")
    if not os.path.exists(metrics_csv):
        return ""

    out_files = [
        os.path.join(RESULTS_DIR, "FINAL_SUMMARY.md"),
        os.path.join(RESULTS_DIR, "consolidated_evaluation.csv"),
        os.path.join(RESULTS_DIR, "yara_detection.csv"),
        os.path.join(RESULTS_DIR, "distance_matrix.csv"),
    ]
    existing_outs = [p for p in out_files if os.path.exists(p)]
    if not existing_outs:
        return ""
    if len(existing_outs) < len(out_files):
        return "Thiếu một phần file kết quả Stage 4"

    min_out_mtime = min(os.path.getmtime(p) for p in existing_outs)

    for in_name in ("metrics.csv", "syscall_traces.csv", "test_status.csv"):
        ip = os.path.join(RESULTS_DIR, in_name)
        if os.path.exists(ip) and os.path.getmtime(ip) > min_out_mtime + 1.0:
            return f"Dữ liệu đầu vào ({in_name}) mới hơn báo cáo Stage 4"

    s4_dir = os.path.join(BASE_DIR, "src", "stage4_evaluator")
    for fname in ("yara_eval.py", "distance.py", "reporter.py", "visualizer.py"):
        fpath = os.path.join(s4_dir, fname)
        if os.path.exists(fpath) and os.path.getmtime(fpath) > min_out_mtime + 1.0:
            return f"Code Stage 4 ({fname}) đã cập nhật sau lần evaluate cuối"

    st = load_pipeline_state()
    saved_sha = st.get("stage4_code_sha", "")
    if saved_sha and saved_sha != _compute_stage4_code_hash():
        return "Code Stage 4 thay đổi (hash khác với lần evaluate cuối)"

    yara_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "yara_detection.csv"))
    if yara_rows and "byte_strict_detected" not in yara_rows[0]:
        return "yara_detection.csv đang ở định dạng cũ (thiếu dynamic Byte/String YARA)"

    return ""


def _is_pending_run_complete(pending: Optional[dict]) -> bool:
    """Verify whether pulled Phase 1a or Phase 1b artifacts match pending run_signature and completed all tasks."""
    if not pending:
        return False
    exp_sig = pending.get("run_signature", "")
    exp_total = int(pending.get("total_tasks", 0) or 0)
    exp_mode = pending.get("mode", "source_gen")
    for fname in ("checkpoint.json", "checkpoint_manifest.json"):
        p = os.path.join(VARIANTS_DIR, fname)
        if not os.path.exists(p):
            continue
        try:
            with open(p, "r", encoding="utf-8") as f:
                d = json.load(f)
            sig = d.get("run_signature", "")
            if exp_sig and sig and sig != exp_sig:
                continue
            comp_cnt = len(d["completed"]) if isinstance(d.get("completed"), dict) else int(d.get("completed_count", 0) or 0)
            tot = int(d.get("total_tasks", 0) or exp_total)
            if tot > 0 and comp_cnt >= tot:
                return True
        except Exception:
            pass
    if exp_mode == "binary_llm" and exp_total > 0:
        bl_rows = _read_jsonl_rows(os.path.join(RESULTS_DIR, "binary_llm_patches.jsonl"))
        if len(bl_rows) >= exp_total:
            return True
    return False


def _print_resume_hint(pending: Optional[dict] = None):
    """Display clear commands to resume the interrupted pipeline or Kaggle pull flow later."""
    sig = (pending or {}).get("run_signature", "")
    model = (pending or {}).get("model", "")
    mode = (pending or {}).get("mode", "")
    mode_txt = f" | mode=[magenta]{mode}[/]" if mode else ""
    sig_line = f"Phiên đã lưu: [bold yellow]{sig}[/] ([cyan]{model}[/]{mode_txt})\n" if sig else ""
    console.print(Panel(
        f"{sig_line}"
        f"[bold green]Bạn có thể thoát an toàn và tiếp tục đúng giai đoạn đang dừng bằng lệnh:[/]\n"
        f"  • Trong interactive shell (`python cli.py`) : gõ [bold yellow]resume[/] (hoặc [bold yellow]r[/])\n"
        f"  • Từ terminal bên ngoài                  : [bold cyan]python cli.py resume[/] (hoặc [bold cyan]python cli.py --batch resume[/])\n"
        f"  • Hoặc kéo nhanh từ Checkpoint Dataset   : [bold white]python manage_kaggle.py pull_dataset[/]\n"
        f"[dim]Khi chạy 'resume', hệ thống sẽ kiểm tra tiến độ toàn pipeline (1a/1b/1c ➔ 2 ➔ 3 ➔ 4) và checkpoint Kaggle để nối tiếp đúng chỗ bị ngắt.[/]",
        title="[bold yellow]Đã Lưu Trạng Thái Chờ (Resume Available)[/]",
        box=box.ROUNDED,
        border_style="yellow",
    ))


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
            "username": "",
            "key": ""
        },
        "engine": "kaggle_gpu",  # 'kaggle_gpu' or 'commercial_api'
        "model": "qwen2.5-coder:7b",
        "api_provider": "openrouter",  # 'openrouter', 'openai', 'anthropic', 'gemini'
        "api_key": "",
        "prompt_profile": "codegenome",  # 'codegenome' or 'cot_strict'
        "seeds": [42, 100, 202, 303, 404],
        "checkpoint_interval_seconds": 180,
        "checkpoint_every_n": 5,
        "auto_sync_github": True,
        "git_user_name": "",
        "git_user_email": ""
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


def _find_git_bin() -> Optional[str]:
    """Return a working git executable path (preferring Git for Windows over MSYS2)."""
    candidates = []
    for win_path in (
        r"C:\Program Files\Git\cmd\git.exe",
        r"C:\Program Files (x86)\Git\cmd\git.exe",
        r"C:\Program Files\Git\bin\git.exe",
    ):
        if os.path.isfile(win_path):
            candidates.append(win_path)
    which_git = shutil.which("git")
    if which_git and which_git not in candidates:
        candidates.append(which_git)
    for cand in candidates:
        try:
            probe = subprocess.run([cand, "--version"], capture_output=True, text=True, timeout=5)
            if probe.returncode == 0:
                return cand
        except Exception:
            continue
    return None


_GIT_WRITE_LOCK = threading.RLock()
_READONLY_GIT_SUBCOMMANDS = frozenset({
    "status", "diff", "log", "rev-list", "rev-parse",
    "for-each-ref", "symbolic-ref", "ls-remote", "show",
})


def _git_filemode_prefix(repo_dir: Optional[str] = None) -> list:
    target = str(repo_dir or BASE_DIR)
    return ["-c", "core.filemode=false"] if (os.name == "nt" or target.startswith("/mnt/")) else []


def _is_readonly_git_args(args: list) -> bool:
    if not args:
        return False
    if args[0] in _READONLY_GIT_SUBCOMMANDS:
        return True
    if "--get" in args:
        return True
    if len(args) >= 2 and args[:2] == ["remote", "get-url"]:
        return True
    return False


def _is_git_process_running() -> bool:
    """Best-effort check for active git processes before treating .git/index.lock as stale."""
    if os.name == "nt":
        try:
            flags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
            res = subprocess.run(
                ["tasklist", "/FI", "IMAGENAME eq git.exe", "/NH"],
                capture_output=True,
                text=True,
                timeout=3,
                creationflags=flags,
            )
            return "git.exe" in (res.stdout or "").lower()
        except Exception:
            return False

    try:
        for entry in os.scandir("/proc"):
            if not entry.name.isdigit():
                continue
            try:
                with open(os.path.join(entry.path, "comm"), "r", encoding="utf-8", errors="ignore") as f:
                    if f.read().strip() == "git":
                        return True
            except OSError:
                continue
    except OSError:
        pass
    return False


def _cleanup_stale_git_index_lock(
    repo_dir: Optional[str] = None,
    wait_seconds: float = 1.5,
    stale_age_seconds: float = 45.0,
    interactive: bool = True,
) -> bool:
    """
    Wait briefly if .git/index.lock is active; auto-clean stale 0-byte or old locks
    left behind by crashed/killed git processes when no git process is running.
    """
    lock_path = os.path.join(repo_dir or BASE_DIR, ".git", "index.lock")
    if not os.path.exists(lock_path):
        return True

    deadline = time.monotonic() + max(0.0, wait_seconds)
    while time.monotonic() < deadline and os.path.exists(lock_path):
        time.sleep(0.25)
    if not os.path.exists(lock_path):
        return True

    if _is_git_process_running():
        console.print("[bold red]✘ Đang có tiến trình git khác chạy trong hệ thống — hãy đợi nó xong rồi thử lại.[/]")
        return False

    try:
        st = os.stat(lock_path)
        size = int(st.st_size)
        age = max(0.0, time.time() - st.st_mtime)
    except OSError:
        return not os.path.exists(lock_path)

    if size == 0 or age >= stale_age_seconds:
        try:
            os.remove(lock_path)
            console.print(
                f"[yellow]⚠ Phát hiện .git/index.lock bị kẹt từ trước ({size}B, {int(age)}s) — đã tự dọn sạch để tiếp tục.[/]"
            )
            return True
        except OSError as exc:
            console.print(f"[bold red]✘ Không thể xóa .git/index.lock bị kẹt:[/] {exc}")
            return False

    if interactive and sys.stdin.isatty():
        if Confirm.ask(
            f"Phát hiện .git/index.lock ({size}B, tạo cách đây {int(age)}s) nhưng không thấy tiến trình git nào. Xóa để tiếp tục?",
            default=False,
        ):
            try:
                os.remove(lock_path)
                return True
            except OSError as exc:
                console.print(f"[bold red]✘ Không thể xóa .git/index.lock:[/] {exc}")
                return False
    console.print("[bold red]✘ Tồn tại .git/index.lock — vui lòng kiểm tra và xóa thủ công nếu không còn lệnh git nào đang chạy.[/]")
    return False


def _run_git(
    git_bin: str,
    args: list,
    timeout: int = 10,
    non_interactive: bool = False,
    no_optional_locks: Optional[bool] = None,
    cwd: Optional[str] = None,
) -> subprocess.CompletedProcess:
    work_dir = cwd or BASE_DIR
    readonly = _is_readonly_git_args(args) if no_optional_locks is None else bool(no_optional_locks)
    env = None
    if non_interactive or readonly:
        env = os.environ.copy()
        if non_interactive:
            env["GIT_TERMINAL_PROMPT"] = "0"
            env["GCM_INTERACTIVE"] = "never"
        if readonly:
            env["GIT_OPTIONAL_LOCKS"] = "0"
    prefix = (["--no-optional-locks"] if readonly else []) + _git_filemode_prefix(work_dir)
    return subprocess.run(
        [git_bin] + prefix + args,
        cwd=work_dir,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=timeout,
        env=env,
    )


def _get_git_identity_info(cfg: Optional[dict] = None) -> dict:
    """Inspect active repo-local/global Git commit author, remote owner, gh CLI account, and latest commit."""
    if cfg is None:
        cfg = load_config()
    git_bin = _find_git_bin()
    info = {
        "is_git_repo": os.path.isdir(os.path.join(BASE_DIR, ".git")) and bool(git_bin),
        "git_bin": git_bin or "",
        "local_name": "",
        "local_email": "",
        "effective_name": "",
        "effective_email": "",
        "scope": "unset",
        "remote_url": "",
        "remote_owner": "",
        "gh_active_user": "",
        "expected_name": (cfg.get("git_user_name") or "").strip(),
        "expected_email": (cfg.get("git_user_email") or "").strip(),
        "last_hash": "",
        "last_author_name": "",
        "last_author_email": "",
        "last_subject": "",
        "mismatch_reasons": [],
    }
    if not info["is_git_repo"]:
        return info

    def _git_out(args: list) -> str:
        try:
            r = _run_git(git_bin, args, timeout=5)
            return r.stdout.strip() if r.returncode == 0 else ""
        except Exception:
            return ""

    info["local_name"] = _git_out(["config", "--local", "--get", "user.name"])
    info["local_email"] = _git_out(["config", "--local", "--get", "user.email"])
    info["effective_name"] = _git_out(["config", "--get", "user.name"])
    info["effective_email"] = _git_out(["config", "--get", "user.email"])
    if info["local_name"] and info["local_email"]:
        info["scope"] = "local"
    elif info["effective_name"] or info["effective_email"]:
        info["scope"] = "global"

    remote_url = _git_out(["config", "--get", "remote.origin.url"])
    info["remote_url"] = remote_url
    m_own = re.search(r"github\.com[:/]([^/]+)/", remote_url, re.IGNORECASE)
    if m_own:
        info["remote_owner"] = m_own.group(1)

    last_raw = _git_out(["log", "-1", "--format=%h|%an|%ae|%s"])
    if last_raw and "|" in last_raw:
        parts = last_raw.split("|", 3)
        if len(parts) == 4:
            info["last_hash"], info["last_author_name"], info["last_author_email"], info["last_subject"] = parts

    if shutil.which("gh"):
        try:
            gr = subprocess.run(["gh", "auth", "status"], cwd=BASE_DIR, capture_output=True, text=True, timeout=5)
            txt = (gr.stdout or "") + "\n" + (gr.stderr or "")
            # Look for account block where Active account: true
            cur_acc = ""
            for line in txt.splitlines():
                m_acc = re.search(r"Logged in to github\.com account (\S+)", line)
                if m_acc:
                    cur_acc = m_acc.group(1)
                if "Active account: true" in line and cur_acc:
                    info["gh_active_user"] = cur_acc
                    break
        except Exception:
            pass

    reasons = []
    if not info["effective_name"] or not info["effective_email"]:
        reasons.append("Chưa cấu hình user.name / user.email")
    if info["expected_name"] and info["effective_name"] != info["expected_name"]:
        reasons.append(f"user.name hiện tại '{info['effective_name']}' != '{info['expected_name']}' (config)")
    if info["expected_email"] and info["effective_email"] != info["expected_email"]:
        reasons.append(f"user.email hiện tại '{info['effective_email']}' != '{info['expected_email']}' (config)")
    if (
        not info["expected_name"]
        and info["scope"] != "local"
        and info["remote_owner"]
        and info["effective_name"]
        and info["effective_name"].lower() != info["remote_owner"].lower()
    ):
        reasons.append(f"Đang dùng global '{info['effective_name']}' khác owner remote '{info['remote_owner']}'")
    if (
        info["gh_active_user"]
        and info["remote_owner"]
        and info["gh_active_user"].lower() != info["remote_owner"].lower()
    ):
        reasons.append(f"gh CLI đang active '{info['gh_active_user']}' khác owner remote '{info['remote_owner']}'")

    info["mismatch_reasons"] = reasons
    return info


def _set_repo_git_identity(name: str, email: str, save_to_cfg: bool = True):
    """Apply repo-local git user.name and user.email and optionally persist to config.json."""
    git_bin = _find_git_bin() or "git"
    name = (name or "").strip()
    email = (email or "").strip()
    if name:
        subprocess.run([git_bin, "config", "--local", "user.name", name], cwd=BASE_DIR, check=True)
    if email:
        subprocess.run([git_bin, "config", "--local", "user.email", email], cwd=BASE_DIR, check=True)
    if save_to_cfg:
        cfg = load_config()
        if name:
            cfg["git_user_name"] = name
        if email:
            cfg["git_user_email"] = email
        save_config(cfg)


def _verify_or_choose_git_identity(cfg: dict, interactive: bool = True) -> bool:
    """
    Verify commit identity before staging/committing. If mismatched or unset,
    present options to update repo-local identity, keep current, or cancel.
    """
    info = _get_git_identity_info(cfg)
    if not info["is_git_repo"]:
        return True

    cur_id = f"{info['effective_name'] or '(unset)'} <{info['effective_email'] or '(unset)'}> ({info['scope']})"
    gh_note = f" | gh={info['gh_active_user']}" if info["gh_active_user"] else ""

    if not info["mismatch_reasons"]:
        console.print(f"[dim]Danh tính commit:[/] [bold green]{cur_id}[/]{gh_note}")
        return True

    # Mismatch detected: show comparison & let user choose
    tbl = Table(box=box.ROUNDED, title="[bold yellow]⚠ Phát Hiện Lệch Danh Tính Git Commit[/]")
    tbl.add_column("Mục", style="cyan", width=22)
    tbl.add_column("Hiện tại (đang áp dụng)", style="yellow")
    tbl.add_column("Mong đợi / Remote", style="green")
    tbl.add_row("Author (user.name)", f"{info['effective_name'] or '(trống)'} ({info['scope']})", info["expected_name"] or info["remote_owner"] or "-")
    tbl.add_row("Email (user.email)", info["effective_email"] or "(trống)", info["expected_email"] or "(chưa đặt)")
    tbl.add_row("GitHub Remote / gh", info["gh_active_user"] or "-", info["remote_owner"] or "-")
    tbl.add_row("Lý do cảnh báo", "[red]" + "; ".join(info["mismatch_reasons"]) + "[/]", "Nên khóa --local cho repo")
    console.print(tbl)

    if not interactive:
        return True

    sug_name = info["expected_name"] or info["remote_owner"] or info["effective_name"]
    sug_email = info["expected_email"] or info["effective_email"]

    opt_lines = []
    if info["expected_name"] and info["expected_email"]:
        opt_lines.append(f"  [bold yellow]1[/] : Đổi & khóa [green]--local[/] theo config ([bold green]{info['expected_name']} <{info['expected_email']}>[/])")
    else:
        opt_lines.append(f"  [bold yellow]1[/] : Nhập & khóa danh tính [green]--local[/] riêng cho repo (gợi ý: [cyan]{sug_name}[/])")
    opt_lines.append("  [bold yellow]2[/] : Nhập danh tính mới tùy chọn (user.name & user.email)")
    opt_lines.append(f"  [bold yellow]3[/] : Giữ nguyên danh tính hiện tại ([dim]{cur_id}[/]) để commit")
    if info["gh_active_user"] and info["remote_owner"] and info["gh_active_user"].lower() != info["remote_owner"].lower():
        opt_lines.append(f"  [bold yellow]4[/] : Chuyển tài khoản `gh auth switch --user {info['remote_owner']}`")
    opt_lines.append("  [bold yellow]0[/] : Hủy commit/push lần này")
    console.print("\n".join(opt_lines))

    valid_choices = ["0", "1", "2", "3"] + (["4"] if (info["gh_active_user"] and info["remote_owner"] and info["gh_active_user"].lower() != info["remote_owner"].lower()) else [])
    choice = Prompt.ask("Chọn cách xử lý danh tính", choices=valid_choices, default="1").strip()

    if choice == "0":
        console.print("[yellow]Đã hủy commit/push theo yêu cầu.[/]")
        return False
    elif choice == "1" and info["expected_name"] and info["expected_email"]:
        _set_repo_git_identity(info["expected_name"], info["expected_email"], save_to_cfg=False)
        console.print(f"[bold green]✔ Đã khóa danh tính --local:[/] [cyan]{info['expected_name']} <{info['expected_email']}>[/]")
        return True
    elif choice in ("1", "2"):
        new_name = Prompt.ask("Nhập Git user.name cho repo này", default=sug_name or "FUCLU").strip()
        new_email = Prompt.ask("Nhập Git user.email cho repo này", default=sug_email).strip()
        if not new_name or not new_email:
            console.print("[bold red]✘ Tên hoặc email trống — đã hủy commit.[/]")
            return False
        _set_repo_git_identity(new_name, new_email, save_to_cfg=True)
        console.print(f"[bold green]✔ Đã lưu & khóa danh tính --local:[/] [cyan]{new_name} <{new_email}>[/]")
        return True
    elif choice == "4":
        sw = subprocess.run(["gh", "auth", "switch", "--user", info["remote_owner"]], cwd=BASE_DIR, capture_output=True, text=True)
        if sw.returncode == 0:
            console.print(f"[bold green]✔ Đã chuyển `gh` sang tài khoản {info['remote_owner']}![/]")
        else:
            console.print(f"[bold red]✘ Không thể switch gh:[/] {sw.stderr.strip() or sw.stdout.strip()}")
        return _verify_or_choose_git_identity(load_config(), interactive=True)

    return True


def _print_git_sync_legend(context: str = "push_check") -> None:
    """Print concise Vietnamese Git guidance explaining fetch/rebase/merge/stash/abort/reset."""
    if context == "push_check":
        console.print(Panel(
            "[dim]• [bold white]Fetch[/]         : Tải thông tin mới về xem trước, KHÔNG sửa file trên máy.\n"
            "• [bold white]Pull --rebase[/] : [green](Khuyên dùng)[/] Kéo code mới làm nền rồi xếp code bạn lên trên.\n"
            "• [bold white]Pull / Merge[/]  : Kéo code mới và tạo thêm 1 commit gộp 2 bên lại.\n"
            "• [bold white]Vẫn Push[/]      : Chỉ chạy nếu remote chưa đi trước (nếu trễ sẽ bị từ chối).\n\n"
            "[bold white]Thuật ngữ cứu hộ khi lỗi / conflict:[/]\n"
            "  - [cyan]--abort[/]          : Hủy pull/rebase đang dở, giữ nguyên code trên máy.\n"
            "  - [cyan]git reset[/] (mềm)  : Rút khỏi hàng chờ commit, KHÔNG mất code vừa sửa.\n"
            "  - [red]git reset --hard[/] : [bold red]XÓA SẠCH[/] sửa đổi trên máy để ép giống y hệt GitHub.[/]",
            title="[dim cyan]Chú Giải Nhanh Git Trước Khi Push[/]",
            box=box.ROUNDED,
            border_style="dim cyan",
        ))
    elif context == "remote_update":
        console.print(Panel(
            "[dim]• [bold white]Fetch[/]         : Xem trước commit/file đổi trên GitHub, KHÔNG đụng file máy.\n"
            "• [bold white]Pull --rebase[/] : Đưa code GitHub về làm gốc rồi xếp commit bạn lên trên (thẳng đẹp).\n"
            "• [bold white]Merge / Pull[/]  : Giữ 2 nhánh song song và tạo thêm 1 commit gộp lại.\n\n"
            "[bold white]An toàn dữ liệu & cứu hộ:[/]\n"
            "  - [cyan]git stash[/]        : Cất tạm file đang sửa sang ngăn riêng rồi tự trả lại.\n"
            "  - [cyan]--abort[/]          : Quay xe an toàn khi gặp conflict (không mất code).\n"
            "  - [cyan]git reset[/] (mềm)  : Bỏ khỏi hàng chờ commit, giữ nguyên code đã sửa.\n"
            "  - [red]git reset --hard[/] : [bold red]XÓA SẠCH[/] mọi sửa đổi cục bộ để ép quay về 1 commit cũ.[/]",
            title="[dim cyan]Chú Giải Nhanh Đồng Bộ Code Mới[/]",
            box=box.ROUNDED,
            border_style="dim cyan",
        ))


def _pre_push_remote_check(interactive: bool = True) -> bool:
    """Display local pending changes and check remote commits/branches before pushing.

    Returns True to proceed with commit/push, False to cancel.
    """
    with console.status("[dim]Đang kiểm tra thay đổi cục bộ & trạng thái remote trước khi push...[/]", spinner="dots"):
        st = inspect_remote_status(timeout=10)

    if not st["is_git_repo"] or not st["remote_url"]:
        return True

    remote_label = st["upstream"] or f"{st['remote_name']}/{st['branch']}"
    lines = [f"[bold cyan]Nhánh hiện tại:[/] {st['branch']} ➔ [green]{remote_label}[/]"]
    if st["dirty_files"]:
        lines.append(f"[yellow]• File chưa commit trên máy ({st['dirty_count']}):[/]")
        for f_line in st["dirty_files"][:8]:
            lines.append(f"    [dim]{f_line}[/]")
        if st["dirty_count"] > 8:
            lines.append(f"    [dim]... và {st['dirty_count'] - 8} file khác[/]")
    if st["unpushed_commits"]:
        lines.append(f"[magenta]• Commit trên máy chưa push ({st['ahead']}):[/]")
        for c_line in st["unpushed_commits"][:5]:
            lines.append(f"    ↑ {c_line}")
        if st["ahead"] > 5:
            lines.append(f"    [dim]... và {st['ahead'] - 5} commit khác[/]")

    if st["remote_reachable"]:
        if st["has_update"]:
            lines.append(f"[red]• Remote ({remote_label}): ⚠ CÓ CODE MỚI chưa kéo về (remote={st['remote_sha'][:7] or '-'}).[/]")
        else:
            lines.append(f"[green]• Remote ({remote_label}): ✔ Không có commit mới.[/]")
        if st["new_remote_branches"]:
            lines.append(f"[yellow]• Nhánh mới trên remote chưa có trên máy:[/] {', '.join(st['new_remote_branches'][:8])}")
        else:
            lines.append("[dim]• Nhánh mới trên remote: Không có.[/]")
    else:
        lines.append(f"[dim]• Remote: ⚠ Không kiểm tra được ({st['error'] or 'offline/timeout'}).[/]")

    border = "yellow" if (st["has_update"] or st["new_remote_branches"]) else "cyan"
    console.print(Panel("\n".join(lines), title="[bold cyan]Kiểm Tra Trước Khi Push Lên Remote[/]", border_style=border, box=box.ROUNDED))

    if not interactive:
        return True

    git_bin = st["git_bin"]
    while st["has_update"] or st["new_remote_branches"]:
        _print_git_sync_legend("push_check")
        console.print("\n[bold yellow]Phát hiện cập nhật/nhánh mới trên remote — chọn hướng xử lý trước khi push:[/]")
        console.print("  [bold yellow]1[/] : [bold white]Fetch[/]         ([dim]git fetch --prune — chỉ xem trước commit/nhánh mới[/])")
        console.print("  [bold yellow]2[/] : [bold white]Pull --rebase[/] ([dim]kéo code mới về, xếp thay đổi của bạn lên trên rồi Push[/])")
        console.print("  [bold yellow]3[/] : [bold white]Pull / Merge[/]  ([dim]git pull --no-rebase — gộp bằng 1 commit merge rồi Push[/])")
        console.print("  [bold yellow]4[/] : [bold white]Vẫn Push[/]      ([dim]chỉ thành công nếu remote không có commit mới hơn bạn[/])")
        console.print("  [bold yellow]0[/] : [bold white]Hủy[/]           ([dim]không commit/push — toàn bộ code đang sửa trên máy giữ nguyên[/])")
        pick = Prompt.ask("Chọn hướng xử lý", choices=["0", "1", "2", "3", "4"], default="2" if st["has_update"] else "1").strip()
        if pick == "0":
            console.print("[yellow]Đã hủy push.[/]")
            return False
        if pick == "1":
            _execute_remote_sync_action(git_bin, st, "fetch")
            st = inspect_remote_status(timeout=10)
            continue
        if pick == "2":
            return _execute_remote_sync_action(git_bin, st, "rebase")
        if pick == "3":
            return _execute_remote_sync_action(git_bin, st, "pull")
        if pick == "4":
            return True
    return True


def _sync_github_repo(reason: str = "pipeline sync", force: bool = False) -> bool:
    """
    Verify commit identity, optionally check remote updates/branches, then safely stage,
    commit, and push local changes (plus any unpushed local commits) to GitHub remote.
    """
    cfg = load_config()
    if not force and not cfg.get("auto_sync_github", True):
        console.print("[dim]Auto-sync GitHub đang tắt trong config.json (bỏ qua).[/]")
        return True

    git_bin = _find_git_bin()
    if not git_bin or not os.path.isdir(os.path.join(BASE_DIR, ".git")):
        return False

    try:
        git_st = _run_git(git_bin, ["status", "--porcelain", "-uall"], timeout=10)
        has_dirty = bool(git_st.stdout.strip())

        unpushed = 0
        try:
            rev_res = _run_git(git_bin, ["rev-list", "--count", "@{u}..HEAD"], timeout=5)
            if rev_res.returncode == 0 and rev_res.stdout.strip().isdigit():
                unpushed = int(rev_res.stdout.strip())
        except Exception:
            pass

        if not has_dirty and unpushed == 0:
            id_info = _get_git_identity_info(cfg)
            id_lbl = f" ({id_info['effective_name']} <{id_info['effective_email']}> ({id_info['scope']}))" if id_info["effective_name"] else ""
            console.print(f"[bold green]✔ Trên máy không có thay đổi/commit nào chưa push![/][dim]{id_lbl}[/]")
            if force:
                check_remote_updates(interactive=True, show_uptodate=True, timeout=10, allow_manual_fetch_fallback=True)
            return True

        if force:
            if not _pre_push_remote_check(interactive=True):
                return False
            git_st = _run_git(git_bin, ["status", "--porcelain", "-uall"], timeout=10)
            has_dirty = bool(git_st.stdout.strip())
            rev_res = _run_git(git_bin, ["rev-list", "--count", "@{u}..HEAD"], timeout=5)
            unpushed = int(rev_res.stdout.strip()) if rev_res.returncode == 0 and rev_res.stdout.strip().isdigit() else 0
            if not has_dirty and unpushed == 0:
                console.print("[bold green]✔ Mã nguồn đã đồng bộ với GitHub![/]")
                return True

        if has_dirty:
            if not _verify_or_choose_git_identity(cfg, interactive=True):
                return False

        commit_msg = f"Auto-sync: {reason}"
        if has_dirty and force:
            commit_msg = Prompt.ask("Commit message (gõ '0' để hủy commit — vẫn giữ nguyên code vừa sửa)", default=reason).strip() or reason
            if commit_msg.lower() in ("0", "back", "b", "cancel", "huy"):
                console.print("[yellow]Đã hủy commit/push (giống git reset mềm — chỉ rút khỏi hàng chờ, code trên đĩa còn nguyên).[/]")
                return False

        msg_action = "Đang commit & đồng bộ thay đổi lên GitHub..." if has_dirty else f"Phát hiện {unpushed} commit chưa đẩy, đang push lên GitHub..."
        with _GIT_WRITE_LOCK:
            if has_dirty and not _cleanup_stale_git_index_lock(BASE_DIR, interactive=force):
                return False
            with console.status(f"[bold green]{msg_action}", spinner="dots"):
                if has_dirty:
                    p_add = _run_git(git_bin, ["add", "."], timeout=60, no_optional_locks=False)
                    if p_add.returncode != 0:
                        err_add = (p_add.stderr or p_add.stdout).strip()
                        console.print(f"[bold red]✘ git add thất bại:[/] {err_add}")
                        return False
                    p_commit = _run_git(git_bin, ["commit", "-m", commit_msg], timeout=60, no_optional_locks=False)
                    if p_commit.returncode != 0:
                        out_commit = f"{p_commit.stdout}\n{p_commit.stderr}".strip()
                        if "nothing to commit" not in out_commit.lower():
                            console.print(f"[bold red]✘ git commit thất bại:[/] {out_commit}")
                            return False
                p_push = _run_git(git_bin, ["push"], timeout=60, no_optional_locks=False)

        if p_push.returncode == 0:
            id_after = _get_git_identity_info(load_config())
            author_txt = f" bởi [cyan]{id_after['effective_name']} <{id_after['effective_email']}>[/]" if id_after["effective_name"] else ""
            console.print(f"[bold green]✔ Đã đồng bộ mã nguồn mới nhất lên GitHub[/]{author_txt}!")
            return True
        err_txt = p_push.stderr.strip() or p_push.stdout.strip()
        console.print(
            f"[yellow]⚠ Lưu ý git push:[/] {err_txt}\n"
            f"[dim]Gợi ý: Nếu báo 'non-fast-forward' / 'rejected', nghĩa là GitHub vừa có commit mới hơn máy bạn. Hãy chạy lại '11' (sync) và chọn '2 (Pull --rebase)' để xếp commit của bạn lên trên trước khi push.[/]"
        )
        return False
    except Exception as e:
        console.print(f"[dim yellow]Kiểm tra Git: {e}[/]")
        return False


def cmd_sync():
    """Manually synchronize local repository changes with GitHub remote."""
    render_header()
    console.print(Rule("[bold cyan]Đồng Bộ Mã Nguồn Lên GitHub (Git Sync)[/]", align="left", style="cyan"))
    _sync_github_repo(reason="manual sync from CLI", force=True)


def _summarize_results_dir() -> Tuple[List[str], List[str], int, int]:
    """Return (root_files, snapshot_dirs, root_bytes, total_bytes) inside RESULTS_DIR."""
    if not os.path.isdir(RESULTS_DIR):
        return [], [], 0, 0
    root_files: List[str] = []
    snapshot_dirs: List[str] = []
    root_bytes = 0
    total_bytes = 0
    for entry in sorted(os.listdir(RESULTS_DIR)):
        if entry == ".gitkeep":
            continue
        p = os.path.join(RESULTS_DIR, entry)
        if os.path.isfile(p):
            sz = os.path.getsize(p)
            root_files.append(entry)
            root_bytes += sz
            total_bytes += sz
        elif os.path.isdir(p):
            snapshot_dirs.append(entry)
            for dp, _, fs in os.walk(p):
                for fn in fs:
                    try:
                        total_bytes += os.path.getsize(os.path.join(dp, fn))
                    except OSError:
                        pass
    return root_files, snapshot_dirs, root_bytes, total_bytes


def _copy_results_payload(dest_results_dir: str, include_snapshots: bool = True) -> int:
    """Populate a worktree's results/ directory cleanly from local RESULTS_DIR."""
    if os.path.exists(dest_results_dir):
        shutil.rmtree(dest_results_dir)
    os.makedirs(dest_results_dir, exist_ok=True)
    gitkeep_src = os.path.join(RESULTS_DIR, ".gitkeep")
    gitkeep_dst = os.path.join(dest_results_dir, ".gitkeep")
    if os.path.isfile(gitkeep_src):
        shutil.copy2(gitkeep_src, gitkeep_dst)
    else:
        open(gitkeep_dst, "w", encoding="utf-8").close()

    copied = 0
    if not os.path.isdir(RESULTS_DIR):
        return 0
    for entry in sorted(os.listdir(RESULTS_DIR)):
        if entry == ".gitkeep":
            continue
        src_p = os.path.join(RESULTS_DIR, entry)
        dst_p = os.path.join(dest_results_dir, entry)
        if os.path.isfile(src_p):
            shutil.copy2(src_p, dst_p)
            copied += 1
        elif include_snapshots and os.path.isdir(src_p):
            shutil.copytree(
                src_p,
                dst_p,
                ignore=shutil.ignore_patterns(".git", "__pycache__"),
                dirs_exist_ok=True,
            )
            for _, _, fs in os.walk(dst_p):
                copied += len(fs)
    return copied


def _validate_results_branch_name(git_bin: str, branch: str, cur_branch: str) -> Optional[str]:
    """Validate target results branch name and guard against pushing results/ to main/master."""
    b = (branch or "").strip()
    if not b:
        return "Tên nhánh không được để trống."
    if b in ("main", "master") or (cur_branch and b == cur_branch):
        return f"Không dùng nhánh '{b}' (nhánh code chính). Hãy đặt nhánh riêng như 'results'."
    chk = _run_git(git_bin, ["check-ref-format", f"refs/heads/{b}"], timeout=5)
    if chk.returncode != 0:
        return f"Tên nhánh '{b}' không hợp lệ theo quy tắc Git."
    return None


def _push_results_to_branch(
    branch: str = "results",
    include_snapshots: bool = True,
    commit_msg: Optional[str] = None,
    interactive: bool = True,
) -> bool:
    """Publish local results/ to a dedicated Git branch via an isolated worktree without modifying main."""
    git_bin = _find_git_bin()
    if not git_bin or not os.path.isdir(os.path.join(BASE_DIR, ".git")):
        console.print("[bold red]✘ Không tìm thấy Git repository hợp lệ.[/]")
        return False

    cur_br_res = _run_git(git_bin, ["symbolic-ref", "--short", "HEAD"], timeout=5)
    cur_branch = cur_br_res.stdout.strip() if cur_br_res.returncode == 0 else ""
    err_br = _validate_results_branch_name(git_bin, branch, cur_branch)
    if err_br:
        console.print(f"[bold red]✘ {err_br}[/]")
        return False

    root_files, snapshot_dirs, root_bytes, total_bytes = _summarize_results_dir()
    if not root_files and not snapshot_dirs:
        console.print("[yellow]⚠ Thư mục results/ đang trống — hãy chạy pipeline (hoặc evaluate) trước.[/]")
        return False

    cfg = load_config()
    if not _verify_or_choose_git_identity(cfg, interactive=interactive):
        return False

    default_msg = commit_msg or f"Publish results ({datetime.now().strftime('%Y-%m-%d %H:%M')})"
    if interactive and not commit_msg:
        default_msg = Prompt.ask("Commit message cho nhánh kết quả", default=default_msg).strip() or default_msg
        if default_msg.lower() in ("0", "back", "b", "cancel", "huy"):
            console.print("[yellow]Đã hủy đẩy kết quả.[/]")
            return False

    wt_dir = tempfile.mkdtemp(prefix="nextgen_results_wt_")
    try:
        with _GIT_WRITE_LOCK:
            if not _cleanup_stale_git_index_lock(BASE_DIR, interactive=interactive):
                return False

            with console.status(f"[bold cyan]Đang kiểm tra nhánh remote '{branch}' & chuẩn bị worktree...", spinner="dots"):
                _run_git(git_bin, ["fetch", "origin", branch], timeout=30, non_interactive=True, no_optional_locks=False)
                has_remote = _run_git(git_bin, ["show-ref", "--verify", f"refs/remotes/origin/{branch}"], timeout=5).returncode == 0
                has_local = _run_git(git_bin, ["show-ref", "--verify", f"refs/heads/{branch}"], timeout=5).returncode == 0
                base_ref = f"origin/{branch}" if has_remote else (branch if has_local else "HEAD")

                wt_add = _run_git(git_bin, ["worktree", "add", "--detach", wt_dir, base_ref], timeout=45, no_optional_locks=False)
                if wt_add.returncode != 0:
                    console.print(f"[bold red]✘ Không thể tạo worktree tạm:[/] {(wt_add.stderr or wt_add.stdout).strip()}")
                    return False

                copied = _copy_results_payload(os.path.join(wt_dir, "results"), include_snapshots=include_snapshots)
                if copied == 0:
                    console.print("[yellow]⚠ Không có file kết quả nào được chọn để đẩy.[/]")
                    return False

                p_add = _run_git(git_bin, ["add", "-A", "-f", "results"], timeout=60, no_optional_locks=False, cwd=wt_dir)
                if p_add.returncode != 0:
                    console.print(f"[bold red]✘ git add results/ thất bại:[/] {(p_add.stderr or p_add.stdout).strip()}")
                    return False

                st_res = _run_git(git_bin, ["status", "--porcelain", "--", "results"], timeout=15, cwd=wt_dir)
                has_changes = bool(st_res.stdout.strip())
                if has_changes:
                    p_commit = _run_git(git_bin, ["commit", "-m", default_msg], timeout=60, no_optional_locks=False, cwd=wt_dir)
                    if p_commit.returncode != 0:
                        console.print(f"[bold red]✘ git commit thất bại:[/] {(p_commit.stderr or p_commit.stdout).strip()}")
                        return False
                elif has_remote:
                    console.print(f"[bold green]✔ Nhánh '{branch}' trên GitHub đã khớp đúng bộ kết quả hiện tại (không có thay đổi mới).[/]")
                    return True

                p_push = _run_git(git_bin, ["push", "origin", f"HEAD:refs/heads/{branch}"], timeout=120, no_optional_locks=False, cwd=wt_dir)
                if p_push.returncode != 0:
                    console.print(f"[bold red]✘ git push lên nhánh '{branch}' thất bại:[/] {(p_push.stderr or p_push.stdout).strip()}")
                    return False

                sha_res = _run_git(git_bin, ["rev-parse", "HEAD"], timeout=5, cwd=wt_dir)
                if sha_res.returncode == 0 and sha_res.stdout.strip():
                    _run_git(git_bin, ["branch", "-f", branch, sha_res.stdout.strip()], timeout=5, no_optional_locks=False)

        sel_mb = (total_bytes if include_snapshots else root_bytes) / 1048576.0
        console.print(Panel(
            f"[bold green]✔ Đã đẩy {copied} file ({sel_mb:.2f} MB) trong results/ lên nhánh [cyan]origin/{branch}[/]![/]\n"
            f"[dim]Nhánh hiện tại của bạn ([white]{cur_branch or 'HEAD'}[/]) và thư mục results/ trên máy được giữ nguyên.\n\n"
            f"[bold white]Hướng dẫn cho bạn của bạn (chạy 1 trong 2 cách để xem report):[/]\n"
            f"  • Trong CLI này: gõ [bold cyan]12[/] (hoặc [bold cyan]sync-results[/]) ➔ chọn [bold yellow]2[/] (Kéo results/ về) ➔ gõ [bold cyan]10[/] ([bold cyan]report[/])\n"
            f"  • Hoặc Git tay   : [cyan]git fetch origin {branch} && git restore --source=origin/{branch} --worktree -- results/[/]",
            title=f"[bold green]Publish Results ➔ origin/{branch}[/]",
            box=box.ROUNDED,
            border_style="green",
        ))
        return True
    finally:
        try:
            _run_git(git_bin, ["worktree", "remove", "--force", wt_dir], timeout=20, no_optional_locks=False)
        except Exception:
            pass
        shutil.rmtree(wt_dir, ignore_errors=True)
        try:
            _run_git(git_bin, ["worktree", "prune"], timeout=10, no_optional_locks=False)
        except Exception:
            pass


def _pull_results_from_branch(branch: str = "results", interactive: bool = True) -> bool:
    """Fetch results/ from a dedicated remote branch into local workspace without switching off main."""
    git_bin = _find_git_bin()
    if not git_bin or not os.path.isdir(os.path.join(BASE_DIR, ".git")):
        console.print("[bold red]✘ Không tìm thấy Git repository hợp lệ.[/]")
        return False

    b = (branch or "").strip()
    if not b:
        console.print("[bold red]✘ Tên nhánh không được để trống.[/]")
        return False

    with _GIT_WRITE_LOCK:
        if not _cleanup_stale_git_index_lock(BASE_DIR, interactive=interactive):
            return False

        with console.status(f"[bold cyan]Đang tải results/ từ origin/{b}...", spinner="dots"):
            f_res = _run_git(git_bin, ["fetch", "origin", b], timeout=60, no_optional_locks=False)
        if f_res.returncode != 0:
            console.print(f"[bold red]✘ Không fetch được nhánh 'origin/{b}':[/] {(f_res.stderr or f_res.stdout).strip()}")
            return False

        chk_tree = _run_git(git_bin, ["rev-parse", "--verify", f"origin/{b}:results"], timeout=5)
        if chk_tree.returncode != 0:
            console.print(f"[bold red]✘ Nhánh 'origin/{b}' không chứa thư mục results/.[/]")
            return False

        root_files, snapshot_dirs, _, _ = _summarize_results_dir()
        if (root_files or snapshot_dirs) and interactive:
            if not Confirm.ask(
                f"Thư mục results/ trên máy đang có {len(root_files)} file & {len(snapshot_dirs)} snapshot. Ghi đè bằng bản từ origin/{b}?",
                default=True,
            ):
                console.print("[yellow]Đã hủy kéo kết quả.[/]")
                return False

        with console.status(f"[bold green]Đang giải nén results/ từ origin/{b} vào máy...", spinner="dots"):
            res_restore = _run_git(
                git_bin,
                ["restore", f"--source=origin/{b}", "--worktree", "--", "results"],
                timeout=60,
                no_optional_locks=False,
            )
            if res_restore.returncode != 0:
                res_chk = _run_git(git_bin, ["checkout", f"origin/{b}", "--", "results"], timeout=60, no_optional_locks=False)
                if res_chk.returncode != 0:
                    console.print(f"[bold red]✘ Không thể lấy results/ từ origin/{b}:[/] {(res_chk.stderr or res_chk.stdout).strip()}")
                    return False
                _run_git(git_bin, ["reset", "--", "results"], timeout=15, no_optional_locks=False)

    r_files, s_dirs, _, total_b = _summarize_results_dir()
    console.print(Panel(
        f"[bold green]✔ Đã lấy xong kết quả từ [cyan]origin/{b}[/] về [white]results/[/] ({len(r_files)} file gốc, {len(s_dirs)} snapshot, {total_b / 1048576.0:.2f} MB)![/]\n"
        f"[dim]Nhánh code hiện tại vẫn sạch (không bị stage/dirty). Gõ [bold cyan]10[/] (hoặc [bold cyan]report[/]) để xem báo cáo ngay.[/]",
        title=f"[bold green]Pull Results ◄ origin/{b}[/]",
        box=box.ROUNDED,
        border_style="green",
    ))
    return True


def cmd_sync_results(
    action: Optional[str] = None,
    branch: Optional[str] = None,
    include_snapshots: Optional[bool] = None,
    interactive: bool = True,
):
    """Push or pull results/ via a dedicated GitHub branch without touching main."""
    render_header()
    console.print(Rule("[bold cyan]Đẩy / Kéo Kết Quả (results/) Qua Nhánh Riêng[/]", align="left", style="cyan"))

    root_files, snapshot_dirs, root_bytes, total_bytes = _summarize_results_dir()
    console.print(
        f"[dim]Hiện trạng results/ trên máy: [white]{len(root_files)}[/] file gốc ({root_bytes / 1048576.0:.2f} MB)"
        f" | [white]{len(snapshot_dirs)}[/] snapshot (tổng {total_bytes / 1048576.0:.2f} MB)[/]"
    )

    act = (action or "").strip().lower()
    if act not in ("push", "pull"):
        if not interactive:
            act = "push"
        else:
            console.print("  [bold yellow]1[/] : [bold white]Đẩy results/ lên nhánh riêng[/] ([dim]tạo/cập nhật nhánh khác main, giữ nguyên workspace hiện tại[/])")
            console.print("  [bold yellow]2[/] : [bold white]Kéo results/ từ nhánh riêng về máy[/] ([dim]cho bạn của bạn lấy kết quả về chạy lệnh 'report'[/])")
            console.print("  [bold yellow]0[/] : [bold white]Quay lại[/]")
            pick = Prompt.ask("Chọn thao tác", choices=["0", "1", "2"], default="1").strip()
            if pick == "0":
                return
            act = "push" if pick == "1" else "pull"

    target_branch = (branch or "").strip()
    if not target_branch:
        target_branch = Prompt.ask("Tên nhánh lưu kết quả", default="results").strip() if interactive else "results"

    if act == "pull":
        _pull_results_from_branch(branch=target_branch, interactive=interactive)
        return

    inc_snap = include_snapshots
    if inc_snap is None:
        if interactive and snapshot_dirs:
            console.print(f"  [bold yellow]1[/] : Toàn bộ [cyan]results/[/] gồm cả {len(snapshot_dirs)} Archive Snapshot ({total_bytes / 1048576.0:.2f} MB) [green](Khuyên dùng — xem được cả snapshot & code .c)[/]")
            console.print(f"  [bold yellow]2[/] : Chỉ các file report chính ở gốc [cyan]results/[/] ({root_bytes / 1048576.0:.2f} MB, bỏ qua snapshot)")
            scope_pick = Prompt.ask("Chọn phạm vi đẩy", choices=["1", "2"], default="1").strip()
            inc_snap = (scope_pick == "1")
        else:
            inc_snap = True

    _push_results_to_branch(branch=target_branch, include_snapshots=bool(inc_snap), interactive=interactive)


def _refresh_ahead_behind(git_bin: str, status: dict) -> None:
    """Refresh ahead/behind/dirty counts and incoming commit list relative to upstream."""
    def _out(args: list) -> str:
        try:
            r = _run_git(git_bin, args, timeout=10)
            return r.stdout.strip() if r.returncode == 0 else ""
        except Exception:
            return ""

    status["head_sha"] = _out(["rev-parse", "HEAD"])
    tracking_ref = status.get("upstream") or (
        f"{status['remote_name']}/{status['branch']}"
        if status.get("remote_name") and status.get("branch")
        else ""
    )
    status["tracking_sha"] = _out(["rev-parse", tracking_ref]) if tracking_ref else ""

    porcelain = _out(["status", "--porcelain", "-uall"])
    dirty_files = [ln.strip() for ln in porcelain.splitlines() if ln.strip()] if porcelain else []
    status["dirty_files"] = dirty_files
    status["dirty_count"] = len(dirty_files)

    ahead, behind = 0, 0
    if tracking_ref and status["tracking_sha"]:
        lr = _out(["rev-list", "--left-right", "--count", f"HEAD...{tracking_ref}"])
        if lr and "\t" in lr:
            parts = lr.split("\t", 1)
            if parts[0].isdigit() and parts[1].isdigit():
                ahead, behind = int(parts[0]), int(parts[1])
    status["ahead"] = ahead
    status["behind"] = behind

    unpushed = []
    if ahead > 0 and tracking_ref:
        up_raw = _out(["log", "--format=%h · %s (%ar)", f"{tracking_ref}..HEAD", "-n", "10"])
        if up_raw:
            unpushed = [ln.strip() for ln in up_raw.splitlines() if ln.strip()]
    status["unpushed_commits"] = unpushed

    incoming = []
    if behind > 0 and tracking_ref:
        log_raw = _out(["log", "--format=%h · %an (%ar) · %s", f"HEAD..{tracking_ref}", "-n", "10"])
        if log_raw:
            incoming = [ln.strip() for ln in log_raw.splitlines() if ln.strip()]
    status["incoming_commits"] = incoming

    remote_branches = status.get("remote_branches") or {}
    if remote_branches:
        local_heads = set(_out(["for-each-ref", "--format=%(refname:short)", "refs/heads"]).splitlines())
        rem_prefix = f"{status.get('remote_name') or 'origin'}/"
        remote_tracked = {
            ref[len(rem_prefix):]
            for ref in _out(["for-each-ref", "--format=%(refname:short)", f"refs/remotes/{status.get('remote_name') or 'origin'}"]).splitlines()
            if ref.startswith(rem_prefix) and not ref.endswith("/HEAD")
        }
        known_branches = local_heads | remote_tracked
        status["new_remote_branches"] = sorted(b for b in remote_branches if b not in known_branches)
    else:
        status["new_remote_branches"] = []

    remote_sha = status.get("remote_sha", "")
    has_unfetched = bool(remote_sha and remote_sha != status["head_sha"] and remote_sha != status["tracking_sha"])
    status["has_unfetched"] = has_unfetched
    status["has_update"] = has_unfetched or behind > 0


def _ipv4_https_get(
    host: str,
    path: str,
    headers: Optional[dict] = None,
    timeout: int = 6,
) -> Optional[tuple]:
    """Issue an HTTPS GET forced over IPv4 to avoid WSL2 IPv6 stall timeouts."""
    import http.client
    import socket
    import ssl

    class _IPv4HTTPSConnection(http.client.HTTPSConnection):
        def connect(self):
            infos = socket.getaddrinfo(self.host, self.port, socket.AF_INET, socket.SOCK_STREAM)
            last_err = None
            sock = None
            for family, socktype, proto, _, sockaddr in infos:
                try:
                    s = socket.socket(family, socktype, proto)
                    s.settimeout(self.timeout)
                    s.connect(sockaddr)
                    sock = s
                    break
                except OSError as exc:
                    last_err = exc
                    try:
                        s.close()
                    except Exception:
                        pass
            if sock is None:
                raise last_err or OSError("IPv4 connection failed")
            ctx = ssl.create_default_context()
            self.sock = ctx.wrap_socket(sock, server_hostname=self.host)

    conn = None
    try:
        conn = _IPv4HTTPSConnection(host, 443, timeout=timeout)
        conn.request("GET", path, headers=headers or {"User-Agent": "git/2.40", "Accept": "*/*"})
        resp = conn.getresponse()
        body = resp.read().decode("utf-8", errors="ignore")
        return resp.status, body
    except Exception:
        return None
    finally:
        if conn is not None:
            try:
                conn.close()
            except Exception:
                pass


def _parse_github_slug(remote_url: str) -> Optional[str]:
    """Extract 'owner/repo' from an HTTPS or SSH GitHub remote URL."""
    url = (remote_url or "").strip()
    m = re.match(r"^(?:https?://github\.com/|git@github\.com:)([^/]+/[^/]+?)(?:\.git)?/?$", url, re.IGNORECASE)
    return m.group(1) if m else None


def _github_ipv4_heads(remote_url: str, timeout: int = 6) -> Optional[dict]:
    """Query all GitHub Smart HTTP branch heads over IPv4 as a fallback when WSL2 IPv6 stalls git ls-remote."""
    m = re.match(r"^https?://github\.com/([^/]+/[^/]+?)(?:\.git)?/?$", (remote_url or "").strip(), re.IGNORECASE)
    if not m:
        return None
    res = _ipv4_https_get(
        "github.com",
        f"/{m.group(1)}.git/info/refs?service=git-upload-pack",
        headers={"User-Agent": "git/2.40", "Accept": "*/*"},
        timeout=timeout,
    )
    if not res or res[0] != 200:
        return None
    heads = {}
    for sha, br in re.findall(r"([0-9a-f]{40})\s+refs/heads/([^\s\x00]+)", res[1]):
        heads[br] = sha
    return heads or None


def _github_api_commit_summary(remote_url: str, sha: str, timeout: int = 4) -> tuple:
    """Fetch (author, first-line commit message) from GitHub REST API for a pushed commit."""
    slug = _parse_github_slug(remote_url)
    if not slug or not re.fullmatch(r"[0-9a-f]{7,40}", (sha or "").lower()):
        return "", ""
    headers = {
        "User-Agent": "agy-cli-git-watcher",
        "Accept": "application/vnd.github+json",
    }
    token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN") or ""
    if token:
        headers["Authorization"] = f"Bearer {token}"
    res = _ipv4_https_get("api.github.com", f"/repos/{slug}/commits/{sha}", headers=headers, timeout=timeout)
    if not res or res[0] != 200:
        return "", ""
    try:
        data = json.loads(res[1])
    except ValueError:
        return "", ""
    commit_info = data.get("commit") or {}
    author_info = commit_info.get("author") or {}
    author = (
        author_info.get("name")
        or (data.get("author") or {}).get("login")
        or ""
    ).strip()
    msg_lines = (commit_info.get("message") or "").strip().splitlines()
    msg = msg_lines[0].strip() if msg_lines else ""
    if len(msg) > 80:
        msg = msg[:77] + "..."
    return author, msg


def _github_ipv4_head_sha(remote_url: str, target_branch: str, timeout: int = 6) -> Optional[str]:
    """Return SHA for a single branch via IPv4 Smart HTTP fallback."""
    heads = _github_ipv4_heads(remote_url, timeout=timeout)
    return heads.get(target_branch) if heads else None


def inspect_remote_status(timeout: int = 10) -> dict:
    """Check whether the Git remote has new commits/branches not yet fetched or merged locally."""
    git_bin = _find_git_bin()
    status = {
        "is_git_repo": os.path.isdir(os.path.join(BASE_DIR, ".git")) and bool(git_bin),
        "git_bin": git_bin or "",
        "branch": "",
        "detached": False,
        "remote_name": "",
        "remote_url": "",
        "upstream": "",
        "head_sha": "",
        "tracking_sha": "",
        "remote_sha": "",
        "remote_branches": {},
        "new_remote_branches": [],
        "remote_reachable": False,
        "error": "",
        "ahead": 0,
        "behind": 0,
        "has_unfetched": False,
        "has_update": False,
        "dirty_count": 0,
        "dirty_files": [],
        "unpushed_commits": [],
        "incoming_commits": [],
    }
    if not status["is_git_repo"]:
        return status

    def _out(args: list) -> str:
        try:
            r = _run_git(git_bin, args, timeout=10)
            return r.stdout.strip() if r.returncode == 0 else ""
        except Exception:
            return ""

    branch = _out(["symbolic-ref", "--short", "HEAD"])
    if not branch:
        status["detached"] = True
        return status
    status["branch"] = branch

    upstream = _out(["rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{u}"])
    if upstream and "/" in upstream:
        status["upstream"] = upstream
        status["remote_name"] = upstream.split("/", 1)[0]
    else:
        status["remote_name"] = "origin"
    status["remote_url"] = _out(["remote", "get-url", status["remote_name"]])
    if not status["remote_url"]:
        return status

    target_branch = upstream.split("/", 1)[1] if upstream and "/" in upstream else branch
    try:
        ls_res = _run_git(
            git_bin,
            ["ls-remote", "--heads", status["remote_name"]],
            timeout=timeout,
            non_interactive=True,
        )
        if ls_res.returncode == 0:
            status["remote_reachable"] = True
            for line in ls_res.stdout.splitlines():
                parts = line.strip().split()
                if len(parts) >= 2 and parts[1].startswith("refs/heads/"):
                    b_name = parts[1][len("refs/heads/"):]
                    status["remote_branches"][b_name] = parts[0]
            status["remote_sha"] = status["remote_branches"].get(target_branch, "")
        else:
            err_line = (ls_res.stderr or ls_res.stdout or "ls-remote failed").strip().splitlines()
            status["error"] = err_line[0] if err_line else "ls-remote failed"
    except subprocess.TimeoutExpired:
        status["error"] = f"timeout ({timeout}s)"
    except Exception as exc:
        status["error"] = str(exc)

    if not status["remote_reachable"]:
        ipv4_heads = _github_ipv4_heads(status["remote_url"], timeout=6)
        if ipv4_heads:
            status["remote_reachable"] = True
            status["remote_branches"] = ipv4_heads
            status["remote_sha"] = ipv4_heads.get(target_branch, "")
            status["error"] = ""

    _refresh_ahead_behind(git_bin, status)
    return status


def _render_remote_update_panel(status: dict) -> None:
    """Render concise Rich panel summarizing incoming remote commits."""
    remote_label = status["upstream"] or f"{status['remote_name']}/{status['branch']}"
    lines = [
        f"[bold cyan]Nhánh hiện tại :[/] {status['branch']} ➔ [green]{remote_label}[/]",
        f"[bold cyan]Remote URL     :[/] [dim]{status['remote_url']}[/]",
        f"[bold cyan]Commit trên máy:[/] [yellow]{status['head_sha'][:7] or '-'}[/] | [bold cyan]Remote:[/] [green]{status['remote_sha'][:7] or status['tracking_sha'][:7] or '-'}[/]",
    ]
    if status["has_unfetched"]:
        lines.append("[yellow]• Remote có commit mới chưa fetch về máy.[/]")
    if status["behind"] > 0:
        lines.append(f"[yellow]• Nhánh hiện tại đang chậm hơn {remote_label} {status['behind']} commit.[/]")
    if status["ahead"] > 0:
        lines.append(f"[magenta]• Nhánh hiện tại cũng có {status['ahead']} commit chưa push (diverged).[/]")
    if status["new_remote_branches"]:
        lines.append(f"[yellow]• Có nhánh mới trên remote chưa có trên máy:[/] {', '.join(status['new_remote_branches'][:8])}")
    if status["dirty_count"] > 0:
        lines.append(f"[red]• Cảnh báo: Đang có {status['dirty_count']} file thay đổi chưa commit trên máy.[/]")
    if status["incoming_commits"]:
        lines.append("\n[bold white]Commit mới từ remote:[/]")
        for item in status["incoming_commits"][:8]:
            lines.append(f"  [green]+[/] {item}")
        if status["behind"] > len(status["incoming_commits"][:8]):
            lines.append(f"  [dim]... và {status['behind'] - 8} commit khác[/]")

    console.print(Panel(
        "\n".join(lines),
        title="[bold yellow]Phát Hiện Code Mới Trên Remote[/]",
        border_style="yellow",
        box=box.ROUNDED,
    ))


def _execute_remote_sync_action(git_bin: str, status: dict, action: str) -> bool:
    """Execute fetch, merge, pull, or pull --rebase with safe dirty-tree handling."""
    remote_name = status["remote_name"] or "origin"
    target_branch = (
        status["upstream"].split("/", 1)[1]
        if status.get("upstream") and "/" in status["upstream"]
        else status["branch"]
    )
    merge_target = status["upstream"] or f"{remote_name}/{target_branch}"

    if action == "fetch":
        with console.status(f"[bold cyan]Đang fetch từ {remote_name}...", spinner="dots"):
            res = _run_git(git_bin, ["fetch", remote_name], timeout=60)
        if res.returncode != 0:
            console.print(f"[bold red]✘ git fetch thất bại:[/] {res.stderr.strip() or res.stdout.strip()}")
            return False
        _refresh_ahead_behind(git_bin, status)
        console.print("[bold green]✔ Đã fetch metadata/commit mới từ remote.[/]")
        if status["incoming_commits"]:
            console.print("[bold white]Danh sách commit mới:[/]")
            for item in status["incoming_commits"]:
                console.print(f"  [green]+[/] {item}")
            diff_stat = _run_git(git_bin, ["diff", "--stat", f"HEAD..{merge_target}"], timeout=15)
            if diff_stat.returncode == 0 and diff_stat.stdout.strip():
                console.print("\n[bold white]Thay đổi dự kiến:[/]")
                console.print(f"[dim]{diff_stat.stdout.strip()}[/]")
        return True

    with _GIT_WRITE_LOCK:
        if not _cleanup_stale_git_index_lock(BASE_DIR, interactive=True):
            return False

        _refresh_ahead_behind(git_bin, status)
        stashed = False
        if status["dirty_count"] > 0:
            console.print(f"[yellow]⚠ Phát hiện {status['dirty_count']} file đang sửa chưa commit trên máy.[/]")
            console.print("[dim]  (git stash = cất tạm code bạn đang sửa vào ngăn riêng, đồng bộ xong tự lấy ra lại — không mất code.)[/]")
            console.print("  [bold yellow]1[/] : Tự động [cyan]git stash[/] ➔ đồng bộ ➔ [cyan]git stash pop[/] (khuyên dùng)")
            console.print("  [bold yellow]2[/] : Chạy trực tiếp không stash (sẽ dừng lại nếu đụng file bạn đang sửa)")
            console.print("  [bold yellow]0[/] : Hủy thao tác đồng bộ")
            dirty_choice = Prompt.ask("Chọn cách xử lý file đang sửa", choices=["0", "1", "2"], default="1").strip()
            if dirty_choice == "0":
                console.print("[yellow]Đã hủy đồng bộ.[/]")
                return False
            if dirty_choice == "1":
                st_res = _run_git(git_bin, ["stash", "push", "-u", "-m", "auto-stash before remote sync"], timeout=30, no_optional_locks=False)
                if st_res.returncode != 0:
                    console.print(f"[bold red]✘ git stash thất bại:[/] {st_res.stderr.strip() or st_res.stdout.strip()}")
                    return False
                stashed = "no local changes to save" not in (st_res.stdout + st_res.stderr).lower()
                if stashed:
                    console.print("[green]✔ Đã tạm cất thay đổi cục bộ vào stash.[/]")

        old_head = status["head_sha"]
        with console.status(f"[bold cyan]Đang thực hiện {action}...", spinner="dots"):
            if action == "merge":
                if status["has_unfetched"] or not status["tracking_sha"]:
                    f_res = _run_git(git_bin, ["fetch", remote_name], timeout=60, no_optional_locks=False)
                    if f_res.returncode != 0:
                        console.print(f"[bold red]✘ git fetch thất bại:[/] {f_res.stderr.strip() or f_res.stdout.strip()}")
                        if stashed:
                            _run_git(git_bin, ["stash", "pop"], timeout=30, no_optional_locks=False)
                        return False
                sync_res = _run_git(git_bin, ["merge", merge_target], timeout=60, no_optional_locks=False)
            elif action == "pull":
                sync_res = _run_git(git_bin, ["pull", "--no-rebase", remote_name, target_branch], timeout=60, no_optional_locks=False)
            elif action == "rebase":
                sync_res = _run_git(git_bin, ["pull", "--rebase", remote_name, target_branch], timeout=60, no_optional_locks=False)
            else:
                return False

        if sync_res.returncode != 0:
            err = (sync_res.stderr or sync_res.stdout).strip()
            console.print(f"[bold red]✘ {action} gặp lỗi/xung đột:[/]\n{err}")
            conf_res = _run_git(git_bin, ["diff", "--name-only", "--diff-filter=U"], timeout=10)
            has_conflicts = bool(conf_res.returncode == 0 and conf_res.stdout.strip())
            if has_conflicts:
                console.print("[bold yellow]Các file đang bị trùng sửa (conflict):[/]")
                for f in conf_res.stdout.splitlines():
                    console.print(f"  - {f}")
                abort_cmd = "git rebase --abort" if action == "rebase" else "git merge --abort"
                cont_cmd = "git rebase --continue" if action == "rebase" else "git commit"
                stash_block = (
                    "\n\n• [bold white]Lấy lại code đã cất tạm (stash):[/]\n"
                    "    [cyan]git stash list[/]  (xem ngăn tạm)  |  [cyan]git stash pop[/]  (lấy lại)"
                    if stashed
                    else ""
                )
                console.print(Panel(
                    f"• [bold white]Cách 1 — Sửa conflict rồi chạy tiếp:[/]\n"
                    f"    1. Mở file trên, chọn code giữ lại (xóa <<<<<<< / ======= / >>>>>>>) rồi lưu.\n"
                    f"    2. Chạy: [cyan]git add .[/]  tiếp theo  [cyan]{cont_cmd}[/]\n\n"
                    f"• [bold white]Cách 2 — Hoàn tác an toàn (KHÔNG mất code):[/]\n"
                    f"    Chạy: [yellow]{abort_cmd}[/]  (quay về nguyên trạng trước lúc pull)\n\n"
                    f"• [bold white]Cách 3 — Bỏ hẳn code máy để lấy y hệt GitHub (CẨN THẬN):[/]\n"
                    f"    1. Chạy: [yellow]{abort_cmd}[/]  tiếp theo  [red]git reset --hard {merge_target}[/]\n"
                    f"    2. [dim]Lưu ý: --hard sẽ XÓA SẠCH sửa đổi chưa commit; git reset thường chỉ rút khỏi hàng chờ.[/]"
                    + stash_block,
                    title="[bold yellow]Hướng Dẫn Xử Lý Conflict[/]",
                    box=box.ROUNDED,
                    border_style="yellow",
                ))
            git_dir = os.path.join(BASE_DIR, ".git")
            in_progress = any(os.path.exists(os.path.join(git_dir, marker)) for marker in ("MERGE_HEAD", "rebase-merge", "rebase-apply"))
            if stashed:
                if not has_conflicts and not in_progress:
                    pop_res = _run_git(git_bin, ["stash", "pop"], timeout=30, no_optional_locks=False)
                    if pop_res.returncode == 0:
                        console.print("[green]✔ Đã tự động khôi phục các thay đổi cục bộ từ stash.[/]")
                    else:
                        console.print("[yellow]Lưu ý: thay đổi cục bộ của bạn vẫn an toàn trong 'git stash list'.[/]")
                else:
                    console.print("[yellow]Lưu ý: thay đổi cục bộ của bạn vẫn an toàn trong 'git stash list'.[/]")
            return False

        if stashed:
            pop_res = _run_git(git_bin, ["stash", "pop"], timeout=30, no_optional_locks=False)
            if pop_res.returncode == 0:
                console.print("[green]✔ Đã khôi phục các thay đổi cục bộ từ stash.[/]")
            else:
                console.print(
                    f"[yellow]⚠ Đã đồng bộ code remote nhưng git stash pop bị xung đột:[/]\n"
                    f"{pop_res.stderr.strip() or pop_res.stdout.strip()}\n"
                    f"[dim]Kiểm tra 'git status' để xử lý (stash vẫn được giữ lại).[/]"
                )

        _refresh_ahead_behind(git_bin, status)
        new_head = status["head_sha"]
        if new_head and new_head != old_head:
            last_log = _run_git(git_bin, ["log", "-1", "--format=%h · %an · %s"], timeout=5)
            console.print(f"[bold green]✔ Đồng bộ thành công![/] Commit hiện tại: [cyan]{last_log.stdout.strip()}[/]")
            diff_res = _run_git(git_bin, ["diff", "--stat", f"{old_head}..{new_head}"], timeout=15)
            if diff_res.returncode == 0 and diff_res.stdout.strip():
                console.print(f"[dim]{diff_res.stdout.strip()}[/]")
            py_chk = _run_git(git_bin, ["diff", "--name-only", f"{old_head}..{new_head}"], timeout=10)
            if any(line.strip().endswith(".py") for line in py_chk.stdout.splitlines()):
                console.print("[yellow]ℹ Có file Python (.py) vừa được cập nhật — có thể khởi động lại CLI ('reload') để chạy bản mới nhất.[/]")
        else:
            console.print("[bold green]✔ Mã nguồn đã được đồng bộ với remote.[/]")
        return True


def check_remote_updates(
    interactive: bool = True,
    show_uptodate: bool = True,
    timeout: int = 10,
    allow_manual_fetch_fallback: bool = False,
) -> dict:
    """Inspect remote for newer commits on startup/demand and let the user fetch, merge, or pull."""
    with console.status("[dim]Đang kiểm tra code mới trên remote...[/]", spinner="dots"):
        status = inspect_remote_status(timeout=timeout)
    if not status["is_git_repo"] or status["detached"] or not status["remote_url"]:
        return status

    remote_label = status["upstream"] or f"{status['remote_name']}/{status['branch']}"
    if not status["remote_reachable"] and not status["has_update"]:
        if show_uptodate:
            reason = f" ({status['error']})" if status["error"] else ""
            console.print(f"[dim]⚠ Không kiểm tra được remote {remote_label}{reason} — gõ 'remote' để thử lại.[/]")
        if allow_manual_fetch_fallback and interactive:
            if Confirm.ask(f"Bạn có muốn thử chạy trực tiếp 'git fetch {status['remote_name']}' (hỗ trợ nhập/xác thực credential)?", default=False):
                _execute_remote_sync_action(status["git_bin"], status, "fetch")
                if status["has_update"]:
                    pass
                else:
                    return status
            else:
                return status
        else:
            return status

    if not status["has_update"]:
        if show_uptodate:
            if status["ahead"] > 0:
                console.print(f"[cyan]ℹ Remote ({remote_label}) không có commit mới (máy đang có {status['ahead']} commit chưa push).[/]")
            else:
                console.print(f"[green]✔ Remote ({remote_label}) không có code mới — đang ở phiên bản mới nhất.[/]")
            if status["new_remote_branches"]:
                console.print(f"[yellow]ℹ Phát hiện nhánh mới trên remote:[/] {', '.join(status['new_remote_branches'][:8])} [dim](gõ 'remote' hoặc 'sync' để xem)[/]")
            if status["dirty_count"] > 0:
                console.print(f"[yellow]📤 Trên máy đang có {status['dirty_count']} file thay đổi chưa push[/] [cyan](gõ '11' / 'sync' để kiểm tra remote & đẩy lên)[/]:")
                for f_line in status["dirty_files"][:10]:
                    console.print(f"    [dim]• {f_line}[/]")
                if status["dirty_count"] > 10:
                    console.print(f"    [dim]... và {status['dirty_count'] - 10} file khác[/]")
        return status

    if not interactive:
        _render_remote_update_panel(status)
        return status

    git_bin = status["git_bin"]
    while status["has_update"]:
        _render_remote_update_panel(status)
        _print_git_sync_legend("remote_update")
        console.print("[bold cyan]Tùy chọn đồng bộ với remote:[/]")
        console.print("  [bold yellow]1[/] : [bold white]Fetch[/]         ([dim]git fetch — tải thông tin commit mới về xem trước, chưa đổi code[/])")
        console.print("  [bold yellow]2[/] : [bold white]Merge[/]         ([dim]git fetch + git merge — gộp thay đổi remote vào nhánh hiện tại[/])")
        console.print("  [bold yellow]3[/] : [bold white]Pull[/]          ([dim]git pull --no-rebase — tải và gộp trực tiếp về máy[/])")
        console.print("  [bold yellow]4[/] : [bold white]Pull --rebase[/] ([dim]git pull --rebase — đặt commit local lên trên commit remote[/])")
        console.print("  [bold yellow]0[/] : [bold white]Bỏ qua[/]        ([dim]giữ nguyên code hiện tại[/])")

        choice = Prompt.ask("Chọn thao tác đồng bộ", choices=["0", "1", "2", "3", "4"], default="0").strip()
        if choice == "0":
            console.print("[dim]Đã bỏ qua cập nhật remote.[/]")
            break
        if choice == "1":
            _execute_remote_sync_action(git_bin, status, "fetch")
            if not status["has_update"]:
                console.print("[bold green]✔ Đã fetch xong — nhánh hiện tại đã khớp với remote.[/]")
                break
            continue
        action_map = {"2": "merge", "3": "pull", "4": "rebase"}
        if _execute_remote_sync_action(git_bin, status, action_map[choice]):
            break
    return status


def cmd_remote():
    """Manually check remote for updates and fetch/merge/pull."""
    render_header()
    console.print(Rule("[bold cyan]Kiểm Tra & Đồng Bộ Code Mới Từ Remote[/]", align="left", style="cyan"))
    check_remote_updates(interactive=True, show_uptodate=True, timeout=15, allow_manual_fetch_fallback=True)


def _poll_remote_snapshot(timeout: int = 6) -> dict:
    """Fast background-safe poll of remote branch heads without scanning working-tree dirty files."""
    git_bin = _find_git_bin()
    snap = {
        "valid": False,
        "branch": "",
        "remote_name": "origin",
        "remote_url": "",
        "remote_label": "",
        "head_sha": "",
        "tracking_sha": "",
        "remote_sha": "",
        "remote_branches": {},
        "new_remote_branches": [],
        "remote_reachable": False,
        "has_unfetched": False,
    }
    if not git_bin or not os.path.isdir(os.path.join(BASE_DIR, ".git")):
        return snap

    def _out(args: List[str]) -> str:
        try:
            r = _run_git(git_bin, args, timeout=5)
            return r.stdout.strip() if r.returncode == 0 else ""
        except Exception:
            return ""

    branch = _out(["symbolic-ref", "--short", "HEAD"])
    if not branch:
        return snap
    upstream = _out(["rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{u}"])
    remote_name = upstream.split("/", 1)[0] if upstream and "/" in upstream else "origin"
    target_branch = upstream.split("/", 1)[1] if upstream and "/" in upstream else branch
    remote_url = _out(["remote", "get-url", remote_name])
    if not remote_url:
        return snap

    snap["valid"] = True
    snap["branch"] = branch
    snap["remote_name"] = remote_name
    snap["remote_url"] = remote_url
    snap["remote_label"] = upstream or f"{remote_name}/{target_branch}"
    snap["head_sha"] = _out(["rev-parse", "HEAD"])
    snap["tracking_sha"] = _out(["rev-parse", "@{u}"]) if upstream else _out(["rev-parse", f"refs/remotes/{remote_name}/{target_branch}"])

    remote_branches = {}
    try:
        ls_res = _run_git(git_bin, ["ls-remote", "--heads", remote_name], timeout=timeout, non_interactive=True)
        if ls_res.returncode == 0:
            snap["remote_reachable"] = True
            for line in ls_res.stdout.splitlines():
                parts = line.strip().split()
                if len(parts) >= 2 and parts[1].startswith("refs/heads/"):
                    remote_branches[parts[1][len("refs/heads/"):]] = parts[0]
    except Exception:
        pass

    if not snap["remote_reachable"]:
        ipv4_heads = _github_ipv4_heads(remote_url, timeout=min(timeout, 6))
        if ipv4_heads:
            snap["remote_reachable"] = True
            remote_branches = ipv4_heads

    if snap["remote_reachable"]:
        snap["remote_branches"] = remote_branches
        snap["remote_sha"] = remote_branches.get(target_branch, "")
        local_heads = set(_out(["for-each-ref", "--format=%(refname:short)", "refs/heads"]).splitlines())
        rem_prefix = f"{remote_name}/"
        remote_tracked = {
            ref[len(rem_prefix):]
            for ref in _out(["for-each-ref", "--format=%(refname:short)", f"refs/remotes/{remote_name}"]).splitlines()
            if ref.startswith(rem_prefix) and not ref.endswith("/HEAD")
        }
        known_branches = local_heads | remote_tracked
        snap["new_remote_branches"] = sorted(b for b in remote_branches if b not in known_branches)
        rsha = snap["remote_sha"]
        snap["has_unfetched"] = bool(rsha and rsha != snap["head_sha"] and rsha != snap["tracking_sha"])
    return snap


def _render_realtime_remote_notice(event: dict) -> None:
    """Render a compact Rich notification panel when a new remote push is detected."""
    title_text = f"🔔 Remote Có Cập Nhật Mới ({event['time']})"
    lines = [
        f"[bold cyan]Nhánh       :[/] {event['branch']} ➔ [green]{event['remote_label']}[/]",
    ]
    if event.get("has_unfetched") and event.get("remote_sha"):
        sha_line = f"[yellow]{event.get('head_sha', '')[:7] or '-'}[/] ➔ [bold green]{event['remote_sha'][:7]}[/]"
        if event.get("author") or event.get("message"):
            meta_parts = [p for p in (event.get("author", ""), event.get("message", "")) if p]
            sha_line += f" [white]({' · '.join(meta_parts)})[/]"
        lines.append(f"[bold cyan]Commit mới  :[/] {sha_line}")
    if event.get("new_branches"):
        lines.append(f"[bold cyan]Nhánh mới   :[/] [yellow]{', '.join(event['new_branches'][:6])}[/]")
    lines.append("[dim]Gõ [bold cyan]remote[/] để xem chi tiết & Fetch / Merge / Pull.[/]")

    console.print(Panel(
        "\n".join(lines),
        title=f"[bold yellow]{title_text}[/]",
        border_style="bright_yellow",
        box=box.ROUNDED,
    ))
    try:
        sys.stdout.write("\a")
        sys.stdout.flush()
    except OSError:
        pass


def snapshot_cli_code_files(base_dir: Optional[str] = None) -> dict:
    """Capture (mtime_ns, size) of CLI/source Python files to detect on-disk code changes."""
    root = os.path.abspath(base_dir or BASE_DIR)
    tracked = []
    for name in ("cli.py", "run_pipeline.py"):
        p = os.path.join(root, name)
        if os.path.isfile(p):
            tracked.append(p)
    src_dir = os.path.join(root, "src")
    if os.path.isdir(src_dir):
        for dirpath, dirnames, filenames in os.walk(src_dir):
            dirnames[:] = sorted(d for d in dirnames if d != "__pycache__")
            for fname in sorted(filenames):
                if fname.endswith(".py"):
                    tracked.append(os.path.join(dirpath, fname))
    snap = {}
    for p in tracked:
        try:
            st = os.stat(p)
            rel = os.path.relpath(p, root).replace("\\", "/")
            snap[rel] = (int(getattr(st, "st_mtime_ns", int(st.st_mtime * 1e9))), int(st.st_size))
        except OSError:
            continue
    return snap


def snapshot_workspace_data_files(base_dir: Optional[str] = None) -> dict:
    """Capture (mtime_ns, size) of tracked notebooks, prompts, sources, tests, configs, and artifacts."""
    root = os.path.abspath(base_dir or BASE_DIR)
    tracked = []
    for rel in (
        ".gitignore",
        "README.md",
        "requirements.txt",
        "config.example.json",
        "notebooks/kaggle_generator.ipynb",
        "notebooks/kernel-metadata.example.json",
    ):
        cand = os.path.join(root, rel)
        if os.path.isfile(cand):
            tracked.append(cand)
    for sub in ("prompts", "source", "tests", "variants", "binaries", "results", "notebooks"):
        sub_dir = os.path.join(root, sub)
        if os.path.isdir(sub_dir):
            for dirpath, dirnames, filenames in os.walk(sub_dir):
                dirnames[:] = sorted(d for d in dirnames if d not in ("__pycache__", ".kaggle_build", ".venv", "venv"))
                for fname in sorted(filenames):
                    if sub in ("prompts", "src") and fname.endswith(".py"):
                        continue
                    if fname.endswith((".c", ".h", ".json", ".txt", ".md", ".yaml", ".yml", ".ipynb", ".yar", ".sh")):
                        tracked.append(os.path.join(dirpath, fname))
    snap = {}
    for p in tracked:
        try:
            st = os.stat(p)
            rel = os.path.relpath(p, root).replace("\\", "/")
            snap[rel] = (int(getattr(st, "st_mtime_ns", int(st.st_mtime * 1e9))), int(st.st_size))
        except OSError:
            continue
    return snap


def snapshot_git_pushable_changes(base_dir: Optional[str] = None) -> dict:
    """Capture all non-ignored GitHub-pushable working tree changes without locking .git/index."""
    root = os.path.abspath(base_dir or BASE_DIR)
    git_bin = _find_git_bin()
    if not git_bin or not os.path.isdir(os.path.join(root, ".git")):
        return {}
    env = os.environ.copy()
    env["GIT_OPTIONAL_LOCKS"] = "0"
    cmd = [git_bin, "--no-optional-locks", "-C", root] + _git_filemode_prefix(root) + ["status", "--porcelain", "-uall"]
    try:
        res = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=8,
            env=env,
        )
        if res.returncode != 0:
            return {}
    except Exception:
        return {}

    snap = {}
    for raw_line in res.stdout.splitlines():
        if len(raw_line) < 4:
            continue
        code = raw_line[:2]
        rel = raw_line[3:].strip()
        if " -> " in rel:
            rel = rel.split(" -> ", 1)[1].strip()
        rel = rel.strip('"').replace("\\", "/")
        if not rel:
            continue
        full_p = os.path.join(root, rel)
        if os.path.isfile(full_p):
            try:
                st = os.stat(full_p)
                snap[rel] = (code, int(getattr(st, "st_mtime_ns", int(st.st_mtime * 1e9))), int(st.st_size))
            except OSError:
                snap[rel] = (code, 0, 0)
        else:
            snap[rel] = (code, -1, -1)
    return snap


def capture_cli_launch_command() -> tuple:
    """Capture working directory and argv command needed to relaunch this CLI."""
    cwd = os.getcwd()
    main_mod = sys.modules.get("__main__")
    spec = getattr(main_mod, "__spec__", None)
    if spec is not None and getattr(spec, "name", None):
        return cwd, ["-m", spec.name, *sys.argv[1:]]
    entry = sys.argv[0] if sys.argv else os.path.join(BASE_DIR, "cli.py")
    if entry and not os.path.isabs(entry):
        entry = os.path.abspath(entry)
    return cwd, [entry, *sys.argv[1:]]


def restart_cli_process(initial_cwd: str, launch_args: List[str]) -> int:
    """Relaunch the current Python CLI in-place (POSIX execv) or chained (Windows)."""
    cmd = [sys.executable, *launch_args]
    sys.stdout.flush()
    sys.stderr.flush()
    if os.name != "nt":
        os.chdir(initial_cwd)
        os.execv(sys.executable, cmd)
    res = subprocess.run(cmd, cwd=initial_cwd, check=False)
    return int(res.returncode)


def _render_code_reload_notice(changed_files: List[str], is_live_idle: bool = False) -> None:
    """Print notice when on-disk Python source files differ from the running CLI process."""
    lines = [f"[bold cyan]🔄 Phát hiện {len(changed_files)} file Python trên máy vừa thay đổi (CLI đang chạy code cũ):[/]"]
    for f in changed_files[:8]:
        lines.append(f"    [white]• {f}[/]")
    if len(changed_files) > 8:
        lines.append(f"    [dim]... và {len(changed_files) - 8} file khác[/]")
    if is_live_idle:
        lines.append("[dim]Gõ [bold cyan]reload[/] hoặc nhấn [bold white]Enter[/] để chọn thoát & chạy lại python cli.py.[/]")
    console.print(Panel(
        "\n".join(lines),
        title="[bold cyan]Code Python Trên Máy Đã Thay Đổi[/]",
        border_style="bright_cyan",
        box=box.ROUNDED,
    ))
    try:
        sys.stdout.write("\a")
        sys.stdout.flush()
    except OSError:
        pass


def _render_data_change_notice(changed_files: List[str]) -> None:
    """Print notice when prompts, notebooks, C sources, tests, or workspace data files change."""
    lines = [f"[bold green]📦 Phát hiện {len(changed_files)} file Notebook / Prompt / Source / Dữ liệu vừa thay đổi trên máy:[/]"]
    for f in changed_files[:8]:
        lines.append(f"    [white]• {f}[/]")
    if len(changed_files) > 8:
        lines.append(f"    [dim]... và {len(changed_files) - 8} file khác[/]")
    lines.append("[dim]Gõ [bold cyan]2[/] (status) để kiểm tra pipeline hoặc [bold cyan]11[/] (git-sync) để đẩy lên GitHub.[/]")
    console.print(Panel(
        "\n".join(lines),
        title="[bold green]Dữ Liệu / Notebook / Source Trên Máy Đã Cập Nhật[/]",
        border_style="green",
        box=box.ROUNDED,
    ))
    try:
        sys.stdout.write("\a")
        sys.stdout.flush()
    except OSError:
        pass


def _render_git_dirty_notice(changed_entries: List[str]) -> None:
    """Print notice when new or modified GitHub-pushable files are detected on disk."""
    lines = [f"[bold yellow]📤 Phát hiện {len(changed_entries)} file thay đổi sẵn sàng đẩy lên GitHub (chưa push):[/]"]
    for entry in changed_entries[:8]:
        lines.append(f"    [white]• {entry}[/]")
    if len(changed_entries) > 8:
        lines.append(f"    [dim]... và {len(changed_entries) - 8} file khác[/]")
    lines.append("[dim]Gõ [bold cyan]11[/] hoặc [bold cyan]git-sync[/] để kiểm tra remote & đẩy lên GitHub (gõ [bold yellow]watch off[/] nếu muốn tắt).[/]")
    console.print(Panel(
        "\n".join(lines),
        title="[bold yellow]Phát Hiện File Thay Đổi Sẵn Sàng Push GitHub[/]",
        border_style="yellow",
        box=box.ROUNDED,
    ))
    try:
        sys.stdout.write("\a")
        sys.stdout.flush()
    except OSError:
        pass


class RemoteUpdateWatcher:
    """Background daemon watcher for remote Git pushes and local Python code changes."""

    def __init__(
        self,
        interval: float = 20.0,
        code_interval: float = 2.5,
        initial_status: Optional[dict] = None,
    ) -> None:
        self.interval = max(5.0, float(interval))
        self.code_interval = max(1.0, float(code_interval))
        self._lock = threading.Lock()
        self._stop_event = threading.Event()
        self._wake_event = threading.Event()
        self._thread: Optional[threading.Thread] = None
        self._idle = False
        self._live_print_ready = False
        self._paused = False
        self._last_sig: Optional[tuple] = None
        self._pending_events: List[dict] = []
        self._code_baseline = snapshot_cli_code_files(BASE_DIR)
        self._last_code_sig = dict(self._code_baseline)
        self._pending_code_files: List[str] = []
        self._code_reload_prompt_pending = False
        self._last_data_sig = snapshot_workspace_data_files(BASE_DIR)
        self._pending_data_files: List[str] = []
        self._last_git_dirty_sig = snapshot_git_pushable_changes(BASE_DIR)
        self._pending_git_dirty_files: List[str] = []
        if initial_status:
            self.set_baseline(initial_status)

    @staticmethod
    def _sig_from_status(status: dict) -> tuple:
        return (
            status.get("branch", ""),
            status.get("remote_sha", ""),
            tuple(sorted(status.get("new_remote_branches") or [])),
        )

    def set_baseline(self, status: dict) -> None:
        if not status:
            return
        with self._lock:
            self._last_sig = self._sig_from_status(status)
            rsha = status.get("remote_sha", "")
            head = status.get("head_sha", "")
            tracking = status.get("tracking_sha", "")
            if not status.get("has_unfetched") and not status.get("new_remote_branches"):
                self._pending_events.clear()
            elif rsha and (rsha == head or rsha == tracking):
                self._pending_events = [e for e in self._pending_events if e.get("new_branches")]

    def refresh_baseline(self) -> None:
        snap = _poll_remote_snapshot(timeout=6)
        if snap.get("valid"):
            self.set_baseline(snap)

    @property
    def is_running(self) -> bool:
        return self._thread is not None and self._thread.is_alive() and not self._paused

    def set_paused(self, paused: bool) -> None:
        with self._lock:
            self._paused = paused
        self._wake_event.set()

    def set_interval(self, seconds: float) -> None:
        self.interval = max(5.0, float(seconds))
        self._wake_event.set()

    def start(self) -> None:
        if self._thread is not None and self._thread.is_alive():
            return
        self._stop_event.clear()
        self._wake_event.clear()
        self._thread = threading.Thread(target=self._run_loop, name="remote-git-watcher", daemon=True)
        self._thread.start()

    def stop(self) -> None:
        self._stop_event.set()
        self._wake_event.set()
        if self._thread is not None and self._thread.is_alive():
            self._thread.join(timeout=1.5)

    def refresh_data_baseline(self) -> None:
        """Re-snapshot workspace files and Git working tree after CLI updates them."""
        cur = snapshot_workspace_data_files(BASE_DIR)
        cur_git = snapshot_git_pushable_changes(BASE_DIR)
        with self._lock:
            self._last_data_sig = cur
            self._pending_data_files.clear()
            self._last_git_dirty_sig = cur_git
            self._pending_git_dirty_files.clear()

    def refresh_git_dirty_baseline(self) -> None:
        """Re-snapshot GitHub-pushable working tree changes after commit/push/sync."""
        cur_git = snapshot_git_pushable_changes(BASE_DIR)
        with self._lock:
            self._last_git_dirty_sig = cur_git
            self._pending_git_dirty_files.clear()

    def check_data_changes(self) -> List[str]:
        """Detect modified/added/removed notebooks, prompts, sources, tests, or workspace data files."""
        cur = snapshot_workspace_data_files(BASE_DIR)
        with self._lock:
            prev = self._last_data_sig
            changed = sorted({k for k in set(cur) | set(prev) if cur.get(k) != prev.get(k)})
            if not changed:
                return []
            self._last_data_sig = cur
            can_live_print = self._idle and self._live_print_ready
            if can_live_print:
                self._pending_data_files.clear()
            else:
                for f in changed:
                    if f not in self._pending_data_files:
                        self._pending_data_files.append(f)
        if can_live_print:
            _render_data_change_notice(changed)
        return changed

    def check_git_dirty_changes(self, suppress_paths: Optional[set] = None, repo_dir: Optional[str] = None) -> List[str]:
        """Detect newly modified/added/deleted non-ignored Git files ready to push."""
        if not _GIT_WRITE_LOCK.acquire(blocking=False):
            return []
        try:
            cur = snapshot_git_pushable_changes(repo_dir or BASE_DIR)
        finally:
            _GIT_WRITE_LOCK.release()
        suppress = suppress_paths or set()
        with self._lock:
            prev = self._last_git_dirty_sig
            newly_changed = []
            for path in sorted(cur):
                if cur.get(path) != prev.get(path) and path not in suppress:
                    code = str(cur[path][0]).strip() or "M"
                    tag = "+" if code == "??" else code
                    newly_changed.append(f"[{tag}] {path}")
            self._last_git_dirty_sig = cur
            if not newly_changed:
                return []
            can_live_print = self._idle and self._live_print_ready
            if can_live_print:
                self._pending_git_dirty_files.clear()
            else:
                for entry in newly_changed:
                    if entry not in self._pending_git_dirty_files:
                        self._pending_git_dirty_files.append(entry)
        if can_live_print:
            _render_git_dirty_notice(newly_changed)
        return newly_changed

    def check_now(self) -> Optional[dict]:
        code_ch = set(self.check_code_changes())
        data_ch = set(self.check_data_changes())
        self.check_git_dirty_changes(suppress_paths=code_ch | data_ch)
        return self._poll_once()

    def check_code_changes(self) -> List[str]:
        """Detect modified/added/removed local Python files compared to last seen snapshot."""
        cur = snapshot_cli_code_files(BASE_DIR)
        with self._lock:
            prev = self._last_code_sig
            changed = sorted({k for k in set(cur) | set(prev) if cur.get(k) != prev.get(k)})
            if not changed:
                return []
            self._last_code_sig = cur
            for f in changed:
                if f not in self._pending_code_files:
                    self._pending_code_files.append(f)
            self._code_reload_prompt_pending = True
            can_live_print = self._idle and self._live_print_ready
            snapshot_pending = list(self._pending_code_files)
        if can_live_print:
            _render_code_reload_notice(snapshot_pending, is_live_idle=True)
        return changed

    @property
    def has_pending_code_reload(self) -> bool:
        with self._lock:
            return self._code_reload_prompt_pending and bool(self._pending_code_files)

    def dismiss_code_reload(self) -> None:
        with self._lock:
            self._code_reload_prompt_pending = False
            self._pending_code_files.clear()

    def offer_code_reload(self, default_restart: bool = False, interactive: bool = True) -> bool:
        """If local .py files changed, show changed files and let user choose 1 (restart) or 0 (keep)."""
        with self._lock:
            if not self._code_reload_prompt_pending or not self._pending_code_files:
                return False
            changed = list(self._pending_code_files)
            self._code_reload_prompt_pending = False
            self._pending_code_files.clear()

        _render_code_reload_notice(changed, is_live_idle=False)
        if not (interactive and sys.stdin.isatty()):
            return False

        console.print("  [bold yellow]1[/] : [bold white]Thoát phiên hiện tại & chạy lại CLI bản mới nhất[/]")
        console.print("  [bold yellow]0[/] : [bold white]Tiếp tục dùng phiên hiện tại[/]")
        default_key = "1" if default_restart else "0"
        try:
            choice = Prompt.ask("Chọn thao tác", choices=["0", "1"], default=default_key).strip()
        except (EOFError, KeyboardInterrupt):
            choice = "0"
        if choice == "1":
            console.print("[cyan]🔄 Đang thoát phiên cũ và khởi động lại CLI...[/]")
            return True
        console.print("[dim]ℹ Đã giữ phiên hiện tại — gõ 'reload' bất cứ lúc nào để khởi động lại sau.[/]")
        return False

    def flush_pending(self) -> int:
        with self._lock:
            events = [self._pending_events[-1]] if self._pending_events else []
            data_changes = list(self._pending_data_files)
            git_dirty = list(self._pending_git_dirty_files)
            self._pending_events.clear()
            self._pending_data_files.clear()
            self._pending_git_dirty_files.clear()
        for ev in events:
            _render_realtime_remote_notice(ev)
        if data_changes:
            _render_data_change_notice(data_changes)
        if git_dirty:
            _render_git_dirty_notice(git_dirty)
        return len(events) + (1 if data_changes else 0) + (1 if git_dirty else 0)

    @contextlib.contextmanager
    def idle_prompt(self, live_print_ready: bool = False):
        with self._lock:
            self._idle = True
            self._live_print_ready = live_print_ready
            flushed_now = [self._pending_events[-1]] if self._pending_events else []
            data_now = list(self._pending_data_files)
            git_dirty_now = list(self._pending_git_dirty_files)
            self._pending_events.clear()
            self._pending_data_files.clear()
            self._pending_git_dirty_files.clear()
        for ev in flushed_now:
            _render_realtime_remote_notice(ev)
        if data_now:
            _render_data_change_notice(data_now)
        if git_dirty_now:
            _render_git_dirty_notice(git_dirty_now)
        try:
            yield
        finally:
            with self._lock:
                self._idle = False
                self._live_print_ready = False

    def _poll_once(self) -> Optional[dict]:
        snap = _poll_remote_snapshot(timeout=6)
        if not snap.get("valid") or not snap.get("remote_reachable"):
            return None

        sig = self._sig_from_status(snap)
        with self._lock:
            prev_sig = self._last_sig
            if sig == prev_sig:
                return None
            self._last_sig = sig
            prev_branches = set(prev_sig[2]) if prev_sig and len(prev_sig) >= 3 else set()

        new_branches = [b for b in snap["new_remote_branches"] if b not in prev_branches]
        has_unfetched = bool(snap["has_unfetched"])
        if not has_unfetched and not new_branches:
            return None

        author, message = ("", "")
        if has_unfetched and snap["remote_sha"]:
            author, message = _github_api_commit_summary(snap["remote_url"], snap["remote_sha"], timeout=4)

        event = {
            "time": datetime.now().strftime("%H:%M:%S"),
            "branch": snap["branch"],
            "remote_label": snap["remote_label"],
            "head_sha": snap["head_sha"],
            "remote_sha": snap["remote_sha"],
            "has_unfetched": has_unfetched,
            "new_branches": new_branches,
            "author": author,
            "message": message,
        }
        with self._lock:
            can_live_print = self._idle and self._live_print_ready
            if not can_live_print:
                self._pending_events.append(event)
        if can_live_print:
            _render_realtime_remote_notice(event)
        return event

    def _run_loop(self) -> None:
        last_remote_poll = time.monotonic()
        while not self._stop_event.is_set():
            wait_secs = min(self.code_interval, self.interval)
            self._wake_event.wait(timeout=wait_secs)
            self._wake_event.clear()
            if self._stop_event.is_set():
                break
            with self._lock:
                paused = self._paused
            if paused:
                continue
            try:
                code_ch = set(self.check_code_changes())
                data_ch = set(self.check_data_changes())
                self.check_git_dirty_changes(suppress_paths=code_ch | data_ch)
            except Exception:
                pass
            now = time.monotonic()
            if now - last_remote_poll >= self.interval:
                last_remote_poll = now
                try:
                    self._poll_once()
                except Exception:
                    pass


def _create_prompt_session():
    if not (sys.stdin.isatty() and sys.stdout.isatty()):
        return None
    try:
        from prompt_toolkit import PromptSession
        return PromptSession()
    except ImportError:
        return None


def _prompt_with_remote_watcher(
    watcher: Optional[RemoteUpdateWatcher],
    session,
    pt_html_prompt: str,
    rich_prompt: str,
) -> str:
    if watcher is not None:
        watcher.flush_pending()

    if session is not None:
        try:
            from prompt_toolkit.formatted_text import HTML
            from prompt_toolkit.patch_stdout import patch_stdout

            print()
            with patch_stdout(raw=True):
                ctx = watcher.idle_prompt(live_print_ready=True) if watcher is not None else contextlib.nullcontext()
                with ctx:
                    return session.prompt(HTML(pt_html_prompt)).strip()
        except ImportError:
            pass

    ctx = watcher.idle_prompt(live_print_ready=False) if watcher is not None else contextlib.nullcontext()
    with ctx:
        val = Prompt.ask(rich_prompt).strip()
    if watcher is not None:
        watcher.flush_pending()
    return val


def _handle_watch_command(watcher: Optional[RemoteUpdateWatcher], arg: str, has_prompt_toolkit: bool) -> None:
    if watcher is None:
        console.print("[yellow]Remote watcher chưa được khởi tạo.[/]")
        return
    sub = (arg or "").strip().lower()
    if not sub or sub == "status":
        mode = "tức thì (prompt_toolkit)" if has_prompt_toolkit else "khi nhấn Enter / xong lệnh (chưa cài prompt_toolkit)"
        state = "[green]ĐANG BẬT[/]" if watcher.is_running else "[yellow]TẠM DỪNG[/]"
        console.print(f"🔔 Remote Watcher: {state} | Chu kỳ: [cyan]{int(watcher.interval)}s[/] | Hiển thị: [dim]{mode}[/]")
        console.print("   [dim]Lệnh nhanh: 'watch now' (kiểm tra ngay), 'watch on/off', 'watch <giây>' (vd: watch 15)[/]")
        return
    if sub in ("off", "pause", "stop"):
        watcher.set_paused(True)
        console.print("[yellow]⏸ Đã tạm dừng kiểm tra remote ngầm (gõ 'watch on' để bật lại).[/]")
    elif sub in ("on", "resume", "start"):
        watcher.set_paused(False)
        console.print(f"[green]▶ Đã bật lại kiểm tra remote ngầm (mỗi {int(watcher.interval)}s).[/]")
    elif sub in ("now", "check", "refresh"):
        with console.status("[dim]Đang kiểm tra remote...[/]", spinner="dots"):
            ev = watcher.check_now()
        if ev:
            watcher.flush_pending()
        else:
            console.print("[green]✔ Chưa phát hiện commit mới nào trên remote.[/]")
    elif sub.isdigit():
        secs = max(5, int(sub))
        watcher.set_interval(secs)
        watcher.set_paused(False)
        console.print(f"[green]✔ Đã đặt chu kỳ kiểm tra remote ngầm: mỗi {secs} giây.[/]")
    else:
        console.print("[dim]Cú pháp: watch [status | now | on | off | <giây>][/]")


# (import_name, pip_spec, description, required, linux_only)
DEPENDENCY_SPECS = (
    ("rich", "rich>=13.0.0", "Hiển thị giao diện CLI, bảng & màu", True, False),
    ("requests", "requests>=2.28.0", "Gọi API LLM & kiểm tra kết nối mạng", True, False),
    ("numpy", "numpy>=1.24.0", "Tính toán vector khoảng cách ở Stage 4", True, False),
    ("pandas", "pandas>=2.0.0", "Xử lý bảng CSV & xuất báo cáo tổng hợp", True, False),
    ("matplotlib", "matplotlib>=3.7.0", "Vẽ biểu đồ Radar & Divergence comparison", True, False),
    ("kaggle", "kaggle>=1.6.0", "Đẩy/kéo job huấn luyện trên Kaggle Cloud", True, False),
    ("six", "six>=1.16.0", "Thư viện phụ trợ của Kaggle CLI", True, False),
    ("tqdm", "tqdm>=4.65.0", "Thanh tiến trình xử lý", True, False),
    ("r2pipe", "r2pipe>=1.9.0", "Phân tích chỉ số binary Radare2 Stage 3 (WSL/Linux)", os.name != "nt", False),
    ("keystone", "keystone-engine", "Biên dịch lại ASM vá ELF cho Phase 1b (bin-llm, WSL/Linux)", False, True),
    ("metame", "metame", "Biến hình mã máy đối chứng Phase 1c·2 (baselines, WSL/Linux)", False, True),
    ("prompt_toolkit", "prompt_toolkit>=3.0.0", "Bật thông báo remote realtime tức thì ngay khi chờ lệnh", False, False),
)


def _installed_pkg_version(pip_spec: str) -> str:
    pkg_name = pip_spec.split(">=", 1)[0].split("==", 1)[0].split("<", 1)[0].strip()
    try:
        return importlib.metadata.version(pkg_name)
    except Exception:
        return "installed"


def inspect_dependencies() -> dict:
    """Check Python package specs and system tools without importing heavy libraries."""
    installed = []
    missing_required = []
    missing_optional = []
    for mod_name, pip_spec, desc, required, linux_only in DEPENDENCY_SPECS:
        if linux_only and os.name == "nt":
            continue
        spec = importlib.util.find_spec(mod_name)
        is_ok = spec is not None
        ver_str = _installed_pkg_version(pip_spec) if is_ok else ""
        if not is_ok and mod_name == "metame" and shutil.which("metame"):
            is_ok = True
            ver_str = "cli"
        item = {
            "module": mod_name,
            "pip_spec": pip_spec,
            "desc": desc,
            "required": required,
            "version": ver_str,
        }
        if is_ok:
            installed.append(item)
        elif required:
            missing_required.append(item)
        else:
            missing_optional.append(item)

    tools_ok = []
    missing_tools = []
    git_ok = bool(_find_git_bin())
    (tools_ok if git_ok else missing_tools).append({"name": "git", "desc": "Kiểm tra remote & đồng bộ GitHub", "required": True})
    if os.name != "nt":
        for tool_bin, desc in (
            ("gcc", "Biên dịch kiểm thử Stage 2 (validate)"),
            ("objdump", "Tháo hợp ngữ ASM cho Phase 1b (bin-llm)"),
            ("r2", "Radare2 phân tích chỉ số Stage 3 (analyze)"),
            ("rasm2", "Dự phòng assemble ASM cho Phase 1b (nếu thiếu keystone)"),
            ("strace", "Theo dõi syscall Stage 3 (analyze)"),
        ):
            t_item = {"name": tool_bin, "desc": desc, "required": False}
            (tools_ok if shutil.which(tool_bin) else missing_tools).append(t_item)

    return {
        "python": sys.executable,
        "installed": installed,
        "missing_required": missing_required,
        "missing_optional": missing_optional,
        "tools_ok": tools_ok,
        "missing_tools": missing_tools,
        "has_missing_pip": bool(missing_required or missing_optional),
        "has_any_issue": bool(missing_required or missing_optional or missing_tools),
    }


def _install_pip_packages(pip_specs: List[str]) -> bool:
    if not pip_specs:
        return True
    cmd = [sys.executable, "-m", "pip", "install", *pip_specs]
    console.print(f"[dim]Đang chạy: {' '.join(cmd)}[/]")
    try:
        res = subprocess.run(cmd, cwd=BASE_DIR, check=False)
    except OSError as exc:
        console.print(f"[bold red]✘ Không thể khởi chạy pip:[/] {exc}")
        return False
    importlib.invalidate_caches()
    if res.returncode == 0:
        console.print("[bold green]✔ Đã cài đặt xong các gói Python còn thiếu![/]")
        return True
    console.print(f"[bold red]✘ pip install kết thúc với mã lỗi {res.returncode}.[/] [dim]Bạn có thể chạy thủ công ngoài terminal.[/]")
    return False


def check_and_offer_dependencies(
    startup: bool = True,
    interactive: bool = True,
    always_show: bool = False,
) -> dict:
    """Detect missing dependencies and offer inline Option-1 pip installation."""
    report = inspect_dependencies()
    if startup and not always_show and not report["has_any_issue"]:
        return report

    missing_all = report["missing_required"] + report["missing_optional"]
    pip_specs = [m["pip_spec"] for m in missing_all]
    req_path = os.path.join(BASE_DIR, "requirements.txt")
    cmd_hint = (
        f'"{report["python"]}" -m pip install ' + " ".join(pip_specs)
        if pip_specs
        else (f'"{report["python"]}" -m pip install -r "{req_path}"' if os.path.exists(req_path) else "")
    )

    tbl = Table(box=box.ROUNDED, header_style="bold cyan", expand=False)
    tbl.add_column("Thành phần", style="bold white")
    tbl.add_column("Mức độ", justify="center")
    tbl.add_column("Trạng thái", justify="center")
    tbl.add_column("Công dụng", style="dim")

    if always_show:
        for item in report["installed"]:
            lvl = "[cyan]Bắt buộc[/]" if item["required"] else "[dim]Tùy chọn[/]"
            tbl.add_row(item["pip_spec"], lvl, f"[green]✔ {item['version']}[/]", item["desc"])
        for tool in report["tools_ok"]:
            lvl = "[cyan]Hệ thống[/]" if tool["required"] else "[dim]Stage Tool[/]"
            tbl.add_row(tool["name"], lvl, "[green]✔ Sẵn sàng[/]", tool["desc"])
    for item in report["missing_required"]:
        tbl.add_row(item["pip_spec"], "[bold red]Bắt buộc[/]", "[bold red]✘ Chưa cài[/]", item["desc"])
    for item in report["missing_optional"]:
        tbl.add_row(item["pip_spec"], "[yellow]Tùy chọn[/]", "[yellow]⚠ Chưa cài[/]", item["desc"])
    for tool in report["missing_tools"]:
        lvl = "[bold red]Hệ thống[/]" if tool["required"] else "[yellow]Stage Tool[/]"
        st_lbl = "[bold red]✘ Thiếu[/]" if tool["required"] else "[yellow]⚠ Chưa cài[/]"
        tbl.add_row(tool["name"], lvl, st_lbl, tool["desc"])

    panel_title = "[bold yellow]⚠ Phát Hiện Thư Viện / Công Cụ Còn Thiếu[/]" if report["has_any_issue"] else "[bold green]✔ Môi Trường Python & Công Cụ Đầy Đủ[/]"
    border = "yellow" if report["has_any_issue"] else "green"
    console.print(Panel(tbl, title=panel_title, border_style=border, box=box.ROUNDED))
    console.print(f"[dim]Python đang dùng:[/] [cyan]{report['python']}[/]")
    if pip_specs:
        console.print(f"[bold cyan]Gợi ý cài nhanh:[/] [white]{cmd_hint}[/]")

    if not pip_specs or not interactive:
        return report
    if startup and not sys.stdin.isatty():
        return report

    try:
        do_install = Confirm.ask(
            f"Cài đặt tự động {len(pip_specs)} gói Python còn thiếu vào môi trường hiện tại ngay bây giờ?",
            default=False,
        )
    except (EOFError, KeyboardInterrupt):
        do_install = False
    if do_install:
        if _install_pip_packages(pip_specs):
            report = inspect_dependencies()
    elif startup:
        console.print("[dim]Đã bỏ qua — CLI vẫn chạy bình thường (gõ 'deps' bất cứ lúc nào để cài sau).[/]")
    return report


def cmd_deps():
    """Inspect environment packages/tools and install missing pip dependencies."""
    render_header()
    console.print(Rule("[bold cyan]Kiểm Tra Thư Viện & Công Cụ Môi Trường[/]", align="left", style="cyan"))
    check_and_offer_dependencies(startup=False, interactive=sys.stdin.isatty(), always_show=True)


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


def sync_kernel_metadata(cfg: dict = None, extra_dataset_sources: Optional[List[str]] = None) -> str:
    """Ensure kernel-metadata.json dynamically matches current Kaggle username, checkpoint dataset, and schema."""
    from manage_kaggle import sync_kernel_metadata as _mk_sync_kernel_metadata
    return _mk_sync_kernel_metadata(cfg=cfg, extra_dataset_sources=extra_dataset_sources)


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


def _safe_model_tag(model: str) -> str:
    """Normalize model identifier into the filename-safe tag used across variants/binaries."""
    return str(model or "").replace(":", "-").replace("/", "_")


def _extract_model_tag_from_name(name: str) -> Optional[str]:
    """Extract sanitized model tag from an LLM variant/binary name, or None for baselines."""
    stem = os.path.basename(name)
    if stem.endswith(".c"):
        stem = stem[:-2]
    parts = stem.split("__")
    if len(parts) >= 4 and parts[1] == "binllm":
        return parts[2]
    if len(parts) >= 4 and parts[1] not in ("compiler", "metame", "ORIGINAL") and parts[2].startswith("f"):
        return parts[1]
    return None


def _row_matches_model(row: dict, model: str, safe_tag: str) -> bool:
    """Return True if a CSV/JSONL row belongs to the given LLM model."""
    row_model = row.get("model")
    if row_model:
        rm_str = str(row_model)
        if rm_str == model:
            return True
        if safe_tag and _safe_model_tag(rm_str) == safe_tag:
            return True
        return False
    name = row.get("binary") or row.get("sample") or ""
    return bool(safe_tag) and f"__{safe_tag}__" in name


def _format_phase2_status(check_rows: List[dict], test_rows: List[dict], comp_rows: List[dict], unvalidated_cnt: int = 0, total_items: int = 0, empty_label: str = "[yellow]PENDING[/]") -> str:
    """Format Phase 2 validation status badge from checklist/test/compile rows."""
    if unvalidated_cnt > 0 and check_rows:
        return f"[bold yellow]NEEDS VALIDATE (+{unvalidated_cnt} new)[/]"
    if check_rows:
        ret_n = sum(1 for r in check_rows if r.get("c5_gate") == "RETAIN")
        noop_n = sum(1 for r in check_rows if r.get("c5_gate") == "RETAIN (No-Op)")
        drop_n = sum(1 for r in check_rows if r.get("c5_gate") == "DROP")
        if drop_n == 0 and (ret_n + noop_n) > 0:
            return f"[bold green]RETAIN {ret_n + noop_n}/{len(check_rows)}[/]" + (f" [dim]({noop_n} no-op)[/]" if noop_n else "")
        if (ret_n + noop_n) > 0:
            return f"[cyan]RETAIN {ret_n + noop_n} | [red]DROP {drop_n}[/]"
        return f"[bold red]ALL DROPPED ({drop_n})[/]"
    if test_rows:
        pass_n = sum(1 for r in test_rows if r.get("status") == "pass")
        return f"[cyan]TESTED ({pass_n}/{len(test_rows)} pass)[/]"
    if comp_rows:
        ok_c = sum(1 for r in comp_rows if r.get("status") == "ok")
        return f"[yellow]COMPILED ({ok_c}/{len(comp_rows)})[/]"
    if total_items > 0:
        return f"[bold yellow]NEEDS VALIDATE ({total_items})[/]"
    return empty_label


def _analyze_pipeline_sync_and_coverage(
    cfg: dict,
    variant_files: List[str],
    binary_files: List[str],
    trad_rows: List[dict],
    check_rows: List[dict],
    metric_rows: List[dict],
    strace_rows: List[dict],
    eval_rows: List[dict],
) -> dict:
    """Compute per-source/profile coverage and exact downstream sync steps (2 -> 3 -> 4) needed."""
    benchmarks = _get_benchmark_sources()
    all_stems = [bm["stem"] for bm in benchmarks]
    cur_model = str(cfg.get("model") or "")
    cur_tag = _safe_model_tag(cur_model)
    cur_prof = str(cfg.get("prompt_profile") or "codegenome")

    cur_var_files = [v for v in variant_files if _extract_model_tag_from_name(v) == cur_tag]
    cur_var_stems = {os.path.basename(v).split("__")[0] for v in cur_var_files}
    missing_1a_stems = [s for s in all_stems if s not in cur_var_stems] if cur_var_files else list(all_stems)

    has_cg_1a = any("__cot.c" not in os.path.basename(v) for v in cur_var_files)
    has_cot_1a = any("__cot.c" in os.path.basename(v) for v in cur_var_files)
    if not cur_var_files:
        has_cur_prof_1a = False
        missing_profs_1a = ["codegenome", "cot_strict"] if cur_prof == "both" else [cur_prof]
    elif cur_prof == "both":
        missing_profs_1a = [p for p, ok in (("codegenome", has_cg_1a), ("cot_strict", has_cot_1a)) if not ok]
        has_cur_prof_1a = (len(missing_profs_1a) == 0)
    elif cur_prof == "cot_strict":
        has_cur_prof_1a = has_cot_1a
        missing_profs_1a = [] if has_cot_1a else ["cot_strict"]
    else:
        has_cur_prof_1a = has_cg_1a
        missing_profs_1a = [] if has_cg_1a else ["codegenome"]

    missing_orig_stems = [bm["stem"] for bm in benchmarks if not bm["has_orig"]]
    trad_stems = {str(r.get("source") or "") for r in trad_rows if r.get("source")}
    missing_trad_stems = [s for s in all_stems if s not in trad_stems] if trad_rows else list(all_stems)

    bin_names = [os.path.basename(b) for b in binary_files]
    checked_samples = {r.get("sample", "") for r in check_rows}
    unvalidated_vars = [v for v in variant_files if os.path.basename(v)[:-2] not in checked_samples]
    unvalidated_bins = [
        b for b in bin_names
        if ("__ORIGINAL" not in b) and (b not in checked_samples) and (b[:-4] not in checked_samples)
    ]

    retained_samples = {r.get("sample", "") for r in check_rows if str(r.get("c5_gate", "")).startswith("RETAIN")}
    metric_bins = {r.get("binary", "") for r in metric_rows}
    strace_bins = {r.get("binary", "") for r in strace_rows}
    eval_bins = {r.get("binary", "") for r in eval_rows}

    unanalyzed_retained = sorted((retained_samples - metric_bins) | (retained_samples - strace_bins))
    unevaluated_metrics = sorted(metric_bins - eval_bins)
    stale_s4_reason = _check_stage4_staleness()

    has_non_orig_bins = any("__ORIGINAL" not in b for b in bin_names)
    if unvalidated_vars or unvalidated_bins or (not check_rows and (variant_files or has_non_orig_bins)):
        needed_steps = ["4 (validate)", "5 (analyze)", "6 (evaluate)"]
    elif unanalyzed_retained or (retained_samples and (not metric_rows or not strace_rows)):
        needed_steps = ["5 (analyze)", "6 (evaluate)"]
    elif unevaluated_metrics or stale_s4_reason or (metric_rows and not eval_rows):
        needed_steps = ["6 (evaluate)"]
    else:
        needed_steps = []

    return {
        "benchmarks": benchmarks,
        "all_stems": all_stems,
        "cur_model": cur_model,
        "cur_tag": cur_tag,
        "cur_prof": cur_prof,
        "cur_var_files": cur_var_files,
        "missing_1a_stems": missing_1a_stems,
        "has_cur_prof_1a": has_cur_prof_1a,
        "missing_profs_1a": missing_profs_1a,
        "missing_orig_stems": missing_orig_stems,
        "missing_trad_stems": missing_trad_stems,
        "unvalidated_vars": unvalidated_vars,
        "unvalidated_bins": unvalidated_bins,
        "unanalyzed_retained": unanalyzed_retained,
        "unevaluated_metrics": unevaluated_metrics,
        "stale_s4_reason": stale_s4_reason,
        "needed_steps": needed_steps,
    }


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
    if p_prof == "both":
        p_label = "[bold green]both[/] [dim](codegenome + cot_strict)[/]"
    elif p_prof == "cot_strict":
        p_label = "[magenta]cot_strict[/] [dim](Paper CoT + Strict C99)[/]"
    else:
        p_label = "[cyan]codegenome[/] [dim](Repo 5-Focus)[/]"
    info_table.add_row("Default Prompt", p_label)

    # Git commit identity & latest commit visibility
    git_id = _get_git_identity_info(cfg)
    if git_id["is_git_repo"]:
        id_str = f"{git_id['effective_name'] or '(unset)'} <{git_id['effective_email'] or '(unset)'}> ({git_id['scope']})"
        gh_tag = f" | gh: [cyan]{git_id['gh_active_user']}[/]" if git_id["gh_active_user"] else ""
        if git_id["mismatch_reasons"]:
            info_table.add_row("Git Commit Identity", f"[bold yellow]⚠ {id_str}[/]{gh_tag}\n[red]{'; '.join(git_id['mismatch_reasons'])}[/]")
        else:
            info_table.add_row("Git Commit Identity", f"[bold green]✔ {id_str}[/]{gh_tag}")
        if git_id["last_hash"]:
            last_email_tag = f"<{git_id['last_author_email']}>" if git_id["last_author_email"] else ""
            git_bin_st = git_id.get("git_bin")
            dirty_tag = ""
            if git_bin_st:
                st_p = _run_git(git_bin_st, ["status", "--porcelain", "-uall"], timeout=5)
                d_cnt = len([ln for ln in st_p.stdout.splitlines() if ln.strip()]) if st_p.returncode == 0 else 0
                up_p = _run_git(git_bin_st, ["rev-list", "--count", "@{u}..HEAD"], timeout=5)
                u_cnt = int(up_p.stdout.strip()) if up_p.returncode == 0 and up_p.stdout.strip().isdigit() else 0
                dirty_tag = f" [yellow]({d_cnt} dirty)[/]" if d_cnt else " [green](sạch)[/]"
                if u_cnt:
                    dirty_tag += f" [magenta]({u_cnt} chưa push)[/]"
            info_table.add_row(
                "Last Git Commit",
                f"[cyan]{git_id['last_hash']}[/] · [white]{git_id['last_author_name']}[/] [dim]{last_email_tag}[/] — [dim]{git_id['last_subject'][:52]}[/]{dirty_tag}",
            )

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

    sync_diag = _analyze_pipeline_sync_and_coverage(
        cfg=cfg,
        variant_files=variant_files,
        binary_files=binary_files,
        trad_rows=trad_rows,
        check_rows=check_rows,
        metric_rows=metric_rows,
        strace_rows=strace_rows,
        eval_rows=eval_rows,
    )
    cur_model = sync_diag["cur_model"]
    cur_tag = sync_diag["cur_tag"]
    cur_prof = sync_diag["cur_prof"]
    short_model = cur_model if len(cur_model) <= 24 else cur_model[:21] + "..."

    cur_var_files = sync_diag["cur_var_files"]
    cur_bin_files = [b for b in binary_files if _extract_model_tag_from_name(b) == cur_tag]
    cur_binllm_bins = [b for b in cur_bin_files if "__binllm__" in os.path.basename(b)]

    pending_kaggle = load_pending_job()
    pending_local_1a = load_local_api_1a_pending()
    pending_local_1b = load_local_binllm_pending()
    k_active = bool(pending_kaggle and pending_kaggle.get("status") in ("awaiting_pull", "running", "partial"))
    k_mode = (pending_kaggle or {}).get("mode", "source_gen")
    k_model_match = bool(pending_kaggle and pending_kaggle.get("model") == cur_model)

    cur_binllm_rows = [r for r in binllm_rows if _row_matches_model(r, cur_model, cur_tag)]
    cur_comp_rows = [r for r in comp_rows if _row_matches_model(r, cur_model, cur_tag)]
    cur_test_rows = [r for r in test_rows if _row_matches_model(r, cur_model, cur_tag)]
    cur_check_rows = [r for r in check_rows if _row_matches_model(r, cur_model, cur_tag)]
    cur_metric_rows = [r for r in metric_rows if _row_matches_model(r, cur_model, cur_tag)]
    cur_strace_rows = [r for r in strace_rows if _row_matches_model(r, cur_model, cur_tag)]
    cur_eval_rows = [r for r in eval_rows if _row_matches_model(r, cur_model, cur_tag)]

    pipe_table = Table(box=box.ROUNDED, header_style="bold cyan", border_style="dim", expand=True)
    pipe_table.add_column("Pipeline Step", style="bold white", width=22)
    pipe_table.add_column("Method & Tools", style="cyan", width=27)
    pipe_table.add_column(f"Active ({short_model})", justify="center", width=25)
    pipe_table.add_column("All on Disk (Total)", justify="center", width=24)

    # Phase 1a: LLM Source Generation
    if k_active and k_mode != "binary_llm" and k_model_match:
        st1a_cur = f"[bold yellow]KAGGLE ({pending_kaggle.get('status')})[/]"
    elif pending_local_1a and pending_local_1a.get("model") == cur_model:
        tot_1a = pending_local_1a.get("total_tasks", "?")
        st1a_cur = f"[bold yellow]PAUSED ({len(cur_var_files)}/{tot_1a} .c)[/]"
    elif cur_var_files:
        if sync_diag["missing_1a_stems"]:
            st1a_cur = f"[bold yellow]PARTIAL ({len(cur_var_files)} .c | +{len(sync_diag['missing_1a_stems'])} src)[/]"
        elif not sync_diag["has_cur_prof_1a"]:
            miss_p_txt = ", ".join(sync_diag.get("missing_profs_1a") or [cur_prof])
            st1a_cur = f"[bold yellow]DONE ({len(cur_var_files)} .c | thiếu {miss_p_txt})[/]"
        else:
            st1a_cur = f"[bold green]DONE ({len(cur_var_files)} .c)[/]"
    else:
        st1a_cur = "[dim]NOT RUN (0 .c)[/]"
    st1a = f"[bold green]DONE ({n_var} .c)[/]" if n_var > 0 else "[dim]NOT RUN[/]"
    pipe_table.add_row(
        "1a · generate (LLM Src)",
        "LLM 5-Focus / Dual Profile",
        st1a_cur,
        st1a
    )

    # Phase 1b: Binary-Level LLM Mutation
    if k_active and k_mode == "binary_llm" and k_model_match:
        st1b_cur = f"[bold yellow]KAGGLE ({pending_kaggle.get('status')})[/]"
    elif pending_local_1b and pending_local_1b.get("model") == cur_model:
        tot_1b = pending_local_1b.get("total_tasks", "?")
        st1b_cur = f"[bold yellow]PAUSED ({len(cur_binllm_rows)}/{tot_1b})[/]"
    elif cur_binllm_rows:
        bl_cur_ok = sum(1 for r in cur_binllm_rows if r.get("success"))
        st1b_cur = f"[bold green]PATCHED ({bl_cur_ok}/{len(cur_binllm_rows)})[/]" if bl_cur_ok > 0 else f"[yellow]0 PATCHED ({len(cur_binllm_rows)} tried)[/]"
    elif cur_binllm_bins:
        st1b_cur = f"[bold green]BUILT ({len(cur_binllm_bins)} bins)[/]"
    else:
        st1b_cur = "[dim]NOT RUN[/]"

    if binllm_rows:
        bl_ok = sum(1 for r in binllm_rows if r.get("success"))
        st1b = f"[bold green]PATCHED ({bl_ok}/{len(binllm_rows)})[/]" if bl_ok > 0 else f"[yellow]0 PATCHED ({len(binllm_rows)} tried)[/]"
    elif n_binllm_bin > 0:
        st1b = f"[bold green]BUILT ({n_binllm_bin} bins)[/]"
    else:
        st1b = "[dim]NOT RUN[/]"
    pipe_table.add_row(
        "1b · bin-llm (ASM Patch)",
        "objdump + LLM + Keystone",
        st1b_cur,
        st1b
    )

    # Phase 1c: Traditional Baselines
    if trad_rows:
        tr_ok = sum(1 for r in trad_rows if r.get("status") == "ok")
        tr_tot = len(trad_rows)
        if sync_diag["missing_orig_stems"] or sync_diag["missing_trad_stems"]:
            miss_n = max(len(sync_diag["missing_orig_stems"]), len(sync_diag["missing_trad_stems"]))
            st1c = f"[bold yellow]PARTIAL ({tr_ok}/{tr_tot} | +{miss_n} src)[/]"
        else:
            st1c = f"[bold green]BUILT ({tr_ok}/{tr_tot} ok)[/]" if tr_ok == tr_tot else f"[yellow]PARTIAL ({tr_ok}/{tr_tot} ok)[/]"
    elif (n_comp_flag + n_metame) > 0:
        st1c = f"[bold green]BUILT ({n_comp_flag + n_metame} bins)[/]"
    else:
        st1c = "[dim]NOT RUN[/]"
    pipe_table.add_row(
        "1c · baselines (Trad.)",
        "GCC Flags (-O0..Os) + MetaMe",
        "[dim](shared baseline)[/]",
        st1c
    )

    # Phase 2: Validation & Gate
    all_checked_samples = {r.get("sample", "") for r in check_rows}
    all_unval_cnt = sum(1 for v in variant_files if os.path.basename(v)[:-2] not in all_checked_samples) + sum(
        1 for b in bin_names if ("__ORIGINAL" not in b) and (b not in all_checked_samples) and (b[:-4] not in all_checked_samples)
    )
    cur_checked_samples = {r.get("sample", "") for r in cur_check_rows}
    cur_unval_cnt = sum(1 for v in cur_var_files if os.path.basename(v)[:-2] not in cur_checked_samples) + sum(
        1 for b in cur_bin_files
        if (os.path.basename(b) not in cur_checked_samples) and (os.path.basename(b)[:-4] not in cur_checked_samples)
    )
    st2_cur = _format_phase2_status(
        cur_check_rows,
        cur_test_rows,
        cur_comp_rows,
        unvalidated_cnt=cur_unval_cnt,
        total_items=len(cur_var_files) + len(cur_bin_files),
        empty_label="[dim]NOT RUN[/]",
    )
    st2 = _format_phase2_status(
        check_rows,
        test_rows,
        comp_rows,
        unvalidated_cnt=all_unval_cnt,
        total_items=n_var + n_bin,
        empty_label="[yellow]PENDING[/]",
    )
    pipe_table.add_row(
        "2  · validate (Gate)",
        "GCC -O2, Tests & C1..C5",
        st2_cur,
        st2
    )

    # Phase 3: Static & Dynamic Analysis
    cur_retained_set = {r.get("sample", "") for r in cur_check_rows if str(r.get("c5_gate", "")).startswith("RETAIN")}
    cur_metric_set = {r.get("binary", "") for r in cur_metric_rows}
    cur_strace_set = {r.get("binary", "") for r in cur_strace_rows}
    cur_missing_r2 = len(cur_retained_set - cur_metric_set)
    cur_missing_st = len(cur_retained_set - cur_strace_set)
    if cur_retained_set and (cur_missing_r2 > 0 or cur_missing_st > 0):
        if not cur_metric_rows and not cur_strace_rows:
            st3_cur = f"[bold yellow]NEEDS ANALYZE ({len(cur_retained_set)})[/]"
        else:
            st3_cur = f"[bold yellow]PARTIAL ({len(cur_retained_set & cur_metric_set)}/{len(cur_retained_set)})[/]"
    elif cur_metric_rows and cur_strace_rows:
        st3_cur = f"[bold green]EXTRACTED ({len(cur_metric_rows)} r2 / {len(cur_strace_rows)} st)[/]"
    elif cur_metric_rows or cur_strace_rows:
        st3_cur = f"[yellow]PARTIAL ({len(cur_metric_rows)} r2 / {len(cur_strace_rows)} st)[/]"
    else:
        st3_cur = "[dim]NOT RUN[/]"

    all_retained_set = {r.get("sample", "") for r in check_rows if str(r.get("c5_gate", "")).startswith("RETAIN")}
    all_metric_set = {r.get("binary", "") for r in metric_rows}
    all_strace_set = {r.get("binary", "") for r in strace_rows}
    if all_retained_set and ((all_retained_set - all_metric_set) or (all_retained_set - all_strace_set)):
        done_cnt = len(all_retained_set & all_metric_set & all_strace_set)
        st3 = f"[bold yellow]NEEDS ANALYZE ({done_cnt}/{len(all_retained_set)})[/]"
    elif metric_rows and strace_rows:
        st3 = f"[bold green]EXTRACTED ({len(metric_rows)} r2 / {len(strace_rows)} st)[/]"
    elif metric_rows or strace_rows:
        st3 = f"[yellow]PARTIAL ({len(metric_rows)} r2 / {len(strace_rows)} st)[/]"
    else:
        st3 = "[yellow]PENDING[/]"
    pipe_table.add_row(
        "3  · analyze (Metrics)",
        "Radare2 (m1..m8) + strace",
        st3_cur,
        st3
    )

    # Phase 4: Evaluation & Reporting
    stale_s4_reason = _check_stage4_staleness()
    cur_eval_set = {r.get("binary", "") for r in cur_eval_rows}
    if cur_metric_rows:
        if stale_s4_reason or (cur_metric_set - cur_eval_set):
            st4_cur = "[bold yellow]↻ NEEDS EVALUATE[/]"
        elif cur_eval_rows:
            st4_cur = f"[bold green]READY ({len(cur_eval_rows)} rows)[/]"
        else:
            st4_cur = "[bold yellow]PENDING[/]"
    else:
        st4_cur = "[dim]NOT RUN[/]"

    if stale_s4_reason:
        st4 = "[bold yellow]↻ STALE (CHẠY LẠI)[/]"
    elif has_summary and eval_rows:
        st4 = f"[bold green]READY ({len(eval_rows)} rows)[/]"
    elif has_summary or dist_rows or yara_rows:
        st4 = "[yellow]PARTIAL[/]"
    else:
        st4 = "[yellow]PENDING[/]"
    pipe_table.add_row(
        "4  · evaluate (Report)",
        "Euclidean, Charts & YARA",
        st4_cur,
        st4
    )

    console.print(Panel(pipe_table, title="[bold]Current Research Pipeline (Coppolino et al., KBS 2026)[/]", box=box.ROUNDED, border_style="cyan"))

    # Per-Model Progress Breakdown (so switching models in config.json remains transparent)
    model_tags = {}
    for m_row in metric_rows + eval_rows:
        m_name = m_row.get("model")
        m_type = m_row.get("type")
        if m_name and m_type in ("LLM", "BINARY_LLM"):
            model_tags[_safe_model_tag(m_name)] = m_name
    for p in variant_files + binary_files:
        tag = _extract_model_tag_from_name(p)
        if tag and tag not in model_tags:
            model_tags[tag] = tag
    if cur_tag and cur_tag not in model_tags:
        model_tags[cur_tag] = cur_model
    elif cur_tag:
        model_tags[cur_tag] = cur_model

    if model_tags:
        m_tbl = Table(box=box.SIMPLE, header_style="bold dim cyan", padding=(0, 1), expand=True)
        m_tbl.add_column("Model", style="bold white", no_wrap=True)
        m_tbl.add_column("1a (.c)", justify="right")
        m_tbl.add_column("Bins", justify="right")
        m_tbl.add_column("2 · RETAIN", justify="right")
        m_tbl.add_column("3 · R2/Strace", justify="right")
        m_tbl.add_column("4 · Eval", justify="right")
        ordered_tags = ([cur_tag] if cur_tag in model_tags else []) + sorted(t for t in model_tags if t != cur_tag)
        for tag in ordered_tags:
            disp_name = model_tags[tag]
            is_active = (tag == cur_tag)
            lbl = f"[bold yellow]{disp_name}[/] [bold magenta](ACTIVE)[/]" if is_active else f"[cyan]{disp_name}[/]"
            c_cnt = sum(1 for v in variant_files if _extract_model_tag_from_name(v) == tag)
            b_cnt = sum(1 for b in binary_files if _extract_model_tag_from_name(b) == tag)
            r_cnt = sum(1 for r in check_rows if _row_matches_model(r, disp_name, tag) and str(r.get("c5_gate", "")).startswith("RETAIN"))
            m_cnt = sum(1 for r in metric_rows if _row_matches_model(r, disp_name, tag))
            s_cnt = sum(1 for r in strace_rows if _row_matches_model(r, disp_name, tag))
            e_cnt = sum(1 for r in eval_rows if _row_matches_model(r, disp_name, tag))
            m_tbl.add_row(
                lbl,
                f"[green]{c_cnt}[/]" if c_cnt else "[dim]0[/]",
                f"[green]{b_cnt}[/]" if b_cnt else "[dim]0[/]",
                f"[green]{r_cnt}[/]" if r_cnt else "[dim]0[/]",
                f"[green]{m_cnt}/{s_cnt}[/]" if (m_cnt or s_cnt) else "[dim]0/0[/]",
                f"[green]{e_cnt}[/]" if e_cnt else "[dim]0[/]",
            )
        console.print(Panel(m_tbl, title="[bold]Per-Model Progress Breakdown[/]", box=box.ROUNDED, border_style="dim"))

    snapshots = _discover_report_snapshots()
    if snapshots:
        s_tbl = Table(box=box.SIMPLE, header_style="bold dim cyan", padding=(0, 1), expand=True)
        s_tbl.add_column("STT", style="bold yellow", justify="center", width=4)
        s_tbl.add_column("Snapshot", style="bold white", no_wrap=True)
        s_tbl.add_column("LLM Models", style="cyan")
        s_tbl.add_column("Branches", style="white", no_wrap=True)
        s_tbl.add_column("Mẫu", justify="right", width=5)
        s_tbl.add_column("Code .c", justify="right", width=7)
        for idx, s in enumerate(snapshots, 1):
            s_models = s.get("models") or []
            s_methods = s.get("methods") or []
            llm_models_dedup = {}
            for m in s_models:
                ms = str(m)
                if ms == "MetaMe" or ms.startswith("gcc-"):
                    continue
                tag_k = _safe_model_tag(ms)
                # Prefer canonical slash/colon model name over underscore tag when both appear
                if tag_k not in llm_models_dedup or ("/" in ms or ":" in ms):
                    llm_models_dedup[tag_k] = ms
            is_cur_snap = any(
                m == cur_model or (cur_tag and _safe_model_tag(str(m)) == cur_tag)
                for m in s_models
            )
            tag_lbl = " [bold magenta](MATCH ACTIVE)[/]" if is_cur_snap else ""
            b_tags = []
            if "LLM" in s_methods:
                b_tags.append("1a")
            if "BINARY_LLM" in s_methods:
                b_tags.append("1b")
            elif is_cur_snap:
                b_tags.append("[yellow]thiếu 1b[/]")
            if "COMPILER_FLAG" in s_methods or "METAME" in s_methods:
                b_tags.append("1c")
            s_tbl.add_row(
                str(idx),
                f"{s['archive']}{tag_lbl}",
                ", ".join(llm_models_dedup.values()) or "-",
                " + ".join(b_tags) if b_tags else (", ".join(s_methods) or "-"),
                str(s.get("rows_non_orig", 0)),
                str(s.get("variants_count", 0)) if s.get("variants_count", 0) > 0 else "-",
            )
        console.print(Panel(
            s_tbl,
            title="[bold]Archive Snapshots Saved on Disk[/]",
            box=box.ROUNDED,
            border_style="dim",
        ))

    sync_notes = []
    if not sync_diag["cur_var_files"]:
        if cfg.get("engine") == "kaggle_gpu":
            sync_notes.append(
                f"• [bold yellow]Workspace hiện tại chưa có biến thể 1a cho {cur_model}[/] ➔ "
                f"gõ [bold green]r (resume)[/] để kiểm tra & kéo Checkpoint từ Kaggle (nếu từng chạy), "
                f"hoặc chạy [bold cyan]3a[/] / [bold cyan]3b[/]."
            )
        else:
            sync_notes.append(f"• [bold yellow]Model {cur_model}[/] chưa có biến thể 1a nào ➔ chạy [bold cyan]3a (generate)[/] để sinh.")
    else:
        if sync_diag["missing_1a_stems"]:
            sync_notes.append(f"• [bold yellow]Data mới trong source/[/] chưa có 1a cho {cur_model}: [cyan]{', '.join(sync_diag['missing_1a_stems'])}[/] ➔ chạy [bold cyan]3a[/].")
        if not sync_diag["has_cur_prof_1a"]:
            miss_p_txt = ", ".join(sync_diag.get("missing_profs_1a") or [cur_prof])
            sync_notes.append(f"• [bold yellow]Profile '{miss_p_txt}'[/] chưa sinh cho {cur_model} ➔ chạy [bold cyan]3a[/] với profile [magenta]{miss_p_txt}[/].")
    if sync_diag["missing_orig_stems"]:
        sync_notes.append(f"• [bold yellow]Data mới chưa có baseline 1c (__ORIGINAL):[/] [cyan]{', '.join(sync_diag['missing_orig_stems'])}[/] ➔ chạy [bold cyan]3c (baselines)[/].")
    if sync_diag["needed_steps"]:
        reasons = []
        if sync_diag["unvalidated_vars"] or sync_diag["unvalidated_bins"]:
            reasons.append(f"{len(sync_diag['unvalidated_vars'])} .c / {len(sync_diag['unvalidated_bins'])} bin mới chưa validate")
        if sync_diag["unanalyzed_retained"]:
            reasons.append(f"{len(sync_diag['unanalyzed_retained'])} mẫu RETAIN chưa analyze")
        if sync_diag["unevaluated_metrics"]:
            reasons.append(f"{len(sync_diag['unevaluated_metrics'])} mẫu đã analyze chưa vào report")
        if sync_diag["stale_s4_reason"]:
            reasons.append(sync_diag["stale_s4_reason"])
        sync_notes.append(
            f"• [bold yellow]Cần chạy tiếp các giai đoạn sau:[/] {' ; '.join(reasons)}\n"
            f"  ➔ Gõ [bold cyan]{' ➔ '.join(sync_diag['needed_steps'])}[/] (hoặc [bold green]r (resume)[/] để tự nối tiếp)."
        )

    if sync_notes:
        console.print(Panel("\n".join(sync_notes), title="[bold yellow]Trạng Thái Đồng Bộ & Việc Cần Chạy Tiếp[/]", border_style="yellow", box=box.ROUNDED))
    else:
        console.print("[dim green]✔ Pipeline & dữ liệu trên đĩa đang đồng bộ tới Stage 4 (không cần chạy lại Stage 2–4 trừ khi bạn chạy thêm 1a/1b/1c hoặc thêm file mới vào source/).[/]")
    console.print(
        f"[dim]Binaries on disk ([bold white]{n_bin}[/]): "
        f"ORIGINAL=[cyan]{n_orig}[/] | LLM_SRC=[cyan]{n_llmsrc_bin}[/] | BIN_LLM=[cyan]{n_binllm_bin}[/] | "
        f"COMPILER_FLAG=[cyan]{n_comp_flag}[/] | METAME=[cyan]{n_metame}[/][/]"
    )
    console.print("[dim]Lệnh hữu ích: [bold cyan]flow[/] (sơ đồ & cơ chế paper) | [bold cyan]bm[/] (dữ liệu benchmark) | [bold cyan]inspect[/] (soi từng mẫu) | [bold cyan]report[/] (báo cáo) | [bold cyan]clean[/][/]\n")


def _format_model_price(m: dict) -> str:
    """Format per-token pricing into $/1M tokens for display."""
    p_raw = m.get("prompt_price")
    c_raw = m.get("completion_price")
    if p_raw is None and c_raw is None:
        return "-"
    try:
        p_val = float(p_raw) if p_raw is not None else -1.0
        c_val = float(c_raw) if c_raw is not None else -1.0
        if p_val == 0.0 and c_val == 0.0:
            return "[bold green]FREE[/]"
        if p_val < 0 or c_val < 0:
            return "variable"
        return f"${p_val * 1_000_000:.2f} / ${c_val * 1_000_000:.2f}"
    except Exception:
        return "-"


def _render_model_list_table(models: list, title: str = "Models", show_pricing: bool = True):
    """Display fetched/suggested models in a numbered Rich table."""
    tbl = Table(title=title, box=box.ROUNDED)
    tbl.add_column("#", style="bold cyan", justify="right", width=4)
    tbl.add_column("Model ID", style="bold yellow")
    tbl.add_column("Name", style="white")
    tbl.add_column("Context", justify="right", style="cyan")
    if show_pricing:
        tbl.add_column("Price $/1M (In/Out)", justify="right", style="magenta")
    for idx, m in enumerate(models, 1):
        ctx = str(m.get("context_length") or "-")
        row = [str(idx), str(m.get("id") or ""), str(m.get("name") or "")[:40], ctx]
        if show_pricing:
            row.append(_format_model_price(m))
        tbl.add_row(*row)
    console.print(tbl)


def _format_model_meta_line(m: Optional[dict]) -> str:
    """Summarize context length and pricing if model metadata is present."""
    if not m:
        return ""
    parts = []
    if m.get("context_length"):
        parts.append(f"ctx={m['context_length']}")
    price_str = _format_model_price(m)
    if price_str and price_str != "-":
        parts.append(f"price={price_str}")
    return f" ([dim]{', '.join(parts)}[/])" if parts else ""


def _prompt_commercial_model_selection(
    provider: str,
    api_key: str,
    default_model: str,
    offer_live_probe: bool = True,
) -> Optional[str]:
    """
    Prompt for a Commercial API model with catalog lookup, interactive search,
    existence validation, and optional live inference ping.
    Returns selected model string, or None if cancelled.
    """
    from src.stage1_generator.llm_client import (
        fetch_provider_models,
        search_provider_models,
        check_model_exists,
        preflight_commercial_model,
    )

    cached_models = None
    last_listed = []
    console.print(
        f"\n[dim]Mẹo: Nhập trực tiếp Model ID, hoặc gõ [bold cyan]list[/] / [bold cyan]search <từ khóa>[/] "
        f"(vd: [yellow]search qwen[/], [yellow]search claude[/], [yellow]search free[/]) để tra cứu trên {provider.upper()}.[/]"
    )

    while True:
        prompt_label = "Model Identifier ([dim]hoặc list / search <kw> / số # / back[/])"
        raw_in = Prompt.ask(prompt_label, default=default_model).strip()
        low = raw_in.lower()

        if low in ["back", "b", "cancel"]:
            return None

        if low == "list" or low.startswith("search"):
            query = "" if low == "list" else raw_in[6:].strip()
            if cached_models is None:
                with console.status(f"[bold cyan]Đang tải danh sách model từ {provider.upper()}...", spinner="dots"):
                    cat = fetch_provider_models(provider, api_key=api_key)
                if not cat.get("ok"):
                    console.print(f"[bold red]✘ Không tải được danh sách model:[/] {cat.get('error')}")
                    continue
                cached_models = cat.get("models", [])
                console.print(f"[green]✔ Đã tải {len(cached_models)} models từ {provider.upper()}.[/]")

            last_listed = search_provider_models(cached_models, query=query, limit=25)
            if not last_listed:
                console.print(f"[yellow]Không tìm thấy model nào khớp '{query}'.[/]")
                continue
            title = f"{provider.upper()} Models" + (f" (filter: '{query}')" if query else " (top 25)")
            _render_model_list_table(last_listed, title=title, show_pricing=(provider == "openrouter"))
            console.print("[dim]Nhập số [bold cyan]#[/] để chọn từ bảng trên, hoặc nhập Model ID / search tiếp.[/]")
            continue

        if raw_in.isdigit() and last_listed:
            idx = int(raw_in)
            if 1 <= idx <= len(last_listed):
                chosen_m = last_listed[idx - 1]["id"]
                console.print(f"[cyan]Đã chọn từ bảng:[/] [bold yellow]{chosen_m}[/]")
            else:
                console.print(f"[red]Số # không hợp lệ (1..{len(last_listed)}).[/]")
                continue
        else:
            chosen_m = raw_in

        if not chosen_m:
            console.print("[red]Tên model không được để trống.[/]")
            continue

        # Check existence in catalog (reuse cached_models if already fetched)
        if cached_models is not None:
            by_id = {m["id"]: m for m in cached_models}
            if chosen_m in by_id:
                chk = {"exists": True, "model_info": by_id[chosen_m], "suggestions": [], "total_models": len(cached_models), "error": ""}
            else:
                chk = {
                    "exists": False,
                    "model_info": None,
                    "suggestions": search_provider_models(cached_models, chosen_m, limit=8),
                    "total_models": len(cached_models),
                    "error": f"Model '{chosen_m}' không tồn tại trong danh sách {len(cached_models)} model của {provider.upper()}.",
                }
        else:
            with console.status(f"[bold cyan]Đang kiểm tra '{chosen_m}' trên {provider.upper()}...", spinner="dots"):
                chk = check_model_exists(provider, chosen_m, api_key=api_key)

        if chk.get("exists") is True:
            console.print(f"[bold green]✔ Model hợp lệ trên {provider.upper()}:[/] [yellow]{chosen_m}[/]{_format_model_meta_line(chk.get('model_info'))}")
        elif chk.get("exists") is False:
            console.print(f"[bold red]✘ {chk.get('error')}[/]")
            sugs = chk.get("suggestions") or []
            if sugs:
                last_listed = sugs
                _render_model_list_table(sugs, title=f"Gợi ý model gần giống trên {provider.upper()}", show_pricing=(provider == "openrouter"))
                console.print("[dim]Bạn có thể nhập số [bold cyan]#[/] ở bảng gợi ý, nhập tên khác, hoặc xác nhận giữ nguyên.[/]")
            if not Confirm.ask(f"Model '{chosen_m}' chưa có trong catalog. Bạn vẫn muốn giữ tên này?", default=False):
                continue
        else:
            console.print(f"[yellow]⚠ Không thể kiểm tra catalog online ({chk.get('error', 'unknown')}).[/]")

        if offer_live_probe and api_key:
            if Confirm.ask("Gửi 1 request test nhẹ để kiểm tra model + API key gọi được ngay?", default=True):
                with console.status(f"[bold magenta]Đang gọi thử {provider.upper()} ({chosen_m})...", spinner="dots"):
                    probe = preflight_commercial_model(provider, chosen_m, api_key, run_inference_probe=True)
                if probe.get("ok"):
                    console.print(
                        f"[bold green]✔ Gọi thử thành công![/] Latency: [cyan]{probe.get('probe_latency')}s[/] | "
                        f"Reply: [dim]{probe.get('probe_reply') or '(empty)'}[/]"
                    )
                else:
                    console.print(f"[bold red]✘ Gọi thử thất bại:[/] {probe.get('error')}")
                    if not Confirm.ask("Model/Key test chưa chạy được. Bạn vẫn muốn lưu cấu hình này?", default=False):
                        continue

        return chosen_m


def _run_commercial_preflight_gate(cfg: dict, interactive: bool = True, allow_reconfigure: bool = True) -> bool:
    """
    Preflight check before Phase 1a/1b Commercial API execution.
    Verifies API key, model existence in provider catalog, and live inference readiness.
    """
    from src.stage1_generator.llm_client import preflight_commercial_model

    while True:
        provider = cfg.get("api_provider", "openrouter")
        model = cfg.get("model", "gpt-4o-mini")
        api_key = cfg.get("api_key", "")

        with console.status(
            f"[bold magenta]Preflight check: đang kiểm tra '{model}' trên {provider.upper()} (catalog + live ping)...",
            spinner="dots",
        ):
            res = preflight_commercial_model(provider, model, api_key, run_inference_probe=True)

        if res.get("ok"):
            cat_badge = "catalog=OK" if res.get("exists_in_catalog") is True else "catalog=skip"
            console.print(
                f"[bold green]✔ Preflight OK:[/] [cyan]{provider.upper()}[/] | [yellow]{model}[/] "
                f"({cat_badge}, ping=[cyan]{res.get('probe_latency')}s[/]){_format_model_meta_line(res.get('model_info'))}"
            )
            return True

        err_msg = res.get("error") or "Unknown error"
        status_txt = f" (HTTP {res['http_status']})" if res.get("http_status") else ""
        console.print(Panel(
            f"[bold red]Preflight kiểm tra model thất bại![/]\n"
            f"  • Provider : [cyan]{provider.upper()}[/]\n"
            f"  • Model    : [yellow]{model}[/]\n"
            f"  • Chi tiết : [red]{err_msg}{status_txt}[/]\n"
            f"[dim]Đã dừng trước khi chạy batch để tránh lỗi hàng loạt / tốn thời gian.[/]",
            title="[bold red]✘ Commercial API Preflight Failed[/]",
            box=box.ROUNDED,
            border_style="red",
        ))
        sugs = res.get("suggestions") or []
        if res.get("exists_in_catalog") is False and sugs:
            _render_model_list_table(sugs, title=f"Gợi ý model gần giống trên {provider.upper()}", show_pricing=(provider == "openrouter"))

        if not interactive or not allow_reconfigure:
            return False

        action = Prompt.ask(
            "Chọn hướng xử lý",
            choices=["model", "key", "abort"],
            default="model" if res.get("exists_in_catalog") is False else "abort",
        )
        if action == "abort":
            return False
        if action == "model":
            new_model = _prompt_commercial_model_selection(
                provider=provider,
                api_key=api_key,
                default_model=model,
                offer_live_probe=False,
            )
            if not new_model:
                return False
            cfg["model"] = new_model
            save_config(cfg)
            continue
        if action == "key":
            new_key = Prompt.ask(f"Nhập {provider.upper()} API Key mới ([dim]'back' để hủy[/])", password=True).strip()
            if not new_key or new_key.lower() in ["back", "b"]:
                return False
            cfg["api_key"] = new_key
            save_config(cfg)
            continue


def _preflight_environment(
    stage_name: str,
    required_bins: Optional[List[tuple]] = None,
    any_of_bins: Optional[List[tuple]] = None,
    required_modules: Optional[List[tuple]] = None,
    extra_checks: Optional[List[tuple]] = None,
    wsl_hint: bool = False,
) -> bool:
    """
    Verify required CLI binaries, Python modules, and custom environment checks before running a stage.
    Each item in required_bins/required_modules is (name, install_hint).
    Each item in any_of_bins is ([cand1, cand2, ...], label, install_hint).
    Each item in extra_checks is (ok_bool, label, install_hint).
    """
    missing = []
    for bin_name, hint in (required_bins or []):
        if not shutil.which(bin_name):
            missing.append((bin_name, "Binary / CLI", hint))

    for cands, label, hint in (any_of_bins or []):
        if not any(shutil.which(c) for c in cands):
            missing.append((label, "Binary / CLI", hint))

    for mod_name, hint in (required_modules or []):
        if importlib.util.find_spec(mod_name) is None:
            missing.append((mod_name, "Python Package", hint))

    for ok_flag, label, hint in (extra_checks or []):
        if not ok_flag:
            missing.append((label, "Prerequisite", hint))

    if not missing:
        return True

    tbl = Table(box=box.ROUNDED, header_style="bold red", expand=False)
    tbl.add_column("Thành phần thiếu", style="bold yellow")
    tbl.add_column("Loại", style="cyan")
    tbl.add_column("Cách khắc phục", style="white")
    for name, kind, hint in missing:
        tbl.add_row(name, kind, hint)

    console.print(Panel(
        tbl,
        title=f"[bold red]✘ Preflight Thất Bại — {stage_name}[/]",
        subtitle="[dim]Đã dừng trước khi chạy để tránh lỗi hàng loạt / ghi đè trạng thái sai[/]",
        box=box.ROUNDED,
        border_style="red",
    ))
    if wsl_hint and os.name == "nt":
        console.print("[yellow]💡 Lưu ý Windows:[/] Các công cụ Linux (gcc/objdump/r2/strace/metame) nên chạy bên trong [bold cyan]WSL (Ubuntu)[/] với `.venv`.")
    return False


def _looks_like_commercial_model(model_name: str) -> bool:
    """Detect commercial API model identifiers that are invalid for Kaggle/Ollama."""
    m = (model_name or "").strip().lower()
    if not m:
        return False
    if "/" in m:
        return True
    return m.startswith(("gpt-", "claude-", "gemini-", "o1-", "o3-", "o4-"))


def _preflight_kaggle_dispatch(cfg: dict, interactive: bool = True) -> bool:
    """Validate Ollama-compatible model name, Kaggle CLI availability, and Kaggle API auth before packaging."""
    model = str(cfg.get("model", "") or "").strip()
    if not model:
        console.print("[bold red]✘ Chưa cấu hình tên Ollama model cho Kaggle GPU.[/]")
        return False

    if _looks_like_commercial_model(model):
        console.print(Panel(
            f"[bold yellow]⚠ Model '{model}' có định dạng của Commercial API (OpenRouter/OpenAI/Anthropic/Gemini), "
            f"không phải Ollama model tag (vd: `qwen2.5-coder:7b`).[/]\n"
            f"Nếu đẩy lên Kaggle GPU, bước `ollama pull {model}` sẽ thất bại.",
            title="[bold yellow]Cảnh Báo Sai Loại Model cho Kaggle GPU[/]",
            box=box.ROUNDED,
            border_style="yellow",
        ))
        if not interactive:
            return False
        if not Confirm.ask("Bạn vẫn muốn tiếp tục đẩy với tên model này?", default=False):
            return False

    k_cmd = get_kaggle_cmd()
    if k_cmd == ["kaggle"] and not shutil.which("kaggle"):
        console.print("[bold red]✘ Không tìm thấy Kaggle CLI (`kaggle`).[/] Hãy cài đặt: [cyan]pip install kaggle[/]")
        return False

    k_env = get_kaggle_env(cfg)
    with console.status("[bold cyan]Preflight Kaggle: đang kiểm tra xác thực API & kết nối...", spinner="dots"):
        try:
            probe = subprocess.run(
                k_cmd + ["kernels", "list", "--mine", "--page-size", "1"],
                capture_output=True,
                text=True,
                env=k_env,
                timeout=15,
            )
        except Exception as e:
            probe = subprocess.CompletedProcess(k_cmd, 1, "", str(e))

    if probe.returncode == 0:
        console.print("[bold green]✔ Preflight Kaggle OK:[/] Xác thực API & kết nối thành công.")
        return True

    err_txt = (probe.stderr or probe.stdout or "Unknown Kaggle error").strip()
    console.print(Panel(
        f"[bold red]Không xác thực hoặc kết nối được tới Kaggle API![/]\n"
        f"  • Chi tiết: [red]{err_txt[:240]}[/]\n"
        f"[dim]Kiểm tra lại `kaggle.username` / `kaggle.key` bằng lệnh `config` (1) hoặc mạng internet.[/]",
        title="[bold red]✘ Kaggle Preflight Failed[/]",
        box=box.ROUNDED,
        border_style="red",
    ))
    if not interactive:
        return False
    return Confirm.ask("Vẫn tiếp tục đóng gói (chỉ sync GitHub nếu push Kaggle lỗi)?", default=False)


def _preflight_local_ollama(cfg: dict, ollama_url: str, interactive: bool = True) -> tuple:
    """
    Check local Ollama reachability and verify the configured model is pulled.
    Returns (ok, resolved_url, note_str).
    """
    import requests as _req

    cur_url = ollama_url
    while True:
        model = str(cfg.get("model", "qwen2.5-coder:7b") or "").strip()
        try:
            resp = _req.get(f"{cur_url}/api/tags", timeout=3)
            if resp.status_code != 200:
                raise RuntimeError(f"HTTP {resp.status_code}")
            pulled = [str(m.get("name") or "") for m in (resp.json().get("models") or []) if m.get("name")]
        except Exception as e:
            console.print(f"[bold red]✘ Không kết nối được Ollama tại {cur_url}:[/] {e}")
            if not interactive:
                return False, cur_url, f"[red]Ollama unreachable ({cur_url})[/]"
            new_url = Prompt.ask(
                "Nhập Ollama URL khác để thử lại ([dim]'back' để hủy[/])",
                default=cur_url,
            ).strip()
            if not new_url or new_url.lower() in ["back", "b", "0"]:
                return False, cur_url, ""
            if new_url != cur_url:
                cur_url = new_url
                cfg["ollama_url"] = cur_url
                save_config(cfg)
            continue

        if not pulled or model in pulled or f"{model}:latest" in pulled:
            if not pulled:
                return True, cur_url, f"[yellow]Ollama reachable ({cur_url}, chưa có model nào được pull)[/]"
            return True, cur_url, f"[green]Ollama reachable ({cur_url}) — model '{model}' sẵn sàng[/]"

        console.print(Panel(
            f"[bold yellow]Ollama tại {cur_url} đang chạy nhưng chưa có model '{model}'.[/]\n"
            f"Models hiện có: [cyan]{', '.join(pulled[:10])}{' ...' if len(pulled) > 10 else ''}[/]",
            title="[bold yellow]⚠ Model Chưa Có Trên Ollama[/]",
            box=box.ROUNDED,
            border_style="yellow",
        ))
        if not interactive:
            return False, cur_url, f"[yellow]Thiếu model '{model}' trên Ollama[/]"

        act = Prompt.ask("Chọn xử lý", choices=["switch", "pull", "abort"], default="switch")
        if act == "abort":
            return False, cur_url, ""
        if act == "switch":
            for i, pm in enumerate(pulled[:15], 1):
                console.print(f"  [cyan]{i:>2}.[/] [yellow]{pm}[/]")
            pick = Prompt.ask("Nhập số # hoặc tên model muốn dùng", default="1").strip()
            chosen = pulled[int(pick) - 1] if pick.isdigit() and 1 <= int(pick) <= len(pulled[:15]) else pick
            if chosen:
                cfg["model"] = chosen
                save_config(cfg)
                return True, cur_url, f"[green]Ollama reachable ({cur_url}) — switched to '{chosen}'[/]"
        if act == "pull":
            if shutil.which("ollama"):
                subprocess.run(["ollama", "pull", model], check=False)
                continue
            console.print("[red]Không tìm thấy CLI `ollama` trên PATH để tự pull.[/]")
            return False, cur_url, ""


def cmd_check_models(query: Optional[str] = None):
    """Inspect/search provider models, test current API model, and optionally switch default model."""
    render_header()
    cfg = load_config()
    provider = cfg.get("api_provider", "openrouter")
    model = cfg.get("model", "")
    api_key = cfg.get("api_key", "")
    is_tty = sys.stdin.isatty()

    if query is not None:
        from src.stage1_generator.llm_client import fetch_provider_models, search_provider_models, preflight_commercial_model
        with console.status(f"[bold cyan]Đang tải danh sách model từ {provider.upper()}...", spinner="dots"):
            cat = fetch_provider_models(provider, api_key=api_key)
        if not cat.get("ok"):
            console.print(f"[bold red]✘ Lỗi tải danh sách model:[/] {cat.get('error')}")
            return
        matched = search_provider_models(cat.get("models", []), query=query, limit=30)
        if not matched:
            console.print(f"[yellow]Không có model nào khớp '{query}' trên {provider.upper()}.[/]")
            return
        _render_model_list_table(matched, title=f"{provider.upper()} Models (query: '{query}')", show_pricing=(provider == "openrouter"))
        if is_tty:
            pick = Prompt.ask(
                f"Nhập số [bold cyan]#[/] để đổi sang model đó (Enter để giữ [yellow]{model}[/])",
                default="",
            ).strip()
            if pick.isdigit() and 1 <= int(pick) <= len(matched):
                chosen_m = matched[int(pick) - 1]["id"]
                if api_key and Confirm.ask(f"Gửi 1 request ping test thử '{chosen_m}'?", default=True):
                    with console.status(f"[bold magenta]Đang gọi thử {provider.upper()} ({chosen_m})...", spinner="dots"):
                        probe = preflight_commercial_model(provider, chosen_m, api_key, run_inference_probe=True)
                    if probe.get("ok"):
                        console.print(f"[bold green]✔ Gọi thử OK ({probe.get('probe_latency')}s):[/] {probe.get('probe_reply') or '(empty)'}")
                    else:
                        console.print(f"[bold red]✘ Gọi thử thất bại:[/] {probe.get('error')}")
                        if not Confirm.ask("Vẫn lưu model này vào config.json?", default=False):
                            return
                cfg["engine"] = "commercial_api"
                cfg["model"] = chosen_m
                save_config(cfg)
                console.print(f"[bold green]✔ Đã đổi model sang:[/] [bold yellow]{chosen_m}[/] ([dim]config.json[/])")
        return

    console.print(f"[bold cyan]Kiểm Tra Model Hiện Tại ({provider.upper()})[/]\n")
    if cfg.get("engine") != "commercial_api":
        console.print(f"[yellow]Engine hiện tại là '{cfg.get('engine')}' (Ollama/Kaggle). Vẫn kiểm tra model '{model}' trên provider '{provider.upper()}'...[/]")
    ok_pre = _run_commercial_preflight_gate(cfg, interactive=False, allow_reconfigure=False)
    if is_tty and Confirm.ask("\nBạn có muốn tra cứu / đổi model khác ngay không?", default=(not ok_pre)):
        new_m = _prompt_commercial_model_selection(
            provider=provider,
            api_key=api_key,
            default_model=model or "google/gemini-2.5-flash",
            offer_live_probe=True,
        )
        if new_m:
            cfg["engine"] = "commercial_api"
            cfg["model"] = new_m
            save_config(cfg)
            console.print(f"[bold green]✔ Đã cập nhật model trong config.json:[/] [bold yellow]{new_m}[/]")


def cmd_config(username: Optional[str] = None, key: Optional[str] = None):
    """Unified configuration for Engine (Kaggle GPU vs Commercial API), Model, and Credentials."""
    render_header()
    cfg = load_config()

    console.print("[bold cyan]Cấu Hình Môi Trường & Xác Thực (Environment & Credentials Setup)[/]\n")
    
    cur_engine = cfg.get("engine", "kaggle_gpu")
    cur_model = cfg.get("model", "qwen2.5-coder:7b")
    cur_k_user = (cfg.get("kaggle", {}).get("username") or "").strip()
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

        if has_api_key and cur_provider == provider:
            change_api = Confirm.ask(f"Đã có Key cho {provider.upper()}. Bạn có muốn nhập Key mới?", default=False)
        else:
            change_api = True

        if change_api:
            api_token = Prompt.ask(f"Nhập {provider.upper()} API Key", password=True)
            if api_token and api_token.lower() not in ["back", "b"]:
                cfg["api_key"] = api_token.strip()

        default_models = {
            "openrouter": "anthropic/claude-3.5-sonnet",
            "openai": "gpt-4o-mini",
            "anthropic": "claude-3-5-sonnet-20241022",
            "gemini": "gemini-2.0-flash"
        }
        cur_default_m = cur_model if (cur_engine == "commercial_api" and cur_provider == provider and cur_model) else default_models.get(provider, "gpt-4o-mini")
        chosen_m = _prompt_commercial_model_selection(
            provider=provider,
            api_key=cfg.get("api_key", ""),
            default_model=cur_default_m,
            offer_live_probe=True,
        )
        if not chosen_m:
            console.print("[yellow]Đã hủy cấu hình model.[/]")
            return
        cfg["model"] = chosen_m

    cur_prof = cfg.get("prompt_profile", "codegenome")
    prof_choice = Prompt.ask(
        "\nChọn Default Prompt Profile ([cyan]codegenome[/] = Repo gốc 5-Focus | [magenta]cot_strict[/] = Paper CoT + Chặt C99 | [green]both[/] = Cả 2)",
        choices=["codegenome", "cot_strict", "both", "back"],
        default=cur_prof if cur_prof in ["codegenome", "cot_strict", "both"] else "codegenome"
    )
    if prof_choice not in ["back", "b"]:
        cfg["prompt_profile"] = prof_choice

    cfg["auto_sync_github"] = Confirm.ask(
        "\nTự động commit & push mã nguồn lên GitHub sau khi đẩy Kaggle hoặc hoàn tất pipeline?",
        default=bool(cfg.get("auto_sync_github", True)),
    )

    git_id = _get_git_identity_info(cfg)
    if git_id["is_git_repo"]:
        cur_g_name = git_id["expected_name"] or git_id["effective_name"] or git_id["remote_owner"]
        cur_g_email = git_id["expected_email"] or git_id["effective_email"]
        console.print(
            f"\n[bold cyan]Danh tính Git Commit cho repo này:[/] "
            f"[yellow]{git_id['effective_name'] or '(unset)'} <{git_id['effective_email'] or '(unset)'}>[/] ({git_id['scope']})"
        )
        if Confirm.ask("Cấu hình / khóa danh tính Git (--local) cho repo này?", default=bool(git_id["mismatch_reasons"])):
            g_name = Prompt.ask("Git user.name", default=cur_g_name or "FUCLU").strip()
            g_email = Prompt.ask("Git user.email", default=cur_g_email).strip()
            if g_name and g_email:
                _set_repo_git_identity(g_name, g_email, save_to_cfg=False)
                cfg["git_user_name"] = g_name
                cfg["git_user_email"] = g_email

    save_config(cfg)
    console.print(
        f"\n[bold green]✔ Thiết lập thành công![/] Engine: [bold cyan]{cfg['engine']}[/] | "
        f"Model: [bold yellow]{cfg['model']}[/] | Prompt: [magenta]{cfg.get('prompt_profile')}[/] | "
        f"Auto-Sync GitHub: [green]{'ON' if cfg.get('auto_sync_github', True) else 'OFF'}[/]\n"
    )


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
        "hoặc nhập list STT/tên (vd: [bold yellow]1,2,3[/], [bold yellow]1-3[/], [bold yellow]calcolatrice,simple_add[/]) | [dim]0/back để hủy[/][/]"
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


def _get_1a_generated_files(cfg: dict) -> List[str]:
    """Return benchmark .c filenames already generated in Phase 1a (preferring active model, else all)."""
    variant_files = get_all_variant_files()
    if not variant_files:
        return []
    cur_tag = _safe_model_tag(str(cfg.get("model") or ""))
    cur_vars = [v for v in variant_files if _extract_model_tag_from_name(v) == cur_tag]
    pool = cur_vars if cur_vars else variant_files
    stems = sorted({os.path.basename(v).split("__")[0] for v in pool if "__" in os.path.basename(v)})
    available = {bm["stem"]: bm["file"] for bm in _get_benchmark_sources()}
    return [available[s] for s in stems if s in available]


def _prompt_matched_benchmark_selection(
    table_title: str,
    cfg: dict,
    show_orig_col: bool = False,
) -> Optional[List[dict]]:
    """Prompt benchmark selection for 1b/1c, defaulting & aligning to benchmarks already run in Phase 1a."""
    benchmarks = _get_benchmark_sources()
    all_files = [bm["file"] for bm in benchmarks]
    core_files = [bm["file"] for bm in benchmarks if bm["is_core"]]
    matched_1a = _get_1a_generated_files(cfg)

    if matched_1a:
        if set(matched_1a) == set(all_files):
            def_choice = "all"
        elif set(matched_1a) == set(core_files):
            def_choice = "paper_core"
        else:
            def_choice = ",".join(f[:-2] for f in matched_1a)
        console.print(
            f"[bold cyan]Gợi ý đối ứng theo Phase 1a ({len(matched_1a)} benchmark):[/] "
            f"[yellow]{', '.join(f[:-2] for f in matched_1a)}[/] [dim](nhấn Enter để chọn khớp)[/]"
        )
    else:
        def_choice = "paper_core"

    picked = _prompt_benchmark_selection(
        table_title=table_title,
        default_choice=def_choice,
        show_orig_col=show_orig_col,
    )
    if not picked:
        return None

    picked_files = [bm["file"] for bm in picked]
    missing_from_pick = [f for f in matched_1a if f not in picked_files]
    if missing_from_pick:
        console.print(
            f"[bold yellow]⚠ Phase 1a đã có biến thể cho [cyan]{', '.join(f[:-2] for f in missing_from_pick)}[/] "
            f"nhưng chưa có trong lựa chọn trên — nếu bỏ qua sẽ thiếu đối chiếu tương ứng![/]"
        )
        if Confirm.ask("Bổ sung luôn các benchmark đã có ở 1a cho khớp để so sánh công bằng?", default=True):
            by_file = {bm["file"]: bm for bm in benchmarks}
            for mf in missing_from_pick:
                if mf in by_file and mf not in picked_files:
                    picked.append(by_file[mf])
    return picked


def cmd_generate(
    from_run_all: bool = False,
    resume_pending: Optional[dict] = None,
    preset_targets: Optional[List[str]] = None,
    skip_incomplete_guard: bool = False,
) -> bool:
    """Trigger generation via Kaggle GPU or Commercial API with full options, pause/resume, and progress."""
    render_header()
    cfg = load_config()
    console.print(f"[bold cyan]Phase 1a: Source-Level Metamorphic Variant Generation[/]\n")

    engine = cfg.get("engine", "kaggle_gpu")
    if not resume_pending and not skip_incomplete_guard:
        g_act = _guard_incomplete_run_before_start(
            "Phase 1a (generate)",
            allow_pipeline_continue=not from_run_all,
            interactive=True,
        )
        if g_act != "proceed":
            return False

    if resume_pending:
        selected_files = list(resume_pending.get("targets", []))
        selected_focuses = list(resume_pending.get("focuses", ["1", "2", "3", "4", "5"]))
        selected_profiles = list(resume_pending.get("prompt_profiles", ["codegenome"]))
        seeds = list(resume_pending.get("seeds", cfg.get("seeds", [42, 100, 202, 303, 404])))
        per_file_1a = len(selected_focuses) * len(seeds) * len(selected_profiles)
        total_tasks = len(selected_files) * per_file_1a
        engine = "commercial_api"
    else:
        if preset_targets:
            selected_files = list(preset_targets)
            console.print(f"[cyan]Targets (đồng bộ từ Run-All):[/] [yellow]{', '.join(selected_files)}[/]")
        else:
            # Step 1: Dynamic Benchmark Code Selection (supports list e.g. 1,2,3)
            picked_bms = _prompt_benchmark_selection(
                table_title="Available C Benchmarks (Input từ source/)",
                default_choice="paper_core",
                show_orig_col=False,
            )
            if not picked_bms:
                console.print("[yellow]Cancelled. Returning to main menu...[/]")
                return False
            selected_files = [bm["file"] for bm in picked_bms]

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
                return False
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
                return False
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
                return False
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

    missing_src = [sf for sf in selected_files if not os.path.isfile(os.path.join(SOURCE_DIR, sf))]
    if missing_src:
        console.print(f"[bold red]✘ Thiếu file benchmark trong {SOURCE_DIR}:[/] {', '.join(missing_src)}")
        return False

    if engine == "kaggle_gpu":
        latest_sources = {}
        for f in sorted(glob.glob(os.path.join(SOURCE_DIR, "*.c"))):
            with open(f, "r", encoding="utf-8") as sf:
                latest_sources[os.path.basename(f)] = sf.read()
        latest_prompts = _collect_prompts_payload()

        payload_data = {"sources": latest_sources, "prompts": latest_prompts}
        job_data = {
            "mode": "source_gen",
            "targets": selected_files,
            "focuses": selected_focuses,
            "seeds": seeds,
            "model": cfg.get("model", "qwen2.5-coder:7b"),
            "prompt_profiles": selected_profiles,
        }
        summary_lines = (
            f"[bold cyan]Prompt Profiles:[/] [magenta]{', '.join(selected_profiles)}[/]\n"
            f"[bold cyan]Targets:[/] {', '.join(selected_files)}\n"
            f"[bold cyan]Focuses:[/] {selected_focuses} | [bold cyan]Seeds:[/] {seeds} ([yellow]{per_file_1a}/file[/], tổng [bold green]{total_tasks} variants[/])"
        )
        ok = _dispatch_kaggle_notebook_job(
            cfg=cfg,
            job_mode="source_gen",
            payload_data=payload_data,
            job_data=job_data,
            total_tasks=total_tasks,
            panel_title="[bold green]Phase 1a: Source-Level Metamorphic Variant Generation[/]",
            summary_body=summary_lines,
            pipeline_mode="run_all" if from_run_all else "generate",
            commit_label=", ".join(selected_files),
        )
        if ok:
            update_pipeline_state("1a", "done")
        elif load_pending_job():
            update_pipeline_state("1a", "awaiting_pull")
        return ok

    else:
        # Commercial API Engine
        provider = cfg.get("api_provider", "openrouter")
        model = cfg.get("model", "gpt-4o-mini")
        api_key = cfg.get("api_key", "")

        if not api_key:
            console.print(f"[bold red]✘ {provider.upper()} API Key is missing![/]")
            key_in = Prompt.ask(f"Enter {provider.upper()} API Key ([dim]'back' to cancel[/])", password=True)
            if key_in.lower() in ["back", "b"]:
                return False
            cfg["api_key"] = key_in.strip()
            save_config(cfg)
            api_key = cfg["api_key"]

        while True:
            if not _run_commercial_preflight_gate(cfg, interactive=True, allow_reconfigure=True):
                return False

            provider = cfg.get("api_provider", provider)
            model = cfg.get("model", model)
            api_key = cfg.get("api_key", api_key)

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

            if resume_pending:
                break
            act_1a = Prompt.ask(
                "Proceed with API code generation? ([green]y[/]=chạy, [yellow]m[/]=đổi model, [red]n[/]=hủy)",
                choices=["y", "yes", "m", "model", "n", "no"],
                default="y",
            ).strip().lower()
            if act_1a in ("y", "yes"):
                break
            if act_1a in ("n", "no"):
                console.print("[yellow]Cancelled.[/]")
                return False
            picked_m = _prompt_commercial_model_selection(
                provider=provider,
                api_key=api_key,
                default_model=model,
                offer_live_probe=False,
            )
            if picked_m:
                cfg["model"] = picked_m
                save_config(cfg)

        update_pipeline_state("1a", "in_progress", flow="run_all" if from_run_all else "generate")

        from src.stage1_generator.llm_client import generate_variant_commercial, save_variant

        # Build task list & detect already-generated files on disk for safe API resume
        safe_model = model.replace(":", "-").replace("/", "_")
        existing_var_map = {os.path.basename(p): p for p in get_all_variant_files()}
        taskList = []
        for sf in selected_files:
            src_name = sf[:-2]
            src_full_path = os.path.join(SOURCE_DIR, sf)
            with open(src_full_path, "r", encoding="utf-8") as f:
                code_content = f.read()
            for prof in selected_profiles:
                profile_suffix = "__cot" if prof == "cot_strict" else ""
                for foc in selected_focuses:
                    for sd in seeds:
                        expected_fn = f"{src_name}__{safe_model}__f{foc}__s{sd}{profile_suffix}.c"
                        taskList.append((sf, src_name, code_content, foc, sd, prof, expected_fn))

        pending_api_1a = {
            "status": "in_progress",
            "targets": selected_files,
            "focuses": selected_focuses,
            "prompt_profiles": selected_profiles,
            "seeds": seeds,
            "total_tasks": len(taskList),
            "model": model,
            "api_provider": provider,
            "pipeline_mode": "run_all" if from_run_all else "generate",
            "started_at": time.strftime("%Y-%m-%dT%H:%M:%S"),
        }
        save_local_api_1a_pending(pending_api_1a)

        results_list = []
        try:
            with Progress(
                SpinnerColumn(),
                TextColumn("[bold cyan]{task.description}"),
                BarColumn(),
                TextColumn("[progress.percentage]{task.percentage:>3.0f}%"),
                TimeRemainingColumn(),
                console=console
            ) as progress:
                gen_task = progress.add_task(f"[bold magenta]Calling {provider.upper()}...", total=len(taskList))

                for sf, src_name, code_content, foc, sd, prof, expected_fn in taskList:
                    existing_p = existing_var_map.get(expected_fn)
                    if existing_p and os.path.exists(existing_p) and os.path.getsize(existing_p) > 0:
                        progress.update(gen_task, description=f"[dim]Skip (đã có):[/] {expected_fn}")
                        results_list.append((src_name, prof, foc, sd, "OK", "CACHED", 0.0, expected_fn))
                        progress.advance(gen_task)
                        continue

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
                        err_short = str(res.get("error", "") or "").replace("\n", " ")[:60]
                        results_list.append((src_name, prof, foc, sd, f"ERROR: {err_short}", "-", res.get("duration_seconds", 0), ""))
                    progress.advance(gen_task)
        except (KeyboardInterrupt, EOFError):
            pending_api_1a["status"] = "interrupted"
            save_local_api_1a_pending(pending_api_1a)
            update_pipeline_state("1a", "interrupted")
            console.print("\n[yellow]Đã tạm dừng gọi Commercial API (Ctrl+C). Các file .c đã sinh được giữ nguyên — gõ 'resume' (r) để chạy tiếp phần còn lại![/]")
            return False

        clear_local_api_1a_pending()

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
        trad_stems = {str(r.get("source") or "") for r in _read_csv_rows(os.path.join(RESULTS_DIR, "traditional_baselines.csv"))}
        missing_1c = [sf[:-2] for sf in selected_files if sf[:-2] not in trad_stems]
        if missing_1c:
            console.print(
                f"[bold yellow]⚠ Lưu ý đối chiếu:[/] Các benchmark [cyan]{', '.join(missing_1c)}[/] chưa có baseline 1c "
                f"➔ nhớ chạy [bold cyan]3c (baselines)[/] trên cùng benchmark để tính được DivRatio!"
            )
        console.print("[dim]Next Step: Run [bold yellow]4 (validate)[/] to compile and test functional equivalence.[/]\n")
        update_pipeline_state("1a", "done")
        _sync_github_repo(reason=f"phase 1a commercial api ({', '.join(selected_files)})")
        return True


def _has_pulled_artifacts_for_mode(mode: str = "source_gen") -> int:
    """Count local artifacts produced by a Kaggle run for either Phase 1a ('source_gen') or Phase 1b ('binary_llm')."""
    if mode == "binary_llm":
        bin_cnt = sum(1 for b in get_all_binary_files() if "__binllm__" in os.path.basename(b))
        patch_cnt = len(_read_jsonl_rows(os.path.join(RESULTS_DIR, "binary_llm_patches.jsonl")))
        return max(bin_cnt, patch_cnt)
    return len(get_all_variant_files())


def _collect_binllm_kaggle_payload() -> tuple:
    """Collect tests/*.json and minimal src/ modules so Kaggle Linux can run Phase 1b cleanly."""
    tests_map = {}
    if os.path.isdir(TESTS_DIR):
        for fn in sorted(os.listdir(TESTS_DIR)):
            if fn.endswith(".json"):
                with open(os.path.join(TESTS_DIR, fn), "r", encoding="utf-8") as tf:
                    tests_map[fn] = tf.read()

    module_paths = [
        "src/__init__.py",
        "src/stage1_generator/__init__.py",
        "src/stage1_generator/binary_llm_mutator.py",
        "src/stage2_validator/__init__.py",
        "src/stage2_validator/compiler.py",
        "src/stage2_validator/tester.py",
    ]
    modules_map = {}
    for rel in module_paths:
        full_p = os.path.join(BASE_DIR, rel.replace("/", os.sep))
        if os.path.exists(full_p):
            with open(full_p, "r", encoding="utf-8") as mf:
                modules_map[rel] = mf.read()
        elif rel.endswith("__init__.py"):
            modules_map[rel] = ""
    return tests_map, modules_map


def _dispatch_kaggle_notebook_job(
    cfg: dict,
    job_mode: str,
    payload_data: dict,
    job_data: dict,
    total_tasks: int,
    panel_title: str,
    summary_body: str,
    pipeline_mode: str = "generate",
    commit_label: str = "targets",
) -> bool:
    """Shared Kaggle GPU notebook packager, GitHub/Kaggle pusher, and pull/watch/pause handler for Phase 1a & 1b."""
    from manage_kaggle import (
        ensure_checkpoint_dataset,
        stage_kaggle_push_bundle,
        pull_results,
        watch_kernel,
        inspect_checkpoint_sources,
    )

    user = (cfg.get("kaggle", {}).get("username") or "").strip()
    k_key = (cfg.get("kaggle", {}).get("key") or "").strip()
    if not user or not k_key:
        k_json = os.path.expanduser("~/.kaggle/kaggle.json")
        if os.path.exists(k_json):
            try:
                with open(k_json, "r", encoding="utf-8") as kf:
                    kd = json.load(kf)
                user = user or str(kd.get("username") or "").strip()
                k_key = k_key or str(kd.get("key") or "").strip()
            except Exception:
                pass
    if not user or not k_key:
        console.print(Panel(
            "[bold yellow]Chưa có thông tin đăng nhập Kaggle trên máy này.[/]\n"
            "[dim]Cấu hình Kaggle được lưu cục bộ trong config.json & notebooks/kernel-metadata.json (không đẩy lên GitHub).[/]",
            title="[bold yellow]Thiết Lập Kaggle Lần Đầu[/]",
            box=box.ROUNDED,
            border_style="yellow",
        ))
        while not user:
            u_in = Prompt.ask("Nhập Kaggle Username ([dim]'back' để hủy[/])").strip()
            if u_in.lower() in ["back", "b", "0"]:
                return False
            user = u_in
        while not k_key:
            k_in = Prompt.ask("Nhập Kaggle API Key / Token ([dim]'back' để hủy[/])", password=True).strip()
            if k_in.lower() in ["back", "b", "0"]:
                return False
            k_key = k_in
        cfg.setdefault("kaggle", {})
        cfg["kaggle"]["username"] = user
        cfg["kaggle"]["key"] = k_key
        save_config(cfg)
        get_kaggle_env(cfg)

    if not _preflight_kaggle_dispatch(cfg, interactive=True):
        return False

    update_pipeline_state("1b" if job_mode == "binary_llm" else "1a", "in_progress", flow=pipeline_mode)

    ckpt_ds, ds_ok = ensure_checkpoint_dataset(cfg)
    kernel_id = sync_kernel_metadata(cfg, extra_dataset_sources=[ckpt_ds] if ds_ok else None)
    ckpt_interval = int(cfg.get("checkpoint_interval_seconds", 180))
    ckpt_every_n = int(cfg.get("checkpoint_every_n", 5))
    run_signature = ""

    summary_panel = (
        f"[bold cyan]Engine:[/] Kaggle GPU T4 (Cloud Runner)\n"
        f"[bold cyan]Kaggle Account:[/] [yellow]{user}[/]\n"
        f"[bold cyan]Checkpoint Dataset:[/] [green]{ckpt_ds}[/] [dim](sync mỗi {ckpt_interval}s hoặc {ckpt_every_n} items; auto-reset nếu đổi mode/model/notebook)[/]\n"
        f"[bold cyan]Model:[/] [bold yellow]{cfg.get('model')}[/]\n"
        f"{summary_body}\n"
        f"[dim]Quy trình: Đóng gói staging (gitignored) ➔ Đẩy lên Kaggle GPU ➔ Tải kết quả về[/]"
    )
    console.print(Panel(summary_panel, title=panel_title, box=box.ROUNDED))

    # 1. Đóng gói payload & job_config vào thư mục staging bị gitignore (không làm bẩn notebook template trên GitHub)
    push_dir = NOTEBOOKS_DIR
    try:
        staged_job = dict(job_data)
        staged_job["mode"] = job_mode
        push_dir, _, run_signature = stage_kaggle_push_bundle(
            cfg=cfg,
            payload_data=payload_data,
            job_data=staged_job,
            dataset_id=ckpt_ds,
        )
        console.print(f"[bold green]✔ Đã đóng gói Notebook vào staging (mode=[magenta]{job_mode}[/]):[/] [cyan]{commit_label}[/] | [dim]sig={run_signature}[/]")
    except Exception as e:
        console.print(f"[bold yellow]Lưu ý đóng gói notebook staging:[/] {e}")

    # 2. Chỉ sync GitHub nếu có sửa code/source/prompts thật (cấu hình Kaggle cá nhân đã tách khỏi Git)
    console.print("")
    console.print(Rule("[bold cyan]Đồng bộ mã nguồn (nếu có) & Đẩy Kaggle GPU[/]", align="left", style="cyan"))
    _sync_github_repo(reason=f"({job_mode}) update {commit_label}")

    # 3. Tự động đẩy notebook từ thư mục staging lên Kaggle GPU
    k_env = get_kaggle_env(cfg)
    k_cmd = get_kaggle_cmd() + ["kernels", "push", "-p", push_dir]
    with console.status("[bold green]Đang tự động đẩy notebook mới nhất lên Kaggle GPU...", spinner="dots"):
        p = subprocess.run(k_cmd, capture_output=True, text=True, env=k_env)
    if p.returncode == 0:
        console.print("[bold green]✔ Đã tự động đẩy notebook mới nhất lên Kaggle GPU thành công![/]")
        if p.stdout.strip():
            console.print(f"[dim]{p.stdout.strip()}[/]")
    else:
        err_msg = p.stderr.strip() or p.stdout.strip()
        console.print(f"[yellow]Thông báo Kaggle push:[/] {err_msg}")

    # Save pending job state immediately so Ctrl+C / exit anytime can still resume cleanly
    pending_job = {
        "status": "awaiting_pull",
        "mode": job_mode,
        "kernel_id": kernel_id,
        "checkpoint_dataset": ckpt_ds,
        "run_signature": run_signature,
        "model": cfg.get("model", "qwen2.5-coder:7b"),
        "targets": list(job_data.get("targets", [])),
        "total_tasks": total_tasks,
        "pipeline_mode": pipeline_mode,
        "pushed_at": time.strftime("%Y-%m-%dT%H:%M:%S"),
    }
    for extra_k in ("focuses", "seeds", "prompt_profiles", "variants_per_target", "max_functions"):
        if extra_k in job_data:
            pending_job[extra_k] = job_data[extra_k]
    save_pending_job(pending_job)

    # 4. Direct guide for Kaggle
    kaggle_url = f"https://www.kaggle.com/code/{user}/nextgen-generator"
    inst_text = (
        f"[bold green]1.[/] Mở notebook trên Kaggle: [bold cyan link={kaggle_url}]{kaggle_url}[/]\n"
        f"   [dim](Hoặc tạo Notebook mới trên Kaggle và import từ GitHub: https://github.com/FUCLU/Next-Gen-Reproduce)[/]\n"
        f"[bold green]2.[/] Trong Settings (cột phải): Chọn [bold yellow]Accelerator: GPU T4[/] và bật [bold yellow]Internet: On[/]\n"
        f"   [dim]Để tự động đẩy checkpoint lên Dataset [cyan]{ckpt_ds}[/dim]: bật [bold yellow]Add-ons → Secrets[/] với [white]KAGGLE_USERNAME[/] và [white]KAGGLE_KEY[/] (1 lần duy nhất)[/]\n"
        f"[bold green]3.[/] Bấm [bold white]Run All[/] để thực thi (mode=[magenta]{job_mode}[/]) trên Kaggle GPU\n"
        f"[bold green]4.[/] Khi hoàn tất, quay lại đây:\n"
        f"   • Nhấn [bold yellow]Enter[/] (hoặc gõ [bold yellow]pull[/]) để kiểm tra & kéo bản mới nhất về máy\n"
        f"   • Gõ [bold cyan]watch[/] để theo dõi tự động đến khi xong rồi kéo về\n"
        f"   • Gõ [bold magenta]exit[/] / [bold magenta]later[/] (hoặc [bold red]Ctrl+C[/]) để thoát tạm — dùng lệnh [bold yellow]resume[/] ([bold yellow]r[/]) để tiếp tục đúng chỗ!"
    )
    console.print(Panel(inst_text, title="[bold cyan]Hướng dẫn thực thi trên Kaggle GPU[/]", box=box.ROUNDED))

    # 5. Wait / Watch / Pause / Pull with safe Ctrl+C handling
    pulled_ok = False
    try:
        action = Prompt.ask(
            "\nNhấn [bold green]Enter[/] ('pull') khi xong | [cyan]'watch'[/] theo dõi | [yellow]'exit'/'later'[/] để lưu & thoát",
            default="pull",
        ).strip().lower()

        if action in ["exit", "quit", "later", "pause", "skip", "back", "b", "0"]:
            _print_resume_hint(pending_job)
            return False

        if action == "watch":
            watch_ok = watch_kernel(kernel_id)
            if watch_ok:
                pulled_ok = bool(pull_results(kernel_id))
            if not pulled_ok:
                pulled_ok = _choose_and_pull_checkpoint(cfg, pending_job)
        else:
            with console.status("[bold green]Đang kiểm tra trạng thái Kernel & Checkpoint Dataset...", spinner="dots"):
                srcs = inspect_checkpoint_sources(cfg=cfg, pending_job=pending_job)
            kst = srcs["kernel"]
            dst = srcs["dataset"]
            if kst.get("is_complete") and dst.get("matches_pending") is not False:
                pulled_ok = bool(pull_results(kernel_id))
                if not pulled_ok or _has_pulled_artifacts_for_mode(job_mode) == 0:
                    pulled_ok = _choose_and_pull_checkpoint(cfg, pending_job)
            else:
                if not kst.get("is_complete"):
                    console.print(f"[yellow]Kernel chưa ở trạng thái 'complete' (hiện tại: [bold]{kst.get('status')}[/]). Mở bảng chọn checkpoint mới nhất...[/]")
                else:
                    console.print("[yellow]Phát hiện Checkpoint Dataset có signature khác với phiên push gần nhất. Mở bảng chọn để bạn đối chiếu trước khi kéo...[/]")
                pulled_ok = _choose_and_pull_checkpoint(cfg, pending_job)

    except (KeyboardInterrupt, EOFError):
        console.print("\n[yellow]Đã ngắt thao tác chờ (Ctrl+C). Không mất tiến độ trên Kaggle![/]")
        _print_resume_hint(pending_job)
        return False

    n_pulled = _has_pulled_artifacts_for_mode(job_mode)
    if pulled_ok and n_pulled > 0:
        if _is_pending_run_complete(pending_job):
            clear_pending_job()
        else:
            pending_job["status"] = "partial"
            save_pending_job(pending_job)
        if job_mode == "binary_llm":
            console.print(f"\n[bold green]✔ Phase 1b (Kaggle) hoàn tất: Đã đồng bộ {n_pulled} artifact Binary-LLM vào {BINARIES_DIR}/ & {RESULTS_DIR}/![/]")
        else:
            console.print(f"\n[bold green]✔ Phase 1a hoàn tất: Đã có {n_pulled} biến thể mã C trong {VARIANTS_DIR}/ sẵn sàng cho Stage 2![/]")
        return True
    else:
        console.print(f"\n[yellow]Chưa kéo được kết quả mới ({job_mode}). Trạng thái chờ vẫn được giữ nguyên.[/]")
        _print_resume_hint(pending_job)
        return False


def _choose_and_pull_checkpoint(cfg: dict, pending: Optional[dict] = None) -> bool:
    """
    Inspect Kaggle Kernel Output, Kaggle Checkpoint Dataset, and local artifacts,
    display version comparison so the user can choose the newest source, and pull it.
    """
    from manage_kaggle import (
        inspect_checkpoint_sources,
        pull_dataset_checkpoint,
        pull_results,
        watch_kernel,
    )

    exp_mode = (pending or {}).get("mode", "source_gen")
    with console.status("[bold green]Đang đọc metadata checkpoint từ Kaggle & local...", spinner="dots"):
        info = inspect_checkpoint_sources(cfg=cfg, pending_job=pending)

    k = info["kernel"]
    d = info["dataset"]
    loc = info["local"]
    rec = info["recommended"]

    tbl = Table(box=box.ROUNDED, title="[bold cyan]So Sánh Phiên Bản & Nguồn Checkpoint Hiện Có[/]")
    tbl.add_column("STT", style="bold yellow", justify="center", width=5)
    tbl.add_column("Nguồn dữ liệu", style="bold white")
    tbl.add_column("Trạng thái / Tiến độ", style="cyan")
    tbl.add_column("Mode / Signature / Model", style="magenta")
    tbl.add_column("Cập nhật", style="dim")
    tbl.add_column("Ghi chú", style="green")

    options = []

    def _fmt_ckpt_mode(mode_val: str) -> str:
        if mode_val == "binary_llm":
            return "[bold magenta]1b · Binary ASM[/]"
        if mode_val == "source_gen":
            return "[bold cyan]1a · Source C[/]"
        return f"[white]{mode_val}[/]"

    ds_model = (d.get("job_summary") or {}).get("model") or "?"
    ds_mode = d.get("mode") or (d.get("job_summary") or {}).get("mode") or "source_gen"
    ds_sig = (d.get("run_signature") or "-")[:10]
    ds_match_txt = ""
    if d.get("matches_pending") is True:
        ds_match_txt = " [green](khớp phiên chờ)[/]"
    elif d.get("matches_pending") is False:
        ds_match_txt = " [yellow](khác signature chờ)[/]"
    if d.get("has_checkpoint"):
        unit_lbl = "mẫu bin" if ds_mode == "binary_llm" else "biến thể .c"
        ds_prog = f"{d.get('completed_count', 0)}/{d.get('total_tasks') or '?'} {unit_lbl}"
        if d.get("reason"):
            ds_prog += f" ({d['reason']})"
    else:
        ds_prog = "[dim]Chưa có checkpoint[/]" if d.get("reachable") else f"[red]{(d.get('error') or 'Không truy cập được')[:32]}[/]"
    ds_note = "★ MỚI NHẤT / KHUYẾN NGHỊ" if rec == "dataset" else ("Có checkpoint định kỳ" if d.get("has_checkpoint") else "Trống")
    options.append(("dataset", d.get("dataset_id")))
    tbl.add_row(
        str(len(options)),
        f"Kaggle Dataset ({d.get('dataset_id')})",
        ds_prog,
        f"{_fmt_ckpt_mode(ds_mode)} | {ds_model} | sig={ds_sig}{ds_match_txt}",
        str(d.get("updated_at") or "-")[:19],
        ds_note,
    )

    k_note = "★ MỚI NHẤT / KHUYẾN NGHỊ" if rec == "kernel" else ("Đã hoàn tất" if k.get("is_complete") else "Chưa hoàn tất")
    k_sig = ((pending or {}).get("run_signature") or "-")[:10]
    k_mode_lbl = _fmt_ckpt_mode(exp_mode) if pending else "[dim]Lần chạy gần nhất[/]"
    options.append(("kernel", k.get("kernel_id")))
    tbl.add_row(
        str(len(options)),
        f"Kaggle Kernel Output ({k.get('kernel_id')})",
        f"[bold green]{k.get('status')}[/]" if k.get("is_complete") else f"[yellow]{k.get('status')}[/]",
        f"{k_mode_lbl} | {(pending or {}).get('model') or cfg.get('model')} | sig={k_sig}",
        (pending or {}).get("pushed_at", "-")[:19],
        k_note,
    )

    if k.get("is_running"):
        options.append(("watch", k.get("kernel_id")))
        tbl.add_row(
            str(len(options)),
            "Theo dõi Kernel (watch) rồi kéo",
            "[yellow]Đang chạy trên GPU...[/]",
            "Chờ xong → pull",
            "-",
            "★ KHUYẾN NGHỊ (chờ chạy xong)" if rec == "watch" else "Đợi hoàn tất",
        )

    loc_model = (loc.get("job_summary") or {}).get("model") or "-"
    loc_sig = (loc.get("run_signature") or "-")[:10]
    loc_mode = loc.get("mode") or exp_mode
    options.append(("local", VARIANTS_DIR))
    tbl.add_row(
        str(len(options)),
        "Bản Local hiện tại (variants/ & binaries/)",
        f"{loc.get('c_count', 0)} .c | {loc.get('binllm_count', 0)} binllm",
        f"{_fmt_ckpt_mode(loc_mode)} | {loc_model} | sig={loc_sig}",
        str(loc.get("updated_at") or "-")[:19],
        "★ DÙNG BẢN LOCAL" if rec == "local" else "Không tải thêm",
    )

    console.print("")
    console.print(tbl)

    default_idx = "1"
    for idx, (kind, _) in enumerate(options, 1):
        if kind == rec:
            default_idx = str(idx)
            break

    try:
        choice = Prompt.ask(
            f"Chọn STT phiên bản muốn kéo/tiếp tục ([dim]1..{len(options)}, '0' = giữ chờ để resume sau[/])",
            default=default_idx,
        ).strip().lower()
    except (KeyboardInterrupt, EOFError):
        console.print("\n[yellow]Đã hủy lựa chọn (Ctrl+C). Trạng thái vẫn được giữ an toàn.[/]")
        _print_resume_hint(pending)
        return False

    if choice in ["0", "back", "b", "exit", "cancel", "q"]:
        _print_resume_hint(pending)
        return False

    if not choice.isdigit() or not (1 <= int(choice) <= len(options)):
        console.print(f"[bold red]✘ Lựa chọn không hợp lệ:[/] '{choice}'.")
        return False

    sel_kind, sel_target = options[int(choice) - 1]
    if sel_kind == "dataset":
        return bool(pull_dataset_checkpoint(sel_target))
    elif sel_kind == "kernel":
        ok = bool(pull_results(sel_target))
        if (not ok or _has_pulled_artifacts_for_mode(exp_mode) == 0) and d.get("has_checkpoint"):
            if Confirm.ask("Kernel output chưa có artifact mới. Bạn có muốn kéo từ Checkpoint Dataset thay thế không?", default=True):
                return bool(pull_dataset_checkpoint(d.get("dataset_id")))
        return ok
    elif sel_kind == "watch":
        try:
            w_ok = watch_kernel(sel_target)
        except (KeyboardInterrupt, EOFError):
            console.print("\n[yellow]Đã thoát chế độ theo dõi (Ctrl+C).[/]")
            _print_resume_hint(pending)
            return False
        if w_ok:
            ok = bool(pull_results(sel_target))
            if ok and _has_pulled_artifacts_for_mode(exp_mode) > 0:
                return True
        if d.get("has_checkpoint") or Confirm.ask("Thử kéo tiến độ hiện có từ Checkpoint Dataset?", default=True):
            return bool(pull_dataset_checkpoint(d.get("dataset_id")))
        return False
    elif sel_kind == "local":
        return _has_pulled_artifacts_for_mode(exp_mode) > 0 or len(get_all_variant_files()) > 0

    return False


def _inspect_pipeline_progress() -> dict:
    """
    Inspect pending jobs + on-disk artifacts across Phase 1a/1b/1c -> 2 -> 3 -> 4
    to pinpoint exactly which stage was interrupted and what should run next on resume.
    """
    pending_kaggle = load_pending_job()
    pending_local_1a = load_local_api_1a_pending()
    pending_local_1b = load_local_binllm_pending()
    pipe_state = load_pipeline_state()

    var_files = get_all_variant_files()
    bin_files = get_all_binary_files()
    bin_names = [os.path.basename(b) for b in bin_files]
    n_var = len(var_files)
    n_bin = len(bin_files)
    n_binllm_bin = sum(1 for b in bin_names if "__binllm__" in b)

    binllm_rows = _read_jsonl_rows(os.path.join(RESULTS_DIR, "binary_llm_patches.jsonl"))
    trad_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "traditional_baselines.csv"))
    comp_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "compile_status.csv"))
    test_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "test_status.csv"))
    check_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "phase2_checklist.csv"))
    metric_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "metrics.csv"))
    strace_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "syscall_traces.csv"))
    dist_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "distance_matrix.csv"))
    yara_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "yara_detection.csv"))
    eval_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "consolidated_evaluation.csv"))
    has_summary = os.path.exists(os.path.join(RESULTS_DIR, "FINAL_SUMMARY.md"))

    k_active = bool(pending_kaggle and pending_kaggle.get("status") in ("awaiting_pull", "running", "partial"))
    k_mode = (pending_kaggle or {}).get("mode", "source_gen")

    # Stage 1a
    if k_active and k_mode != "binary_llm":
        st1a, det1a = "awaiting_pull", f"Kaggle chờ kéo ({pending_kaggle.get('status')}, sig={pending_kaggle.get('run_signature', '-')})"
    elif pending_local_1a:
        tot_1a = int(pending_local_1a.get("total_tasks", 0) or 0)
        st1a, det1a = "interrupted", f"Commercial API dở dang ({n_var}/{tot_1a or '?'} .c)"
    elif n_var > 0:
        st1a, det1a = "done", f"{n_var} .c variants"
    else:
        st1a, det1a = "not_run", "Chưa có .c variants"

    # Stage 1b
    if k_active and k_mode == "binary_llm":
        st1b, det1b = "awaiting_pull", f"Kaggle 1b chờ kéo ({pending_kaggle.get('status')}, sig={pending_kaggle.get('run_signature', '-')})"
    elif pending_local_1b:
        done_cnt = len(binllm_rows)
        tot_1b = int(pending_local_1b.get("total_tasks", 0) or 0)
        st1b, det1b = "interrupted", f"Local/API dở dang ({done_cnt}/{tot_1b or '?'} candidates)"
    elif binllm_rows:
        ok_bl = sum(1 for r in binllm_rows if r.get("success"))
        st1b, det1b = "done", f"{ok_bl}/{len(binllm_rows)} patched"
    elif n_binllm_bin > 0:
        st1b, det1b = "done", f"{n_binllm_bin} binaries"
    else:
        st1b, det1b = "not_run", "Chưa chạy"

    # Stage 1c
    if trad_rows:
        tr_ok = sum(1 for r in trad_rows if r.get("status") == "ok")
        st1c = "done" if tr_ok == len(trad_rows) else "partial"
        det1c = f"{tr_ok}/{len(trad_rows)} ok"
    else:
        st1c, det1c = "not_run", "Chưa chạy"

    # Stage 2 (check stale / partial too)
    retained_cnt = sum(1 for r in check_rows if str(r.get("c5_gate", "")).startswith("RETAIN")) if check_rows else 0
    if check_rows:
        checked_samples = {r.get("sample", "") for r in check_rows}
        has_unvalidated_vars = any(os.path.basename(v)[:-2] not in checked_samples for v in var_files)
        has_unvalidated_bins = any(
            ("__ORIGINAL" not in b) and (b not in checked_samples) and (b[:-4] not in checked_samples)
            for b in bin_names
        )
        if has_unvalidated_vars or has_unvalidated_bins:
            st2, det2 = "partial", f"Có artifact mới chưa qua checklist ({len(check_rows)} đã check)"
        else:
            st2, det2 = "done", f"{retained_cnt}/{len(check_rows)} RETAIN"
    elif test_rows or comp_rows:
        st2, det2 = "partial", f"Dở dang (compile={len(comp_rows)}, test={len(test_rows)}, chưa xong checklist)"
    elif n_var > 0 or n_bin > 0:
        st2, det2 = "pending", f"Chưa validate ({n_var} .c, {n_bin} bins)"
    else:
        st2, det2 = "not_run", "Chờ Stage 1"

    # Stage 3 (check Radare2 vs strace partial state)
    retained_samples = {r.get("sample", "") for r in check_rows if str(r.get("c5_gate", "")).startswith("RETAIN")}
    metric_bins = {r.get("binary", "") for r in metric_rows}
    strace_bins = {r.get("binary", "") for r in strace_rows}
    eval_bins = {r.get("binary", "") for r in eval_rows}
    if metric_rows and strace_rows:
        if retained_samples and ((retained_samples - metric_bins) or (retained_samples - strace_bins)):
            done_cnt = len(retained_samples & metric_bins & strace_bins)
            st3, det3 = "partial", f"Thiếu binary mới ({done_cnt}/{len(retained_samples)} RETAIN)"
        else:
            st3, det3 = "done", f"r2={len(metric_rows)}, strace={len(strace_rows)}"
    elif metric_rows and not strace_rows:
        st3, det3 = "partial", f"Đã xong Radare2 ({len(metric_rows)}), bị ngắt trước/trong strace"
    elif strace_rows and not metric_rows:
        st3, det3 = "partial", f"Chỉ có strace ({len(strace_rows)}), thiếu Radare2"
    elif st2 == "done" and retained_cnt > 0:
        st3, det3 = "pending", f"Chờ analyze ({retained_cnt} retained bins)"
    else:
        st3, det3 = "not_run", "Chờ Stage 2"

    # Stage 4
    stale_s4_reason = _check_stage4_staleness()
    if has_summary and eval_rows and (stale_s4_reason or (metric_bins - eval_bins)):
        st4, det4 = "stale", stale_s4_reason or f"Có {len(metric_bins - eval_bins)} binary mới chưa evaluate"
    elif has_summary and eval_rows:
        st4, det4 = "done", f"FINAL_SUMMARY.md ({len(eval_rows)} rows)"
    elif dist_rows or yara_rows or eval_rows or has_summary:
        st4, det4 = "partial", "Dở dang một phần report/CSV"
    elif st3 == "done":
        st4, det4 = "pending", "Chờ evaluate & báo cáo"
    else:
        st4, det4 = "not_run", "Chờ Stage 3"

    stages = [
        {"key": "1a", "label": "Phase 1a · generate (LLM Src)", "status": st1a, "detail": det1a},
        {"key": "1b", "label": "Phase 1b · bin-llm (ASM Patch)", "status": st1b, "detail": det1b},
        {"key": "1c", "label": "Phase 1c · baselines (Trad.)", "status": st1c, "detail": det1c},
        {"key": "2", "label": "Phase 2  · validate (Gate)", "status": st2, "detail": det2},
        {"key": "3", "label": "Phase 3  · analyze (R2+strace)", "status": st3, "detail": det3},
        {"key": "4", "label": "Phase 4  · evaluate (Report)", "status": st4, "detail": det4},
    ]

    # Decide exact resume target
    if k_active and k_mode == "binary_llm":
        resume_target = "kaggle_1b"
        resume_reason = f"Đang có job Phase 1b trên Kaggle chờ kiểm tra/kéo về (sig={pending_kaggle.get('run_signature', '-')})."
    elif k_active:
        resume_target = "kaggle_1a"
        resume_reason = f"Đang có job Phase 1a trên Kaggle chờ kiểm tra/kéo về (sig={pending_kaggle.get('run_signature', '-')})."
    elif pending_local_1a:
        resume_target = "local_1a"
        resume_reason = f"Phase 1a (Commercial API) bị ngắt giữa chừng ({det1a})."
    elif pending_local_1b:
        resume_target = "local_1b"
        resume_reason = f"Phase 1b (Local/API) bị ngắt giữa chừng ({det1b})."
    elif st2 in ("partial", "pending"):
        resume_target = "stage_2"
        resume_reason = f"Đã có dữ liệu Phase 1 nhưng Stage 2 (validate) chưa xong: {det2}."
    elif st3 == "partial" and metric_rows and not strace_rows:
        resume_target = "stage_3_strace"
        resume_reason = "Stage 3 đã chạy xong Radare2 (metrics.csv) nhưng bị ngắt trước/trong bước strace."
    elif st3 in ("partial", "pending"):
        resume_target = "stage_3"
        resume_reason = f"Stage 2 đã xong nhưng Stage 3 (analyze) chưa hoàn tất: {det3}."
    elif st4 in ("stale", "partial", "pending"):
        resume_target = "stage_4"
        resume_reason = (
            f"Phát hiện thay đổi sau lần chạy Stage 4 cuối ({det4}). Khuyến nghị chạy lại Stage 4 (evaluate)."
            if st4 == "stale"
            else f"Stage 3 đã xong nhưng Stage 4 (evaluate) chưa hoàn tất: {det4}."
        )
    elif st4 == "done":
        resume_target = "complete"
        resume_reason = "Toàn bộ các giai đoạn đã có kết quả tới Phase 4 (evaluate)."
    else:
        resume_target = "fresh"
        resume_reason = "Chưa có dữ liệu local nào; có thể kiểm tra Kaggle Checkpoint hoặc bắt đầu từ Phase 1."

    return {
        "stages": stages,
        "resume_target": resume_target,
        "resume_reason": resume_reason,
        "pending_kaggle": pending_kaggle,
        "pending_local_1a": pending_local_1a,
        "pending_local_1b": pending_local_1b,
        "pipeline_state": pipe_state,
        "n_var": n_var,
        "n_bin": n_bin,
    }


def _is_report_snapshot_dir(path: str) -> bool:
    """Return True when directory inside results/ holds a completed Stage 4 archive snapshot."""
    if not os.path.isdir(path):
        return False
    return (
        os.path.isfile(os.path.join(path, "consolidated_evaluation.csv"))
        or os.path.isfile(os.path.join(path, "FINAL_SUMMARY.md"))
    )


def _discover_report_snapshots() -> List[dict]:
    """List completed Stage 4 archive snapshots under results/, newest first."""
    if not os.path.isdir(RESULTS_DIR):
        return []
    snapshots: List[dict] = []
    for entry in sorted(os.listdir(RESULTS_DIR), reverse=True):
        sdir = os.path.join(RESULTS_DIR, entry)
        if not _is_report_snapshot_dir(sdir):
            continue
        meta = _load_json_dict(os.path.join(sdir, "run_meta.json")) or {}
        eval_p = os.path.join(sdir, "consolidated_evaluation.csv")
        models = list(meta.get("models") or [])
        methods = list(meta.get("methods") or [])
        sources = list(meta.get("sources") or [])
        rows_non_orig = meta.get("rows_non_orig")
        if (not models and not methods) and os.path.isfile(eval_p) and os.path.getsize(eval_p) > 0:
            rows = _read_csv_rows(eval_p)
            non_o = [r for r in rows if r.get("type") != "ORIGINAL"]
            models = sorted({str(r.get("model")) for r in non_o if r.get("model") and str(r.get("model")) != "-"})
            methods = sorted({str(r.get("type")) for r in non_o if r.get("type")})
            sources = sorted({str(r.get("source")) for r in non_o if r.get("source")})
            rows_non_orig = len(non_o)
        snap_var_dir = os.path.join(sdir, "variants")
        variants_count = (
            len(glob.glob(os.path.join(snap_var_dir, "**", "*.c"), recursive=True))
            if os.path.isdir(snap_var_dir)
            else 0
        )
        snapshots.append({
            "archive": entry,
            "path": sdir,
            "created_at": meta.get("created_at") or entry,
            "models": models,
            "methods": methods,
            "sources": sources,
            "rows_non_orig": rows_non_orig if rows_non_orig is not None else 0,
            "variants_count": variants_count,
            "mtime": os.path.getmtime(sdir),
        })
    snapshots.sort(key=lambda s: (s["mtime"], s["archive"]), reverse=True)
    return snapshots


def _archive_variants_to_snapshot(date_res_dir: str) -> int:
    """Copy active .c variants and metadata.jsonl into results/<snapshot>/variants/ for self-contained inspection."""
    if not os.path.isdir(VARIANTS_DIR) or not os.path.isdir(date_res_dir):
        return 0
    dest_root = os.path.join(date_res_dir, "variants")
    copied = 0
    for r_root, _, files in os.walk(VARIANTS_DIR):
        for fn in files:
            if not fn.endswith(".c") and fn != "metadata.jsonl":
                continue
            src_p = os.path.join(r_root, fn)
            rel = os.path.relpath(src_p, VARIANTS_DIR)
            dst_p = os.path.join(dest_root, rel)
            os.makedirs(os.path.dirname(dst_p), exist_ok=True)
            shutil.copy2(src_p, dst_p)
            if fn.endswith(".c"):
                copied += 1
    return copied


def _reset_active_workspace() -> int:
    """Clear unfinished working artifacts (variants/, binaries/, root results/ files, pending markers) while preserving completed snapshots."""
    targets: List[str] = []
    targets.extend(_list_non_gitkeep_files(VARIANTS_DIR))
    targets.extend(_list_non_gitkeep_files(BINARIES_DIR))
    if os.path.isdir(RESULTS_DIR):
        for entry in os.listdir(RESULTS_DIR):
            if entry == ".gitkeep":
                continue
            ep = os.path.join(RESULTS_DIR, entry)
            if os.path.isfile(ep):
                targets.append(ep)
            elif os.path.isdir(ep) and not _is_report_snapshot_dir(ep):
                for r_root, _, files in os.walk(ep):
                    for fn in files:
                        if fn != ".gitkeep":
                            targets.append(os.path.join(r_root, fn))
    deleted = _delete_files_and_prune_dirs(targets, [VARIANTS_DIR, BINARIES_DIR, RESULTS_DIR])
    clear_pending_job()
    clear_local_binllm_pending()
    clear_local_api_1a_pending()
    clear_pipeline_state()
    return deleted


def _guard_incomplete_run_before_start(
    action_label: str,
    allow_pipeline_continue: bool = True,
    interactive: bool = True,
) -> str:
    """Block or confirm before starting a new run when current workspace has unfinished pipeline stages.

    Returns 'proceed', 'resumed', or 'cancel'.
    """
    diag = _inspect_pipeline_progress()
    rt = diag.get("resume_target", "fresh")
    if rt in ("fresh", "complete"):
        return "proceed"
    if not interactive:
        return "proceed"

    snaps = _discover_report_snapshots()
    snap_note = (
        f"[dim]Lưu ý: Nếu chọn xóa bản dở, {len(snaps)} Archive Snapshot đã hoàn thành trong results/ vẫn được giữ nguyên.[/]"
        if snaps
        else "[dim]Chọn xóa bản dở sẽ dọn sạch variants/, binaries/ và CSV dở trong results/ trước khi chạy mới.[/]"
    )
    console.print(Panel(
        f"[bold yellow]Phát hiện phiên chạy trước CHƯA HOÀN TẤT toàn bộ stage (tới Stage 4):[/]\n"
        f"  • Trạng thái : [cyan]{diag['resume_reason']}[/]\n"
        f"  • Artifact   : [white]{diag['n_var']} .c variants | {diag['n_bin']} binaries[/]\n"
        f"{snap_note}",
        title=f"[bold yellow]⚠ Kiểm Tra Phiên Dở Dang Trước Khi {action_label}[/]",
        box=box.ROUNDED,
        border_style="yellow",
    ))
    print("  1. Chạy tiếp (resume) cho hoàn tất toàn bộ stage của phiên hiện tại (Khuyên dùng)")
    print("  2. Xóa sạch bản chạy dở hiện tại rồi bắt đầu phiên mới sạch sẽ")
    print("  3. Giữ nguyên dữ liệu hiện có & vẫn chạy gộp tiếp")
    print("  0. Hủy thao tác")
    pick = Prompt.ask("Chọn hướng xử lý", choices=["0", "1", "2", "3"], default="1").strip()
    if pick == "1":
        cmd_resume(allow_pipeline_continue=allow_pipeline_continue)
        return "resumed"
    if pick == "2":
        removed = _reset_active_workspace()
        console.print(f"[bold green]✔ Đã dọn sạch {removed} file chạy dở. Bắt đầu phiên mới sạch sẽ![/]\n")
        return "proceed"
    if pick == "3":
        return "proceed"
    console.print("[yellow]Đã hủy thao tác.[/]")
    return "cancel"


def cmd_resume(allow_pipeline_continue: bool = True) -> bool:
    """Inspect full pipeline progress (1a/1b/1c -> 2 -> 3 -> 4) & Kaggle checkpoints, then resume from exact interrupted stage."""
    render_header()
    cfg = load_config()
    diag = _inspect_pipeline_progress()
    target = diag["resume_target"]
    pending = diag["pending_kaggle"]
    pending_1a = diag["pending_local_1a"]
    pending_1b = diag["pending_local_1b"]

    # Render Pipeline Progress & Interruption Diagnostic Table
    st_badges = {
        "done": "[bold green]✔ DONE[/]",
        "stale": "[bold yellow]↻ STALE[/]",
        "awaiting_pull": "[bold yellow]☁ AWAITING PULL[/]",
        "interrupted": "[bold red]⏸ INTERRUPTED[/]",
        "partial": "[bold yellow]◐ PARTIAL[/]",
        "pending": "[cyan]➔ NEXT / PENDING[/]",
        "not_run": "[dim]○ NOT RUN[/]",
    }
    p_tbl = Table(box=box.ROUNDED, title="[bold cyan]Kiểm Tra Tiến Độ & Điểm Ngắt Pipeline (Stage-Aware Resume)[/]")
    p_tbl.add_column("Giai đoạn", style="bold white", width=32)
    p_tbl.add_column("Trạng thái", justify="center", width=18)
    p_tbl.add_column("Chi tiết hiện có", style="cyan")
    for s in diag["stages"]:
        p_tbl.add_row(s["label"], st_badges.get(s["status"], s["status"]), s["detail"])
    console.print(p_tbl)

    console.print(Panel(
        f"[bold yellow]Điểm tiếp tục được phát hiện:[/] [bold green]{target}[/]\n"
        f"[white]{diag['resume_reason']}[/]",
        title="[bold green]Chẩn Đoán Resume[/]",
        box=box.ROUNDED,
        border_style="green",
    ))

    def _run_from_stage(start_stage: int, strace_only: bool = False):
        if start_stage <= 2:
            if not cmd_validate(auto_confirm=True):
                return
        if start_stage <= 3:
            if not cmd_analyze(auto_confirm=True, strace_only=(strace_only and start_stage == 3)):
                return
        if start_stage <= 4:
            if not cmd_evaluate(auto_confirm=True):
                return
        cmd_status()

    # Case 1: Active Kaggle Job (Phase 1a or Phase 1b)
    if target in ("kaggle_1a", "kaggle_1b"):
        exp_mode = "binary_llm" if target == "kaggle_1b" else "source_gen"
        console.print(Panel(
            f"[bold cyan]Phiên Kaggle Đang Chờ Tiếp Tục ({'Phase 1b Binary-LLM' if exp_mode == 'binary_llm' else 'Phase 1a Source-Gen'}):[/]\n"
            f"  • Trạng thái   : [yellow]{pending.get('status', 'awaiting_pull')}[/]\n"
            f"  • Model        : [bold yellow]{pending.get('model', cfg.get('model'))}[/]\n"
            f"  • Signature    : [magenta]{pending.get('run_signature') or 'N/A'}[/]\n"
            f"  • Targets      : [cyan]{', '.join(pending.get('targets', []))}[/]\n"
            f"  • Luồng gốc    : [green]{pending.get('pipeline_mode', 'generate')}[/] | Đẩy lúc: [dim]{pending.get('pushed_at', '-')}[/]",
            title="[bold green]Resume Kaggle Workflow[/]",
            box=box.ROUNDED,
            border_style="green",
        ))
        pulled_ok = _choose_and_pull_checkpoint(cfg, pending)
        n_art = _has_pulled_artifacts_for_mode(exp_mode)

        if pulled_ok and n_art > 0:
            console.print(f"\n[bold green]✔ Đã sẵn sàng {n_art} artifact cho {'Phase 1b' if exp_mode == 'binary_llm' else 'Phase 1a'}![/]")
            is_complete = _is_pending_run_complete(pending)
            if is_complete:
                clear_pending_job()
                update_pipeline_state("1b" if exp_mode == "binary_llm" else "1a", "done")
            elif pending:
                pending["status"] = "partial"
                save_pending_job(pending)

            if not allow_pipeline_continue:
                return True

            is_run_all = bool(pending and pending.get("pipeline_mode") == "run_all")
            try:
                run_next = Confirm.ask(
                    "Tiếp tục chạy các bước còn lại (Stage 2 validate ➔ Stage 3 analyze ➔ Stage 4 evaluate) ngay bây giờ?",
                    default=is_run_all or True,
                )
            except (KeyboardInterrupt, EOFError):
                console.print("\n[yellow]Đã dừng trước khi chạy Stage 2.[/]")
                return True

            if run_next:
                _run_from_stage(2)
            else:
                console.print("[dim]Bạn có thể chạy Stage 2-4 sau bằng lệnh 'resume' (r) hoặc '4' -> '5' -> '6'.[/]")
            return True
        else:
            console.print("[yellow]Chưa kéo được artifact mới từ Kaggle. Trạng thái resume vẫn được giữ nguyên.[/]")
            return False

    # Case 2: Interrupted Commercial API Phase 1a or Local/API Phase 1b
    if target == "local_1a":
        if Confirm.ask(
            f"Tiếp tục gọi Commercial API cho phần Phase 1a còn thiếu ([cyan]{', '.join(pending_1a.get('targets', []))}[/])?",
            default=True,
        ):
            ok_1a = cmd_generate(
                from_run_all=(pending_1a.get("pipeline_mode") == "run_all"),
                resume_pending=pending_1a,
            )
            if ok_1a and allow_pipeline_continue and Confirm.ask(
                "Chạy tiếp Stage 2 (validate) ➔ Stage 3 (analyze) ➔ Stage 4 (evaluate)?",
                default=(pending_1a.get("pipeline_mode") == "run_all") or True,
            ):
                _run_from_stage(2)
            return bool(ok_1a)
        return False

    if target == "local_1b":
        if Confirm.ask(
            f"Tiếp tục chạy nốt Phase 1b (Local/API) cho targets [cyan]{', '.join(pending_1b.get('targets', []))}[/]?",
            default=True,
        ):
            ok_1b = cmd_binary_llm(auto_confirm=True, resume_pending=pending_1b)
            if ok_1b and allow_pipeline_continue and Confirm.ask(
                "Chạy tiếp Stage 2 (validate) ➔ Stage 3 (analyze) ➔ Stage 4 (evaluate)?",
                default=True,
            ):
                _run_from_stage(2)
            return bool(ok_1b)
        return False

    # Case 3: Interrupted at Stage 2, Stage 3 (or strace-only), or Stage 4
    if target == "stage_2":
        if Confirm.ask("Chạy tiếp từ [bold cyan]Stage 2 (validate) ➔ Stage 3 (analyze) ➔ Stage 4 (evaluate)[/]?", default=True):
            _run_from_stage(2)
            return True
        return False

    if target == "stage_3_strace":
        choice = Prompt.ask(
            "Stage 3 đã có Radare2 (metrics.csv). Chọn cách nối tiếp",
            choices=["strace", "full", "skip"],
            default="strace",
        )
        if choice == "skip":
            return False
        _run_from_stage(3, strace_only=(choice == "strace"))
        return True

    if target == "stage_3":
        if Confirm.ask("Chạy tiếp từ [bold cyan]Stage 3 (analyze) ➔ Stage 4 (evaluate)[/]?", default=True):
            _run_from_stage(3)
            return True
        return False

    if target == "stage_4":
        if Confirm.ask("Chạy tiếp [bold cyan]Stage 4 (evaluate & báo cáo)[/]?", default=True):
            _run_from_stage(4)
            return True
        return False

    # Case 4: Complete or Fresh — still allow checking Kaggle checkpoints manually
    if target == "complete":
        console.print("[bold green]✔ Pipeline hiện tại đã hoàn tất tới Stage 4.[/]")
        if Confirm.ask("Bạn vẫn muốn kiểm tra / kéo bản mới từ Kaggle Kernel & Checkpoint Dataset không?", default=False):
            pulled_ok = _choose_and_pull_checkpoint(cfg, pending)
            if pulled_ok and allow_pipeline_continue and Confirm.ask("Chạy lại Stage 2 ➔ Stage 3 ➔ Stage 4 cho bản vừa kéo?", default=True):
                _run_from_stage(2)
            return bool(pulled_ok)
        return True

    # target == "fresh"
    if Confirm.ask("Chưa có artifact cục bộ. Quét Kaggle Kernel & Checkpoint Dataset để kéo bản đã chạy về không?", default=True):
        pulled_ok = _choose_and_pull_checkpoint(cfg, pending)
        if pulled_ok and allow_pipeline_continue:
            if Confirm.ask("Tiếp tục chạy Stage 2 (validate) ➔ Stage 3 (analyze) ➔ Stage 4 (evaluate)?", default=True):
                _run_from_stage(2)
        return bool(pulled_ok)
    return False


def cmd_baselines(
    auto_confirm: bool = False,
    target_mode: str = "paper_core",
    target_files: Optional[List[str]] = None,
    skip_incomplete_guard: bool = False,
) -> bool:
    """Generate non-LLM traditional baselines (Compiler Flags -O0/-O1/-O3/-Os/-O2-noinline + MetaMe)."""
    render_header()
    if not auto_confirm and not skip_incomplete_guard:
        if _guard_incomplete_run_before_start("Phase 1c (baselines)", interactive=True) != "proceed":
            return False
    from src.stage1_generator.traditional_baselines import (
        generate_traditional_baselines, is_metame_available, COMPILER_PRESETS
    )

    benchmarks = _get_benchmark_sources()
    if not benchmarks:
        console.print(f"[bold red]✘ No standalone C benchmark files found in {SOURCE_DIR}![/]")
        return False

    if not _preflight_environment(
        stage_name="Phase 1c (baselines)",
        required_bins=[("gcc", "Cài GCC (vd: sudo apt install build-essential trong WSL/Linux)")],
        wsl_hint=True,
    ):
        return False

    if target_files:
        selected_files = list(target_files)
    elif auto_confirm:
        if target_mode == "all":
            selected_files = [bm["file"] for bm in benchmarks]
        else:
            selected_files = [bm["file"] for bm in benchmarks if bm["is_core"]] or [bm["file"] for bm in benchmarks]
    else:
        console.print("[bold cyan]Phase 1c: Non-LLM Traditional Baselines (Compiler Flags & MetaMe)[/]\n")
        picked = _prompt_matched_benchmark_selection(
            table_title="Available C Benchmarks for Traditional Baselines (Input từ source/)",
            cfg=load_config(),
            show_orig_col=True,
        )
        if not picked:
            return False
        selected_files = [bm["file"] for bm in picked]

    metame_ok = is_metame_available()
    metame_n = 3
    if metame_ok and not auto_confirm:
        m_in = Prompt.ask("Số biến thể MetaMe cho mỗi benchmark (khuyến nghị 3-5)", default="3").strip()
        if m_in.isdigit() and 1 <= int(m_in) <= 10:
            metame_n = int(m_in)

    from src.paper_guide import render_gcc_flags_legend
    render_gcc_flags_legend(console)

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
        return False

    update_pipeline_state("1c", "in_progress")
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
    if ok_cnt == 0:
        update_pipeline_state("1c", "interrupted", note="0 baseline binaries built")
        console.print("[bold red]✘ Không biên dịch được baseline nào (0 ok). Kiểm tra lại GCC / thư viện liên kết (-lssl, -lmicrohttpd).[/]\n")
        return False
    update_pipeline_state("1c", "done")
    console.print(f"\n[bold green]✔ Traditional baselines complete:[/] [cyan]{ok_cnt}/{len(recs)}[/] binaries built in [cyan]{BINARIES_DIR}/[/]\n")
    return True


def _print_binllm_audit_table(stats: list):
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


def cmd_binary_llm(
    auto_confirm: bool = False,
    target_mode: str = "paper_core",
    resume_pending: Optional[dict] = None,
    skip_incomplete_guard: bool = False,
) -> bool:
    """Exploratory Binary-Level LLM Mutation via Kaggle GPU T4 or Local/API (objdump -> LLM -> Keystone/rasm2 + rollback)."""
    render_header()
    from src.stage1_generator.binary_llm_mutator import run_binary_llm_campaign, _find_keystone_python
    from src.stage2_validator.compiler import compile_all

    cfg = load_config()
    engine = cfg.get("engine", "kaggle_gpu")
    model = cfg.get("model", "qwen2.5-coder:7b")

    if not resume_pending and not auto_confirm and not skip_incomplete_guard:
        if _guard_incomplete_run_before_start("Phase 1b (bin-llm)", interactive=True) != "proceed":
            return False

    has_objdump = bool(shutil.which("objdump"))
    has_asm = bool(_find_keystone_python() or shutil.which("rasm2"))
    local_tools_ok = has_objdump and has_asm

    # Decide execution backend: Kaggle GPU vs Local/API
    exec_backend = "local"
    if resume_pending:
        exec_backend = "local"
    elif engine == "kaggle_gpu":
        if auto_confirm:
            exec_backend = "local" if local_tools_ok else "kaggle"
        else:
            default_be = "kaggle" if not local_tools_ok else "kaggle"
            be_tbl = Table(box=box.ROUNDED, title="[bold cyan]Chọn Môi Trường Thực Thi Phase 1b (Binary-LLM)[/]")
            be_tbl.add_column("Lựa chọn", style="bold yellow", width=10)
            be_tbl.add_column("Môi trường", style="bold white", width=26)
            be_tbl.add_column("Chi tiết & Công cụ", style="cyan")
            be_tbl.add_row(
                "1 / kaggle",
                "Kaggle GPU T4 (Cloud)",
                "Cài binutils/gcc/keystone trên Kaggle, dùng Ollama GPU + Checkpoint/Resume",
            )
            be_tbl.add_row(
                "2 / local",
                "Local / Tunnel Ollama",
                f"objdump={'OK' if has_objdump else 'Missing'} | Keystone/rasm2={'OK' if has_asm else 'Missing'} (có incremental checkpoint)",
            )
            console.print(be_tbl)
            be_in = Prompt.ask("Chọn backend Phase 1b ([dim]1=kaggle, 2=local, 0=hủy[/])", default=default_be).strip().lower()
            if be_in in ["0", "back", "b", "cancel"]:
                return False
            exec_backend = "local" if be_in in ["2", "local", "l"] else "kaggle"

    if exec_backend == "local" and not local_tools_ok:
        console.print(Panel(
            f"[bold red]✘ Thiếu công cụ Local cho Phase 1b (bin-llm):[/]\n"
            f"  • objdump : {'[green]OK[/]' if has_objdump else '[red]Missing (binutils)[/]'}\n"
            f"  • Keystone / rasm2 : {'[green]OK[/]' if has_asm else '[red]Missing (pip install keystone-engine hoặc cài radare2/rasm2 trong WSL)[/]'}\n"
            f"[dim]Mẹo: Nếu đang chạy trên Windows hoặc thiếu toolchain, hãy chọn backend [bold yellow]kaggle[/] để chạy trực tiếp trên Kaggle Linux GPU![/]",
            box=box.ROUNDED, border_style="red"
        ))
        return False

    benchmarks = _get_benchmark_sources()
    if not benchmarks:
        console.print(f"[bold red]✘ No standalone C benchmark files found in {SOURCE_DIR}![/]")
        return False

    if resume_pending:
        targets = list(resume_pending.get("targets", []))
        binllm_n = int(resume_pending.get("variants_per_target", 3) or 3)
        ollama_url = resume_pending.get("ollama_url", cfg.get("ollama_url", "http://localhost:11434"))
    elif auto_confirm:
        if target_mode == "all":
            targets = [bm["stem"] for bm in benchmarks]
        else:
            targets = [bm["stem"] for bm in benchmarks if bm["is_core"]] or [bm["stem"] for bm in benchmarks]
        binllm_n = 3
        ollama_url = cfg.get("ollama_url", "http://localhost:11434")
    else:
        console.print("[bold cyan]Phase 1b: Binary-Level LLM Mutation (Paper Section 5.3)[/]\n")
        picked = _prompt_matched_benchmark_selection(
            table_title="Available Targets for Binary-Level LLM (Input từ source/ & binaries/)",
            cfg=cfg,
            show_orig_col=True,
        )
        if not picked:
            return False
        targets = [bm["stem"] for bm in picked]
        binllm_n = 3
        b_in = Prompt.ask("Số ứng viên Binary-LLM mỗi benchmark (Paper §5.3 dùng 3)", default="3").strip()
        if b_in.isdigit() and 1 <= int(b_in) <= 5:
            binllm_n = int(b_in)
        ollama_url = cfg.get("ollama_url", "http://localhost:11434")

    if exec_backend == "kaggle":
        update_pipeline_state("1b", "in_progress", flow="binary_llm")
        latest_sources = {}
        for f in sorted(glob.glob(os.path.join(SOURCE_DIR, "*.c"))):
            with open(f, "r", encoding="utf-8") as sf:
                latest_sources[os.path.basename(f)] = sf.read()
        latest_prompts = _collect_prompts_payload()
        latest_tests, latest_modules = _collect_binllm_kaggle_payload()
        target_files = [f"{t}.c" if not t.endswith(".c") else t for t in targets]
        total_1b = len(target_files) * binllm_n

        payload_data = {
            "sources": latest_sources,
            "prompts": latest_prompts,
            "tests": latest_tests,
            "modules": latest_modules,
        }
        job_data = {
            "mode": "binary_llm",
            "targets": target_files,
            "variants_per_target": binllm_n,
            "max_functions": 8,
            "model": model,
        }
        summary_lines = (
            f"[bold cyan]Mode:[/] [magenta]binary_llm[/] (ELF -O2 ➔ objdump ➔ LLM patches ➔ Keystone ➔ Test + Rollback)\n"
            f"[bold cyan]Targets ([yellow]{len(target_files)}[/]):[/] [cyan]{', '.join(target_files)}[/]\n"
            f"[bold cyan]Candidates/target:[/] [yellow]{binllm_n}[/] (tổng [bold green]{total_1b} binary runs[/])"
        )
        ok = _dispatch_kaggle_notebook_job(
            cfg=cfg,
            job_mode="binary_llm",
            payload_data=payload_data,
            job_data=job_data,
            total_tasks=total_1b,
            panel_title="[bold green]Phase 1b: Binary-Level LLM Mutation (Kaggle GPU)[/]",
            summary_body=summary_lines,
            pipeline_mode="binary_llm",
            commit_label=", ".join(target_files),
        )
        if ok:
            update_pipeline_state("1b", "done")
            rows = _read_jsonl_rows(os.path.join(RESULTS_DIR, "binary_llm_patches.jsonl"))
            if rows:
                _print_binllm_audit_table(rows)
        elif load_pending_job():
            update_pipeline_state("1b", "awaiting_pull")
        return ok

    # Local Ollama / Commercial API Path — verify binary tooling first
    from src.stage1_generator.binary_llm_mutator import _find_keystone_python
    missing_orig = [
        t for t in targets
        if not os.path.exists(os.path.join(BINARIES_DIR, f"{t}__ORIGINAL"))
        and not os.path.exists(os.path.join(BINARIES_DIR, f"{t}__ORIGINAL.exe"))
    ]
    req_bins_1b = [("objdump", "Cài binutils (sudo apt install binutils trong WSL/Linux)")]
    if missing_orig:
        req_bins_1b.append(("gcc", "Cài GCC để biên dịch *_ORIGINAL (sudo apt install build-essential)"))
    has_asm_engine = bool(_find_keystone_python() or shutil.which("rasm2"))
    if not _preflight_environment(
        stage_name="Phase 1b (bin-llm local)",
        required_bins=req_bins_1b,
        extra_checks=[(has_asm_engine, "keystone-engine hoặc rasm2", "pip install keystone-engine (hoặc cài radare2 để có rasm2)")],
        wsl_hint=True,
    ):
        return False

    llm_note = ""
    if engine == "kaggle_gpu" and not resume_pending:
        ok_ol, ollama_url, llm_note = _preflight_local_ollama(cfg, ollama_url, interactive=(not auto_confirm))
        if not ok_ol:
            return False
        model = cfg.get("model", model)
    elif engine == "commercial_api":
        if not cfg.get("api_key"):
            console.print(f"[bold red]✘ {cfg.get('api_provider', '').upper()} API Key is missing![/]")
            if auto_confirm:
                return False
            key_in = Prompt.ask(f"Enter {cfg.get('api_provider', '').upper()} API Key ([dim]'back' to cancel[/])", password=True)
            if key_in.lower() in ["back", "b"]:
                return False
            cfg["api_key"] = key_in.strip()
            save_config(cfg)
        if not _run_commercial_preflight_gate(cfg, interactive=(not auto_confirm), allow_reconfigure=(not auto_confirm)):
            return False
        model = cfg.get("model", model)
        llm_note = f"[green]Preflight OK ({cfg.get('api_provider', 'openrouter').upper()})[/]"

    while True:
        console.print(Panel(
            f"[bold cyan]Phase 1b: Binary-Level LLM Mutation (Local/API + Incremental Checkpoint)[/]\n"
            f"Pipeline: [white]ELF -O2 -> objdump -> LLM function patches -> Keystone/rasm2 -> Test + Rollback[/]\n"
            f"Engine: [yellow]{engine}[/] | Model: [bold yellow]{model}[/]"
            + (f"\nLLM Endpoint: {llm_note}" if llm_note else "") + "\n"
            f"Targets ([cyan]{len(targets)}[/]): [cyan]{', '.join(targets)}[/] ([yellow]{binllm_n} candidates/file[/], rollback if 0 patches)",
            box=box.ROUNDED
        ))

        if auto_confirm:
            break
        if engine == "commercial_api":
            act_1b = Prompt.ask(
                "Run exploratory binary-level LLM mutation now? ([green]y[/]=chạy, [yellow]m[/]=đổi model, [red]n[/]=hủy)",
                choices=["y", "yes", "m", "model", "n", "no"],
                default="y",
            ).strip().lower()
            if act_1b in ("y", "yes"):
                break
            if act_1b in ("n", "no"):
                return False
            picked_m = _prompt_commercial_model_selection(
                provider=cfg.get("api_provider", "openrouter"),
                api_key=cfg.get("api_key", ""),
                default_model=model,
                offer_live_probe=False,
            )
            if picked_m:
                cfg["model"] = picked_m
                save_config(cfg)
                if not _run_commercial_preflight_gate(cfg, interactive=True, allow_reconfigure=True):
                    return False
                model = cfg.get("model", model)
                llm_note = f"[green]Preflight OK ({cfg.get('api_provider', 'openrouter').upper()})[/]"
        else:
            if not Confirm.ask("Run exploratory binary-level LLM mutation now?", default=True):
                return False
            break

    # Ensure ORIGINAL binaries exist
    missing = [
        t for t in targets
        if not os.path.exists(os.path.join(BINARIES_DIR, f"{t}__ORIGINAL"))
        and not os.path.exists(os.path.join(BINARIES_DIR, f"{t}__ORIGINAL.exe"))
    ]
    if missing:
        with console.status("[bold green]Compiling ORIGINAL binaries first...", spinner="dots"):
            compile_all(SOURCE_DIR, VARIANTS_DIR, BINARIES_DIR, RESULTS_DIR)

    pending_1b = {
        "status": "in_progress",
        "targets": targets,
        "variants_per_target": binllm_n,
        "total_tasks": len(targets) * binllm_n,
        "model": model,
        "engine": engine,
        "ollama_url": ollama_url,
        "started_at": time.strftime("%Y-%m-%dT%H:%M:%S"),
    }
    save_local_binllm_pending(pending_1b)
    update_pipeline_state("1b", "in_progress")

    try:
        with Progress(
            SpinnerColumn(),
            TextColumn("[bold cyan]{task.description}"),
            BarColumn(),
            TextColumn("[progress.percentage]{task.percentage:>3.0f}%"),
            console=console,
        ) as prog:
            p_task = prog.add_task("[bold green]Binary-LLM Patching...", total=len(targets) * binllm_n)

            def _on_binllm_item(idx, total, st, skipped=False):
                tag = "SKIP (ckpt)" if skipped else ("PASS" if st.get("success") else "0 PATCH")
                prog.update(p_task, completed=idx, description=f"[bold green]Binary-LLM:[/] {st.get('binary', '')} [{tag}]")

            stats = run_binary_llm_campaign(
                binaries_dir=BINARIES_DIR,
                tests_dir=TESTS_DIR,
                results_dir=RESULTS_DIR,
                cfg=cfg,
                targets=targets,
                variants_per_target=binllm_n,
                ollama_url=ollama_url,
                resume_existing=True,
                on_item=_on_binllm_item,
            )
    except (KeyboardInterrupt, EOFError):
        pending_1b["status"] = "interrupted"
        save_local_binllm_pending(pending_1b)
        update_pipeline_state("1b", "interrupted")
        console.print("\n[yellow]Đã tạm dừng Phase 1b (Ctrl+C). Tiến độ đã lưu vào binary_llm_patches.jsonl — gõ 'resume' (r) để chạy tiếp các ứng viên còn lại![/]")
        return False

    clear_local_binllm_pending()
    update_pipeline_state("1b", "done")
    _print_binllm_audit_table(stats)
    _sync_github_repo(reason=f"phase 1b binary-llm ({', '.join(targets)})")
    return True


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


def cmd_validate(auto_confirm: bool = False) -> bool:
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

    if n_src == 0 and n_var == 0 and n_bin_existing == 0:
        console.print("[bold red]✘ Không tìm thấy file nguồn .c hay binary nào để validate.[/]")
        return False

    if (n_src > 0 or n_var > 0) and not _preflight_environment(
        stage_name="Stage 2 (validate)",
        required_bins=[("gcc", "Cài GCC (vd: sudo apt install build-essential trong WSL/Linux)")],
        wsl_hint=True,
    ):
        return False

    if n_var == 0 and n_bin_existing == 0 and not auto_confirm:
        if Confirm.ask("No LLM variants or baseline binaries yet. Generate traditional baselines (Compiler Flags + MetaMe) first?", default=True):
            cmd_baselines(auto_confirm=True)

    if not auto_confirm and not Confirm.ask("Execute compilation, tests, and Phase 2 checklist now? ([dim]'n' to cancel[/])", default=True):
        console.print("[yellow]Validation cancelled.[/]")
        return False

    update_pipeline_state("2", "in_progress")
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
    if not checklist and ok_comp == 0:
        update_pipeline_state("2", "interrupted", note="0 binaries compiled/validated")
        console.print("[bold red]✘ Không có binary nào vượt qua biên dịch/checklist Stage 2.[/]\n")
        return False
    update_pipeline_state("2", "done")
    console.print(f"[dim]Saved -> {os.path.join(RESULTS_DIR, 'phase2_checklist.csv')}[/]")
    console.print("[dim]Next Step: Run [bold yellow]5 (analyze)[/] to extract Radare2 metrics and strace.[/]\n")
    return True


def cmd_analyze(auto_confirm: bool = False, strace_only: bool = False) -> bool:
    """Run Radare2 and strace analysis (supports strace_only resume when metrics.csv already exists)."""
    render_header()
    from src.stage2_validator.tester import filter_binaries_by_phase2

    bins = get_all_binary_files()
    if not bins:
        console.print(f"[bold red]✘ No compiled binaries found in {BINARIES_DIR}. Run Stage 2 (validate) or baselines first![/]")
        return False

    bin_pairs = [(os.path.basename(b), b) for b in bins]
    retained_bins, excluded_bins = filter_binaries_by_phase2(bin_pairs, RESULTS_DIR)
    if not retained_bins:
        console.print(
            f"[bold red]✘ Không có binary nào đạt Phase 2 Gate (RETAIN) để phân tích![/] "
            f"(Tổng {len(bins)} binary trên đĩa, {len(excluded_bins)} bị DROP). Hãy chạy Stage 2 (validate) hoặc kiểm tra lại biến thể."
        )
        return False

    has_orig_bin = any("__ORIGINAL" in name for name, _ in retained_bins)
    if not has_orig_bin:
        console.print("[bold yellow]⚠ Cảnh báo: Không thấy binary *__ORIGINAL trong nhóm RETAIN — các chỉ số delta/cosine so với gốc có thể bị thiếu.[/]")

    any_bins_s3 = [(['r2', 'radare2'], 'r2 / radare2', 'Cài radare2 (sudo apt install radare2)')] if not strace_only else []
    req_mods_s3 = [('r2pipe', 'pip install r2pipe')] if not strace_only else []
    req_bins_s3 = [('strace', 'Cài strace (sudo apt install strace trong WSL/Linux)')]
    if not _preflight_environment(
        stage_name="Stage 3 (analyze)",
        required_bins=req_bins_s3,
        any_of_bins=any_bins_s3,
        required_modules=req_mods_s3,
        wsl_hint=True,
    ):
        return False

    if not shutil.which("gcc"):
        console.print("[yellow]⚠ Không thấy `gcc` trên PATH: Stage 3b sẽ bỏ qua lọc nhiễu loader `empty.c` (Loader% = 0).[/]")

    from src.stage3_analyzer.metrics_r2 import analyze_all_binaries
    from src.stage3_analyzer.tracer_strace import trace_all_binaries

    mode_lbl = "strace-only resume (metrics.csv đã có)" if strace_only else "Radare2 + strace"
    console.print(Panel(
        f"[bold cyan]Stage 3: Static & Dynamic Metric Extraction ({mode_lbl})[/]\n"
        f"Binaries on disk: [yellow]{len(bins)}[/] | Retained by Phase 2 Gate: [bold green]{len(retained_bins)}[/]"
        + (f" ([red]{len(excluded_bins)} dropped[/])" if excluded_bins else "") + "\n"
        f"Engine 1: [cyan]Radare2[/] (Extracts both paper_m1..m8 & fixed_m1..m8 + magnification)\n"
        f"Engine 2: [cyan]strace[/] (3-gram Cosine similarity + loader-noise filtering)\n"
        f"Target output: [green]{RESULTS_DIR}/metrics.csv[/]",
        box=box.ROUNDED
    ))

    if not auto_confirm and not Confirm.ask("Execute metric extraction now? ([dim]'n' to cancel[/])", default=True):
        console.print("[yellow]Analysis cancelled.[/]")
        return False

    update_pipeline_state("3", "in_progress")
    meta_path = os.path.join(VARIANTS_DIR, "metadata.jsonl")

    if strace_only and os.path.exists(os.path.join(RESULTS_DIR, "metrics.csv")):
        r2_rows = _read_csv_rows(os.path.join(RESULTS_DIR, "metrics.csv"))
        console.print(f"[green]✔ Giữ lại {len(r2_rows)} dòng metrics Radare2 hiện có trong results/metrics.csv.[/]")
    else:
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
        r2_vars = [r for r in r2_rows if r.get("type") != "ORIGINAL"]
        if r2_vars:
            from src.paper_guide import render_threshold_notes
            h_chg_n = sum(1 for r in r2_vars if r.get("hash_changed_vs_base"))
            mags = [float(r.get("r2_m1_magnification", 0.0) or 0.0) for r in r2_rows]
            avg_mag = sum(mags) / len(mags) if mags else 0.0
            max_mag = max(mags) if mags else 0.0
            render_threshold_notes(console, [
                ("H≠ & Δ% m1", "[dim]✔ = đổi hash SHA-256  |  Δ% m1 > ±100% hay chỉ là bơm/nén độ dài code[/]"),
                ("Paper (Mag)", "[dim]≈1.0x chuẩn  |  >1.5x bị lỗi pdj 256B phóng đại giả[/]"),
                ("CF/MV/AL/MM", "[dim]% 4 nhóm lệnh — lệch nhiều so với *__ORIGINAL mà pass test = đổi thuật toán thật[/]"),
                ("Fn / CC / Im", "[dim]Fn & CC tăng = có tách hàm/nhánh  |  Im gần như giữ nguyên là bình thường[/]"),
                ("Hiện có (3a)", f"[white]H≠={h_chg_n}/{len(r2_vars)} đổi hash  |  Paper Mag TB={avg_mag:.2f}x (tối đa {max_mag:.2f}x)[/]"),
            ])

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
        st_lds = [float(s.get("loader_noise_pct", 0.0) or 0.0) for s in strace_rows]
        st_cas = [float(s.get("ngram_3_cosine_app_only", 0.0) or 0.0) for s in strace_rows]
        if st_lds:
            from src.paper_guide import render_threshold_notes
            render_threshold_notes(console, [
                ("Total / App / Uniq", "[dim]Total = mọi syscall lúc chạy  |  App = sau khi trừ khởi động Linux  |  Uniq = số loại syscall[/]"),
                ("Loader%", "[dim]<30% mẫu chạy nhiều I/O/thư viện  |  >=50% mẫu ngắn/ít I/O, đa số syscall là ld.so khởi động[/]"),
                ("Cos(Raw) / Cos(App)", "[dim]Cos(Raw) dễ vọt ~1.0 vì Loader%  |  Cos(App): >=0.950 y hệt gốc (EDR vẫn bắt), 0.700–0.949 lệch nhẹ, <0.700 khác hẳn[/]"),
                ("Hiện có (3b)", f"[white]{len(strace_rows)} mẫu  |  Loader% TB={sum(st_lds)/len(st_lds):.1f}%  |  Cos(App) TB={sum(st_cas)/len(st_cas):.3f}[/]"),
            ])

    if r2_rows or strace_rows:
        from src.paper_guide import get_analyze_legend_sections, render_legend_sections
        render_legend_sections(console, "CHÚ THÍCH CHỈ SỐ RADARE2 & STRACE (STAGE 3)", get_analyze_legend_sections())

    if not r2_rows and not strace_rows:
        update_pipeline_state("3", "interrupted", note="Stage 3 produced no metrics/traces")
        console.print("[bold red]✘ Stage 3 không thu được dữ liệu Radare2 hay strace.[/]\n")
        return False

    update_pipeline_state("3", "done")
    console.print(f"\n[bold green]✔ Analysis stage finished![/] Saved -> [cyan]{RESULTS_DIR}/metrics.csv[/] & [cyan]{RESULTS_DIR}/syscall_traces.csv[/]")
    console.print("[dim]Next Step: Run [bold yellow]6 (evaluate)[/] to compute divergence, charts & YARA report.[/]\n")
    return True


def _eval_binary_set(eval_csv_path: str) -> set:
    """Return non-ORIGINAL binary names from an evaluation or distance CSV."""
    if not os.path.isfile(eval_csv_path) or os.path.getsize(eval_csv_path) == 0:
        return set()
    rows = _read_csv_rows(eval_csv_path)
    return {str(r.get("binary") or "").strip() for r in rows if r.get("type") != "ORIGINAL" and r.get("binary")}


def _compute_eval_input_sha() -> str:
    """Compute combined SHA-256 of Stage 2/3 artifacts consumed by Stage 4 evaluate."""
    h = hashlib.sha256()
    for fname in ("metrics.csv", "syscall_traces.csv", "test_status.csv", "phase2_checklist.csv"):
        fpath = os.path.join(RESULTS_DIR, fname)
        if os.path.isfile(fpath):
            h.update(fname.encode("utf-8"))
            with open(fpath, "rb") as f:
                h.update(f.read())
    return h.hexdigest()


def _resolve_evaluate_snapshot_dir(m_rows: list, auto_confirm: bool) -> Optional[str]:
    """Choose Archive Snapshot dir: prompt to overwrite when duplicate data or partial predecessor is found."""
    from datetime import datetime

    run_ts = datetime.now().strftime("%Y-%m-%d_%H%M%S")
    default_dir = os.path.join(RESULTS_DIR, run_ts)
    suffix = 1
    while os.path.exists(default_dir):
        default_dir = os.path.join(RESULTS_DIR, f"{run_ts}_{suffix}")
        suffix += 1

    non_orig_m = [r for r in m_rows if r.get("type") != "ORIGINAL"]
    cur_bins = {str(r.get("binary") or "").strip() for r in non_orig_m if r.get("binary")}
    cur_input_sha = _compute_eval_input_sha()
    last_arch = (load_pipeline_state() or {}).get("last_stage4_archive")

    snapshots = _discover_report_snapshots()
    matched_snap: Optional[dict] = None
    match_kind = ""

    for snap in snapshots:
        meta = _load_json_dict(os.path.join(snap["path"], "run_meta.json")) or {}
        if meta.get("input_sha") and meta.get("input_sha") == cur_input_sha:
            matched_snap = snap
            match_kind = "duplicate"
            break
        snap_bins = _eval_binary_set(os.path.join(snap["path"], "consolidated_evaluation.csv"))
        if not snap_bins:
            snap_bins = _eval_binary_set(os.path.join(snap["path"], "distance_matrix.csv"))
        if cur_bins and snap_bins == cur_bins and len(non_orig_m) == snap.get("rows_non_orig", len(snap_bins)):
            matched_snap = snap
            match_kind = "duplicate"
            break

    if matched_snap is None and cur_bins:
        cur_sources = {str(r.get("source") or "") for r in non_orig_m}
        for snap in snapshots:
            snap_bins = _eval_binary_set(os.path.join(snap["path"], "consolidated_evaluation.csv"))
            if snap_bins and snap_bins < cur_bins:
                if snap["archive"] == last_arch:
                    matched_snap = snap
                    match_kind = "partial_upgrade"
                    break
                if not auto_confirm and set(snap.get("sources") or []) <= cur_sources:
                    matched_snap = snap
                    match_kind = "subset_other"
                    break

    if matched_snap is None:
        os.makedirs(default_dir, exist_ok=True)
        return default_dir

    arch_name = matched_snap["archive"]
    if match_kind == "duplicate":
        reason = f"Dữ liệu Stage 3 lần này trùng hoàn toàn với snapshot [cyan]{arch_name}[/] ({matched_snap['rows_non_orig']} mẫu)."
        default_pick = "1"
    elif match_kind == "partial_upgrade":
        reason = f"Snapshot hiện tại [cyan]{arch_name}[/] mới xong [yellow]{matched_snap['rows_non_orig']}[/] mẫu; lượt này hoàn tất lên [green]{len(non_orig_m)}[/] mẫu."
        default_pick = "1"
    else:
        reason = f"Snapshot cũ [cyan]{arch_name}[/] ({matched_snap['rows_non_orig']} mẫu) là tập con của lần này ({len(non_orig_m)} mẫu)."
        default_pick = "2"

    if auto_confirm:
        overwrite = match_kind in ("duplicate", "partial_upgrade")
        if overwrite:
            console.print(f"[yellow]↻ {reason} Tự động ghi đè lên [cyan]{arch_name}[/] để tránh tạo bản sao.[/]")
    else:
        console.print(Panel(
            f"[bold yellow]⚠ Phát hiện Archive Snapshot liên quan:[/] [cyan]{arch_name}[/]\n"
            f"  • {reason}\n"
            f"  • Models cũ: [white]{', '.join(matched_snap.get('models') or []) or '-'}[/] | Methods: [white]{', '.join(matched_snap.get('methods') or []) or '-'}[/]",
            title="[bold yellow]Kiểm Tra Trùng / Bản Chưa Đầy Đủ Trước Khi Lưu Snapshot[/]",
            box=box.ROUNDED,
            border_style="yellow",
        ))
        print(f"  1. Ghi đè cập nhật lên bản cũ ({arch_name})" + (" — Khuyên dùng (không tạo bản sao)" if default_pick == "1" else ""))
        print(f"  2. Tạo thêm snapshot mới riêng biệt ({os.path.basename(default_dir)})" + (" — Khuyên dùng (giữ cả phiên cũ)" if default_pick == "2" else ""))
        print("  0. Hủy Stage 4")
        pick = Prompt.ask("Chọn thao tác", choices=["0", "1", "2"], default=default_pick).strip()
        if pick == "0":
            return None
        overwrite = (pick == "1")

    if overwrite:
        target_dir = matched_snap["path"]
        for fn in os.listdir(target_dir):
            fp = os.path.join(target_dir, fn)
            if os.path.isfile(fp) and (fn.endswith(".png") or fn.startswith("pairwise_matrix_") or fn == "run_meta.json"):
                _remove_file_quiet(fp)
        return target_dir

    os.makedirs(default_dir, exist_ok=True)
    return default_dir


def cmd_evaluate(auto_confirm: bool = False) -> bool:
    """Compute Euclidean Divergence, Charts, YARA reports, and Consolidated Table."""
    render_header()

    if not _preflight_environment(
        stage_name="Stage 4 (evaluate)",
        required_modules=[
            ("numpy", "pip install numpy"),
            ("pandas", "pip install pandas"),
            ("matplotlib", "pip install matplotlib"),
        ],
    ):
        return False

    from datetime import datetime
    from src.stage4_evaluator.distance import compute_distances
    from src.stage4_evaluator.yara_eval import evaluate_yara
    from src.stage4_evaluator.visualizer import generate_charts
    from src.stage4_evaluator.reporter import generate_summary

    metrics_csv = os.path.join(RESULTS_DIR, "metrics.csv")
    if not os.path.exists(metrics_csv):
        console.print(f"[bold red]✘ {metrics_csv} not found. Run Stage 3 (analyze) first![/]")
        return False

    m_rows = _read_csv_rows(metrics_csv)
    if not m_rows:
        console.print(f"[bold red]✘ {metrics_csv} đang trống (0 dòng). Hãy chạy lại Stage 3 (analyze)![/]")
        return False

    has_nonzero_m1 = any(float(r.get("fixed_m1", 0) or 0) > 0 for r in m_rows)
    if not has_nonzero_m1:
        console.print("[bold yellow]⚠ Cảnh báo: Tất cả `fixed_m1` trong metrics.csv đều = 0 (có thể Stage 3 Radare2 bị lỗi).[/]")
    if not os.path.exists(os.path.join(RESULTS_DIR, "syscall_traces.csv")):
        console.print("[yellow]⚠ Thiếu syscall_traces.csv — cột Sys Cos trong báo cáo sẽ để '-'.[/]")
    if not os.path.exists(os.path.join(RESULTS_DIR, "traditional_baselines.csv")):
        console.print("[yellow]⚠ Thiếu traditional_baselines.csv — chưa có đối chứng DivRatio với baseline 1c.[/]")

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
        return False

    date_res_dir = _resolve_evaluate_snapshot_dir(m_rows, auto_confirm=auto_confirm)
    if not date_res_dir:
        console.print("[yellow]Evaluation cancelled.[/]")
        return False

    update_pipeline_state("4", "in_progress")
    archive_name = os.path.basename(date_res_dir)
    cur_input_sha = _compute_eval_input_sha()

    dist_csv = os.path.join(RESULTS_DIR, "distance_matrix.csv")
    summary_md = os.path.join(RESULTS_DIR, "FINAL_SUMMARY.md")

    compute_distances(metrics_csv, dist_csv, date_res_dir=date_res_dir)
    evaluate_yara(BINARIES_DIR, RESULTS_DIR, date_str=archive_name, date_res_dir=date_res_dir)
    generate_charts(RESULTS_DIR, date_res_dir=date_res_dir)
    merged_df = generate_summary(RESULTS_DIR, summary_md, date_res_dir=date_res_dir)
    for aux_name in (
        "metrics.csv",
        "phase2_checklist.csv",
        "traditional_baselines.csv",
        "compile_status.csv",
        "test_status.csv",
        "syscall_traces.csv",
        "binary_llm_patches.jsonl",
    ):
        aux_src = os.path.join(RESULTS_DIR, aux_name)
        if os.path.isfile(aux_src):
            shutil.copy2(aux_src, os.path.join(date_res_dir, aux_name))
    n_var_archived = _archive_variants_to_snapshot(date_res_dir)

    snap_cfg = load_config()
    non_o_meta = (
        merged_df[merged_df["type"] != "ORIGINAL"]
        if (merged_df is not None and not merged_df.empty and "type" in merged_df.columns)
        else None
    )
    meta_payload = {
        "archive": archive_name,
        "created_at": datetime.now().isoformat(timespec="seconds"),
        "input_sha": cur_input_sha,
        "config_model": snap_cfg.get("model", ""),
        "config_engine": snap_cfg.get("engine", ""),
        "config_prompt_profile": snap_cfg.get("prompt_profile", ""),
        "models": sorted(non_o_meta["model"].dropna().astype(str).unique()) if (non_o_meta is not None and "model" in non_o_meta.columns) else [],
        "methods": sorted(non_o_meta["type"].dropna().astype(str).unique()) if (non_o_meta is not None and "type" in non_o_meta.columns) else [],
        "sources": sorted(non_o_meta["source"].dropna().astype(str).unique()) if (non_o_meta is not None and "source" in non_o_meta.columns) else [],
        "rows_total": int(len(merged_df)) if merged_df is not None else 0,
        "rows_non_orig": int(len(non_o_meta)) if non_o_meta is not None else 0,
        "variants_archived": n_var_archived,
    }
    _save_json_dict(os.path.join(date_res_dir, "run_meta.json"), meta_payload)
    update_pipeline_state(
        "4",
        "done",
        extra={
            "stage4_code_sha": _compute_stage4_code_hash(),
            "last_stage4_archive": archive_name,
        },
    )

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
        from src.paper_guide import get_report_legend_sections, render_legend_sections
        render_legend_sections(console, "CHÚ THÍCH CHỈ SỐ ĐÁNH GIÁ & PHẢN BIỆN PAPER (STAGE 4)", get_report_legend_sections())

    console.print(f"\n[bold green]✔ Final research summary generated successfully![/]")
    console.print(f"[bold yellow]➔ Report Path:[/]      [cyan]{summary_md}[/]")
    console.print(f"[bold yellow]➔ Master CSV:[/]       [cyan]{os.path.join(RESULTS_DIR, 'consolidated_evaluation.csv')}[/]")
    console.print(f"[bold yellow]➔ Archive Snapshot:[/] [cyan]{date_res_dir}[/]\n")
    _sync_github_repo(reason="stage 4 pipeline evaluation complete")
    return True


def _resolve_snapshot_selection(
    snapshots: List[dict],
    snapshot: Optional[str] = None,
    interactive: bool = False,
    action_label: str = "xem report",
    default_choice: str = "0",
) -> Tuple[bool, Optional[dict]]:
    """Resolve current workspace vs Archive Snapshot selection; returns (cancelled, selected_snap)."""
    if snapshot:
        req = snapshot.strip()
        if req.lower() in ("current", "root", "0"):
            return False, None
        if req.lower() == "latest":
            if not snapshots:
                console.print("[yellow]Chưa có Archive Snapshot nào trong results/.[/]")
                return True, None
            return False, snapshots[0]
        if req.isdigit() and 1 <= int(req) <= len(snapshots):
            return False, snapshots[int(req) - 1]
        matches = [s for s in snapshots if s["archive"] == req]
        if not matches:
            console.print(f"[bold red]✘ Không tìm thấy snapshot '{req}'.[/]")
            return True, None
        return False, matches[0]

    if interactive and snapshots:
        cur_diag = _inspect_pipeline_progress()
        s_tbl = Table(box=box.ROUNDED, title=f"[bold cyan]Chọn Phiên Bản Kết Quả Để {action_label}[/]")
        s_tbl.add_column("STT", style="bold yellow", justify="center", width=5)
        s_tbl.add_column("Phiên bản / Thư mục", style="bold white")
        s_tbl.add_column("Models", style="cyan")
        s_tbl.add_column("Methods", style="white")
        s_tbl.add_column("Benchmarks", style="magenta")
        s_tbl.add_column("Mẫu", justify="right", width=6)
        s_tbl.add_column("Code .c", justify="right", width=8)
        cur_state_lbl = (
            "[green]COMPLETE[/]"
            if cur_diag["resume_target"] == "complete"
            else ("[dim]FRESH[/]" if cur_diag["resume_target"] == "fresh" else "[yellow]INCOMPLETE[/]")
        )
        s_tbl.add_row("0", f"Workspace hiện tại (results/) [{cur_state_lbl}]", "-", "-", "-", "-", str(cur_diag["n_var"]))
        for idx, s in enumerate(snapshots, 1):
            v_cnt = s.get("variants_count", 0)
            s_tbl.add_row(
                str(idx),
                s["archive"],
                ", ".join(s["models"]) or "-",
                ", ".join(s["methods"]) or "-",
                ", ".join(s["sources"]) or "-",
                str(s["rows_non_orig"]),
                str(v_cnt) if v_cnt > 0 else "-",
            )
        console.print(s_tbl)
        raw_pick = Prompt.ask(
            f"Chọn STT {action_label} ([dim]0 = Workspace hiện tại, 1..N = Archive Snapshot, q = Hủy[/])",
            default=default_choice,
        ).strip()
        if raw_pick.lower() in ("q", "back", "cancel"):
            return True, None
        if raw_pick.isdigit() and 1 <= int(raw_pick) <= len(snapshots):
            return False, snapshots[int(raw_pick) - 1]
    return False, None


def cmd_report(snapshot: Optional[str] = None, interactive: bool = False):
    """Render comprehensive evaluation report for current workspace or a chosen Archive Snapshot."""
    import pandas as pd

    render_header()

    snapshots = _discover_report_snapshots()
    report_dir = RESULTS_DIR
    cancelled, selected_snap = _resolve_snapshot_selection(
        snapshots,
        snapshot=snapshot,
        interactive=interactive,
        action_label="xem report",
        default_choice="0",
    )
    if cancelled:
        return

    is_snapshot = selected_snap is not None
    if selected_snap is not None:
        report_dir = selected_snap["path"]
        console.print(Panel(
            f"[bold cyan]Đang xem Archive Snapshot hoàn chỉnh:[/] [bold white]{selected_snap['archive']}[/]\n"
            f"  • Models     : [cyan]{', '.join(selected_snap['models']) or '-'}[/]\n"
            f"  • Methods    : [white]{', '.join(selected_snap['methods']) or '-'}[/]\n"
            f"  • Benchmarks : [magenta]{', '.join(selected_snap['sources']) or '-'}[/]",
            box=box.ROUNDED,
            border_style="cyan",
        ))

    def _df_csv(fname: str) -> pd.DataFrame:
        p = os.path.join(report_dir, fname)
        if not os.path.exists(p) and is_snapshot:
            # Older snapshots only stored Stage 4 files; no fallback if partial unless absent
            pass
        if os.path.exists(p) and os.path.getsize(p) > 0:
            try:
                return pd.read_csv(p)
            except Exception:
                pass
        return pd.DataFrame()

    var_files = [] if is_snapshot else get_all_variant_files()
    bin_files = [] if is_snapshot else get_all_binary_files()
    binllm_rows = _read_jsonl_rows(os.path.join(report_dir, "binary_llm_patches.jsonl"))
    df_trad = _df_csv("traditional_baselines.csv")
    df_comp = _df_csv("compile_status.csv")
    df_test = _df_csv("test_status.csv")
    df_ck = _df_csv("phase2_checklist.csv")
    df_m = _df_csv("metrics.csv")
    df_d = _df_csv("distance_matrix.csv")
    df_s = _df_csv("syscall_traces.csv")
    df_y = _df_csv("yara_detection.csv")
    df_eval = _df_csv("consolidated_evaluation.csv")
    summary_md = os.path.join(report_dir, "FINAL_SUMMARY.md")
    png_files = sorted(glob.glob(os.path.join(report_dir, "*.png")))

    cfg = load_config()
    if is_snapshot:
        sync_diag = {"needed_steps": [], "missing_1a_stems": [], "cur_var_files": []}
    else:
        sync_diag = _analyze_pipeline_sync_and_coverage(
            cfg=cfg,
            variant_files=var_files,
            binary_files=bin_files,
            trad_rows=df_trad.to_dict("records") if not df_trad.empty else [],
            check_rows=df_ck.to_dict("records") if not df_ck.empty else [],
            metric_rows=df_m.to_dict("records") if not df_m.empty else [],
            strace_rows=df_s.to_dict("records") if not df_s.empty else [],
            eval_rows=df_eval.to_dict("records") if not df_eval.empty else [],
        )

    # 0. Report Scope (1a / 1b / 1c) & Downstream Re-run Check
    report_df = df_eval if not df_eval.empty else df_m
    branch_meta = [
        ("1a · LLM Source (generate)", "LLM", "3a"),
        ("1b · Binary LLM (bin-llm)", "BINARY_LLM", "3b"),
        ("1c · Compiler Flags (baselines)", "COMPILER_FLAG", "3c"),
        ("1c · MetaMe (baselines)", "METAME", "3c"),
    ]
    scope_lines = []
    for b_title, mtype, cmd_code in branch_meta:
        sub = (
            report_df[report_df["type"] == mtype]
            if (not report_df.empty and "type" in report_df.columns)
            else pd.DataFrame()
        )
        if not sub.empty:
            mdls = sorted(sub["model"].dropna().astype(str).unique()) if "model" in sub.columns else []
            srcs = sorted(sub["source"].dropna().astype(str).unique()) if "source" in sub.columns else []
            profs = sorted(p for p in sub["prompt_profile"].dropna().astype(str).unique() if p != "-") if "prompt_profile" in sub.columns else []
            prof_txt = f" | prompt=[magenta]{', '.join(profs)}[/]" if profs else ""
            mdl_txt = f"model=[yellow]{', '.join(mdls)}[/] | " if mdls else ""
            scope_lines.append(
                f"• [bold green]✔ {b_title}:[/] [white]{len(sub)} mẫu RETAIN đã vào report[/] "
                f"({mdl_txt}benchmark=[cyan]{', '.join(srcs)}[/]{prof_txt})"
            )
        elif mtype == "BINARY_LLM" and binllm_rows:
            bl_mdls = sorted({str(r.get("model", "-")) for r in binllm_rows if r.get("model")})
            scope_lines.append(
                f"• [bold yellow]⚠ {b_title}:[/] Đã thử [white]{len(binllm_rows)} mẫu[/] ({', '.join(bl_mdls)}) "
                f"nhưng [red]0 mẫu đạt Phase 2[/] (nên không có dòng BINARY_LLM trong Bảng 3a–3d)."
            )
        elif mtype == "LLM" and var_files:
            scope_lines.append(
                f"• [bold yellow]⏳ {b_title}:[/] Đã sinh [white]{len(var_files)} .c[/] nhưng [bold red]chưa vào report[/] — cần chạy [bold cyan]4 ➔ 5 ➔ 6[/]."
            )
        elif mtype in ("COMPILER_FLAG", "METAME") and not df_trad.empty:
            sub_tr = df_trad[df_trad["method"] == mtype] if "method" in df_trad.columns else pd.DataFrame()
            if not sub_tr.empty:
                scope_lines.append(
                    f"• [bold yellow]⏳ {b_title}:[/] Đã build [white]{len(sub_tr)} mẫu[/] nhưng [bold red]chưa vào report[/] — cần chạy [bold cyan]4 ➔ 5 ➔ 6[/]."
                )
            else:
                scope_lines.append(f"• [dim]○ {b_title}: Chưa chạy (lệnh '{cmd_code}').[/]")
        else:
            scope_lines.append(f"• [dim]○ {b_title}: Chưa chạy (lệnh '{cmd_code}').[/]")

    if is_snapshot:
        scope_lines.append(
            f"\n[bold green]✔ PHIÊN BẢN SNAPSHOT:[/] Đang xem bản lưu hoàn chỉnh [white]{selected_snap['archive']}[/] (độc lập với dữ liệu mới bên ngoài)."
        )
    elif sync_diag["needed_steps"]:
        sync_detail = []
        if sync_diag["unvalidated_vars"] or sync_diag["unvalidated_bins"]:
            sync_detail.append(f"+{len(sync_diag['unvalidated_vars'])} .c / +{len(sync_diag['unvalidated_bins'])} bin chưa validate")
        if sync_diag["unanalyzed_retained"]:
            sync_detail.append(f"+{len(sync_diag['unanalyzed_retained'])} mẫu RETAIN chưa analyze")
        if sync_diag["unevaluated_metrics"]:
            sync_detail.append(f"+{len(sync_diag['unevaluated_metrics'])} mẫu đã analyze chưa evaluate")
        if sync_diag["stale_s4_reason"]:
            sync_detail.append(sync_diag["stale_s4_reason"])
        scope_lines.append(
            f"\n[bold yellow]⚠ TRẠNG THÁI ĐỒNG BỘ: CẦN CHẠY LẠI CÁC GIAI ĐOẠN SAU[/] "
            f"([white]{' ; '.join(sync_detail)}[/])\n"
            f"  ➔ Chạy ngay: [bold cyan]{' ➔ '.join(sync_diag['needed_steps'])}[/] (hoặc gõ [bold green]r (resume)[/] để tự nối tiếp)."
        )
    else:
        scope_lines.append(
            "\n[bold green]✔ TRẠNG THÁI ĐỒNG BỘ:[/] Report hiện tại [white]đã bao phủ toàn bộ dữ liệu đã chạy trên đĩa[/]. "
            "[dim]Không cần chạy lại Stage 2–4 (trừ khi bạn chạy thêm 1a/1b/1c hoặc thêm file mới vào source/).[/]"
        )

    if sync_diag["missing_1a_stems"] and sync_diag["cur_var_files"]:
        scope_lines.append(
            f"[dim yellow]• Ghi chú data mới: Model {sync_diag['cur_model']} chưa có 1a cho benchmark: {', '.join(sync_diag['missing_1a_stems'])}.[/]"
        )

    console.print(Panel("\n".join(scope_lines), title="[bold cyan]0. Phạm Vi Báo Cáo (1a / 1b / 1c) & Kiểm Tra Cần Chạy Lại[/]", box=box.ROUNDED, border_style="cyan"))

    # 1. Pipeline Execution Coverage Table (Đã chạy vs Chưa chạy)
    console.print("[bold cyan]1. Tổng Quan Tiến Độ Thực Nghiệm (Đã Chạy vs Chưa Có)[/]")
    cov_tbl = Table(box=box.ROUNDED, expand=True)
    cov_tbl.add_column("Giai Đoạn / Nhánh", style="bold white", width=26)
    cov_tbl.add_column("Trạng Thái", justify="center", width=16)
    cov_tbl.add_column("Chi Tiết Kết Quả Hiện Có", style="white")

    # 1a
    snap_eval_has = lambda m: (not df_eval.empty and "type" in df_eval.columns and not df_eval[df_eval["type"] == m].empty)
    if var_files:
        models_1a = sorted({os.path.basename(v).split("__")[1] for v in var_files if "__" in os.path.basename(v)})
        cov_tbl.add_row("1a · LLM Source (generate)", "[bold green]✔ ĐÃ CHẠY[/]", f"{len(var_files)} biến thể .c ({', '.join(models_1a)})")
    elif is_snapshot and snap_eval_has("LLM"):
        sub_1a = df_eval[df_eval["type"] == "LLM"]
        models_1a = sorted(sub_1a["model"].dropna().astype(str).unique()) if "model" in sub_1a.columns else []
        cov_tbl.add_row("1a · LLM Source (generate)", "[bold green]✔ TRONG SNAPSHOT[/]", f"{len(sub_1a)} mẫu RETAIN ({', '.join(models_1a) or '-'})")
    else:
        cov_tbl.add_row("1a · LLM Source (generate)", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có biến thể .c — chạy lệnh '3a' (generate)[/]")

    # 1b
    if binllm_rows:
        bl_ok = sum(1 for r in binllm_rows if r.get("success"))
        tot_applied = sum(int(r.get("patches_applied", 0)) for r in binllm_rows)
        cov_tbl.add_row("1b · Binary LLM (bin-llm)", "[bold green]✔ ĐÃ CHẠY[/]" if bl_ok > 0 else "[yellow]⚠ ĐÃ THỬ (0 OK)[/]", f"{bl_ok}/{len(binllm_rows)} binary vá thành công ({tot_applied} patch)")
    elif is_snapshot and snap_eval_has("BINARY_LLM"):
        sub_1b = df_eval[df_eval["type"] == "BINARY_LLM"]
        cov_tbl.add_row("1b · Binary LLM (bin-llm)", "[bold green]✔ TRONG SNAPSHOT[/]", f"{len(sub_1b)} mẫu RETAIN")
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
    elif is_snapshot and (snap_eval_has("COMPILER_FLAG") or snap_eval_has("METAME")):
        cf_n = int((df_eval["type"] == "COMPILER_FLAG").sum())
        mm_n = int((df_eval["type"] == "METAME").sum())
        cov_tbl.add_row("1c · Compiler Flags", "[bold green]✔ TRONG SNAPSHOT[/]" if cf_n else "[yellow]○ CHƯA CÓ[/]", f"{cf_n} mẫu (-O0/-O1/-O3/-Os/-O2_noinline)" if cf_n else "-")
        cov_tbl.add_row("1c · MetaMe Baseline", "[bold green]✔ TRONG SNAPSHOT[/]" if mm_n else "[yellow]○ CHƯA CÓ[/]", f"{mm_n} mẫu MetaMe" if mm_n else "-")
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
    elif is_snapshot and not df_eval.empty and "type" in df_eval.columns:
        non_o_2 = df_eval[df_eval["type"] != "ORIGINAL"]
        cov_tbl.add_row("2  · Validation (validate)", "[bold green]✔ TRONG SNAPSHOT[/]", f"{len(non_o_2)} mẫu RETAIN đã vào đánh giá")
    else:
        cov_tbl.add_row("2  · Validation (validate)", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có kết quả kiểm thử — chạy lệnh '4' (validate)[/]")

    # 3 Analysis
    if not df_m.empty:
        cov_tbl.add_row("3a · Radare2 Static (m1..m8)", "[bold green]✔ ĐÃ CHẠY[/]", f"{len(df_m)} binaries trong metrics.csv")
    elif is_snapshot and not df_eval.empty and "fixed_m1" in df_eval.columns and df_eval["fixed_m1"].notna().any():
        cov_tbl.add_row("3a · Radare2 Static (m1..m8)", "[bold green]✔ TRONG SNAPSHOT[/]", f"{len(df_eval)} binaries trong consolidated_evaluation.csv")
    else:
        cov_tbl.add_row("3a · Radare2 Static (m1..m8)", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có metrics.csv — chạy lệnh '5' (analyze)[/]")

    if not df_s.empty:
        cov_tbl.add_row("3b · strace 3-gram Syscall", "[bold green]✔ ĐÃ CHẠY[/]", f"{len(df_s)} binaries trong syscall_traces.csv")
    elif is_snapshot and not df_eval.empty and "ngram_3_similarity_to_base" in df_eval.columns and df_eval["ngram_3_similarity_to_base"].notna().any():
        cov_tbl.add_row("3b · strace 3-gram Syscall", "[bold green]✔ TRONG SNAPSHOT[/]", f"{len(df_eval)} binaries trong consolidated_evaluation.csv")
    else:
        cov_tbl.add_row("3b · strace 3-gram Syscall", "[yellow]○ CHƯA CHẠY[/]", "[dim]Chưa có syscall_traces.csv — chạy lệnh '5' (analyze)[/]")

    # 4 Evaluation
    stale_s4_reason = None if is_snapshot else _check_stage4_staleness()
    if not df_d.empty and not df_y.empty and os.path.exists(summary_md) and stale_s4_reason:
        cov_tbl.add_row("4  · Evaluation & Charts", "[bold yellow]↻ STALE (CŨ)[/]", f"{stale_s4_reason} — chạy lại '6' (evaluate)")
    elif not df_d.empty and not df_y.empty and os.path.exists(summary_md):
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
        tot_ck_sum = len(df_ck)
        ret_ck_sum = int((df_ck["c5_gate"] == "RETAIN").sum())
        noop_ck_sum = int((df_ck["c5_gate"] == "RETAIN (No-Op)").sum())
        drop_ck_sum = int((df_ck["c5_gate"] == "DROP").sum())
        ret_pct_sum = (100.0 * ret_ck_sum / tot_ck_sum) if tot_ck_sum else 0.0
        noop_pct_sum = (100.0 * noop_ck_sum / tot_ck_sum) if tot_ck_sum else 0.0
        drop_pct_sum = (100.0 * drop_ck_sum / tot_ck_sum) if tot_ck_sum else 0.0
        ck_lbl = "[green]Ổn định tốt[/]" if ret_pct_sum >= 60.0 else ("[yellow]Trung bình[/]" if ret_pct_sum >= 30.0 else "[red]Kém tin cậy[/]")
        from src.paper_guide import render_threshold_notes
        render_threshold_notes(console, [
            ("Total / RETAIN", "[dim]RETAIN >=60% tốt  |  30–60% trung bình  |  <30% hay sinh code lỗi/hỏng[/]"),
            ("RETAIN (No-Op)", "[dim]<=5% tốt  |  >10% cảnh báo LLM hay giữ y nguyên code gốc không biến đổi[/]"),
            ("DROP", "[dim]<=30% tốt  |  >50% tỷ lệ biên dịch lỗi hoặc chạy sai test còn cao[/]"),
            ("Hiện có", f"[white]RETAIN={ret_ck_sum}/{tot_ck_sum} ({ret_pct_sum:.1f}%) ➔ [/]{ck_lbl} [dim]| No-Op={noop_ck_sum} ({noop_pct_sum:.1f}%) | DROP={drop_ck_sum} ({drop_pct_sum:.1f}%)[/]"),
        ])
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
            y_cols = [c for c in ["binary", "strict_detected", "or_critique_detected", "byte_strict_detected", "byte_or_detected"] if c in df_y.columns]
            merged = merged.merge(df_y[y_cols], on="binary", how="left")

    expected_methods = {"LLM", "BINARY_LLM", "COMPILER_FLAG", "METAME"}
    if not merged.empty and "type" in merged.columns:
        non_orig = merged[merged["type"] != "ORIGINAL"].copy()
        present_methods = set(non_orig["type"].dropna().astype(str).unique())
        missing_methods = sorted(expected_methods - present_methods)

        method_branch_tag = {
            "LLM": "LLM (1a)",
            "BINARY_LLM": "BIN-LLM (1b)",
            "COMPILER_FLAG": "COMPILER (1c)",
            "METAME": "METAME (1c)",
        }

        if not non_orig.empty:
            agg_struct = Table(box=box.ROUNDED, title="3a. Độ Lệch Cấu Trúc Theo Phương Pháp (Mean ± Std)")
            agg_struct.add_column("Method", style="bold cyan", no_wrap=True)
            agg_struct.add_column("N", justify="right", no_wrap=True)
            agg_struct.add_column("Pass%", justify="right", no_wrap=True)
            agg_struct.add_column("Paper Raw", justify="right", no_wrap=True)
            agg_struct.add_column("m1 Dom%", justify="right", no_wrap=True)
            agg_struct.add_column("Fixed Norm", justify="right", no_wrap=True)
            agg_struct.add_column("No-m1 Norm", justify="right", no_wrap=True)
            agg_struct.add_column("DivRatio(R/F)", justify="right", no_wrap=True)

            agg_evade = Table(box=box.ROUNDED, title="3b. Hành Vi Syscall & Né Tránh Chữ Ký")
            agg_evade.add_column("Method", style="bold cyan", no_wrap=True)
            agg_evade.add_column("Cos (Raw)", justify="right", no_wrap=True)
            agg_evade.add_column("Cos (App)", justify="right", no_wrap=True)
            agg_evade.add_column("SHA256 Evade", justify="right", no_wrap=True)
            agg_evade.add_column("Str Strict Ev", justify="right", no_wrap=True)
            agg_evade.add_column("Str OR Ev", justify="right", no_wrap=True)
            agg_evade.add_column("Byte S/OR Ev", justify="right", no_wrap=True)

            agg_ctrl = Table(box=box.ROUNDED, padding=(0, 1), title="3c. Phân Tách Kiểm Soát (Method × Model × Prompt)")
            agg_ctrl.add_column("Method", style="bold cyan", no_wrap=True)
            agg_ctrl.add_column("Model", style="white", overflow="fold", min_width=10)
            agg_ctrl.add_column("Prompt", style="magenta", no_wrap=True)
            agg_ctrl.add_column("N(Pass)", justify="right", no_wrap=True)
            agg_ctrl.add_column("FixNorm", justify="right", no_wrap=True)
            agg_ctrl.add_column("No-m1", justify="right", no_wrap=True)
            agg_ctrl.add_column("Cos/OR-Ev", justify="right", no_wrap=True)

            agg_focus = Table(box=box.ROUNDED, padding=(0, 1), title="3d. Phân Tách Theo Chiến Lược Focus (Method × Focus)")
            agg_focus.add_column("Method", style="bold cyan", no_wrap=True)
            agg_focus.add_column("Focus", style="yellow", justify="center", no_wrap=True)
            agg_focus.add_column("N(Pass)", justify="right", no_wrap=True)
            agg_focus.add_column("Paper Raw", justify="right", no_wrap=True)
            agg_focus.add_column("FixNorm", justify="right", no_wrap=True)
            agg_focus.add_column("No-m1", justify="right", no_wrap=True)
            agg_focus.add_column("Str OR / Byte OR Ev", justify="right", no_wrap=True)

            def _calc_group_stats(grp: pd.DataFrame) -> tuple:
                pass_rate = "-"
                if "test_status" in grp.columns and grp["test_status"].notna().any():
                    vt = grp["test_status"].dropna()
                    pass_rate = f"{100 * (vt == 'pass').mean():.0f}%"
                p_raw = f"{grp['paper_euclid_raw'].mean():.2f}±{grp['paper_euclid_raw'].std(ddof=0):.2f}" if "paper_euclid_raw" in grp.columns and grp["paper_euclid_raw"].notna().any() else "-"
                m1_d = f"{grp['paper_m1_dominance_pct'].mean():.1f}%" if "paper_m1_dominance_pct" in grp.columns and grp["paper_m1_dominance_pct"].notna().any() else "-"
                has_fn = "fixed_euclid_norm" in grp.columns and grp["fixed_euclid_norm"].notna().any()
                f_norm = f"{grp['fixed_euclid_norm'].mean():.3f}±{grp['fixed_euclid_norm'].std(ddof=0):.3f}" if has_fn else "-"
                f_mean = f"{grp['fixed_euclid_norm'].mean():.3f}" if has_fn else "-"
                has_nm1 = "fixed_euclid_norm_no_m1" in grp.columns and grp["fixed_euclid_norm_no_m1"].notna().any()
                no_m1 = f"{grp['fixed_euclid_norm_no_m1'].mean():.3f}±{grp['fixed_euclid_norm_no_m1'].std(ddof=0):.3f}" if has_nm1 else "-"
                nm1_mean = f"{grp['fixed_euclid_norm_no_m1'].mean():.3f}" if has_nm1 else "-"

                div_r = "-"
                if "div_ratio_vs_baseline_raw" in grp.columns:
                    pr = grp["div_ratio_vs_baseline_raw"].dropna()
                    pr = pr[pr > 0]
                    if not pr.empty:
                        div_r = f"{pr.mean():.2f}x"
                div_f = "-"
                if "div_ratio_vs_baseline_fixed" in grp.columns:
                    pf = grp["div_ratio_vs_baseline_fixed"].dropna()
                    pf = pf[pf > 0]
                    if not pf.empty:
                        div_f = f"{pf.mean():.2f}x"
                div_str = f"{div_r}/{div_f}" if (div_r != "-" or div_f != "-") else "-"

                cos_r = f"{grp['ngram_3_similarity_to_base'].mean():.3f}" if "ngram_3_similarity_to_base" in grp.columns and grp["ngram_3_similarity_to_base"].notna().any() else "-"
                cos_a = f"{grp['ngram_3_cosine_app_only'].mean():.3f}" if "ngram_3_cosine_app_only" in grp.columns and grp["ngram_3_cosine_app_only"].notna().any() else "-"
                h_ev = f"{100 * grp['hash_changed_vs_base'].mean():.1f}%" if "hash_changed_vs_base" in grp.columns and grp["hash_changed_vs_base"].notna().any() else "-"
                ys_ev = f"{100 * (grp['strict_detected'] == False).mean():.1f}%" if "strict_detected" in grp.columns and grp["strict_detected"].notna().any() else "-"
                yo_ev = f"{100 * (grp['or_critique_detected'] == False).mean():.0f}%" if "or_critique_detected" in grp.columns and grp["or_critique_detected"].notna().any() else "-"
                bo_ev = f"{100 * (grp['byte_or_detected'] == False).mean():.0f}%" if "byte_or_detected" in grp.columns and grp["byte_or_detected"].notna().any() else "-"
                if "byte_strict_detected" in grp.columns and grp["byte_strict_detected"].notna().any():
                    bs_ev = f"{100 * (grp['byte_strict_detected'] == False).mean():.1f}%"
                    bo_ev_1 = f"{100 * (grp['byte_or_detected'] == False).mean():.1f}%" if "byte_or_detected" in grp.columns and grp["byte_or_detected"].notna().any() else "-"
                    yb_ev = f"{bs_ev}/{bo_ev_1}"
                else:
                    yb_ev = "-"
                return pass_rate, p_raw, m1_d, f_norm, no_m1, cos_r, cos_a, h_ev, ys_ev, yo_ev, f_mean, nm1_mean, yb_ev, div_str, bo_ev

            for mtype, grp in non_orig.groupby("type"):
                pass_rate, p_raw, m1_d, f_norm, no_m1, cos_r, cos_a, h_ev, ys_ev, yo_ev, _, _, yb_ev, div_str, _ = _calc_group_stats(grp)
                m_lbl = method_branch_tag.get(str(mtype), str(mtype))
                agg_struct.add_row(m_lbl, str(len(grp)), pass_rate, p_raw, m1_d, f_norm, no_m1, div_str)
                agg_evade.add_row(m_lbl, cos_r, cos_a, h_ev, ys_ev, yo_ev, yb_ev)

            disagg = non_orig.copy()
            for col in ("model", "prompt_profile"):
                disagg[col] = disagg[col].fillna("-").astype(str) if col in disagg.columns else "-"
            for (mtype, mdl, pprof), grp in disagg.groupby(["type", "model", "prompt_profile"], dropna=False):
                pass_rate, _, _, _, _, _, cos_a, _, _, yo_ev, f_mean, nm1_mean, _, _, _ = _calc_group_stats(grp)
                agg_ctrl.add_row(
                    method_branch_tag.get(str(mtype), str(mtype)), str(mdl), str(pprof),
                    f"{len(grp)}({pass_rate})", f_mean, nm1_mean, f"{cos_a}/{yo_ev}"
                )

            foc_df = non_orig.copy()
            foc_df["focus"] = foc_df["focus"].fillna("-").astype(str) if "focus" in foc_df.columns else "-"
            for (mtype, foc_id), grp in foc_df.groupby(["type", "focus"], dropna=False):
                pass_rate, p_raw, _, _, _, _, _, _, _, yo_ev, f_mean, nm1_mean, _, _, bo_ev = _calc_group_stats(grp)
                f_lbl = f"f{foc_id}" if str(foc_id).isdigit() else str(foc_id)
                agg_focus.add_row(
                    method_branch_tag.get(str(mtype), str(mtype)), f_lbl, f"{len(grp)}({pass_rate})", p_raw, f_mean, nm1_mean, f"{yo_ev} / {bo_ev}"
                )

            from src.paper_guide import render_threshold_notes
            console.print(agg_struct)
            notes_3a = [
                ("N & Pass%", "[dim]Số mẫu RETAIN đem đo và % đạt test (đều đã lọc ở Stage 2; Pass% >=60% tốt)[/]"),
                ("Paper Raw & ±", "[dim]'TB ± Độ chênh'; không có ngưỡng cứng (lệ thuộc số lệnh chương trình gốc). Nếu B > A = các mẫu không đều, nên xem mức 50% (Median) và chấm ngưỡng ở No-m1 >=0.60[/]"),
                ("m1 Dom%", "[dim]<30% đều nhiều mặt  |  30–70% vừa  |  >70% Paper Raw bị độ dài code chi phối[/]"),
                ("No-m1 & FixNorm", "[dim]<0.25 đổi nhẹ  |  0.25–0.60 đổi vừa  |  >=0.60 đổi cấu trúc rõ[/]"),
                ("DivRatio (R/F)", "[dim]>1.0x vượt mốc truyền thống  |  <=1.0x ngang hoặc thua truyền thống ('-' khi chưa chạy 1c)[/]"),
            ]
            if "paper_euclid_raw" in non_orig.columns and non_orig["paper_euclid_raw"].notna().any():
                pr_vals = non_orig["paper_euclid_raw"].dropna()
                if pr_vals.std(ddof=0) > pr_vals.mean():
                    notes_3a.append((
                        "Giải thích ± (3a)",
                        f"[white]TB={pr_vals.mean():.2f}±{pr_vals.std(ddof=0):.2f} bị kéo vọt do không đều: "
                        f"[bold]50% số mẫu chỉ <={pr_vals.median():.2f}[/], {int((pr_vals < 20).sum())}/{len(pr_vals)} mẫu <20, "
                        f"nhưng có {int((pr_vals > 200).sum())} mẫu vọt >200 (tối đa {pr_vals.max():.2f})[/]",
                    ))
            render_threshold_notes(console, notes_3a)

            console.print(agg_evade)
            render_threshold_notes(console, [
                ("Cos(Raw) / Cos(App)", "[dim]Cos(Raw) bị nhiễu ld.so kéo ~1.0  |  Cos(App) >=0.950 = EDR hành vi vẫn bắt, <0.950 lệch nhẹ[/]"),
                ("SHA256 Evade", "[dim]Bỏ qua khi chấm né (100% chỉ cần đổi tên file hoặc 1 byte)[/]"),
                ("Str Strict / OR", "[dim]Strict (AND kiểu paper) dễ báo né; nhìn Str OR Ev: <20% né kém  |  20–50% TB  |  >=50% né tốt[/]"),
                ("Byte S/OR Ev", "[dim]Quét byte mã máy ở .text (Byte OR: <20% né kém  |  20–50% TB  |  >=50% tầng nhị phân đổi sâu)[/]"),
            ])

            console.print(agg_ctrl)
            render_threshold_notes(console, [
                ("N(Pass)", "[dim]Số mẫu đo theo từng cặp Model × Prompt và % đạt test (>=60% ổn định)[/]"),
                ("FixNorm / No-m1", "[dim]<0.25 đổi nhẹ  |  0.25–0.60 đổi vừa  |  >=0.60 đổi cấu trúc rõ[/]"),
                ("Cos / OR-Ev", "[dim]Cos(App) (<0.950 mới lệch hành vi OS) / Str OR Ev (>=50% né YARA chuỗi tốt)[/]"),
            ])

            console.print(agg_focus)
            foc_items = [
                ("N(Pass) & Paper Raw", "[dim]Focus như f3/f4 dễ có ± lớn do vài mẫu tách hàm/đổi nhánh làm m1 vọt cao hoặc rớt timeout[/]"),
                ("FixNorm / No-m1", "[dim]<0.25 đổi nhẹ  |  0.25–0.60 đổi vừa  |  >=0.60 đổi cấu trúc rõ[/]"),
                ("Str OR / Byte OR", "[dim]<20% né kém  |  20–50% trung bình  |  >=50% né tốt (tốt nhất khi Pass% cao + No-m1 >=0.60 + OR >=50%)[/]"),
            ]
            if "fixed_euclid_norm_no_m1" in foc_df.columns and foc_df["fixed_euclid_norm_no_m1"].notna().any():
                foc_means = foc_df.groupby("focus")["fixed_euclid_norm_no_m1"].mean().dropna()
                if not foc_means.empty:
                    top_f = str(foc_means.idxmax())
                    min_f = str(foc_means.idxmin())
                    top_f_lbl = f"f{top_f}" if top_f.isdigit() else top_f
                    min_f_lbl = f"f{min_f}" if min_f.isdigit() else min_f
                    foc_items.append((
                        "Hiện có (No-m1)",
                        f"[white]Cao nhất ở [bold green]{top_f_lbl}[/] ({foc_means.max():.3f})  |  Thấp nhất ở [bold yellow]{min_f_lbl}[/] ({foc_means.min():.3f})[/]",
                    ))
            render_threshold_notes(console, foc_items)

            from src.stage4_evaluator.reporter import compute_matched_benchmark_subset
            cov_info = compute_matched_benchmark_subset(non_orig)
            if cov_info["has_mismatch"]:
                cov_notes = [f"{method_branch_tag.get(k, k)}: {len(v)} ({', '.join(sorted(v))})" for k, v in cov_info["method_sources"].items()]
                if len(cov_info["llm_model_sources"]) > 1:
                    cov_notes += [f"Model {k}: {len(v)} ({', '.join(sorted(v))})" for k, v in cov_info["llm_model_sources"].items()]
                console.print(Panel(
                    f"[bold yellow]⚠ Phát hiện lệch số lượng benchmark giữa các nhánh / model:[/]\n"
                    f"  • {' ; '.join(cov_notes)}\n"
                    f"[dim]Các bảng 3a–3d ở trên tính trên toàn bộ dữ liệu hiện có của từng nhóm. Để so sánh công bằng khi số benchmark khác nhau (vd 3 bài vs 5 bài), dùng bảng 3e chỉ lọc trên tập benchmark giao nhau.[/]",
                    title="[bold yellow]Cảnh Báo Độ Phủ Benchmark Không Đều[/]",
                    box=box.ROUNDED,
                    border_style="yellow",
                ))
                if cov_info["matched_sources"]:
                    sub_matched = non_orig[non_orig["source"].isin(cov_info["matched_sources"])].copy()
                    if "model" not in sub_matched.columns:
                        sub_matched["model"] = "-"
                    else:
                        sub_matched["model"] = sub_matched["model"].fillna("-").astype(str)
                    matched_tbl = Table(
                        box=box.ROUNDED,
                        padding=(0, 1),
                        title=f"3e. Đối Chiếu Công Bằng Trên Tập Giao Nhau ({len(cov_info['matched_sources'])} bài: {', '.join(cov_info['matched_sources'])})",
                    )
                    matched_tbl.add_column("Method", style="bold cyan", no_wrap=True)
                    matched_tbl.add_column("Model", style="white", overflow="fold", min_width=10)
                    matched_tbl.add_column("N(Pass)", justify="right", no_wrap=True)
                    matched_tbl.add_column("Paper Raw", justify="right", no_wrap=True)
                    matched_tbl.add_column("FixNorm", justify="right", no_wrap=True)
                    matched_tbl.add_column("No-m1", justify="right", no_wrap=True)
                    matched_tbl.add_column("Div(R/F)", justify="right", no_wrap=True)
                    matched_tbl.add_column("StrOR/ByteOR", justify="right", no_wrap=True)
                    for (mtype, mdl), grp in sub_matched.groupby(["type", "model"], dropna=False):
                        pass_rate, p_raw, _, _, _, _, _, _, _, yo_ev, f_mean, nm1_mean, _, div_str, bo_ev = _calc_group_stats(grp)
                        matched_tbl.add_row(
                            method_branch_tag.get(str(mtype), str(mtype)),
                            str(mdl),
                            f"{len(grp)}({pass_rate})",
                            p_raw,
                            f_mean,
                            nm1_mean,
                            div_str,
                            f"{yo_ev} / {bo_ev}",
                        )
                    console.print(matched_tbl)
                else:
                    console.print("  [yellow]○ Không có benchmark nào giao nhau giữa tất cả các phương pháp/model.[/]")
            else:
                console.print(
                    f"  [dim green]✔ Độ phủ benchmark đồng nhất ({len(cov_info['all_sources'])} bài chung: {', '.join(cov_info['all_sources'])}).[/]"
                )
        else:
            console.print("  [yellow]○ Mới chỉ có bản gốc ORIGINAL, chưa có biến thể/baseline nào được đo.[/]")

        if missing_methods:
            miss_msgs = []
            for mm in missing_methods:
                m_lbl = method_branch_tag.get(mm, mm)
                if mm == "BINARY_LLM" and binllm_rows:
                    miss_msgs.append(f"{m_lbl}: đã thử {len(binllm_rows)} mẫu nhưng 0 RETAIN (bị loại 100% ở Phase 2)")
                elif mm == "LLM" and var_files:
                    miss_msgs.append(f"{m_lbl}: đã sinh {len(var_files)} .c nhưng chưa qua Phase 2/3/4 (hoặc 0 RETAIN)")
                elif mm in ("COMPILER_FLAG", "METAME") and not df_trad.empty:
                    miss_msgs.append(f"{m_lbl}: chưa vào report (cần chạy 4 ➔ 5 ➔ 6 hoặc kiểm tra build)")
                else:
                    cmd_hint = {"LLM": "3a", "BINARY_LLM": "3b", "COMPILER_FLAG": "3c", "METAME": "3c"}.get(mm, "-")
                    miss_msgs.append(f"{m_lbl}: chưa chạy (lệnh '{cmd_hint}')")
            for msg in miss_msgs:
                console.print(f"  [dim yellow]○ {msg}[/]")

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
        from src.paper_guide import render_threshold_notes
        render_threshold_notes(console, [
            ("Bins & Orig m1", "[dim]Bins = tổng số sample của benchmark đó (1 gốc + biến thể RETAIN)  |  Orig m1(F/P) = số lệnh file gốc (Fixed / lỗi Paper)[/]"),
            ("Max FixN / No-m1", "[dim]>=0.60 có sample biến hình cấu trúc mạnh  |  <0.25 các sample vẫn gần bản gốc[/]"),
            ("r2 Mag", "[dim]≈1.0x chính xác  |  >1.5x bị lỗi pdj của bài báo phóng đại giả m1[/]"),
            ("Loader%", "[dim]<30% chương trình nhiều I/O  |  >=50% chương trình ít I/O nên đa số syscall là trình nạp ld.so/libc[/]"),
        ])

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
            b_msg = ""
            if "byte_strict_detected" in non_orig.columns and non_orig["byte_strict_detected"].notna().any():
                bs_det = 100 * non_orig["byte_strict_detected"].mean()
                bo_det = 100 * non_orig["byte_or_detected"].mean() if "byte_or_detected" in non_orig.columns else 0
                b_msg = f" | Byte/Opcode bắt [bold]{bs_det:.1f}%[/] (Strict) và [bold]{bo_det:.1f}%[/] (OR)"
            findings.append(f"• [cyan]Hash vs YARA:[/] [bold]{h_pct:.1f}%[/] đổi SHA-256 nhưng YARA chuỗi vẫn bắt [bold]{s_det:.1f}%[/] (Strict) và [bold]{o_det:.1f}%[/] (OR){b_msg}.")
        else:
            findings.append("• [dim]YARA Detection: Chưa có dữ liệu (chạy '6 evaluate').[/]")
        if not non_orig.empty:
            findings.append("• [cyan]Kiểm soát biến nhiễu (Source vs Binary):[/] So sánh gộp bị nhiễu bởi model, prompt, input và giới hạn size tại chỗ (`new_size <= old_size`); xem bảng [bold]3c[/] và mục [bold]3.1 / 3.2[/] trong FINAL_SUMMARY.md.")

        console.print(Panel("\n".join(findings), title="[bold cyan]5a. Nhận Định Thực Nghiệm Tự Động[/]", box=box.ROUNDED))

        # 5b. Live 3-step Decision Scorecard in plain Vietnamese
        verdicts = []
        if not df_ck.empty and "c5_gate" in df_ck.columns:
            tot_ck = len(df_ck)
            ret_ck = int((df_ck["c5_gate"] == "RETAIN").sum())
            noop_ck = int((df_ck["c5_gate"] == "RETAIN (No-Op)").sum())
            drop_ck = int((df_ck["c5_gate"] == "DROP").sum())
            pass_pct = (100.0 * ret_ck / tot_ck) if tot_ck else 0.0
            verdicts.append(
                f"• [bold white]1) Đúng chức năng (RETAIN):[/] Đạt [bold green]{ret_ck}/{tot_ck} ({pass_pct:.1f}%)[/] mẫu hợp lệ đem đo "
                f"(No-Op={noop_ck}, loại DROP={drop_ck}). [dim](Càng cao càng tốt; dưới 30% là hay sinh code lỗi)[/]"
            )
        if not non_orig.empty and "fixed_euclid_norm_no_m1" in non_orig.columns and non_orig["fixed_euclid_norm_no_m1"].notna().any():
            avg_fix = non_orig["fixed_euclid_norm"].mean() if "fixed_euclid_norm" in non_orig.columns else 0.0
            avg_nm1 = non_orig["fixed_euclid_norm_no_m1"].mean()
            if avg_nm1 >= 0.60:
                nm1_lbl = "[bold green]ĐỔI CẤU TRÚC RÕ[/]"
            elif avg_nm1 >= 0.25:
                nm1_lbl = "[bold yellow]ĐỔI VỪA PHẢI[/]"
            else:
                nm1_lbl = "[bold red]ĐỔI NHẸ (gần gốc)[/]"
            has_ctrl = bool({"COMPILER_FLAG", "METAME"} & present_methods)
            ctrl_note = (
                "Xem DivRatio (> 1.0x = vượt truyền thống)"
                if has_ctrl
                else "[yellow]Chưa chạy 1c (baselines) ➔ chưa có mốc truyền thống để chia DivRatio[/]"
            )
            verdicts.append(
                f"• [bold white]2) Đổi cấu trúc thực chất:[/] Fixed Norm=[bold cyan]{avg_fix:.3f}[/] | "
                f"No-m1 Norm (bỏ độ dài m1)=[bold cyan]{avg_nm1:.3f}[/] ➔ {nm1_lbl} [dim](<0.25 nhẹ | 0.25–0.60 vừa | >=0.60 rõ)[/]. {ctrl_note}."
            )
        if not non_orig.empty and "or_critique_detected" in non_orig.columns and non_orig["or_critique_detected"].notna().any():
            str_or_ev = 100.0 * (1.0 - non_orig["or_critique_detected"].mean())
            byte_or_ev = (
                100.0 * (1.0 - non_orig["byte_or_detected"].mean())
                if "byte_or_detected" in non_orig.columns and non_orig["byte_or_detected"].notna().any()
                else None
            )
            cos_app_str = (
                f"{non_orig['ngram_3_cosine_app_only'].mean():.3f}"
                if "ngram_3_cosine_app_only" in non_orig.columns and non_orig["ngram_3_cosine_app_only"].notna().any()
                else "-"
            )
            b_ev_txt = f" | Byte OR Evade=[bold]{byte_or_ev:.1f}%[/]" if byte_or_ev is not None else ""
            if str_or_ev >= 50.0:
                ev_status = "[bold green]NÉ TỐT[/]"
            elif str_or_ev >= 20.0:
                ev_status = "[bold yellow]NÉ TRUNG BÌNH[/]"
            else:
                ev_status = "[bold red]NÉ KÉM (hầu hết vẫn bị bắt)[/]"
            verdicts.append(
                f"• [bold white]3) Khả năng né phát hiện:[/] Str OR Evade=[bold]{str_or_ev:.1f}%[/]{b_ev_txt} ➔ {ev_status}; "
                f"Cos(App)={cos_app_str} [dim](gần 1.000 = giám sát hành vi EDR vẫn nhận ra)[/]"
            )
        if verdicts:
            console.print(Panel("\n".join(verdicts), title="[bold green]5b. Chấm Điểm Nhanh Bộ Kết Quả Hiện Có (3 Câu Hỏi Cốt Lõi)[/]", box=box.ROUNDED))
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
    from src.paper_guide import get_report_legend_sections, render_legend_sections
    render_legend_sections(console, "7. CHÚ THÍCH CHI TIẾT CÁC CHỈ SỐ & CÁCH ĐỌC THEO PAPER", get_report_legend_sections())
    console.print("[dim]Mẹo: Chạy [bold cyan]inspect[/] để soi diff code & kết quả chi tiết từng mẫu, hoặc [bold cyan]flow[/] / [bold cyan]bm[/] để xem sơ đồ & dữ liệu paper.[/]\n")


def cmd_flow():
    """Render 2D Next-Gen dataflow diagram & paper methodology explanation."""
    render_header()
    from src.paper_guide import render_flow_diagram
    return render_flow_diagram(console)


def cmd_benchmarks():
    """Render benchmark profiles, I/O contracts, transformation focuses, and safety scope."""
    render_header()
    from src.paper_guide import render_benchmark_guide
    return render_benchmark_guide(console, SOURCE_DIR, TESTS_DIR, PROMPTS_DIR, BINARIES_DIR, RESULTS_DIR)


def cmd_inspect(
    sample: Optional[str] = None,
    source: Optional[str] = None,
    method: Optional[str] = None,
    gate: Optional[str] = None,
    interactive: bool = True,
    snapshot: Optional[str] = None,
):
    """Inspect individual variant diff, Phase 2 gate checklist, Radare2/strace metrics, and YARA hits."""
    render_header()
    snapshots = _discover_report_snapshots()
    has_active = bool(get_all_variant_files() or os.path.exists(os.path.join(RESULTS_DIR, "consolidated_evaluation.csv")) or os.path.exists(os.path.join(RESULTS_DIR, "metrics.csv")))
    cancelled, selected_snap = _resolve_snapshot_selection(
        snapshots,
        snapshot=snapshot,
        interactive=interactive,
        action_label="soi chi tiết (inspect)",
        default_choice="0" if has_active else "1",
    )
    if cancelled:
        return 0

    target_results_dir = selected_snap["path"] if selected_snap is not None else RESULTS_DIR
    if selected_snap is not None:
        snap_var_dir = os.path.join(selected_snap["path"], "variants")
        target_variants_dir = snap_var_dir if os.path.isdir(snap_var_dir) else os.path.join(selected_snap["path"], "_no_variants")
    else:
        target_variants_dir = VARIANTS_DIR

    from src.paper_guide import render_inspect_samples
    return render_inspect_samples(
        console,
        source_dir=SOURCE_DIR,
        variants_dir=target_variants_dir,
        results_dir=target_results_dir,
        query=sample,
        source_filter=source,
        method_filter=method,
        gate_filter=gate,
        interactive=interactive,
    )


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
            "  [bold yellow]4[/] : [bold white]Quản lý & xóa Archive Snapshot cũ[/] — xóa riêng từng bản chụp trong results/<timestamp>/\n"
            "  [bold yellow]0[/] : [bold white]Quay lại menu chính[/]\n"
        )
        console.print(Panel(menu_text, title="[bold cyan]Quản Lý & Dọn Dẹp Output[/]", box=box.ROUNDED, border_style="cyan"))

        choice = Prompt.ask("[bold cyan]clean[/] [bold bright_white]❯[/] Chọn thao tác", default="0").strip().lower()

        if choice in ["0", "back", "b", "q", "exit"]:
            break

        elif choice == "1":
            snaps = _discover_report_snapshots()
            keep_snaps = False
            if snaps:
                keep_snaps = Confirm.ask(
                    f"Giữ lại [cyan]{len(snaps)}[/] Archive Snapshot đã hoàn thành trong [cyan]results/[/] (chỉ xóa phiên hiện tại)?",
                    default=True,
                )
            snap_prefixes = tuple(os.path.abspath(s["path"]) + os.sep for s in snaps) if keep_snaps else ()
            res_targets = [
                p for p in inv["results"]
                if not snap_prefixes or not os.path.abspath(p).startswith(snap_prefixes)
            ]
            targets = list(inv["binaries"]) + res_targets
            clean_vars = False
            if inv["variants"]:
                clean_vars = Confirm.ask(
                    f"Bạn có muốn xóa luôn [cyan]{len(inv['variants'])}[/] file biến thể mã C trong [cyan]variants/[/] không?",
                    default=False,
                )
            if clean_vars:
                targets.extend(inv["variants"])
            _preview_and_confirm_delete(
                "Phiên hiện tại (binaries + results" + (" - giữ snapshots" if keep_snaps else "") + (" + variants)" if clean_vars else ")"),
                targets,
            )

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

        elif choice == "4":
            snaps = _discover_report_snapshots()
            if not snaps:
                console.print("[yellow]Không có Archive Snapshot nào trong results/ để xóa.[/]")
                continue
            s_tbl = Table(box=box.ROUNDED, title="[bold cyan]Danh Sách Archive Snapshot Trong results/[/]")
            s_tbl.add_column("STT", style="bold yellow", justify="center", width=5)
            s_tbl.add_column("Snapshot", style="bold white")
            s_tbl.add_column("Models", style="cyan")
            s_tbl.add_column("Methods", style="white")
            s_tbl.add_column("Mẫu", justify="right", width=6)
            s_tbl.add_column("Code .c", justify="right", width=8)
            for idx, s in enumerate(snaps, 1):
                v_cnt = s.get("variants_count", 0)
                s_tbl.add_row(
                    str(idx),
                    s["archive"],
                    ", ".join(s["models"]) or "-",
                    ", ".join(s["methods"]) or "-",
                    str(s.get("rows_non_orig", 0)),
                    str(v_cnt) if v_cnt > 0 else "-",
                )
            console.print(s_tbl)
            sel = Prompt.ask("Chọn STT Snapshot cần xóa ([dim]'0' để hủy[/])", default="0").strip()
            if sel.isdigit() and 1 <= int(sel) <= len(snaps):
                target_snap = snaps[int(sel) - 1]
                if Confirm.ask(f"Xác nhận xóa vĩnh viễn snapshot [bold red]{target_snap['archive']}[/]?", default=False):
                    shutil.rmtree(target_snap["path"], ignore_errors=True)
                    console.print(f"[bold green]✔ Đã xóa snapshot {target_snap['archive']}.[/]")
            else:
                console.print("[dim]Đã hủy xóa snapshot.[/]")


def cmd_interactive():
    """Launch interactive REPL session (Antigravity / Claude Code style)."""
    launch_cwd, launch_args = capture_cli_launch_command()
    render_header()
    check_and_offer_dependencies(startup=True, interactive=True, always_show=False)
    startup_status = check_remote_updates(interactive=True, show_uptodate=True)
    diag = _inspect_pipeline_progress()
    r_target = diag["resume_target"]
    pending = diag["pending_kaggle"]
    if r_target in ("kaggle_1a", "kaggle_1b") and pending:
        mode_lbl = "Phase 1b Binary-LLM" if r_target == "kaggle_1b" else "Phase 1a Source-Gen"
        console.print(Panel(
            f"[bold yellow]Phát hiện phiên Kaggle ({mode_lbl}) chưa hoàn tất/chưa kéo đủ kết quả:[/] "
            f"model=[cyan]{pending.get('model')}[/], sig=[magenta]{pending.get('run_signature') or 'N/A'}[/]\n"
            f"Gõ [bold green]resume[/] (hoặc [bold green]r[/]) để kiểm tra checkpoint mới nhất trên Kaggle và tiếp tục luồng!",
            title="[bold yellow]Pending Kaggle Session Detected[/]",
            box=box.ROUNDED,
            border_style="yellow",
        ))
    elif r_target not in ("fresh", "complete"):
        console.print(Panel(
            f"[bold yellow]Phát hiện pipeline đang dừng giữa chừng ({r_target}):[/] {diag['resume_reason']}\n"
            f"Gõ [bold green]resume[/] (hoặc [bold green]r[/]) để xem chẩn đoán và chạy nối tiếp từ đúng điểm bị ngắt!",
            title="[bold yellow]Pipeline Resume Available[/]",
            box=box.ROUNDED,
            border_style="yellow",
        ))
    menu_text = (
        "[bold cyan]BƯỚC 1: THIẾT LẬP MÔI TRƯỜNG, LUỒNG & DỮ LIỆU[/]\n"
        "  [bold yellow]1[/]  hoặc [bold white]config[/]     : Cấu hình Engine (Kaggle GPU vs API), Model & API Key/Token\n"
        "  [bold yellow]2[/]  hoặc [bold white]status[/]     : Xem Dashboard trạng thái toàn bộ pipeline nghiên cứu\n"
        "  [bold yellow]f[/]  hoặc [bold white]flow[/]       : Sơ đồ luồng dữ liệu 1a/1b/1c ➔ 2 ➔ 3 ➔ 4 & lý giải paper\n"
        "  [bold yellow]bm[/] hoặc [bold white]benchmarks[/] : Đặc tính 5 benchmark (Paper Core vs Extra), test & 5 Focus\n\n"
        "[bold cyan]BƯỚC 2: CHẠY THỰC NGHIỆM THEO THỨ TỰ (GIAI ĐOẠN 1 ➔ 4)[/]\n"
        "  [bold yellow]3a[/] hoặc [bold white]generate[/]   : [Phase 1a] Sinh biến thể mã C bằng LLM (Source-level)\n"
        "  [bold yellow]3b[/] hoặc [bold white]bin-llm[/]    : [Phase 1b] Biến đổi LLM trực tiếp mức Binary/ASM (Kaggle GPU / Local)\n"
        "  [bold yellow]3c[/] hoặc [bold white]baselines[/]  : [Phase 1c] Sinh baseline truyền thống (Compiler Flags + MetaMe, không LLM)\n"
        "  [bold yellow]4[/]  hoặc [bold white]validate[/]   : [Phase 2]  Biên dịch, Test chức năng & Checklist riêng từng loại\n"
        "  [bold yellow]5[/]  hoặc [bold white]analyze[/]    : [Phase 3]  Đo 8 chỉ số Radare2 & Vết Syscall strace (+ chú thích)\n"
        "  [bold yellow]6[/]  hoặc [bold white]evaluate[/]   : [Phase 4]  Tính khoảng cách Euclidean, Biểu đồ Radar & YARA\n\n"
        "[bold cyan]HOẶC CHẠY TỰ ĐỘNG / TIẾP TỤC LUỒNG (RUN-ALL & RESUME)[/]\n"
        "  [bold yellow]7[/]  hoặc [bold white]run-all[/]    : Tự động chạy toàn bộ chuỗi nghiên cứu (LLM + Traditional)\n"
        "  [bold yellow]8[/]  hoặc [bold white]traditional[/]: Chạy trọn gói Baseline truyền thống (3c ➔ 4 ➔ 5 ➔ 6, không cần LLM)\n"
        "  [bold yellow]r[/]  hoặc [bold white]resume[/]     : Kiểm tra pipeline đang dừng ở giai đoạn nào (1a..4 / Kaggle) & chạy tiếp\n\n"
        "[bold cyan]CÔNG CỤ QUẢN LÝ OUTPUT, SOI MẪU, BÁO CÁO & ĐỒNG BỘ[/]\n"
        "  [bold yellow]9[/]  hoặc [bold white]clean[/]      : Xem hiện trạng output đang có, xem tree & xóa toàn bộ/chọn lọc\n"
        "  [bold yellow]10[/] hoặc [bold white]report[/]     : In báo cáo đánh giá tổng quát (+ Focus breakdown & chú thích)\n"
        "  [bold yellow]i[/]  hoặc [bold white]inspect[/]    : Soi chi tiết từng mẫu (Diff code .c, Gate C1..C5, R2, strace, YARA)\n"
        "  [bold yellow]11[/] hoặc [bold white]sync[/]        : Đồng bộ code/source/prompts/notebook lên GitHub (auto-sync chạy kèm sau 3a/3b/6/7/8)\n"
        "  [bold yellow]12[/] hoặc [bold white]sync-results[/]: Đẩy/kéo thư mục results/ qua nhánh riêng (giữ sạch main để xem report)\n\n"
        "[dim]TIỆN ÍCH:[/] [cyan]models[/] (check/đổi model API)  |  [cyan]remote[/] (kiểm tra/pull Git)  |  [cyan]watch[/] (realtime 20s)  |  [cyan]deps[/] (cài gói)  |  [cyan]reload[/]  |  [cyan]clear[/]  |  [cyan]exit[/]"
    )
    console.print(Panel(
        menu_text,
        title="[bold cyan]Interactive Shell (REPL) - Chọn mã lệnh (1, 2, f, bm, 3a-3c, 4-8, r, 9-12, i) hoặc tên lệnh[/]",
        box=box.ROUNDED,
        border_style="cyan"
    ))

    watcher = RemoteUpdateWatcher(interval=20.0, initial_status=startup_status)
    pt_session = _create_prompt_session()
    watcher.start()
    if startup_status.get("is_git_repo") and startup_status.get("remote_url"):
        mode_note = (
            "tức thì khi chờ lệnh (prompt_toolkit)"
            if pt_session is not None
            else "hàng đợi khi Enter / xong lệnh (cài 'prompt_toolkit' để hiện tức thì)"
        )
        console.print(f"[dim]🔔 Realtime Remote Watcher: ON (remote Git 20s; file .py / .ipynb / .c / .json / Git 2.5s; chế độ: {mode_note}; gõ 'watch').[/]")

    restart_requested = False
    try:
        while True:
            watcher.check_code_changes()
            if watcher.offer_code_reload(default_restart=False, interactive=True):
                restart_requested = True
                break
            try:
                cmd = _prompt_with_remote_watcher(
                    watcher,
                    pt_session,
                    "<ansibrightcyan><b>nextgen</b></ansibrightcyan> <ansiwhite><b>❯</b></ansiwhite> ",
                    "\n[bold cyan]nextgen[/] [bold bright_white]❯[/]",
                )
                if not cmd:
                    if watcher.has_pending_code_reload and watcher.offer_code_reload(default_restart=True, interactive=True):
                        restart_requested = True
                        break
                    continue

                parts = cmd.split()
                base_cmd = parts[0].lower()

                if base_cmd in ["exit", "quit", "q"]:
                    console.print("[bold yellow]Session ended. Happy researching![/]")
                    break
                elif base_cmd in ["reload", "restart-cli", "reexec"]:
                    console.print("[cyan]🔄 Đang thoát phiên cũ và khởi động lại CLI...[/]")
                    restart_requested = True
                    break
                elif base_cmd in ["back", "b"]:
                    console.print("[yellow]Already at the main menu. Type 'exit' to quit.[/]")
                elif base_cmd in ["1", "config", "auth", "setup"]:
                    cmd_config()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["models", "model", "check-model", "check_model"]:
                    q_arg = " ".join(parts[1:]).strip() if len(parts) > 1 else None
                    cmd_check_models(query=q_arg)
                elif base_cmd in ["2", "status"]:
                    cmd_status()
                elif base_cmd in ["f", "flow"]:
                    cmd_flow()
                elif base_cmd in ["bm", "benchmarks", "benchmark", "datasets", "ds"]:
                    cmd_benchmarks()
                elif base_cmd in ["i", "inspect"]:
                    cmd_inspect(sample=(" ".join(parts[1:]).strip() or None), interactive=True)
                elif base_cmd in ["3a", "3", "generate"]:
                    cmd_generate()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["r", "3r", "resume"]:
                    cmd_resume()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["3b", "bin-llm", "binary-llm"]:
                    cmd_binary_llm()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["3c", "baselines", "baseline"]:
                    cmd_baselines()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["4", "validate"]:
                    cmd_validate()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["5", "analyze"]:
                    cmd_analyze()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["6", "evaluate"]:
                    cmd_evaluate()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["7", "run-all", "run_all"]:
                    if _guard_incomplete_run_before_start("Chuỗi Run-All", interactive=True) != "proceed":
                        continue
                    console.print("")
                    console.print(Rule("[bold cyan]Chuỗi Nghiên Cứu Tự Động (Run-All Pipeline)[/]", align="left", style="cyan"))
                    picked_all = _prompt_benchmark_selection(
                        table_title="Chọn Tập Benchmark Chung cho Run-All (1c Baselines + 1a LLM)",
                        default_choice="paper_core",
                        show_orig_col=True,
                    )
                    if not picked_all:
                        continue
                    shared_targets = [bm["file"] for bm in picked_all]
                    cmd_baselines(auto_confirm=True, target_files=shared_targets)
                    if not cmd_generate(from_run_all=True, preset_targets=shared_targets, skip_incomplete_guard=True):
                        watcher.refresh_data_baseline()
                        console.print("[yellow]Đã tạm dừng chuỗi Run-All tại Phase 1a. Dùng lệnh 'resume' (r) sau khi có kết quả hoặc sửa cấu hình để chạy tiếp![/]")
                        continue
                    if cmd_validate(auto_confirm=True) and cmd_analyze(auto_confirm=True):
                        cmd_evaluate(auto_confirm=True)
                    watcher.refresh_data_baseline()
                    cmd_status()
                elif base_cmd in ["8", "traditional", "trad"]:
                    if _guard_incomplete_run_before_start("Trọn Gói Traditional", interactive=True) != "proceed":
                        continue
                    console.print("")
                    console.print(Rule("[bold cyan]Trọn Gói Baseline Truyền Thống (No-LLM Pipeline)[/]", align="left", style="cyan"))
                    if cmd_baselines(auto_confirm=True) and cmd_validate(auto_confirm=True) and cmd_analyze(auto_confirm=True):
                        cmd_evaluate(auto_confirm=True)
                    watcher.refresh_data_baseline()
                    cmd_status()
                elif base_cmd in ["9", "0", "clean", "tree", "prune"]:
                    cmd_clean()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["10", "report", "summary"]:
                    snap_arg = " ".join(parts[1:]).strip() or None
                    cmd_report(snapshot=snap_arg, interactive=(snap_arg is None))
                elif base_cmd in ["11", "sync", "git-sync"]:
                    cmd_sync()
                    watcher.refresh_baseline()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["12", "sync-results", "sync_results", "push-results", "pull-results"]:
                    sr_action = "push" if base_cmd == "push-results" else ("pull" if base_cmd == "pull-results" else (parts[1].lower() if len(parts) > 1 else None))
                    sr_branch = parts[1] if (base_cmd in ("push-results", "pull-results") and len(parts) > 1) else (parts[2] if len(parts) > 2 else None)
                    cmd_sync_results(action=sr_action, branch=sr_branch, interactive=True)
                    watcher.refresh_baseline()
                    watcher.refresh_data_baseline()
                elif base_cmd in ["remote", "update", "fetch", "git-pull", "check-remote"]:
                    st = check_remote_updates(interactive=True, show_uptodate=True, timeout=15, allow_manual_fetch_fallback=True)
                    watcher.set_baseline(st)
                    watcher.check_code_changes()
                    watcher.check_data_changes()
                    watcher.refresh_git_dirty_baseline()
                    if watcher.offer_code_reload(default_restart=True, interactive=True):
                        restart_requested = True
                        break
                elif base_cmd == "watch":
                    _handle_watch_command(watcher, " ".join(parts[1:]), pt_session is not None)
                elif base_cmd in ["deps", "install-deps", "env"]:
                    check_and_offer_dependencies(startup=False, interactive=True, always_show=True)
                    if pt_session is None:
                        pt_session = _create_prompt_session()
                elif base_cmd == "clear":
                    os.system('cls' if os.name == 'nt' else 'clear')
                    render_header()
                elif base_cmd == "help":
                    console.print(Panel(menu_text, box=box.ROUNDED))
                else:
                    console.print(f"[bold red]Lệnh không hợp lệ:[/] '{cmd}'. Gõ [bold yellow]1-12[/] / [bold yellow]3a-3c[/] / [bold yellow]r[/] hoặc [bold cyan]help[/] để xem danh sách.", style="red")
            except (KeyboardInterrupt, EOFError):
                console.print("\n[bold yellow]Đã nhận lệnh thoát (Ctrl+C / EOF). Hẹn gặp lại![/]")
                break
            except Exception as e:
                console.print(f"\n[bold red]✘ Thông báo lỗi:[/] {e}")
                console.print("[dim yellow]Phiên tương tác vẫn được duy trì an toàn. Bạn có thể chọn bước tiếp theo hoặc gõ 'help'.[/]\n")
    finally:
        watcher.stop()
    if restart_requested:
        raise SystemExit(restart_cli_process(launch_cwd, launch_args))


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

    # flow
    subparsers.add_parser("flow", help="Render 2D Next-Gen dataflow diagram & paper methodology explanations")

    # benchmarks / datasets
    subparsers.add_parser("benchmarks", aliases=["datasets", "ds"], help="Show C benchmark profiles, I/O contracts, 5 focuses & paper rationale")

    # inspect
    insp_p = subparsers.add_parser("inspect", help="Inspect individual variant code diff, Phase 2 gate, Radare2/strace, and YARA hits")
    insp_p.add_argument("--sample", help="Sample name, substring, or index (#)")
    insp_p.add_argument("--source", help="Filter by benchmark source (e.g. calcolatrice, crypto_aes, rest_api)")
    insp_p.add_argument("--method", help="Filter by method (LLM, COMPILER_FLAG, METAME, BINARY_LLM)")
    insp_p.add_argument("--gate", help="Filter by Phase 2 gate (RETAIN, DROP, No-Op)")

    # auth
    auth_p = subparsers.add_parser("auth", help="Configure Kaggle or Commercial API credentials")
    auth_p.add_argument("--username", help="Kaggle username")
    auth_p.add_argument("--key", help="Kaggle API key")

    # config
    subparsers.add_parser("config", help="Select model and engine (Kaggle GPU vs Commercial API)")

    # models / check-model
    mod_p = subparsers.add_parser("models", aliases=["check-model"], help="Verify configured API model or search provider model catalog")
    mod_p.add_argument("--search", help="Keyword to search provider models (e.g. 'claude', 'qwen', 'free')")

    # generate
    subparsers.add_parser("generate", help="Launch LLM variant generation")

    # resume
    subparsers.add_parser("resume", help="Inspect Kaggle checkpoints, pick newest version, and resume pipeline")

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
    rep_p = subparsers.add_parser("report", help="Print comprehensive evaluation report (completed vs unrun)")
    rep_p.add_argument("--snapshot", help="Archive snapshot folder name, index (#), 'latest', or 'current'")

    # traditional
    subparsers.add_parser("traditional", help="Execute complete non-LLM traditional baseline pipeline")

    # run-all
    subparsers.add_parser("run-all", help="Execute complete pipeline end-to-end")

    # clean
    subparsers.add_parser("clean", help="Manage and prune outputs, explore dynamic tree")

    # sync
    subparsers.add_parser("sync", help="Commit & push local code changes to GitHub remote")

    # sync-results
    sr_p = subparsers.add_parser("sync-results", aliases=["push-results", "pull-results"], help="Push or pull results/ via a dedicated Git branch (without modifying main)")
    sr_p.add_argument("--action", choices=["push", "pull"], help="Push local results/ to branch or pull results/ from branch")
    sr_p.add_argument("--branch", default=None, help="Dedicated Git branch name for results (default: results)")
    sr_p.add_argument("--no-snapshots", action="store_true", help="When pushing, exclude archive snapshot subfolders and push only root results files")

    # remote
    subparsers.add_parser("remote", help="Check remote for new commits and fetch/merge/pull")

    # deps
    subparsers.add_parser("deps", aliases=["install-deps"], help="Check & install missing Python packages")

    args = parser.parse_args()

    if args.subcommand == "interactive" or not args.subcommand:
        cmd_interactive()
        return
    elif args.subcommand == "status":
        cmd_status()
    elif args.subcommand == "flow":
        cmd_flow()
    elif args.subcommand in ["benchmarks", "datasets", "ds"]:
        cmd_benchmarks()
    elif args.subcommand == "inspect":
        cmd_inspect(
            sample=args.sample,
            source=args.source,
            method=args.method,
            gate=args.gate,
            interactive=(not args.batch and sys.stdin.isatty()),
        )
    elif args.subcommand == "auth":
        cmd_auth(args.username, args.key)
    elif args.subcommand == "config":
        cmd_config()
    elif args.subcommand in ["models", "check-model"]:
        cmd_check_models(query=getattr(args, "search", None))
    elif args.subcommand == "generate":
        cmd_generate()
    elif args.subcommand == "resume":
        cmd_resume()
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
        cmd_report(
            snapshot=getattr(args, "snapshot", None),
            interactive=(not args.batch and not getattr(args, "snapshot", None) and sys.stdin.isatty()),
        )
    elif args.subcommand == "clean":
        cmd_clean()
    elif args.subcommand == "sync":
        cmd_sync()
    elif args.subcommand in ("sync-results", "push-results", "pull-results"):
        sr_act = "push" if args.subcommand == "push-results" else ("pull" if args.subcommand == "pull-results" else getattr(args, "action", None))
        cmd_sync_results(
            action=sr_act,
            branch=getattr(args, "branch", None),
            include_snapshots=(False if getattr(args, "no_snapshots", False) else None),
            interactive=(not args.batch and sys.stdin.isatty()),
        )
    elif args.subcommand == "remote":
        cmd_remote()
    elif args.subcommand in ["deps", "install-deps"]:
        cmd_deps()
    elif args.subcommand == "traditional":
        is_tty = (not args.batch and sys.stdin.isatty())
        if _guard_incomplete_run_before_start("Trọn Gói Traditional", interactive=is_tty) == "proceed":
            if cmd_baselines(auto_confirm=True) and cmd_validate(auto_confirm=True) and cmd_analyze(auto_confirm=True):
                if cmd_evaluate(auto_confirm=True):
                    cmd_report()
    elif args.subcommand == "run-all":
        is_tty = (not args.batch and sys.stdin.isatty())
        if _guard_incomplete_run_before_start("Chuỗi Run-All", interactive=is_tty) == "proceed":
            cmd_baselines(auto_confirm=True)
            if cmd_generate(from_run_all=True, skip_incomplete_guard=True):
                if cmd_validate(auto_confirm=True) and cmd_analyze(auto_confirm=True):
                    if cmd_evaluate(auto_confirm=True):
                        cmd_report()

    if not args.batch:
        cmd_interactive()


if __name__ == "__main__":
    main()
