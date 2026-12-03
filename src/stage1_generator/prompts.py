"""
Bridge to top-level prompts directory.
"""
from prompts import (
    PROMPT_TEMPLATE,
    PROMPT_TEMPLATES,
    SYSTEM_PROMPTS,
    FOCUS_STRATEGIES,
    FOCUS_STRATEGIES_STRICT,
    BENCHMARK_CONTRACTS,
    SOURCE_VARIANT_SCHEMA,
    BINARY_PATCH_SCHEMA,
    get_io_contract_text,
    build_prompt_bundle,
    validate_c_variant_sanity,
)

__all__ = [
    "PROMPT_TEMPLATE",
    "PROMPT_TEMPLATES",
    "SYSTEM_PROMPTS",
    "FOCUS_STRATEGIES",
    "FOCUS_STRATEGIES_STRICT",
    "BENCHMARK_CONTRACTS",
    "SOURCE_VARIANT_SCHEMA",
    "BINARY_PATCH_SCHEMA",
    "get_io_contract_text",
    "build_prompt_bundle",
    "validate_c_variant_sanity",
]
