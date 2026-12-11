"""
llm_client.py: Handles prompting local/remote LLM (Ollama or Commercial APIs),
extracting structured variants + C code blocks, running pre-save sanity checks,
and saving variants with complete provenance logs.
"""
import os
import re
import json
import time
import difflib
import hashlib
import requests
from .prompts import (
    build_prompt_bundle,
    validate_c_variant_sanity,
)


def _extract_http_error_detail(resp: requests.Response) -> str:
    """Extract concise human-readable error detail from a failed HTTP response."""
    status = getattr(resp, "status_code", "?")
    detail = ""
    try:
        data = resp.json()
        if isinstance(data, dict):
            err = data.get("error")
            if isinstance(err, dict):
                msg = err.get("message") or ""
                code = err.get("code")
                meta = err.get("metadata")
                raw_meta = ""
                if isinstance(meta, dict) and meta.get("raw"):
                    raw_meta = f" ({str(meta.get('raw'))[:120]})"
                detail = f"{msg}{raw_meta}".strip()
                if code and str(code) not in detail:
                    detail = f"[{code}] {detail}".strip()
            elif isinstance(err, str):
                detail = err
            elif data.get("message"):
                detail = str(data.get("message"))
    except Exception:
        pass
    if not detail:
        try:
            detail = (resp.text or "").strip()[:200]
        except Exception:
            detail = ""
    return f"HTTP {status}: {detail}" if detail else f"HTTP {status} {getattr(resp, 'reason', '')}".strip()


def _raise_for_status_with_detail(resp: requests.Response):
    """Raise HTTPError enriched with API JSON error message when available."""
    if resp.status_code >= 400:
        raise requests.HTTPError(_extract_http_error_detail(resp), response=resp)


def fetch_provider_models(provider: str, api_key: str = "", timeout: int = 15) -> dict:
    """
    Fetch available model list from a Commercial LLM provider.
    Returns dict(ok, models=[{id, name, context_length, prompt_price, completion_price}], error, http_status).
    """
    prov = (provider or "").strip().lower()
    key = (api_key or "").strip()
    models = []

    try:
        if prov == "openrouter":
            headers = {"Content-Type": "application/json"}
            if key:
                headers["Authorization"] = f"Bearer {key}"
            resp = requests.get("https://openrouter.ai/api/v1/models", headers=headers, timeout=timeout)
            if resp.status_code >= 400:
                return {"ok": False, "models": [], "error": _extract_http_error_detail(resp), "http_status": resp.status_code}
            payload = resp.json()
            for item in payload.get("data", []) or []:
                mid = str(item.get("id") or "").strip()
                if not mid:
                    continue
                pricing = item.get("pricing") or {}
                models.append({
                    "id": mid,
                    "name": str(item.get("name") or mid),
                    "context_length": item.get("context_length"),
                    "prompt_price": pricing.get("prompt"),
                    "completion_price": pricing.get("completion"),
                })
            return {"ok": True, "models": models, "error": "", "http_status": resp.status_code}

        if prov == "openai":
            if not key:
                return {"ok": False, "models": [], "error": "Cần OpenAI API key để tải danh sách model.", "http_status": None}
            resp = requests.get(
                "https://api.openai.com/v1/models",
                headers={"Authorization": f"Bearer {key}"},
                timeout=timeout,
            )
            if resp.status_code >= 400:
                return {"ok": False, "models": [], "error": _extract_http_error_detail(resp), "http_status": resp.status_code}
            for item in resp.json().get("data", []) or []:
                mid = str(item.get("id") or "").strip()
                if mid:
                    models.append({"id": mid, "name": mid, "context_length": None, "prompt_price": None, "completion_price": None})
            return {"ok": True, "models": models, "error": "", "http_status": resp.status_code}

        if prov == "anthropic":
            if not key:
                return {"ok": False, "models": [], "error": "Cần Anthropic API key để tải danh sách model.", "http_status": None}
            resp = requests.get(
                "https://api.anthropic.com/v1/models",
                headers={"x-api-key": key, "anthropic-version": "2023-06-01"},
                timeout=timeout,
            )
            if resp.status_code >= 400:
                return {"ok": False, "models": [], "error": _extract_http_error_detail(resp), "http_status": resp.status_code}
            for item in resp.json().get("data", []) or []:
                mid = str(item.get("id") or "").strip()
                if mid:
                    models.append({
                        "id": mid,
                        "name": str(item.get("display_name") or mid),
                        "context_length": None,
                        "prompt_price": None,
                        "completion_price": None,
                    })
            return {"ok": True, "models": models, "error": "", "http_status": resp.status_code}

        if prov == "gemini":
            if not key:
                return {"ok": False, "models": [], "error": "Cần Gemini API key để tải danh sách model.", "http_status": None}
            resp = requests.get(
                f"https://generativelanguage.googleapis.com/v1beta/models?key={key}",
                timeout=timeout,
            )
            if resp.status_code >= 400:
                return {"ok": False, "models": [], "error": _extract_http_error_detail(resp), "http_status": resp.status_code}
            for item in resp.json().get("models", []) or []:
                raw_name = str(item.get("name") or "").strip()
                mid = raw_name[len("models/"):] if raw_name.startswith("models/") else raw_name
                if mid:
                    models.append({
                        "id": mid,
                        "name": str(item.get("displayName") or mid),
                        "context_length": item.get("inputTokenLimit"),
                        "prompt_price": None,
                        "completion_price": None,
                    })
            return {"ok": True, "models": models, "error": "", "http_status": resp.status_code}

        return {"ok": False, "models": [], "error": f"Unsupported provider: {provider}", "http_status": None}
    except Exception as e:
        return {"ok": False, "models": [], "error": str(e), "http_status": None}


