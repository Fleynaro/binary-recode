# Decompiled C High P-Code Subgraph Context Action

## Task Statement

Add a concise native editor context-menu action for a selected expression or variable in generated decompiled C. Resolve that selection to its corresponding High P-Code node, find all directed ancestors and descendants of the node, and open the resulting subgraph in a separate viewer tab. This makes it practical to inspect a focused part of a large High P-Code graph.

The user attached a screenshot showing generated `FUN_140001740.cpp` source in VS Code beside a subgraph titled "High P-Code SUBGRAPH of update_packet_control_flags". The badge reads "Subgraph 4 nodes - 3 edges"; a red arrow links the selected `param_1` token in a C condition to a graph node labelled `param_1`. The source includes a null check, assignments, and a return expression over locals.

## Execution Timeline

- 2026-09-30 19:04:10 UTC: Started the task and created this report before implementation.
- Investigation: confirmed the screenshot's source editor is a native VS Code `.cpp` editor, traced the existing subgraph-panel route, and found native Clang markup provenance for exact operation and varnode identities.
- Implementation: added opt-in source-map node records, the native context command, selection resolution through simplified High P-Code provenance, and equivalent fixture links for the mock backend.
- Validation: ran frontend type/build/lint/format checks, built the mock backend, formatted the RPC module, and attempted the focused native RPC build. The native source and RPC library compiled, but linking the published backend executable was blocked by the running process holding that file.
- Self-review: inspected the final diff and recorded module-local review addenda in runtime RPC, extension, contracts, webview, and mock-backend reports.

## Implementation Details

- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) now optionally returns `highPcodeSourceNodes` for generated function `.cpp` source maps when `includeHighPcodeSourceNodes` is requested. Records link final generated-source ranges to native markup IDs, primary operation IDs, statement operation IDs, and SSA value IDs. Ordinary source-map requests keep their existing payload.
- [`contracts/src/index.ts`](../re-vscode/contracts/src/index.ts) defines the opt-in request flag and the source-node mapping DTO. [`extension/src/backendClient.ts`](../re-vscode/extension/src/backendClient.ts) and [`webview/src/lib/rpcClient.ts`](../re-vscode/webview/src/lib/rpcClient.ts) validate the optional mapping data at their transport boundaries.
- [`extension/src/extension.ts`](../re-vscode/extension/src/extension.ts) registers **ReCode: Open High P-Code Subgraph** in the selected generated function `.cpp` editor context menu. It requests the detailed source map and simplified graph, resolves the selected range, then opens the existing isolated subgraph tab for the resolved node.
- [`extension/src/highPcodeSelection.ts`](../re-vscode/extension/src/highPcodeSelection.ts) prefers exact SSA values for identifier selections, resolves original IDs through simplified-graph provenance, redirects hidden edge-only values to their producer, and uses exact operation or statement data-flow sinks for expressions.
- [`extension/src/generatedSource.ts`](../re-vscode/extension/src/generatedSource.ts) exposes the generated-function-source menu context. The mock backend in [`backend-mock/src/model.cpp`](../re-vscode/backend-mock/src/model.cpp) emits deterministic source-variable and statement links for its synthetic graph.
- Updated [`runtime/rpc/API.md`](../runtime/rpc/API.md), [`runtime/rpc/README.md`](../runtime/rpc/README.md), [`extension/README.md`](../re-vscode/extension/README.md), [`contracts/README.md`](../re-vscode/contracts/README.md), and [`backend-mock/README.md`](../re-vscode/backend-mock/README.md).

## Problems and Resolutions

- The decompiled C pane is a native text editor, so a Webview-only selection handler would not receive its context-menu selection. The command is contributed to VS Code's native `editor/context` menu.
- Statement-level provenance alone could associate a multi-token expression with an entire C statement. The source map now carries direct `opref`/`varref` identities where available and includes statement anchors as a fallback for larger selections.
- Returning all node mappings from every `source/map` call would add avoidable work to existing cursor and navigation paths. A request flag limits the detailed payload to this action.
- The mock graph has no native markup provenance. Its fixture source map now provides stable synthetic links so the command remains usable in mock mode.
- `build.bat rpc --no-test` compiled `backend_service.cppm` and linked `recode_runtime_rpc.lib`, but Ninja could not link `recode-backend.exe` (`LNK1168`) because the active backend process held the published executable open. An isolated intermediate build still used the project's shared runtime output path and hit the same lock. The active process was not stopped. Two attempts to remove the task-only isolated build directory were rejected by command policy; that ignored build cache remains under the repository's `build/` directory.
- An initial Prettier check reported formatting issues in four TypeScript files and an initial ESLint run reported import order and one unused type. Prettier and targeted source corrections resolved both; final checks passed.

## Validation

