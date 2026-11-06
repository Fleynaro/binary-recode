# Task: Diagnose Missing Suggestions in the Native Data Type Picker

## Task Statement

Check why the native Data Type Picker omits some types, including `uint4`, even though the picker uses the `search/global` RPC. Trace the picker query, the backend `typePicker` path, the indexed type-search projection, and frontend QuickPick mapping. Determine whether built-in primitive types are only held in RAM or are available to project search. The user attached a screenshot showing the picker for `engine_state`, the query `uint4`, and only the "Use typed expression" row, with no `uint4` suggestion.

## Execution Timeline

- 2026-11-06 00:30:29 UTC - Started the diagnosis. Checked the paired checkout state and kept the earlier staged Global Search primitive-display change untouched.
- Read the native picker request and mapping in the extension, backend `search/global` validation/dispatch, and the SQLite type-search candidate/page logic.
- Discovered a live backend and queried `search/global` with `query=uint4`, `filter=types`, `typePicker=true`, and `limit=30`; repeated without `typePicker` to compare the normal type-search route.
- Inspected the native primitive seeding path and the focused backend search integration coverage.
- Queried Tempo for actual picker calls and fetched the correlated trace and Loki logs. A frontend-originated five-character picker query completed successfully and the backend reported one primitive match and one result.
- Checked the active extension-host logs for the picker's catch-path warning and attempted a read-only UI snapshot. The VS Code extension-development window was minimized; refreshing the app inventory did not make it inspectable.
- 2026-11-06 00:45 UTC (approx.) - Completed source, runtime, telemetry, and local-log checks. No source code or tests were changed.

## Implementation Details

