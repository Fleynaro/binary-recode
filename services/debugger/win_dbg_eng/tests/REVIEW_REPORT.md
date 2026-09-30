# Debugger Integration Test Review

## Review Metadata

- **Date:** 2026-09-16
- **Reviewer:** Kilo, independent review pass
- **Scope:** [`debugger_contract_tests.cppm`](debugger_contract_tests.cppm), [`CMakeLists.txt`](CMakeLists.txt), [`data/debugger_debuggee.cpp`](data/debugger_debuggee.cpp), and [`data/build.bat`](data/build.bat).
- **Reviewed state:** Current working-tree implementation; no test or production implementation changes were made.
- **Assumptions:** These are intended to be contract-level integration tests, not merely smoke tests. A passing CTest result must demonstrate that DbgEng launched and controlled the real debuggee.

## Review Status

### Post-review implementation update

Windows fixture setup failures now fail rather than silently skip, the CTest registration has a hard timeout, detached debuggee stdout is closed deterministically, and regression tests assert running pause, duplicate-operation rejection, shutdown completion, timeout, process selection, register aliases, memory transfer bounds, exact code-breakpoint identity, and exact watchpoint/event identity. Step Over now has a real caller/callee semantic oracle; the broader finding remains open for Step Into and Step Out semantics.

- [x] Test fixture and setup/teardown inspected.
- [x] Each test case and assertion inspected.
- [x] Debuggee synchronization, symbols, threads, heap/global data, loops, and exception path inspected.
- [x] CMake/debuggee build integration inspected.
- [x] No implementation changes made during review.

## critical

No findings.

## high

### HIGH-TEST-001: Windows integration tests can all pass by skipping when the backend/debuggee is unavailable

