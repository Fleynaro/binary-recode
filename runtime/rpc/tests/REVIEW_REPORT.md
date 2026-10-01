# Review Report: Parallel Source-Tree Integration Tests

## Self-Review Addendum: Debugger Symbol Storage Coverage (2026-09-27 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: the new `HighPcodeValuesExposeDebuggerSymbolStorage` integration test in [backend_service_integration_tests.cppm](backend_service_integration_tests.cppm).
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Reviewed diff: current uncommitted test change relative to the task worktree's `HEAD`.
- [x] Assumptions: the checked-in PE fixture contains a function at preferred image address `0x140001000` whose High P-Code references global `0x14000302C`.
- [x] Test/source inspection: analysis setup, graph query, RAM-space/address selection, and expected identity/name/type assertions inspected.
- [x] Validation status: the RPC test executable was rebuilt with this test, and the final full-suite run passed after the final C++ correction.
- [x] Areas not covered: this test validates backend storage metadata, not DAP value reading or Windows process-memory correctness.

### Findings by Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] The test requires the global to be represented in RAM space at the exact preferred-image address.
- [x] It verifies the existing global identity format, nonempty generated source name/type, and the expected four-byte size.
- [x] The test has an English comment explaining its setup and behavioral contract.

### Reviewed Areas with No Findings

- [x] `ensure_analyzed()` failure is reported through the fixture diagnostic.
- [x] The test selects by both source identity and storage address rather than relying on response ordering.
- [x] Existing High-Pcode assertions remain unchanged.

### Validation Results

- [x] The updated integration test compiled into `recode_runtime_rpc_tests.exe`.
- [x] Earlier full RPC CTest run passed in 264.41 seconds.
- [x] Final full RPC CTest rerun after the final C++ correction passed in 263.38 seconds.
- [x] Final post-format RPC target build passed with `build.bat rpc --no-test`.

### Unresolved Questions and Residual Risks

- [x] No confirmed test defect remains.
- [x] Runtime module relocation and DbgEng memory-read behavior are covered by separate frontend mapping logic and are not exercised by this backend fixture test.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Review Metadata

- [x] Scope confirmed: generated function source-tree assertions in [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm).
- [x] Date: 2026-09-26.
- [x] Reviewer: Kilo, implementation self-review.
- [x] Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: the analyzed PE fixture has at least one function, and each generated function artifact includes one source and one header entry.
- [x] Test and implementation sources inspected; no non-fixture areas are claimed as tested.

## Findings By Severity

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths

- [x] The test checks that the cold source tree materializes a nonzero number of functions.
- [x] The test asserts the generated function-source and function-header counts match.
- [x] The complete RPC integration executable passed, exercising the same source-tree path used by extension initialization.

## Reviewed Areas With No Findings

- [x] Fixture analysis prerequisite.
- [x] Source-tree response file-kind assertions.
- [x] Existing type-file and function-file contract assertions in the same test.

## Validation Results

- [x] `build.bat rpc`: passed; `recode_runtime_rpc_tests` completed in 261.19 seconds.
- [x] `build.bat rpc --no-test`: passed after the final RPC edit.
- [x] `git diff --check`: passed.
- [x] `build.bat all`: 56/56 CTest targets passed in 355.64 seconds.
- [x] `tidy.bat rpc --check` skipped module consumers under the repository MSVC wrapper.

## Unresolved Questions And Residual Risks

- [x] No blocking question remains.
- [x] The fixture does not represent a 100,000-function binary or assert a numerical throughput ratio.

## Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Review Addendum: Runtime Listing Breakpoint End-To-End Regression (2026-09-27 UTC)

### Review Metadata And Scope

- [x] Scope confirmed: the changed live RPC integration test and its bounded event-polling helper in [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm).
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Reviewed diff: current uncommitted test changes in the isolated backend worktree.
- [x] Assumptions: the checked-in analyzed PE fixture has a stable first instruction; live Windows DbgEng is available; native event addresses are process virtual addresses.
- [x] Source inspection: cleanup lifetime, marker setup, module identity assertion, address calculation, continuation completion queue, exact hit address, and post-step IP checks were inspected.
- [x] Test inspection: the helper waits for the matching `breakpointHit` and successful `operationCompleted` event; it fails on continuation errors or timeout.
- [x] Validation status: final focused integration build and test passed.
- [x] Areas not inspected: unrelated contract-level test gaps already listed in this report and non-Windows behavior of the DbgEng-only test.

