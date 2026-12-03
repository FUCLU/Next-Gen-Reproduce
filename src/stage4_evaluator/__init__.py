"""
4_evaluator: Distance matrices, YARA signature detection, visualizations, and report generation.
"""
from .distance import compute_distances
from .yara_eval import evaluate_yara
from .visualizer import generate_charts
from .reporter import generate_summary

__all__ = ["compute_distances", "evaluate_yara", "generate_charts", "generate_summary"]
