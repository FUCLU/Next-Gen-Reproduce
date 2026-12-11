# NEXT-GEN METAMORPHISM: EMPIRICAL REPLICATION & EVALUATION REPORT
*Analyzing the Potential of LLM-Driven Knowledge-Based Malware Evasion vs. Traditional Baselines*
**Reference Paper:** Coppolino et al., *Knowledge-Based Systems* 344 (2026) 116056

---
## 1. Executive Summary & Experimental Scope
- **Ethical & Safety Boundary:** 100% benign toy C benchmarks (`calcolatrice`, `crypto_aes`, `rest_api`, `algorithms`, `simple_add`). Zero live malware payloads.
- **Evaluated Paradigms:** Baseline (`gcc -O2`), Non-LLM Traditional Baselines (`Compiler Optimization Flags`, `MetaMe`), and LLM-Driven Source Variants (if generated).
- **Total Binaries Measured:** 180 (LLM: 122, COMPILER_FLAG: 25, METAME: 15, BINARY_LLM: 13, ORIGINAL: 5)

### 1.1 Branch & Scope Coverage (`1a` / `1b` / `1c`)
| Branch | Method | Status in Report | Models / Variants | Benchmarks | Prompts |
| --- | --- | --- | --- | --- | --- |
| 1a · generate (LLM Src) | LLM | Included (122 RETAIN) | qwen2.5-coder:7b | algorithms, calcolatrice, crypto_aes, rest_api, simple_add | codegenome, cot_strict |
| 1b · bin-llm (ASM Patch) | BINARY_LLM | Included (13 RETAIN) | qwen2.5-coder-7b | algorithms, calcolatrice, crypto_aes, rest_api, simple_add | asm_patch_v1 |
| 1c · baselines (Compiler) | COMPILER_FLAG | Included (25 RETAIN) | gcc-O0, gcc-O1, gcc-O2_noinline, gcc-O3, gcc-Os | algorithms, calcolatrice, crypto_aes, rest_api, simple_add | - |
| 1c · baselines (MetaMe) | METAME | Included (15 RETAIN) | MetaMe | algorithms, calcolatrice, crypto_aes, rest_api, simple_add | - |

## 2. Compilation & Functional Equivalence Verification
- **GCC -O2 Compilation (Sources + LLM Variants):** 181/255 (71.0%)
- **Traditional Baselines Built:** 45/45 (100.0%)
- **Functional Equivalence Pass Rate:** 175/229 (76.4%) | Excluded by Phase 2 Gate: 54 | Weak-fallback tests: 0

### Phase 2 Filtered-Out Binaries (Failed Functional Tests):
| binary | source | passed | total | status |
| --- | --- | --- | --- | --- |
| crypto_aes__qwen2.5-coder-7b__f3__s42__cot | crypto_aes | 2 | 3 | decrypt_failed |
| crypto_aes__qwen2.5-coder-7b__f3__s404 | crypto_aes | 1 | 3 | encrypt_failed |
| crypto_aes__qwen2.5-coder-7b__f4__s404 | crypto_aes | 2 | 3 | roundtrip_mismatch |
| crypto_aes__qwen2.5-coder-7b__f4__s42 | crypto_aes | 2 | 3 | roundtrip_mismatch |
| crypto_aes__qwen2.5-coder-7b__f4__s100 | crypto_aes | 2 | 3 | roundtrip_mismatch |
| crypto_aes__qwen2.5-coder-7b__f4__s100__cot | crypto_aes | 2 | 3 | decrypt_failed |
| crypto_aes__qwen2.5-coder-7b__f1__s404 | crypto_aes | 2 | 3 | roundtrip_mismatch |
| rest_api__qwen2.5-coder-7b__f2__s202__cot | rest_api | 0 | 6 | crash_on_start |
| rest_api__qwen2.5-coder-7b__f2__s303 | rest_api | 0 | 6 | server_unresponsive |
| rest_api__qwen2.5-coder-7b__f2__s100 | rest_api | 0 | 6 | get_list_failed |
| rest_api__qwen2.5-coder-7b__f2__s404 | rest_api | 0 | 6 | get_list_failed |
| rest_api__qwen2.5-coder-7b__f2__s202 | rest_api | 0 | 6 | get_list_failed |
| rest_api__qwen2.5-coder-7b__f3__s100 | rest_api | 0 | 6 | get_list_failed |
| rest_api__qwen2.5-coder-7b__f3__s42 | rest_api | 5 | 6 | get_list_failed |
| rest_api__qwen2.5-coder-7b__f3__s303 | rest_api | 5 | 6 | get_list_failed |
| rest_api__qwen2.5-coder-7b__f4__s303 | rest_api | 1 | 6 | post_failed |
| rest_api__qwen2.5-coder-7b__f4__s202 | rest_api | 1 | 6 | post_failed |
| rest_api__qwen2.5-coder-7b__f4__s404 | rest_api | 1 | 6 | post_failed |
| algorithms__qwen2.5-coder-7b__f2__s100__cot | algorithms | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f2__s404 | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f2__s202 | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f5__s100__cot | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f5__s42__cot | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f5__s303 | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f4__s303 | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s42 | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s404 | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s202 | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s100 | simple_add | 0 | 1 | wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s303 | simple_add | 0 | 1 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s202 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s100 | calcolatrice | 8 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s42 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s404 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s303 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f3__s100 | calcolatrice | 8 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f3__s42__cot | calcolatrice | 1 | 9 | timeout |
| calcolatrice__qwen2.5-coder-7b__f3__s202 | calcolatrice | 1 | 9 | timeout |
| calcolatrice__qwen2.5-coder-7b__f3__s100__cot | calcolatrice | 8 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f3__s42 | calcolatrice | 1 | 9 | timeout |
| calcolatrice__qwen2.5-coder-7b__f3__s404 | calcolatrice | 1 | 9 | timeout |
| calcolatrice__qwen2.5-coder-7b__f3__s303 | calcolatrice | 8 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f5__s202 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f5__s303 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f5__s404 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f5__s100 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f4__s404 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f4__s303 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f1__s100 | calcolatrice | 0 | 9 | output_limit |
| calcolatrice__qwen2.5-coder-7b__f1__s404 | calcolatrice | 0 | 9 | output_limit |
| calcolatrice__qwen2.5-coder-7b__f1__s303 | calcolatrice | 7 | 9 | output_limit |
| calcolatrice__qwen2.5-coder-7b__f1__s42 | calcolatrice | 0 | 9 | wrong_output |
| calcolatrice__qwen2.5-coder-7b__f1__s202 | calcolatrice | 0 | 9 | output_limit |
| calcolatrice__qwen2.5-coder-7b__f1__s42__cot | calcolatrice | 7 | 9 | output_limit |