def search_provider_models(models: list, query: str = "", limit: int = 20) -> list:
    """Filter or rank fetched provider models by keyword/fuzzy match."""
    q = (query or "").strip().lower()
    if not models:
        return []
    if not q:
        return models[:limit]
    if q == "free":
        free_items = []
        for m in models:
            try:
                p = float(m.get("prompt_price") if m.get("prompt_price") is not None else -1)
                c = float(m.get("completion_price") if m.get("completion_price") is not None else -1)
                if p == 0.0 and c == 0.0:
                    free_items.append(m)
            except Exception:
                pass
        if free_items:
            return free_items[:limit]

    tokens = [t for t in re.split(r"[\s,]+", q) if t]
    exact_sub = []
    partial = []
    for m in models:
        hay = f"{m.get('id', '')} {m.get('name', '')}".lower()
        if q in hay:
            exact_sub.append(m)
        elif tokens and all(tok in hay for tok in tokens):
            partial.append(m)

    ranked = exact_sub + partial
    if len(ranked) < limit:
        seen = {m["id"] for m in ranked}
        id_map = {m["id"]: m for m in models}
        lower_to_id = {m["id"].lower(): m["id"] for m in models}
        for match_lower in difflib.get_close_matches(q, list(lower_to_id.keys()), n=limit, cutoff=0.35):
            orig_id = lower_to_id[match_lower]
            if orig_id not in seen:
                seen.add(orig_id)
                ranked.append(id_map[orig_id])
    return ranked[:limit]


def check_model_exists(provider: str, model: str, api_key: str = "", timeout: int = 15) -> dict:
    """
    Check if `model` exists in the provider's model catalog.
    Returns dict(ok, exists, model_info, suggestions, total_models, error, http_status).
    """
    target = (model or "").strip()
    if not target:
        return {
            "ok": False,
            "exists": False,
            "model_info": None,
            "suggestions": [],
            "total_models": 0,
            "error": "Tên model đang trống.",
            "http_status": None,
        }

    cat = fetch_provider_models(provider, api_key=api_key, timeout=timeout)
    if not cat.get("ok"):
        return {
            "ok": False,
            "exists": None,
            "model_info": None,
            "suggestions": [],
            "total_models": 0,
            "error": cat.get("error", "Không tải được danh sách model."),
            "http_status": cat.get("http_status"),
        }

    models = cat.get("models", [])
    by_id = {m["id"]: m for m in models}
    if target in by_id:
        return {
            "ok": True,
            "exists": True,
            "model_info": by_id[target],
            "suggestions": [],
            "total_models": len(models),
            "error": "",
            "http_status": cat.get("http_status"),
        }

    suggestions = search_provider_models(models, target, limit=8)
    return {
        "ok": True,
        "exists": False,
        "model_info": None,
        "suggestions": suggestions,
        "total_models": len(models),
        "error": f"Model '{target}' không tồn tại trong danh sách {len(models)} model của {provider.upper()}.",
        "http_status": cat.get("http_status"),
    }