### Findings By Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No new findings in this diff. Earlier `HIGH-TEST-003` and `HIGH-TEST-004` remain partially open for broader step-into/step-out and debugger-contract coverage.

#### medium

- [x] No new findings in this diff. Previously listed fixture, thread-context, memory/stack, and module-assertion gaps remain unchanged.

#### low

- [x] No findings in this diff.

### Verified Strengths

- [x] The test distinguishes persisted-marker creation from successful native installation and a real breakpoint stop.
- [x] It drains queued asynchronous events and requires the exact runtime address before asserting step behavior.
- [x] A listing-marker cleanup guard removes the persisted marker when a later assertion exits early.
- [x] The 15-second wait is bounded and fails with a focused diagnostic instead of hanging the suite.

### Reviewed Areas With No Findings

- [x] Address mapping and exact process/module association assertions in [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm#L2730).
- [x] Event polling helper and cleanup guard in [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm#L180).
- [x] The test documentation comment describes setup and the runtime-address/step outcome.

### Validation Results

- [x] `format.bat rpc`: passed.
- [x] `build.bat rpc_debugger`: passed; focused live integration passed 1/1 in 18.639 seconds.
- [x] Initial build while the ready-mode backend held `recode-backend.exe` failed with `LNK1168`; after stopping the isolated backend, a test compile error in the address formatter argument was fixed and the rerun passed.
- [x] `git diff --check`: passed.
- [x] No real frontend E2E tests were run.

### Unresolved Questions And Residual Risks

- [x] No question blocks the focused breakpoint regression.
- [x] Existing high and medium findings remain broader follow-ups; this test covers the persisted listing breakpoint hit and one step-over path.
- [x] The test assumes the deterministic fixture's first instruction remains executable and stable.

### Remediation Tracking And Final Follow-Up Decision

- [x] No new critical, high, or medium finding IDs were introduced by this test diff.
- [ ] Existing partial high findings `HIGH-TEST-003` and `HIGH-TEST-004`, and the listed medium test findings, are not fully resolved by this scenario.

## Self-Review Addendum: Debug Coverage Source Resolution (2026-09-27 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: reviewed the current task diff in [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm), specifically the source-map coverage contract and the `source/resolveAddress` fallback assertion.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Reviewed diff: the current uncommitted task diff relative to `HEAD` in the isolated `re/debugger` worktree.
- [x] Source inspection: checked coverage record serialization, generated document path, resolved zero-based line, and separation from semantic address mappings.
- [x] Test inspection: read the full updated integration case and the test executable's final result.
- [x] Validation status: full RPC integration tests passed; the final backend was recompiled after the last decompiler change.
- [x] Areas not inspected: the pre-existing broad debugger contract gaps listed below remain outside the current source-mapping test.

### Findings by Severity

#### critical

- [x] No findings in this task diff.

#### high

- [x] No new findings in this task diff. Historical `HIGH-TEST-003` and `HIGH-TEST-004` remain partially open for broader step-into/step-out and debugger-contract coverage.

#### medium

- [x] No new findings in this task diff. Previously documented fixture, thread-context, memory/stack, and module-assertion gaps are unchanged.

#### low

- [x] No findings in this task diff.

### Verified Strengths

- [x] The test requires the coverage property to exist and be an array.
- [x] If a coverage entry is present, the test resolves its address and checks the generated source path and source line.
- [x] The test uses the same RPC methods consumed by the extension rather than a test-only serialization shortcut.

### Reviewed Areas With No Findings

- [x] Coverage array contract and resolver fallback assertion.
- [x] Existing semantic source-map assertions in the same integration case.
- [x] No frontend real E2E test is added or run by this backend test.

### Validation Results

- [x] `build.bat rpc`: all 40 GTest cases passed; CTest completed in 290.49 seconds.
- [x] Final `build.bat rpc` after the function-declaration fallback compiled the updated resolver and passed 1/1 CTest target in 263.56 seconds.
- [x] Final `build.bat rpc --no-test`: backend compiled and linked successfully after the optimized decompiler lookup was added.
- [x] `tidy.bat rpc --check`: exited successfully; one file was processed and 20 module consumers were skipped.
- [x] `git diff --check`: passed.

### Unresolved Questions and Residual Risks

- [x] No new question blocks source-map coverage resolution.
- [x] Historical high and medium debugger-test follow-ups remain separate; this source mapping test does not cover step-into/step-out or broader thread-context behavior.

### Final Follow-Up Decision

- [x] No new critical, high, or medium finding IDs from this task diff are proposed for remediation; historical debugger coverage findings remain separate follow-ups.

## Self-Review Addendum: Live Line-Step RPC Regression (2026-09-28 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: line-step assertions in [backend_service_integration_tests.cppm](backend_service_integration_tests.cppm#L3053).
- [x] Reviewed diff: uncommitted task test change on re/debugger-line-stepping based on a45de7c.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-28 UTC.
- [x] Assumptions: the Windows DbgEng fixture and analyzed PE are available; this extends its existing live-only integration test.
- [x] Test/source inspection: the test reuses the live session, runtime breakpoint address, RPC dispatcher, and cleanup.
- [x] Validation status: focused debugger RPC passed after the final backend change; full RPC/all-target suites passed before that telemetry-only adjustment.
- [x] Excluded areas: the live assertion uses one current address, not a branch-heavy full generated line mapping; frontend tests cover line mapping and multi-batch routing.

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

- [x] The live test's line set contains the current runtime address; lineChanged therefore depends on the observed post-step IP.
- [x] It rejects maximumInstructions=257, then checks stepComplete, positive progress, and a true lineChanged result.
- [x] Existing session and breakpoint cleanup is reused.

### Reviewed Areas With No Findings

- [x] The test checks invalid-parameter behavior and a clear maximumInstructions diagnostic.
- [x] Assertions inspect the result DTO fields rather than incidental event counts.
- [x] The test has an English comment describing its behavior.

### Validation Results

- [x] cmd /c build.bat rpc_debugger: focused test passed after the last backend change.
- [x] cmd /c build.bat rpc: full RPC target passed before the last telemetry-only change.
- [x] cmd /c build.bat all: 56/56 tests passed before the last telemetry-only change.
- [x] git diff --check: passed.

### Unresolved Questions and Residual Risks

- [x] No confirmed test defect remains.
- [x] The test validates actual IP departure, not a guessed next row; branch-heavy runtime cases remain outside this single-address fixture assertion.

### Critical/High/Medium Fix Plan

- [x] No critical, high, or medium finding IDs were recorded; no remediation IDs are proposed.

### Medium/Low Follow-up

- [x] No low finding was recorded. A branch-heavy live fixture could extend coverage later.

### Validation Coverage

- [x] Bound validation, live RPC transition, full RPC suite, all-target suite, and diff whitespace are covered above.

### Reviewer Sign-off

- [x] Reviewed the test diff and found no actionable defect.

## Self-Review Addendum: Persisted CFG and Conditional Branches (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: Reviewed [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm): the exact PE fixture CFG leaders, edge kinds, branch instruction ownership, and block-entry flags.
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

# Task-Specific Review: Runtime RPC Integration Tests (2026-09-30)

- Reviewer: Codex agent (/root).
- Scope: uncommitted redesign diff on branch re/type-editors-redesign-20260930, reviewed against its base; paired frontend branch re-vscode/type-editors-redesign-20260930.
- Assumptions: existing model, projection, revision, event and RPC ownership remain canonical; C++ projection is validated against configured MSVC x64 only.

## Review Checklist

- [x] Scope confirmed for this module.
- [x] Source inspection completed: [backend_service_integration_tests.cppm](backend_service_integration_tests.cppm), [CMake configuration](CMakeLists.txt)
- [x] Relevant tests inspected: RPC validation, persistence, stable parameter identity and generated C++ ABI verification tests were reviewed.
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

- [x] Integration tests verify edits, validation errors, event persistence, stable identities and generated headers.
- [x] The ABI test compiles nested structs, arrays, gaps, trailing padding, alignment, bitfields, union storage and enum declarations, then checks a runtime bitfield byte.
- [x] The legacy convention assertion was made robust to imported signatures whose convention is unknown while preserving return/function identity checks.

## Reviewed Areas with No Findings

RPC validation, persistence, stable parameter identity and generated C++ ABI verification tests were reviewed.

## Validation Results

Final cmd /c build.bat all passed all 56 CTest targets; the RPC executable ran 57 GoogleTest cases, with 55 passing and two recorded-trace tests explicitly skipped. The generated-layout test compiled and ran with MSVC through the build wrapper. Direct CTest outside the Visual Studio Developer Command Prompt did not find cstddef; the build wrapper supplied the expected compiler environment.

## Unresolved Questions

- None blocking the reviewed scope. The generated-layout compiler integration is tied to the configured MSVC executable and environment; other compiler/target combinations remain unverified.

## Areas Not Inspected

- No modified file within the listed module scope was deferred; unrelated files and behavior outside this task diff were not reviewed.

## Residual Risks

- Only Windows MSVC x64 was available for generated layout compile/runtime validation.
- Enum storage remains signed 64-bit; unsigned 64-bit values above INT64_MAX are outside the existing persisted model.

## Remediation Tracking and Final Follow-up Decision

- [x] No critical, high, medium, or low finding IDs are open from this task diff.
- [x] No source remediation is proposed for this review.

---

# RPC Test Changes Review

## Review Scope

- [x] Scope confirmed: working-tree diff against `HEAD` on 2026-10-01 for [`rpc_tests.cppm`](rpc_tests.cppm), integration assertion corrections in [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm), and test target registration.
- [x] Reviewer: Codex. Assumptions: existing integration test names and CTest executable remain stable during this tranche.
- [x] Sources inspected: added protocol, JSON, type-rendering, repository, debugger DTO, server, and listing cases plus corrected generated-type assertions.
- [x] Test inspection status: complete for changed tests; the final full suite also exercised unchanged integration fixtures.
- [x] Validation status: all 56 CTest entries passed.
- [x] Areas not inspected: unrelated test modules outside the RPC target.

## Findings

### Critical

No findings.

### High

No findings.

### Medium

No findings.

### Low

No findings.

## Verified Strengths

- [x] Added cases assert behavioral contracts and failure boundaries instead of implementation details alone.
- [x] Filesystem tests cover destination preservation and explicitly close handles before Windows cleanup.
- [x] Corrected stale integration expectations after inspecting generated headers and fixture ownership.

## Reviewed Areas With No Findings

- [x] Test setup/cleanup, expected wire fields, and focused regression coverage were inspected without finding flaky or misleading assertions.

## Validation Results

- [x] `build.bat all --test` passed 56/56 CTest entries, including the complete RPC suite (387.75 s). Log: [`../../../build/refactor_all_test.log`](../../../build/refactor_all_test.log).
- [x] `git diff --check` passed.

## Unresolved Questions

- [ ] Test-file decomposition is still an unchecked plan item; preserving current CTest registration is intentional for this tranche.

## Residual Risks

- [x] The full RPC integration executable takes several minutes because it runs PE decompilation and compiler-backed layout cases.

## Follow-up Decision

- [x] No finding IDs require remediation. Split test ownership in a later step while preserving names and the full-suite gate.

## Phase 2 Test Module Review Addendum (2026-10-01)

### Review Scope

- [x] Scope confirmed: extraction of standalone debugger/P-Code cases into [debugger_pcode_tests.cppm](debugger_pcode_tests.cppm), project endpoint contracts in [project_endpoint_tests.cppm](project_endpoint_tests.cppm), and [CMakeLists.txt](CMakeLists.txt)/[README.md](README.md).
- [x] Reviewer/date: Codex implementation self-review, 2026-10-01.
- [x] Assumptions: existing GoogleTest names and one RPC CTest executable are preserved; fixture setup remains in the integration module.
- [x] Source and test inspection completed for moved helpers/cases, RPC error assertion helper, snapshot callback test setup, and registrations.
- [x] Validation: project filter passed 3/3; full clean all-target CTest passed 56/56.
- [x] Not inspected: the remaining large integration test fixture was not split by all endpoint domains in this phase.

### Findings

#### critical

- [x] No findings; no remediation items.

#### high

- [x] No findings; no remediation items.

#### medium

- [x] No findings; no remediation items.

#### low

- [x] No findings; no remediation items.

### Verified Strengths and Reviewed Areas

- [x] Project endpoint tests validate closed/open response contracts, defaults, descriptor validation, callback order, and cleanup errors without PE fixtures.
- [x] Debugger wire/P-Code unit tests compile as a separate C++ module while retaining the existing executable and test names.
- [x] A stale context snapshot in the first test version was corrected and the focused filter then passed.

### Validation and Residual Risks

- [x] `build.bat all --clean --test`: passed 56/56.
- [x] `format.bat runtime` and `git diff --check` passed.
- [ ] The 4,000-line integration fixture remains largely monolithic and needs additional domain moves.

### Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
