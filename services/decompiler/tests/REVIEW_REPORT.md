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
- [x] No critical or high findings, and no open DATATEST medium findings remain within this XML-review scope. The unrelated broad suite-contract finding `TEST-SERVICES_DECOMPILER_TESTS-MEDIUM-001` remains separately open.
