# Test Coverage Review: core/tests

## Review Metadata

- [x] **Scope:** core/tests, its CMake registration, test sources, fixtures, and the architecture commits 778c5d87ad and 3c123d1fda.
- [x] **Date:** 2026-09-16.
- [x] **Reviewer:** Kilo, independent test-coverage review.
- [x] **Assumptions:** Existing green tests are regression coverage, not proof of complete architecture behavior. Generated `build` directories are excluded.

## Inventory

- [x] Existing files: CMakeLists.txt, contract_value_tests.cppm, domain_tests.cppm, event_codec_tests.cppm, README.md.
- [x] CMake registration and nearby target ownership inspected.

## Findings: Critical

### No findings

No missing test was classified as critical in this directory. Runtime lifetime gaps are tracked in the root report.

## Findings: High

### No high-severity test gap identified

## Findings: Medium

### TEST-CORE_TESTS-MEDIUM-001: Core values lack property and malformed-input coverage

- [ ] **Remediation status:** Open.
- **Affected component:** core/tests.
- **Source references:** contract_value_tests.cppm, domain_tests.cppm, event_codec_tests.cppm. CMake registration is in `../CMakeLists.txt` where present.
- **Technical evidence:** Current tests cover checked arithmetic, range normalization, event fields, and cancellation copies, but not codec truncation, arbitrary byte escaping, revision identity stability, or all domain value round trips.
- **Expected behavior:** The suite proves the component contract through valid, invalid, failure, and runtime-composed cases.
- **Actual behavior:** Current tests cover checked arithmetic, range normalization, event fields, and cancellation copies, but not codec truncation, arbitrary byte escaping, revision identity stability, or all domain value round trips.
- **Impact:** Important regressions can pass the focused suite.
- **Failure scenario:** A future change breaks the listed contract while preserving current happy-path fixtures.
- **Root cause:** Coverage was migrated around the successful path without the required failure/contract scenarios.
- **Recommended fix:** Add the required tests below to a deterministic CTest target.
- **Regression risks:** New fixtures and fault injection must remain deterministic and CI-safe.
- **Relevant validation:** Full CTest currently passes 49/49, but does not exercise this gap.

#### Required tests

- [ ] Property tests for AddressRangeSet normalization and AddressFactory parse/format.
- [ ] Event codec truncation/header/checksum/schema-version cases.
- [ ] Identifier serialization and restart/replay stability.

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

## Self-Review Addendum: Persisted CFG and Conditional Branches (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: Reviewed [`domain_tests.cppm`](domain_tests.cppm) and [`event_codec_tests.cppm`](event_codec_tests.cppm), including the synthetic conditional-flow fixture and event topology assertions.
- [x] Reviewed diff: working-tree changes against HEAD 4352aeb on branch main.
- [x] Reviewer and date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: direct decoded branch targets, valid fallthrough addresses, and persisted instruction facts define the CFG available to the viewer.
- [x] Source and regression-test inspection completed for the scope stated above.
- [x] Validation status recorded below.
- [x] Not inspected: no live user runtime RPC instance was discoverable, so the active VS Code process could not be queried; the checked-in PE fixture exercises the same backend path.

### Findings by Severity

#### critical
- [x] No findings in this task diff.

#### high
- [x] No findings in this task diff.

#### medium
- [x] No findings in this task diff.

#### low
- [x] No findings in this task diff.

### Verified Strengths

- [x] The fixture function at 0x1400013A0 is split at the conditional branch fallthrough 0x1400013AF and taken target 0x1400013C3.
- [x] Function-state events retain block ownership and topology; projection replay and RPC return those facts.
- [x] The RPC response distinguishes taken and fallthrough edges and reports each instruction's actual owning block.

### Reviewed Areas With No Findings

- [x] Compatibility with older blockless function events is covered by canonical-flow reconstruction.
- [x] CFG facts are available before the optional legacy analysis pass and remain present after projection replay.
- [x] The generated Markdown changes only reflect newly visible block counts and CFG event fields.

### Validation Results

- [x] `RECODE_BUILD_DIR=C:\RE\re\build-cfg-verification .\build.bat all`: full build completed and all 56/56 CTest suites passed (CTest elapsed 349.07 seconds).
- [x] Focused core CFG/event tests passed 2/2; the RPC conditional-branch test passed 1/1; both focused integration scenarios passed 1/1 each.
- [x] `format.bat core`, `format.bat runtime`, `format.bat tests` and read-only `tidy.bat core --check`, `tidy.bat runtime --check`, `tidy.bat tests --check` completed. Clang-tidy skipped MSVC module consumers because it cannot read their `.ifc` imports.
- [x] `git diff --check` passed.

### Unresolved Questions

- [x] None blocking for the checked-in fixture and current event/runtime contracts.
- [x] Live-instance behavior remains unverified because runtime RPC discovery returned no live process.

### Residual Risks

