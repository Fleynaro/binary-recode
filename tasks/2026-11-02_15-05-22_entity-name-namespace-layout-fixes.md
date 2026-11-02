# Entity Names and Namespace Layout Fixes

## Task Statement

Fix the generated-source UI and namespace-layout issues shown in the user's screenshots:

- In both the generated file layout member list and the data type editor's same-file navigator, show readable type names instead of opaque type IDs. Preserve a useful fallback for types that have no user-facing name.
- Diagnose and fix the layout action for `types/ghidra/engine/engine.h`, which currently appears to do nothing when invoked.
- Make namespace grouping automatic for adjacent declarations that share a namespace, so consecutive declarations in one namespace are emitted within one namespace block.
- Keep an optional global-by-namespace grouping control only for automatic file layout. When enabled in automatic mode, group all declarations by namespace even when other declarations separate them. Hide/remove this control in manual mode; manual ordering must remain authoritative.
- Inspect the attached screenshots and use them to preserve the visible behavior they document: (1) a manual file layout showing five type members identified only by `ghidra.type.*` IDs and a namespace grouping checkbox; (2) a type editor navigator showing IDs instead of type names; (3) `types/ghidra/engine/engine.h` layout showing automatic-by-name, global namespace grouping enabled, and repeated `namespace engine` forward declarations in the generated header.

## Execution Timeline

- 2026-11-02 15:05:22 UTC: Started the task and created this report before repository investigation.
- 2026-11-02: Inspected the three attached screenshots and traced the file-layout RPC, legacy type-file fallback, type-name projection, namespace renderers, and the shared entity editor header.
- 2026-11-02: Added bounded type-name lookup for the selected file's type members and exposed readable names to the layout list and same-file type navigator.
- 2026-11-02: Updated type, global, mixed-header, and function implementation rendering so contiguous declarations in the same namespace share a namespace block. Kept global namespace regrouping limited to automatic mode and preserved manual member order.
- 2026-11-02: Made namespace grouping controls automatic-mode-only in the layout editor and ensured manual saves clear stale grouping state.
- 2026-11-02: The first focused backend integration run found a stale-revision mismatch in the legacy type-file fallback. Fixed the revision returned by both ID-based and path-based reads, rebuilt, and reran the focused tests successfully.
- 2026-11-02: Ran focused frontend tests, formatting, and type checks; then ran `pnpm run dev:extension:real:ready`, which built the real backend and opened the VS Code Extension Development Host.

## Implementation Details

- Added a bounded `data_type_names_checked` query contract and SQLite implementation. It selects names only for requested type IDs, checks that the selected records are current, and batches SQL parameters; it does not enumerate unrelated project types. See [project_query.cppm](../core/contracts/project_query.cppm), [sqlite_entity_query.cppm](../runtime/storage/sqlite_entity_query.cppm), and [software_model_projection.cppm](../runtime/projections/software_model_projection.cppm).
- `source/file/get` now attaches `displayName` to type members from that query. The generated layout list and the data type editor's same-file selector use the readable name and retain the entity ID as a fallback/title. See [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), [EntityEditorHeader.tsx](../../re-vscode/webview/src/components/EntityEditorHeader.tsx), and [GeneratedSourceFileLayoutEditor.tsx](../../re-vscode/webview/src/components/GeneratedSourceFileLayoutEditor.tsx).
- Legacy type-file reads by ID and by path now return the binding's actual revision. This keeps `source/file/get` and `source/file/layout/set` optimistic revision checks consistent, including for the `types/ghidra/engine/engine.h` path exercised by the integration test.
- Type/global rendering preserves explicit manual ordering even if persisted data contains a stale namespace-grouping flag. Automatic rendering groups adjacent same-namespace declarations together by default; the optional global grouping behavior is applied only in automatic mode. Mixed headers and grouped function implementations follow the same contiguous-run behavior. See [text_builder.cppm](../runtime/rpc/service/source/text_builder.cppm) and [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm).
- The layout editor only exposes the namespace grouping checkbox and namespace-order control in Automatic mode; Manual mode saves `groupByNamespace: false` and an empty namespace order. The type editor reports an explicit error if the generated-layout callback is unavailable instead of silently doing nothing.
- Added/updated focused backend and frontend coverage in [backend_service_type_file_tests.cppm](../runtime/rpc/tests/integration/backend_service_type_file_tests.cppm), [type_rendering_tests.cppm](../runtime/rpc/tests/unit/type_rendering_tests.cppm), [dataTypeEditor.test.tsx](../../re-vscode/webview/tests/dataTypeEditor.test.tsx), [generatedSourceFileLayoutEditor.test.tsx](../../re-vscode/webview/tests/generatedSourceFileLayoutEditor.test.tsx), and [entityEditorHeader.test.tsx](../../re-vscode/webview/tests/entityEditorHeader.test.tsx).

## Problems and Resolutions