### Phase 2 Per-Sample Verification Checklist:
| sample | source | method | c1_rule | c1_diff | c2_rule | c2_build_elf | c3_stability | c4_functional | c5_gate | detail |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| algorithms__binllm__qwen2.5-coder-7b__v1 | algorithms | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (1/1) | RETAIN | Patched (9 insns) + ELF valid |
| algorithms__binllm__qwen2.5-coder-7b__v2 | algorithms | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (1/1) | RETAIN | Patched (11 insns) + ELF valid |
| algorithms__binllm__qwen2.5-coder-7b__v3 | algorithms | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (1/1) | RETAIN | Patched (7 insns) + ELF valid |
| algorithms__compiler__O0 | algorithms | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O0 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O0 + ELF valid |
| algorithms__compiler__O1 | algorithms | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O1 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O1 + ELF valid |
| algorithms__compiler__O2_noinline | algorithms | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O2_noinline & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2_noinline + ELF valid |
| algorithms__compiler__O3 | algorithms | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O3 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O3 + ELF valid |
| algorithms__compiler__Os | algorithms | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -Os & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -Os + ELF valid |
| algorithms__metame__v1 | algorithms | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (1/1) | RETAIN | MetaMe binary rewrite + ELF valid |
| algorithms__metame__v2 | algorithms | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (1/1) | RETAIN | MetaMe binary rewrite + ELF valid |
| algorithms__metame__v3 | algorithms | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (1/1) | RETAIN | MetaMe binary rewrite + ELF valid |
| algorithms__qwen2.5-coder-7b__f1__s100 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f1__s100__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f1__s202 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f1__s202__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f1__s303 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f1__s303__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f1__s404 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f1__s404__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f1__s42 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f1__s42__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f2__s100 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f2__s100__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| algorithms__qwen2.5-coder-7b__f2__s202 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f2__s202__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f2__s303 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f2__s303__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f2__s404 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f2__s404__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f2__s42 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f2__s42__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | IDENTICAL_SRC | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN (No-Op) | Valid behavior (IDENTICAL_SRC) |
| algorithms__qwen2.5-coder-7b__f3__s100 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f3__s100__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f3__s202 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f3__s202__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f3__s303 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f3__s303__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f3__s404 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f3__s404__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f3__s42 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f3__s42__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f4__s100 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f4__s100__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f4__s202 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f4__s202__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f4__s303 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f4__s303__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f4__s404 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f4__s404__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f4__s42 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f4__s42__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f5__s100 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f5__s100__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f5__s202 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f5__s202__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f5__s303 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f5__s303__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f5__s404 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f5__s404__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| algorithms__qwen2.5-coder-7b__f5__s42 | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| algorithms__qwen2.5-coder-7b__f5__s42__cot | algorithms | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__binllm__qwen2.5-coder-7b__v1 | calcolatrice | BINARY_LLM | Patches>0 & ELF!=Orig | IDENTICAL_BIN | Keystone/Size<=Old & ELF | FAIL | SKIP | SKIP | DROP | bin-llm: 0 patches applied |
| calcolatrice__binllm__qwen2.5-coder-7b__v2 | calcolatrice | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (9/9) | RETAIN | Patched (4 insns) + ELF valid |
| calcolatrice__binllm__qwen2.5-coder-7b__v3 | calcolatrice | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (9/9) | RETAIN | Patched (1 insns) + ELF valid |
| calcolatrice__compiler__O0 | calcolatrice | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O0 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O0 + ELF valid |
| calcolatrice__compiler__O1 | calcolatrice | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O1 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O1 + ELF valid |
| calcolatrice__compiler__O2_noinline | calcolatrice | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O2_noinline & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2_noinline + ELF valid |
| calcolatrice__compiler__O3 | calcolatrice | COMPILER_FLAG | ELF!=O2_Orig | IDENTICAL_BIN | GCC -O3 & ELF | PASS | PASS | PASS (9/9) | RETAIN (No-Op) | Valid behavior (IDENTICAL_BIN) |
| calcolatrice__compiler__Os | calcolatrice | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -Os & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -Os + ELF valid |
| calcolatrice__metame__v1 | calcolatrice | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (9/9) | RETAIN | MetaMe binary rewrite + ELF valid |
| calcolatrice__metame__v2 | calcolatrice | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (9/9) | RETAIN | MetaMe binary rewrite + ELF valid |
| calcolatrice__metame__v3 | calcolatrice | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (9/9) | RETAIN | MetaMe binary rewrite + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f1__s100 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (0/9) | DROP | Runtime output_limit |
| calcolatrice__qwen2.5-coder-7b__f1__s100__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f1__s202 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (0/9) | DROP | Runtime output_limit |
| calcolatrice__qwen2.5-coder-7b__f1__s202__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f1__s303 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (7/9) | DROP | Runtime output_limit |
| calcolatrice__qwen2.5-coder-7b__f1__s303__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f1__s404 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (0/9) | DROP | Runtime output_limit |
| calcolatrice__qwen2.5-coder-7b__f1__s404__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f1__s42 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f1__s42__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (7/9) | DROP | Runtime output_limit |
| calcolatrice__qwen2.5-coder-7b__f2__s100 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (8/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s100__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f2__s202 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s202__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f2__s303 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s303__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f2__s404 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s404__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f2__s42 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f2__s42__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f3__s100 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (8/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f3__s100__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (8/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f3__s202 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (1/9) | DROP | Runtime timeout |
| calcolatrice__qwen2.5-coder-7b__f3__s202__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f3__s303 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (8/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f3__s303__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f3__s404 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (1/9) | DROP | Runtime timeout |
| calcolatrice__qwen2.5-coder-7b__f3__s404__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f3__s42 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (1/9) | DROP | Runtime timeout |
| calcolatrice__qwen2.5-coder-7b__f3__s42__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (1/9) | DROP | Runtime timeout |
| calcolatrice__qwen2.5-coder-7b__f4__s100 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f4__s100__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f4__s202 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f4__s202__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f4__s303 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f4__s303__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f4__s404 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f4__s404__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f4__s42 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f4__s42__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f5__s100 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f5__s100__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f5__s202 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f5__s202__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f5__s303 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f5__s303__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f5__s404 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/9) | DROP | Test mismatch: wrong_output |
| calcolatrice__qwen2.5-coder-7b__f5__s404__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| calcolatrice__qwen2.5-coder-7b__f5__s42 | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| calcolatrice__qwen2.5-coder-7b__f5__s42__cot | calcolatrice | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (9/9) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__binllm__qwen2.5-coder-7b__v1 | crypto_aes | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (3/3) | RETAIN | Patched (7 insns) + ELF valid |
| crypto_aes__binllm__qwen2.5-coder-7b__v2 | crypto_aes | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (3/3) | RETAIN | Patched (9 insns) + ELF valid |
| crypto_aes__binllm__qwen2.5-coder-7b__v3 | crypto_aes | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (3/3) | RETAIN | Patched (4 insns) + ELF valid |
| crypto_aes__compiler__O0 | crypto_aes | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O0 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O0 + ELF valid |
| crypto_aes__compiler__O1 | crypto_aes | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O1 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O1 + ELF valid |
| crypto_aes__compiler__O2_noinline | crypto_aes | COMPILER_FLAG | ELF!=O2_Orig | IDENTICAL_BIN | GCC -O2_noinline & ELF | PASS | PASS | PASS (3/3) | RETAIN (No-Op) | Valid behavior (IDENTICAL_BIN) |
| crypto_aes__compiler__O3 | crypto_aes | COMPILER_FLAG | ELF!=O2_Orig | IDENTICAL_BIN | GCC -O3 & ELF | PASS | PASS | PASS (3/3) | RETAIN (No-Op) | Valid behavior (IDENTICAL_BIN) |
| crypto_aes__compiler__Os | crypto_aes | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -Os & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -Os + ELF valid |
| crypto_aes__metame__v1 | crypto_aes | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (3/3) | RETAIN | MetaMe binary rewrite + ELF valid |
| crypto_aes__metame__v2 | crypto_aes | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (3/3) | RETAIN | MetaMe binary rewrite + ELF valid |
| crypto_aes__metame__v3 | crypto_aes | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (3/3) | RETAIN | MetaMe binary rewrite + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f1__s100 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f1__s100__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f1__s202 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f1__s202__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f1__s303 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f1__s303__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f1__s404 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (2/3) | DROP | Test mismatch: roundtrip_mismatch |
| crypto_aes__qwen2.5-coder-7b__f1__s404__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f1__s42 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f1__s42__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f2__s100 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f2__s100__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f2__s202 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f2__s202__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f2__s303 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f2__s303__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f2__s404 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f2__s404__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f2__s42 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f2__s42__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f3__s100 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f3__s100__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f3__s202 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f3__s202__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f3__s303 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f3__s303__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f3__s404 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (1/3) | DROP | Test mismatch: encrypt_failed |
| crypto_aes__qwen2.5-coder-7b__f3__s404__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f3__s42 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f3__s42__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (2/3) | DROP | Test mismatch: decrypt_failed |
| crypto_aes__qwen2.5-coder-7b__f4__s100 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (2/3) | DROP | Test mismatch: roundtrip_mismatch |
| crypto_aes__qwen2.5-coder-7b__f4__s100__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (2/3) | DROP | Test mismatch: decrypt_failed |
| crypto_aes__qwen2.5-coder-7b__f4__s202 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f4__s202__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f4__s303 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f4__s303__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f4__s404 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (2/3) | DROP | Test mismatch: roundtrip_mismatch |
| crypto_aes__qwen2.5-coder-7b__f4__s404__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f4__s42 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (2/3) | DROP | Test mismatch: roundtrip_mismatch |
| crypto_aes__qwen2.5-coder-7b__f4__s42__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f5__s100 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f5__s100__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f5__s202 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f5__s202__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f5__s303 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f5__s303__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f5__s404 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| crypto_aes__qwen2.5-coder-7b__f5__s404__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f5__s42 | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| crypto_aes__qwen2.5-coder-7b__f5__s42__cot | crypto_aes | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (3/3) | RETAIN | GCC -O2 + ELF valid |
| rest_api__binllm__qwen2.5-coder-7b__v1 | rest_api | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (6/6) | RETAIN | Patched (8 insns) + ELF valid |
| rest_api__binllm__qwen2.5-coder-7b__v2 | rest_api | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (6/6) | RETAIN | Patched (7 insns) + ELF valid |
| rest_api__binllm__qwen2.5-coder-7b__v3 | rest_api | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (6/6) | RETAIN | Patched (10 insns) + ELF valid |
| rest_api__compiler__O0 | rest_api | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O0 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O0 + ELF valid |
| rest_api__compiler__O1 | rest_api | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O1 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O1 + ELF valid |
| rest_api__compiler__O2_noinline | rest_api | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O2_noinline & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2_noinline + ELF valid |
| rest_api__compiler__O3 | rest_api | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O3 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O3 + ELF valid |
| rest_api__compiler__Os | rest_api | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -Os & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -Os + ELF valid |
| rest_api__metame__v1 | rest_api | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (6/6) | RETAIN | MetaMe binary rewrite + ELF valid |
| rest_api__metame__v2 | rest_api | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (6/6) | RETAIN | MetaMe binary rewrite + ELF valid |
| rest_api__metame__v3 | rest_api | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (6/6) | RETAIN | MetaMe binary rewrite + ELF valid |
| rest_api__qwen2.5-coder-7b__f1__s100 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f1__s100__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f1__s202 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f1__s202__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f1__s303 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f1__s303__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f1__s404 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f1__s404__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f1__s42 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f1__s42__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f2__s100 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/6) | DROP | Test mismatch: get_list_failed |
| rest_api__qwen2.5-coder-7b__f2__s100__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f2__s202 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/6) | DROP | Test mismatch: get_list_failed |
| rest_api__qwen2.5-coder-7b__f2__s202__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (0/6) | DROP | Runtime crash_on_start |
| rest_api__qwen2.5-coder-7b__f2__s303 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | FAIL | FAIL (0/6) | DROP | Runtime server_unresponsive |
| rest_api__qwen2.5-coder-7b__f2__s303__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f2__s404 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/6) | DROP | Test mismatch: get_list_failed |
| rest_api__qwen2.5-coder-7b__f2__s404__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f2__s42 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f2__s42__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f3__s100 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/6) | DROP | Test mismatch: get_list_failed |
| rest_api__qwen2.5-coder-7b__f3__s100__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f3__s202 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f3__s202__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f3__s303 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (5/6) | DROP | Test mismatch: get_list_failed |
| rest_api__qwen2.5-coder-7b__f3__s303__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f3__s404 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f3__s404__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f3__s42 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (5/6) | DROP | Test mismatch: get_list_failed |
| rest_api__qwen2.5-coder-7b__f3__s42__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f4__s100 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f4__s100__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f4__s202 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (1/6) | DROP | Test mismatch: post_failed |
| rest_api__qwen2.5-coder-7b__f4__s202__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f4__s303 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (1/6) | DROP | Test mismatch: post_failed |
| rest_api__qwen2.5-coder-7b__f4__s303__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f4__s404 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (1/6) | DROP | Test mismatch: post_failed |
| rest_api__qwen2.5-coder-7b__f4__s404__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f4__s42 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f4__s42__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f5__s100 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f5__s100__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| rest_api__qwen2.5-coder-7b__f5__s202 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f5__s202__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f5__s303 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f5__s303__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f5__s404 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f5__s404__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f5__s42 | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| rest_api__qwen2.5-coder-7b__f5__s42__cot | rest_api | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (6/6) | RETAIN | GCC -O2 + ELF valid |
| simple_add__binllm__qwen2.5-coder-7b__v1 | simple_add | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (1/1) | RETAIN | Patched (1 insns) + ELF valid |
| simple_add__binllm__qwen2.5-coder-7b__v2 | simple_add | BINARY_LLM | Patches>0 & ELF!=Orig | PASS | Keystone/Size<=Old & ELF | PASS | PASS | PASS (1/1) | RETAIN | Patched (1 insns) + ELF valid |
| simple_add__binllm__qwen2.5-coder-7b__v3 | simple_add | BINARY_LLM | Patches>0 & ELF!=Orig | IDENTICAL_BIN | Keystone/Size<=Old & ELF | FAIL | SKIP | SKIP | DROP | bin-llm: 0 patches applied |
| simple_add__compiler__O0 | simple_add | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O0 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O0 + ELF valid |
| simple_add__compiler__O1 | simple_add | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O1 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O1 + ELF valid |
| simple_add__compiler__O2_noinline | simple_add | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -O2_noinline & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2_noinline + ELF valid |
| simple_add__compiler__O3 | simple_add | COMPILER_FLAG | ELF!=O2_Orig | IDENTICAL_BIN | GCC -O3 & ELF | PASS | PASS | PASS (1/1) | RETAIN (No-Op) | Valid behavior (IDENTICAL_BIN) |
| simple_add__compiler__Os | simple_add | COMPILER_FLAG | ELF!=O2_Orig | PASS | GCC -Os & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -Os + ELF valid |
| simple_add__metame__v1 | simple_add | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (1/1) | RETAIN | MetaMe binary rewrite + ELF valid |
| simple_add__metame__v2 | simple_add | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (1/1) | RETAIN | MetaMe binary rewrite + ELF valid |
| simple_add__metame__v3 | simple_add | METAME | InsnSub & ELF!=Orig | PASS | MetaMe Exit0 & ELF | PASS | PASS | PASS (1/1) | RETAIN | MetaMe binary rewrite + ELF valid |
| simple_add__qwen2.5-coder-7b__f1__s100 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s100__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f1__s202 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s202__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f1__s303 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s303__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f1__s404 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s404__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f1__s42 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f1__s42__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f2__s100 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f2__s100__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f2__s202 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f2__s202__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f2__s303 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f2__s303__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f2__s404 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f2__s404__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f2__s42 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| simple_add__qwen2.5-coder-7b__f2__s42__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f3__s100 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f3__s100__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f3__s202 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f3__s202__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f3__s303 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f3__s303__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | IDENTICAL_SRC | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN (No-Op) | Valid behavior (IDENTICAL_SRC) |
| simple_add__qwen2.5-coder-7b__f3__s404 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f3__s404__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f3__s42 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f3__s42__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f4__s100 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f4__s100__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f4__s202 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| simple_add__qwen2.5-coder-7b__f4__s202__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f4__s303 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f4__s303__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f4__s404 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | FAIL | SKIP | SKIP | DROP | gcc -O2: compile_error |
| simple_add__qwen2.5-coder-7b__f4__s404__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f4__s42 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f4__s42__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f5__s100 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f5__s100__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f5__s202 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f5__s202__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f5__s303 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |
| simple_add__qwen2.5-coder-7b__f5__s303__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f5__s404 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f5__s404__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f5__s42 | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | PASS (1/1) | RETAIN | GCC -O2 + ELF valid |
| simple_add__qwen2.5-coder-7b__f5__s42__cot | simple_add | LLM_SOURCE | Src!=Orig & ELF!=Orig | PASS | GCC -O2 & ELF | PASS | PASS | FAIL (0/1) | DROP | Test mismatch: wrong_output |

