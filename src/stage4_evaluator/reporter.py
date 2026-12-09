"""
reporter.py: Generates the consolidated evaluation dataset (consolidated_evaluation.csv)
and the comprehensive empirical research summary report (FINAL_SUMMARY.md).
"""
import os
import json
import pandas as pd


def _safe_read_csv(path: str) -> pd.DataFrame:
    if os.path.exists(path) and os.path.getsize(path) > 0:
        try:
            return pd.read_csv(path)
        except Exception:
            pass
    return pd.DataFrame()


def compute_matched_benchmark_subset(non_orig: pd.DataFrame) -> dict:
    """
    Detect benchmark coverage mismatches across methods (1a/1b/1c) and LLM models.
    Returns overlapping benchmark subset so 3-benchmark vs 5-benchmark runs can be fairly compared.
    """
    if non_orig is None or non_orig.empty or "source" not in non_orig.columns or "type" not in non_orig.columns:
        return {
            "all_sources": [],
            "matched_sources": [],
            "has_mismatch": False,
            "method_mismatch": False,
            "model_mismatch": False,
            "method_sources": {},
            "llm_model_sources": {},
        }

    all_sources = sorted(non_orig["source"].dropna().astype(str).unique())
    all_set = set(all_sources)

    method_sources = {}
    for mtype, grp in non_orig.groupby("type"):
        method_sources[str(mtype)] = set(grp["source"].dropna().astype(str).unique())

    llm_model_sources = {}
    if "model" in non_orig.columns:
        llm_sub = non_orig[non_orig["type"].isin(["LLM", "BINARY_LLM"])]
        for mdl, grp in llm_sub.groupby("model"):
            m_str = str(mdl)
            if m_str and m_str != "-":
                llm_model_sources[m_str] = set(grp["source"].dropna().astype(str).unique())

    method_common = set.intersection(*method_sources.values()) if method_sources else set(all_set)
    model_common = set.intersection(*llm_model_sources.values()) if len(llm_model_sources) > 1 else set(all_set)
    matched_sources = sorted(method_common & model_common)

    method_mismatch = len(method_sources) > 1 and any(s != all_set for s in method_sources.values())
    model_mismatch = len(llm_model_sources) > 1 and any(s != all_set for s in llm_model_sources.values())
    has_mismatch = bool(all_set) and (method_mismatch or model_mismatch)

    return {
        "all_sources": all_sources,
        "matched_sources": matched_sources,
        "has_mismatch": has_mismatch,
        "method_mismatch": method_mismatch,
        "model_mismatch": model_mismatch,
        "method_sources": method_sources,
        "llm_model_sources": llm_model_sources,
    }


def _df_to_md(df: pd.DataFrame) -> str:
    """Render a DataFrame as a GFM Markdown table without requiring optional tabulate."""
    if df is None or df.empty:
        return ""
    cols = [str(c) for c in df.columns]
    header = "| " + " | ".join(cols) + " |"
    sep = "| " + " | ".join("---" for _ in cols) + " |"
    rows = []
    for _, row in df.iterrows():
        vals = []
        for c in df.columns:
            v = row[c]
            if pd.isna(v):
                vals.append("-")
            elif isinstance(v, float):
                vals.append(f"{v:.4f}".rstrip("0").rstrip(".") if "." in f"{v:.4f}" else str(v))
            else:
                vals.append(str(v).replace("|", "\\|"))
        rows.append("| " + " | ".join(vals) + " |")
    return "\n".join([header, sep] + rows)


