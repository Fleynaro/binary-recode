# CodeLens Placement, Global Labels, and Layout Filtering

## Task Statement

Correct three generated-source user-interface issues:

- Keep function CodeLens actions above the function declaration rather than placing them between the signature and the function body.
- Display a global variable's readable name in generated file layout entries instead of its opaque backend identity. The attached screenshot shows the layout entry `global | Symbols:1300 | declaration` while the corresponding code declaration is `__imp_GetCurrentProcessId`.
- Add an entity-kind filter to the generated file layout editor, alongside its existing member search.

The user attached two screenshots. The first shows a generated function where the signature is on line 8, the CodeLens actions appear below it on line 9, and the opening brace follows on line 10; the desired placement is above the signature. The second shows the globals layout for `globals/default.h`, with 1,000 rows labeled using IDs such as `Symbols:1300`; the code editor displays readable imported symbol names. The user also requests filtering layout rows by entity kind.

Respect the user's earlier instruction not to run the full backend test suite. Use focused checks for any changed components and keep performance bounded for large layouts.

## Execution Timeline

- 2026-11-02 17:32 UTC: Created this report before investigation.
- 2026-11-02 17:33-17:39 UTC: Traced the function CodeLens range, layout member rendering, and generated-source layout data flow. Kept the CodeLens fix local to a short source-map neighborhood and the global-name lookup bounded to one file's selected IDs.
- 2026-11-02 17:39-17:43 UTC: Added the layout search and entity-kind filter and a focused component test. Fixed the JSX heading syntax reported by the first test run.
- 2026-11-02 17:43-17:47 UTC: Added CodeLens signature anchoring and source-mapping tests; added bounded SQLite symbol-name lookup and a focused backend integration assertion.
- 2026-11-02 17:47-17:50 UTC: Built the RPC test target under the VS Developer environment and ran the single new global-name integration test. The first Developer Prompt build exposed and led to a fix for a local query-handle scope error; the subsequent build completed.
- 2026-11-02 17:50-17:54 UTC: Ran the project-required `pnpm run dev:extension:real:ready` command. Contracts, webview, extension, and real-backend builds passed, and VS Code Extension Development Host started in ready mode.

## Implementation Details

- In [`extension/src/sourceMapping.ts`](../../re-vscode/extension/src/sourceMapping.ts), `findGeneratedFunctionNameNear()` locates the exact function name in a small, fixed neighborhood around the mapped line. [`extension/src/generatedSource.ts`](../../re-vscode/extension/src/generatedSource.ts) anchors the CodeLens range to that signature token, keeping actions above the function while retaining source-map locations for navigation.
- [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm) and [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm) add a bounded batch lookup for current symbol display names. The query accepts only IDs belonging to the requested generated file, deduplicates them, chunks them below SQLite's variable limit, probes the symbol and current-identity indexes, and returns names in input order. [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm) adds those names to global layout members as `displayName`, applying the current rename overlay when present. This avoids scanning unrelated project symbols.
- [`webview/src/components/GeneratedSourceFileLayoutEditor.tsx`](../../re-vscode/webview/src/components/GeneratedSourceFileLayoutEditor.tsx) adds a text search and an entity-kind selector (all, functions, globals, types). The text filter matches readable names, IDs, kind, and declaration/definition role. Manual reorder controls are disabled while a filter is active so a visible filtered subset cannot accidentally reorder the full file. The header reports visible and total member counts.
- Focused coverage was added in [`extension/tests/sourceMapping.test.ts`](../../re-vscode/extension/tests/sourceMapping.test.ts), [`extension/test/extensionHost.test.ts`](../../re-vscode/extension/test/extensionHost.test.ts), [`webview/tests/generatedSourceFileLayoutEditor.test.tsx`](../../re-vscode/webview/tests/generatedSourceFileLayoutEditor.test.tsx), and [`runtime/rpc/tests/integration/backend_service_search_tests.cppm`](../runtime/rpc/tests/integration/backend_service_search_tests.cppm).
- The lookup's expected cost is O(K) indexed ID probes for K members of the requested file, in batches of at most 400 SQL IDs per statement; unrelated symbols do not affect the selected result set. The UI filter processes only the already loaded bounded file-members list. No project-wide symbol walk or source refresh was added.

## Problems and Resolutions

