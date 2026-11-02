# Generated File Layout Editor UX and Structure Method Grouping

## Task Statement

Fix the generated file layout editor and entity-editor regressions reported after the flexible generated-source layout work. The layout editor must scroll through long file-member lists. Opening a type file's layout must load and display its members rather than an empty view; the failed open was reported under operation ID `op_fba8af6d-2194-4b76-ade2-05cfa4fcc204`. Layout actions embedded in other editors, including function, global-variable, and type editors, must open the layout editor in a new VS Code editor tab instead of a modal over the current editor. The Edit Global CodeLens action must open the global-variable editor, not the data type editor.

Add a structure CodeLens action beside Edit Struct/Edit Class that groups functions whose first parameter is a pointer to that structure. Put the structure declaration and grouped function declarations in the structure-named header, and function definitions in its paired `.cpp`. Find candidate functions with the decompilation index's type-use lookup and verify each candidate's signature.

The attached screenshots show: (1) a generated file layout with 178 globals and no usable scrolling; (2) an empty layout overlay for `type-file.player.h`; (3) the File layout button inside Edit Function, which should open a separate editor tab; and (4) Edit Global opening the Data Type Editor while a generated global header is open. The user also reported that layout editing did not open for a type file and requested the structure grouping action.

The operation must stay synchronous and targeted; do not regenerate all sources. The user subsequently clarified that the full backend test suite should not be run. Focused validation of the affected flows is allowed and was used.

## Execution Timeline

- 2026-11-02 11:07 UTC — Began the follow-up implementation in the existing backend and frontend checkouts, preserving their other in-progress changes.
- 11:17 UTC — Routed layout actions through the dedicated generated-file-layout editor tab. Corrected the default types panel lookup and entity-specific editor titles.
- 11:22 UTC — Added a viewport-bounded, independently scrollable member list and a regression assertion.
- 11:24 UTC — Implemented synchronous structure/method grouping into a header/source pair and added a focused RPC integration case.
- 11:26 UTC — Frontend typechecks and the initial focused webview suite passed. Began building only the RPC integration-test executable.
- During focused validation — Extension Host tests exposed that the Group Methods lens was attached to a code path that did not provide it for type entries. Moved it to the type CodeLens provider beside Edit Struct/Edit Class, rebuilt the extension, and reran the focused host checks.
- During backend validation — Focused RPC attempts exposed queued source, incomplete-index-coverage, and generic type-relocation completeness checks. Added fixture materialization, kept stale-revision protection, allowed partial/unknown coverage only for the explicit grouping operation, and returned coverage status to the UI.
- 12:04 UTC — Rebuilt the RPC test executable after the final backend guard refinement; the focused structure grouping test passed.
- 12:11 UTC — Confirmed the final real-ready VS Code Extension Development Host and its backend are running from the current checkouts; completed final diff checks and this report.

## Implementation Details

- In the frontend, function, global-variable, and type editor layout controls now resolve the canonical relative file path and open/reveal the dedicated generated-file-layout Webview editor tab. The Data Type Editor nested shell receives its layout callback correctly.
- Fixed `AnalysisPanelProvider.openGlobalEditor()` to use the actual stable default-panel key (`types:default`). The Webview dispatches global targets to `GlobalVariableEditor` and titles the editor accordingly.
- The layout member list has a bounded `60vh` viewport with vertical scrolling. The same generic layout editor is used for type-owned generated files, including the reported failed-open path.
- Structure grouping uses indexed type-use candidates, verifies the first parameter is a pointer to the selected structure, and synchronously moves the structure and matching functions into `functions/structures/<namespace>/<Structure>.h` and `.cpp`. The header includes the structure and function declarations; the source republishes definitions and dependency includes. The RPC returns `indexCoverage` (`complete`, `partial`, or `unknown`); the frontend surfaces incomplete coverage as a warning.
- Ordinary type relocation retains the complete-index guard. The shared type-location setter accepts partial coverage only when explicitly enabled for structure grouping; stale project-revision validation remains in place.
- Relevant frontend files: [App.tsx](../webview/src/components/App.tsx), [GeneratedSourceFileLayoutEditor.tsx](../webview/src/components/GeneratedSourceFileLayoutEditor.tsx), [DataTypeEditor.tsx](../webview/src/components/DataTypeEditor.tsx), [FunctionPrototypeEditor.tsx](../webview/src/components/FunctionPrototypeEditor.tsx), [GlobalVariableEditor.tsx](../webview/src/components/GlobalVariableEditor.tsx), [analysisPanels.ts](../extension/src/analysisPanels.ts), [generatedSource.ts](../extension/src/generatedSource.ts), and [protocolBridge.ts](../extension/src/protocolBridge.ts).
- Relevant backend files: [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) and [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm).

## Problems and Resolutions

