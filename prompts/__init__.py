"""
prompts module: Loads the standalone prompt definitions.
"""
import os
import json

PROMPTS_DIR = os.path.dirname(os.path.abspath(__file__))

with open(os.path.join(PROMPTS_DIR, "template.txt"), "r", encoding="utf-8") as f:
    PROMPT_TEMPLATE = f.read().strip()

FOCUS_STRATEGIES = {}
for i in (1, 2, 3):
    with open(os.path.join(PROMPTS_DIR, f"focus_{i}.txt"), "r", encoding="utf-8") as f:
        FOCUS_STRATEGIES[str(i)] = f.read().strip()

__all__ = ["PROMPT_TEMPLATE", "FOCUS_STRATEGIES", "PROMPTS_DIR"]