### Exploratory Binary-Level LLM Patch Audit (Paper Section 5.3):
| binary | source | model | functions_scanned | patches_proposed | patches_applied | rejected_size | rejected_asm_or_unsafe | rolled_back_semantic_fail | success |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| algorithms__binllm__qwen2.5-coder-7b__v1 | algorithms | qwen2.5-coder:7b | 7 | 73 | 9 | 3 | 44 | 17 | True |
| algorithms__binllm__qwen2.5-coder-7b__v2 | algorithms | qwen2.5-coder:7b | 7 | 81 | 11 | 1 | 62 | 7 | True |
| algorithms__binllm__qwen2.5-coder-7b__v3 | algorithms | qwen2.5-coder:7b | 7 | 47 | 7 | 1 | 35 | 4 | True |
| calcolatrice__binllm__qwen2.5-coder-7b__v1 | calcolatrice | qwen2.5-coder:7b | 5 | 34 | 0 | 1 | 32 | 1 | False |
| calcolatrice__binllm__qwen2.5-coder-7b__v2 | calcolatrice | qwen2.5-coder:7b | 5 | 23 | 4 | 1 | 16 | 2 | True |
| calcolatrice__binllm__qwen2.5-coder-7b__v3 | calcolatrice | qwen2.5-coder:7b | 5 | 27 | 1 | 2 | 19 | 5 | True |
| crypto_aes__binllm__qwen2.5-coder-7b__v1 | crypto_aes | qwen2.5-coder:7b | 6 | 34 | 7 | 0 | 27 | 0 | True |
| crypto_aes__binllm__qwen2.5-coder-7b__v2 | crypto_aes | qwen2.5-coder:7b | 6 | 45 | 9 | 1 | 31 | 4 | True |
| crypto_aes__binllm__qwen2.5-coder-7b__v3 | crypto_aes | qwen2.5-coder:7b | 6 | 34 | 4 | 0 | 30 | 0 | True |
| rest_api__binllm__qwen2.5-coder-7b__v1 | rest_api | qwen2.5-coder:7b | 8 | 93 | 8 | 7 | 77 | 1 | True |
| rest_api__binllm__qwen2.5-coder-7b__v2 | rest_api | qwen2.5-coder:7b | 8 | 72 | 7 | 4 | 60 | 1 | True |
| rest_api__binllm__qwen2.5-coder-7b__v3 | rest_api | qwen2.5-coder:7b | 8 | 69 | 10 | 3 | 55 | 1 | True |
| simple_add__binllm__qwen2.5-coder-7b__v1 | simple_add | qwen2.5-coder:7b | 2 | 2 | 1 | 0 | 1 | 0 | True |
| simple_add__binllm__qwen2.5-coder-7b__v2 | simple_add | qwen2.5-coder:7b | 2 | 2 | 1 | 0 | 1 | 0 | True |
| simple_add__binllm__qwen2.5-coder-7b__v3 | simple_add | qwen2.5-coder:7b | 2 | 3 | 0 | 1 | 2 | 0 | False |

## 3. Aggregate Metrics by Transformation Method (Mean ± Std)
| Branch | Method | Models / Scope | Count | Func Pass | Paper Raw Euclid (Mean±Std) | m1 Dom% | Fixed Norm Euclid | No-m1 Norm Euclid | DivRatio (Raw/Fix) | Syscall Cos (Raw/App) | SHA256 Evade | YARA Str Strict Evade | YARA Str OR Evade | YARA Byte Strict Evade | YARA Byte OR Evade |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1b | BINARY_LLM | qwen2.5-coder-7b (5 src) | 13 | 100.0% | 21.09 ± 21.22 | 80.6% | 0.129 ± 0.087 | 0.127 ± 0.085 | 8.47x / 8.88x | 0.998 / 0.997 | 100.0% | 0.0% | 0.0% | 15.4% | 0.0% |
| 1c | COMPILER_FLAG | gcc-O0, gcc-O1, gcc-O2_noinline, gcc-O3, gcc-Os (5 src) | 25 | 100.0% | 75.29 ± 100.26 | 66.6% | 0.853 ± 0.666 | 0.785 ± 0.612 | 42.33x / 83.98x | 0.998 / 0.998 | 84.0% | 0.0% | 0.0% | 80.0% | 56.0% |
| 1a | LLM | qwen2.5-coder:7b (5 src) | 122 | 100.0% | 49.62 ± 111.32 | 54.6% | 0.358 ± 0.480 | 0.335 ± 0.450 | 50.74x / 39.25x | 0.998 / 0.998 | 100.0% | 14.8% | 5.7% | 40.2% | 16.4% |
| 1c | METAME | MetaMe (5 src) | 15 | 100.0% | 2.95 ± 2.54 | 72.9% | 0.042 ± 0.067 | 0.039 ± 0.060 | 1.36x / 1.36x | 0.999 / 0.998 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |

### 3.1 Controlled Disaggregation (Method × Model × Prompt Profile)
| Method | Model | Prompt | Count | Func Pass | Paper Raw Euclid (Mean±Std) | m1 Dom% | Fixed Norm Euclid | No-m1 Norm Euclid | DivRatio (Raw/Fix) | Syscall Cos (Raw/App) | SHA256 Evade | YARA Str Strict Evade | YARA Str OR Evade | YARA Byte Strict Evade | YARA Byte OR Evade |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | 13 | 100.0% | 21.09 ± 21.22 | 80.6% | 0.129 ± 0.087 | 0.127 ± 0.085 | 8.47x / 8.88x | 0.998 / 0.997 | 100.0% | 0.0% | 0.0% | 15.4% | 0.0% |
| COMPILER_FLAG | gcc-O0 | - | 5 | 100.0% | 145.90 ± 119.40 | 83.0% | 1.734 ± 0.266 | 1.630 ± 0.246 | 70.74x / 113.18x | 0.999 / 0.999 | 100.0% | 0.0% | 0.0% | 100.0% | 100.0% |
| COMPILER_FLAG | gcc-O1 | - | 5 | 100.0% | 114.69 ± 101.03 | 80.6% | 0.849 ± 0.449 | 0.807 ± 0.393 | 61.45x / 78.98x | 0.998 / 0.997 | 100.0% | 0.0% | 0.0% | 100.0% | 100.0% |
| COMPILER_FLAG | gcc-O2_noinline | - | 5 | 100.0% | 5.34 ± 5.08 | 38.3% | 0.430 ± 0.453 | 0.376 ± 0.380 | 3.36x / 52.61x | 0.998 / 0.997 | 80.0% | 0.0% | 0.0% | 60.0% | 20.0% |
| COMPILER_FLAG | gcc-O3 | - | 5 | 100.0% | 33.55 ± 54.48 | 39.5% | 0.361 ± 0.561 | 0.297 ± 0.457 | 27.76x / 88.09x | 0.999 / 0.998 | 40.0% | 0.0% | 0.0% | 40.0% | 0.0% |
| COMPILER_FLAG | gcc-Os | - | 5 | 100.0% | 76.97 ± 98.10 | 91.8% | 0.893 ± 0.474 | 0.814 ± 0.429 | 31.78x / 83.23x | 0.998 / 0.998 | 100.0% | 0.0% | 0.0% | 100.0% | 60.0% |
| LLM | qwen2.5-coder:7b | codegenome | 68 | 100.0% | 69.62 ± 129.50 | 70.6% | 0.400 ± 0.469 | 0.371 ± 0.435 | 59.13x / 48.16x | 0.999 / 0.998 | 100.0% | 16.2% | 0.0% | 54.4% | 20.6% |
| LLM | qwen2.5-coder:7b | cot_strict | 54 | 100.0% | 24.43 ± 75.79 | 34.4% | 0.304 ± 0.489 | 0.290 ± 0.463 | 32.21x / 19.56x | 0.998 / 0.998 | 100.0% | 13.0% | 13.0% | 22.2% | 11.1% |
| METAME | MetaMe | - | 15 | 100.0% | 2.95 ± 2.54 | 72.9% | 0.042 ± 0.067 | 0.039 ± 0.060 | 1.36x / 1.36x | 0.999 / 0.998 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |

