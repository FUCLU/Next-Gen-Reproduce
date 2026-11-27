"""
distance.py: Computes Euclidean (Raw & Normalized), Cosine distances,
and the critical 'No-m1' distance to isolate code size bias from structural change.
"""
import os
import csv
import numpy as np


def compute_distances(metrics_csv_path: str, out_csv_path: str) -> list:
    """Read metrics.csv and calculate all distance variations from each source's ORIGINAL."""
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

    # Separate paper and fixed vectors
    p_vecs = np.array([[float(r[f"paper_m{i+1}"]) for i in range(8)] for r in rows], dtype=float)
    f_vecs = np.array([[float(r[f"fixed_m{i+1}"]) for i in range(8)] for r in rows], dtype=float)

    # Min-Max Normalization
    def min_max_norm(mat):
        lo = mat.min(axis=0)
        hi = mat.max(axis=0)
        rng = np.where(hi - lo == 0, 1.0, hi - lo)
        return (mat - lo) / rng

    p_norm = min_max_norm(p_vecs)
    f_norm = min_max_norm(f_vecs)

    # Find baseline indices
    base_indices = {}
    for idx, r in enumerate(rows):
        if "__ORIGINAL" in r["binary"]:
            base_indices[r["source"]] = idx

    results = []
    for idx, r in enumerate(rows):
        src = r["source"]
        b_idx = base_indices.get(src)

        if b_idx is not None:
            # 1. Raw Euclidean (Paper logic)
            d_p_raw = float(np.linalg.norm(p_vecs[idx] - p_vecs[b_idx]))
            # 2. Normalized Euclidean (Paper logic)
            d_p_norm = float(np.linalg.norm(p_norm[idx] - p_norm[b_idx]))
            # 3. Normalized Euclidean (Fixed logic)
            d_f_norm = float(np.linalg.norm(f_norm[idx] - f_norm[b_idx]))
            # 4. Normalized Euclidean WITHOUT m1 (excluding code size)
            d_f_no_m1 = float(np.linalg.norm(f_norm[idx, 1:] - f_norm[b_idx, 1:]))
            # 5. Cosine distance (Fixed logic)
            dot = np.dot(f_norm[idx], f_norm[b_idx])
            n1 = np.linalg.norm(f_norm[idx])
            n2 = np.linalg.norm(f_norm[b_idx])
            d_cosine = float(1.0 - (dot / (n1 * n2))) if (n1 > 0 and n2 > 0) else 0.0
        else:
            d_p_raw = d_p_norm = d_f_norm = d_f_no_m1 = d_cosine = 0.0

        out_row = {
            "binary": r["binary"],
            "source": r["source"],
            "model": r.get("model", ""),
            "focus": r.get("focus", ""),
            "seed": r.get("seed", ""),
            "paper_euclid_raw": round(d_p_raw, 4),
            "paper_euclid_norm": round(d_p_norm, 4),
            "fixed_euclid_norm": round(d_f_norm, 4),
            "fixed_euclid_norm_no_m1": round(d_f_no_m1, 4),
            "fixed_cosine_dist": round(d_cosine, 4)
        }
        results.append(out_row)

    fieldnames = [
        "binary", "source", "model", "focus", "seed",
        "paper_euclid_raw", "paper_euclid_norm",
        "fixed_euclid_norm", "fixed_euclid_norm_no_m1", "fixed_cosine_dist"
    ]
    with open(out_csv_path, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        if results:
            writer.writerows(results)

    print(f"[Distance] Computed divergence matrices for {len(results)} binaries -> {out_csv_path}")
    return results