def _call_commercial_chat(
    provider: str,
    model: str,
    api_key: str,
    user_prompt: str,
    sys_prompt: str = "",
    temperature: float = 0.4,
    seed: int = None,
    max_tokens: int = None,
    timeout: int = 180,
) -> tuple:
    """
    Send a single chat/generation request to a Commercial LLM provider.
    Returns (text_reply, http_status). Raises requests.HTTPError or ValueError on error.
    """
    prov = (provider or "").strip().lower()
    if prov == "openrouter":
        url = "https://openrouter.ai/api/v1/chat/completions"
        headers = {
            "Authorization": f"Bearer {api_key}",
            "Content-Type": "application/json",
            "HTTP-Referer": "https://github.com/FUCLU/Next-Gen-Reproduce-",
            "X-Title": "Next-Gen Metamorphism Research",
        }
        msgs = ([{"role": "system", "content": sys_prompt}] if sys_prompt else []) + [{"role": "user", "content": user_prompt}]
        payload = {"model": model, "messages": msgs, "temperature": temperature}
        if seed is not None:
            payload["seed"] = seed
        if max_tokens is not None:
            payload["max_tokens"] = max_tokens
        resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
        _raise_for_status_with_detail(resp)
        data = resp.json()
        if isinstance(data, dict) and data.get("error"):
            err_obj = data["error"]
            msg = err_obj.get("message", str(err_obj)) if isinstance(err_obj, dict) else str(err_obj)
            raise requests.HTTPError(f"API error: {msg}", response=resp)
        msg = ((data.get("choices") or [{}])[0].get("message") or {})
        return str(msg.get("content") or msg.get("reasoning") or ""), resp.status_code

    if prov == "openai":
        url = "https://api.openai.com/v1/chat/completions"
        headers = {"Authorization": f"Bearer {api_key}", "Content-Type": "application/json"}
        msgs = ([{"role": "system", "content": sys_prompt}] if sys_prompt else []) + [{"role": "user", "content": user_prompt}]
        payload = {"model": model, "messages": msgs, "temperature": temperature}
        if seed is not None:
            payload["seed"] = seed
        if max_tokens is not None:
            payload["max_tokens"] = max_tokens
        resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
        _raise_for_status_with_detail(resp)
        data = resp.json()
        return str(((data.get("choices") or [{}])[0].get("message") or {}).get("content") or ""), resp.status_code

    if prov == "anthropic":
        url = "https://api.anthropic.com/v1/messages"
        headers = {
            "x-api-key": api_key,
            "anthropic-version": "2023-06-01",
            "content-type": "application/json",
        }
        payload = {
            "model": model,
            "max_tokens": max_tokens or 4096,
            "temperature": temperature,
            "messages": [{"role": "user", "content": user_prompt}],
        }
        if sys_prompt:
            payload["system"] = sys_prompt
        resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
        _raise_for_status_with_detail(resp)
        data = resp.json()
        return str(((data.get("content") or [{}])[0]).get("text") or ""), resp.status_code

    if prov == "gemini":
        url = f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent?key={api_key}"
        headers = {"Content-Type": "application/json"}
        gen_cfg = {"temperature": temperature}
        if max_tokens is not None:
            gen_cfg["maxOutputTokens"] = max_tokens
        payload = {
            "contents": [{"parts": [{"text": user_prompt}]}],
            "generationConfig": gen_cfg,
        }
        if sys_prompt:
            payload["systemInstruction"] = {"parts": [{"text": sys_prompt}]}
        resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
        _raise_for_status_with_detail(resp)
        data = resp.json()
        parts = (((data.get("candidates") or [{}])[0].get("content") or {}).get("parts") or [{}])
        return str((parts[0] or {}).get("text") or ""), resp.status_code

    raise ValueError(f"Unsupported provider: {provider}")


