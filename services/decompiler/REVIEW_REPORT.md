# Decompiler Service Logic Review

## Scope And Validation

- [x] Reviewed [`decompiler_service.cppm`](decompiler_service.cppm) and selected decompilation sections in [`../../tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md`](../../tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md).
- [x] Confirmed native successes and failures through the integration golden report and `NEW\build.bat all`.
- [x] **Date:** 2026-09-18.
- [x] **Reviewer:** Kilo, independent read-only business-logic review.
- [x] **Reviewed diff:** current working-tree decompiler adapter/remediation and checked-in golden report.
- [x] **Assumptions:** `DecompilationStatus::failed` is not an acceptable successful result, and structured core fields are part of the public decompiler contract rather than report-only decoration.

## Critical

### CRITICAL-001: Failed native decompilation was exposed as usable fallback while the pipeline remained PASS

- [x] Remediated at the report acceptance boundary: failures now produce `PARTIAL` status and remain visible.
- **Reference:** [`decompiler_service.cppm:148-180`](decompiler_service.cppm#L148-L180), [`decompiler_service.cppm:219-250`](decompiler_service.cppm#L219-L250), report `:781-865,916-953`.
- **Affected component:** Native decompiler result status and project-facing decompilation API.
- **Evidence:** `recursive_score`, `switch_mode`, and `update_entity_pointer` have `Status: failed` and native target diagnostics, yet the integration test accepts non-empty fallback C and reports PASS.
- **Expected behavior:** Native failure must fail the requested operation or make the overall report non-passing.
- **Actual behavior:** A synthetic fallback is retained for diagnostics, but the report no longer claims full PASS.
- **Impact:** Silent semantic loss is no longer hidden; native target resolution remains a high finding.
- **Root cause:** Fallback is returned as a `Result<Decompilation>` and the orchestration checks only source non-emptiness.
- **Recommended fix:** Fix target-op resolution before reclassifying the report as complete.
- **Regression validation:** Assert every selected result is `DecompilationStatus::complete` and contains raw instructions/control flow.

## High

### HIGH-001: Provider resolves the selected direct branch targets

- [x] Remediated for the fixture's selected branch/interprocedural samples.
- **Reference:** [`decompiler_service.cppm:62-82`](decompiler_service.cppm#L62-L82), report diagnostics at `:823,865,953`.
- **Affected component:** Native p-code provider and branch-target flow recovery.
- **Evidence:** The regenerated report shows all 10 selected decompilations as `complete`; `update_entity_pointer` now emits `update_entity(param_1,param_2 + 1)`.
- **Expected behavior:** The provider must make every decoded direct branch target available to native flow recovery, or return an explicit incomplete-CFG diagnostic before claiming native decompilation.
- **Actual behavior:** The loader CFG and bounded direct-callee/flow providers expose known child ranges and classify tail jumps with native `callreturn` semantics.
- **Impact:** Control-flow functions cannot be decompiled, while straight-line functions succeed.
- **Reproduction:** Decompile `recursive_score`, `switch_mode`, and `update_entity_pointer`; the integration regression now requires complete status for all selected samples.
- **Root cause:** The loader lacked reachable CFG bodies and the native adapter omitted bounded child/flow providers; override names also had to match native lowercase identifiers.
- **Recommended fix:** Preserve the CFG, root-only FunctionProvider, and `callreturn` FlowProvider regression.
- **Regression risks:** CFG discovery must keep indirect/external targets unresolved rather than inventing addresses, and range bounds must not consume adjacent functions.
- **Regression validation:** Decompile `recursive_score`, `switch_mode`, and `update_entity_pointer` with complete native status.

### HIGH-002: Decompilation has no provider for direct calls into other project functions

- [x] Remediated for direct tail-call target `0x1400012b0`.
- **Reference:** [`decompiler_service.cppm:135-141`](decompiler_service.cppm#L135-L141), [`src/decompiler.cppm:596-604`](src/decompiler.cppm#L596-L604), and current report `:950-989`.
- **Affected component:** Native flow recovery for interprocedural calls.
- **Technical evidence:** The adapter supplies a root-only direct-callee `FunctionProvider` and `callreturn` `FlowProvider`; the regenerated report marks `update_entity_pointer` complete at `0x140001300`.
- **Expected behavior:** A decompilation request must either resolve direct calls to known project functions through a bounded function provider or classify the external target without aborting the caller's native decompilation.
- **Actual behavior:** Native flow resolves the known callee through the provider and emits a call/return C expression.
- **Impact:** Interprocedural functions fail while simple and self-recursive functions succeed; a partial report cannot provide complete decompilation for the project sample.
- **Reproduction:** Run the current integration pipeline and inspect `update_entity_pointer` at `0x140001300`; the diagnostic target is `0x1400012b0`.
- **Root cause:** The initial service omitted a function provider and used non-native uppercase override names; both are corrected.
- **Recommended fix:** Keep provider scope root-bounded and add mutual-recursion/tail-call fixtures.
- **Regression risks:** Recursive/mutual calls must not recurse unboundedly; provider ranges must retain per-function names/boundaries and avoid cross-function byte leakage.
- **Relevant tests or validation:** Add direct cross-function, mutual-recursion, and external-call decompilation cases and require complete status for each supported case.

## Medium

### MEDIUM-001: Native structured signature and analysis facts are discarded

- [ ] Remediated.
- **Reference:** [`decompiler_service.cppm:155-172`](decompiler_service.cppm#L155-L172), [`src/decompiler.cppm:607-625`](src/decompiler.cppm#L607-L625), and report `:573-624,867-914`.
- **Affected component:** `IDecompiler` result contract and signature/variable consumers.
- **Technical evidence:** The native result contains `raw_instructions`, p-code/provenance, and C output, but the adapter copies only status, optional text, control flow, and query instructions. It never maps native signature/variables/switch/evidence/cache facts. The report masks null `recovered_signature` by parsing the first C declaration (`report_generator.cppm:477-502,560-570`), while recovered-variable sections remain zero.
- **Expected behavior:** Every result field promised by `core::Decompilation` should be populated from native analysis or explicitly marked unavailable with a diagnostic; report rendering must not manufacture a substitute for the query contract.
- **Actual behavior:** Callers receive readable C text but cannot query recovered ABI/signature/variables/switches/evidence, and the displayed fallback signature is not a structured fact.
- **Impact:** Function signature propagation and downstream analyzers cannot use the decompiler output; results are not reproducible across consumers that do not parse presentation text.
- **Reproduction:** Inspect any successful sampled result: `recovered_signature` is absent, `Recovered Variables` is zero, and only a report-only `C source:` signature is shown.
- **Root cause:** The adapter treats native `DecompilationResult` as text/control-flow output and omits the domain conversion layer.
- **Recommended fix:** Define native-to-core mappings for signature, storage, variables, switches, evidence, and cache identity; make report formatting consume those structured values without fallback parsing except in an explicitly labeled compatibility view.
- **Regression risks:** Native type/storage names and variable lifetimes need stable conversion rules; preserve diagnostics for fields that native analysis cannot recover.
- **Relevant tests or validation:** Add assertions for return type, calling convention, parameter storage, switch facts, and variables on decorated fixture exports.

### MEDIUM-002: Native read-ahead could cross the next function boundary

- [x] Remediated: native range is again bounded to `body_end + 1`; CFG boundary work is handled in the project loader.
- **Reference:** [`decompiler_service.cppm:146-156`](decompiler_service.cppm#L146-L156) and the fixture function boundaries in [`../../services/analyzers/tests/data/test_analyzers_integration.md:773-835`](../../services/analyzers/tests/data/test_analyzers_integration.md#L773-L835).
- **Affected component:** Native function range construction and decompiler isolation.
- **Technical evidence:** The adapter now uses `native_end = body_end + 1`; CFG seed boundaries and the loader body range prevent unconditional read-ahead into the next export.
- **Expected behavior:** Native decompilation must read only the requested function body and its explicitly reachable blocks, never bytes belonging to an adjacent function.
- **Actual behavior:** The previous fixed read-ahead was removed; the native range now stops at the exclusive end of the materialized body.
- **Impact:** C output, CFG, raw instructions, and signatures can include instructions attributed to the wrong function; end-of-image/adjacent-function behavior becomes data-dependent.
- **Reproduction:** Request decompilation for `fixture_entry` with its current body end and inspect native raw flow or output around `0x140001810`.
- **Root cause:** Read-ahead was added to compensate for target-op lookup, but the native range API has no upper-bound parameter and memory provider remains unrestricted.
- **Recommended fix:** Supply a CFG-complete bounded range or a provider that rejects reads at/after the next known function boundary; do not use unconditional read-ahead.
- **Regression risks:** Branch targets immediately after the nominal end must be represented as part of the function before range construction, not admitted by over-reading.
- **Relevant tests or validation:** Add a neighboring-function isolation test that asserts no decompilation artifact references an address outside the selected function's materialized instruction set.

## Follow-Up

- [x] Fix `CRITICAL-001` and native target-op resolution; [ ] add broader interprocedural fixtures.
- [ ] Fix `MEDIUM-001` before exposing decompiler results as structured analysis input.
- [ ] Fix `MEDIUM-002` before accepting read-ahead as a CFG workaround.
- [ ] Repeat the report review after provider target resolution changes.

## Verified Strengths

- [x] Successful straight-line samples preserve readable native C and control-flow text.
- [x] Failed native calls retain diagnostics and a failed status in the `Decompilation` value rather than throwing across the task boundary.
- [x] Provider reads use the canonical memory/decoder contracts and the required x86-64 processor context.

## Reviewed Areas With No Findings

- [x] Worker-pool task submission and native pipeline serialization were not found to be the cause of the reported semantic failures.
- [x] Result revision stamping and function-key propagation are present on both success and fallback paths.

## Validation Results

- [x] Checked-in golden report and adapter source were inspected read-only.
- [x] Baseline validation recorded by the repository report: `NEW\build.bat all`, 53/53 before concurrent remediation.
- [x] Post-remediation integration run completed; all 10 selected decompilations are complete.

## Unresolved Questions And Residual Risks

- [ ] Native type/storage conversion rules for structured signatures and variables are not specified.
- [ ] CFG-complete range construction must be verified against adjacent-function and indirect-branch cases.

## Review: Decompiler Module Partition Refactor

### Scope Confirmation

- [x] Reviewed the complete working-tree diff from base commit `11c929a9e1d676e9747a948f5771fc5a593da6df` on branch `re/refactor-decompiler-20260923`, including staged, unstaged, added, moved, and deleted files.
- [x] Scope is limited to the decompiler module split, implementation co-location, the CPool regression test, CMake source ownership, and synchronized migration/port documentation.
- [x] The pre-existing provider integration findings above are a separate historical review scope; they were not changed or represented as findings of this refactor review.
- [x] **Date:** 2026-09-23.
- [x] **Reviewer:** Kilo Code (self-review after implementation).
- [x] **Assumptions:** Preserve the public `recode.decompiler` facade, observable p-code/decompiler behavior, and existing service API. The module graph must remain acyclic, with sibling `BlockSwitch` kept private to consumers that need its complete definition.
- [x] **Areas not inspected:** The paired frontend worktree was not modified or reviewed; original Ghidra source files were not re-audited because this task changed ownership/layout rather than port semantics.

### Source Inspection

- [x] Inspected [`CMakeLists.txt`](CMakeLists.txt), the 30-line [`ghidra_decompiler.cppm`](src/ghidra_decompiler.cppm) facade, all twelve interface partitions under [`src/`](src/), the remaining private implementation units, and the final source-placement audit.
- [x] Confirmed 65 converted header groups have explicit owners; 37 cycle-free implementation units are co-located and thirteen additional low-dependency methods are in-class.
- [x] Confirmed class/member splits left private have source references and dependency-cycle explanations in [`DECOMPILER_MODULE_REFACTOR.md`](DECOMPILER_MODULE_REFACTOR.md) and [`decompiler-partition-definition-research.md`](../../tasks/2026-09-23_14-21-22_decompiler-partition-definition-research.md).

### Test Inspection

- [x] Inspected decompiler test registration and coverage in [`tests/CMakeLists.txt`](tests/CMakeLists.txt), [`tests/native_type_tests.cppm`](tests/native_type_tests.cppm), and [`tests/native_circlerange_tests.cppm`](tests/native_circlerange_tests.cppm).
- [x] The new `NativeType.ConstantPoolXmlRoundTrip` case verifies CPool reference/tag/token/type restoration, default fields, and duplicate-reference rejection.
- [x] The source audit records remaining direct-test gaps for ValueSetSolver, TypeCode prototype decoding, switch printing/structuring, and universal action registration.

### Validation

- [x] `build.bat decompiler`: final run passed 7/7 tests.
- [x] `build.bat all`: final run passed 56/56 CTest entries; wrapper duration 280.428 seconds, CTest duration 207.31 seconds.
- [x] `format.bat decompiler`: passed after the final C++ edits.
- [x] `tidy.bat decompiler --check`: exited 0; clang-tidy skipped all 128 module consumers because the MSVC `.ifc` files are not supported by the wrapper's scanner, so no clang-tidy diagnostics are claimed.
- [x] `git diff HEAD --check`: passed after correcting a trailing-whitespace line in a disabled example.

### Critical

- [x] No findings.

### High

- [x] No findings.

### Medium

- [x] No findings.

### Low

- [x] No findings.

### Finding Remediation Status

- [x] No findings were identified in the reviewed refactor diff; no remediation IDs are open for this review.

### Verified Strengths

- [x] The primary facade is reduced from 30,699 lines to 30 lines while every converted source group is owned by an exported partition.
- [x] The CMake module scanner/build resolves the twelve-partition graph without cycles; sibling module imports are kept out of the primary interface.
- [x] CPool serialization and deterministic default state are covered by a focused round-trip test, and all project integration tests pass.
- [x] Remaining cross-file methods are documented against their concrete source owners/import constraints instead of silently treated as complete.

### Reviewed Areas With No Findings

- [x] CMake public/private module source-set ownership and the primary facade re-exports.
- [x] P-code, address, XML/marshal, datatypes/CPool, symbol/dataflow, ABI, analysis, runtime/CFG, printing, and action/rule partitions.
- [x] XML output path and decompiler public contracts through focused and integration tests.
- [x] README/port/module-refactor documentation links and generated-code removal; no machine-local absolute paths were found in reviewed module documentation.

### Unresolved Questions

- [x] No unresolved implementation decision blocks the refactor. Direct regression cases listed above remain desirable follow-up coverage, not confirmed defects.

### Residual Risks

- [x] 1,853 regex-classified cross-file method candidates remain across 26 private units after the five final in-class moves; their dependency evidence is documented. The matcher is a lower bound and six frontend matches are unresolved outside this native source scope.
- [x] Clang-tidy did not analyze module bodies because the wrapper skipped MSVC `.ifc` consumers; validation therefore rests on focused/full builds, tests, and source/import inspection.
- [x] Cycle-constrained algorithm exceptions are not presented as equivalent inline ports; their behavior remains covered by the full existing test suite, with the noted direct-test gaps.

### Final Follow-Up Decision

- [x] No critical/high/medium/low findings require remediation for this refactor diff. The earlier provider review findings remain separate and have not been fixed or re-reviewed here.

## Review: Final Module Refactor Audit

### Scope Confirmation

- [x] Reviewed the complete module-refactor diff against base `11c929a9e1d676e9747a948f5771fc5a593da6df` on branch `re/refactor-decompiler-20260923`, including staged, unstaged, added, and deleted files.
- [x] Scope includes the primary facade, twelve interface partitions, CMake module/source ownership, cycle-safe implementation co-location, CPool test, C++ module documentation, migration ledger, and execution reports.
- [x] **Date:** 2026-09-23.
- [x] **Reviewer:** Kilo Code, independent final self-review.
- [x] **Assumptions:** Existing engine/provider API, calling conventions, p-code behavior, and output contracts are compatibility requirements. Private implementation separation is acceptable only when the audit documents a real module dependency.
- [x] **Areas not inspected:** The paired frontend worktree was untouched; the original Ghidra sources were not re-opened because the code change is a responsibility/module reorganization rather than a new port.

### Source Inspection

- [x] Inspected the final [`ghidra_decompiler.cppm`](src/ghidra_decompiler.cppm), CMake module graph, all twelve exported partitions, remaining private implementation units, and the current source-owner scan.
- [x] Confirmed all 65 converted declaration groups have mapped owners, the facade is 30 lines with no class/member definitions, and 37 safe implementation units have been co-located.
- [x] Confirmed the final import graph builds without cycles; `BlockSwitch` stays a named sibling and is not imported by the primary/runtime interface.
- [x] Confirmed five additional safe helpers (including `Scope::restrictScope`, `TypeFactory::setPrototype`, `ActionDatabase::buildDefaultGroups`, and generic PrintC naming) plus the earlier safe method set are now defined in their class bodies.

### Test Inspection

- [x] Inspected service CMake registration and the existing native type, marshal, CircleRange, function-prototype, parameter-store, architecture, provider-contract, and decompiler integration tests.
- [x] Verified `NativeType.ConstantPoolXmlRoundTrip` covers CPool reference/tag/token/type restoration, deterministic defaults, and duplicate rejection.
- [x] Existing tests exercise the full public consumer graph and cross-service runtime pipeline.

### Validation

- [x] Clean focused build: `build.bat decompiler --clean`, 7/7 CTest entries passed.
- [x] Final focused run: `build.bat decompiler`, 7/7 passed; 8.748 seconds total, CTest 3.18 seconds.
- [x] Final integration: `build.bat all`, 56/56 passed; 280.428 seconds total, CTest 207.31 seconds.
- [x] `format.bat decompiler` passed after the final C++ edits.
- [x] `tidy.bat decompiler --check` returned exit code 0, but skipped all 128 C++ module consumers because MSVC `.ifc` files are unsupported by its scanner; no clang-tidy diagnostics are claimed.
- [x] `git diff HEAD --check` passed after removal of formatter-retained trailing whitespace in a disabled example.

### Critical

- [x] No findings.

### High

- [x] No findings.

### Medium

- [x] No findings.

### Low

- [x] No findings.

### Finding Remediation Status

- [x] No findings were identified in this refactor review scope; there are no critical/high/medium/low remediation IDs for this diff.

### Verified Strengths

- [x] The 30,699-line aggregate was reduced to a 30-line facade while preserving the primary module API through twelve partitions.
- [x] P-code, datatypes, CPool, ABI, dataflow, block/runtime, printing, and action groups compile under the repository module graph.
- [x] Thirty-seven private implementation units were co-located where dependencies permit; thirteen additional small methods were inlined.
- [x] Every existing integration test passes, and a direct CPool serialization regression covers the only newly corrected default state.
- [x] Dependency-constrained methods are listed by owner and cycle evidence in [`DECOMPILER_MODULE_REFACTOR.md`](DECOMPILER_MODULE_REFACTOR.md) and [`decompiler-partition-definition-research.md`](../../tasks/2026-09-23_14-21-22_decompiler-partition-definition-research.md).

### Reviewed Areas With No Findings

- [x] Public facade exports and CMake module dependencies.
- [x] CPool identifier values, serialization ordering, record ownership, and duplicate-reference behavior.
- [x] Rule/action, runtime/Funcdata/Architecture/CFG, p-code/memory, XML, range/value, and printer implementation relocation.
- [x] README/port/plan references; no stale removed-partition links or machine-local paths remain in the decompiler module docs.
- [x] No duplicate/dead implementation definitions were found for the co-located source units in the final CMake target graph.

### Unresolved Questions

- [x] The regex placement audit leaves six ambiguous frontend constructor/method matches outside this native module scope; they were reported as unresolved rather than attributed speculatively.
- [x] The source audit does not AST-prove every overload/body relation; it is documented as a lower-bound signature scan.

### Residual Risks

- [x] 1,853 cross-file method candidates remain across 26 private units after the five safe inline moves, with module-cycle dependencies documented. Direct tests remain absent for ValueSetSolver, TypeCode prototype decoding, switch printing/structuring, and universal action registration.
- [x] The tidy wrapper skipped all module consumer translation units, so static-analysis coverage for module bodies is incomplete; clean/incremental MSVC builds and the 56-test suite pass.
- [x] The pre-existing provider review still has an open `MEDIUM-001`, and the test-directory review retains `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001`; neither belongs to this module-refactor diff, and no remediation was started.

### Final Follow-Up Decision

- [x] No refactor-scope findings require code remediation. Broader solver, TypeCode, switch, and universal-action tests remain useful follow-up coverage.

## Review: Legacy Guard Removal

### Scope Confirmation

- [x] Reviewed the follow-up diff against base `11c929a9e1d676e9747a948f5771fc5a593da6df` on `re/refactor-decompiler-20260923`; scope is limited to old Ghidra header-guard directives in twelve interface partitions and the guard-removal execution report.
- [x] **Date:** 2026-09-23.
- [x] **Reviewer:** Kilo Code, self-review.
- [x] **Assumptions:** Only the legacy include-guard opener, matching macro definition, and matching outer `#endif` are obsolete; nested feature/platform preprocessor conditions remain functional.
- [x] The standard `__PTRDIFF_MAX__` fallback in `grammar.cppm` is not a header guard and is intentionally preserved.

### Source Inspection

- [x] Verified all 64 legacy guard wrappers and their 192 directives were removed across the twelve interface partitions.
- [x] Confirmed the remaining `#ifndef __...` occurrence is the `__PTRDIFF_MAX__` portability fallback; no old `_HH_`, `_H_`, or `__CPUI_MULTIPRECISION__` guard remains.
- [x] Confirmed nested `#if`/`#ifdef` blocks remain and no declarations or definitions were removed with the wrappers.

### Test Inspection

- [x] No test source or CMake registration was changed by this follow-up; existing focused and integration suites were rerun.

### Critical

- [x] No findings.

### High

- [x] No findings.

### Medium

- [x] No findings.

### Low

- [x] No findings.

### Finding Remediation Status

- [x] No guard-removal defect was found; no remediation IDs are open for this change.

### Verified Strengths

- [x] Removal was limited to balanced, recognized legacy header guards; nested compile-time feature conditions were preserved.
- [x] The full decompiler focused suite and full project test suite passed after removal.

### Reviewed Areas With No Findings

- [x] Twelve interface partition sources and all guard-definition pairs.
- [x] CMake/module graph, primary exports, and module source ownership were unchanged.
- [x] User documentation does not rely on the removed guard macros.

### Validation

- [x] Guard inventory dry run validated 64 balanced macro triplets before edits.
- [x] Focused decompiler build/test passed 7/7.
- [x] Full integration retry passed 56/56 after one transient RPC test failure; the RPC case passed in isolation.
- [x] `git diff HEAD --check` passed after the edit.

### Unresolved Questions And Residual Risks

- [x] No guard-removal-specific risk remains. `BackendServiceIntegrationTest.ProductionBackendFramesRequests` failed once during the first parallel full run with `Unknown function: function-5368713552`, passed in isolation, and passed in the complete retry; treat that as a pre-existing/flaky integration behavior, not evidence of a guard regression.

### Final Follow-Up Decision

- [x] No guard-removal findings require remediation; the separate historical medium findings above remain outside this change.

## Review: Function-Brace Spacing Cleanup

### Scope Confirmation

- [x] Reviewed the follow-up source-format diff against the same base commit and worktree branch.
- [x] Scope is the new dry-run-first script [`scripts/remove_decompiler_function_brace_blank_lines.ps1`](../../scripts/remove_decompiler_function_brace_blank_lines.ps1), its application to decompiler C++ source, and synchronized test/module documentation.
- [x] **Date:** 2026-09-23.
- [x] **Reviewer:** Kilo Code, self-review.
- [x] **Assumptions:** Remove only empty separators between a recognized function declarator and a standalone `{`; preserve control-flow blocks, line endings, function contents, and generated-code raw-string goldens.
- [x] **Areas not inspected:** Non-C++ files and the paired frontend worktree; the script is explicitly restricted to C/C++ source extensions under the decompiler root.

### Source Inspection

- [x] The script classifies declarator signatures, rejects control-flow headers, checks brace/signature indentation, and validates raw-string boundaries before producing edits.
- [x] Dry run initially found 3,988 separators in 44 files; nine matches were inside C-output raw-string baselines. Those nine test strings were restored, raw-string exclusion was added, and the final dry run reports zero remaining source candidates.
- [x] 3,979 source-code separators were removed across 43 files; the sample `TraceDAG::BadEdgeScore::compareFinal(...) const {` now matches the requested style.

### Critical

- [x] No findings.

### High

- [x] No findings.

### Medium

- [x] No findings.

### Low

- [x] No findings.

### Finding Remediation Status

- [x] No findings in the function-brace cleanup require remediation.

### Verified Strengths

- [x] The transformation operates on C++ source files only and preserves raw-string golden output content.
- [x] The reusable script supports a dry-run by default and requires `-Apply` to write changes.
- [x] `format.bat decompiler` converted the cleaned two-line signature/body sequence into the requested signature-plus-brace layout.

### Reviewed Areas With No Findings

- [x] Updated source function formatting, C++ raw-string test fixtures, script reporting, and relative README link.
- [x] No function implementation bodies or test expectations remain changed by the initial raw-string over-match.

### Validation

- [x] Final script dry run: zero remaining candidates.
- [x] `format.bat decompiler`: passed.
- [x] `build.bat decompiler`: 7/7 passed.
- [x] Final `build.bat all`: 56/56 passed.
- [x] `git diff HEAD --check`: passed.

### Unresolved Questions And Residual Risks

- [x] No cleanup-specific issue remains. The script's raw-string exclusion is covered by its dry-run inventory and preserved golden test strings.

### Final Follow-Up Decision

- [x] No critical/high/medium/low findings require remediation for this follow-up.