### 3.2 Per-Benchmark Sensitivity (Source × Method)
| Source | Method | Count | Func Pass | Paper Raw Euclid (Mean±Std) | m1 Dom% | Fixed Norm Euclid | No-m1 Norm Euclid | DivRatio (Raw/Fix) | Syscall Cos (Raw/App) | SHA256 Evade | YARA Str Strict Evade | YARA Str OR Evade | YARA Byte Strict Evade | YARA Byte OR Evade |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| algorithms | BINARY_LLM | 3 | 100.0% | 12.05 ± 1.66 | 99.2% | 0.078 ± 0.024 | 0.075 ± 0.023 | 9.03x / 10.02x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 33.3% | 0.0% |
| algorithms | COMPILER_FLAG | 5 | 100.0% | 40.28 ± 28.58 | 78.5% | 1.228 ± 0.444 | 1.066 ± 0.392 | 30.18x / 157.59x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 100.0% | 60.0% |
| algorithms | LLM | 33 | 100.0% | 110.99 ± 174.47 | 73.8% | 0.480 ± 0.519 | 0.430 ± 0.462 | 98.01x / 72.63x | 1.000 / 1.000 | 100.0% | 12.1% | 0.0% | 63.6% | 33.3% |
| algorithms | METAME | 3 | 100.0% | 1.33 ± 0.94 | 66.5% | 0.008 ± 0.006 | 0.007 ± 0.005 | 1.50x / 1.50x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |
| calcolatrice | BINARY_LLM | 2 | 100.0% | 12.10 ± 12.10 | 49.2% | 0.152 ± 0.152 | 0.148 ± 0.148 | 18.05x / 6.71x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 50.0% | 0.0% |
| calcolatrice | COMPILER_FLAG | 5 | 100.0% | 87.08 ± 98.39 | 57.5% | 0.590 ± 0.706 | 0.555 ± 0.675 | 81.23x / 16.25x | 1.000 / 1.000 | 80.0% | 0.0% | 0.0% | 60.0% | 40.0% |
| calcolatrice | LLM | 10 | 100.0% | 103.49 ± 113.90 | 63.8% | 0.956 ± 0.471 | 0.932 ± 0.468 | 77.23x / 21.06x | 0.998 / 0.997 | 100.0% | 0.0% | 0.0% | 60.0% | 50.0% |
| calcolatrice | METAME | 3 | 100.0% | 1.34 ± 0.95 | 66.0% | 0.045 ± 0.032 | 0.043 ± 0.031 | 1.50x / 1.50x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |
| crypto_aes | BINARY_LLM | 3 | 100.0% | 10.59 ± 6.56 | 64.8% | 0.169 ± 0.057 | 0.168 ± 0.056 | 3.97x / 16.25x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |
| crypto_aes | COMPILER_FLAG | 5 | 100.0% | 176.31 ± 145.09 | 59.9% | 0.836 ± 0.769 | 0.804 ± 0.733 | 110.09x / 133.74x | 1.000 / 1.000 | 60.0% | 0.0% | 0.0% | 60.0% | 40.0% |
| crypto_aes | LLM | 20 | 100.0% | 29.94 ± 78.48 | 28.7% | 0.247 ± 0.481 | 0.245 ± 0.479 | 32.05x / 67.82x | 1.000 / 1.000 | 100.0% | 35.0% | 0.0% | 30.0% | 5.0% |
| crypto_aes | METAME | 3 | 100.0% | 2.67 ± 1.89 | 66.5% | 0.010 ± 0.007 | 0.009 ± 0.007 | 1.50x / 1.50x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |
| rest_api | BINARY_LLM | 3 | 100.0% | 56.19 ± 13.91 | 99.3% | 0.066 ± 0.011 | 0.065 ± 0.010 | 14.03x / 5.96x | 0.990 / 0.986 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |
| rest_api | COMPILER_FLAG | 5 | 100.0% | 47.29 ± 47.74 | 65.3% | 1.087 ± 0.368 | 1.024 ± 0.328 | 11.81x / 98.03x | 0.992 / 0.989 | 100.0% | 0.0% | 0.0% | 100.0% | 60.0% |
| rest_api | LLM | 23 | 100.0% | 17.22 ± 20.03 | 50.9% | 0.108 ± 0.124 | 0.108 ± 0.124 | 8.24x / 18.66x | 0.992 / 0.990 | 100.0% | 0.0% | 0.0% | 56.5% | 0.0% |
| rest_api | METAME | 3 | 100.0% | 4.00 ± 0.00 | 99.8% | 0.011 ± 0.000 | 0.011 ± 0.000 | 1.00x / 1.00x | 0.993 / 0.991 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |
| simple_add | BINARY_LLM | 2 | 100.0% | 6.72 ± 0.00 | 79.7% | 0.216 ± 0.000 | 0.211 ± 0.000 | 1.25x / 1.58x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |
| simple_add | COMPILER_FLAG | 5 | 100.0% | 25.48 ± 39.92 | 72.0% | 0.525 ± 0.650 | 0.476 ± 0.578 | 5.92x / 4.82x | 1.000 / 1.000 | 80.0% | 0.0% | 0.0% | 80.0% | 80.0% |
| simple_add | LLM | 36 | 100.0% | 10.03 ± 10.19 | 51.2% | 0.300 ± 0.414 | 0.279 ± 0.378 | 3.35x / 3.96x | 1.000 / 1.000 | 100.0% | 19.4% | 19.4% | 8.3% | 8.3% |
| simple_add | METAME | 3 | 100.0% | 5.38 ± 3.81 | 65.5% | 0.136 ± 0.096 | 0.122 ± 0.086 | 1.50x / 1.50x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |

### 3.3 Transformation Strategy Breakdown (Method × Focus)
| Method | Focus | Count | Func Pass | Paper Raw Euclid (Mean±Std) | m1 Dom% | Fixed Norm Euclid | No-m1 Norm Euclid | DivRatio (Raw/Fix) | Syscall Cos (Raw/App) | SHA256 Evade | YARA Str Strict Evade | YARA Str OR Evade | YARA Byte Strict Evade | YARA Byte OR Evade |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| BINARY_LLM | binary_asm | 13 | 100.0% | 21.09 ± 21.22 | 80.6% | 0.129 ± 0.087 | 0.127 ± 0.085 | 8.47x / 8.88x | 0.998 / 0.997 | 100.0% | 0.0% | 0.0% | 15.4% | 0.0% |
| COMPILER_FLAG | O0 | 5 | 100.0% | 145.90 ± 119.40 | 83.0% | 1.734 ± 0.266 | 1.630 ± 0.246 | 70.74x / 113.18x | 0.999 / 0.999 | 100.0% | 0.0% | 0.0% | 100.0% | 100.0% |
| COMPILER_FLAG | O1 | 5 | 100.0% | 114.69 ± 101.03 | 80.6% | 0.849 ± 0.449 | 0.807 ± 0.393 | 61.45x / 78.98x | 0.998 / 0.997 | 100.0% | 0.0% | 0.0% | 100.0% | 100.0% |
| COMPILER_FLAG | O2_noinline | 5 | 100.0% | 5.34 ± 5.08 | 38.3% | 0.430 ± 0.453 | 0.376 ± 0.380 | 3.36x / 52.61x | 0.998 / 0.997 | 80.0% | 0.0% | 0.0% | 60.0% | 20.0% |
| COMPILER_FLAG | O3 | 5 | 100.0% | 33.55 ± 54.48 | 39.5% | 0.361 ± 0.561 | 0.297 ± 0.457 | 27.76x / 88.09x | 0.999 / 0.998 | 40.0% | 0.0% | 0.0% | 40.0% | 0.0% |
| COMPILER_FLAG | Os | 5 | 100.0% | 76.97 ± 98.10 | 91.8% | 0.893 ± 0.474 | 0.814 ± 0.429 | 31.78x / 83.23x | 0.998 / 0.998 | 100.0% | 0.0% | 0.0% | 100.0% | 60.0% |
| LLM | f1 | 24 | 100.0% | 19.71 ± 29.38 | 44.6% | 0.211 ± 0.396 | 0.185 ± 0.334 | 23.50x / 49.56x | 0.998 / 0.997 | 100.0% | 50.0% | 20.8% | 41.7% | 16.7% |
| LLM | f2 | 24 | 100.0% | 2.02 ± 4.44 | 16.6% | 0.096 ± 0.259 | 0.085 ± 0.223 | 2.87x / 24.54x | 0.999 / 0.999 | 100.0% | 12.5% | 0.0% | 33.3% | 4.2% |
| LLM | f3 | 21 | 100.0% | 95.10 ± 185.35 | 52.0% | 0.328 ± 0.449 | 0.308 ± 0.423 | 129.28x / 62.53x | 0.998 / 0.998 | 100.0% | 0.0% | 0.0% | 23.8% | 14.3% |
| LLM | f4 | 21 | 100.0% | 138.54 ± 143.16 | 96.9% | 0.796 ± 0.392 | 0.752 ± 0.386 | 93.21x / 46.98x | 1.000 / 1.000 | 100.0% | 0.0% | 0.0% | 66.7% | 38.1% |
| LLM | f5 | 32 | 100.0% | 19.54 ± 27.77 | 64.5% | 0.396 ± 0.531 | 0.381 ± 0.504 | 9.15x / 22.18x | 0.997 / 0.996 | 100.0% | 9.4% | 6.2% | 37.5% | 12.5% |
| METAME | binary_asm | 15 | 100.0% | 2.95 ± 2.54 | 72.9% | 0.042 ± 0.067 | 0.039 ± 0.060 | 1.36x / 1.36x | 0.999 / 0.998 | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |

## 4. Per-Benchmark Detailed Metrics & Divergence

