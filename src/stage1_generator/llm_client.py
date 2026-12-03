"""
llm_client.py: Handles prompting local/remote LLM (Ollama or Commercial APIs),
extracting structured variants + C code blocks, running pre-save sanity checks,
and saving variants with complete provenance logs.
"""
import os
import re
import json
import time
import hashlib
import requests
from .prompts import (
    build_prompt_bundle,
    validate_c_variant_sanity,
)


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
        if provider == "openrouter":
            url = "https://openrouter.ai/api/v1/chat/completions"
            headers = {
                "Authorization": f"Bearer {api_key}",
                "Content-Type": "application/json",
                "HTTP-Referer": "https://github.com/FUCLU/Next-Gen-Reproduce-",
                "X-Title": "Next-Gen Metamorphism Research",
            }
            msgs = ([{"role": "system", "content": sys_prompt}] if sys_prompt else []) + [{"role": "user", "content": user_prompt}]
            payload = {"model": model, "messages": msgs, "temperature": temperature, "seed": seed}
            resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
            resp.raise_for_status()
            raw_text = resp.json()["choices"][0]["message"]["content"]

        elif provider == "openai":
            url = "https://api.openai.com/v1/chat/completions"
            headers = {"Authorization": f"Bearer {api_key}", "Content-Type": "application/json"}
            msgs = ([{"role": "system", "content": sys_prompt}] if sys_prompt else []) + [{"role": "user", "content": user_prompt}]
            payload = {"model": model, "messages": msgs, "temperature": temperature, "seed": seed}
            resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
            resp.raise_for_status()
            raw_text = resp.json()["choices"][0]["message"]["content"]

        elif provider == "anthropic":
            url = "https://api.anthropic.com/v1/messages"
            headers = {
                "x-api-key": api_key,
                "anthropic-version": "2023-06-01",
                "content-type": "application/json",
            }
            payload = {
                "model": model,
                "max_tokens": 8192 if prompt_profile == "cot_strict" else 4096,
                "temperature": temperature,
                "messages": [{"role": "user", "content": user_prompt}],
            }
            if sys_prompt:
                payload["system"] = sys_prompt
            resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
            resp.raise_for_status()
            raw_text = resp.json()["content"][0]["text"]

        elif provider == "gemini":
            url = f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent?key={api_key}"
            headers = {"Content-Type": "application/json"}
            payload = {
                "contents": [{"parts": [{"text": user_prompt}]}],
                "generationConfig": {"temperature": temperature},
            }
            if sys_prompt:
                payload["systemInstruction"] = {"parts": [{"text": sys_prompt}]}
            resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
            resp.raise_for_status()
            raw_text = resp.json()["candidates"][0]["content"]["parts"][0]["text"]

        else:
            raise ValueError(f"Unsupported provider: {provider}")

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