def build_consolidated_table(results_dir: str, date_res_dir: str = None) -> pd.DataFrame:
    """Merge metrics, distances, functional tests, syscall traces, and YARA results by binary."""
    df_m = _safe_read_csv(os.path.join(results_dir, "metrics.csv"))
    if df_m.empty:
        return pd.DataFrame()

    df_d = _safe_read_csv(os.path.join(results_dir, "distance_matrix.csv"))
    df_t = _safe_read_csv(os.path.join(results_dir, "test_status.csv"))
    df_s = _safe_read_csv(os.path.join(results_dir, "syscall_traces.csv"))
    df_y = _safe_read_csv(os.path.join(results_dir, "yara_detection.csv"))

    merged = df_m.copy()

    if not df_d.empty:
        d_cols = [
            "binary", "paper_euclid_raw", "paper_m1_dominance_pct", "paper_euclid_norm",
            "fixed_euclid_raw", "fixed_m1_dominance_pct", "fixed_euclid_norm",
            "fixed_euclid_norm_no_m1", "fixed_cosine_dist",
            "div_ratio_vs_baseline_raw", "div_ratio_vs_baseline_fixed"
        ]
        d_cols = [c for c in d_cols if c in df_d.columns]
        merged = merged.merge(df_d[d_cols], on="binary", how="left")

    if not df_t.empty:
        t_cols = [c for c in ["binary", "passed", "total", "status", "weak"] if c in df_t.columns]
        t_ren = df_t[t_cols].rename(columns={"status": "test_status", "passed": "tests_passed", "total": "tests_total", "weak": "test_weak"})
        merged = merged.merge(t_ren, on="binary", how="left")

    if not df_s.empty:
        s_cols = [c for c in [
            "binary", "total_syscalls", "app_syscalls_after_loader", "loader_noise_pct",
            "unique_syscalls", "ngram_3_similarity_to_base", "ngram_3_cosine_app_only"
        ] if c in df_s.columns]
        merged = merged.merge(df_s[s_cols], on="binary", how="left")

    if not df_y.empty:
        y_cols = [c for c in [
            "binary", "detected", "strict_detected", "or_critique_detected",
            "byte_strict_detected", "byte_or_detected",
            "matched_rules_count", "matched_strings_count", "matched_rules", "rule_mode"
        ] if c in df_y.columns]
        y_ren = df_y[y_cols].rename(columns={"detected": "yara_any_detected"})
        merged = merged.merge(y_ren, on="binary", how="left")

    out_dirs = [results_dir] + ([date_res_dir] if date_res_dir and os.path.isdir(date_res_dir) else [])
    for od in out_dirs:
        try:
            merged.to_csv(os.path.join(od, "consolidated_evaluation.csv"), index=False)
        except Exception:
            pass

    return merged