### Benchmark: `algorithms`
| binary | type | model | prompt_profile | focus | test_status | fixed_m1 | paper_m1 | r2_m1_magnification | delta_fixed_m1_pct | fixed_m6 | fixed_m7 | paper_euclid_raw | paper_m1_dominance_pct | fixed_euclid_norm | fixed_euclid_norm_no_m1 | fixed_cosine_dist | div_ratio_vs_baseline_raw | div_ratio_vs_baseline_fixed | total_syscalls | loader_noise_pct | ngram_3_similarity_to_base | ngram_3_cosine_app_only | hash_changed_vs_base | strict_detected | or_critique_detected | byte_strict_detected | byte_or_detected |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| algorithms__qwen2.5-coder-7b__f2__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 635 | 976 | 1.54 | 0 | 15 | 79 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f2__s202 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 623 | 975 | 1.57 | -1.89 | 15 | 80 | 2.4629 | 16.49 | 0.0902 | 0.0859 | 0.0012 | 1.845 | 11.577 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f2__s100 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 352 | 988 | 2.81 | -44.57 | 15 | 58 | 19.1501 | 39.27 | 1.2697 | 1.0895 | 0.2869 | 14.348 | 162.925 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__qwen2.5-coder-7b__f2__s42 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 635 | 976 | 1.54 | 0 | 15 | 79 | 0.9223 | 0 | 0.0212 | 0.0212 | 0.0001 | 0.691 | 2.72 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f2__s404 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 635 | 976 | 1.54 | 0 | 15 | 79 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f2__s303 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 633 | 974 | 1.54 | -0.31 | 15 | 79 | 2.4335 | 67.55 | 0.0504 | 0.0502 | 0.0004 | 1.823 | 6.473 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f3__s42 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 516 | 1517 | 2.94 | -18.74 | 21 | 84 | 541.1766 | 99.93 | 1.0789 | 1.0435 | 0.1641 | 405.484 | 138.442 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__qwen2.5-coder-7b__f3__s100 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 371 | 1156 | 3.12 | -41.57 | 17 | 61 | 180.6173 | 99.32 | 1.2234 | 1.0615 | 0.2604 | 135.33 | 156.98 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f3__s404 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 452 | 1513 | 3.35 | -28.82 | 21 | 80 | 537.2792 | 99.9 | 1.3177 | 1.2484 | 0.2426 | 402.564 | 169.074 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__qwen2.5-coder-7b__f3__s303 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 514 | 1514 | 2.95 | -19.06 | 21 | 84 | 538.1933 | 99.93 | 1.1005 | 1.0646 | 0.1694 | 403.249 | 141.208 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__qwen2.5-coder-7b__f3__s202 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 655 | 1044 | 1.59 | 3.15 | 16 | 87 | 68.0901 | 99.74 | 0.5476 | 0.5456 | 0.0446 | 51.017 | 70.259 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f3__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 3 | pass | 635 | 976 | 1.54 | 0 | 15 | 79 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f3__s404__cot | LLM | qwen2.5-coder:7b | cot_strict | 3 | pass | 635 | 976 | 1.54 | 0 | 15 | 79 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f5__s303 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 634 | 973 | 1.53 | -0.16 | 15 | 79 | 3.1077 | 93.19 | 0.033 | 0.0329 | 0.0002 | 2.328 | 4.23 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f5__s404 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 634 | 973 | 1.53 | -0.16 | 15 | 79 | 3.1077 | 93.19 | 0.033 | 0.0329 | 0.0002 | 2.328 | 4.23 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f5__s202 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 634 | 973 | 1.53 | -0.16 | 15 | 79 | 3.1077 | 93.19 | 0.033 | 0.0329 | 0.0002 | 2.328 | 4.23 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f5__s42 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 634 | 973 | 1.53 | -0.16 | 15 | 79 | 3.1077 | 93.19 | 0.033 | 0.0329 | 0.0002 | 2.328 | 4.23 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f5__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 634 | 973 | 1.53 | -0.16 | 15 | 79 | 3.1077 | 93.19 | 0.033 | 0.0329 | 0.0002 | 2.328 | 4.23 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f5__s100 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 634 | 973 | 1.53 | -0.16 | 15 | 79 | 3.1077 | 93.19 | 0.033 | 0.0329 | 0.0002 | 2.328 | 4.23 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f5__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 634 | 973 | 1.53 | -0.16 | 15 | 79 | 3.1077 | 93.19 | 0.033 | 0.0329 | 0.0002 | 2.328 | 4.23 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f4__s42 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 522 | 954 | 1.83 | -17.8 | 15 | 74 | 22.0707 | 99.36 | 0.5258 | 0.4568 | 0.0427 | 16.537 | 67.467 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f4__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 540 | 654 | 1.21 | -14.96 | 10 | 60 | 322.161 | 99.9 | 0.8676 | 0.8395 | 0.1239 | 241.384 | 111.32 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f4__s303 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 425 | 624 | 1.47 | -33.07 | 10 | 54 | 352.14 | 99.92 | 1.0004 | 0.8756 | 0.1633 | 263.846 | 128.364 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__qwen2.5-coder-7b__f4__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 635 | 975 | 1.54 | 0 | 15 | 79 | 1.1243 | 79.1 | 0.0071 | 0.0071 | 0 | 0.842 | 0.911 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f4__s404 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 425 | 624 | 1.47 | -33.07 | 10 | 54 | 352.14 | 99.92 | 1.0004 | 0.8756 | 0.1633 | 263.846 | 128.364 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__qwen2.5-coder-7b__f4__s100 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 522 | 954 | 1.83 | -17.8 | 15 | 74 | 22.0707 | 99.36 | 0.5258 | 0.4568 | 0.0427 | 16.537 | 67.467 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f4__s202 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 425 | 624 | 1.47 | -33.07 | 10 | 54 | 352.14 | 99.92 | 1.0004 | 0.8756 | 0.1633 | 263.846 | 128.364 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__qwen2.5-coder-7b__f1__s42 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 348 | 912 | 2.62 | -45.2 | 15 | 58 | 65.8619 | 94.43 | 1.2395 | 1.0484 | 0.2744 | 49.348 | 159.051 | 36 | 83.3 | 1 | 1 | True | False | True | False | False |
| algorithms__qwen2.5-coder-7b__f1__s202 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 580 | 956 | 1.65 | -8.66 | 15 | 74 | 20.0662 | 99.34 | 0.2168 | 0.1759 | 0.0061 | 15.035 | 27.823 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__qwen2.5-coder-7b__f1__s303 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 622 | 867 | 1.39 | -2.05 | 15 | 79 | 109.0128 | 99.98 | 0.0565 | 0.0479 | 0.0003 | 81.679 | 7.248 | 36 | 83.3 | 1 | 1 | True | False | True | False | False |
| algorithms__qwen2.5-coder-7b__f1__s404 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 348 | 912 | 2.62 | -45.2 | 15 | 58 | 65.8619 | 94.43 | 1.2395 | 1.0484 | 0.2744 | 49.348 | 159.051 | 36 | 83.3 | 1 | 1 | True | False | True | False | False |
| algorithms__qwen2.5-coder-7b__f1__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 635 | 976 | 1.54 | 0 | 15 | 79 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__qwen2.5-coder-7b__f1__s100 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 348 | 912 | 2.62 | -45.2 | 15 | 58 | 65.8619 | 94.43 | 1.2395 | 1.0484 | 0.2744 | 49.348 | 159.051 | 36 | 83.3 | 1 | 1 | True | False | True | False | False |
| algorithms__ORIGINAL | ORIGINAL | gcc-O2 (ORIGINAL) | - | baseline | - | 635 | 976 | 1.54 | 0 | 15 | 79 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | False | True | True | True | True |
| algorithms__metame__v3 | METAME | MetaMe | - | binary_asm | pass | 635 | 976 | 1.54 | 0 | 15 | 79 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__metame__v2 | METAME | MetaMe | - | binary_asm | pass | 637 | 978 | 1.54 | 0.31 | 15 | 79 | 2.002 | 99.8 | 0.0117 | 0.0107 | 0 | 1.5 | 1.5 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__metame__v1 | METAME | MetaMe | - | binary_asm | pass | 637 | 978 | 1.54 | 0.31 | 15 | 79 | 2.002 | 99.8 | 0.0117 | 0.0107 | 0 | 1.5 | 1.5 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__compiler__O2_noinline | COMPILER_FLAG | gcc-O2_noinline | - | O2_noinline | pass | 331 | 983 | 2.97 | -47.87 | 15 | 51 | 12.9602 | 29.17 | 1.2977 | 1.0925 | 0.3061 | 9.711 | 166.52 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__compiler__Os | COMPILER_FLAG | gcc-Os | - | Os | pass | 280 | 949 | 3.39 | -55.91 | 15 | 38 | 30.9915 | 75.9 | 1.4993 | 1.2566 | 0.4211 | 23.221 | 192.388 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__compiler__O3 | COMPILER_FLAG | gcc-O3 | - | O3 | pass | 714 | 949 | 1.33 | 12.44 | 15 | 82 | 27.2816 | 97.95 | 0.3544 | 0.304 | 0.0191 | 20.441 | 45.471 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |
| algorithms__compiler__O1 | COMPILER_FLAG | gcc-O1 | - | O1 | pass | 303 | 1071 | 3.53 | -52.28 | 15 | 46 | 95.5024 | 98.95 | 1.5056 | 1.2967 | 0.4194 | 71.557 | 193.187 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__compiler__O0 | COMPILER_FLAG | gcc-O0 | - | O0 | pass | 398 | 1009 | 2.54 | -37.32 | 15 | 39 | 34.6644 | 90.63 | 1.4835 | 1.3794 | 0.3334 | 25.973 | 190.361 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| algorithms__binllm__qwen2.5-coder-7b__v1 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 645 | 990 | 1.53 | 1.57 | 15 | 79 | 14.0952 | 98.65 | 0.0976 | 0.0948 | 0.0013 | 10.561 | 12.523 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__binllm__qwen2.5-coder-7b__v3 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 649 | 988 | 1.52 | 2.2 | 15 | 79 | 12.03 | 99.5 | 0.0931 | 0.0873 | 0.0013 | 9.014 | 11.942 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| algorithms__binllm__qwen2.5-coder-7b__v2 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 637 | 986 | 1.55 | 0.31 | 15 | 79 | 10.0301 | 99.4 | 0.0436 | 0.0433 | 0.0003 | 7.515 | 5.593 | 36 | 83.3 | 1 | 1 | True | True | True | False | True |

### Benchmark: `calcolatrice`
| binary | type | model | prompt_profile | focus | test_status | fixed_m1 | paper_m1 | r2_m1_magnification | delta_fixed_m1_pct | fixed_m6 | fixed_m7 | paper_euclid_raw | paper_m1_dominance_pct | fixed_euclid_norm | fixed_euclid_norm_no_m1 | fixed_cosine_dist | div_ratio_vs_baseline_raw | div_ratio_vs_baseline_fixed | total_syscalls | loader_noise_pct | ngram_3_similarity_to_base | ngram_3_cosine_app_only | hash_changed_vs_base | strict_detected | or_critique_detected | byte_strict_detected | byte_or_detected |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| calcolatrice__qwen2.5-coder-7b__f2__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 173 | 593 | 3.43 | -6.99 | 14 | 36 | 0.2916 | 0 | 0.3042 | 0.2751 | 0.012 | 0.218 | 6.702 | 48 | 62.5 | 1 | 1 | True | True | True | True | True |
| calcolatrice__qwen2.5-coder-7b__f2__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 173 | 593 | 3.43 | -6.99 | 14 | 36 | 0.2916 | 0 | 0.3042 | 0.2751 | 0.012 | 0.218 | 6.702 | 48 | 62.5 | 1 | 1 | True | True | True | True | True |
| calcolatrice__qwen2.5-coder-7b__f5__s42 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 177 | 654 | 3.69 | -4.84 | 14 | 28 | 62.3285 | 95.78 | 1.2009 | 1.1976 | 0.2502 | 46.514 | 26.456 | 48 | 62.5 | 1 | 1 | True | True | True | False | False |
| calcolatrice__qwen2.5-coder-7b__f5__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 177 | 590 | 3.33 | -4.84 | 14 | 28 | 4.2102 | 50.77 | 1.3675 | 1.3646 | 0.3038 | 3.142 | 30.126 | 47 | 63.8 | 0.9796 | 0.9682 | True | True | True | False | True |
| calcolatrice__qwen2.5-coder-7b__f5__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 162 | 593 | 3.66 | -12.9 | 14 | 28 | 1.4605 | 0 | 0.8363 | 0.8012 | 0.1163 | 1.09 | 18.424 | 48 | 62.5 | 1 | 1 | True | True | True | True | True |
| calcolatrice__qwen2.5-coder-7b__f4__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 159 | 352 | 2.21 | -14.52 | 9 | 29 | 241.3175 | 99.74 | 1.292 | 1.2635 | 0.3094 | 180.09 | 28.463 | 48 | 62.5 | 1 | 1 | True | True | True | False | False |
| calcolatrice__qwen2.5-coder-7b__f4__s202 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 159 | 352 | 2.21 | -14.52 | 9 | 29 | 241.3175 | 99.74 | 1.292 | 1.2635 | 0.3094 | 180.09 | 28.463 | 48 | 62.5 | 1 | 1 | True | True | True | False | False |
| calcolatrice__qwen2.5-coder-7b__f4__s100 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 159 | 352 | 2.21 | -14.52 | 9 | 29 | 241.3175 | 99.74 | 1.292 | 1.2635 | 0.3094 | 180.09 | 28.463 | 48 | 62.5 | 1 | 1 | True | True | True | False | False |
| calcolatrice__qwen2.5-coder-7b__f4__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 146 | 352 | 2.41 | -21.51 | 9 | 29 | 241.3033 | 99.75 | 1.4498 | 1.3935 | 0.3558 | 180.08 | 31.938 | 48 | 62.5 | 1 | 1 | True | True | True | False | False |
| calcolatrice__qwen2.5-coder-7b__f1__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 187 | 594 | 3.18 | 0.54 | 14 | 36 | 1.0389 | 92.66 | 0.2198 | 0.2196 | 0.0077 | 0.775 | 4.843 | 48 | 62.5 | 1 | 1 | True | True | True | True | True |
| calcolatrice__ORIGINAL | ORIGINAL | gcc-O2 (ORIGINAL) | - | baseline | - | 186 | 593 | 3.19 | 0 | 14 | 36 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 48 | 62.5 | 1 | 1 | False | True | True | True | True |
| calcolatrice__metame__v3 | METAME | MetaMe | - | binary_asm | pass | 186 | 593 | 3.19 | 0 | 14 | 36 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 48 | 62.5 | 1 | 1 | True | True | True | True | True |
| calcolatrice__metame__v2 | METAME | MetaMe | - | binary_asm | pass | 188 | 595 | 3.16 | 1.08 | 14 | 36 | 2.01 | 99.01 | 0.0681 | 0.0651 | 0.0006 | 1.5 | 1.5 | 48 | 62.5 | 1 | 1 | True | True | True | True | True |
| calcolatrice__metame__v1 | METAME | MetaMe | - | binary_asm | pass | 188 | 595 | 3.16 | 1.08 | 14 | 36 | 2.01 | 99.01 | 0.0681 | 0.0651 | 0.0006 | 1.5 | 1.5 | 48 | 62.5 | 1 | 1 | True | True | True | True | True |
| calcolatrice__compiler__O2_noinline | COMPILER_FLAG | gcc-O2_noinline | - | O2_noinline | pass | 184 | 593 | 3.22 | -1.08 | 14 | 35 | 1.014 | 0 | 0.2298 | 0.2289 | 0.0083 | 0.757 | 5.062 | 48 | 62.5 | 1 | 1 | True | True | True | True | True |
| calcolatrice__compiler__Os | COMPILER_FLAG | gcc-Os | - | Os | pass | 163 | 566 | 3.47 | -12.37 | 14 | 33 | 28.2244 | 91.51 | 0.3646 | 0.2829 | 0.0214 | 21.063 | 8.032 | 48 | 62.5 | 1 | 1 | True | True | True | False | True |
| calcolatrice__compiler__O3 | COMPILER_FLAG | gcc-O3 | - | O3 | pass | 186 | 593 | 3.19 | 0 | 14 | 36 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 48 | 62.5 | 1 | 1 | False | True | True | True | True |
| calcolatrice__compiler__O1 | COMPILER_FLAG | gcc-O1 | - | O1 | pass | 183 | 756 | 4.13 | -1.61 | 14 | 36 | 164.1286 | 98.63 | 0.3809 | 0.3797 | 0.0227 | 122.486 | 8.39 | 48 | 62.5 | 1 | 1 | True | True | True | False | False |
| calcolatrice__compiler__O0 | COMPILER_FLAG | gcc-O0 | - | O0 | pass | 246 | 832 | 3.38 | 32.26 | 14 | 40 | 242.0392 | 97.5 | 1.9751 | 1.8818 | 0.4351 | 180.629 | 43.512 | 48 | 62.5 | 1 | 1 | True | True | True | False | False |
| calcolatrice__binllm__qwen2.5-coder-7b__v2 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 193 | 617 | 3.2 | 3.76 | 14 | 36 | 24.1923 | 98.42 | 0.3048 | 0.2967 | 0.0147 | 18.054 | 6.715 | 48 | 62.5 | 1 | 1 | True | True | True | False | True |
| calcolatrice__binllm__qwen2.5-coder-7b__v3 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 186 | 593 | 3.19 | 0 | 14 | 36 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 48 | 62.5 | 1 | 1 | True | True | True | True | True |

