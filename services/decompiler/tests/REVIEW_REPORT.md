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

- [ ] **Remediation status:** Open.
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

#### Required tests

- [ ] Negative input and error mapping tests.
- [ ] Cancellation/lifetime and idempotent re-run tests.
- [ ] Contract integration assertions for durable output and replay.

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

## Follow-Up Decision

- [ ] Implement the listed missing tests before treating this directory coverage as complete.
- [ ] No source or test implementation changes were authorized.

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