- The first backend build attempt failed in 5.7 seconds because the shell had not loaded the Visual Studio developer environment, leaving MSVC unable to find the Windows SDK `stddef.h`. Re-running the same target after loading `VsDevCmd.bat` resolved the environment issue.
- The initial focused backend test run took 5.9 seconds: the two rendering tests passed, while the legacy file-layout integration test rejected the revision returned by `source/file/get`. The legacy read fallback initialized revision to zero while the write fallback used the stored type-file revision. Both ID and path read branches now copy the stored revision; the same three tests then passed.
- During the first focused target build, CMake's module scanner printed two analyzer IFC-location disagreement diagnostics, but continued and the target completed successfully. The incremental rebuild after the revision fix completed normally. No source compilation errors remained.
- A final frontend test invocation from the workspace root could not find Vitest because the executable is installed in the webview package. Re-running from `webview/` succeeded. Prettier also requested formatting for the new entity-header test; formatted it and reran the formatting check successfully.
- The ready launcher emitted the existing Vite warning that the main minified chunk exceeds 500 kB. The build completed and this task did not change bundle-splitting behavior.

## Validation

- Backend target build (one initial environment failure, one successful build, one successful incremental rebuild): `cmake --build build/backend-tests --target recode_runtime_rpc_tests --parallel 2`, run with the Visual Studio developer environment after the first attempt. The successful initial target build took approximately 5.5 minutes due to the C++ module dependency graph; the incremental rebuild after the revision fix took approximately 111 seconds including the test command.
- Focused backend tests, final result 3/3 passed in 2.2 seconds:
  `recode_runtime_rpc_tests.exe --gtest_filter=RuntimeRpcTypeRendering.GroupsAdjacentTypeNamespacesAndPreservesManualMemberOrder:RuntimeRpcTypeRendering.AppliesGeneratedGlobalFileLayoutOrderAndNamespaceGrouping:BackendServiceIntegrationTest.GeneratedFileLayoutLookupResolvesLegacyTypeFileByIdOrPath`
- Frontend tests, final result 34/34 passed across 3 files (Vitest test duration 4.29 seconds):
  `pnpm exec vitest run tests/dataTypeEditor.test.tsx tests/generatedSourceFileLayoutEditor.test.tsx tests/entityEditorHeader.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`
- `pnpm typecheck` passed (9.94 seconds on the final run). It had also passed once earlier in the task (9.56 seconds).
- Prettier check passed for the changed editor components and focused tests. `git diff --check HEAD` passed for the changed backend contract, query, renderer, and test files; Git printed only line-ending conversion warnings.
- `pnpm run dev:extension:real:ready` completed successfully. The frontend bundle built, the real backend target built in `RelWithDebInfo`, and the VS Code Extension Development Host started in ready mode.
- The full backend test suite was intentionally not run, following the user's explicit instruction. Validation was limited to the directly affected backend cases and frontend checks.

## Performance and Process Reflection

- Total wall-clock duration: approximately 33 minutes 35 seconds (15:05:22–15:38:57 UTC).
- Estimated task time: about 8 minutes investigating the layout/RPC/rendering paths and screenshot behavior; about 13 minutes implementing and correcting the targeted changes; about 11 minutes in builds, tests, and waiting for tool sessions; about 1 minute updating this report. These are phase estimates; command durations below are measured by the command runner where available.
- The first focused backend target build failed once in 5.7 seconds due to the uninitialized compiler environment. The corrected target build ran once and took about 5.5 minutes. The target was rebuilt once after the revision fix and took about 111 seconds including the focused test invocation. The ready launcher ran once and took about 3 minutes 8 seconds, mostly rebuilding the main C++ module graph.
- The focused backend GTest filter ran twice: first in 5.9 seconds with 2 passing and 1 failing test, then in 2.2 seconds with all 3 passing. The focused Vitest checks ran three times during the task: an early run had 29 passing and 2 failing assertions in about 3.7 seconds; the corrected early run passed 33 tests in about 3.3 seconds; the final three-file run passed 34 tests (4.29 seconds test duration, 6.1 seconds including formatting commands in the same invocation).
- `pnpm typecheck` ran twice and passed in 9.56 and 9.94 seconds. Prettier was checked, formatting was applied to the new header test, and the final check passed. One Vitest invocation from the workspace root and one Prettier invocation with an incorrect relative prefix were setup mistakes; both were rerun from the correct package directory.
- No full backend suite was run, per instruction. No performance benchmark was needed for this bounded display-name lookup: each RPC query is limited to type IDs belonging to the requested file, with SQL parameter batching and a 50,000-ID request cap. No whole-project type walk was added.
- The Windows command runner caps each wait at 30 seconds, so the initial C++ module build and final ready build required result reads for their long-running sessions. There were no agent/worktree conflicts or duplicated implementation work. A pre-warmed build tree with the VS developer environment initialized before the first build would have avoided the first failed command and reduced waiting if the relevant module cache were already current.

## Final Outcome

- Readable type names now appear in generated layout members and same-file navigation, with IDs retained as fallbacks.
- The `engine.h` legacy path can be read and saved with a consistent file revision; the regression is covered by the focused integration test.
- Adjacent same-namespace declarations are grouped automatically. Global namespace regrouping remains an Automatic-mode option, and Manual mode hides the control and preserves manual ordering.
- Focused backend and frontend validation passed; the integrated ready-mode VS Code session launched successfully.
- Intentionally omitted: full backend test suite, as requested. No known task-specific issues remain; the Vite large-chunk warning is pre-existing and unrelated to these changes.
