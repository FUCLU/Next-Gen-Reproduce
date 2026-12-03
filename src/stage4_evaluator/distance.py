"""
distance.py: Computes Euclidean (Raw & Per-Source Min-Max Normalized), Cosine distances,
the critical 'No-m1' structural distance, m1 dominance %, and per-benchmark pairwise matrices.
"""
import os
import csv
import numpy as np


def _min_max_norm(mat: np.ndarray) -> np.ndarray:
    lo = mat.min(axis=0)
    hi = mat.max(axis=0)
    rng = np.where(hi - lo == 0, 1.0, hi - lo)
    return (mat - lo) / rng


def compute_distances(metrics_csv_path: str, out_csv_path: str, date_res_dir: str = None) -> list:
    """Read metrics.csv, compute per-source normalized distances & pairwise matrices."""
    if not os.path.exists(metrics_csv_path):
        print(f"[Distance] File not found: {metrics_csv_path}")
        return []

    rows = []
    with open(metrics_csv_path, "r", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for r in reader:
            rows.append(r)

    if not rows:
        return []

    # Group row indices by source benchmark so Min-Max normalization is fair per program
    groups = {}
    for idx, r in enumerate(rows):
        groups.setdefault(r["source"], []).append(idx)

    results_by_idx = {}
    out_dir = os.path.dirname(os.path.abspath(out_csv_path))

    for src, indices in groups.items():
        sub_rows = [rows[i] for i in indices]
        p_vecs = np.array([[float(r[f"paper_m{k+1}"]) for k in range(8)] for r in sub_rows], dtype=float)
        f_vecs = np.array([[float(r[f"fixed_m{k+1}"]) for k in range(8)] for r in sub_rows], dtype=float)

        p_norm = _min_max_norm(p_vecs)
        f_norm = _min_max_norm(f_vecs)

        b_local = None
        for li, r in enumerate(sub_rows):
            if "__ORIGINAL" in r["binary"]:
                b_local = li
                break

        # Find reference baseline distance (MetaMe if present, else gcc-O1) for diversification ratio
        metame_indices = [li for li, r in enumerate(sub_rows) if r.get("type") == "METAME"]
        o1_indices = [li for li, r in enumerate(sub_rows) if r.get("model") == "gcc-O1"]
        ref_indices = metame_indices or o1_indices

        ref_raw_d = None
        ref_fixed_d = None
        if b_local is not None and ref_indices:
            ref_raw_d = float(np.mean([np.linalg.norm(p_vecs[ri] - p_vecs[b_local]) for ri in ref_indices]))
            ref_fixed_d = float(np.mean([np.linalg.norm(f_norm[ri] - f_norm[b_local]) for ri in ref_indices]))

        for li, orig_idx in enumerate(indices):
            r = rows[orig_idx]
            if b_local is not None:
                diff_p = p_vecs[li] - p_vecs[b_local]
                d_p_raw = float(np.linalg.norm(diff_p))
                m1_dom_p = round(100.0 * (diff_p[0] ** 2) / (d_p_raw ** 2), 2) if d_p_raw > 0 else 0.0
                d_p_norm = float(np.linalg.norm(p_norm[li] - p_norm[b_local]))

                diff_f = f_vecs[li] - f_vecs[b_local]
                d_f_raw = float(np.linalg.norm(diff_f))
                m1_dom_f = round(100.0 * (diff_f[0] ** 2) / (d_f_raw ** 2), 2) if d_f_raw > 0 else 0.0
                d_f_norm = float(np.linalg.norm(f_norm[li] - f_norm[b_local]))
                d_f_no_m1 = float(np.linalg.norm(f_norm[li, 1:] - f_norm[b_local, 1:]))

                dot = np.dot(f_norm[li], f_norm[b_local])
                n1 = np.linalg.norm(f_norm[li])
                n2 = np.linalg.norm(f_norm[b_local])
                d_cosine = float(1.0 - (dot / (n1 * n2))) if (n1 > 0 and n2 > 0) else 0.0

                ratio_raw = round(d_p_raw / ref_raw_d, 3) if (ref_raw_d and ref_raw_d > 0) else 0.0
                ratio_fixed = round(d_f_norm / ref_fixed_d, 3) if (ref_fixed_d and ref_fixed_d > 0) else 0.0
            else:
                d_p_raw = d_p_norm = d_f_raw = d_f_norm = d_f_no_m1 = d_cosine = 0.0
                m1_dom_p = m1_dom_f = ratio_raw = ratio_fixed = 0.0

            results_by_idx[orig_idx] = {
                "binary": r["binary"],
                "source": r["source"],
                "type": r.get("type", ""),
                "model": r.get("model", ""),
                "focus": r.get("focus", ""),
                "seed": r.get("seed", ""),
                "paper_euclid_raw": round(d_p_raw, 4),
                "paper_m1_dominance_pct": m1_dom_p,
                "paper_euclid_norm": round(d_p_norm, 4),
                "fixed_euclid_raw": round(d_f_raw, 4),
                "fixed_m1_dominance_pct": m1_dom_f,
                "fixed_euclid_norm": round(d_f_norm, 4),
                "fixed_euclid_norm_no_m1": round(d_f_no_m1, 4),
                "fixed_cosine_dist": round(d_cosine, 4),
                "div_ratio_vs_baseline_raw": ratio_raw,
                "div_ratio_vs_baseline_fixed": ratio_fixed,
            }

        # Export pairwise normalized Euclidean distance matrix (like Tables 3-5 in paper)
        labels = [r["binary"].replace(f"{src}__", "") for r in sub_rows]
        n = len(sub_rows)
        pw_dirs = [out_dir] + ([date_res_dir] if date_res_dir and os.path.isdir(date_res_dir) else [])
        for td in pw_dirs:
            pw_path = os.path.join(td, f"pairwise_matrix_{src}.csv")
            try:
                with open(pw_path, "w", newline="", encoding="utf-8") as f:
                    w = csv.writer(f)
                    w.writerow(["variant"] + labels)
                    for i in range(n):
                        row_vals = [round(float(np.linalg.norm(f_norm[i] - f_norm[j])), 4) for j in range(n)]
                        w.writerow([labels[i]] + row_vals)
            except Exception:
                pass

    results = [results_by_idx[i] for i in range(len(rows))]
    fieldnames = list(results[0].keys())
    target_files = [out_csv_path]
    if date_res_dir and os.path.isdir(date_res_dir):
        target_files.append(os.path.join(date_res_dir, os.path.basename(out_csv_path)))

    for tf in target_files:
        try:
            with open(tf, "w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=fieldnames)
                writer.writeheader()
                writer.writerows(results)
        except Exception:
            pass

    print(f"[Distance] Computed per-source divergence & pairwise matrices for {len(results)} binaries -> {out_csv_path}")
    return results
