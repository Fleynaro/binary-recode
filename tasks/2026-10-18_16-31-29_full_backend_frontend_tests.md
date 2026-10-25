# Backend and Frontend Validation

## Task Statement

Run the complete backend test suite, including backend end-to-end tests. Run the complete frontend checks while excluding the general frontend E2E suite, then run frontend E2E focused on Listing and fix any failures. The user's latest instruction authorizes focused Listing E2E coverage for listing performance, scrollbar behavior, and flow navigation. After the requested checks pass, launch `pnpm run dev:extension:real:ready`.

Keep resource use bounded: run commands serially, reuse the existing paired worktree and single backend `build` directory, and do not run stress tests. Continue only through roadmap task T18; do not start later items. Ignore compatibility with the superseded storage model and clauses requiring a hypothesis system.

## Execution Timeline

- 2026-10-18 16:31:29 UTC — Started this validation task and created this report before investigation.
- 16:32–16:45 UTC — Confirmed the paired worktree, existing backend `build`, and 62 registered backend CTest targets. The first full-build preparation failed at `fixture_tests.cppm` because an anonymous namespace was left open. Closed it; focused storage-scaling validation passed.
- 16:46–16:57 UTC — Rebuilt all backend targets serially. CMake emitted module-location disagreement diagnostics for two analyzer modules, but Ninja completed.
- 16:57–17:36 UTC — Ran the unfiltered backend suite once: 62 targets, 57 passed and 5 failed. CTest reported 2,259.66 seconds. The failures covered 16 cases across runtime, debugger, project, RPC, and architecture-report targets.
- 17:36–20:43 UTC — Investigated and fixed the failed cases with focused reruns. Reproduced the short imported-wrapper decoding error, corrected the decompiler's one-instruction boundary check, restored affected report snapshots, and verified the targeted RPC and whole-corpus report tests. Per the user's instruction, did not rerun the full backend suite after focused failures passed.
- 20:43–21:05 UTC — Started frontend validation serially. Fixed lint errors, corrected unsafe stream/timestamp typing, moved mutable React ref writes into effects, handled navigation promises, and removed unused declarations. Typecheck passed. The repository-wide format check reported 97 files.
- 20:53–21:02 UTC — The combined frontend unit command ran 20 Node tests and all 331 webview tests successfully but ended with Vitest's worker `onTaskUpdate` timeout. Reran the webview suite separately (331/331 passed) and the extension unit suite separately (21/21 passed).
- 21:02–21:05 UTC — Frontend build, integration checks, VS Code integration (12 tests), and mock-backend CTest (2 tests) passed.
- 21:05–21:08 UTC — Ran Listing performance E2E (1/1) and Listing scrollbar E2E (1/1). The first run downloaded VS Code 1.137.0 (about 340 MB) and ChromeDriver (about 10 MB) into the shared E2E cache; later runs reused it.
- 21:08–21:13 UTC — First Listing flow E2E run had 4 failures. Evidence showed ordinary address navigation was redirecting an instruction target to its function header, and the loading assertion counted offscreen overscan placeholders.
- 21:13–21:21 UTC — Changed navigation so instruction ownership metadata does not redirect ordinary address/flow navigation; added unit coverage. Added bounded DOM diagnostics to Listing flow E2E to capture rows and viewport state on timeout.
- 21:21–21:26 UTC — Second Listing flow run passed 8/9. The diagnostic showed the last failure had a fully ready visible range, with seven loading placeholders only above the viewport in overscan.
- 21:26–21:29 UTC — Corrected the E2E readiness assertion to count only skeleton rows intersecting the viewport. Final Listing flow run passed 9/9. Focused CodeDataListing unit tests passed 48/48, full lint passed with 0 errors, and E2E TypeScript compilation passed.
- 21:29–21:31 UTC — `pnpm run dev:extension:real:ready` completed successfully, reused `C:\RE\wt\storage-scaling\re\build`, and launched the VS Code Extension Development Host in ready mode.
- 2026-10-18 21:31:54 UTC — Final report update; total elapsed wall time from task start was 5 hours 00 minutes 25 seconds.

## Implementation Details

- Backend fixes and regression coverage are in [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm), [functions.cppm](../runtime/rpc/service/functions.cppm), [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), [backend_service_report_tests.cppm](../runtime/rpc/tests/integration/backend_service_report_tests.cppm), and [end_to_end_tests.cppm](../tests/integration/end_to_end_tests.cppm). The decompiler now distinguishes a genuinely single decoded instruction from a short multi-instruction body, and report generation retains imported tail-wrapper calls and source mappings. Reviewed report baselines were updated under [native-function-report-generation](../tests/integration/reports/native-function-report-generation/).
- Frontend lint/type fixes and listing behavior changes are in [CodeDataListing.tsx](../re-vscode/webview/src/components/CodeDataListing.tsx), [ListingScrollbar.tsx](../re-vscode/webview/src/components/ListingScrollbar.tsx), [HexIntegerInput.tsx](../re-vscode/webview/src/components/HexIntegerInput.tsx), [observabilityClient.ts](../re-vscode/extension/src/observabilityClient.ts), and related files. Function identity is used to resolve a header only for explicit function-header navigation; ordinary instruction navigation keeps its resolved instruction row selected.
- Regression coverage is in [codeDataListing.test.tsx](../re-vscode/webview/tests/codeDataListing.test.tsx) and [listing-flow.test.ts](../re-vscode/e2e/listing-flow.test.ts). The flow test now reports a bounded DOM snapshot on timeout and checks visible loading rows without treating offscreen overscan placeholders as visible content.
- All build and test logs were written beneath the one existing backend build tree at [`build/logs`](../build/logs/). E2E runtime cache and test artifacts remain in the frontend checkout's designated E2E directories.

