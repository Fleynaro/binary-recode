# Investigate and Fix the Ready-Mode Analysis Bottleneck

## Task Statement

Investigate why backend analysis takes unusually long when the frontend is launched with `dev:extension:real:ready`. Inspect Grafana traces to identify the bottleneck, determine whether the recent change to `services/analyzers/tests/data/test_analyzers_integration.cpp` is related, and establish whether the observed loading is slow completion or an analysis failure. The user reports that all backend tests pass. Apply a focused fix if the cause is localized.

The reported user-visible symptom was that generated `recode/functions/*` and `recode/types/*` content did not appear while initialization waited, `EventsLogViewer` did not load, and Global Search hung.

## Execution Timeline

- 2026-10-09 11:13:41 UTC - Began this investigation and created this report. Used the prior ready-mode trace as the baseline.
- About 11:16 UTC - Aggregated baseline Tempo trace `084e6b2713727278def95fc7932321f0`: 7m41s total, 361 legacy-analyzer spans totaling 426.1s. No-return discovery consumed 192.7s over 40 calls; Aggressive Instruction Finder 59.1s over 22; Decompiler Switch Analysis 53.4s over 3.
- About 11:19 UTC - Confirmed the ready executable included the recently added fixture export `snapshot_kernel_heap_graph_publish`. That function decompiled in approximately 20-27ms, so the added function itself was not the minutes-long operation.
- 11:23-11:24 UTC - Added a fixed-point exit to no-return propagation. The focused `build.bat rpc` build succeeded in about 62s.
- 11:25-11:29 UTC - Ran ready mode again. No-return discovery fell from 192.7s to about 29.9s over 44 spans, with a 0.77s maximum call.
- About 11:29 UTC - Changed switch analysis to process only distinct function entries named by add/change events.
- 11:31:27-11:38:32 UTC - The next ready trace showed a 3m24.6s analyzer profile, followed by publication of 13,664 event drafts (12,793 new events). Loki recorded analysis completion at about 11:38:32 UTC.
- About 11:39-11:49 UTC - Inspected the projection coordinator and SQLite store. The coordinator persisted each event in a separate transaction. Added a batch persistence API and changed SQLite to persist the batch in one transaction.
- About 11:47-11:50 UTC - The first post-batch build failed at link time with LNK1168 because the earlier ready-mode backend still held the executable open. Stopped only that owned Extension Host/backend tree and reran `build.bat rpc`; the focused build succeeded in about 38s.
- About 11:51-11:58 UTC - Ran ready mode with batch persistence. Small SQLite batches took 1.41s for 917 events and about 0.10s for 139. The final 13,664-draft publication still spent 141.9s in SQLite because the FTS idempotency query scanned its `UNINDEXED` identity columns for every event.
- About 12:00 UTC - Confirmed the SQLite query plan used a full FTS virtual-table scan for identity checks. Added a regular primary-key table for those identities and backfilled it from existing FTS rows on open.
- 12:02-12:03 UTC - The focused `build.bat rpc` build after the FTS-key change succeeded in about 60s. The ready-mode launcher completed setup in about 18s.
- 12:03:07-12:07:27 UTC - The final ready run completed successfully in about 4m20s. Its analyzer profile took 223.29s with 382 analyzer invocations and zero errors. Loki recorded `Project analysis completed` at 12:07:27 UTC. The generated workspace contained 162 function files, 3 type files, and 1 global file.
- About 12:14 UTC - Reviewed the staged source diff, updated the port evidence, checked report encoding, and ran `git diff --check`.

## Implementation Details

