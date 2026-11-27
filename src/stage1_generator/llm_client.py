"""
llm_client.py: Handles prompting local/remote LLM (Ollama or Commercial APIs),
extracting C code blocks, and saving variants with complete provenance logs.
Supports:
  - Ollama (Local or Kaggle GPU T4)
  - Commercial APIs: OpenRouter, OpenAI, Anthropic, Google Gemini
"""
import os
import re
import json
import time
import hashlib
import requests
from .prompts import PROMPT_TEMPLATE, FOCUS_STRATEGIES


def extract_c_code(response_text: str) -> str:
    """Extract code enclosed in markdown code blocks, or raw text if no block."""
    match = re.search(r"```(?:c|cpp)?\s*\n(.*?)```", response_text, re.DOTALL)
    if match:
        return match.group(1).strip()
    # If no fences, fallback to full text
    return response_text.strip()


def generate_variant_ollama(
    source_code: str,
    focus_id: str,
    model: str = "qwen2.5-coder:7b",
    base_url: str = "http://localhost:11434",
    seed: int = 42,
    temperature: float = 0.4,
    timeout: int = 300
) -> dict:
    """Generate a single variant via Ollama API (Local or Kaggle)."""
    focus_desc = FOCUS_STRATEGIES.get(str(focus_id), FOCUS_STRATEGIES.get("1", ""))
    prompt = PROMPT_TEMPLATE.format(focus=focus_desc, code=source_code)
    
    payload = {
        "model": model,
        "prompt": prompt,
        "stream": False,
        "options": {
            "temperature": temperature,
            "seed": seed,
            "num_predict": 4096
        }
    }
    
    t0 = time.time()
    try:
        resp = requests.post(f"{base_url}/api/generate", json=payload, timeout=timeout)
        resp.raise_for_status()
        raw_text = resp.json().get("response", "")
        duration = round(time.time() - t0, 2)
        code = extract_c_code(raw_text)
        
        return {
            "success": True,
            "transformed_code": code,
            "duration_seconds": duration,
            "model": model,
            "focus": str(focus_id),
            "seed": seed,
            "temperature": temperature,
            "prompt_sha256": hashlib.sha256(prompt.encode()).hexdigest(),
            "code_sha256": hashlib.sha256(code.encode()).hexdigest(),
            "identical_to_source": (code.strip() == source_code.strip())
        }
    except Exception as e:
        return {
            "success": False,
            "error": str(e),
            "duration_seconds": round(time.time() - t0, 2),
            "model": model,
            "focus": str(focus_id),
            "seed": seed
        }


def generate_variant_commercial(
    source_code: str,
    focus_id: str,
    provider: str,
    model: str,
    api_key: str,
    seed: int = 42,
    temperature: float = 0.4,
    timeout: int = 180
) -> dict:
    """
    Generate a variant via Commercial LLM REST APIs:
    - OpenRouter (openrouter.ai)
    - OpenAI (api.openai.com)
    - Anthropic (api.anthropic.com)
    - Gemini (generativelanguage.googleapis.com)
    """
    focus_desc = FOCUS_STRATEGIES.get(str(focus_id), FOCUS_STRATEGIES.get("1", ""))
    prompt = PROMPT_TEMPLATE.format(focus=focus_desc, code=source_code)
    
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
                "X-Title": "Next-Gen Metamorphism Research"
            }
            payload = {
                "model": model,
                "messages": [{"role": "user", "content": prompt}],
                "temperature": temperature,
                "seed": seed
            }
            resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
            resp.raise_for_status()
            data = resp.json()
            raw_text = data["choices"][0]["message"]["content"]

        elif provider == "openai":
            url = "https://api.openai.com/v1/chat/completions"
            headers = {
                "Authorization": f"Bearer {api_key}",
                "Content-Type": "application/json"
            }
            payload = {
                "model": model,
                "messages": [{"role": "user", "content": prompt}],
                "temperature": temperature,
                "seed": seed
            }
            resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
            resp.raise_for_status()
            data = resp.json()
            raw_text = data["choices"][0]["message"]["content"]

        elif provider == "anthropic":
            url = "https://api.anthropic.com/v1/messages"
            headers = {
                "x-api-key": api_key,
                "anthropic-version": "2023-06-01",
                "content-type": "application/json"
            }
            payload = {
                "model": model,
                "max_tokens": 4096,
                "temperature": temperature,
                "messages": [{"role": "user", "content": prompt}]
            }
            resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
            resp.raise_for_status()
            data = resp.json()
            raw_text = data["content"][0]["text"]

        elif provider == "gemini":
            # Direct Gemini REST endpoint
            url = f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent?key={api_key}"
            headers = {"Content-Type": "application/json"}
            payload = {
                "contents": [{"parts": [{"text": prompt}]}],
                "generationConfig": {"temperature": temperature}
            }
            resp = requests.post(url, headers=headers, json=payload, timeout=timeout)
            resp.raise_for_status()
            data = resp.json()
            raw_text = data["candidates"][0]["content"]["parts"][0]["text"]

        else:
            raise ValueError(f"Unsupported provider: {provider}")

        duration = round(time.time() - t0, 2)
        code = extract_c_code(raw_text)

        return {
            "success": True,
            "transformed_code": code,
            "duration_seconds": duration,
            "model": model,
            "focus": str(focus_id),
            "seed": seed,
            "temperature": temperature,
            "prompt_sha256": hashlib.sha256(prompt.encode()).hexdigest(),
            "code_sha256": hashlib.sha256(code.encode()).hexdigest(),
            "identical_to_source": (code.strip() == source_code.strip())
        }

    except Exception as e:
        return {
            "success": False,
            "error": str(e),
            "duration_seconds": round(time.time() - t0, 2),
            "model": model,
            "focus": str(focus_id),
            "seed": seed
        }


def save_variant(variant_data: dict, source_name: str, variants_dir: str, date_str: str = None):
    """Save variant code to file in dynamic tree layout (date/model/source/focus) and append provenance entry."""
    os.makedirs(variants_dir, exist_ok=True)
    if not variant_data.get("success"):
        return None

    from datetime import datetime
    date_str = date_str or datetime.now().strftime("%Y-%m-%d")
    safe_model = variant_data["model"].replace(":", "-").replace("/", "_")
    focus_dir = f"focus_{variant_data['focus']}"
    tree_dir = os.path.join(variants_dir, date_str, safe_model, source_name, focus_dir)
    os.makedirs(tree_dir, exist_ok=True)

    filename = f"{source_name}__{safe_model}__f{variant_data['focus']}__s{variant_data['seed']}.c"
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
        "duration_seconds": variant_data["duration_seconds"],
        "identical_to_source": variant_data.get("identical_to_source", False),
        "prompt_sha256": variant_data.get("prompt_sha256", ""),
        "code_sha256": variant_data.get("code_sha256", "")
    }

    meta_log = os.path.join(variants_dir, "metadata.jsonl")
    with open(meta_log, "a", encoding="utf-8") as f:
        f.write(json.dumps(meta_entry) + "\n")

    return filepath
