# Test Coverage Review: services/decompiler/tests

## Review Metadata

- [x] **Scope:** services/decompiler/tests, its CMake registration, test sources, fixtures, and the architecture commits 778c5d87ad and 3c123d1fda.
- [x] **Date:** 2026-09-16.
- [x] **Reviewer:** Kilo, independent test-coverage review.
- [x] **Assumptions:** Existing green tests are regression coverage, not proof of complete architecture behavior. Generated `build` directories are excluded.

## Inventory

- [x] Existing files: CMakeLists.txt, decompiler_architecture_tests.cppm, decompiler_datatests.cppm, decompiler_tests.cppm, metadata_provider_tests.cppm, native_circlerange_tests.cppm, native_funcproto_tests.cppm, native_marshal_tests.cppm, native_paramstore_tests.cppm, native_scalar_tests.cppm, native_type_tests.cppm, provider_contract_tests.cppm, README.md.
- [x] CMake registration and nearby target ownership inspected.

## Findings: Critical

### No findings

No missing test was classified as critical in this directory. Runtime lifetime gaps are tracked in the root report.

## Findings: High

### No high-severity test gap identified

## Findings: Medium

### TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001: Important contract coverage is missing

- [x] **Status:** Superseded by the evidence-based reassessment dated 2026-09-27 below. This broad item is no longer tracked separately; its generic cancellation/persistence/replay recommendations were not tied to contracts owned by `Decompiler`, and the concrete gaps are recorded under stable findings below.
- **Affected component:** services/decompiler/tests.
- **Source references:** decompiler_architecture_tests.cppm, decompiler_datatests.cppm, decompiler_tests.cppm, metadata_provider_tests.cppm, native_circlerange_tests.cppm, native_funcproto_tests.cppm, native_marshal_tests.cppm, native_paramstore_tests.cppm, native_scalar_tests.cppm, native_type_tests.cppm, provider_contract_tests.cppm. CMake registration is in `../CMakeLists.txt` where present.
- **Technical evidence:** Current tests primarily cover successful fixture behavior or narrow synthetic cases, without proving the component contract through invalid input, failure, cancellation, persistence, replay, or alternate resources.
- **Expected behavior:** The suite proves the component contract through valid, invalid, failure, and runtime-composed cases.
- **Actual behavior:** Current tests primarily cover successful fixture behavior or narrow synthetic cases, without proving the component contract through invalid input, failure, cancellation, persistence, replay, or alternate resources.
- **Impact:** Important regressions can pass the focused suite.
- **Failure scenario:** A future change breaks the listed contract while preserving current happy-path fixtures.
- **Root cause:** Coverage was migrated around the successful path without the required failure/contract scenarios.
- **Recommended fix:** Add the required tests below to a deterministic CTest target.
- **Regression risks:** New fixtures and fault injection must remain deterministic and CI-safe.
- **Relevant validation:** Full CTest currently passes 49/49, but does not exercise this gap.

#### Historical recommendations, reassessed

- [x] Generic invalid-input/error coverage was narrowed to the provider-validation finding below, which identifies the untested validation classes.
- [x] Cancellation is not exposed by the `Decompiler` API, so no cancellation test is proposed for this component.
- [x] Persistence and durable replay are not owned by this decompiler module; test those contracts at their owning service or storage boundary if they are introduced.

## Findings: Low

### No low-severity test gap identified

## Verified Strengths

- [x] Existing test sources and fixtures remain available in this directory.
- [x] CMake/CTest ownership was inspected.
- [x] Full CTest currently reports 49/49 passing tests.

## Reviewed Areas With No Findings

- [x] Existing successful-path assertions.
- [x] Existing fixture path ownership.
- [x] Existing CMake/CTest registration where present.

## Validation Results

- [x] Test source and CMake registration inspected.
- [x] `ctest --test-dir build --output-on-failure`: 49/49 passed.
- [x] `git diff --check`: passed for implementation commits.
- [ ] No tests were added by this review.

## Unresolved Questions And Residual Risks

- [ ] Required tests above must be assigned to deterministic CTest targets and fixture owners.
- [ ] Cross-directory integration gaps may require shared fake services and fault-injection helpers.

## Follow-Up Decision (Reassessed 2026-09-27)

- [x] The generic recommendations above were replaced with the scoped findings in the reassessment below.
- [x] This report requests prioritization only; no test implementation was performed as part of the review.

