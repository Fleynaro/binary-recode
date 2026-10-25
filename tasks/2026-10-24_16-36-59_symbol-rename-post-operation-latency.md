# Global Symbol Rename UI Latency Investigation

## Task Statement

Investigate why operation `op_1c34b0c0-bb04-453b-9c3d-e3e0cff325f5`, which renamed a global symbol to `lol`, was followed by roughly 20 seconds or more of loading in the Listing and Global Search UI. Correlate the operation with Grafana telemetry, inspect the relevant backend and frontend request paths, and report the measured bottleneck in plain language with evidence. This was a diagnosis task; no product-code changes were needed to answer it.

The user attached a screenshot showing VS Code in Restricted Mode. The ReCode Global Search panel has query `lol`, the Global variables filter selected, and displays “Searching analysis data…”. The central ReCode Listing view shows 70,969 entries and loading placeholders. An open generated function source contains `lol = lol + 0x11;`. Red arrows point to the search status and Listing placeholders.

## Execution Timeline

- 2026-10-24 16:36:59 UTC — Started the investigation and created this report in the selected backend worktree.
- 16:37–16:43 UTC — Correlated the rename, Global Search, Listing, source-tree and decompiler telemetry in Grafana; inspected the matching mutation and HTTP dispatch code. Grafana calls completed in under one second each; repository searches and reads completed in about 0.3–1.1 seconds per command.
- 2026-10-24 16:44 UTC — Confirmed the dominant source-tree stage and counted per-operation decompilation completion logs; finalized the diagnosis.

## Implementation Details

No product code was changed. The rename handler's global-symbol branch scans function artifacts and any published function source files for references, stores a process-local rename overlay, and refreshes only already-published affected functions. However, unlike parameter/local renames, the common response path then invokes `context.source_tree()` synchronously. See [mutations.cppm](../runtime/rpc/service/source/mutations.cppm#L761) and the common `source_tree()` call at [mutations.cppm](../runtime/rpc/service/source/mutations.cppm#L982).

The source-tree request observes a changed source version and an outdated function manifest. In this operation the ordinary synchronous-generation path ran for a project with 356 candidate functions. Global-symbol collection's non-cached path walks the full function inventory and requests a generated artifact for each function. The source-tree publisher also prepares missing function artifacts before writing its global header. See [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm#L825), especially generation selection and callbacks around lines 886–1117, plus `collect_generated_global_symbols` around line 1664; the stage ordering is in [tree.cppm](../runtime/rpc/service/source/tree.cppm#L287).

The HTTP listener accepts and serves one request at a time, and `BackendService::handle` holds the dispatch and state locks while the method runs. As a result, the expensive rename blocked subsequent UI RPC calls. See [http_server.cppm](../runtime/rpc/http_server.cppm#L573) and [backend_service.cppm](../runtime/rpc/backend_service.cppm#L232).

## Problems and Resolutions

- The rename was slow even though it did not call `refresh_model(true)`. The expensive work came from the generic source-mutation response path calling a full synchronous `source_tree()` rebuild after a global rename.
- “Global stage” timing includes more than rendering the global header: the publisher invokes `prepare_function_artifacts()` in that stage before preparing the header. The matching operation recorded 327 `Decompilation completed` events, so missing in-memory artifacts were regenerated while the RPC handler was still occupying the serialized request path.
- The changed-file response advertised 713 paths: the global header plus both generated files for each of 356 functions. The tree publisher reported 1,101 output files overall (388 type headers, one global header, and 712 function `.cpp`/`.h` files).
- Global Search and Listing were waiting behind the rename rather than spending tens of seconds executing their own queries. Their backend work was short once dispatched.

## Validation

- Grafana Loki query for the backend operation showed `rpc_method=source/renameSymbol`, `recode_rpc_handler_elapsed_us=56149740` (56.149740 s), and 713 changed paths. The operation ID was `op_1c34b0c0-bb04-453b-9c3d-e3e0cff325f5`; trace ID was `20ee9b35bde7894112706d0c898c50e3`.
- The source-tree completion log for that same operation reported 55.195533 s total: 49.424 ms inventory preparation, 55.145758 s publication, and 0.350 ms finalization. Publication-stage logs attributed 54.200029 s to the global stage, 0.787464 s to type files, and 0.142788 s to function-file publication. The tree listed 356 functions and 1,101 output files.
- A Loki metric query counting `Decompilation completed` for this operation returned 327.
- Tempo search for `{ span.rpc.method = "search/global" }` over 2026-10-24 16:34–16:35 UTC found four requests with end-to-end durations of 49.057–53.650 s. Their backend handlers ran for only 6.988–33.401 ms after dispatch.
- Tempo showed a `listing/range` request waiting about 19.28 s end to end; its backend execution was about 2.4 ms after dispatch. This matches the loading shown in the screenshot.
- No build or test was run because no product code changed and this report records an observed production-like RPC operation rather than a code change.

## Performance and Process Reflection

- Total wall-clock investigation time: approximately 7 minutes, from report creation at 16:36:59 UTC to completion at 16:44 UTC.
- Most time was spent correlating existing telemetry and validating code paths; there were no builds, tests, setup waits, retries, worktree conflicts, or duplicated work.
- Grafana calls completed in under one second each. Repository search/read commands took about 0.3–1.1 seconds each. These are approximate tool wall times from the command runner.
- A focused trace/log investigation was appropriate here: the operation already had detailed correlated telemetry, including handler timing, source-tree stage timings, and decompilation counts. Running a full backend suite would not help explain this runtime observation.
- For a future incident, query the operation ID first, then inspect source-tree stage logs and request traces; this produced the cause without adding instrumentation or running expensive tests.

## Final Outcome

The measured delay was caused by synchronous source-tree generation inside global-symbol rename: 327 functions were decompiled during a 55.2-second source-tree pass, most of which was charged to the publication “global stage.” The backend's single-request HTTP serving path and dispatch lock then made Global Search and Listing wait behind the rename, even though their own backend handlers took milliseconds. `refresh_model(true)` was not called. No product code was changed; replacing this global-rename response path with a scoped result and preserving consistency without a whole-tree barrier remains a follow-up optimization.