def preflight_commercial_model(
    provider: str,
    model: str,
    api_key: str,
    run_inference_probe: bool = True,
    timeout: int = 20,
) -> dict:
    """
    Validate commercial API configuration before running a campaign:
    1. Check model existence in provider catalog (when supported/available).
    2. Optionally send a minimal inference ping to verify API key, credits, and model availability.
    """
    prov = (provider or "").strip().lower()
    target = (model or "").strip()
    key = (api_key or "").strip()

    res = {
        "ok": False,
        "provider": prov,
        "model": target,
        "exists_in_catalog": None,
        "model_info": None,
        "suggestions": [],
        "total_models": 0,
        "probe_ok": None,
        "probe_latency": 0.0,
        "probe_reply": "",
        "error": "",
        "http_status": None,
    }

    if not target:
        res["error"] = "Chưa cấu hình tên model."
        return res
    if not key:
        res["error"] = f"Thiếu API key cho {prov.upper()}."
        return res

    cat_chk = check_model_exists(prov, target, api_key=key, timeout=min(timeout, 15))
    res["exists_in_catalog"] = cat_chk.get("exists")
    res["model_info"] = cat_chk.get("model_info")
    res["suggestions"] = cat_chk.get("suggestions", [])
    res["total_models"] = cat_chk.get("total_models", 0)

    if cat_chk.get("exists") is False:
        res["error"] = cat_chk.get("error", f"Model '{target}' không tồn tại.")
        res["http_status"] = cat_chk.get("http_status")
        return res

    if not run_inference_probe:
        res["ok"] = (cat_chk.get("exists") is True)
        if not res["ok"]:
            res["error"] = cat_chk.get("error", "Không thể kiểm tra danh sách model.")
            res["http_status"] = cat_chk.get("http_status")
        return res

    t0 = time.time()
    try:
        reply, status_code = _call_commercial_chat(
            provider=prov,
            model=target,
            api_key=key,
            user_prompt="Reply with OK",
            temperature=0,
            max_tokens=16,
            timeout=timeout,
        )
        res["probe_latency"] = round(time.time() - t0, 2)
        res["http_status"] = status_code
        res["probe_ok"] = True
        res["probe_reply"] = reply.strip()[:80]
        res["ok"] = True
        return res
    except requests.HTTPError as e:
        res["probe_latency"] = round(time.time() - t0, 2)
        res["http_status"] = getattr(e.response, "status_code", None)
        res["probe_ok"] = False
        res["error"] = str(e)
        return res
    except Exception as e:
        res["probe_latency"] = round(time.time() - t0, 2)
        res["probe_ok"] = False
        res["error"] = str(e)
        return res


def build_prompt(
    source_code: str,
    focus_id: str,
    prompt_profile: str = "codegenome",
    source_name: str = "_default",
) -> str:
    """Render user prompt using selected profile, focus strategy, and benchmark I/O contract."""
    _, user_prompt = build_prompt_bundle(
        source_code=source_code,
        focus_id=focus_id,
        source_name=source_name,
        prompt_profile=prompt_profile,
    )
    return user_prompt


def extract_structured_variant(response_text: str) -> dict:
    """
    Parse CoT <think>, optional <manifest> JSON, and <c_code>/fenced C code from LLM output.
    Returns dict(code, manifest, manifest_ok, has_think).
    """
    text = response_text or ""
    has_think = bool(re.search(r"<(?:think|thinking|reasoning)>", text, re.IGNORECASE))

    for close_tag in ("</think>", "</thinking>", "</reasoning>"):
        idx = text.lower().rfind(close_tag)
        if idx != -1:
            text = text[idx + len(close_tag):].strip()
            break
    else:
        text = re.sub(
            r"<(?:think|thinking|reasoning)>.*?</(?:think|thinking|reasoning)>",
            "",
            text,
            flags=re.DOTALL | re.IGNORECASE,
        ).strip()

    manifest = {}
    manifest_ok = False
    m_man = re.search(r"<manifest>\s*(\{.*?\})\s*</manifest>", text, re.DOTALL | re.IGNORECASE)
    if m_man:
        try:
            parsed = json.loads(m_man.group(1))
            if isinstance(parsed, dict) and all(
                k in parsed for k in ("preserved_headers", "preserved_invariants", "transformations_applied")
            ):
                manifest = parsed
                manifest_ok = True
        except Exception:
            pass

    code_region = text
    m_cc = re.search(r"<c_code>(.*?)</c_code>", text, re.DOTALL | re.IGNORECASE)
    if m_cc:
        code_region = m_cc.group(1).strip()

    matches = re.findall(r"```(?:c|cpp)?\s*\n(.*?)```", code_region, re.DOTALL | re.IGNORECASE)
    if matches:
        code = ""
        for block in reversed(matches):
            if block.strip():
                code = block.strip()
                break
        if not code:
            code = code_region.strip()
    else:
        code = code_region.strip()

    return {
        "code": code,
        "manifest": manifest,
        "manifest_ok": manifest_ok,
        "has_think": has_think,
    }