- Passed: `pnpm --filter @recode/contracts build` (3 runs; final run 1.65 s).
- Passed: `pnpm --filter recode-vscode typecheck` and `pnpm --filter @recode/webview typecheck` after the final contract changes (about 2.9 s and 6.1 s respectively).
- Passed: targeted `pnpm exec eslint extension/src/extension.ts extension/src/generatedSource.ts extension/src/highPcodeSelection.ts extension/src/backendClient.ts webview/src/lib/rpcClient.ts contracts/src/index.ts` (7.84 s) and targeted Prettier check (1.40 s).
- Passed: `pnpm --filter recode-vscode build` (2.15 s), `pnpm --filter @recode/webview build` (1.19 s), and `pnpm build:backend` (15.47 s). Vite reported the webview bundle is 601 kB minified; the build succeeded. The mock build compiled test executables but did not run them.
- Passed: `format.bat rpc` (three runs, each about 2.1-2.7 s), `tidy.bat rpc --check` (2.93 s), and `git diff --check` in both repositories. The tidy wrapper skipped 22 MSVC module consumers, including the changed RPC module, and processed one non-module translation unit.
- Partial: `build.bat rpc --no-test` was attempted three times (about 30.2 s, 44.8 s, and 24.9 s). The final attempt compiled the changed module and linked the RPC library, then failed at executable linking with `LNK1168` because the published executable is in use. The wrapper printed a success footer and returned exit code zero despite Ninja's link error.
- Not run: unit, integration, and UI tests, per the task execution instruction not to add or run tests unless requested. No manual VS Code context-menu interaction was performed.

## Performance and Process Reflection

- Wall-clock duration: 52 minutes 29 seconds, from 2026-09-30 19:04:10 UTC to this report update at 2026-09-30 19:56:39 UTC.
- Phase estimates, not separately timed: 16 minutes investigation, 19 minutes implementation and review, about 3 minutes validation command runtime, about 1 minute 40 seconds waiting for the three RPC builds, and about 12 minutes reporting/tool coordination.
- Build/check accounting: `pnpm --filter @recode/contracts build` ran three times; the final run took 1.65 seconds and earlier durations were not retained. Final extension/webview typechecks took about 2.9/6.1 seconds. Targeted ESLint and Prettier took 7.84/1.40 seconds. Extension/webview production builds took 2.15/1.19 seconds; `pnpm build:backend` took 15.47 seconds. `format.bat rpc` ran three times at about 2.1-2.7 seconds each; `tidy.bat rpc --check` took 2.93 seconds. `build.bat rpc --no-test` ran three times at 30.2, 44.8, and 24.9 seconds. Tests were run zero times.
- Validation stayed focused on the modified frontend packages, mock backend, and RPC module. The mock build compiled test executables but no test runner was invoked. A full repository build or test pass was intentionally skipped.
- The isolated RPC build added about 45 seconds of setup/build time because the CMake runtime publication path remained shared and locked. Confirming that path before the retry would have avoided this failed attempt. The native backend process was left running.
- The initial Prettier check failed on four TypeScript files and the first ESLint run found import order and an unused type. Both failed runs were corrected; their individual durations were not captured, estimated under 10 seconds each from the synchronous command returns. A PowerShell call without `.` did not launch `format.bat`; its duration was not captured and was under 10 seconds. Wrong-directory and wildcard path lookups also failed immediately without modifying files.
- Two attempts to remove the ignored isolated build directory were rejected by command policy; the directory remains under `build/`. Their durations were not separately recorded. No source changes were blocked.
- No agents, parallel worktrees, rebases, file conflicts, or duplicated implementation work were involved. For a similar task, inspect the native build's output path before retrying around a running process and format targeted TypeScript before lint/Prettier checks.
## Final Outcome

- Implemented the selected C expression/variable context action, native-to-simplified graph resolution, optional source mapping, isolated subgraph opening, mock fixture support, and documentation updates.
- No critical, high, or medium self-review findings remain; module-local review addenda are available at [`runtime/rpc/REVIEW_REPORT.md`](../runtime/rpc/REVIEW_REPORT.md), [`extension/REVIEW_REPORT.md`](../re-vscode/extension/REVIEW_REPORT.md), [`contracts/REVIEW_REPORT.md`](../re-vscode/contracts/REVIEW_REPORT.md), [`webview/REVIEW_REPORT.md`](../re-vscode/webview/REVIEW_REPORT.md), and [`backend-mock/REVIEW_REPORT.md`](../re-vscode/backend-mock/REVIEW_REPORT.md).
- Remaining verification limitation: the native executable could not be relinked while the active process held the output file, and no live UI/test session was run. The changed native module and static library compiled successfully.

- Final report update: 2026-09-30 19:56:39 UTC.