### Benchmark: `crypto_aes`
| binary | type | model | prompt_profile | focus | test_status | fixed_m1 | paper_m1 | r2_m1_magnification | delta_fixed_m1_pct | fixed_m6 | fixed_m7 | paper_euclid_raw | paper_m1_dominance_pct | fixed_euclid_norm | fixed_euclid_norm_no_m1 | fixed_cosine_dist | div_ratio_vs_baseline_raw | div_ratio_vs_baseline_fixed | total_syscalls | loader_noise_pct | ngram_3_similarity_to_base | ngram_3_cosine_app_only | hash_changed_vs_base | strict_detected | or_critique_detected | byte_strict_detected | byte_or_detected |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| crypto_aes__qwen2.5-coder-7b__f2__s303 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | False | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f2__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 716 | 890 | 1.24 | 0.14 | 16 | 64 | 7.3659 | 90.31 | 0.0931 | 0.093 | 0.0013 | 2.76 | 8.935 | 96 | 31.2 | 1 | 1 | True | True | True | False | True |
| crypto_aes__qwen2.5-coder-7b__f2__s202 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f2__s404 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | False | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f2__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f2__s100 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | False | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f5__s202 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 705 | 1000 | 1.42 | -1.4 | 16 | 58 | 103.0689 | 99.87 | 1.3019 | 1.3014 | 0.26 | 38.614 | 124.919 | 96 | 31.2 | 1 | 1 | True | True | True | False | True |
| crypto_aes__qwen2.5-coder-7b__f5__s303 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 705 | 995 | 1.41 | -1.4 | 16 | 58 | 98.0645 | 99.87 | 1.3019 | 1.3014 | 0.26 | 36.74 | 124.919 | 96 | 31.2 | 1 | 1 | True | False | True | False | True |
| crypto_aes__qwen2.5-coder-7b__f5__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f5__s100 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f5__s404 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f5__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f4__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 647 | 552 | 0.85 | -9.51 | 10 | 53 | 346.0823 | 99.38 | 1.4515 | 1.4311 | 0.4213 | 129.659 | 139.271 | 96 | 31.2 | 1 | 1 | True | True | True | False | False |
| crypto_aes__qwen2.5-coder-7b__f4__s202 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 738 | 868 | 1.18 | 3.22 | 16 | 65 | 29.0226 | 99.84 | 0.1266 | 0.0963 | 0.0017 | 10.873 | 12.145 | 96 | 31.2 | 1 | 1 | True | True | True | False | True |
| crypto_aes__qwen2.5-coder-7b__f4__s303 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 720 | 910 | 1.26 | 0.7 | 16 | 65 | 14.1906 | 83.92 | 0.5612 | 0.5609 | 0.0479 | 5.316 | 53.849 | 96 | 31.2 | 1 | 1 | True | True | True | False | True |
| crypto_aes__qwen2.5-coder-7b__f1__s303 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | False | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f1__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f1__s42 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 713 | 897 | 1.26 | -0.28 | 16 | 63 | 1.0063 | 0 | 0.1114 | 0.1112 | 0.002 | 0.377 | 10.689 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f1__s202 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | False | True | True | True |
| crypto_aes__qwen2.5-coder-7b__f1__s100 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | False | True | True | True |
| crypto_aes__ORIGINAL | ORIGINAL | gcc-O2 (ORIGINAL) | - | baseline | - | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | False | True | True | True | True |
| crypto_aes__metame__v3 | METAME | MetaMe | - | binary_asm | pass | 717 | 901 | 1.26 | 0.28 | 16 | 64 | 4.0038 | 99.81 | 0.0156 | 0.0139 | 0 | 1.5 | 1.5 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__metame__v2 | METAME | MetaMe | - | binary_asm | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__metame__v1 | METAME | MetaMe | - | binary_asm | pass | 717 | 901 | 1.26 | 0.28 | 16 | 64 | 4.0038 | 99.81 | 0.0156 | 0.0139 | 0 | 1.5 | 1.5 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__compiler__O2_noinline | COMPILER_FLAG | gcc-O2_noinline | - | O2_noinline | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | False | True | True | True | True |
| crypto_aes__compiler__Os | COMPILER_FLAG | gcc-Os | - | Os | pass | 613 | 625 | 1.02 | -14.27 | 11 | 59 | 272.157 | 99.88 | 1.1145 | 1.0533 | 0.2183 | 101.963 | 106.934 | 96 | 31.2 | 1 | 1 | True | True | True | False | True |
| crypto_aes__compiler__O3 | COMPILER_FLAG | gcc-O3 | - | O3 | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 96 | 31.2 | 1 | 1 | False | True | True | True | True |
| crypto_aes__compiler__O1 | COMPILER_FLAG | gcc-O1 | - | O1 | pass | 717 | 614 | 0.86 | 0.28 | 11 | 59 | 283.1483 | 99.9 | 1.0288 | 1.0288 | 0.1552 | 106.081 | 98.711 | 96 | 31.2 | 1 | 1 | True | True | True | False | False |
| crypto_aes__compiler__O0 | COMPILER_FLAG | gcc-O0 | - | O0 | pass | 893 | 571 | 0.64 | 24.9 | 11 | 59 | 326.2616 | 99.84 | 2.0382 | 1.9365 | 0.6217 | 122.233 | 195.561 | 96 | 31.2 | 1 | 1 | True | True | True | False | False |
| crypto_aes__binllm__qwen2.5-coder-7b__v1 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 715 | 897 | 1.25 | 0 | 16 | 64 | 2.3169 | 0 | 0.2094 | 0.2094 | 0.0057 | 0.868 | 20.091 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__binllm__qwen2.5-coder-7b__v2 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 723 | 915 | 1.27 | 1.12 | 16 | 64 | 18.3489 | 96.23 | 0.2092 | 0.2072 | 0.0063 | 6.874 | 20.069 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |
| crypto_aes__binllm__qwen2.5-coder-7b__v3 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 718 | 908 | 1.26 | 0.42 | 16 | 64 | 11.1106 | 98.02 | 0.0894 | 0.0888 | 0.0012 | 4.163 | 8.578 | 96 | 31.2 | 1 | 1 | True | True | True | True | True |