def generate_summary(results_dir: str, output_md_path: str, date_res_dir: str = None):
    """Aggregate all CSV outputs and generate a detailed, data-driven Markdown report."""
    merged = build_consolidated_table(results_dir, date_res_dir=date_res_dir)
    df_c = _safe_read_csv(os.path.join(results_dir, "compile_status.csv"))
    df_trad = _safe_read_csv(os.path.join(results_dir, "traditional_baselines.csv"))
    df_t = _safe_read_csv(os.path.join(results_dir, "test_status.csv"))

    lines = [
        "# NEXT-GEN METAMORPHISM: EMPIRICAL REPLICATION & EVALUATION REPORT",
        "*Analyzing the Potential of LLM-Driven Knowledge-Based Malware Evasion vs. Traditional Baselines*",
        "**Reference Paper:** Coppolino et al., *Knowledge-Based Systems* 344 (2026) 116056\n",
        "---",
        "## 1. Executive Summary & Experimental Scope",
        "- **Ethical & Safety Boundary:** 100% benign toy C benchmarks (`calcolatrice`, `crypto_aes`, `rest_api`, `algorithms`, `simple_add`). Zero live malware payloads.",
        "- **Evaluated Paradigms:** Baseline (`gcc -O2`), Non-LLM Traditional Baselines (`Compiler Optimization Flags`, `MetaMe`), and LLM-Driven Source Variants (if generated).",
    ]

    df_ck = _safe_read_csv(os.path.join(results_dir, "phase2_checklist.csv"))
    binllm_log = os.path.join(results_dir, "binary_llm_patches.jsonl")
    bl_rows = []
    if os.path.exists(binllm_log) and os.path.getsize(binllm_log) > 0:
        with open(binllm_log, "r", encoding="utf-8") as f:
            for line in f:
                if line.strip():
                    bl_rows.append(json.loads(line))

    branch_map = {
        "LLM": "1a · generate (LLM Src)",
        "BINARY_LLM": "1b · bin-llm (ASM Patch)",
        "COMPILER_FLAG": "1c · baselines (Compiler)",
        "METAME": "1c · baselines (MetaMe)",
    }

    if not merged.empty:
        counts_by_type = merged["type"].value_counts().to_dict()
        lines.append(f"- **Total Binaries Measured:** {len(merged)} ({', '.join(f'{k}: {v}' for k, v in counts_by_type.items())})\n")
    else:
        lines.append("- *No binaries measured yet.*\n")

    # Section 1.1: Clear per-branch (1a / 1b / 1c) provenance & scope summary
    lines.append("### 1.1 Branch & Scope Coverage (`1a` / `1b` / `1c`)")
    cov_rows = []
    for mtype, b_label in branch_map.items():
        sub = merged[merged["type"] == mtype] if (not merged.empty and "type" in merged.columns) else pd.DataFrame()
        if not sub.empty:
            models_list = sorted(sub["model"].dropna().astype(str).unique()) if "model" in sub.columns else []
            srcs_list = sorted(sub["source"].dropna().astype(str).unique()) if "source" in sub.columns else []
            profs_list = sorted(p for p in sub["prompt_profile"].dropna().astype(str).unique() if p != "-") if "prompt_profile" in sub.columns else []
            cov_rows.append({
                "Branch": b_label,
                "Method": mtype,
                "Status in Report": f"Included ({len(sub)} RETAIN)",
                "Models / Variants": ", ".join(models_list) if models_list else "-",
                "Benchmarks": ", ".join(srcs_list) if srcs_list else "-",
                "Prompts": ", ".join(profs_list) if profs_list else "-",
            })
        else:
            extra_note = "Not Run"
            mdls_txt, srcs_txt = "-", "-"
            if mtype == "BINARY_LLM" and bl_rows:
                mdls_txt = ", ".join(sorted({str(r.get("model", "-")) for r in bl_rows if r.get("model")}))
                srcs_txt = ", ".join(sorted({str(r.get("source", "-")) for r in bl_rows if r.get("source")}))
                extra_note = f"Ran {len(bl_rows)} tries -> 0 RETAIN (Dropped in Phase 2)"
            elif not df_ck.empty and "method" in df_ck.columns:
                ck_sub = df_ck[df_ck["method"] == ("LLM_SOURCE" if mtype == "LLM" else mtype)]
                if not ck_sub.empty:
                    extra_note = f"Validated {len(ck_sub)} -> 0 RETAIN (All Dropped)"
            cov_rows.append({
                "Branch": b_label,
                "Method": mtype,
                "Status in Report": extra_note,
                "Models / Variants": mdls_txt,
                "Benchmarks": srcs_txt,
                "Prompts": "-",
            })
    lines.append(_df_to_md(pd.DataFrame(cov_rows)))
    lines.append("")

    # Section 2: Compilation & Functional Equivalence
    lines.append("## 2. Compilation & Functional Equivalence Verification")
    if not df_c.empty:
        ok_c = int((df_c["status"] == "ok").sum())
        lines.append(f"- **GCC -O2 Compilation (Sources + LLM Variants):** {ok_c}/{len(df_c)} ({round(100 * ok_c / len(df_c), 1)}%)")
    if not df_trad.empty:
        ok_tr = int((df_trad["status"] == "ok").sum())
        lines.append(f"- **Traditional Baselines Built:** {ok_tr}/{len(df_trad)} ({round(100 * ok_tr / len(df_trad), 1)}%)")
    if not df_t.empty:
        pass_t = int((df_t["status"] == "pass").sum())
        fail_t = len(df_t) - pass_t
        weak_t = int((df_t["weak"] == 1).sum()) if "weak" in df_t.columns else 0
        lines.append(f"- **Functional Equivalence Pass Rate:** {pass_t}/{len(df_t)} ({round(100 * pass_t / len(df_t), 1)}%) | Excluded by Phase 2 Gate: {fail_t} | Weak-fallback tests: {weak_t}")
        fail_rows = df_t[df_t["status"] != "pass"]
        if not fail_rows.empty:
            lines.append("\n### Phase 2 Filtered-Out Binaries (Failed Functional Tests):")
            lines.append(_df_to_md(fail_rows[["binary", "source", "passed", "total", "status"]]))
    else:
        lines.append("- *Functional test status pending run.*")

    if not df_ck.empty:
        lines.append("\n### Phase 2 Per-Sample Verification Checklist:")
        lines.append(_df_to_md(df_ck))

    if bl_rows:
        lines.append("\n### Exploratory Binary-Level LLM Patch Audit (Paper Section 5.3):")
        bl_df = pd.DataFrame(bl_rows)
        show_cols = [c for c in ["binary", "source", "model", "functions_scanned", "patches_proposed", "patches_applied", "rejected_size", "rejected_asm_or_unsafe", "rolled_back_semantic_fail", "success"] if c in bl_df.columns]
        lines.append(_df_to_md(bl_df[show_cols]))
    lines.append("")

    # Section 3: Method-Level Statistical Comparison
    lines.append("## 3. Aggregate Metrics by Transformation Method (Mean ± Std)")
    if not merged.empty:
        non_orig = merged[merged["type"] != "ORIGINAL"].copy()
        if not non_orig.empty:
            def _agg_group_metrics(grp: pd.DataFrame) -> dict:
                pass_rate = "-"
                if "test_status" in grp.columns and grp["test_status"].notna().any():
                    valid_t = grp["test_status"].dropna()
                    pass_rate = f"{round(100 * (valid_t == 'pass').mean(), 1)}%"
                hash_evade = f"{round(100 * grp['hash_changed_vs_base'].mean(), 1)}%" if "hash_changed_vs_base" in grp.columns else "-"
                strict_ev = f"{round(100 * (grp['strict_detected'] == False).mean(), 1)}%" if "strict_detected" in grp.columns and grp["strict_detected"].notna().any() else "-"
                or_ev = f"{round(100 * (grp['or_critique_detected'] == False).mean(), 1)}%" if "or_critique_detected" in grp.columns and grp["or_critique_detected"].notna().any() else "-"
                byte_s_ev = f"{round(100 * (grp['byte_strict_detected'] == False).mean(), 1)}%" if "byte_strict_detected" in grp.columns and grp["byte_strict_detected"].notna().any() else "-"
                byte_o_ev = f"{round(100 * (grp['byte_or_detected'] == False).mean(), 1)}%" if "byte_or_detected" in grp.columns and grp["byte_or_detected"].notna().any() else "-"
                div_r = "-"
                if "div_ratio_vs_baseline_raw" in grp.columns:
                    pos_r = grp["div_ratio_vs_baseline_raw"].dropna()
                    pos_r = pos_r[pos_r > 0]
                    if not pos_r.empty:
                        div_r = f"{pos_r.mean():.2f}x"
                div_f = "-"
                if "div_ratio_vs_baseline_fixed" in grp.columns:
                    pos_f = grp["div_ratio_vs_baseline_fixed"].dropna()
                    pos_f = pos_f[pos_f > 0]
                    if not pos_f.empty:
                        div_f = f"{pos_f.mean():.2f}x"
                return {
                    "Count": len(grp),
                    "Func Pass": pass_rate,
                    "Paper Raw Euclid (Mean±Std)": f"{grp['paper_euclid_raw'].mean():.2f} ± {grp['paper_euclid_raw'].std(ddof=0):.2f}" if "paper_euclid_raw" in grp.columns and grp["paper_euclid_raw"].notna().any() else "-",
                    "m1 Dom%": f"{grp['paper_m1_dominance_pct'].mean():.1f}%" if "paper_m1_dominance_pct" in grp.columns and grp["paper_m1_dominance_pct"].notna().any() else "-",
                    "Fixed Norm Euclid": f"{grp['fixed_euclid_norm'].mean():.3f} ± {grp['fixed_euclid_norm'].std(ddof=0):.3f}" if "fixed_euclid_norm" in grp.columns and grp["fixed_euclid_norm"].notna().any() else "-",
                    "No-m1 Norm Euclid": f"{grp['fixed_euclid_norm_no_m1'].mean():.3f} ± {grp['fixed_euclid_norm_no_m1'].std(ddof=0):.3f}" if "fixed_euclid_norm_no_m1" in grp.columns and grp["fixed_euclid_norm_no_m1"].notna().any() else "-",
                    "DivRatio (Raw/Fix)": f"{div_r} / {div_f}",
                    "Syscall Cos (Raw/App)": (
                        f"{grp['ngram_3_similarity_to_base'].mean():.3f} / {grp['ngram_3_cosine_app_only'].mean():.3f}"
                        if "ngram_3_similarity_to_base" in grp.columns and grp["ngram_3_similarity_to_base"].notna().any() else "-"
                    ),
                    "SHA256 Evade": hash_evade,
                    "YARA Str Strict Evade": strict_ev,
                    "YARA Str OR Evade": or_ev,
                    "YARA Byte Strict Evade": byte_s_ev,
                    "YARA Byte OR Evade": byte_o_ev,
                }

            agg_rows = []
            for mtype, grp in non_orig.groupby("type"):
                b_short = branch_map.get(str(mtype), str(mtype)).split("·")[0].strip()
                mdls = sorted(grp["model"].dropna().astype(str).unique()) if "model" in grp.columns else []
                srcs = sorted(grp["source"].dropna().astype(str).unique()) if "source" in grp.columns else []
                agg_rows.append({
                    "Branch": b_short,
                    "Method": mtype,
                    "Models / Scope": f"{', '.join(mdls)} ({len(srcs)} src)" if mdls else f"{len(srcs)} src",
                    **_agg_group_metrics(grp),
                })
            lines.append(_df_to_md(pd.DataFrame(agg_rows)))

            # Section 3.1: Controlled Disaggregation (Method x Model x Prompt Profile)
            lines.append("")
            lines.append("### 3.1 Controlled Disaggregation (Method × Model × Prompt Profile)")
            disagg_df = non_orig.copy()
            if "model" not in disagg_df.columns:
                disagg_df["model"] = "-"
            else:
                disagg_df["model"] = disagg_df["model"].fillna("-").astype(str)
            if "prompt_profile" not in disagg_df.columns:
                disagg_df["prompt_profile"] = "-"
            else:
                disagg_df["prompt_profile"] = disagg_df["prompt_profile"].fillna("-").astype(str)
            disagg_rows = []
            for (mtype, mdl, pprof), grp in disagg_df.groupby(["type", "model", "prompt_profile"], dropna=False):
                disagg_rows.append({
                    "Method": mtype,
                    "Model": mdl,
                    "Prompt": pprof,
                    **_agg_group_metrics(grp),
                })
            lines.append(_df_to_md(pd.DataFrame(disagg_rows)))

            # Section 3.2: Per-Benchmark Sensitivity (Source x Method)
            if "source" in non_orig.columns:
                lines.append("")
                lines.append("### 3.2 Per-Benchmark Sensitivity (Source × Method)")
                src_rows = []
                for (src_name, mtype), grp in non_orig.groupby(["source", "type"], dropna=False):
                    src_rows.append({
                        "Source": src_name,
                        "Method": mtype,
                        **_agg_group_metrics(grp),
                    })
                lines.append(_df_to_md(pd.DataFrame(src_rows)))

            # Section 3.3: Focus Strategy Sensitivity (Method x Focus)
            if "focus" in non_orig.columns:
                foc_df = non_orig.copy()
                foc_df["focus"] = foc_df["focus"].fillna("-").astype(str)
                lines.append("")
                lines.append("### 3.3 Transformation Strategy Breakdown (Method × Focus)")
                foc_rows = []
                for (mtype, foc_id), grp in foc_df.groupby(["type", "focus"], dropna=False):
                    foc_rows.append({
                        "Method": mtype,
                        "Focus": f"f{foc_id}" if str(foc_id).isdigit() else str(foc_id),
                        **_agg_group_metrics(grp),
                    })
                lines.append(_df_to_md(pd.DataFrame(foc_rows)))
            # Section 3.4: Fair Matched-Benchmark Subset (when methods or models cover unequal benchmark sets)
            cov_info = compute_matched_benchmark_subset(non_orig)
            if cov_info["has_mismatch"]:
                lines.append("")
                lines.append("### 3.4 Matched-Benchmark Fair Comparison (Overlapping Benchmarks Only)")
                cov_notes = [f"{k}: {len(v)} ({', '.join(sorted(v))})" for k, v in cov_info["method_sources"].items()]
                if len(cov_info["llm_model_sources"]) > 1:
                    cov_notes += [f"Model {k}: {len(v)} ({', '.join(sorted(v))})" for k, v in cov_info["llm_model_sources"].items()]
                lines.append(f"- **Coverage Mismatch Detected:** {'; '.join(cov_notes)}")
                if cov_info["matched_sources"]:
                    lines.append(f"- **Overlapping Subset ({len(cov_info['matched_sources'])} benchmarks):** `{', '.join(cov_info['matched_sources'])}`\n")
                    sub_matched = non_orig[non_orig["source"].isin(cov_info["matched_sources"])].copy()
                    matched_rows = []
                    for (mtype, mdl), grp in sub_matched.groupby(["type", "model"], dropna=False):
                        b_short = branch_map.get(str(mtype), str(mtype)).split("·")[0].strip()
                        matched_rows.append({
                            "Branch": b_short,
                            "Method": mtype,
                            "Model": mdl,
                            **_agg_group_metrics(grp),
                        })
                    lines.append(_df_to_md(pd.DataFrame(matched_rows)))
                else:
                    lines.append("- *No overlapping benchmark shared across all compared methods/models.*")

        else:
            lines.append("- *Only ORIGINAL baselines exist so far; run traditional baselines or LLM generation to compare.*")
    lines.append("")

    # Section 4: Per-Benchmark Detailed Breakdown
    lines.append("## 4. Per-Benchmark Detailed Metrics & Divergence")
    if not merged.empty:
        detail_cols = [
            "binary", "type", "model", "prompt_profile", "focus", "test_status",
            "fixed_m1", "paper_m1", "r2_m1_magnification", "delta_fixed_m1_pct",
            "fixed_m6", "fixed_m7",
            "paper_euclid_raw", "paper_m1_dominance_pct",
            "fixed_euclid_norm", "fixed_euclid_norm_no_m1", "fixed_cosine_dist",
            "div_ratio_vs_baseline_raw", "div_ratio_vs_baseline_fixed",
            "total_syscalls", "loader_noise_pct", "ngram_3_similarity_to_base", "ngram_3_cosine_app_only",
            "hash_changed_vs_base", "strict_detected", "or_critique_detected",
            "byte_strict_detected", "byte_or_detected"
        ]
        avail_cols = [c for c in detail_cols if c in merged.columns]
        for src, grp in merged.groupby("source"):
            lines.append(f"\n### Benchmark: `{src}`")
            lines.append(_df_to_md(grp[avail_cols]))

            # Embed pairwise matrix if generated
            pw_csv = os.path.join(results_dir, f"pairwise_matrix_{src}.csv")
            if os.path.exists(pw_csv):
                df_pw = _safe_read_csv(pw_csv)
                if not df_pw.empty and len(df_pw) <= 12:
                    lines.append(f"\n#### Pairwise Fixed-Normalized Distance Matrix (`{src}`):")
                    lines.append(_df_to_md(df_pw))
    lines.append("")

    # Section 5: Automated Empirical Critique Findings
    lines.append("## 5. Empirical Critique & Verification of Paper Claims")
    if not merged.empty:
        non_orig = merged[merged["type"] != "ORIGINAL"]
        if "r2_m1_magnification" in merged.columns:
            avg_mag = merged["r2_m1_magnification"].mean()
            max_mag = merged["r2_m1_magnification"].max()
            lines.append(
                f"1. **Radare2 `pdj` Window Bug Quantified:** Author's unbounded `pdj` disassembly inflated instruction counts ($m_1$) by **{avg_mag:.2f}x on average** (up to **{max_mag:.2f}x**) compared to bounded function disassembly (`pdfj`)."
            )
        if not non_orig.empty and "paper_m1_dominance_pct" in non_orig.columns:
            avg_dom = non_orig["paper_m1_dominance_pct"].mean()
            lines.append(
                f"2. **Code Size ($m_1$) Dominance in Raw Euclidean Distance:** Across evaluated variants/baselines, $m_1$ alone accounted for **{avg_dom:.1f}%** of the squared raw Euclidean distance."
            )
        comp_rows = non_orig[non_orig["type"] == "COMPILER_FLAG"]
        llm_rows = non_orig[non_orig["type"] == "LLM"]
        if not comp_rows.empty and "paper_euclid_raw" in comp_rows.columns:
            top_comp = comp_rows.loc[comp_rows["paper_euclid_raw"].idxmax()]
            lines.append(
                f"3. **Non-LLM Compiler Flag Baseline:** Changing only GCC flags (`{top_comp['binary']}`) with **zero source-code edits** achieved `paper_euclid_raw = {top_comp['paper_euclid_raw']:.2f}` and `fixed_euclid_norm = {top_comp['fixed_euclid_norm']:.3f}` (No-m1: `{top_comp['fixed_euclid_norm_no_m1']:.3f}`)."
            )
            if not llm_rows.empty:
                lines.append(
                    f"   - Compare against LLM variants mean: `paper_euclid_raw = {llm_rows['paper_euclid_raw'].mean():.2f}`, `fixed_euclid_norm_no_m1 = {llm_rows['fixed_euclid_norm_no_m1'].mean():.3f}`."
                )
        if "loader_noise_pct" in merged.columns and merged["loader_noise_pct"].notna().any():
            avg_loader = merged["loader_noise_pct"].mean()
            lines.append(
                f"4. **Dynamic Syscall Loader Noise:** On average **{avg_loader:.1f}%** of traced syscalls come from dynamic linker (`ld.so`/libc) initialization rather than benchmark logic, explaining why raw syscall cosine similarity remains artificially high for toy programs."
            )
        if "strict_detected" in non_orig.columns and "hash_changed_vs_base" in non_orig.columns:
            byte_msg = ""
            if "byte_strict_detected" in non_orig.columns and non_orig["byte_strict_detected"].notna().any():
                b_s = round(100 * non_orig["byte_strict_detected"].mean(), 1)
                b_o = round(100 * non_orig["byte_or_detected"].mean(), 1) if "byte_or_detected" in non_orig.columns else 0.0
                byte_msg = f" Meanwhile, dynamic `.text` opcode/byte YARA rules detected **{b_s}%** (Byte-Strict) and **{b_o}%** (Byte-OR), directly measuring machine-code structural evasion."
            lines.append(
                f"5. **Signature vs. Hash Evasion:** While **{round(100 * non_orig['hash_changed_vs_base'].mean(), 1)}%** of non-original binaries changed SHA-256 hash (trivially evading hash-based checks), dynamic per-ORIGINAL YARA string/import signatures still detected **{round(100 * non_orig['strict_detected'].mean(), 1)}%** (Strict) and **{round(100 * non_orig['or_critique_detected'].mean(), 1)}%** (OR-rule).{byte_msg}"
            )
        lines.append(
            "6. **Threats to Validity (Source vs. Binary Confounding Factors):** Aggregate `LLM` vs. `BINARY_LLM` averages can be confounded by model family/size, prompt strategy (`codegenome` vs. `cot_strict`), per-program complexity, and binary in-place byte-size limits (`new_size <= old_size`). Always compare levels within matched cells in **Section 3.1 (`Method × Model × Prompt Profile`)**, **Section 3.2 (`Source × Method`)**, and **Section 3.3 (`Method × Focus`)**."
        )
    else:
        lines.append("- *Run Stage 3 and Stage 4 to populate empirical findings.*")

    lines.extend([
        "",
        "## 6. Generated Artifacts",
        "- `consolidated_evaluation.csv`: Master merged dataset (all static, dynamic, distance, test, and YARA columns).",
        "- `metrics.csv`, `distance_matrix.csv`, `pairwise_matrix_<source>.csv`, `syscall_traces.csv`, `yara_detection.csv`.",
        "- `radar_<source>.png` & `divergence_comparison.png` (visualizations).",
        "",
        "## 7. Metrics & Methodology Glossary (Chú thích chỉ số & Cách đọc theo Paper)",
    ])
    try:
        from src.paper_guide import get_report_legend_sections
        for sec_title, items, _ in get_report_legend_sections():
            lines.append(f"\n### {sec_title}")
            for term, desc in items:
                lines.append(f"- **{term}:** {desc}")
    except Exception:
        pass

    content = "\n".join(lines)
    with open(output_md_path, "w", encoding="utf-8") as f:
        f.write(content)
    if date_res_dir and os.path.isdir(date_res_dir):
        try:
            with open(os.path.join(date_res_dir, os.path.basename(output_md_path)), "w", encoding="utf-8") as f:
                f.write(content)
        except Exception:
            pass

    print(f"[Reporter] Detailed research summary generated -> {output_md_path}")
    return merged