## Problems and Resolutions

- **Initial C++ build error:** `fixture_tests.cppm` did not close its anonymous namespace. Added the missing close; focused storage-scaling tests and the subsequent all-target build passed.
- **CMake module-location diagnostics:** CMake reported disagreement for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`. Ninja and subsequent builds completed successfully. These diagnostics were not addressed by this task.
- **Initial backend full-suite failures:** `recode_runtime_tests` had 7 failing cases, `win_dbg_eng_tests` 1, `recode_project_tests` 1, `recode_runtime_rpc_tests` 4, and `architecture_end_to_end_tests` 3. Focused runs for these failures passed after the implementation/test fixes; see the validation logs below. The user explicitly requested focused reruns before moving to frontend, so the full suite was not rerun after those focused passes.
- **Frontend lint:** The first full lint reported 61 errors and 9 warnings. ESLint auto-fixes removed 24 straightforward issues; targeted source changes resolved the remaining errors. Final full lint reported 0 errors and 7 React-hook warnings.
- **Frontend formatting check:** `pnpm format:check` failed on 97 files across the checkout, including unrelated files. No formatter was applied because the user requested test fixes and the repository check exposed broad pre-existing formatting debt; this remains a repository-wide limitation.
- **Combined unit runner timeout:** `pnpm test:unit` completed 20 Node tests and 331 webview tests successfully, then Vitest reported an unhandled `Timeout calling "onTaskUpdate"`. The extension unit stage was run separately and passed (21/21); the entire webview suite was also rerun separately and passed (331/331). After the navigation fix, the affected CodeDataListing file passed its focused 48-test suite.
- **Listing navigation selection:** E2E showed that a function ID carried by an instruction was treated as an explicit request to navigate to the function header. Changed the rule to redirect only explicit function-header actions and added a regression test. The Listing flow E2E then passed its selection and history cases.
- **Listing loading assertion:** Timeout diagnostics showed the visible viewport was ready while seven skeletons remained only in offscreen overscan. Updated the E2E predicate to measure skeleton intersection with the viewport; the final flow run passed all 9 tests.
- **Warnings:** E2E packaging printed Node TLS/npm configuration warnings and the pinned VS Code version warning. The commands exited successfully; the integrated ready session launched.

## Validation

| Command | Result | Evidence |
|---|---|---|
| `build.bat storage_scaling --test` | Passed, 1/1 CTest target, 17.1 s. | [`storage_scaling_focused_retry.log`](../build/logs/storage_scaling_focused_retry.log) |
| `build.bat all --test` | Full backend run: 62 targets, 57 passed / 5 failed; CTest time 2,259.66 s. This was the one complete backend run; focused reruns followed. | [`full_backend_ctest_unfiltered.log`](../build/logs/full_backend_ctest_unfiltered.log) |
| Focused runtime/debugger/project failure reruns | Passed, one CTest target each: 1.69 s, 0.55 s, and 1.75 s. | [`focused_runtime_failures.log`](../build/logs/focused_runtime_failures.log), [`focused_debugger_failure.log`](../build/logs/focused_debugger_failure.log), [`focused_project_failure.log`](../build/logs/focused_project_failure.log) |
| `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationPreservesImportedTailWrapperCalls` | Passed, 3/3 CTest tests; selected RPC test 47.83 s. The wrapper command took about 182 s including rebuild. | [`focused_rpc_imported_tail_exact_decode_fix_retry.log`](../build/logs/focused_rpc_imported_tail_exact_decode_fix_retry.log) |
| `build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` | Passed, 1/1 CTest target, 825.30 s. | [`focused_arch_native_reports_exact_decode_fix.log`](../build/logs/focused_arch_native_reports_exact_decode_fix.log) |
| `pnpm typecheck` | Passed after fixes; final post-navigation run 18.72 s. An earlier PowerShell capture invocation returned a shell `NativeCommandError`; rerunning through `cmd.exe` passed. | [`frontend_typecheck_after_listing_e2e_fix.log`](../build/logs/frontend_typecheck_after_listing_e2e_fix.log) |
| `pnpm lint` | Passed, 0 errors / 7 warnings after fixes. | [`frontend_lint_after_listing_navigation_fix.log`](../build/logs/frontend_lint_after_listing_navigation_fix.log) |
| `pnpm format:check` | Failed on 97 files. | [`frontend_format_check.log`](../build/logs/frontend_format_check.log) |
| `pnpm test:unit` | 20 Node tests and 331 webview tests passed, but command exited 1 from Vitest's `onTaskUpdate` timeout before the extension unit stage. | [`frontend_unit_tests.log`](../build/logs/frontend_unit_tests.log) |
| `pnpm --filter @recode/webview test` | Passed, 34 files / 331 tests; 207.96 s. | [`frontend_webview_unit_retry.log`](../build/logs/frontend_webview_unit_retry.log) |
| `pnpm --filter recode-vscode test` | Passed, 21/21 tests. | [`frontend_extension_unit_tests.log`](../build/logs/frontend_extension_unit_tests.log) |
| Focused CodeDataListing unit tests | Passed, 48/48 tests after the navigation fix; 98.83 s. | [`focused_code_data_listing_navigation_test.log`](../build/logs/focused_code_data_listing_navigation_test.log) |
| `pnpm build` | Passed. The E2E runner also performed its required build serially before each selected suite. | [`frontend_build.log`](../build/logs/frontend_build.log) |
| `pnpm test:integration` | Passed. | [`frontend_integration_tests.log`](../build/logs/frontend_integration_tests.log) |
| `pnpm --filter recode-vscode test:integration:vscode` | Passed, 12 tests. | [`frontend_vscode_integration_tests.log`](../build/logs/frontend_vscode_integration_tests.log) |
| `ctest --test-dir backend-mock/build --output-on-failure` | Passed, 2/2 tests. | [`frontend_backend_mock_ctest.log`](../build/logs/frontend_backend_mock_ctest.log) |
| `pnpm test:e2e:listing` | Passed, 1/1. | [`frontend_e2e_listing_performance.log`](../build/logs/frontend_e2e_listing_performance.log) |
| `pnpm test:e2e:listing-scrollbar` | Passed, 1/1. | [`frontend_e2e_listing_scrollbar.log`](../build/logs/frontend_e2e_listing_scrollbar.log) |
| `pnpm test:e2e:listing-flow` | First run: 5/9 passed; second after code fix: 8/9 passed; final after overscan assertion fix: 9/9 passed. | [`frontend_e2e_listing_flow.log`](../build/logs/frontend_e2e_listing_flow.log), [`frontend_e2e_listing_flow_after_selection_fix.log`](../build/logs/frontend_e2e_listing_flow_after_selection_fix.log), [`frontend_e2e_listing_flow_after_overscan_fix.log`](../build/logs/frontend_e2e_listing_flow_after_overscan_fix.log) |
| `pnpm run dev:extension:real:ready` | Passed; backend built in the existing `build` directory and the ready-mode Extension Development Host launched. | [`frontend_dev_extension_real_ready.log`](../build/logs/frontend_dev_extension_real_ready.log) |
| Stress tests / general frontend E2E | Not run, as requested. | — |

## Performance and Process Reflection

Total wall-clock time was 5 hours 00 minutes 25 seconds through the final report check (16:31:29–21:31:54 UTC). The initial backend build preparation took about 12 minutes before the namespace error; the successful all-target preparation took about 11 minutes 39 seconds. The full backend CTest run took 2,259.66 seconds. Focused final RPC and architecture-report checks took 47.83 seconds and 825.30 seconds respectively; the RPC wrapper took about 182 seconds including rebuild.

The frontend validation was serial. The combined unit attempt took about 253 seconds; the standalone webview retry took 207.96 seconds, the extension test command about 71 seconds wall time, and the focused CodeDataListing suite 98.83 seconds. The Listing performance, scrollbar, and three flow runs took approximately 153, 49, 271, 302, and 169 seconds. The first run downloaded about 350 MB of shared E2E runtime dependencies; later runs reused the cache. `dev:extension:real:ready` took about 118 seconds and completed the 315-step backend build in the existing build directory.

Most backend time after the initial full run was spent investigating storage/schema and report mismatches, then running focused retries; this portion spanned about 3 hours 7 minutes based on the preserved log timestamps. Frontend lint, type, unit, integration, and E2E work took about 48 minutes including the E2E first-run download. Command durations not reported by the tools are estimates from log timestamps. No parallel agents, extra worktrees, or extra backend build directories were used. No stress tests or general frontend E2E tests were run. The E2E runner repeats an incremental frontend/mock build per invocation; this cost is part of its existing launcher workflow. A future runner option to reuse a just-built package would reduce repeated build time without increasing memory use.

## Final Outcome

The backend implementation/test failures found by the one full run were resolved and every initially failing area passed its focused rerun. The complete backend suite was not rerun after the fixes, following the user's instruction to focus on failed cases. Frontend typecheck, lint, unit components, build, integrations, mock CTest, and focused Listing E2E passed; the E2E-driven navigation bug and overscan assertion mismatch were fixed. The repository-wide format check still reports 97 files. The integrated real Extension ready session launched successfully. No stress tests or general frontend E2E suite were run. Changes and this report are committed in the paired worktrees.