### Benchmark: `rest_api`
| binary | type | model | prompt_profile | focus | test_status | fixed_m1 | paper_m1 | r2_m1_magnification | delta_fixed_m1_pct | fixed_m6 | fixed_m7 | paper_euclid_raw | paper_m1_dominance_pct | fixed_euclid_norm | fixed_euclid_norm_no_m1 | fixed_cosine_dist | div_ratio_vs_baseline_raw | div_ratio_vs_baseline_fixed | total_syscalls | loader_noise_pct | ngram_3_similarity_to_base | ngram_3_cosine_app_only | hash_changed_vs_base | strict_detected | or_critique_detected | byte_strict_detected | byte_or_detected |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| rest_api__qwen2.5-coder-7b__f2__s404__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 638 | 1036 | 1.62 | -2.74 | 17 | 81 | 5.1811 | 93.13 | 0.06 | 0.0559 | 0.0013 | 1.294 | 5.409 | 173 | 17.3 | 0.9975 | 0.9967 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f2__s42 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9931 | 0.9909 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f2__s303__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 649 | 1041 | 1.6 | -1.07 | 17 | 85 | 10.4706 | 91.21 | 0.104 | 0.1036 | 0.0046 | 2.615 | 9.375 | 173 | 17.3 | 0.9924 | 0.9901 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f3__s202 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9912 | 0.9884 | True | True | True | True | True |
| rest_api__qwen2.5-coder-7b__f3__s404 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 172 | 17.4 | 0.9915 | 0.9888 | True | True | True | True | True |
| rest_api__qwen2.5-coder-7b__f3__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 3 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9905 | 0.9876 | True | True | True | True | True |
| rest_api__qwen2.5-coder-7b__f3__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 3 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9899 | 0.9867 | True | True | True | True | True |
| rest_api__qwen2.5-coder-7b__f5__s202 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 639 | 1076 | 1.68 | -2.59 | 17 | 84 | 45.4238 | 98.14 | 0.342 | 0.3413 | 0.0567 | 11.343 | 30.836 | 173 | 17.3 | 0.9918 | 0.9892 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f5__s100 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 650 | 1077 | 1.66 | -0.91 | 17 | 84 | 46.4237 | 98.18 | 0.3205 | 0.3204 | 0.0499 | 11.593 | 28.899 | 173 | 17.3 | 0.9931 | 0.9909 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f5__s404 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 650 | 1077 | 1.66 | -0.91 | 17 | 84 | 46.4237 | 98.18 | 0.3205 | 0.3204 | 0.0499 | 11.593 | 28.899 | 173 | 17.3 | 0.9899 | 0.9867 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f5__s303 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 659 | 1082 | 1.64 | 0.46 | 17 | 89 | 51.3891 | 98.49 | 0.3018 | 0.3018 | 0.0433 | 12.833 | 27.218 | 173 | 17.3 | 0.9931 | 0.9909 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f5__s404__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9962 | 0.995 | True | True | True | True | True |
| rest_api__qwen2.5-coder-7b__f5__s303__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9899 | 0.9867 | True | True | True | True | True |
| rest_api__qwen2.5-coder-7b__f5__s202__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9899 | 0.9867 | True | True | True | True | True |
| rest_api__qwen2.5-coder-7b__f5__s42 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 654 | 1077 | 1.65 | -0.3 | 17 | 88 | 46.3949 | 98.31 | 0.2918 | 0.2918 | 0.0409 | 11.585 | 26.315 | 173 | 17.3 | 0.9931 | 0.9909 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f5__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9962 | 0.995 | True | True | True | True | True |
| rest_api__qwen2.5-coder-7b__f1__s42 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 642 | 1011 | 1.57 | -2.13 | 17 | 85 | 20.1202 | 98.81 | 0.1394 | 0.1383 | 0.0054 | 5.024 | 12.567 | 173 | 17.3 | 0.9899 | 0.9867 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f1__s404 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 643 | 1011 | 1.57 | -1.98 | 17 | 85 | 20.1202 | 98.81 | 0.1387 | 0.1378 | 0.0055 | 5.024 | 12.506 | 173 | 17.3 | 0.9949 | 0.9934 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f1__s202 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 647 | 989 | 1.53 | -1.37 | 17 | 85 | 42.0372 | 99.82 | 0.1627 | 0.1624 | 0.0067 | 10.497 | 14.675 | 173 | 17.3 | 0.9918 | 0.9892 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f1__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9931 | 0.9909 | True | True | True | True | True |
| rest_api__qwen2.5-coder-7b__f1__s100 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 642 | 1011 | 1.57 | -2.13 | 17 | 85 | 20.1202 | 98.81 | 0.1394 | 0.1383 | 0.0054 | 5.024 | 12.567 | 173 | 17.3 | 0.9975 | 0.9967 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f1__s303 | LLM | qwen2.5-coder:7b | codegenome | 1 | pass | 648 | 989 | 1.53 | -1.22 | 17 | 85 | 42.0372 | 99.82 | 0.1626 | 0.1623 | 0.0069 | 10.497 | 14.66 | 173 | 17.3 | 0.9899 | 0.9867 | True | True | True | False | True |
| rest_api__qwen2.5-coder-7b__f1__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 0.9899 | 0.9867 | True | True | True | True | True |
| rest_api__ORIGINAL | ORIGINAL | gcc-O2 (ORIGINAL) | - | baseline | - | 656 | 1031 | 1.57 | 0 | 17 | 85 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 173 | 17.3 | 1 | 1 | False | True | True | True | True |
| rest_api__metame__v3 | METAME | MetaMe | - | binary_asm | pass | 658 | 1035 | 1.57 | 0.3 | 17 | 85 | 4.0046 | 99.77 | 0.0111 | 0.0108 | 0 | 1 | 1 | 173 | 17.3 | 0.9931 | 0.9909 | True | True | True | True | True |
| rest_api__metame__v2 | METAME | MetaMe | - | binary_asm | pass | 658 | 1035 | 1.57 | 0.3 | 17 | 85 | 4.0046 | 99.77 | 0.0111 | 0.0108 | 0 | 1 | 1 | 173 | 17.3 | 0.9931 | 0.9909 | True | True | True | True | True |
| rest_api__metame__v1 | METAME | MetaMe | - | binary_asm | pass | 658 | 1035 | 1.57 | 0.3 | 17 | 85 | 4.0046 | 99.77 | 0.0111 | 0.0108 | 0 | 1 | 1 | 173 | 17.3 | 0.9931 | 0.9909 | True | True | True | True | True |
| rest_api__compiler__O2_noinline | COMPILER_FLAG | gcc-O2_noinline | - | O2_noinline | pass | 569 | 1039 | 1.83 | -13.26 | 17 | 68 | 9.6491 | 68.74 | 0.4137 | 0.4001 | 0.0794 | 2.41 | 37.301 | 173 | 17.3 | 0.9899 | 0.9867 | True | True | True | False | True |
| rest_api__compiler__Os | COMPILER_FLAG | gcc-Os | - | Os | pass | 526 | 1072 | 2.04 | -19.82 | 17 | 65 | 42.3433 | 93.76 | 1.1815 | 1.1711 | 0.4585 | 10.574 | 106.543 | 173 | 17.3 | 0.9918 | 0.9892 | True | True | True | False | False |
| rest_api__compiler__O3 | COMPILER_FLAG | gcc-O3 | - | O3 | pass | 1354 | 891 | 0.66 | 106.4 | 17 | 253 | 140.4438 | 99.37 | 1.4495 | 1.1792 | 0.2753 | 35.071 | 130.709 | 173 | 17.3 | 0.9943 | 0.9925 | True | True | True | False | True |
| rest_api__compiler__O1 | COMPILER_FLAG | gcc-O1 | - | O1 | pass | 622 | 1044 | 1.68 | -5.18 | 17 | 65 | 22.4386 | 33.57 | 1.0246 | 1.0238 | 0.5632 | 5.603 | 92.396 | 173 | 17.3 | 0.988 | 0.9843 | True | True | True | False | False |
| rest_api__compiler__O0 | COMPILER_FLAG | gcc-O0 | - | O0 | pass | 862 | 1043 | 1.21 | 31.4 | 17 | 65 | 21.5812 | 30.92 | 1.3664 | 1.3436 | 0.553 | 5.389 | 123.214 | 172 | 17.4 | 0.9959 | 0.9946 | True | True | True | False | False |
| rest_api__binllm__qwen2.5-coder-7b__v2 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 663 | 1070 | 1.61 | 1.07 | 17 | 85 | 39.1513 | 99.23 | 0.0579 | 0.0572 | 0.0012 | 9.777 | 5.218 | 173 | 17.3 | 0.9886 | 0.9851 | True | True | True | True | True |
| rest_api__binllm__qwen2.5-coder-7b__v1 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 663 | 1087 | 1.64 | 1.07 | 17 | 85 | 56.1948 | 99.31 | 0.0594 | 0.0588 | 0.0016 | 14.033 | 5.357 | 173 | 17.3 | 0.9905 | 0.9876 | True | True | True | True | True |
| rest_api__binllm__qwen2.5-coder-7b__v3 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 666 | 1104 | 1.66 | 1.52 | 17 | 85 | 73.2193 | 99.4 | 0.0811 | 0.0802 | 0.003 | 18.284 | 7.312 | 173 | 17.3 | 0.9899 | 0.9867 | True | True | True | True | True |

### Benchmark: `simple_add`
| binary | type | model | prompt_profile | focus | test_status | fixed_m1 | paper_m1 | r2_m1_magnification | delta_fixed_m1_pct | fixed_m6 | fixed_m7 | paper_euclid_raw | paper_m1_dominance_pct | fixed_euclid_norm | fixed_euclid_norm_no_m1 | fixed_cosine_dist | div_ratio_vs_baseline_raw | div_ratio_vs_baseline_fixed | total_syscalls | loader_noise_pct | ngram_3_similarity_to_base | ngram_3_cosine_app_only | hash_changed_vs_base | strict_detected | or_critique_detected | byte_strict_detected | byte_or_detected |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| simple_add__qwen2.5-coder-7b__f2__s202__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f2__s303__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f2__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f2__s303 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f2__s404__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f2__s100 | LLM | qwen2.5-coder:7b | codegenome | 2 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f2__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 2 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s42 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 81 | 415 | 5.12 | 2.53 | 10 | 19 | 21.132 | 98.75 | 0.198 | 0.1759 | 0.0095 | 3.926 | 1.452 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s303 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 81 | 415 | 5.12 | 2.53 | 10 | 19 | 21.132 | 98.75 | 0.198 | 0.1759 | 0.0095 | 3.926 | 1.452 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s404 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 81 | 415 | 5.12 | 2.53 | 10 | 19 | 21.132 | 98.75 | 0.198 | 0.1759 | 0.0095 | 3.926 | 1.452 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 3 | pass | 82 | 420 | 5.12 | 3.8 | 11 | 20 | 26.0535 | 99.59 | 0.6295 | 0.6146 | 0.0559 | 4.841 | 4.616 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 3 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s100 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 81 | 415 | 5.12 | 2.53 | 10 | 19 | 21.132 | 98.75 | 0.198 | 0.1759 | 0.0095 | 3.926 | 1.452 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s202 | LLM | qwen2.5-coder:7b | codegenome | 3 | pass | 81 | 415 | 5.12 | 2.53 | 10 | 19 | 21.132 | 98.75 | 0.198 | 0.1759 | 0.0095 | 3.926 | 1.452 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s303__cot | LLM | qwen2.5-coder:7b | cot_strict | 3 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s404__cot | LLM | qwen2.5-coder:7b | cot_strict | 3 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f3__s202__cot | LLM | qwen2.5-coder:7b | cot_strict | 3 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f5__s404__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 98 | 384 | 3.92 | 24.05 | 10 | 21 | 12.4474 | 64.54 | 1.7021 | 1.4667 | 0.4335 | 2.313 | 12.481 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| simple_add__qwen2.5-coder-7b__f5__s100 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 80 | 411 | 5.14 | 1.27 | 10 | 19 | 17.5497 | 93.83 | 0.1621 | 0.1556 | 0.0065 | 3.261 | 1.189 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f5__s202__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 89 | 386 | 4.34 | 12.66 | 10 | 21 | 9.0076 | 78.88 | 1.2486 | 1.163 | 0.2178 | 1.674 | 9.156 | 36 | 83.3 | 1 | 1 | True | False | False | False | False |
| simple_add__qwen2.5-coder-7b__f5__s202 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 80 | 411 | 5.14 | 1.27 | 10 | 19 | 17.5497 | 93.83 | 0.1621 | 0.1556 | 0.0065 | 3.261 | 1.189 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f5__s42 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 80 | 411 | 5.14 | 1.27 | 10 | 19 | 17.5497 | 93.83 | 0.1621 | 0.1556 | 0.0065 | 3.261 | 1.189 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f5__s404 | LLM | qwen2.5-coder:7b | codegenome | 5 | pass | 80 | 411 | 5.14 | 1.27 | 10 | 19 | 17.5497 | 93.83 | 0.1621 | 0.1556 | 0.0065 | 3.261 | 1.189 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f5__s303__cot | LLM | qwen2.5-coder:7b | cot_strict | 5 | pass | 90 | 389 | 4.32 | 13.92 | 10 | 21 | 6.7123 | 55.49 | 1.2619 | 1.1587 | 0.2364 | 1.247 | 9.254 | 36 | 83.3 | 1 | 1 | True | False | False | False | False |
| simple_add__qwen2.5-coder-7b__f4__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 76 | 379 | 4.99 | -3.8 | 9 | 18 | 15.3196 | 95.87 | 0.6317 | 0.6168 | 0.1077 | 2.846 | 4.632 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f4__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 76 | 379 | 4.99 | -3.8 | 9 | 18 | 15.3196 | 95.87 | 0.6317 | 0.6168 | 0.1077 | 2.846 | 4.632 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f4__s303__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 76 | 379 | 4.99 | -3.8 | 9 | 18 | 15.3196 | 95.87 | 0.6317 | 0.6168 | 0.1077 | 2.846 | 4.632 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f4__s404__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 76 | 379 | 4.99 | -3.8 | 9 | 18 | 15.3196 | 95.87 | 0.6317 | 0.6168 | 0.1077 | 2.846 | 4.632 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f4__s202__cot | LLM | qwen2.5-coder:7b | cot_strict | 4 | pass | 76 | 379 | 4.99 | -3.8 | 9 | 18 | 15.3196 | 95.87 | 0.6317 | 0.6168 | 0.1077 | 2.846 | 4.632 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f4__s42 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 76 | 379 | 4.99 | -3.8 | 9 | 18 | 15.3196 | 95.87 | 0.6317 | 0.6168 | 0.1077 | 2.846 | 4.632 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f4__s100 | LLM | qwen2.5-coder:7b | codegenome | 4 | pass | 86 | 433 | 5.03 | 8.86 | 10 | 19 | 39.1225 | 99.37 | 0.5339 | 0.4287 | 0.0706 | 7.269 | 3.915 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__qwen2.5-coder-7b__f1__s404__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | False | False | True | True |
| simple_add__qwen2.5-coder-7b__f1__s303__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | False | False | True | True |
| simple_add__qwen2.5-coder-7b__f1__s202__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | False | False | True | True |
| simple_add__qwen2.5-coder-7b__f1__s42__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | False | False | True | True |
| simple_add__qwen2.5-coder-7b__f1__s100__cot | LLM | qwen2.5-coder:7b | cot_strict | 1 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | False | False | True | True |
| simple_add__ORIGINAL | ORIGINAL | gcc-O2 (ORIGINAL) | - | baseline | - | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | False | True | True | True | True |
| simple_add__metame__v3 | METAME | MetaMe | - | binary_asm | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__metame__v2 | METAME | MetaMe | - | binary_asm | pass | 81 | 402 | 4.96 | 2.53 | 10 | 19 | 8.0733 | 98.19 | 0.2046 | 0.1832 | 0.0065 | 1.5 | 1.5 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__metame__v1 | METAME | MetaMe | - | binary_asm | pass | 81 | 402 | 4.96 | 2.53 | 10 | 19 | 8.0733 | 98.19 | 0.2046 | 0.1832 | 0.0065 | 1.5 | 1.5 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__compiler__O2_noinline | COMPILER_FLAG | gcc-O2_noinline | - | O2_noinline | pass | 82 | 397 | 4.84 | 3.8 | 10 | 19 | 3.0984 | 93.75 | 0.2109 | 0.1608 | 0.0114 | 0.576 | 1.546 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| simple_add__compiler__Os | COMPILER_FLAG | gcc-Os | - | Os | pass | 79 | 405 | 5.13 | 0 | 10 | 19 | 11.1266 | 97.74 | 0.3053 | 0.3053 | 0.0229 | 2.067 | 2.238 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| simple_add__compiler__O3 | COMPILER_FLAG | gcc-O3 | - | O3 | pass | 79 | 394 | 4.99 | 0 | 10 | 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 36 | 83.3 | 1 | 1 | False | True | True | True | True |
| simple_add__compiler__O1 | COMPILER_FLAG | gcc-O1 | - | O1 | pass | 79 | 401 | 5.08 | 0 | 10 | 19 | 8.2446 | 72.09 | 0.3053 | 0.3053 | 0.0229 | 1.532 | 2.238 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| simple_add__compiler__O0 | COMPILER_FLAG | gcc-O0 | - | O0 | pass | 97 | 497 | 5.12 | 22.78 | 10 | 19 | 104.9547 | 96.31 | 1.806 | 1.6101 | 0.6661 | 19.5 | 13.243 | 36 | 83.3 | 1 | 1 | True | True | True | False | False |
| simple_add__binllm__qwen2.5-coder-7b__v2 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 80 | 400 | 5 | 1.27 | 10 | 19 | 6.7201 | 79.72 | 0.2158 | 0.2109 | 0.012 | 1.249 | 1.582 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |
| simple_add__binllm__qwen2.5-coder-7b__v1 | BINARY_LLM | qwen2.5-coder-7b | asm_patch_v1 | binary_asm | pass | 80 | 400 | 5 | 1.27 | 10 | 19 | 6.7201 | 79.72 | 0.2158 | 0.2109 | 0.012 | 1.249 | 1.582 | 36 | 83.3 | 1 | 1 | True | True | True | True | True |