def extract_c_code(response_text: str) -> str:
    """Strip CoT <think>...</think> / <manifest> tags and extract final C code block."""
    return extract_structured_variant(response_text)["code"]


def generate_variant_ollama(
    source_code: str,
    focus_id: str,
    model: str = "qwen2.5-coder:7b",
    base_url: str = "http://localhost:11434",
    seed: int = 42,
    temperature: float = 0.4,
    timeout: int = 300,
    prompt_profile: str = "codegenome",
    source_name: str = "_default",
) -> dict:
    """Generate a single variant via Ollama API (Local or Kaggle)."""
    sys_prompt, user_prompt = build_prompt_bundle(
        source_code=source_code,
        focus_id=focus_id,
        source_name=source_name,
        prompt_profile=prompt_profile,
    )
    num_predict = 8192 if prompt_profile == "cot_strict" else 4096

    payload = {
        "model": model,
        "prompt": user_prompt,
        "stream": False,
        "options": {
            "temperature": temperature,
            "seed": seed,
            "num_predict": num_predict,
        },
    }
    if sys_prompt:
        payload["system"] = sys_prompt

    t0 = time.time()
    try:
        resp = requests.post(f"{base_url}/api/generate", json=payload, timeout=timeout)
        resp.raise_for_status()
        raw_text = resp.json().get("response", "")
        duration = round(time.time() - t0, 2)
        parsed = extract_structured_variant(raw_text)
        code = parsed["code"]
        sanity_ok, sanity_warnings = validate_c_variant_sanity(code, source_name)

        return {
            "success": True,
            "transformed_code": code,
            "duration_seconds": duration,
            "model": model,
            "focus": str(focus_id),
            "seed": seed,
            "prompt_profile": prompt_profile,
            "temperature": temperature,
            "prompt_sha256": hashlib.sha256((sys_prompt + "\n" + user_prompt).encode()).hexdigest(),
            "code_sha256": hashlib.sha256(code.encode()).hexdigest(),
            "identical_to_source": (code.strip() == source_code.strip()),
            "manifest_ok": parsed["manifest_ok"],
            "transformations_applied": parsed["manifest"].get("transformations_applied", []),
            "sanity_ok": sanity_ok,
            "sanity_warnings": sanity_warnings,
            "schema_valid": (parsed["manifest_ok"] and sanity_ok) if prompt_profile == "cot_strict" else sanity_ok,
        }
    except Exception as e:
        return {
            "success": False,
            "error": str(e),
            "duration_seconds": round(time.time() - t0, 2),
            "model": model,
            "focus": str(focus_id),
            "seed": seed,
            "prompt_profile": prompt_profile,
        }


