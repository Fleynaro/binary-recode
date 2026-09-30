# Execution Report: TTD Step Over and Line Granularity

## Task Statement

Fix offline TTD debugging so Step Over does not behave like Step Into at calls and Step Out returns from the current function. Investigate the reported line-level granularity behavior that jumps to an unrelated location, determine whether it is coupled to the stepping defect, and add meaningful backend tests in win_ttd and/or runtime/rpc as appropriate. Validate the affected backend and frontend behavior; do not run frontend end-to-end tests.

The user attached a VS Code screenshot showing a stopped TTD session at runtime address `0x7ff648fb1769`, mapped to `FUN_140001750.cpp:26` on the source call `filler_engine_d();`. The matching listing instruction at preferred address `0x140001769` is a `CALL` to `0x140001060`. A red arrow marks execution appearing to move into a callee while using Step Over. The Debug Console also shows a variable storage diagnostic; it is not the stated stepping symptom.

## Execution Timeline

- 2026-09-30 08:05:44 UTC: Started investigation and created this report before code inspection.
- Traced trace Step Over through the DAP adapter, `debug/session/step`, the replay contract, and the Windows TTD implementation. Found that the adapter issued `debug/session/trace/step` with `count: 1`, so the backend faithfully replayed a single instruction and entered calls.
- Found that line mode additionally polled stack depth and batched raw trace steps. On this trace the stack walker exposed only the current frame, so it could neither identify a call return nor reliably stop at the original source line. Changed line mode to repeat the call-aware backend Step Over operation until the current PC leaves the current source line's mapped runtime address set.
- Added replay-contract Step Over and Step Out tests plus an RPC integration test that exercises both operations against a real recorded TTD trace.
- The first native compile identified two TTD SDK type mismatches (`UniqueThreadId` namespace and the strong `GuestAddress` zero value); both were corrected. The subsequent focused build passed.
- The first complete `ttd_all` CTest run took approximately 354.65 seconds and failed three targets: `win_ttd_tests` and `recode_runtime_rpc_tests` had new assertions that assumed StackWalk64 would expose two frames, and `win_dbg_eng_tests` had an unrelated session-shutdown failure under full-suite load. Replaced stack-depth expectations with direct return-address assertions and independently reran the DbgEng test successfully.
- Real-trace focused TTD tests passed (2/2, approximately 0.49 seconds); the complete win_ttd target passed (approximately 0.75 seconds); the RPC Step Over/Step Out integration scenario passed (approximately 3.67 seconds); and the isolated DbgEng shutdown test passed (approximately 0.39 seconds).
- Frontend typecheck passed (approximately 1.94 seconds), targeted trace stepping tests passed (13/13, approximately 1.46 seconds), and the complete frontend unit suite passed (approximately 289 tests across root helpers, webview, and extension, roughly 145 seconds). Frontend end-to-end tests were not run.
- The final full `build.bat ttd_all` run rebuilt the changed C++ modules and test executables, recorded its TTD fixture, and passed all 56/56 CTest targets. CTest took 306.33 seconds; the RPC integration target took 300.24 seconds.
- Final read-only clang-tidy wrapper runs exited 0. Their documented limitation remains: MSVC module consumers were skipped because clang-tidy cannot parse their `.ifc` imports.
- Final backend and frontend `git diff --check` runs passed. Module-local self-review addenda were completed for core contracts, win_ttd, RPC, and the VS Code extension.

## Implementation Details