- In [`services/analyzers/non_returning_functions/src/non_returning_functions.cppm`](../services/analyzers/non_returning_functions/src/non_returning_functions.cppm), transitive no-return propagation now stops when a full pass marks no new function. It repairs existing callers on the initial pass and repairs newly inferred targets as they appear. The evidence rules are unchanged.
- In [`services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm`](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm), switch analysis now decompiles only distinct function entries named by the current function-added/function-changed events rather than rescanning all eligible functions for each event.
- Added `IProjectionStore::persist_batch` in [`core/contracts/projection.cppm`](../core/contracts/projection.cppm), and updated commit and rebuild paths in [`runtime/projections/projection_coordinator.cppm`](../runtime/projections/projection_coordinator.cppm) to use it.
- In [`runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm), SQLite now stores one complete event batch in one transaction. A companion `event_history_fts_v2_keys` table gives idempotency checks a B-tree primary-key lookup instead of scanning FTS5 `UNINDEXED` columns for each event. Existing FTS identities are backfilled on open.
- Updated the corresponding `GHIDRA_PORT.md` evidence for the no-return and switch-analysis runtime optimizations. Both changes preserve the existing analyzer evidence and event contracts.
- The ready executable included the changed integration fixture, but its new exported snapshot function took only about 20-27ms to decompile. The observed slowdown came from repeated whole-context analysis and event persistence, not that function body.

## Problems and Resolutions

- The baseline Tempo trace was large, so it was parsed and aggregated by span name and analyzer ID instead of printed in full.
- The first SQLite batch-transaction optimization exposed a second bottleneck: each FTS5 identity check scanned the unindexed identity columns. The B-tree key table removed that per-event scan. `EXPLAIN QUERY PLAN` then reported `SEARCH event_history_fts_v2_keys USING COVERING INDEX sqlite_autoindex_event_history_fts_v2_keys_1 (project_id=? AND event_id=?)`.
- The final Tempo response ended at the large `event_store.append` span even though Loki recorded analysis completion 20 seconds later. Therefore the final run's exact SQLite persistence span is unavailable; its completion time is taken from the lifecycle log. The prior run directly measured 141.9s in SQLite and about 153s for the full result-publication span.
- One build attempt failed with LNK1168 because the task-owned previous ready backend held the binary open. Stopping that exact process tree released the lock; the next focused build succeeded.
- A one-off Python EXPLAIN diagnostic failed in under one second because PowerShell removed nested quoting. Re-running the query through a PowerShell here-string produced the query plan above.
- Old local Tempo trace data had already been cleared under the user's earlier explicit authorization in the preceding ready-mode task. Grafana dashboard/account data and Loki logs were retained.

## Validation

- `build.bat rpc` - five runs: four successful focused builds (about 62s, 39s, 38s, and 60s) and one failed link attempt (about 64s, LNK1168 from the active backend process). No full-project build was run.
- `pnpm run dev:extension:real:ready` - four ready-mode reproductions during this task. The final run completed the full analysis in about 4m20s and emitted no analyzer errors.
- Tempo baseline and final profile comparison: baseline legacy analyzers totaled 426.1s; the final run totaled 223.18s across 382 invocations with `error_count=0`. Current leading costs were Aggressive Instruction Finder 48.82s, Non-Returning Functions 33.26s, Decompiler Switch Analysis 30.58s, Decompiler Parameter ID 19.68s, and Embedded Media 16.67s.
- Loki lifecycle query confirmed `Project analysis completed` for operation `op_f3a9b1e8-e3ed-4384-b894-2adb08496ef6` at 12:07:27 UTC. The project-open-to-completion interval was about 4m20s.
- Read-only SQLite plan check confirmed the new key lookup uses the composite primary-key covering index. Filesystem inspection confirmed 162 generated function files, 3 types, and 1 global in the final ready workspace.
- `git diff --check` - passed. The staged source and working-tree documentation diff was reviewed for accidental files, secrets, local values, and missing comments.
- No tests, formatting, or static analysis were run. The user reported that backend tests pass but did not request rerunning them; validation used focused builds, traces, query-plan inspection, and the authorized ready-mode workflow.

## Performance and Process Reflection

- Total wall-clock duration was approximately 61 minutes, from 11:13:41 UTC to about 12:15 UTC at final verification.
- Estimated active source editing and port-document updates: about 12 minutes. Trace and source investigation: about 19 minutes. Focused build commands: 4m23s across five attempts. Four full ready-mode runs took roughly 20-23 minutes of observed runtime; trace inspection was done during some runs, so pure idle wait was lower and is not separately timed.
- Four ready-mode runs were justified because each exposed a distinct bottleneck in sequence: no-return propagation, switch-analysis rescanning, per-event SQLite transactions, and unindexed FTS identity checks. The final run measured the combined changes.
- One approximately 64s build retry was lost to the owned backend's file lock. The Python query-plan attempt cost under one second before being corrected. The oversized trace response was handled by parsing and compact aggregation. No dependency, infrastructure, worktree, or parallel-agent conflicts occurred.
- No tests or broad builds were repeated. The narrow RPC/backend target and real ready workflow covered the changed runtime paths. Future diagnosis can be faster by adding a duration/count attribute for the final publication phase and querying top analyzer totals before starting the next full ready run.

## Final Outcome

The reported loading was very slow successful analysis, not an analyzer failure. The baseline run took 7m41s. The combined focused changes reduced legacy-analyzer span time from 426.1s to 223.18s and the final ready run completed in about 4m20s with zero analysis errors. The new fixture function itself cost only 20-27ms.

The largest identified faults were repeated no-return propagation after reaching a fixed point, switch analysis rescanning unrelated functions, one SQLite transaction per event, and an O(n^2)-like FTS idempotency check against unindexed identity fields. These have focused fixes. The UI's synchronous initialization is still visibly waiting for analysis completion, and the final trace did not include the SQLite tail span. Remaining analyzer work is led by Aggressive Instruction Finder (48.82s), no-return propagation (33.26s), and switch analysis (30.58s); further reductions would require separate targeted work.