- The first RPC-test build launched outside a Visual Studio Developer environment failed after about 7 seconds because the compiler could not find the standard `stddef.h` while building LZ4. Re-running through `VsDevCmd.bat` fixed the environment issue.
- The first Developer Prompt build then exposed a compile error in `SoftwareModelProjection`: the entity-query variable was declared in an `if` initializer but referenced in the `else` branch. The variable was moved to the enclosing scope; the subsequent focused target build succeeded.
- During that target build, CMake emitted module-location disagreement diagnostics for two analyzer modules while Ninja regenerated C++ module dependencies. Compilation continued and the target returned exit code 0. The focused RPC integration test passed against the resulting executable.
- The first layout-editor focused test caught a missing JSX closing parenthesis in the visible/total heading. The syntax was corrected and the focused test passed on rerun.
- Targeted ESLint commands for the changed frontend files yielded session IDs, but their output was not retained by the command wrapper. The processes had exited by the follow-up check, so lint status is unverified and no lint pass is claimed.

## Validation

- `pnpm --filter @recode/extension typecheck` — passed (about 7.5 seconds).
- `pnpm exec tsx tests/sourceMapping.test.ts` from `re-vscode/extension` — passed (about 1.6 seconds).
- `pnpm exec tsc -p test/tsconfig.json --noEmit` from `re-vscode/extension` — passed (about 2.8 seconds).
- `pnpm --filter @recode/webview typecheck` — passed.
- `pnpm --filter @recode/webview exec vitest run tests/generatedSourceFileLayoutEditor.test.tsx --pool=forks --maxWorkers=1 --minWorkers=1` — passed, 7 tests (about 3.1 seconds) after one failing run (about 4.6 seconds) caught the JSX syntax issue.
- `cmake --build build/backend-tests --target recode_runtime_rpc_tests --parallel 8` — attempted once and failed due to missing MSVC developer include environment (about 7.4 seconds).
- Command: cmd.exe /d /c call "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64 && cmake --build build/backend-tests --target recode_runtime_rpc_tests --parallel 8. The first Developer Prompt attempt found the query-handle scope error during early compilation (exact duration not captured; under 30 seconds by the command wrapper); the corrected subsequent build completed with exit code 0. CMake printed module-location disagreement diagnostics during dependency regeneration.
- `build/backend-tests/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GlobalSearchReturnsStableEntityCategories` — passed, one test, 1.18 seconds test body / 2.36 seconds total.
- `git diff --check` in `re-vscode` — passed with an existing CRLF normalization warning in `extension/tests/backendClient.test.ts`. C++ touched files also produce standard LF-to-CRLF warnings under Git on Windows.
- `pnpm run dev:extension:real:ready` from `re-vscode` - passed. Contracts, webview, extension, and RelWithDebInfo RPC backend builds succeeded; VS Code Extension Development Host started for the ready-mode workspace. Vite reported its existing large-chunk advisory, and MSVC emitted unrelated analyzer DLL-interface warnings.
- Targeted frontend ESLint was attempted, but no completion output was captured; lint remains unverified.
- The full backend test suite was not run, per the user's instruction.

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 24 minutes (17:32:22-17:56:01 UTC). Investigation took about 4 minutes and implementation about 4 minutes. Focused frontend checks took about 1 minute; RPC test-target builds plus the focused test took about 3 minutes; the required ready-mode frontend/backend build and launch took about 4 minutes. Synchronous command-output waits totaled about 5 minutes, and diff review/report updates used about 3 minutes. These overlapping estimates are based on UTC timestamps and tool output.
- Validation counts: extension typecheck once; source-mapping test once; extension host test TypeScript compile once; webview typecheck once; focused layout component test twice (one failure caused by syntax, then pass); RPC test-target build attempted three times (one environment failure, one compile failure during early compilation, one pass); focused RPC integration test once; integrated ready-session build and launch once, completed successfully.
- The RPC target build rebuilt roughly 273 steps because the public query contract changed and C++ module dependencies required regeneration. The first Developer Prompt build also printed module-location disagreement diagnostics but returned success on the corrected build. No full backend suite was run.
- No parallel agents or worktree changes were used. Git reported only line-ending normalization warnings; no merge or shared-file conflict occurred.
- For a similar task, first inspect the active MSVC environment before invoking CMake, and run the focused UI test immediately after changing JSX to avoid a second feedback loop. The SQL query remains limited to file-owned IDs, so its workload grows with the edited/generated file's member count rather than total project symbols.

## Final Outcome

- The requested CodeLens placement, readable global layout names, and entity-kind filtering are implemented with focused coverage. The focused backend integration test passed and the full backend suite was intentionally skipped.
- The integrated ready-mode VS Code session is running. Lint output was not captured, and the extension-host integration assertion was type-checked but not executed as part of the broader VS Code host suite.