- **Status:** [x] Remediated for Windows setup; non-Windows remains an explicit unsupported-platform skip
- **Source:** [`debugger_contract_tests.cppm:21-53`](debugger_contract_tests.cppm#L21-L53), [`CMakeLists.txt:43-49`](CMakeLists.txt#L43-L49).
- **Component:** Fixture setup and CTest pass/fail policy.
- **Technical evidence:** Every setup failure calls `GTEST_SKIP()`, including backend creation, session creation, launch, loader continuation, symbol resolution, breakpoint creation, and worker stop. The CMake test has no Windows-only failure policy or required-test guard.
- **Expected behavior:** On a Windows integration build, missing DbgEng, missing debuggee, failed launch, or failed symbol setup should fail the integration test. Non-Windows builds may skip explicitly because the backend is unsupported, but a Windows run must not report green without exercising the backend.
- **Actual behavior:** A broken DbgEng installation, missing executable, failed PDB/symbol load, or backend regression can produce an all-skipped test executable that CTest reports as passed.
- **Impact:** CI can falsely claim debugger coverage while testing nothing.
- **Reproduction/failure scenario:** Remove `debugger_debuggee.exe` or make `create_win_dbg_eng()` return an error on Windows; all fixture tests skip and CTest can still pass.
- **Root cause:** `GTEST_SKIP()` is used as universal error handling instead of separating platform availability from integration setup failures.
- **Recommended fix:** Keep an explicit non-Windows skip test, but make Windows setup failures `ASSERT_TRUE`/`FAIL`; verify the fixture executable exists and require at least one executed test in CI.
- **Regression risks:** Developer machines without DbgEng need a clear opt-in/skip mechanism rather than silently green integration results.
- **Relevant tests/validation:** Existing focused CTest evidence is green, but the report cannot establish from the assertions alone that every environment would execute the backend.

### HIGH-TEST-002: The watchpoint test passes without proving a memory breakpoint fired

- **Status:** [x] Remediated; the test disables the unrelated entry breakpoint and asserts watchpoint ID/address/event
- **Source:** [`debugger_contract_tests.cppm:177-190`](debugger_contract_tests.cppm#L177-L190).
- **Component:** Data breakpoint/watchpoint integration coverage.
- **Technical evidence:** The test installs a watchpoint, leaves the fixture's code breakpoint enabled, calls `continue_execution()` twice, and accepts either `watchpoint` **or** `breakpoint` at lines 188-189. It never checks `StopReason.watchpoint`, the watchpoint ID, the access mode, the hit address, or a `WatchpointHitEvent`.
- **Expected behavior:** The test must demonstrate that a deterministic write to the watched address caused the stop, independently of code breakpoints.
- **Actual behavior:** The test passes if execution stops at the existing `debugger_test_entry` code breakpoint or any unrelated event.
- **Impact:** The mandatory memory-breakpoint/watchpoint capability is effectively untested.
- **Reproduction/failure scenario:** Remove or break the DbgEng data-breakpoint mapping while retaining the entry breakpoint; the test can still satisfy the OR assertion.
- **Root cause:** The test uses broad stop-kind acceptance to avoid synchronization ambiguity instead of disabling unrelated breakpoints and asserting the watchpoint identity/event.
- **Recommended fix:** Disable/remove the entry breakpoint, arrange a single deterministic write after the watched stop, then assert `StopReasonKind::watchpoint`, matching `WatchpointId`, address, access, and translated event payload.
- **Regression risks:** Hardware watchpoint size/alignment limitations may require a backend capability skip with an explicit reason, not acceptance of a code breakpoint.
- **Relevant tests/validation:** Current test execution passing does not prove data-breakpoint correctness.

### HIGH-TEST-003: Step-into and step-out tests still assert only a generic stop label

- **Status:** [ ] Partially remediated: Step Over now has a deterministic callee-completion/frame oracle; Step Into and Step Out still lack semantic address/frame assertions
- **Source:** [`debugger_contract_tests.cppm:241-313`](debugger_contract_tests.cppm#L241-L313).
- **Component:** Execution semantics tests.
- **Technical evidence:** `StepOverRunsPastCallWithoutEnteringCallee` resolves exported noinline caller/callee symbols, stops at the caller, steps until the callee marker changes, and asserts every reported top frame stays outside the callee. `StepIntoCompletesAtNextStop` and `StepOutCompletesAtCaller` still assert only `StopReasonKind::step_complete`.
- **Expected behavior:** Step Into must enter the intended callee and Step Out must return to the caller frame; Step Over must pass the call without exposing the callee as the stopped frame.
- **Actual behavior:** Step Over has the required regression oracle now, while any `step_complete` stop can still satisfy the generic Step Into and Step Out assertions.
- **Impact:** Incorrect Step Into or Step Out semantics can still pass this integration suite.
- **Root cause:** The original generic tests lacked symbol/frame oracles; this change added the requested Step Over scenario but did not broaden scope to the other step actions.
- **Recommended fix:** Add exported noinline Step Into/Out scenarios, assert the intended callee and caller frame/symbol, and compare the relevant pre/post instruction locations.
- **Regression risks:** `/Od` and PDB builds need stable symbol/address assertions; use exported noinline functions and explicit call markers.
- **Relevant tests/validation:** `StepOverRunsPastCallWithoutEnteringCallee` covers the call boundary; the named Step Into/Out cases remain the gaps.

### HIGH-TEST-004: Several mandatory debugger capabilities have no meaningful integration test

- **Status:** [ ] Partially remediated; process/register/memory/stack/timeout coverage expanded, but attach, heap, cancellation, event sink, and full breakpoint lifecycle remain
- **Source:** Test file overall, especially [`debugger_contract_tests.cppm:68-211`](debugger_contract_tests.cppm#L68-L211).
- **Component:** Coverage of the requested debugger contract.
- **Technical evidence:** There is no attach test, no pause-while-running test, no explicit termination-state/exit-code test, no memory-region test, no heap allocation/pointer test, no register context comparison across selected threads, no `RAX-R15`/`RBP`/`RFLAGS`/SIMD verification, no breakpoint disable/remove test, no watchpoint enable/remove test, no cancellation/concurrency test, and no event-sink/order test.
- **Expected behavior:** The suite should cover the required lifecycle, execution, process/thread context, register, memory/heap, stack, module, code-breakpoint, watchpoint, exception, event, and cleanup semantics through the generic interface.
- **Actual behavior:** The current suite is a successful local smoke path around one launch and one implicit current process.
- **Impact:** Important regressions in attach, pause, context isolation, memory maps, heap inspection, breakpoint lifecycle, event delivery, and cleanup can ship undetected.
- **Root cause:** Tests were added for happy-path values but not for operation boundaries, negative paths, or semantic oracles.
- **Recommended fix:** Add isolated fixtures/tests for every required capability, including a separate attach-spawn helper, a running worker pause scenario, heap pointer dereference, full x64 register set, memory-region permissions, breakpoint/watchpoint lifecycle, event sequencing, cancellation, and termination/detach state.
- **Regression risks:** Some DbgEng features are capability-dependent; skip only the specific unsupported test with a verified capability result, never the whole fixture.
- **Relevant tests/validation:** Existing CTest passing is insufficient evidence for the missing cases.

## medium

### MEDIUM-TEST-001: Fixture setup destroys the distinction between initial stop and target-ready stop

- **Status:** [ ] Remediation required
- **Source:** [`debugger_contract_tests.cppm:30-53`](debugger_contract_tests.cppm#L30-L53).
- **Component:** Launch/initial-stop determinism.
- **Technical evidence:** Setup launches, immediately continues once, resolves a symbol, installs the entry breakpoint, continues again, and leaves every test stopped at `debugger_test_entry`. The test named `LaunchStopsAndReportsProcess` therefore does not inspect the first launch stop as returned by `launch()`.
- **Expected behavior:** Launch should have a dedicated test for initial stop/process-created state, while a separate helper should advance to the worker barrier for tests that need ready threads.
- **Actual behavior:** Initial event reason, initial module state, and launch transition are hidden by fixture warmup; failures are skipped instead of diagnosed.
- **Impact:** Regressions in initial-break/loader/event ordering can pass unnoticed.
- **Root cause:** One fixture setup path is reused for all semantic stages.
- **Recommended fix:** Split fixtures into `LaunchedStoppedFixture` and `WorkerReadyFixture`; assert each transition and stop reason explicitly.
- **Regression risks:** The worker-ready helper must retain deterministic synchronization without relying on incidental thread callback stops.
- **Relevant tests/validation:** Launch test asserts only final stopped state and that at least one broad event kind exists.

### MEDIUM-TEST-002: Thread switching is not a context-isolation test

- **Status:** [ ] Remediation required
- **Source:** [`debugger_contract_tests.cppm:80-96`](debugger_contract_tests.cppm#L80-L96).
- **Component:** Thread selection/register context coverage.
- **Technical evidence:** The test selects another thread and compares only the returned `ThreadId`. It does not read IP/registers/stack before and after selection or prove that the selected thread's context differs and remains independent.
- **Expected behavior:** Selecting a thread should change the context queried by registers, IP, and stack without corrupting the other thread's context.
- **Actual behavior:** A backend that ignores `select_thread()` but returns the requested ID could pass.
- **Impact:** Required thread-context inspection is not verified.
- **Root cause:** The test treats identity selection as sufficient proof of context switching.
- **Recommended fix:** Capture register/IP/stack snapshots for two workers, select each, assert the selected context is returned, and restore the original thread.
- **Regression risks:** Worker code should publish distinguishable per-thread markers rather than relying on incidental register differences.
- **Relevant tests/validation:** No register or stack query follows `select_thread()`.

### MEDIUM-TEST-003: Memory and stack tests do not exercise heap or multiple frames

- **Status:** [ ] Remediation required
- **Source:** [`debugger_contract_tests.cppm:114-148`](debugger_contract_tests.cppm#L114-L148), debuggee [`data/debugger_debuggee.cpp`](data/debugger_debuggee.cpp).
- **Component:** Memory/stack coverage.
- **Technical evidence:** Memory test reads/writes only exported `g_debug_value`; stack test asserts `size() >= 1`, despite the debuggee containing nested calls and heap storage. No pointer is read from `g_heap_value`, no heap allocation is dereferenced, and no multiple-frame assertion exists.
- **Expected behavior:** Tests should prove virtual-memory access works for global and heap-backed addresses and that stack walking preserves nested frames.
- **Actual behavior:** A backend that supports one global read and a single frame but fails heap reads or unwinding can pass.
- **Impact:** Heap and meaningful stack inspection remain unverified.
- **Root cause:** The debuggee's heap/nested-call features are not connected to test oracles.
- **Recommended fix:** Export/resolve the heap pointer, read it through the generic API, assert nested frame symbols/levels, and verify stack behavior for another selected worker thread.
- **Regression risks:** Heap address must be captured while stopped and synchronized through the existing barrier.
- **Relevant tests/validation:** Current tests use only a fixed global symbol and first-frame address.

### MEDIUM-TEST-004: Module assertions do not verify base, size, symbol state, or event lifecycle

- **Status:** [ ] Remediation recommended; detached-process cleanup is fixed, but generic teardown still discards terminate errors
- **Source:** [`debugger_contract_tests.cppm:114-126`](debugger_contract_tests.cppm#L114-L126).
- **Component:** Module enumeration.
- **Technical evidence:** The test checks that one module path contains `debugger_debuggee` and that the module list is non-empty. It does not assert nonzero base/size, symbol state, load/unload events, or stable module identity.
- **Expected behavior:** Module tests should validate the fields the contract promises and event translation for load/unload where the fixture can exercise it.
- **Actual behavior:** An incorrect base/size or symbol flag can pass.
- **Impact:** Module mapping regressions are not detected.
- **Root cause:** Test assertion is only a name-presence smoke check.
- **Recommended fix:** Assert the fixture module's base/size/path, symbol behavior, and translated module event payload; use a capability-specific unload scenario if possible.
- **Regression risks:** System DLL symbol states may vary; assert only the fixture module's deterministic fields.
- **Relevant tests/validation:** Existing test passes without inspecting the returned base/size values.

## low

### LOW-TEST-001: Teardown ignores cleanup failures

- **Status:** [ ] Remediation recommended
- **Source:** [`debugger_contract_tests.cppm:56-60`](debugger_contract_tests.cppm#L56-L60).
- **Component:** Fixture cleanup.
- **Technical evidence:** `terminate()` is called through `static_cast<void>` and its error is discarded.
- **Expected behavior:** Integration tests should report cleanup failures and distinguish a clean exit from forced cleanup.
- **Actual behavior:** Termination regressions can be hidden after a passing test body.
- **Impact:** Resource/lifecycle defects may not fail CI.
- **Root cause:** Teardown was made best-effort without recording diagnostics.
- **Recommended fix:** Record cleanup errors with `ADD_FAILURE()` or use a fixture cleanup assertion while avoiding masking the primary failure.
- **Regression risks:** Tests that intentionally detach should continue to skip termination and verify the detached process cleanup separately.
- **Relevant tests/validation:** No teardown result is asserted.

## Verified Strengths

- [x] Tests import the generic contract and do not include `dbgeng.h` or use native DbgEng constants.
- [x] The debuggee is a real symbolized MSVC executable with multiple functions, nested calls, heap/global data, loops, three worker threads, synchronization, and a controlled exception.
- [x] The fixture uses explicit worker synchronization rather than arbitrary long sleeps.
- [x] Tests are split into logically focused cases rather than one monolithic test.
- [x] The suite exercises real launch, memory read/write, module/stack queries, code breakpoints, stepping, watchpoint setup, exception translation, thread selection, and detach paths.

## Validation Results

- [x] Test source, fixture build script, debuggee source, and CMake registration inspected.
- [x] Existing focused debugger test evidence was reviewed; the available run reported passing tests.
- [x] Full CTest validation: **50/50 passed**, including `win_dbg_eng_tests` in 4.34 seconds after detached-process cleanup.
- [ ] No test was found for attach, pause while running, heap memory, memory regions, register writes, event sink ordering, cancellation, or concurrent command safety.

## Unresolved Questions and Residual Risks

- [ ] Decide whether unsupported DbgEng capabilities should be reported as per-test capability skips or hard failures for this Windows backend.
- [ ] Add a process-spawn helper for attach tests that does not call DbgEng directly.
- [ ] Establish stable symbol/address or call-marker oracles for stepping tests.

## Final Follow-up Decision

- [ ] Fix `HIGH-TEST-001`, `HIGH-TEST-002`, `HIGH-TEST-003`, and `HIGH-TEST-004` before using the suite as acceptance evidence for a production debugger.

## Review Addendum: Main-Module Identity Contract (2026-09-27 UTC)

### Review Metadata And Scope

- [x] Scope confirmed: the changed `EnumeratesModulesAndStackFrames` assertion in [`debugger_contract_tests.cppm`](debugger_contract_tests.cppm).
- [x] Reviewer/date: Codex implementation self-review, 2026-09-27 UTC.
- [x] Reviewed diff: current uncommitted WinDbgEng contract-test change in the isolated backend worktree.
- [x] Assumptions: the fixture is built at [`data/debugger_debuggee.exe`](data/debugger_debuggee.cpp) from [`data/build.bat`](data/build.bat), and its main module should resolve to that same executable.
- [x] Source inspection: fixture setup, module enumeration, absolute-path assertion, and filesystem-equivalence error handling were inspected.
- [x] Test inspection: the assertion distinguishes a missing module from a path mismatch and includes the module path in failures.
- [x] Validation status: focused debugger build/test passed; the focused RPC integration separately passed the runtime listing breakpoint hit and step-over check.
- [x] Areas not inspected: previously recorded broad native debugger coverage gaps outside this module identity assertion.

### Findings By Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No new findings in this diff. `HIGH-TEST-003` and `HIGH-TEST-004` remain partially open for other execution semantics and contract areas.

#### medium

- [x] No new findings in this diff. `MEDIUM-TEST-001` through `MEDIUM-TEST-004` remain as previously recorded.

#### low

- [x] No findings in this diff.

### Verified Strengths

- [x] The test no longer accepts any path containing the fixture name as sufficient identity.
- [x] It requires an absolute path and checks filesystem equivalence against the fixture executable.
- [x] The broader RPC integration now verifies a persisted listing breakpoint hits at the runtime address and step-over advances the IP.

### Reviewed Areas With No Findings

- [x] Module discovery assertion in [`debugger_contract_tests.cppm`](debugger_contract_tests.cppm#L168).
- [x] Fixture path/build setup in [`CMakeLists.txt`](CMakeLists.txt) and [`data/build.bat`](data/build.bat).
- [x] Runtime mapping regression in [`backend_service_integration_tests.cppm`](../../../../runtime/rpc/tests/backend_service_integration_tests.cppm#L2730).

### Validation Results

- [x] `build.bat debugger`: passed, including the module full-path contract.
- [x] `build.bat rpc_debugger`: passed, including the native listing breakpoint hit and step-over scenario.
- [x] `git diff --check`: passed.
- [x] No real frontend E2E tests were run.

### Unresolved Questions And Residual Risks

- [x] The full-path contract is validated for the checked-in ASCII-named Windows fixture.
- [x] Previously recorded broad DbgEng test gaps remain; this adds image identity coverage but does not replace the other pending scenarios.

### Remediation Tracking And Final Follow-Up Decision

- [x] The Step Over portion of `HIGH-TEST-003` is remediated by `StepOverRunsPastCallWithoutEnteringCallee`.
- [ ] The remaining Step Into/Out coverage in `HIGH-TEST-003`, `HIGH-TEST-004`, and `MEDIUM-TEST-001` through `MEDIUM-TEST-004` remain follow-up items; the earlier `HIGH-TEST-001`/`002` statuses are preserved above.

## Self-Review Addendum: Step Over Regression Contract (2026-09-29 UTC)

### Review Metadata And Scope

- [x] Scope confirmed: [`debugger_contract_tests.cppm`](debugger_contract_tests.cppm), [`data/debugger_debuggee.cpp`](data/debugger_debuggee.cpp), [`data/build.bat`](data/build.bat), and [`CMakeLists.txt`](CMakeLists.txt).
- [x] Reviewed diff: current task's new caller/callee fixture, exported completion marker, and semantic Step Over test.
- [x] Reviewer/date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: the fixture executable and PDB are rebuilt from the debuggee source with the checked-in test-data build script; exported noinline symbols give a stable call-boundary oracle.
- [x] Source inspection: caller/callee control flow, exported marker, fixture invocation, breakpoint setup, step loop, and stack-frame assertions were inspected.
- [x] Test inspection: setup and teardown behavior, assertions, and the focused CTest invocation were inspected.
- [x] Validation status: the focused semantic test and full backend suite results are listed in the execution report.
- [x] Areas not inspected: other Windows versions/DbgEng installations and non-Windows behavior were not exercised.

### Findings By Severity

#### critical

- [x] No new findings in this diff.

#### high

- [x] `HIGH-TEST-003` is partially remediated: the Step Over call-boundary gap is closed by this test; its Step Into and Step Out portions remain open.

#### medium

- [x] No new findings in this diff.

#### low

- [x] No new findings in this diff.

### Finding: HIGH-TEST-003 (partial) — Step Into and Step Out still lack semantic oracles

- [x] Severity and title: high — Step Into and Step Out still lack semantic oracles; Step Over is covered by this change.
- [x] Source: [`debugger_contract_tests.cppm`](debugger_contract_tests.cppm), `StepIntoCompletesAtNextStop`, `StepOutCompletesAtCaller`, and `StepOverRunsPastCallWithoutEnteringCallee`; [`data/debugger_debuggee.cpp`](data/debugger_debuggee.cpp), `debugger_step_over_caller` and `debugger_step_over_callee`.
- [x] Affected component: generic WinDbgEng execution-semantics integration coverage.
- [x] Technical evidence: Step Over asserts that the callee marker changed and no stop frame names the callee. Step Into and Step Out still assert only the generic step-complete reason.
- [x] Expected behavior: the test suite should distinguish entering a callee, passing a call without stopping inside it, and returning to the caller.
- [x] Actual behavior: the requested Step Over scenario has that distinction; the other two action tests can still accept an unrelated step-complete stop.
- [x] Impact: this task's Step Over regression is detectable; independent Step Into/Out regressions remain possible.
- [x] Reproduction/failure scenario: alter Step Into or Step Out to stop at a different instruction while still returning `step_complete`; their current generic assertions can pass.
- [x] Root cause: the original tests lacked symbol/frame oracles for all three actions; the current task added the Step Over oracle only.
- [x] Recommended fix: add dedicated noinline scenarios and assert callee/caller frames or exact symbol-relative locations for Step Into and Step Out.
- [x] Regression risks: symbol/PDB assertions must remain stable under the fixture build configuration and avoid compiler inlining.
- [x] Relevant tests/validation: focused `DebuggerFixture.StepOverRunsPastCallWithoutEnteringCallee` passed; the remaining generic tests continue to execute in the full debugger suite.

### Verified Strengths

- [x] The test disables the unrelated entry breakpoint before running to the exported caller breakpoint.
- [x] The completion marker proves execution crossed the known callee body rather than stopping early.
- [x] Each step result must report step completion, and each resulting top frame is checked against the callee symbol.
- [x] The fixture uses exported `noinline` functions so source optimization does not erase the test call boundary.

### Reviewed Areas With No Findings

- [x] The fixture build script is the existing supported path for refreshing the executable, import library, and PDB after source changes.
- [x] The test has a bounded step loop and emits a clear failure if the marker is never set.
- [x] The test is registered in the existing WinDbgEng CTest executable; no new target or dependency was required.

### Validation Results

- [x] `build.bat debugger --gtest_filter=DebuggerFixture.StepOverRunsPastCallWithoutEnteringCallee`: passed after rebuilding the fixture.
- [x] `build.bat debugger --gtest_filter=DebuggerFixture.*`: passed.
- [x] Full backend `build.bat all`: final result recorded in the task report.
- [x] C++ formatting and read-only tidy validation are recorded in the task report.

### Unresolved Questions And Residual Risks

- [x] The test validates the current Windows DbgEng engine and checked-in fixture; other platform/engine variants were not run.
- [x] Step Into/Out semantic coverage remains the residual portion of `HIGH-TEST-003`.

### Final Follow-Up Decision

- [x] No critical or new medium finding IDs require remediation in this diff.
- [ ] Continue `HIGH-TEST-003` remediation for Step Into/Out; existing `HIGH-TEST-004` and medium findings remain as previously recorded.