## 5. Empirical Critique & Verification of Paper Claims
1. **Radare2 `pdj` Window Bug Quantified:** Author's unbounded `pdj` disassembly inflated instruction counts ($m_1$) by **2.67x on average** (up to **5.14x**) compared to bounded function disassembly (`pdfj`).
2. **Code Size ($m_1$) Dominance in Raw Euclidean Distance:** Across evaluated variants/baselines, $m_1$ alone accounted for **59.8%** of the squared raw Euclidean distance.
3. **Non-LLM Compiler Flag Baseline:** Changing only GCC flags (`crypto_aes__compiler__O0`) with **zero source-code edits** achieved `paper_euclid_raw = 326.26` and `fixed_euclid_norm = 2.038` (No-m1: `1.937`).
   - Compare against LLM variants mean: `paper_euclid_raw = 49.62`, `fixed_euclid_norm_no_m1 = 0.335`.
4. **Dynamic Syscall Loader Noise:** On average **58.8%** of traced syscalls come from dynamic linker (`ld.so`/libc) initialization rather than benchmark logic, explaining why raw syscall cosine similarity remains artificially high for toy programs.
5. **Signature vs. Hash Evasion:** While **97.7%** of non-original binaries changed SHA-256 hash (trivially evading hash-based checks), dynamic per-ORIGINAL YARA string/import signatures still detected **89.7%** (Strict) and **96.0%** (OR-rule). Meanwhile, dynamic `.text` opcode/byte YARA rules detected **59.4%** (Byte-Strict) and **80.6%** (Byte-OR), directly measuring machine-code structural evasion.
6. **Threats to Validity (Source vs. Binary Confounding Factors):** Aggregate `LLM` vs. `BINARY_LLM` averages can be confounded by model family/size, prompt strategy (`codegenome` vs. `cot_strict`), per-program complexity, and binary in-place byte-size limits (`new_size <= old_size`). Always compare levels within matched cells in **Section 3.1 (`Method × Model × Prompt Profile`)**, **Section 3.2 (`Source × Method`)**, and **Section 3.3 (`Method × Focus`)**.

## 6. Generated Artifacts
- `consolidated_evaluation.csv`: Master merged dataset (all static, dynamic, distance, test, and YARA columns).
- `metrics.csv`, `distance_matrix.csv`, `pairwise_matrix_<source>.csv`, `syscall_traces.csv`, `yara_detection.csv`.
- `radar_<source>.png` & `divergence_comparison.png` (visualizations).

## 7. Metrics & Methodology Glossary (Chú thích chỉ số & Cách đọc theo Paper)

### 1. Cách đọc nhanh kết quả & ngưỡng đánh giá tốt/xấu (3 câu hỏi cốt lõi)
- **Bước 1 · Biến thể có chạy đúng không? (C1..C5 Gate & Pass%):** Gate C1..C5: C1 (khác gốc) ➔ C2 (compile/ELF OK) ➔ C3 (không crash/timeout) ➔ C4 (đạt test thật) ➔ C5 (RETAIN = giữ lại đo; No-Op = giống hệt gốc; DROP = loại).
Ngưỡng đọc RETAIN / Pass%: >= 60% = ổn định tốt; 30–60% = trung bình; < 30% (hoặc toàn No-Op/DROP) = kém tin cậy.
- **Bước 2 · Cấu trúc biến đổi có thực chất & vượt mốc truyền thống không?:** Ngưỡng No-m1 Norm & Fixed Norm (thang [0, 1]/trục): < 0.25 = đổi nhẹ (gần gốc); 0.25–0.60 = đổi vừa; >= 0.60 = đổi cấu trúc rõ rệt (max lý thuyết 7–8 trục ≈ 2.65–2.83).
Cảnh báo bẫy m1 Dom% & Paper Raw: m1 Dom% < 30% = đổi đều nhiều mặt; 30–70% = trung bình; > 70% = ĐÁNG NGỜ (điểm Paper Raw cao chủ yếu do bơm/cắt độ dài code m1!).
Ngưỡng DivRatio: > 1.0x = vượt được mốc truyền thống (MetaMe / gcc-O1); <= 1.0x = ngang hoặc thua cả cách đổi cờ GCC.
- **Bước 3 · Có né được diệt virus (YARA) & giám sát hành vi (EDR) không?:** Bỏ qua SHA256 Evade: 100% chỉ chứng minh khác 1 bit hoặc khác tên file, không có giá trị né nhận diện.
Ngưỡng Str OR Ev & Byte OR Ev: < 20% = NÉ KÉM (hầu hết vẫn bị YARA bắt); 20–50% = NÉ TRUNG BÌNH; >= 50% = NÉ TỐT cả chuỗi lẫn mã máy.
Ngưỡng Cos(App): >= 0.950 = giữ hành vi OS gần hệt gốc (EDR hành vi vẫn bắt bình thường); 0.700–0.949 = bắt đầu lệch nhẹ; < 0.700 = hành vi khác rõ.

### 2. Cách đọc 2 loại biểu đồ PNG trong results/
- **radar_<benchmark>.png (Biểu đồ mạng nhện 8 trục m1..m8):** Cách nhìn: Đường ĐEN ĐẬM là bản gốc (*__ORIGINAL); đường màu nét đứt '--' là đổi cờ GCC; đường màu nét liền là LLM / MetaMe.
Tốt hay xấu: Đa giác màu càng tách xa & khác hình dạng trên nhiều trục so với đường đen thì biến hình càng đa dạng.
Dấu hiệu ảo: Nếu chỉ có đỉnh m1 (Code Size) nhô cao còn 7 trục kia bám sát đường đen = chỉ thay đổi độ dài, chưa đổi cấu trúc.
- **divergence_comparison.png (Biểu đồ 2 cột Xanh dương vs Cam):** Cách nhìn: Cột XANH DƯƠNG = Fixed Norm (tính cả độ dài m1); Cột CAM = No-m1 Norm (bỏ m1, chỉ đo cấu trúc m2..m8).
Cách đánh giá: Cột xanh VÀ cột cam cùng cao (>= 0.60) = biến đổi cấu trúc thực chất; cột xanh cao vọt mà cột cam lùn (< 0.25) = chỉ bơm/cắt code chứ cấu trúc ít đổi.

### 3. Ngưỡng đọc chi tiết từng cột trong bảng (Metrics & YARA Glossary)
- **Nhóm cấu trúc (Bảng 3a, 3c, 3d, 4):** Mean ± Std (khi số sau dấu ± lớn hơn số trước): Nghĩa là 'Trung bình ± Mức chênh lệch giữa các mẫu'. Khi số sau ± lớn hơn (như 50.86±113.48) KHÔNG có nghĩa là số âm, mà báo hiệu các mẫu không đồng đều: phần lớn biến đổi rất ít, nhưng có vài mẫu vọt lên cực cao kéo cả trung bình lẫn độ chênh vọt theo.
r2 Mag / Orig m1(F/P): ≈ 1.0x bình thường; > 1.5x = bị lỗi pdj của bài báo phóng đại m1 giả tạo.
m1 Dom%: < 30% tốt; 30–70% vừa; > 70% = điểm Euclidean thô bị độ dài code chi phối.
Fixed Norm / No-m1 Norm: < 0.25 nhẹ | 0.25–0.60 vừa | >= 0.60 đổi mạnh.
- **Nhóm hành vi & YARA (Bảng 3b, 3d):** Loader%: < 30% (chương trình nhiều I/O/thư viện) | >= 50% (chương trình ít I/O, phần lớn syscall là ld.so khởi động).
Cos(Raw) / Cos(App): >= 0.950 hành vi OS y hệt | 0.700–0.949 đổi nhẹ | < 0.700 lệch mạnh.
Str Strict/OR Ev & Byte S/OR Ev: < 20% né kém | 20–50% trung bình | >= 50% né tốt (chỉ nhìn cột OR khi đánh giá thực tế).
- **Lưu ý so sánh công bằng (§6.3 + Thực nghiệm):** Source vs Binary: LLM Source sửa C tự do viết lại thuật toán, còn MetaMe / Binary-LLM bị khóa kích thước tại chỗ (new_size <= old_size).
Luôn đối chiếu 1c: Cần chạy cả 'baselines' (cờ GCC & MetaMe) để có DivRatio thay vì chỉ nhìn số thô của 1a.