- [x] A legacy event can be reconstructed only when its canonical instruction-flow records remain available; absence of both block facts and instructions leaves no graph to infer.

### Final Follow-up Decision

- [x] No critical, high, or medium finding from this diff requires remediation; unrelated historical findings already recorded elsewhere in this report were not reassessed.


---

# Task-Specific Review: Core Validation Tests (2026-09-30)

- Reviewer: Codex agent (/root).
- Scope: uncommitted redesign diff on branch re/type-editors-redesign-20260930, reviewed against its base; paired frontend branch re-vscode/type-editors-redesign-20260930.
- Assumptions: existing model, projection, revision, event and RPC ownership remain canonical; C++ projection is validated against configured MSVC x64 only.

## Review Checklist

- [x] Scope confirmed for this module.
- [x] Source inspection completed: [data_type_tests.cppm](data_type_tests.cppm), [event_codec_tests.cppm](event_codec_tests.cppm)
- [x] Relevant tests inspected: New datatype domain and event codec regression tests were inspected against validation contracts and expected diagnostics.
- [x] Validation status reviewed and recorded below.
- [x] Finding remediation status recorded; no confirmed defect found in this module's task diff.
- [x] Final follow-up decision recorded.

## Findings

### critical

No findings.

### high

No findings.

### medium

No findings.

### low

No findings.

## Verified Strengths

- [x] Tests exercise signed enum boundaries, unsupported widths, duplicate identifiers, union rules and mismatched bitfield storage.
- [x] Each new scenario explains its setup and expected invariant in an English comment.

## Reviewed Areas with No Findings

New datatype domain and event codec regression tests were inspected against validation contracts and expected diagnostics.

## Validation Results

cmd /c build.bat core --gtest_filter=CoreDataTypeTest.* and focused event tests passed; final cmd /c build.bat all passed 56/56 CTest targets.

## Unresolved Questions

- None blocking the reviewed scope. The full native suite contains two explicitly skipped recorded-trace scenarios unrelated to these tests.

## Areas Not Inspected

- No modified file within the listed module scope was deferred; unrelated files and behavior outside this task diff were not reviewed.

## Residual Risks

- Only Windows MSVC x64 was available for generated layout compile/runtime validation.
- Enum storage remains signed 64-bit; unsigned 64-bit values above INT64_MAX are outside the existing persisted model.

## Remediation Tracking and Final Follow-up Decision

- [x] No critical, high, medium, or low finding IDs are open from this task diff.
- [x] No source remediation is proposed for this review.

## Follow-up Review: Existing Type Layout Regression Coverage (2026-09-30 UTC)

### Review Record

- [x] Scope confirmed: inspected relevant existing unit tests for layout contradictions named in the follow-up request.
- [x] Reviewer: Codex implementation self-review.
- [x] Reviewed diff: read-only review of [`data_type_tests.cppm`](data_type_tests.cppm); this task changed no backend tests.
- [x] Assumptions: current editor RPC uses the core validator for type creation and update, so its regression cases define the applicable backend validation contract.
- [x] Source inspection: overlap, declared-size bounds, union bitfield restrictions, enum range, and incompatible storage unit assertions were inspected.
- [x] Test inspection: fixtures and expected validation messages in the relevant test cases were reviewed.
- [x] Validation status: no backend test source changed and no C++ test command was run for this frontend follow-up.
- [x] Areas not inspected: unrelated core test suites.

### Findings By Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] [`CompositeLayoutRejectsOverlapsAndOutOfBoundsFields`](data_type_tests.cppm#L84) covers overlapping fields, fields beyond declared size, and valid boundary layouts.
- [x] [`UnionLayoutRejectsBitFields`](data_type_tests.cppm#L108) verifies the unsupported union bitfield invariant.
- [x] [`EnumValidationRejectsDuplicateNamesAndUnderlyingRangeErrors`](data_type_tests.cppm#L123) covers duplicate names and signed/unsigned storage ranges.
- [x] [`CompositeLayoutRejectsBitFieldsFromDifferentOverlappingStorageUnits`](data_type_tests.cppm#L163) protects consistency of overlapping bitfield storage.

### Reviewed Areas With No Findings

- [x] Composite field layout and bounds in [`data_type_tests.cppm`](data_type_tests.cppm#L84).
- [x] Union and enum invariants in [`data_type_tests.cppm`](data_type_tests.cppm#L108).
- [x] Shared storage unit behavior in [`data_type_tests.cppm`](data_type_tests.cppm#L163).

### Validation Results

- [x] Existing test assertions were inspected against the shared validator behavior.
- [x] No C++ tests were executed because the backend and backend test code were unchanged.

### Unresolved Questions

- [x] No test coverage question blocks the requested frontend work.

### Residual Risks

- [x] This review only considered the layout cases directly relevant to preventing contradictory editor state.

### Remediation Tracking and Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are open from this review.
- [x] No low finding requires remediation.
- [x] No test remediation is proposed for this task.