def generate_variant_commercial(
    source_code: str,
    focus_id: str,
    provider: str,
    model: str,
    api_key: str,
    seed: int = 42,
    temperature: float = 0.4,
    timeout: int = 180,
    prompt_profile: str = "codegenome",
    source_name: str = "_default",
) -> dict:
    """
    Generate a variant via Commercial LLM REST APIs:
    - OpenRouter (openrouter.ai)
    - OpenAI (api.openai.com)
    - Anthropic (api.anthropic.com)
    - Gemini (generativelanguage.googleapis.com)
    """
    sys_prompt, user_prompt = build_prompt_bundle(
        source_code=source_code,
        focus_id=focus_id,
        source_name=source_name,
        prompt_profile=prompt_profile,
    )

    provider = provider.lower()
    t0 = time.time()
    raw_text = ""

    try:
        max_tok = (8192 if prompt_profile == "cot_strict" else 4096) if provider == "anthropic" else None
        raw_text, _ = _call_commercial_chat(
            provider=provider,
            model=model,
            api_key=api_key,
            user_prompt=user_prompt,
            sys_prompt=sys_prompt,
            temperature=temperature,
            seed=seed,
            max_tokens=max_tok,
            timeout=timeout,
        )

        duration = round(time.time() - t0, 2)
        parsed = extract_structured_variant(raw_text)
        code = parsed["code"]
        sanity_ok, sanity_warnings = validate_c_variant_sanity(code, source_name)

        return {
            "success": True,
            "transformed_code": code,
            "duration_seconds": duration,
            "model": model,
            "focus": str(focus_id),
            "seed": seed,
            "prompt_profile": prompt_profile,
            "temperature": temperature,
            "prompt_sha256": hashlib.sha256((sys_prompt + "\n" + user_prompt).encode()).hexdigest(),
            "code_sha256": hashlib.sha256(code.encode()).hexdigest(),
            "identical_to_source": (code.strip() == source_code.strip()),
            "manifest_ok": parsed["manifest_ok"],
            "transformations_applied": parsed["manifest"].get("transformations_applied", []),
            "sanity_ok": sanity_ok,
            "sanity_warnings": sanity_warnings,
            "schema_valid": (parsed["manifest_ok"] and sanity_ok) if prompt_profile == "cot_strict" else sanity_ok,
        }

    except Exception as e:
        return {
            "success": False,
            "error": str(e),
            "duration_seconds": round(time.time() - t0, 2),
            "model": model,
            "focus": str(focus_id),
            "seed": seed,
            "prompt_profile": prompt_profile,
        }


def save_variant(variant_data: dict, source_name: str, variants_dir: str, date_str: str = None):
    """Save variant code to file in dynamic tree layout (date/model/source/focus) and append provenance entry."""
    os.makedirs(variants_dir, exist_ok=True)
    if not variant_data.get("success"):
        return None

    from datetime import datetime
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    safe_model = variant_data["model"].replace(":", "-").replace("/", "_")
    profile = variant_data.get("prompt_profile", "codegenome")
    focus_dir = f"focus_{variant_data['focus']}"
    tree_dir = os.path.join(variants_dir, date_str, safe_model, source_name, focus_dir)
    os.makedirs(tree_dir, exist_ok=True)

    profile_suffix = "__cot" if profile == "cot_strict" else ""
    filename = f"{source_name}__{safe_model}__f{variant_data['focus']}__s{variant_data['seed']}{profile_suffix}.c"
    filepath = os.path.join(tree_dir, filename)

    with open(filepath, "w", encoding="utf-8") as f:
        f.write(variant_data["transformed_code"])

    rel_path = os.path.join(date_str, safe_model, source_name, focus_dir, filename).replace("\\", "/")
    meta_entry = {
        "file": filename,
        "rel_path": rel_path,
        "date": date_str,
        "source": source_name,
        "model": variant_data["model"],
        "focus": variant_data["focus"],
        "seed": variant_data["seed"],
        "prompt_profile": profile,
        "duration_seconds": variant_data["duration_seconds"],
        "identical_to_source": variant_data.get("identical_to_source", False),
        "schema_valid": variant_data.get("schema_valid", False),
        "manifest_ok": variant_data.get("manifest_ok", False),
        "sanity_ok": variant_data.get("sanity_ok", True),
        "sanity_warnings": variant_data.get("sanity_warnings", []),
        "transformations_applied": variant_data.get("transformations_applied", []),
        "prompt_sha256": variant_data.get("prompt_sha256", ""),
        "code_sha256": variant_data.get("code_sha256", ""),
    }

    meta_log = os.path.join(variants_dir, "metadata.jsonl")
    with open(meta_log, "a", encoding="utf-8") as f:
        f.write(json.dumps(meta_entry) + "\n")

    return filepath