- Added explicit `step_over()` and `step_out()` operations to [`core/contracts/debugger.cppm`](../core/contracts/debugger.cppm) so TTD stepping semantics are represented in the replay-session contract rather than emulated by the frontend.
- Implemented thread-aware Step Over and Step Out in [`services/debugger/win_ttd/win_ttd.cppm`](../services/debugger/win_ttd/win_ttd.cppm). TTD call/return callbacks identify calls and the selected thread's return boundary. Step Over runs through a call to its fall-through address; Step Out tracks nested calls and stops when the current frame returns. This avoids relying on incomplete stack-unwind snapshots. Private execute watchpoints are used only as an internal completion signal.
- Extended [`runtime/rpc/debugger_sessions.cppm`](../runtime/rpc/debugger_sessions.cppm) and [`runtime/rpc/API.md`](../runtime/rpc/API.md) with trace `over` and `out` actions. Counted forward/backward/into replay remains available. Internal step watchpoints are reported as completed unless an enabled logical breakpoint is present; breakpoint hit counting and one-shot cleanup are shared with trace Continue.
- Changed [`re-vscode/extension/src/debugAdapter.ts`](../../re-vscode/extension/src/debugAdapter.ts) to delegate Step Over and Step Out to the backend. In line mode it repeats call-aware Step Over while the selected thread's instruction remains in the source line's mapped address set; it no longer infers call depth from StackTrace or advances raw trace positions in batches.
- Added documented real-trace tests in [`services/debugger/win_ttd/tests/replay_contract_tests.cppm`](../services/debugger/win_ttd/tests/replay_contract_tests.cppm) and [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm), and adapter routing/line-loop tests in [`re-vscode/extension/tests/debugAdapterTrace.test.ts`](../../re-vscode/extension/tests/debugAdapterTrace.test.ts). The fixture enters `compute_value` through `debugger_test_entry`; Step Out passes through its nested `worker_nested` and `worker_leaf` calls before checking the original caller return address.
- Updated the contract, TTD service, port, and RPC test documentation in `core/contracts/README.md`, `services/debugger/win_ttd/README.md`, `services/debugger/win_ttd/GHIDRA_PORT.md`, and `runtime/rpc/tests/README.md`.

## Problems and Resolutions

- **Step Over entered calls:** The trace adapter used a one-instruction replay endpoint for F10. Added an explicit backend operation based on TTD call/return events, with a thread-filtered return-address completion watchpoint.
- **Line mode jumped unexpectedly:** The previous frontend mixed stack-depth polling with raw replay batches. StackWalk64 did not consistently provide deeper frames in the fixture, making the frontend's inferred call depth unreliable. Line mode now repeats the same backend call-aware Step Over until the selected thread leaves the current line's mapped instruction addresses.
- **Step Out could not depend on stack depth:** The fixture's StackWalk64 data contained only the current frame. Step Out now tracks the selected thread's nested calls from the current position using TTD call/return callbacks, and stops at the return address reported for the current frame.
- **Initial test assumptions failed:** The first full suite exposed that the tests expected two stack frames that the supported trace did not expose. Tests now read the return address from the x64 callee-entry stack and compare the replay PC directly. The corresponding initial failures are recorded rather than concealed.
- **Unrelated DbgEng test flake in the first full run:** `SessionShutdownResolvesPendingTask` failed once while the full suite ran with broad parallelism, then passed in isolation and again in the final full suite (`win_dbg_eng_tests` passed in 4.15 seconds).
- **Toolchain compile errors:** The first two `build.bat ttd_replay --no-test` attempts failed in 9.14 and 6.81 seconds: the code used the wrong namespace for `UniqueThreadId` and compared a strongly typed TTD address against an integer literal. Corrected the namespace and use `TTD::GuestAddress{}`; the next focused build passed in 7.78 seconds and the final full build passed.
- **Review search command quoting:** One `rg` command passed its alternation through PowerShell/cmd quoting incorrectly and exited in about 0.30 seconds. Repeated the lookup with `Select-String`; no source change or validation result depended on the failed search.

## Validation

- `cmd /c "build.bat ttd_replay --gtest_filter=ReplayTraceFixture.StepOverRunsThroughCallOnTheSelectedThread:ReplayTraceFixture.StepOutReturnsToTheSelectedThreadCaller"` with `TTD_TEST_TRACE` set to the generated fixture: passed, 2/2 tests, approximately 0.49 seconds.
- `build.bat ttd_replay` with the same trace: passed, approximately 0.75 seconds.
- `build.bat rpc --gtest_filter=BackendServiceIntegrationTest.RecordedTraceRpcStepOverAndOutStayAtCallerBoundaries` with the same trace: passed, approximately 3.67 seconds.
- `build.bat debugger --gtest_filter=DebuggerFixture.SessionShutdownResolvesPendingTask`: passed, approximately 0.39 seconds.
- `pnpm --filter recode-vscode typecheck`: passed, approximately 1.94 seconds.
- `pnpm --filter recode-vscode exec tsx --test tests/debugAdapterTrace.test.ts tests/debugAdapterStepGranularity.test.ts tests/debugStepGranularityContext.test.ts tests/debugStepGranularityContribution.test.ts`: passed, 13/13 tests, approximately 1.46 seconds.
- `pnpm test:unit`: passed. Root helper tests: 14; webview Vitest: 203 tests across 21 files; extension/source mapping Node tests: 72. Frontend E2E was intentionally not run, as requested.
- `cmd /c format.bat core`, `cmd /c format.bat debugger`, and `cmd /c format.bat rpc`: each ran once and completed. Prettier completed once on the modified TypeScript files. Formatter-only changes in two unrelated core files were discarded after review.
- `cmd /c "tidy.bat core --check"`: final verified run exited 0; processed 0 files and skipped 144 module consumers.
- `cmd /c "tidy.bat debugger --check"`: final verified run exited 0; processed 0 files and skipped 18 module consumers.
- `cmd /c "tidy.bat rpc --check"`: final verified run exited 0; processed 1 file and skipped 22 module consumers. The three wrappers were first invoked together with output too large to inspect; each was rerun and its final exit/result was captured.
- `cmd /c "build.bat ttd_all"`: run twice. The first full run failed the new stack-depth-dependent assertions in TTD/RPC and the unrelated DbgEng shutdown test (CTest took approximately 354.65 seconds). Focused rechecks passed; the second full run passed all 56/56 targets (CTest 306.33 seconds, including the 300.24-second RPC target).
- `git diff --check`: passed in both backend and frontend worktrees.