## Test Review Addendum: x86-64 Fastcall Regression Coverage (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: review the two new x86-64 calling-convention and register-name regression cases and their CTest target ownership.
- [x] Reviewed diff: the uncommitted task diff in [`decompiler_tests.cppm`](decompiler_tests.cppm#L297), against the current checkout base; no commit was created.
- [x] Date/reviewer: 2026-09-26, Kilo Code, self-review.
- [x] Assumptions: the compiled x86-64 Sleigh fixture uses R8 at register offset `0x80`; generated source should expose a declared third fastcall argument as `param_3`.
- [x] Source inspection: new tests, their shared metadata/architecture builders, and registration in [`CMakeLists.txt`](CMakeLists.txt) were inspected.
- [x] Validation status recorded below.
- [x] Areas not inspected: SysV calling-convention behavior, floating-point x64 arguments, and 32-bit fastcall; they are outside the current test scope.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings in this test diff. Historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` remains open for broad component-contract coverage and is unrelated to these ABI regressions.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] No findings introduced by these regression tests require remediation.
- [x] Historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` was not changed or reclassified by this focused review.

### Verified Strengths

- [x] The fastcall test uses real machine bytes `42 8d 04 02 c3`, provider metadata with three parameters lacking explicit storage, and asserts that the third register value appears in the body expression.
- [x] The name test proves an unmodeled R8 input emits `in_R8` and rejects the long raw-offset form.
- [x] Both tests carry scenario comments explaining the ABI contract under test and run in the existing `decompiler_tests` target.

### Reviewed Areas With No Findings

- [x] Test setup and ownership of the sparse memory and Sleigh provider remain local to each case.
- [x] Assertions check body-level usage, not only the presence of `param_3` in the function declaration.
- [x] No fixture files, external binaries, or machine-specific paths were added.

### Validation Results

- [x] `build.bat decompiler`: passed; the existing `decompiler_tests` executable ran all 161 cases.
- [x] `decompiler_tests.exe --gtest_filter=DecompilerExamples.X64*`: both new tests passed, 2/2.
- [x] Focused CTest selection: all seven decompiler checks passed.
- [x] Formatting completed through `format.bat decompiler`; `git diff --check` reported no whitespace errors.

### Unresolved Questions And Residual Risks

- [x] No questions block the added tests.
- [x] The tests intentionally cover the synthetic Windows-style x64 integer-register convention only; ABI cases outside this scope remain documented limitations.
- [x] The historical medium-severity suite-coverage finding remains open and is not addressed by this change.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this focused test review are proposed for remediation.

## Review: Decompiler Module Refactor Test Changes

### Scope Confirmation

- [x] Reviewed the test changes against base commit `11c929a9e1d676e9747a948f5771fc5a593da6df` on branch `re/refactor-decompiler-20260923`, including staged and unstaged test files.
- [x] Scope is the new CPool XML round-trip case and the updated CircleRange implementation-source reference.
- [x] **Date:** 2026-09-23.
- [x] **Reviewer:** Kilo Code, self-review of the refactor regression tests.
- [x] **Assumptions:** Native type tests run in the existing registered decompiler test executable; the fresh test architecture supplies initialized type/marshal registries.
- [x] **Areas not inspected:** Unmodified provider/frontend tests and original Ghidra unit tests were not part of this refactor test diff.

### Source Inspection

- [x] Inspected [`native_type_tests.cppm`](native_type_tests.cppm) and [`native_circlerange_tests.cppm`](native_circlerange_tests.cppm), plus the test CMake registration in [`CMakeLists.txt`](CMakeLists.txt).
- [x] The CPool test covers reference/tag/token/type round-trip, zero-valued/default flags, and duplicate-reference rejection using a real `TypeFactory`.
- [x] The CircleRange comment now links ownership to `interface_analysis.cppm` and OpBehavior to `interface_pcode.cppm`.

### Critical

- [x] No findings.

### High

- [x] No findings.

### Medium

- [x] No new finding in the current test diff. Historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` remains open for broader component failure/cancellation/durability contracts.

### Low

- [x] No findings.

### Finding Remediation Status

- [x] No findings were introduced by these test changes; the historical coverage finding above was not in scope for this implementation.

### Verified Strengths

- [x] The CPool test exercises the newly co-located encode/decode methods through the public `ConstantPoolInternal` API.
- [x] The duplicate key assertion exercises the existing `LowlevelError` contract instead of only checking serialized output.

### Reviewed Areas With No Findings

- [x] Test naming, setup lifetime, public API usage, assertion specificity, and English scenario comments.
- [x] CTest ownership remains in the existing native type test target; no new fixture or target was required.

### Validation

- [x] Final `build.bat decompiler`: 7/7 tests passed, including the new test.
- [x] Final `build.bat all`: 56/56 CTest entries passed.

### Unresolved Questions And Residual Risks

- [x] Direct tests remain absent for ValueSetSolver, TypeCode prototype decoding, switch printing/structuring, and universal action registration; the full end-to-end suite passes but does not replace those targeted assertions.
- [x] Historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` remains open and separate from this refactor.

### Final Follow-Up Decision

- [x] No test finding from this refactor requires remediation. Broader coverage work should be handled as a separate scoped change.

## Test Review Addendum: Markdown Golden Function Report (2026-09-30)

### Review Metadata and Scope

- [x] Scope confirmed: review the uncommitted changes in `services/decompiler/tests`, the decompiler test CMake registration and current test documentation, the renamed real-function fixture suite, the new report generator, and the generated golden report.
- [x] Reviewed diff: working-tree changes against base commit `43f1e14` on branch `re/markdown-decompiler-reports`; no commit was created.
- [x] Date/reviewer: 2026-09-30, Codex, implementation self-review.
- [x] Assumptions: all eleven `ExampleN...EndToEnd` cases are complete bounded function-byte fixtures; the golden report is intended to compare the full emitted decompiler evidence.
- [x] Scope confirmation, source inspection, test inspection, and validation status are recorded in this addendum.
- [x] Areas not inspected: the original whole binaries from which the embedded machine-code fixtures were taken were not reopened. clang-tidy could not inspect C++ module consumers compiled with MSVC `.ifc` files.

### Source and Test Inspection

- [x] Inspected the renamed [`decompiler_integration_tests.cppm`](decompiler_integration_tests.cppm), [`decompiler_report_generator.cppm`](decompiler_report_generator.cppm), [`CMakeLists.txt`](CMakeLists.txt), [`README.md`](README.md), and [`reports/RealBinaryDecompilerExamples.md`](reports/RealBinaryDecompilerExamples.md).
- [x] Confirmed that all eleven full-function examples submit bytes, provider metadata, and decompilation results to the collector; the unrelated frontend, ABI, Sleigh, and XML tests retain their focused assertions.
- [x] Confirmed that the generator registers one complete-text `EXPECT_EQ` at global environment teardown and skips only when a filtered run omits one or more of the eleven report cases.
- [x] Confirmed that process-owned address fields are normalized while the report retains the exact input byte stream and SLEIGH low-P-Code output.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings in this diff. The historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` coverage item elsewhere in this report is unchanged and outside this report-generator review.

#### low

- [x] No confirmed findings.

### Finding Remediation Status

- [x] No critical, high, medium, or low finding from this diff requires remediation.
- [x] The historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` was not changed or reclassified.

### Verified Strengths

- [x] The generated report contains all eleven cases with input bytes, decoded instruction listing, low P-Code, CFG and SSA graphs, injected metadata, C output, data flow, signature facts, debugger anchors, AST, and markup provenance.
- [x] Two consecutive 1,316,438-byte reports matched byte-for-byte before the final golden refresh; the final golden comparison passes in the focused run.
- [x] Case ordering is numeric by example number, and operation/Varnode/provenance inventories have deterministic order.
- [x] The final module change adds no dependencies, environment variables, or test target; the existing decompiler test target owns the report.

### Reviewed Areas With No Findings

- [x] CMake source registration and generated/golden path definitions.
- [x] Full-function fixture capture and Google Test teardown comparison.
- [x] Markdown table escaping, code fences, report normalization, and repeated-output stability.
- [x] Provider-input projection, CFG edge/table output, structured operation/Varnode edges, and Clang/debug provenance fields.
- [x] English comments on newly added functions and classes; formatter output; test documentation and renamed-source links.

### Validation Results

- [x] `build.bat decompiler --gtest_filter=DecompilerExamples.*EndToEnd`: 11 full-function cases passed and complete report matched the golden.
- [x] `build.bat decompiler`: all 6 registered decompiler CTest targets passed.
- [x] Final `build.bat all`: all 56/56 CTest tests passed in 363.40 seconds; `recode_runtime_rpc_tests` took 358.49 seconds.
- [x] `format.bat decompiler`: passed after the final source edits.
- [x] `tidy.bat decompiler --check`: exited 0; the wrapper skipped all 130 MSVC module consumers and processed no source files.
- [x] `git diff --check`: passed after the final addendum and line-ending normalization.

### Unresolved Questions and Residual Risks

- [x] No unresolved question blocks this report change.
- [x] Residual risk: native `const` varnodes in a high process-address range are treated as process-owned object addresses by [`is_native_object_location`](decompiler_report_generator.cppm). The current fixtures confirm those values vary between processes, but a future fixture with a genuine large integer in that range could receive a `native_object_N` label in the High P-Code view; its exact input bytes and low P-Code remain intact.
- [x] Residual risk: the complete golden is about 1.3 MB and its Mermaid graphs are large; consumers with restrictive Markdown/Mermaid renderers may need to inspect the source text or generated report outside the inline preview.
- [x] clang-tidy source inspection is limited by the current MSVC IFC incompatibility noted above.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation. The historical medium-severity suite-coverage item remains separate and unchanged.

## Test Review Addendum: Windows x64 Convention Resolution (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: inspect the strengthened fastcall/R8 regression and the new table-driven test for every convention currently offered by the frontend.
- [x] Reviewed diff: working-tree changes against `44007c015e71b9a43ceb99fabd2a8f57e971b18a` on `main`; no commit was created.
- [x] Date/reviewer: 2026-09-26, Kilo Code, implementation self-review.
- [x] Assumptions: test architecture is the synthetic Windows x64 RCX/RDX/R8/R9 model; every convention accepted by its compiler spec must not be reported as unknown.
- [x] Source inspection: [`decompiler_tests.cppm`](decompiler_tests.cppm#L297) and target registration in [`CMakeLists.txt`](CMakeLists.txt) were inspected.
- [x] Test setup inspection: compiled x86-64 SLA, sparse memory, provider prototype metadata, and C output assertions were inspected.
- [x] Validation status recorded below.
- [x] Areas not inspected: actual project-session persistence and live RPC; this test validates the native consumer boundary directly.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No new medium finding in this test diff. Historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` above remains open for broad component contract coverage and is unrelated to these focused ABI regressions.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] No finding introduced by these tests requires remediation.
- [x] Historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` was not changed or reclassified.

### Verified Strengths

- [x] The existing `X64FastcallUsesR8ForThirdParameter` now rejects the exact user-visible `WARNING: Unknown calling convention: __fastcall` while retaining the body-level `param_2 + param_3` assertion.
- [x] The convention loop tests `default`, `__cdecl`, `__fastcall`, `__stdcall`, and `__thiscall` through actual native decompilation and checks that none emits an unknown-model warning.
- [x] Existing readable `in_R8` fallback coverage remains in the same focused x64 test selection.

### Reviewed Areas With No Findings

- [x] Each convention iteration uses independent sparse memory, Sleigh provider, architecture, metadata, and decompiler lifetime.
- [x] The loop's return-address spacing prevents fixtures from overlapping.
- [x] The test remains in the existing registered `decompiler_tests` target and adds no external fixtures.
- [x] Each new/modified test has a scenario comment explaining its contract.

### Validation Results

- [x] `build.bat decompiler`: all 7 focused CTest targets passed.
- [x] `decompiler_tests.exe --gtest_filter=DecompilerExamples.X64*`: 3/3 passed, including both new/strengthened assertions.
- [x] `format.bat decompiler`: completed successfully.
- [x] `git diff --check`: passed.

### Unresolved Questions And Residual Risks

- [x] No unresolved test question blocks the implementation.
- [x] The test confirms model recognition for `__thiscall`, not the original Ghidra model's distinct `thisbeforeretpointer` semantics; the implementation port document explicitly marks this as a limitation.
- [x] Historical broad suite-coverage finding `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` remains open and is not addressed by this focused change.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this focused test diff are proposed for remediation.

## Test Review Addendum: Upstream XML Case Coverage Audit (2026-09-26)

### Review Metadata and Scope

- [x] Scope confirmed: compare the new original-byte regressions and the current XML manifest/map in [`decompiler_datatests.cppm`](decompiler_datatests.cppm#L649) against high-count original XML fixtures.
- [x] Reviewed diff: working-tree changes against base commit `fe951c10f27d4fb427f60f74fda3cea3d31c6734`; no commit was created.
- [x] Date/reviewer: 2026-09-26, Codex, implementation self-review.
- [x] Assumptions: every XML `<stringmatch>` is an individual expected outcome; a semantic test may cover a subset, but the file-level manifest must not imply that one small case covers the rest of a fixture without saying so.
- [x] Source inspection: the new `bitfields.xml`, `divopt.xml`, and `modulo.xml` byte fixtures, assertions, manifest entries, and executable mappings were inspected.
- [x] Test inspection: the existing union and switch tests were compared with their original XML assertion and symbol counts.
- [x] Validation status recorded below.
- [x] Areas not inspected assertion-by-assertion: the remaining XML files outside the high-yield cases listed here; their file names and manifest statuses were inventoried.
## Self-Review Addendum: Complete Debug Instruction Mapping Regression (2026-09-27 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed the current task diff in [`provenance_mapping_tests.cppm`](provenance_mapping_tests.cppm), including the x86-64 global read-modify-write fixture, instruction coverage helper, and the optimized-away load assertion.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Reviewed diff: the current uncommitted task diff relative to `HEAD` in the isolated `re/debugger` worktree.
- [x] Source inspection: checked the raw instruction bytes, entry-relative offsets, mapping kinds, source statement identity, and unchanged exact provenance assertion.
- [x] Test inspection: verified the helper asserts unique mapping per decoded instruction, instruction length, and valid source-statement anchor.
- [x] Validation status: final `build.bat decompiler` passed all seven registered CTest targets.
- [x] Areas not inspected: all previously listed broad component-contract test gaps remain outside this focused regression.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

### DATATEST-MEDIUM-001: High-count union and switch XML fixtures were represented by narrow synthetic tests

- [x] **Remediation status:** Resolved on 2026-09-26 by adding original-byte tests for both fixture families; see the exact fixture coverage addendum below.
- **Affected component:** `services/decompiler/tests` XML datatest coverage manifest and executable test map.
- **Source references:** [`OriginalUnionDatatypeFunctionsCoverXmlCases`](decompiler_datatests.cppm#L2088), [`OriginalSwitchMaskFunctionsMatchXml`](decompiler_datatests.cppm#L3479), the separate synthetic [`ProviderUnionFieldSelection`](decompiler_datatests.cppm#L1756), and the original XML sources `Ghidra/Features/Decompiler/src/decompile/datatests/union_datatype.xml` and `Ghidra/Features/Decompiler/src/decompile/datatests/switchmask.xml` under `GHIDRA_SOURCE_DIR`.
- **Technical evidence:** At the prior review, `union_datatype.xml`'s 33 `<stringmatch>` checks across 13 functions had only a two-byte synthetic union-field test, and `switchmask.xml`'s 30 checks across two functions had only separate synthetic four-case and seven-case switches. The follow-up embeds both union chunks and all three switch chunks, restores provider types, symbols and flow metadata, and asserts counterparts for all 33 union matches and all 30 switch matches.
- **Expected behavior:** Manifest coverage should distinguish a partial semantic example from complete coverage of an XML fixture, and important original outcomes should have executable assertions against representative original bytes.
- **Actual behavior:** The new tests decompile the embedded upstream byte ranges in memory and exercise all 13 union functions, both switch functions, all 26 switch cases, and the no-default behavior. The initial `process` case #27 mismatch was traced to extra return-storage metadata in the test fixture and is resolved under `DATATEST-MEDIUM-002` below.
- **Impact:** The specific original-image union and switch gaps identified by this finding are covered by executable assertions now.
- **Reproduction or failure scenario:** Changes to the original function behavior, case tables, branch results, or union expressions can be caught by the new original-image tests.
- **Root cause:** `DatatestManifestEntry::ported` is file-level and `portable_datatest_coverage` records test names but not the XML functions or `<stringmatch>` cases those tests cover.
- **Recommended fix:** Completed: embedded original byte ranges and assertions, and updated the manifest to map each XML file to the original-image test.
- **Regression risks:** Provider type layout and switch-table target addresses must remain aligned with the source XML; an exact-byte comparison verified the current fixture ranges.
- **Relevant tests or validation:** `OriginalUnionDatatypeFunctionsCoverXmlCases`, `OriginalSwitchMaskFunctionsMatchXml`, the manifest mapping, exact-byte comparison, and final `build.bat decompiler` CTest run (7/7 targets passed).

#### low

- [x] No findings.

### Finding Remediation Status

- [x] `DATATEST-MEDIUM-001` is resolved by the original-image fixtures; `DATATEST-MEDIUM-002` was resolved by making the `process` provider metadata match the XML ABI declaration.
- [x] No critical or high findings require remediation.

### Verified Strengths

- [x] The new `OriginalBitfieldsCoverAllXmlFunctions` test runs all eight original bitfield functions and preserves the prior synthetic provider-boundary test separately.
- [x] Four exact `divopt.xml` functions now assert all 68 original division/modulo cases.
- [x] The exact `modulo.xml` function now asserts all 40 signed/unsigned constant-modulo and mask cases.
- [x] The executable map now supports several test names for one multi-function XML file and rejects duplicate `(file, test)` pairs.
- [x] Byte-range comparisons against the upstream XML passed for every newly embedded fixture.
- [x] `union_datatype.xml` now exercises all 13 original functions and has counterpart assertions for all 33 source checks.
- [x] `switchmask.xml` now exercises both original functions and all 26 case bodies, with a total case count and no-default assertion.

### Reviewed Areas With No Findings

- [x] New test comments describe original-byte provenance and expected behavior.
- [x] The focused CTest target remains registered through the existing `decompiler_tests` target; no CMake changes were needed.
- [x] Test setup uses provider metadata and embedded memory rather than loading external project databases at runtime.

### Validation Results

- [x] `build.bat decompiler`: final run passed 7/7 registered targets; the `decompiler_tests` executable passed all 170 cases.
- [x] Selected new XML regressions: 6/6 passed in 6.786 seconds of GoogleTest time.
- [x] `format.bat decompiler`: passed.
- [x] `git diff --check`: passed.
- [x] `tidy.bat decompiler --check`: exited successfully but processed 0 files and skipped 128 MSVC module consumers.

### Unresolved Questions

- [x] No implementation question blocks the tests added in this change.
- [ ] The exact function-by-function coverage status for the rest of the 89-file XML corpus remains to be established.

### Residual Risks

- [x] Other XML files with multiple functions or many `<stringmatch>` assertions may still have partial mappings; the 89-file upstream corpus is not claimed as exhaustive.
- [x] The earlier union active-member mismatch in `process` case #27 was resolved under `DATATEST-MEDIUM-002`; other XML files may still have partial mappings.
- [x] A full-project `NEW\build.bat all` run was not performed; the focused decompiler build and tests passed.
- [x] clang-tidy could not analyze MSVC module consumers with `.ifc` files.

### Final Follow-Up Decision

- [x] Close `DATATEST-MEDIUM-001` for these two fixture files while leaving the remainder of the XML corpus explicitly partial.
- [x] No critical, high, or medium findings remain open in this addendum; no further remediation offer is pending.

## Test Review Addendum: Corrected union process fixture metadata (2026-09-27)

### Review Metadata and Scope

- [x] Scope confirmed: the original union_datatype.xml process case #27 regression, its embedded bytes, provider prototype metadata, and the OriginalUnionDatatypeFunctionsCoverXmlCases assertions.
- [x] Reviewed diff: working-tree changes on branch re/worker-1 against the prior fixture-only state; no commit was created.
- [x] Date/reviewer: 2026-09-27 UTC, Codex, implementation self-review.
- [x] Assumptions: XML is a development-time source. The test embeds machine bytes and models the XML parse line extern declaration without reading the XML at runtime.
- [x] Source inspection: decompiler_datatests.cppm provider metadata and process assertions were compared with union_datatype.xml; FuncProto::updateOutputTypes in ../../src/fspec.cppm was inspected to understand why output typing affected union scoring.
- [x] Test inspection: all 33 union outcomes remain covered; case #27 now requires ptr->b->bIntField, and the default longField branch requires the XML int4 interpretation.
- [x] Validation status recorded below.
- [x] Areas not inspected: the remaining high-count and multi-function XML files outside the already reviewed union, switch, bitfield, divopt, and modulo fixtures.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

### DATATEST-MEDIUM-001: High-count union and switch XML fixtures were represented by narrow synthetic tests

- [x] Remediation status: Resolved. Exact source-byte tests replay all 13 union functions and both switch functions; assertions cover all 33 union outcomes and all 30 switch outcomes.
- Severity: medium.
- Affected component: Decompiler XML datatest coverage manifest and executable test map.
- Source references: OriginalUnionDatatypeFunctionsCoverXmlCases in decompiler_datatests.cppm, OriginalSwitchMaskFunctionsMatchXml in decompiler_datatests.cppm, and the upstream union_datatype.xml and switchmask.xml sources under GHIDRA_SOURCE_DIR.
- Technical evidence: Before the original-image tests, the 33 union checks across 13 functions and 30 switch checks across two functions were represented only by narrow synthetic examples. The tests now embed the source byte ranges and provider metadata and check the original outcomes.
- Expected behavior: Important original cases should have executable regression assertions against the original bytes, with manifest coverage reflecting what the tests exercise.
- Actual behavior: The embedded original images are decompiled in memory and the expected function and case behavior is asserted; no runtime XML dependency was added.
- Impact: Changes to these original union and switch paths can now fail the owning decompiler test target.
- Reproduction or failure scenario: Run build.bat decompiler; the owning decompiler_tests target executes both original-image cases and the manifest check.
- Root cause: The previous file-level coverage mapping treated small synthetic examples as sufficient for large upstream fixtures.
- Recommended fix: Resolved by adding exact-byte images, source-derived provider metadata, per-case assertions, and manifest mappings.
- Regression risks: Provider layouts and switch-table targets must remain aligned with the XML; the embedded byte ranges were compared with the source fixture.
- Relevant tests or validation: OriginalUnionDatatypeFunctionsCoverXmlCases, OriginalSwitchMaskFunctionsMatchXml, manifest coverage checks, exact-byte comparison, and the final focused decompiler build.

### DATATEST-MEDIUM-002: Original process case #27 selected an overlapping union member

- [x] Remediation status: Resolved. The provider metadata now follows the XML prototype declaration, and the regression assertion requires the expected member.
- Severity: medium.
- Affected component: Test fixture metadata for union member selection in process; no decompiler runtime source was changed.
- Source references: original_union_metadata in decompiler_datatests.cppm, the process prototype entry at decompiler_datatests.cppm:2015, exact assertions at decompiler_datatests.cppm:2212-2213, upstream union_datatype.xml parse line extern int4 process(optionunion *ptr,int4 type);, and FuncProto::updateOutputTypes in ../../src/fspec.cppm.
- Technical evidence: The XML declares process with parse line extern and does not map an explicit return register. The test had used the shared integer_return helper, adding explicit register:0/4 return storage. That size-locked output could be replaced by inferred xunknown4 during native output-type recovery; the resolver then scored the overlapping structa pointer and structb pointer candidates equally for the branch. Leaving return storage unset lets the ABI model supply it, matching the XML setup and preserving the integer evidence used for member selection.
- Expected behavior: For selector value 3, generated C should read ptr->b->bIntField; the default branch should interpret longField as int4.
- Actual behavior: With the corrected XML-equivalent prototype metadata, both expressions are asserted exactly and the original union test passes.
- Impact: The earlier discrepancy was caused by the test's extra ABI metadata, which made it an inaccurate replay of the source XML; it did not demonstrate a confirmed defect in ScoreUnionFields.
- Reproduction or failure scenario: Before correction, run OriginalUnionDatatypeFunctionsCoverXmlCases with explicit return-storage mapping: the type == 3 branch emitted aFloatField. With the XML-equivalent metadata, the exact bIntField assertion passes.
- Root cause: The test fixture added custom return storage that the XML does not specify. The resulting size-lock behavior changed the type evidence available during union scoring.
- Recommended fix: Resolved by constructing the process prototype with return type int4, no explicit return storage, and the source ABI model; the test now rejects the previous fallback.
- Regression risks: If the architecture's default return convention changes, this test may expose that ABI mismatch. The exact process assertion and the other 32 union outcomes guard the fixture behavior.
- Relevant tests or validation: OriginalUnionDatatypeFunctionsCoverXmlCases passed within the final build.bat decompiler run: 7/7 CTest targets and 170/170 GoogleTests in decompiler_tests.

#### low

- [x] No findings.

### Finding Remediation Status

- [x] DATATEST-MEDIUM-001 resolved by exact original union and switch fixture tests.
- [x] DATATEST-MEDIUM-002 resolved by correcting the process return-storage metadata and requiring the XML-expected member.
- [x] No critical or high findings require remediation.

### Verified Strengths

- [x] Original machine bytes remain embedded in C++ raw strings; tests do not read XML files at runtime.
- [x] The process prototype now mirrors the source declaration's default ABI return location.
- [x] Case #27 and the default longField branch have exact semantic assertions.
- [x] Existing synthetic ProviderUnionFieldSelection remains a separate provider-boundary test.

### Reviewed Areas With No Findings

- [x] ScoreUnionFields scoring source was unchanged; the mismatch came from test metadata that differed from the XML.
- [x] Original byte chunks, function addresses, and manifest mappings remain unchanged.
- [x] No CMake target or external runtime data dependency was added.

### Validation Results

- [x] Final build.bat decompiler: passed all 7 registered CTest targets; the decompiler_tests executable passed all 170 cases.
- [x] format.bat decompiler: passed after the final test edit.
- [x] tidy.bat decompiler --check: exit 0; clang-tidy processed 0 files and skipped 128 MSVC module consumers because their .ifc files cannot be parsed.
- [x] git diff --check: passed.
- [x] No full-project build.bat all run was performed; the edits are confined to the decompiler test fixture, so the focused module workflow was used.

### Unresolved Questions

- [x] No unresolved question remains for DATATEST-MEDIUM-002.
- [ ] The exact function-by-function coverage status for the remaining upstream XML corpus remains to be established.

### Residual Risks

- [x] Other XML files may still have partial mappings; this task does not claim exhaustive coverage of the 89-file corpus.
- [x] Static analysis could not inspect MSVC module consumers because their .ifc files are unsupported by the configured clang-tidy workflow.

### Final Follow-Up Decision

- [x] Close DATATEST-MEDIUM-001 and DATATEST-MEDIUM-002 as resolved.
- [x] No critical or high findings, and no open DATATEST medium findings remain within this XML-review scope. The earlier generic suite-contract finding is superseded by the evidence-backed reassessment below.

## Decompiler Test Coverage Reassessment (2026-09-27)

### Review Metadata and Scope

- [x] **Scope confirmed:** Reassess `services/decompiler/tests`, its CTest registrations, the provider validation boundary, the optional signature-generation path, architecture smoke coverage, and the XML datatest manifest. The goal is to identify important missing regression tests, not to require mechanical one-to-one cloning of every Ghidra test.
- [x] **Prioritized report:** The concise test recommendations are in [`TEST_COVERAGE_REASSESSMENT.md`](TEST_COVERAGE_REASSESSMENT.md).
- [x] **Reviewed commit/diff:** Commit `a2738b5a7146eecf0b286888008834d75c32e60c`; the working tree contained no source changes when this reassessment began.
- [x] **Date/reviewer:** 2026-09-27, Codex.
- [x] **Assumptions:** Provider contracts and architecture families exposed by the public decompiler API are intended behavior. XML-only commands and database setup are not automatically considered required until equivalent behavior is supported by the provider boundary.
- [x] **Test inspection:** Inventoried the registered targets and GoogleTest cases in the test modules; inspected the provider contract, architecture smoke, signature references, and datatest manifest cases cited below.
- [x] **Source inspection:** Inspected provider validation in [`decompiler_impl.cppm`](../src/decompiler_impl.cppm#L63), the public signature fields in [`decompiler.cppm`](../src/decompiler.cppm#L527), signature execution in [`decompiler_impl.cppm`](../src/decompiler_impl.cppm#L2743), and the native [`signature.cppm`](../src/signature.cppm#L228).
- [x] **Validation status:** Read-only source/test inventory and `git diff --check` after report edits. No build or tests were run because this task changes only review documentation and requests a coverage assessment.
- [x] **Areas not inspected:** The full implementation of every native decompiler algorithm was not line-reviewed; the 89 XML files were counted and their manifest statuses inspected, but their individual commands and every `<stringmatch>` were not all re-audited assertion by assertion. No compiler coverage instrumentation was run.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

### DECOMPILER-TEST-MEDIUM-001: Provider validation has only one malformed-arity regression case

- [ ] **Remediation status:** Open; add focused provider-boundary tests before substantially extending opcode or storage conversion rules.
- **Severity:** medium.
- **Affected component:** `Decompiler` provider input validation before native p-code emission.
- **Source references:** [`validate_storage` and `validate_instruction`](../src/decompiler_impl.cppm#L63), [`validate_provider_pcode_arity`](../src/decompiler_impl.cppm#L164), the single malformed-arity test in [`provider_contract_tests.cppm`](provider_contract_tests.cppm#L98), and existing frontend error tests in [`decompiler_tests.cppm`](decompiler_tests.cppm#L46), [`decompiler_tests.cppm`](decompiler_tests.cppm#L148), and [`decompiler_tests.cppm`](decompiler_tests.cppm#L160).
- **Technical evidence:** The frontend validates empty/zero-sized and overflowing storage, address-space bounds, instruction ranges, invalid opcodes, and exact/minimum input counts for many p-code opcode families. Current negative tests cover invalid function range, instruction address overflow, an invalid opcode, and one `BRANCH` with zero inputs. They do not pin the other arity classes or malformed storage cases; the `LOAD`/`STORE` compatibility forms also have no malformed-input assertion.
- **Expected behavior:** Malformed provider records from each distinct validation class are rejected before native emission with a stable, useful diagnostic; valid canonical and legacy memory operands remain accepted.
- **Actual behavior:** The implementation contains the guards, but the regression suite directly exercises only the empty-input `BRANCH` arity guard among those p-code arity checks.
- **Impact:** A regression in an untested guard could pass the suite and expose the native emitter to undersized operands, invalid storage, or wrapped address ranges. No current runtime defect was confirmed.
- **Reproduction or failure scenario:** Change or remove one `validate_provider_pcode_arity` case—for example a binary operation, variable-tail operation, or `LOAD`/`STORE` selector form—while leaving the `BRANCH` case intact; the present negative tests have no assertion for that class.
- **Root cause:** The initial regression test protects the particular out-of-bounds `BRANCH` failure that motivated the boundary check, but the test set did not grow with the validator's wider rules.
- **Recommended fix:** Add table-driven boundary tests for representative exact, minimum/variable-tail, and memory-selector arity rules, plus zero-size, unknown-space, and address-range overflow storage. Assert the provider-facing error and that malformed input never reaches native analysis. Keep expected arities tied to the public p-code contract rather than deriving expected values from the implementation under test.
- **Regression risks:** A test table that duplicates the validator's switch verbatim can mirror the same mistake; use explicit contract cases and include accepted neighboring inputs to avoid over-restricting valid providers.
- **Relevant tests or validation:** Existing `ProviderContract.RejectsMalformedPcodeArityBeforeNativeEmission`; no tests were executed in this review.

### DECOMPILER-TEST-MEDIUM-002: Real non-x86 instruction bytes do not run through native decompilation

- [ ] **Remediation status:** Open; add at least one complete real-instruction end-to-end case for a supported non-x86 target.
- **Severity:** medium.
- **Affected component:** Architecture-specific provider integration with native flow, SSA, and C output.
- **Source references:** [`architecture_cases`](decompiler_architecture_tests.cppm#L201), [`ArchitectureProviders.DecodesLocalSlas`](decompiler_architecture_tests.cppm#L294), all end-to-end example construction in [`decompiler_tests.cppm`](decompiler_tests.cppm#L170), and the processor ABI cases in [`native_paramstore_tests.cppm`](native_paramstore_tests.cppm#L855).
- **Technical evidence:** The local architecture test decodes actual ARM32 and x86-32 instructions, then checks that a `Decompiler` can be constructed; it does not call `decompile`. The multi-step example fixtures use `x86-64.sla`. MIPS, PPC, and AArch64 have useful native parameter-storage tests, but those tests do not run a real instruction through the complete native analysis pipeline.
- **Expected behavior:** At least one real non-x86 function body should pass from the project-owned SLA through provider p-code materialization, native control-flow/SSA analysis, and rendered output, with architecture-relevant register, return, and memory behavior asserted.
- **Actual behavior:** Non-x86 decoding is a smoke check and multi-architecture ABI coverage stops at parameter storage; the full function-level path is only exercised with x86-64 fixtures.
- **Impact:** A change to architecture register mapping, instruction flow, endian handling, or return-value recovery could leave the decoder smoke and isolated ABI tests green while breaking actual lifting on that target.
- **Reproduction or failure scenario:** Introduce a mismatch in the ARM register or return mapping that still decodes the current `mov` and permits `Decompiler` construction; `ArchitectureProviders.DecodesLocalSlas` does not perform analysis or assert generated semantics.
- **Root cause:** The architecture test was designed as a provider construction/decode inventory, while full semantic examples were authored around one x86-64 SLA fixture.
- **Recommended fix:** Extend the ARM32 local-SLA fixture with a bounded function that returns a known constant and assert its p-code plus native result. Add AArch64 end-to-end coverage when a project-owned compiled AArch64 SLA fixture is available; keep the existing MIPS/PPC ABI tests as separate lower-level coverage.
- **Regression risks:** Exact output can vary with calling-convention metadata; assert the return/register semantics and meaningful C result rather than unrelated formatting.
- **Relevant tests or validation:** `ArchitectureProviders.DecodesLocalSlas`, `DecompilerExamples.*`, and `NativeParamStore.{Ppc64BigEndian,Mips32BigEndian,Aarch64Cdecl}`; no tests were executed in this review.

### DECOMPILER-TEST-MEDIUM-003: Signature generation is an untested public analysis branch

- [ ] **Remediation status:** Open; add a reference-backed signature test if signature output remains a supported result contract.
- **Severity:** medium.
- **Affected component:** Native `GraphSigManager` execution and `DecompilationResult` signature artifacts.
- **Source references:** [`FunctionDescription.generate_signature` and signature settings](../src/decompiler.cppm#L527), [`GraphSigManager`](../src/signature.cppm#L228), [`GraphSigManager::generate`](../src/signature.cppm#L1211), and the optional normalize/signature/rebuild branch in [`decompiler_impl.cppm`](../src/decompiler_impl.cppm#L2743). No decompiler test references `generate_signature` or `GraphSigManager`.
- **Technical evidence:** The API exposes signature feature hashes, an overall hash, direct call addresses, and status flags. `generate_signature` defaults to false, and the implementation has a separate path that selects `normalize`, runs signature generation, restores the action, and rebuilds analysis for normal C output. The existing tests do not set the flag or assert any signature result.
- **Expected behavior:** A small deterministic function produces the expected feature sequence/hash and call list when requested, while normal C output remains valid; requesting no signature leaves the signature artifacts empty/default.
- **Actual behavior:** Every test uses the default-disabled path, so both signature extraction and the recovery of ordinary decompilation after signature normalization are untested.
- **Impact:** Signature matching can return empty or incorrect data, or its specialized action transition can disturb normal output, without failing current tests. This affects the optional signature feature rather than default decompilation.
- **Reproduction or failure scenario:** A change to signature settings, iteration limits, feature ordering, or action restoration can break a caller that sets `generate_signature=true`; the current suite never takes that branch.
- **Root cause:** Signature generation is an opt-in addition to the public result and has no owning test case/module.
- **Recommended fix:** Add one small end-to-end fixture whose feature vector and overall hash are pinned against an independent result from the original/native reference; assert call-address collection, default-disabled behavior, and equality of ordinary C output with signature generation enabled and disabled.
- **Regression risks:** Golden feature hashes are intentionally sensitive to algorithm changes; record their reference provenance and avoid comparing incidental C formatting beyond the signature-path preservation contract.
- **Relevant tests or validation:** `FunctionDescription`, `DecompilationResult`, and the signature branch cited above; no signature test currently exists and no tests were executed in this review.

#### low

### DECOMPILER-TEST-LOW-001: CLI tests cover help but not direct-mode parsing or execution

- [ ] **Remediation status:** Open; useful after the core provider and architecture cases above.
- **Severity:** low.
- **Affected component:** Developer-facing standalone decompiler CLI.
- **Source references:** [`parse_options`](../cli/decompiler_cli.cppm#L277), [`run_direct`](../cli/decompiler_cli.cppm#L859), and the sole CLI CTest registration [`decompiler_cli_help`](../CMakeLists.txt#L86).
- **Technical evidence:** CMake registers only `decompiler_cli --help`. The CLI parser handles SLA and hex inputs, ranges, architecture metadata, symbols, types, prototypes, variables, child functions, jump tables, and output selection; there is no test for a valid direct decompilation or a representative parse failure.
- **Expected behavior:** A documented minimal direct command should run and emit the requested artifact, while malformed hex, missing required options, and invalid ranges should return a clear diagnostic and nonzero exit status.
- **Actual behavior:** The help command's exit status is the only CLI behavior registered with CTest.
- **Impact:** CLI regressions can break reproducible manual decompilation and diagnostic workflows while all native library tests pass.
- **Reproduction or failure scenario:** Break `--hex` parsing or `--sla`/`--hex` required-option validation; `decompiler_cli_help` remains green.
- **Root cause:** CLI behavior is implemented in the executable module but its test registration currently exercises only help dispatch.
- **Recommended fix:** Add a small CLI integration test for one known byte fixture and table-driven invalid-input cases; keep it separate from native algorithm tests.
- **Regression risks:** CLI tests should use repository-owned SLA fixtures and deterministic output sections, not depend on machine-specific paths or compare the entire verbose output unnecessarily.
- **Relevant tests or validation:** `decompiler_cli_help`; no tests were executed in this review.

### Finding Remediation Status

- [ ] `DECOMPILER-TEST-MEDIUM-001` — provider validation family coverage remains open.
- [ ] `DECOMPILER-TEST-MEDIUM-002` — full non-x86 instruction-to-C coverage remains open.
- [ ] `DECOMPILER-TEST-MEDIUM-003` — signature-generation path coverage remains open.
- [ ] `DECOMPILER-TEST-LOW-001` — direct CLI behavior coverage remains open.
- [x] No critical- or high-severity test gap was established in this reassessment.
- [x] The historic generic `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` was superseded by the evidence-backed items above; cancellation/persistence/replay are not separately proposed for the decompiler module.

### Verified Strengths

- [x] `native_scalar_tests.cppm` covers multi-precision integer and floating formats/operations, including NaNs, subnormals, infinities, precision, and rounding cases.
- [x] `native_circlerange_tests.cppm` exercises range operations and includes an element-enumeration oracle.
- [x] `native_marshal_tests.cppm`, `native_type_tests.cppm`, `native_funcproto_tests.cppm`, and `native_paramstore_tests.cppm` have substantive direct algorithm tests, including packed/XML errors and multiple endian/ABI models.
- [x] `metadata_provider_tests.cppm`, `provider_contract_tests.cppm`, and `provenance_mapping_tests.cppm` exercise provider metadata, memory-space forwarding, malformed p-code, and bidirectional provenance.
- [x] The x86-64 end-to-end examples and the original union, bitfield, divopt, modulo, and switchmask fixtures use embedded bytes; tests do not read XML fixtures at runtime.
- [x] The recent `DATATEST-MEDIUM-001/002` union/switch work is now source-byte-backed and requires the expected union member instead of accepting the old fallback.

### Reviewed Areas With No Findings

- [x] The direct native test modules inspected through their registered names and README mapping provide meaningful focused coverage; no specific new gaps were established for their listed scalar, marshal, type, circle-range, function-prototype, or parameter-storage contracts in this scope.
- [x] CTest ownership is explicit for the decompiler engine, provider frontend, architecture, parameter storage, function prototypes, circle ranges, metadata, and CLI-help targets.
- [x] Test setup uses provider-owned metadata and embedded bytes rather than requiring the XML harness at runtime.

### XML Corpus Coverage Status

- [x] The upstream corpus currently contains 89 XML files and 733 `<stringmatch>` elements. The manifest marks 52 files as having semantic test mappings and 37 as not portable; the latter account for 188 source matches.
- [x] These figures are inventory counts, not a claim that 545 individual matches are asserted: the manifest maps files to tests, not XML match IDs to assertions. `longdouble.xml` is explicitly marked semantic/ported while its reason and README say all 15 source matches remain unresolved.
- [x] This is a known completeness limit, but it does not justify mechanically porting all remaining files. Several require XML-only commands, unavailable processor SLAs, or database/global setup. Prioritize cases when their semantics are supported and relevant to a target architecture.

### Validation Results

- [x] Inspected CMake test registration, test inventory, relevant test implementations, API contracts, and cited source lines.
- [x] Counted original XML files and `<stringmatch>` elements through `GHIDRA_SOURCE_DIR`; no XML file is opened by runtime tests.
- [x] `git diff --check` passed after the report edit.
- [x] No build, test, formatter, or static-analysis command was run: this was a read-only coverage review with documentation output only.
- [x] No coverage instrumentation or per-XML assertion matching script is available in this review; individual XML commands and match statements were not compared exhaustively.

### Unresolved Questions

- [ ] Which non-x86 architecture is the first required full-lifting target: ARM32, AArch64, MIPS, PPC, or another processor?
- [ ] Is signature feature generation a stable supported contract that requires a golden reference test now, or is it still experimental?
- [ ] Is exhaustive per-`<stringmatch>` XML parity a project acceptance goal, or should the manifest continue to track semantic coverage by supported provider capability?

### Residual Risks

- [x] No source-line or runtime-code coverage metric was generated; this review identifies specific contract gaps but cannot certify every branch in the large native engine.
- [x] The current XML manifest can identify unmapped files but cannot calculate exact assertion coverage per source match.
- [x] The report does not treat unsupported legacy XML setup as a confirmed decompiler defect or as an immediate obligation to create synthetic equivalents.

### Final Follow-Up Decision

- [x] No critical or high findings are proposed.
- [ ] The highest-priority open findings are `DECOMPILER-TEST-MEDIUM-001`, `DECOMPILER-TEST-MEDIUM-002`, and `DECOMPILER-TEST-MEDIUM-003`, in that order; no implementation began as part of this review.
- [ ] `DECOMPILER-TEST-LOW-001` can follow if CLI regression coverage is desired.
- [x] No findings in this task diff.

#### high

- [x] No new findings in this task diff. Historical `HIGH-TEST-003` and `HIGH-TEST-004` in the RPC test review remain outside this module and this task.

#### medium

- [x] No new findings in this task diff. Historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` remains open for broader invalid-input, cancellation, durability, and replay coverage.

#### low

- [x] No findings in this task diff.

### Verified Strengths

- [x] The fixture has an initial `MOV` from the global, an `ADD`, a global store, and `PUSH`/`POP` register-save bookkeeping.
- [x] Assertions distinguish inferred `data_flow`, direct `semantic`, and debugger-only `coverage` relations.
- [x] The optimized-away load is asserted absent from exact native operation provenance while still sharing the generated global-update statement.
- [x] A minimal one-instruction void function verifies every raw instruction still gets a valid source anchor, including the function-declaration fallback when markup has no statement node.
- [x] The test and helper comments describe their setup and contract.

### Reviewed Areas With No Findings

- [x] Setup and encoding of the real x86-64 instruction fixture.
- [x] Mapping uniqueness, length, statement-anchor, kind, and global-token assertions.
- [x] CTest target remains the existing decompiler test executable; no new fixture files or environment-specific paths were added.

### Validation Results

- [x] Final `build.bat decompiler`: all seven registered CTest targets passed.
- [x] `format.bat decompiler`: passed after the final algorithm adjustment.
- [x] `tidy.bat decompiler --check`: exited successfully but skipped 128 module consumers because clang-tidy cannot parse MSVC `.ifc` modules.
- [x] `git diff --check`: passed.

### Unresolved Questions and Residual Risks

- [x] No new question blocks the regression test.
- [x] Historical `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` remains open and is not addressed by this focused case.

### Final Follow-Up Decision

- [x] No new critical, high, or medium finding IDs from this task diff are proposed for remediation; historical broad-coverage items remain separate follow-ups.

## Addendum: Per-Test Markdown Golden Split

### Review Scope

- [x] Reviewed the corrective diff that replaces one process-wide aggregate golden with one report per full-function test.
- [x] Reviewed `decompiler_report_generator.cppm`, `decompiler_integration_tests.cppm`, `CMakeLists.txt`, `README.md`, and the per-test files under `reports/decompiler_examples/`.
- [x] Assumption: each fixture's existing detailed content remains the golden contract; framing changes only to identify a single test.

### Findings

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] Each of the eleven end-to-end fixtures calls `verify_function_report` in its own test body.
- [x] The generator writes `<test-name>.md` under the build report directory and compares the complete text against the matching checked-in file.
- [x] A focused test filter still compares each selected test immediately.
- [x] The prior combined baseline is removed so the checked-in reports clearly map one-to-one to tests.

### Reviewed Areas With No Findings

- [x] Individual golden path construction and generated artifact persistence.
- [x] Preservation of hex input, assembly, injected INPUT metadata, low P-Code, CFG, High P-Code, C, and additional analysis sections.
- [x] CMake compile definitions and test documentation describe a per-test directory structure.

### Validation Results

- [x] `build.bat decompiler --no-test` compiled affected targets successfully.
- [x] First `build.bat decompiler` run generated all eleven independent artifacts and failed only because their new checked-in goldens did not yet exist; those generated files were then installed as the intentional per-test baseline split.
- [x] Second `build.bat decompiler` passed all seven registered CTest targets.
- [x] `format.bat decompiler` passed.
- [x] `tidy.bat decompiler --check` exited 0 but skipped all 130 module consumers because clang-tidy cannot parse MSVC `.ifc` module files.
- [x] Final `build.bat all` passed all 56/56 CTest tests in 307.48 seconds; `git diff --check` passed.

### Unresolved Questions and Residual Risks

- [x] No unresolved question blocks the change.
- [x] Historical findings listed in earlier review sections are outside this corrective diff.

### Final Follow-Up Decision

- [x] No new critical, high, or medium findings are proposed for remediation.
## Self-Review Addendum: Interior-Byte Bitfield Store Regression (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: new `DecompilerDatatests.ProviderBitfieldStoreAtNonzeroByteOffsetUsesPointerMember` in the uncommitted diff against base `5d83081`.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: the byte store at `flags + 1` represents the `payload_class` range at bit offset 8 in the same structure allocation unit.
- [x] Source inspected: [decompiler_datatests.cppm](decompiler_datatests.cppm) and PrintC call sites selecting member operators.
- [x] Test setup and assertions inspected: embedded x86-64 bytes, explicit bitfield layout, pointer-typed parameter.
- [x] Validation status: focused original and provider bitfield tests passed after formatting.
- [x] Areas not inspected: generated output under non-Windows compiler ABIs was not exercised.

### Findings by Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Finding Remediation Status

- [x] No finding IDs are open in this diff.

### Verified Strengths and Reviewed Areas With No Findings

- [x] The test fails if output regresses to `flags.payload_class =` and requires `flags->payload_class =`.
- [x] Named extraction and original XML bitfield tests run in the same focused command.
- [x] Test comments explain the machine-code store, bitfield layout, and expected pointer syntax.

### Validation Results

- [x] `build.bat decompiler --gtest_filter=DecompilerDatatests.OriginalBitfieldsCoverAllXmlFunctions:DecompilerDatatests.ProviderBitfieldExtraction:DecompilerDatatests.ProviderBitfieldAtNonzeroOffset:DecompilerDatatests.ProviderBitfieldStoreAtNonzeroByteOffsetUsesPointerMember`: passed; 6/6 selected CTest executables, 1.38 seconds CTest time.
- [x] `format.bat decompiler`: passed for 128 files.
- [x] `tidy.bat decompiler --check`: exited 0; clang-tidy skipped all 128 module consumers because of MSVC `.ifc` imports.
- [x] `git diff --check`: passed.

### Unresolved Questions and Residual Risks

- [x] No unresolved question blocks this test.
- [x] Pointer-to-array and nested embedded-structure bitfield writes have no new dedicated case in this addendum.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.
