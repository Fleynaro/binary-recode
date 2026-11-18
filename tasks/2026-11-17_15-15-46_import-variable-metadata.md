# Task: Investigate IMPORT Function Variable Metadata Loading

## Task Statement

Investigate why the frontend listing reports that variable metadata could not be loaded for IMPORT functions, even though their parameters appear in the listing. Determine whether the frontend is incorrectly requesting local-variable data or identify the actual cause. Do not make a fix in this task.

The user supplied a screenshot showing the expanded `LoadLibraryExW` import function with a visible warning, “Some variable metadata could not be loaded: Retry,” and rows for the return value and three parameters (`lpLibFileName`, `hFile`, and `dwFlags`) with types but “Not reported” storage. Nearby imported functions include `LCMapStringW` and `IsValidCodePage`.

## Execution Timeline

- 2026-11-17 15:15:46 UTC — Started investigation and created this report before repository inspection.
- 2026-11-17 15:16–15:18 UTC — Traced the disclosure component, `function/get`, `highPcode/get`, generated artifact retrieval, and external-function queue filtering. Confirmed the frontend unconditionally requests both metadata and full High P-Code when the IMPORT disclosure opens.
- 2026-11-17 15:19 UTC — Recorded the likely cause and relevant caveat; no source files changed.

## Implementation Details

- No product implementation changes were made, as requested.
- [`../re-vscode/webview/src/components/FunctionVariablesDisclosure.tsx`](../re-vscode/webview/src/components/FunctionVariablesDisclosure.tsx) requests `function/get` and `highPcode/get` concurrently for every expanded function. Its warning is generic and combines failures from either request. The row construction also falls back to header parameters and locals if metadata is missing.
- [`runtime/rpc/service/functions.cppm`](../runtime/rpc/service/functions.cppm) implements `function/get` as a metadata lookup. `highPcode/get` requires a generated artifact and rejects the request if no artifact exists or its High-P-Code portion is incomplete.
- [`runtime/rpc/backend_source_rpc_function_artifacts.cppm`](runtime/rpc/backend_source_rpc_function_artifacts.cppm) shows that a missing durable artifact may lead to a pending generation request; the endpoint is designed for functions with native/decompiler output.
- [`runtime/rpc/service/task_queue.cppm`](runtime/rpc/service/task_queue.cppm) filters external functions out of local decompilation queue admission. The integration test [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](runtime/rpc/tests/integration/backend_service_project_tests.cppm) asserts imported/external functions do not enter that queue.
- The backend exposes `isImport` in function metadata, but the disclosure load path does not branch on that flag.

## Problems and Resolutions

- The initial broad text search included reports and generated/build content and produced a truncated, oversized result. Narrowed searches to frontend source and relevant backend RPC files.
- Two exploratory `rg` commands used wildcard/regex syntax that PowerShell interpreted as path arguments and failed immediately. Replaced them with direct file paths and simpler searches; no project state was affected.
- The screenshot does not include the underlying RPC error text or a request trace, so the specific runtime rejection message cannot be proven from this artifact alone.

## Validation

- Inspected the frontend request and failure aggregation code, backend RPC routing and handlers, generated-artifact missing/incomplete branches, and external-function queue exclusion.
- No builds or tests were run: this was a read-only investigation, and source changes were explicitly out of scope.
- Confirmed the pictured rows are consistent with successful function metadata plus missing graph data: parameter names/types can be returned by `function/get`, while the UI adds reference counts only when a graph is available. The screenshot has no reference-count suffix on those rows.

## Performance and Process Reflection

- Total wall-clock duration: approximately 3 minutes 10 seconds (15:15:46–15:18:54 UTC; final report update at approximately 15:19 UTC).
- Repository investigation and command execution: approximately 3 minutes; no build, test, or external wait time.
- Search/read commands: approximately 15 commands, each completing in under 1 second. One overly broad search was truncated; two malformed PowerShell search invocations failed in under 1 second each and were corrected.
- No edits to product code, parallel work, worktree conflicts, retries of builds/tests, or generated artifacts.
- A targeted initial search by the exact warning text would have found the component faster than the initial broad retry/metadata search.

## Final Outcome

- The frontend does not issue a separate RPC to fetch “local variables.” It issues `function/get` plus `highPcode/get` in full mode. The latter returns the graph and its local-variable symbol inventory together.
- The most likely cause is that the UI is asking for a full High P-Code graph for an imported function. The function signature/parameters are available, but an IMPORT has no local body graph to materialize; the backend graph endpoint requires a complete generated graph artifact, and imported functions are excluded from local decompilation queue admission. The generic warning then makes a graph failure look like a general variable-metadata failure.
- The screenshot supports this: parameter rows and types are visible, but graph-dependent reference counts are absent. The exact backend rejection text remains unverified because the screenshot does not show it and no live request trace was available.
- No fix was made, per instruction. The likely follow-up is to treat import metadata as complete without requesting High P-Code, while preserving graph loading for body-backed functions.