## Performance and Process Reflection

- Elapsed wall time from report creation at 08:05:44 UTC through final review/documentation at 09:23:42 UTC was 1 hour 17 minutes 58 seconds.
- Estimated non-overlapping effort: investigation, trace/source diagnosis, and final review, about 20 minutes; implementation, tests, and documentation/review edits, about 31 minutes; compilation/build and trace setup excluding test execution, about 11 minutes; time waiting for validations, about 13.5 minutes; environment/tooling and final diff/report checks, about 1.8 minutes. These buckets are estimates and total about 77 minutes.
- Exact longer validation durations: first full CTest 354.65 seconds (failed); final full CTest 306.33 seconds (passed); RPC integration in the final run 300.24 seconds; frontend unit suite roughly 145 seconds. The combined wait for these validations was about 13.4 minutes. The other time was spent investigating, editing, rebuilding, and reviewing.
- Focused native checks completed in under 4 seconds per target. They were used first to validate the return-address behavior quickly; the full CTest suite was run twice because the first run exposed invalid stack-frame assumptions and a parallel-load DbgEng failure.
- Three `build.bat ttd_replay --no-test` compile attempts were needed: two failed (9.14 and 6.81 seconds) on SDK type mismatches, then one passed (7.78 seconds). `build.bat ttd_all` ran twice, first failing and finally passing all 56 tests. TTD, RPC, and isolated DbgEng filtered tests each passed once after the fixes. Frontend typecheck, targeted tests, and full unit suite each passed once. Each final tidy wrapper was rerun once after the initial combined output was truncated.
- No parallel agents or worktree conflicts were involved. The paired backend/frontend worktree was already established. CMake regenerated and rebuilt 422 native actions, adding a few minutes beyond the focused builds. The build script supplied an explicit unrestricted `ctest --parallel`, so the attempted `CTEST_PARALLEL_LEVEL=4` limit did not apply; nevertheless, the final suite passed.
- Frontend end-to-end tests were intentionally skipped per the task constraint. The full native suite includes its own architecture end-to-end target, which passed; TTD-specific checks used a generated local trace. No other final validation was intentionally omitted.
- For a similar task, a short design spike against TTD's call/return callback and the fixture's actual StackWalk64 output before writing tests would avoid the initial failed stack-depth assumptions and one costly full-suite rerun.
- The final status scan used rg with a no-match pattern and returned its normal exit code 1 because the report contained no unfinished-status markers; the explicit PowerShell section/status validation then exited 0. One earlier rg alternation also failed due to shell quoting and was rerun with Select-String.

## Final Outcome

Step Over now runs through a CALL to the caller's next instruction, Step Out returns to the caller boundary, and line mode repeats call-aware steps until leaving the source line's mapped address set. The final backend suite passed 56/56 CTest targets; focused real-trace TTD/RPC tests and frontend unit/type checks passed; read-only clang-tidy wrappers and both worktree diff checks exited successfully. Frontend end-to-end tests were not run. Module-local self-review reports found no open critical, high, medium, or low findings for this diff. The remaining risks are the documented x64 TTD callback surface, the bounded one-million replay-step search, and line stepping's dependence on complete source-line mappings.
