# Test Coverage Review: runtime/project/tests

## Review Metadata

- [x] **Scope:** runtime/project/tests, its CMake registration, test sources, fixtures, and the architecture commits 778c5d87ad and 3c123d1fda.
- [x] **Date:** 2026-09-16.
- [x] **Reviewer:** Kilo, independent test-coverage review.
- [x] **Assumptions:** Existing green tests are regression coverage, not proof of complete architecture behavior. Generated `build` directories are excluded.

## Inventory

- [x] Existing files: CMakeLists.txt, project_tests.cppm, README.md.
- [x] CMake registration and nearby target ownership inspected.

## Findings: Critical

### No findings

No missing test was classified as critical in this directory. Runtime lifetime gaps are tracked in the root report.

## Findings: High

### TEST-RUNTIME_PROJECT_TESTS-HIGH-001: Project tests cover only the x86-64 happy path

- [ ] **Remediation status:** Open.
- **Affected component:** runtime/project/tests.
- **Source references:** project_tests.cppm. CMake registration is in `../CMakeLists.txt` where present.
- **Technical evidence:** The end-to-end path loads one PE, runs current analysis, renames one function, and decompiles; failure states, analyzer mutation commits, alternate architecture, default-app composition, and fallback status are absent.
- **Expected behavior:** The suite proves the component contract through valid, invalid, failure, and runtime-composed cases.
- **Actual behavior:** The end-to-end path loads one PE, runs current analysis, renames one function, and decompiles; failure states, analyzer mutation commits, alternate architecture, default-app composition, and fallback status are absent.
- **Impact:** Important regressions can pass the focused suite.
- **Failure scenario:** A future change breaks the listed contract while preserving current happy-path fixtures.
- **Root cause:** Coverage was migrated around the successful path without the required failure/contract scenarios.
- **Recommended fix:** Add the required tests below to a deterministic CTest target.
- **Regression risks:** New fixtures and fault injection must remain deterministic and CI-safe.
- **Relevant validation:** Full CTest currently passes 49/49, but does not exercise this gap.

#### Required tests

- [ ] Missing SLA/invalid entry lifecycle and retry tests.
- [ ] Command-producing analyzer commit/replay test.
- [ ] Non-x86/unsupported architecture and fallback-status tests.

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

## Parallel Decompilation Test Self-Review (2026-09-26)

- [x] Scope confirmed: batch-wave, output-order, and body-range assertions added to [`project_tests.cppm`](project_tests.cppm).
- [x] Reviewer: Kilo, implementation self-review. Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: the real PE fixture has at least one analyzed instruction and enough functions to exercise multiple two-worker waves.
- [x] Test source inspected: the callback validates offsets, output presence, wave bounds, and final key order.
- [x] Implementation sources inspected: the facade/session batch APIs and projection range query.
- [x] Areas not inspected: stress behavior on a generated 100,000-function synthetic project and sanitizer race detection.

### Findings By Severity

#### critical
- [x] No findings in this diff.

#### high
- [x] No findings in this diff.

#### medium
- [x] No findings in this diff.

#### low
- [x] No findings in this diff.

### Verified Strengths And Reviewed Areas

- [x] The test crosses wave boundaries and verifies that the stream preserves input ordering.
- [x] The range query assertion rejects instructions outside the requested function body.
- [x] Historical broader fixture-coverage recommendations above remain outside this focused regression.

### Validation Results

- [x] `build.bat project`: passed; `recode_project_tests` passed in 20.31 seconds on final code.
- [x] `build.bat rpc` and `build.bat decompiler`: passed their focused suites.
- [x] `git diff --check`: passed.
- [x] `build.bat all`: 56/56 CTest targets passed in 355.64 seconds.

### Unresolved Questions And Residual Risks

- [x] No blocking question remains; current coverage proves bounded waves, not a quantitative throughput ratio.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.
