# Execution Report: Debugger Step Over and Granularity Control

## Task Statement

Fix two online win_dbg_eng debugger issues in the paired backend/frontend worktree: Step Over (F10) must stay out of called functions, and the debug toolbar must provide a way to select instruction- or line-level stepping as it did before. Run all applicable tests, but do not run frontend end-to-end tests.

## Execution Timeline

- 2026-09-29 23:08:04 UTC: Started the task and created this report before investigation.
- 2026-09-29 23:32:33 UTC: Traced F10 from the DAP next request through the live RPC action and DbgEng execution status. Added a noinline caller/callee fixture and found its prebuilt executable must be refreshed with the module fixture build script before the test sees new exported symbols.
- 2026-09-29 23:32:33 UTC: Restored the intended instruction-level toolbar icon with the valid Codicon symbol-numeric, made toolbar context initialization use the newly started session directly, added DAP stack-depth recovery when a live provider stops inside a callee, and added regression tests for F10 routing, callee recovery, and toolbar contributions.
- 2026-09-29 23:43 UTC: Ran the full backend build and CTest suite successfully (56/56). Completed frontend unit/type/lint validation, reviewed the paired diffs, and updated the module-local review reports.
- 2026-09-29 23:50 UTC: Rechecked both worktree diffs and completed report/review consistency checks.

## Implementation Details

The backend worktree adds a deterministic exported noinline caller/callee pair and a DbgEng contract test that steps through the caller until the callee's marker changes, asserting no stop frame names the callee. The frontend worktree adds a DAP Step Over recovery path: it records the current stack depth, issues normal backend Step Over, and uses Step Out only if the provider reports a completed stop at a deeper frame. Non-step stops in the callee are surfaced unchanged so user breakpoints and exceptions remain visible. The live toolbar now uses the valid symbol-numeric Codicon for instruction mode, retains list-ordered for line mode, requires inDebugMode, and initializes visibility from the session that just started. Tests cover the DAP Next/F10 route, recovery via Step Out, and both toolbar manifest actions. See the paired frontend [debug adapter](../../re-vscode/extension/src/debugAdapter.ts), [extension activation](../../re-vscode/extension/src/extension.ts), and [toolbar contribution test](../../re-vscode/extension/tests/debugStepGranularityContribution.test.ts); backend references are [DbgEng tests](../services/debugger/win_dbg_eng/tests/debugger_contract_tests.cppm) and [debuggee fixture](../services/debugger/win_dbg_eng/tests/data/debugger_debuggee.cpp).

## Problems and Resolutions

- The first focused C++ test run failed because the new test symbols were absent from the fixture executable. CMake intentionally treats the debugger fixture as prebuilt; rebuilding it with tests/data/build.bat resolved the setup mismatch, after which the semantic test passed.
- The first frontend ESLint command supplied paths relative to the workspace root after pnpm had changed into the extension package; rerunning with package-relative paths passed.
- The first typecheck after adding DAP recovery rejected the RPC union type because trace and live steps share one route signature. Explicitly narrowed live step/step-out results using the live stop-reason discriminator; typecheck and focused tests then passed.
- Final diff checks caught an extra blank line at the end of two frontend review reports; it was removed and the final checks passed. Two review commands also used backend-relative paths while pointed at the frontend worktree (and one frontend report read used the wrong module subdirectory); rerunning from the correct worktree/path resolved the inspection errors.
- The first attempt to append backend review notes also used a frontend-root path and failed without changing files. The notes were then added to the correct backend module reports.

## Validation

- `build.bat debugger --gtest_filter=DebuggerFixture.StepOverRunsPastCallWithoutEnteringCallee`: first attempt failed after CTest reported the new symbols were missing (0.33 seconds); the checked-in debuggee binary had not yet been rebuilt. After `tests/data/build.bat` passed in 2.97 seconds, the filtered native test passed (CTest 0.31 seconds; command about 7.5 seconds).
- `build.bat debugger --gtest_filter=DebuggerFixture.*`: passed the WinDbgEng generic contract suite, including the new real-call Step Over test; CTest reported 1/1 executable passing in 4.19 seconds (command about 11.5 seconds).
- `build.bat all`: full backend build and CTest passed, 56/56 targets; CTest time was 388.53 seconds. The slowest target, `recode_runtime_rpc_tests`, took 382.72 seconds.
- `pnpm --filter recode-vscode exec tsx --test tests/debugAdapterStepGranularity.test.ts tests/debugStepGranularityContribution.test.ts`: passed 4/4. Coverage includes line mode, F10-to-over routing, recovery when the backend stops in a callee, and toolbar contributions.
- `pnpm --filter recode-vscode test`: passed 60/60 before adding the final recovery case; the final frontend workspace unit run below includes all 61 extension tests.
- `pnpm test:unit`: passed. Results were 12/12 tooling tests, 203/203 WebView tests, and 61/61 extension tests; WebView Vitest reported 112.62 seconds.
- `pnpm typecheck` and `pnpm lint`: both passed across the frontend workspace. The extension-only typecheck initially failed once after recovery was added (1.9 seconds) because the RPC result union includes both live and trace results; explicit narrowing fixed it. The final typecheck passed.
- Targeted Prettier checks, focused ESLint, `format.bat debugger`, and final backend/frontend `git diff --check` passed. `tidy.bat debugger --check` exited successfully but clang-tidy processed zero files and skipped 18 module/fixture consumers because of the MSVC IFC limitation.
- Frontend end-to-end suites were not run, as requested.

## Performance and Process Reflection

Total elapsed time was about 43 minutes (from 23:08:04 to 23:51 UTC; endpoint rounded to the minute). Approximate effort split: 11 minutes tracing the existing debugger and toolbar paths, 11 minutes implementation and regression coverage, 13 minutes running builds/tests and handling fixture/typecheck issues, and 8 minutes final review/report updates. The longest wait was the full backend CTest run (388.53 seconds, including the 382.72-second RPC integration target); frontend unit validation took roughly two minutes, with the WebView suite accounting for 112.62 seconds. Final command counts: `build.bat all` once; filtered debugger test twice (one stale-fixture failure, one pass); broad debugger filter once; fixture build once; full frontend `pnpm test:unit`, workspace typecheck, and lint once each; final focused TypeScript tests once; extension package suite once before the final extra case; extension-only typecheck three times (one pre-change pass, one union-type failure, one corrected pass); targeted ESLint twice (one wrong-path failure, one pass); C++ format and tidy wrappers once each. Focused checks were used while iterating and full backend/frontend unit suites were reserved for final validation. Fixture rebuild setup, extension package working-directory paths, and a shared live/trace RPC type were each corrected before final validation. No parallel worktree conflicts occurred. A future run can save time by refreshing the fixture immediately after its source changes and by running the slow RPC integration separately while the remaining backend tests execute.

## Final Outcome

Both requested regressions are addressed. Live Step Over retains the provider's native operation and unwinds only when a completed stop is reported at a deeper stack depth; the instruction/line selection actions are present in the live debug toolbar with corrected context initialization. The backend caller/callee test proves Step Over does not stop inside its noinline callee. All frontend unit, typecheck, lint, focused formatting, focused debugger tests, and all 56 backend CTest targets passed. Frontend e2e was intentionally not run. The toolbar contribution was verified by manifest tests, not by clicking it in a headed VS Code session. `tidy.bat debugger --check` could not analyze MSVC module consumers in this environment.

