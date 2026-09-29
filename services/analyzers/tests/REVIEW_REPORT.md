# Test Coverage Review: services/analyzers/tests

## Review Metadata

- [x] **Scope:** services/analyzers/tests, its CMake registration, test sources, fixtures, and the architecture commits 778c5d87ad and 3c123d1fda.
- [x] **Date:** 2026-09-16.
- [x] **Reviewer:** Kilo, independent test-coverage review.
- [x] **Assumptions:** Existing green tests are regression coverage, not proof of complete architecture behavior. Generated `build` directories are excluded.

## Inventory

- [x] Existing files: analyzer_global_integration_tests.cppm, CMakeLists.txt, GHIDRA_PORT.md, README.md, run_ghidra.py.
- [x] CMake registration and nearby target ownership inspected.

## Findings: Critical

### No findings

No missing test was classified as critical in this directory. Runtime lifetime gaps are tracked in the root report.

## Findings: High

### TEST-SERVICES_ANALYZERS_TESTS-HIGH-001: Analyzer integration does not prove runtime registration or mutation persistence

- [ ] **Remediation status:** Open.
- **Affected component:** services/analyzers/tests.
- **Source references:** analyzer_global_integration_tests.cppm. CMake registration is in `../CMakeLists.txt` where present.
- **Technical evidence:** The aggregate integration exercises legacy AutoAnalysisManager behavior, not ProjectFacade registry contents or MutationCommand persistence through the new commit lane.
- **Expected behavior:** The suite proves the component contract through valid, invalid, failure, and runtime-composed cases.
- **Actual behavior:** The aggregate integration exercises legacy AutoAnalysisManager behavior, not ProjectFacade registry contents or MutationCommand persistence through the new commit lane.
- **Impact:** Important regressions can pass the focused suite.
- **Failure scenario:** A future change breaks the listed contract while preserving current happy-path fixtures.
- **Root cause:** Coverage was migrated around the successful path without the required failure/contract scenarios.
- **Recommended fix:** Add the required tests below to a deterministic CTest target.
- **Regression risks:** New fixtures and fault injection must remain deterministic and CI-safe.
- **Relevant validation:** Full CTest currently passes 49/49, but does not exercise this gap.

#### Required tests

- [ ] Facade analysis registry completeness.
- [ ] Mutation-producing fake analyzer with durable event/projection assertions.
- [ ] Prerequisite, trigger, conflict, cancellation, and re-analysis tests.

## Findings: Medium

### No medium-severity test gap identified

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
## Self-Review Addendum: Bitfield Fixture Backend Coverage (2026-09-29 UTC)

### Review Metadata and Scope

- [x] **Scope confirmed:** the analyzer aggregate test and compiled PE fixture changes in this directory, including the fixture header under `data/`.
- [x] **Reviewed diff:** current task changes relative to the worktree `HEAD`; no commit was created.
- [x] **Date and reviewer:** 2026-09-29 UTC, Codex implementation self-review.
- [x] **Assumptions:** the fixture needs to keep stable exports and provide a real compiler-produced function body for downstream RPC and native-decompiler tests.
- [x] **Source inspection:** [`analyzer_global_integration_tests.cppm`](analyzer_global_integration_tests.cppm#L298), [`test_analyzers_integration.cpp`](data/test_analyzers_integration.cpp#L496), and [`test_analyzers_integration_bitfield.h`](data/test_analyzers_integration_bitfield.h#L4) inspected.
- [x] **Test inspection:** aggregate analyzer assertions, runtime RPC consumer, native integration consumer, and the regenerated fixture golden were inspected.
- [x] **Validation status:** fixture compilation, focused analyzer integration, full CTest, formatting, tidy check, and diff check passed; commands are recorded in [`../../tasks/2026-09-29_20-45-57_bitfield-integration-fixture.md`](../../tasks/2026-09-29_20-45-57_bitfield-integration-fixture.md).
- [x] **Areas not exercised:** this addendum does not claim runtime execution of the compiled mutator or a live VS Code extension-host session; the relevant contract here is fixture discovery and body materialization.

### Findings by Severity

#### Critical

- [x] No findings in this task diff.

#### High

- [x] No findings in this task diff.

#### Medium

- [x] No findings in this task diff.

#### Low

- [x] No findings in this task diff.

### Finding Remediation Status

- [x] No findings from this addendum require remediation.
- [x] Existing `TEST-SERVICES_ANALYZERS_TESTS-HIGH-001` remains open from the earlier broader test-coverage review; this focused fixture addition does not claim to close its facade mutation-persistence and failure-path coverage gap.

### Verified Strengths

- [x] The source fixture declares a 32-bit allocation unit and verifies its expected size at compile time.
- [x] The exported mutator reads and updates every declared field, providing observable machine-code accesses for downstream tests.
- [x] Replacing the old unused export preserved the fixture export count, reducing unrelated changes to address-based consumers.
- [x] The aggregate analyzer test asserts that the export is discovered with a nonempty function body and instruction list.

### Reviewed Areas With No Findings

- [x] Fixture C++ declarations and compile-time size invariant.
- [x] Analyzer export lookup and body-presence assertions.
- [x] Fixture build script and checked-in PE/PDB refresh.

### Validation Results

- [x] `services\analyzers\tests\data\build.bat`: passed; rebuilt PE and PDB.
- [x] `build.bat analyzer_global_integration --gtest_filter=AnalyzerGlobalIntegrationTest.RunsCompleteBuiltinPipelineAndRemainsStable`: passed.
- [x] Final `build.bat all`: passed 56/56 CTest entries.
- [x] `format.bat analyzer` and `tidy.bat analyzer --check`: passed; tidy reported MSVC module consumers skipped.
- [x] `git diff --check`: passed.

### Unresolved Questions and Residual Risks

- [x] The earlier broad finding `TEST-SERVICES_ANALYZERS_TESTS-HIGH-001` is outside this addendum's scope and remains open as tracked in the report above.
- [x] No bitfield-fixture-specific question blocks the integration path.

### Final Follow-Up Decision

- [x] No new critical, high, or medium finding IDs are proposed for remediation from this review addendum.
- [x] The existing analyzer test-coverage finding remains available for a separate follow-up.