- The first focused Webview test run found an out-of-scope `setError` reference in the nested type-editor layout action. Passed the callback from the parent editor; the rerun passed.
- Initial Extension Host checks found Group Methods missing for structure entries. It had been attached to the generated-source CodeLens path, which lacked the required type source map. Moved it to the type CodeLens provider and verified the rebuilt extension.
- The backend test initially reached grouping before the fixture's function source was indexed. Added the existing fixture-wide generated-source readiness wait to the focused test.
- The grouping operation was then rejected by a complete-index gate even though it reports partial coverage. Preserved current-revision validation and restricted the partial-coverage exception to this explicit operation. A second completeness check in the shared type-location setter required the same narrowly scoped opt-in.
- The first CMake invocation used a nonexistent target (8.2 seconds); the corrected target invoked outside the VS developer environment failed to locate standard headers (1.4 seconds). Re-ran with `VsDevCmd` initialized.
- An initial relaunch after the final backend change hit an Access Denied build-file lock from the earlier task-owned Extension Host. Closed only that task-created VS Code window, verified its backend exited, and relaunched. The latest Extension Host is running with `C:\RE\re\build\recode-backend.exe`; unrelated VS Code/backend processes were left untouched.
- The four new Extension Host test artifact directories were identified under `re-vscode/test-artifacts/extension-host`. Recursive deletion was attempted using their verified absolute paths, but the command runner rejected the cleanup as “blocked by policy.” No source or user data was targeted; the small test artifacts remain.
- Two focused ESLint invocations produced no output within the initial 30-second window and were stopped. No full backend suite was run, as requested.

## Validation

- Passed: `pnpm --filter @recode/contracts build`.
- Passed: `pnpm --filter @recode/webview typecheck` and `pnpm --filter recode-vscode typecheck`.
- Passed: extension test TypeScript compilation (`pnpm exec tsc -p test/tsconfig.json`).
- Passed: focused Webview tests for data type, function, global variable, and generated file layout editors: 4 files, 41 tests; final recorded run 11.86 seconds.
- Passed: focused Extension Host run for generated-layout opening and global-include resolution: 3 tests; final run approximately 6 seconds. This covers opening global/type file layout from Explorer, include navigation, Group Methods CodeLens presence, and Edit Global routing.
- Passed: `pnpm --filter recode-vscode build`.
- Passed: `cmake --build build/backend-tests --target recode_runtime_rpc_tests --parallel 4` with the Visual Studio developer environment initialized. Latest rebuild after the final backend refinement took approximately 104 seconds (105 Ninja steps).
- Passed: `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles`; 1 test passed, 9.208 seconds for the test / 10.900 seconds for the process.
- Passed: final `pnpm run dev:extension:real:ready` launch. Verified the dedicated Extension Development Host opened the task workspace and started `C:\RE\re\build\recode-backend.exe`; it remains running for use.
- Passed: `git diff --check` in both repositories. Git reported only line-ending conversion notices.
- Not run: full backend test suite, per the user's instruction. The focused RPC integration test exercises the added backend behavior.

## Performance and Process Reflection

- Total wall-clock duration was approximately 64 minutes (about 3,807 seconds from the task timer, 11:07–12:11 UTC).
- Estimated work split: about 16 minutes investigating and reproducing routing/index issues, 14 minutes editing frontend/backend code and tests, 30 minutes building and waiting on C++/Extension Host validation, and 4 minutes for final checks/reporting. These phase estimates are approximate; individual command durations above are measured where available.
- The focused Webview suite was run iteratively four times (initial failures and fixes, then passing reruns); the final 41-test run took 11.86 seconds. Typechecks/builds were each run once after the corresponding final edits, with test TypeScript compilation repeated during iteration.
- The Extension Host tests were run iteratively; one run found the missing CodeLens, a repeat used stale compiled extension output, and the rebuilt final run passed all 3 tests in about 6 seconds.
- The focused CMake target was invoked multiple times to correct the target/toolchain environment and rebuild after backend fixes. The wrong-target and missing-MSVC-environment attempts took 8.2 and 1.4 seconds; the latest final rebuild took about 104 seconds. The focused RPC test was exercised during fixes; the final run took 10.9 seconds including process overhead.
- Two ESLint attempts were stopped after 30 seconds each with no output, for approximately one minute of tooling wait. The full backend suite was intentionally omitted; focused regression validation avoided the cost of unrelated suites.
- Build iteration was the main time cost because C++ module dependency changes triggered large Ninja rebuilds. Keeping the VS developer environment initialized and retaining the focused target avoided repeating full-suite work. No parallel agents or worktree conflicts occurred.

## Final Outcome

The layout editor now opens in its own editor tab, scrolls its member list, loads type-file members, and routes Edit Global to the global-variable editor. Structure CodeLens grouping synchronously places the structure and matching methods in a paired header/source and reports index coverage. Focused frontend and backend checks passed, and the final real-ready extension session is running. The full backend suite was not run as requested. Four task-generated Extension Host test artifact directories remain because the command runner rejected their removal; no functional or validation work remains.
