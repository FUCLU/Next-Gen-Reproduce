"""
visualizer.py: Generates publication-grade charts for Stage 4 evaluation:
  1. radar_<source>.png: 8-axis Radar Chart comparing ORIGINAL, Traditional Baselines, and LLM Variants
  2. divergence_comparison.png: Side-by-side comparison of Paper Raw Euclidean vs Fixed Norm vs No-m1 Norm
  3. r2_magnification_check.png: Paper pdj instruction count vs Fixed pdfj instruction count
"""
import os
import numpy as np
import pandas as pd


METRIC_LABELS = [
    "Code Size\n(m1)",
    "Control Flow\n(m2%)",
    "Data Move\n(m3%)",
    "Arithmetic\n(m4%)",
    "Memory Ops\n(m5%)",
    "Functions\n(m6)",
    "Cyclomatic\n(m7)",
    "Imports\n(m8)",
]


def generate_charts(results_dir: str, date_res_dir: str = None) -> list:
    """Generate Radar and Divergence comparison PNG charts from metrics.csv & distance_matrix.csv."""
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except Exception as e:
        print(f"[Visualizer] matplotlib unavailable ({e}). Skipping charts.")
        return []

    metrics_csv = os.path.join(results_dir, "metrics.csv")
    dist_csv = os.path.join(results_dir, "distance_matrix.csv")
    if not os.path.exists(metrics_csv):
        return []

    df_m = pd.read_csv(metrics_csv)
    if df_m.empty:
        return []

    saved_paths = []
    out_dirs = [results_dir] + ([date_res_dir] if date_res_dir and os.path.isdir(date_res_dir) else [])

    # 1. Per-source 8-axis Radar Charts (matching Fig. 2 of Coppolino et al., 2026)
    fixed_cols = [f"fixed_m{i+1}" for i in range(8)]
    angles = np.linspace(0, 2 * np.pi, 8, endpoint=False).tolist()
    angles += angles[:1]

    for src, grp in df_m.groupby("source"):
        if len(grp) < 2:
            continue
        vals = grp[fixed_cols].values.astype(float)
        col_max = np.where(vals.max(axis=0) == 0, 1.0, vals.max(axis=0))
        norm_vals = vals / col_max

        fig, ax = plt.subplots(figsize=(8, 7), subplot_kw=dict(polar=True))
        cmap = plt.get_cmap("tab10")
        for idx, (_, row) in enumerate(grp.iterrows()):
            v = norm_vals[idx].tolist()
            v += v[:1]
            label = str(row["binary"]).replace(f"{src}__", "")
            lw = 2.4 if row.get("type") == "ORIGINAL" else 1.6
            ls = "--" if row.get("type") == "COMPILER_FLAG" else "-"
            color = "#111111" if row.get("type") == "ORIGINAL" else cmap(idx % 10)
            ax.plot(angles, v, linewidth=lw, linestyle=ls, label=label, color=color)
            ax.fill(angles, v, alpha=0.06, color=color)

        ax.set_xticks(angles[:-1])
        ax.set_xticklabels(METRIC_LABELS, fontsize=9)
        ax.set_ylim(0, 1.08)
        ax.set_title(f"Static Structural Radar (Fixed m1..m8) - {src}", pad=20, fontsize=12, fontweight="bold")
        ax.legend(loc="upper right", bbox_to_anchor=(1.35, 1.12), fontsize=8)
        plt.tight_layout()

        for od in out_dirs:
            p = os.path.join(od, f"radar_{src}.png")
            fig.savefig(p, dpi=150, bbox_inches="tight")
            if od == results_dir:
                saved_paths.append(p)
        plt.close(fig)

    # 2. Divergence Bias Chart (Fixed Norm vs No-m1 Norm & Paper m1 Magnification)
    if os.path.exists(dist_csv):
        df_d = pd.read_csv(dist_csv)
        df_var = df_d[df_d["type"] != "ORIGINAL"]
        if not df_var.empty:
            plot_df = df_var.head(24)
            labels = [b.replace("__", "\n") for b in plot_df["binary"]]
            x = np.arange(len(labels))
            w = 0.36

            fig, ax = plt.subplots(figsize=(max(10, len(labels) * 0.65), 5.5))
            ax.bar(x - w / 2, plot_df["fixed_euclid_norm"], width=w, label="Fixed Euclid Norm (m1..m8)", color="#2b6cb0")
            ax.bar(x + w / 2, plot_df["fixed_euclid_norm_no_m1"], width=w, label="Fixed Euclid Norm WITHOUT m1 (m2..m8)", color="#dd6b20")
            ax.set_xticks(x)
            ax.set_xticklabels(labels, rotation=40, ha="right", fontsize=7.5)
            ax.set_ylabel("Normalized Euclidean Distance")
            ax.set_title("Structural Divergence: Full Vector vs. Size-Excluded (No-m1)", fontsize=12, fontweight="bold")
            ax.grid(axis="y", linestyle="--", alpha=0.4)
            ax.legend()
            plt.tight_layout()

            for od in out_dirs:
                p = os.path.join(od, "divergence_comparison.png")
                fig.savefig(p, dpi=150, bbox_inches="tight")
                if od == results_dir:
                    saved_paths.append(p)
            plt.close(fig)

    print(f"[Visualizer] Generated {len(saved_paths)} charts -> {results_dir}/")
    return saved_paths