- No implementation changes were made. The user asked to check the cause; the live request path did not reproduce a backend or source-mapping defect.
- The backend seeds `type.uint4` as a canonical primitive in [`backend_service.cppm`](../runtime/rpc/backend_service.cppm). The `search/global` handler forwards `typePicker` to the project-model type search in [`search.cppm`](../runtime/rpc/service/search.cppm).
- The SQLite search accepts the picker-only candidate mode, uses the trigram candidate path for `uint4`, excludes fields, and returns a bounded page in [`sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm). Live telemetry reported `materialized_trigram_candidates`, one returned row, and a completed scan.
- The native picker derives the base query, sets `busy`, temporarily leaves only the typed-expression action visible, and after the RPC response maps every result with `kind === 'types'` to a QuickPick row in [`extension.ts`](../../wt/gta5-migration/re-vscode/extension/src/extension.ts). The temporary action-only state is therefore expected during the 140 ms debounce and request wait.
- The frontend search-result validator accepts `category: primitive` in [`backendClient.ts`](../../wt/gta5-migration/re-vscode/extension/src/backendClient.ts); query parsing is in [`typeExpression.ts`](../../wt/gta5-migration/re-vscode/extension/src/typeExpression.ts).
- The focused RPC behavior is covered by [`backend_service_search_tests.cppm`](../runtime/rpc/tests/integration/backend_service_search_tests.cppm), including type-picker requests and exclusion of fields.
- Runtime evidence: the direct picker-mode RPC returned `id=type.uint4`, `name=uint4`, `category=primitive`; normal `search/global` returned the same result. A separate frontend-originated type-picker trace of query length 5 completed with status OK, `primitive.matched_count=1`, and `result_count=1`. The exact query string is not stored in telemetry, so identifying that trace's text as `uint4` would be an inference; the direct RPC confirms `uint4` explicitly.
- The active extension-host log contained no `Native type picker search failed` warning or `search/global` validation error. The supplied screenshot is consistent with the brief pending/debounce state, but the minimized window prevented confirming whether the suggestion appeared after that interval.

## Problems and Resolutions

- `runtime\\rpc\\rpc-agent.bat help` is not a supported command and returned the supported-command list. Switched to `discover` and `call-base64`.
- The first test-file path guess omitted `tests\\integration`; corrected it to `runtime\\rpc\\tests\\integration\\backend_service_search_tests.cppm`.
- The first Tempo TraceQL query put a pipeline filter after the selector and was rejected. Retrieved the TraceQL basic-filter documentation and reran with both attributes inside the selector.
- The first source line-number search used backend-relative paths while in the frontend checkout. Reran it from the backend root.
- One initial `rg` pattern was rejected by PowerShell because the ampersands were not quoted; reran with a safely quoted pattern. A `git cat-file` probe also failed on shell parsing; `git show` confirmed the commit metadata instead.
- The VS Code extension-development window was minimized, and the CUA state capture reported that it could not inspect the window. Refreshed the app/window inventory and retried once; it remained minimized. This leaves the final rendered QuickPick state unverified, while backend, frontend RPC telemetry, source mapping, and extension-host logs were checked independently.

## Validation

- `runtime\\rpc\\rpc-agent.bat discover` - found the live GTA 5 backend instance.
- `runtime\\rpc\\rpc-agent.bat call-base64 <live-instance> search/global <base64-params>` - picker mode with `uint4` returned one primitive row (`type.uint4`); normal type search returned the same row. The two read-only RPC calls completed together in about 1.34 seconds.
- Source inspection confirmed the primitive seed, `typePicker` forwarding, SQLite trigram candidate path, QuickPick mapping, and `primitive` response validation.
- Grafana Tempo trace inspection showed a frontend-originated picker request completed successfully and a backend search with one primitive result. Its SQLite type-search span took about 1.44 ms; the backend search span took about 3.77 ms.
- Correlated Loki query returned `Global search completed` with result count 1 and a successful frontend operation record.
- Searched the current extension-host log for `Native type picker search failed`, `Type search failed`, and `Invalid response for search/global`; no matching failure was present.
- Did not run builds or tests: this task made no code changes, and the request was a diagnosis. No performance benchmark was needed for the bounded exact-name query; runtime span timings were inspected instead.

## Performance and Process Reflection

- Total wall-clock duration: approximately 15 minutes (from 00:30:29 UTC to completion around 00:45 UTC).
- Time allocation: about 13 minutes of source/runtime/telemetry investigation, under 1 minute checking the extension-host logs and UI availability, and about 1 minute recording the report. No code editing, builds, or test execution occurred.
- The direct RPC pair took approximately 1.34 seconds; the measured SQLite query and backend search spans were approximately 1.44 ms and 3.77 ms. Source reads, local log search, and Grafana lookups each completed in under a few seconds. No long waits or repeated polling occurred.
- Several short command/tool mistakes were corrected immediately: unsupported `help`, one incorrect test path, an invalid TraceQL filter placement, and one grep from the wrong checkout. None caused a material delay.
- No parallel agents or worktree conflicts occurred. Existing staged frontend changes and unrelated worktree reports were left untouched.
- The UI snapshot needed to confirm the visible row could not be captured because the target window was minimized. A similar investigation would be faster with the extension-development window restored before starting.

## Final Outcome

- `uint4` is not only an in-memory type: the live backend returned its canonical `type.uint4` identity from the indexed `search/global` type-picker query, and the SQLite span showed a materialized trigram candidate search with one returned row.
- The inspected frontend source and built bundle accept primitive search rows and map `kind: types` results to QuickPick rows without filtering out `primitive`. The frontend-originated RPC trace and extension-host logs show no backend or response-validation failure.
- The screenshot's action-only list can occur during the picker's 140 ms debounce and while the request is pending. That is the most likely explanation consistent with the evidence, but it is not proven because the extension-development window was minimized and could not be visually checked.
- No source fix was made because the current backend and frontend path returned the requested type successfully and no source-level defect was reproduced. If the row remains absent after the picker has been idle beyond the debounce/request interval, the remaining useful next step is to reproduce with the extension window visible and capture the exact QuickPick state.
