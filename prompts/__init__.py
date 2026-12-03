"""
prompts module: Unified loader for prompt profiles, focuses, benchmark I/O contracts, and output schemas.
Directory layout:
  prompts/
    profiles/{codegenome.txt, cot_strict.txt, cot_strict_system.txt}
    focuses/{codegenome.json, cot_strict.json}
    contracts/benchmarks.json
    schemas/{source_variant.schema.json, binary_patch.schema.json}
"""
import os
import re
import json

PROMPTS_DIR = os.path.dirname(os.path.abspath(__file__))


def _read_text(rel_path: str, default: str = "") -> str:
    p = os.path.join(PROMPTS_DIR, rel_path)
    if os.path.exists(p):
        with open(p, "r", encoding="utf-8") as f:
            return f.read().strip()
    return default


def _read_json(rel_path: str, default=None):
    p = os.path.join(PROMPTS_DIR, rel_path)
    if os.path.exists(p):
        try:
            with open(p, "r", encoding="utf-8") as f:
                return json.load(f)
        except Exception:
            pass
    return {} if default is None else default


PROMPT_TEMPLATE = _read_text(os.path.join("profiles", "codegenome.txt"))
PROMPT_TEMPLATES = {
    "codegenome": PROMPT_TEMPLATE,
    "cot_strict": _read_text(os.path.join("profiles", "cot_strict.txt"), PROMPT_TEMPLATE),
}
SYSTEM_PROMPTS = {
    "codegenome": "",
    "cot_strict": _read_text(os.path.join("profiles", "cot_strict_system.txt")),
}

FOCUS_STRATEGIES = _read_json(os.path.join("focuses", "codegenome.json"), {})
FOCUS_STRATEGIES_STRICT = _read_json(os.path.join("focuses", "cot_strict.json"), {})
BENCHMARK_CONTRACTS = _read_json(os.path.join("contracts", "benchmarks.json"), {})
SOURCE_VARIANT_SCHEMA = _read_json(os.path.join("schemas", "source_variant.schema.json"), {})
BINARY_PATCH_SCHEMA = _read_json(os.path.join("schemas", "binary_patch.schema.json"), {})

OUTPUT_SCHEMA_EXAMPLE = json.dumps(
    {
        "preserved_headers": ["<stdio.h>"],
        "preserved_invariants": ["exact stdout/stderr format", "exit codes", "main signature"],
        "transformations_applied": ["for->while", "renamed local variables"],
    },
    indent=2,
)


def get_io_contract_text(source_name: str) -> tuple:
    """Return (formatted_contract_text, contract_dict) for a benchmark stem."""
    stem = source_name[:-2] if source_name.endswith(".c") else source_name
    c = BENCHMARK_CONTRACTS.get(stem) or BENCHMARK_CONTRACTS.get("_default", {})
    text = (
        f"- Compile command: `gcc {' '.join(c.get('compile_flags', ['-O2', '-std=c99']))}`\n"
        f"- Expected Inputs: {c.get('inputs', 'Same CLI/stdin as original')}\n"
        f"- Expected Outputs & Exit Codes: {c.get('outputs_and_exit_codes', 'Exact same outputs and exit codes')}\n"
        f"- Mandatory Invariants: {c.get('invariants', 'Preserve main(), headers, macros')}"
    )
    return text, c


def build_prompt_bundle(
    source_code: str,
    focus_id: str,
    source_name: str = "_default",
    prompt_profile: str = "codegenome",
) -> tuple:
    """Build (system_prompt, user_prompt) for the requested profile and benchmark."""
    fid = str(focus_id)
    if prompt_profile == "cot_strict":
        focus_desc = FOCUS_STRATEGIES_STRICT.get(fid) or FOCUS_STRATEGIES.get(fid, FOCUS_STRATEGIES.get("1", ""))
        contract_text, _ = get_io_contract_text(source_name)
        schema_id = SOURCE_VARIANT_SCHEMA.get("$id", "nextgen.source_variant.v1")
        tmpl = PROMPT_TEMPLATES.get("cot_strict", PROMPT_TEMPLATE)
        user_prompt = tmpl.format(
            focus=focus_desc,
            code=source_code,
            source_name=source_name,
            io_contract=contract_text,
            schema_id=schema_id,
            output_schema_example=OUTPUT_SCHEMA_EXAMPLE,
        )
        return SYSTEM_PROMPTS.get("cot_strict", ""), user_prompt

    focus_desc = FOCUS_STRATEGIES.get(fid, FOCUS_STRATEGIES.get("1", ""))
    user_prompt = PROMPT_TEMPLATES.get("codegenome", PROMPT_TEMPLATE).format(focus=focus_desc, code=source_code)
    return "", user_prompt


def validate_c_variant_sanity(code: str, source_name: str = "_default") -> tuple:
    """
    Lightweight pre-save sanity validation against benchmark contract & completeness rules.
    Returns (is_ok, warnings_list).
    """
    warnings = []
    stripped = (code or "").strip()
    if len(stripped) < 30:
        warnings.append("code_too_short")
        return False, warnings

    placeholder_patterns = (
        r"//\s*\.\.\.\s*rest",
        r"/\*\s*\.\.\.\s*(?:rest|omitted)",
        r"\bTODO:\s*implement\b",
    )
    for pat in placeholder_patterns:
        if re.search(pat, stripped, re.IGNORECASE):
            warnings.append("truncation_placeholder")

    _, contract = get_io_contract_text(source_name)
    for tok in contract.get("required_tokens", []):
        if tok not in stripped:
            warnings.append(f"missing_required:{tok}")

    critical = [w for w in warnings if w in ("code_too_short", "truncation_placeholder") or w == "missing_required:main"]
    return (len(critical) == 0), warnings


__all__ = [
    "PROMPT_TEMPLATE",
    "PROMPT_TEMPLATES",
    "SYSTEM_PROMPTS",
    "FOCUS_STRATEGIES",
    "FOCUS_STRATEGIES_STRICT",
    "BENCHMARK_CONTRACTS",
    "SOURCE_VARIANT_SCHEMA",
    "BINARY_PATCH_SCHEMA",
    "PROMPTS_DIR",
    "get_io_contract_text",
    "build_prompt_bundle",
    "validate_c_variant_sanity",
]
