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

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

### DATATEST-MEDIUM-001: High-count union and switch XML fixtures are represented by narrow synthetic tests

- [ ] **Remediation status:** Open; exact original-byte coverage for these two fixture families remains follow-up work.
- **Affected component:** `services/decompiler/tests` XML datatest coverage manifest and executable test map.
- **Source references:** [`ProviderUnionFieldSelection`](decompiler_datatests.cppm#L1756), [`PortedSwitchMaskAndMultiCaseSemantics`](decompiler_datatests.cppm#L2868), and their partial manifest rows at [`switchmask.xml`](decompiler_datatests.cppm#L3292) and [`union_datatype.xml`](decompiler_datatests.cppm#L3301). Original sources: `Ghidra/Features/Decompiler/src/decompile/datatests/union_datatype.xml` and `Ghidra/Features/Decompiler/src/decompile/datatests/switchmask.xml` under `GHIDRA_SOURCE_DIR`.
- **Technical evidence:** `union_datatype.xml` contains 33 `<stringmatch>` assertions across 13 function symbols, while `ProviderUnionFieldSelection` uses a two-byte `mov eax,[rcx]; ret` fixture and checks a single overlapping-union load. `switchmask.xml` contains 30 `<stringmatch>` assertions for two functions, including modulo-10 dispatch and a larger 26-case match; the mapped test constructs separate synthetic switch fixtures with four masked cases and seven arithmetic cases instead of replaying the original bytes.
- **Expected behavior:** Manifest coverage should distinguish a partial semantic example from complete coverage of an XML fixture, and important original outcomes should have executable assertions against representative original bytes.
- **Actual behavior:** Both XML files are marked portable and each is associated with one synthetic test; the manifest now explicitly says that their original outcomes are not replayed in full. The manifest test confirms only that those tests are registered; it does not validate the original match counts or cases.
- **Impact:** Regressions in other union member selections, nested union fields, the modulo-derived switch, or higher switch cases can leave the suite green while the manifest suggests those source fixtures are covered.
- **Reproduction or failure scenario:** Change native union typing for a field or nested union not used by `ProviderUnionFieldSelection`, or break switch recovery for the larger original case set while retaining the synthetic 4-case/7-case shapes. Current mapped tests can still pass.
- **Root cause:** `DatatestManifestEntry::ported` is file-level and `portable_datatest_coverage` records test names but not the XML functions or `<stringmatch>` cases those tests cover.
- **Recommended fix:** Add original-byte tests and provider metadata for the omitted functions/cases, or extend the manifest to record partial coverage and per-case evidence before marking a fixture fully covered.
- **Regression risks:** Union fixtures need stable type layout, external symbols, and global data metadata; switch fixtures need correct dispatch data and function ranges. Keep byte ranges exact and tests independent of external database state.
- **Relevant tests or validation:** `ProviderUnionFieldSelection`, `PortedSwitchMaskAndMultiCaseSemantics`, and the passing 7-target focused CTest run (168 `decompiler_tests` cases) were inspected; none asserts the missing original cases.

#### low

- [x] No findings.

### Finding Remediation Status

- [ ] `DATATEST-MEDIUM-001` remains open for a follow-up original-byte fixture pass.
- [x] No critical or high findings require remediation.

### Verified Strengths

- [x] The new `OriginalBitfieldsCoverAllXmlFunctions` test runs all eight original bitfield functions and preserves the prior synthetic provider-boundary test separately.
- [x] Four exact `divopt.xml` functions now assert all 68 original division/modulo cases.
- [x] The exact `modulo.xml` function now asserts all 40 signed/unsigned constant-modulo and mask cases.
- [x] The executable map now supports several test names for one multi-function XML file and rejects duplicate `(file, test)` pairs.
- [x] Byte-range comparisons against the upstream XML passed for every newly embedded fixture.

### Reviewed Areas With No Findings

- [x] New test comments describe original-byte provenance and expected behavior.
- [x] The focused CTest target remains registered through the existing `decompiler_tests` target; no CMake changes were needed.
- [x] Test setup uses provider metadata and embedded memory rather than loading external project databases at runtime.

### Validation Results

- [x] `build.bat decompiler`: final run passed 7/7 registered targets; the `decompiler_tests` executable passed all 168 cases.
- [x] Selected new XML regressions: 6/6 passed in 6.786 seconds of GoogleTest time.
- [x] `format.bat decompiler`: passed.
- [x] `git diff --check`: passed.
- [x] `tidy.bat decompiler --check`: exited successfully but processed 0 files and skipped 128 MSVC module consumers.

### Unresolved Questions

- [x] No implementation question blocks the tests added in this change.
- [ ] The exact function-by-function coverage status for the rest of the 89-file XML corpus remains to be established.

### Residual Risks

- [x] `union_datatype.xml` and `switchmask.xml` remain explicitly identified coverage gaps; other XML files with multiple functions or many `<stringmatch>` assertions may have similar partial mappings.
- [x] A full-project `NEW\build.bat all` run was not performed; the focused decompiler build and tests passed.
- [x] clang-tidy could not analyze MSVC module consumers with `.ifc` files.

### Final Follow-Up Decision

- [x] Keep `DATATEST-MEDIUM-001` open; do not describe the 89-file upstream corpus as fully ported or exhaustively asserted.
- [ ] No critical or high findings are proposed. Offer the user a follow-up to implement `DATATEST-MEDIUM-001`.
