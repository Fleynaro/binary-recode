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
