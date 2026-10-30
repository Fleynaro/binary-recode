# GTA5 Slow RPC and Decompilation Investigation

## Task Statement

Investigate the slow operations reported from the user's GTA5 migration session: `op_d3e8845d-fb08-43e1-9c17-b187893abd44`, `op_bd55f8f7-a980-4de6-9289-530b6bd84f7b`, and `op_cd428a10-0f8d-4498-b7ba-8e279bac4c9b`; also investigate slow decompilation operation `op_88e3f87148bc2379a1796f8cfa8893fa`. Use correlated Grafana logs and traces to find expensive stages and determine whether broad traversals or repeated work are involved. Trace the measured paths into the source and document evidence, likely causes, and practical next steps. Preserve the currently running project and do not run full test suites.

## Execution Timeline

- 2026-10-29 00:05:36 UTC — Created this report and started the investigation.
- 00:05–00:06 UTC — Checked the runtime RPC discovery directory and backend logging configuration. No live RPC instance was discoverable; the selected worktree `.env` has TRACE logging enabled, but that does not establish the configuration of the historical backend process.
- 00:06–00:09 UTC — Queried narrow Loki time windows for the four operation IDs and correlated the frontend operation records with backend completion and stage logs.
- 00:09–00:12 UTC — Followed the event-store recovery, global-search, and decompiler paths in source. Checked Grafana Tempo for the operation traces; Tempo returned no spans for the known IDs.
- 00:12–00:14 UTC — Repeated targeted Loki queries to retrieve structured metadata omitted from the initial summaries, confirmed the initialization was an existing-project open, and completed this report.
- 2026-10-29 00:16:19 UTC — Finalized the evidence report after validating source references and the working-tree diff.

## Implementation Details

No implementation files were changed. The investigation report is the only task artifact.

### Measured operations

| Operation | Observed duration and evidence | Diagnosis |
|---|---|---|
| `op_bd55f8f7-a980-4de6-9289-530b6bd84f7b` | `workspace/initialize` backend handler: 14,968,796 μs; frontend operation: 14,982 ms. | Existing-project initialization. Event-history recovery alone processed 956,136 events and logged completion about 10.8 s after the frontend operation began. This is the clearest measured bottleneck. |
| `op_cd428a10-0f8d-4498-b7ba-8e279bac4c9b` | `search/global` handler: 8,794,628 μs; frontend operation: 8,804 ms. Backend-to-client overhead was 5 ms and transport read was 72 ms. | Work is inside the backend handler, not client transport. The response returned 25 rows while reporting 1,090,299 matching items before paging. Exact category counts over a million-item catalog are the strongest source-level suspect; child spans were unavailable, so no single SQL statement can be blamed conclusively. |
| `op_d3e8845d-fb08-43e1-9c17-b187893abd44` | Frontend `search/global` started at 23:01:11.631Z and emitted the 5 s slow-operation warning at 23:01:16.631Z. No finish record was present through 23:30Z, and no backend log matched the operation ID in its time window. | Unresolved. Evidence cannot distinguish a request stuck before backend dispatch, an incomplete backend handler, or missing telemetry. It should not be attributed to the same cause as the completed search without a live correlated trace. |
| `op_88e3f87148bc2379a1796f8cfa8893fa` | Native decompilation started at 22:58:44.040Z. Provider instruction decoding completed at 22:58:56.127Z; decompilation completed at 22:58:56.187Z; generated files were published at 22:58:56.794Z. | About 12.1 s elapsed before the native action pipeline, which then completed in tens of milliseconds. The slow interval covers child-function discovery and provider-body predecode. Source shows repeated per-address provider lookups across passes as a credible N+1/repeated-work candidate, but missing Tempo spans prevent measuring its share. |

All times above are from Loki structured metadata and log timestamps. The operation timestamps show that these events occurred on 2026-10-28, before this investigation began on 2026-10-29.

### Project initialization and recovery

The initialization log says `created=false`, `directory_preexisting=true`, and revision `956136`; therefore this RPC reopened an already-existing, migrated project. It was not archive extraction or first-time GZF parsing. The event-store recovery log records 183 frames, 956,136 events, 956,136 idempotency-index entries, zero examined collision candidates, and zero hash collisions.

The hot path is visible in [`append_only_log.cppm`](../runtime/event_store/append_only_log.cppm#L1568): recovery scans frames from `events.log`, verifies checksums, decodes each event, validates sequence order, indexes event identities/idempotency keys, updates project revisions, and extends the history-prefix identity per event. `index_recovered_event` inserts each recovered event into the event ID index and, for nonempty keys, the idempotency index ([source](../runtime/event_store/append_only_log.cppm#L1404)). This is O(number of historical events + encoded bytes) work on open and retains O(number of indexed events) index entries in memory. The log confirms the scale was 956k entries for this project.

`project_session.cppm` invokes coordinator recovery before marking the project open and records the projection-recovery strategy and event counts ([source](../runtime/project/project_session.cppm#L1509)). The event-store completion log appears at 22:57:06.069Z; the session-open log appears at 22:57:07.363Z; the primary-binary-loaded log appears at 22:57:09.030Z; and the RPC completed at 22:57:10.234Z. These timestamps bound the remaining work but do not provide durations for the nested projection-recovery span because Tempo did not return spans.

The same open logged that source-tree inventory was deferred, with 169,884 functions and 206 type files in its counts. Source marks this inventory as deferred and reports zero entity rows read for that inventory. It is not evidence that a 169k-function tree walk caused the 15 s initialization.

The recovery span in source exposes a `recode.event_store.recovery.bytes_scanned` attribute, but this value was not present in Loki’s recovery summary. Exact `events.log` bytes and peak RAM therefore remain unmeasured. The event count and index-entry count are still direct evidence of project-wide work and retained state.

### Global search

For `op_cd428a10-0f8d-4498-b7ba-8e279bac4c9b`, the backend logged filter `all`, 25 returned rows, 1,090,299 matches before paging, and `scan_complete=true`. The handler duration is 8.795 s; transport and client overhead total less than 0.1 s.

The search implementation limits retained candidates to a page per result bucket in [`search.cppm`](../runtime/rpc/service/search.cppm#L230), and function search uses the SQLite projection rather than walking the function catalog ([source](../runtime/rpc/service/search.cppm#L320)). Thus the evidence does **not** show that the handler returned or hydrated a million rows into RAM. It does show that it computes an exact total and category counts for a catalog whose reported aggregate exceeds one million.

The SQL path makes that cost plausible:

- With an empty function query, `function_text_search_page` uses `SELECT COUNT(*)` over the project’s current function events, then separately reads a limited page ([source](../runtime/storage/sqlite_entity_query.cppm#L780)). This is a bounded-memory but O(F) index/table count over current functions.
- Symbol search performs `COUNT(DISTINCT ...)` grouped by symbol category, then executes bounded page queries ([source](../runtime/storage/sqlite_entity_query.cppm#L975)). For an empty query, the direct current-symbol projection is used; distinct identity counting can visit a large fraction of the symbol rows.
- Types and strings similarly return exact category totals along with bounded visible rows ([search source](../runtime/rpc/service/search.cppm#L570), [SQLite query source](../runtime/storage/sqlite_entity_query.cppm#L1280)).
- Search merges the page candidates and only sorts the small result page, so the C++ page sort is not the million-row bottleneck ([source](../runtime/rpc/service/search.cppm#L720)).

The query text itself is intentionally not logged. Therefore I cannot prove from Loki whether this request used an empty query (the likely interpretation of an `all` result count equal to the full catalog) or a query matching nearly the entire catalog. The exact count requires broad work in either case when the match set is this large. The child spans that would identify time spent in each category count were not retrievable from Tempo.

There is also an O(G) scan of `generated_global_symbols()` for nonempty `all`/`globals` text searches ([source](../runtime/rpc/service/search.cppm#L414)); a counter is attached to a span, but no span data was available to establish whether this branch ran or how many globals it scanned for this operation. It is a separate candidate, not a proven cause of this particular 8.8 s call.

### Decompilation

The slow task decompiled `function-5381133628` at `0x140bd953c`, named `FUN_140bd953c`. Its function body was reported as 169 bytes. The provider-decoding completion log reports five bodies total, 208 decoded instructions, and 1,112 provider p-code operations. The root function alone had 52 raw instructions and 45 final p-code operations. This is a small bounded request, not a traversal of GTA5’s entire function catalog.

In [`decompiler_impl.cppm`](../services/decompiler/src/decompiler_impl.cppm#L5318), the native engine calls `FunctionProvider::functions()` before starting the `decompiler.decode_bodies` span, then predecodes the root and directly supplied child bodies. The decode-completion event is at 22:58:56.127Z. Provider symbol/prototype/flow installation followed at 22:58:56.143Z, the action pipeline finished at about 22:58:56.182Z, and decompilation completed at 22:58:56.187Z. Consequently, the 12.1 s delay is before the native action pipeline; the action pipeline itself is not responsible.

Two source-level repeated-work paths deserve focused instrumentation and likely optimization:

1. `QueryFunctionProvider::functions()` walks the root’s bounded instruction evidence and resolves each direct target with `query_->function_at`; it then queries instructions for each accepted child body ([source](../services/decompiler/decompiler_service.cppm#L841)). This is bounded to the root and its directly reached child bodies, but can issue many address/function lookups for a call-heavy function.
2. During `decode_body`, `ContractPcodeProvider::decode(address)` calls `instruction_with_pcode_at(address)` for each instruction ([source](../services/decompiler/decompiler_service.cppm#L443)). The SQLite-backed project query performs an address lookup, and for a legacy p-code row may also check the listing publication sequence ([source](../runtime/projections/software_model_projection.cppm#L1634)). The native `ProviderTranslate` later asks the provider for instructions again. The port notes that predecoded instructions are not reused by the later flow pass, and `instructionLength()` may independently request the provider ([documentation](../services/decompiler/HIGH_PCODE_DFG_CFG.md#L43)). Successful p-code-bearing point lookups are not retained in `ContractPcodeProvider`’s fallback-decode cache.

This makes per-instruction SQLite/event lookups and repeated decode a credible N+1/redundant-work explanation for a 12 s delay on only 208 instructions. However, the available logs only bracket the combined child-discovery/predecode stage; without Tempo stage durations or per-request provider counters, the individual contribution is unproven. The request-local instruction snapshot cache is bounded to 1 MiB per active decompilation and only caches function bodies requested by that task ([source](../services/decompiler/decompiler_service.cppm#L121)); this points toward query repetition/verification cost rather than an unbounded project-wide RAM index.

### Operation that did not complete

`op_d3e8845d-fb08-43e1-9c17-b187893abd44` has only two frontend lifecycle records: start and the five-second warning for `search/global`. No matching frontend finish was found through 23:30Z, and no backend log matched the operation ID or its trace ID in the corresponding time range. Grafana’s absence of a backend record is not proof that the request never reached the backend; it means this investigation cannot localize the wait. The runtime discovery script also returned no live RPC instances, so it was not safe to reproduce against the user’s GTA5 project during this read-only pass.

## Problems and Resolutions

- **Tempo contained no searchable spans for these operations.** Direct trace retrieval returned an empty result, and TraceQL queries by operation ID returned no traces. The investigation used correlated Loki records and source instead. Stage-level timing conclusions are explicitly limited to the logs that exist.
- **Wide Loki queries hit the configured cost guardrail.** Initial broad windows (including 24-hour/7-day attempts) were rejected or exceeded the accepted range. Queries were narrowed to the known 14–30 minute operation windows and filtered by `recode_operation_id`/trace ID; the successful queries scanned hundreds to roughly 1,300 lines in their selected streams.
- **One shell excerpt command failed because Windows PowerShell does not accept `&&` as a command separator in this environment.** The source reads were rerun as separate PowerShell statements. No repository source was modified by the failed command.
- **One source search initially named a nonexistent `storage` directory.** The search was corrected to the actual `runtime/storage` module.
- **An initial tool listing emitted excessive metadata and was truncated.** Tool names and schemas were then filtered before use. No diagnostic result was lost.

## Validation

- Read-only RPC discovery: `runtime\\rpc\\rpc-agent.bat discover` — no live ReCode runtime RPC instances discovered. No backend restart, new migration, or user-project mutation was performed.
- Backend environment inspection: `.env` contained `RECODE_LOG_LEVEL=TRACE`, TRACE component overrides including `source=TRACE`, and `RECODE_DISABLE_TELEMETRY=0`. This is the worktree configuration only; the historical process’s startup configuration could not be revalidated after it exited.
- Grafana Loki: successful targeted queries for all four operation IDs and the associated trace IDs. The completed search’s server duration, match counts, and transport overhead were read from structured metadata. The initialization’s existing-project flags and event-recovery counts were independently confirmed from two log records.
- Grafana Tempo: `get_tempo_trace`/TraceQL for the known traces returned no spans. This is a tooling/data limitation, not a code test result.
- Source inspection: `runtime/event_store/append_only_log.cppm`, `runtime/project/project_session.cppm`, `runtime/rpc/service/search.cppm`, `runtime/storage/sqlite_entity_query.cppm`, `runtime/projections/software_model_projection.cppm`, `services/decompiler/decompiler_service.cppm`, and `services/decompiler/src/decompiler_impl.cppm`, plus `services/decompiler/HIGH_PCODE_DFG_CFG.md`.
- No build or tests were run: this task was an evidence-gathering investigation and no code changed. Full tests were intentionally skipped, as requested by the project rules for expensive checks and because they cannot validate these historical measurements.

## Performance and Process Reflection

- Total wall-clock duration: approximately 10 minutes 43 seconds, from 00:05:36 UTC to 00:16:19 UTC.
- Approximate effort split: 4 minutes for RPC/configuration and Grafana correlation; 3 minutes for source tracing; 1 minute for bounded-query retries and completion checks; 2 minutes for report writing; 43 seconds for final reference/status validation. These are estimates from the task timeline and command returns, not a profiler. Grafana calls returned promptly; time was mainly spent inspecting and correlating evidence.
- Builds/tests run: 0; each had duration 0 because none was started. Full suites were not appropriate for this investigation.
- Validation commands: `runtime\\rpc\\rpc-agent.bat discover` ran once and returned immediately; `git diff --check` ran once and returned successfully in under one second. No repeated build/test command or long-running wait occurred.
- Failed attempts: a few broad Grafana queries were rejected by range/cost limits; one invalid TraceQL form and the corrected PowerShell/source-search commands were retried. They cost under a minute collectively; no long-running command or build wait occurred.
- No agents or worktrees were created, so there were no merge, rebase, or parallel-worktree conflicts.
- A faster follow-up should add an exported span-duration summary for search count/page sub-stages, expose decompiler provider lookup/cache counters at the task span, and make event-store recovery progress/byte counters available in Loki or ensure Tempo retains its spans. Those three diagnostics would replace source-based inference with direct stage timing.

## Final Outcome

The investigation identifies one confirmed broad startup cost: reopening the existing project scans and indexes 956,136 event records, with event-history recovery consuming approximately 10.8 seconds of a 15-second initialization. The completed global search is backend-bound and reports 1,090,299 pre-page matches while returning 25; broad exact counting over SQLite’s current entity indexes is the leading, but not uniquely proven, 8.8-second cost. The decompilation’s 12.1-second delay occurs before native actions and is consistent with repeated point lookups/decode passes over only 208 instructions, not a project-wide traversal; finer timings are unavailable. The other search operation remained unresolved because neither a completion event nor correlated backend log exists.

No implementation fix was made in this investigation. The next evidence-backed work is to (1) localize the unresolved search operation with a live end-to-end trace, (2) remove whole-history recovery from the interactive open path using a verified recoverable checkpoint/index strategy, (3) avoid recounting the entire catalog on each global-search request or maintain counts incrementally, and (4) reuse bounded per-request instruction/p-code snapshots across decompiler discovery, predecode, and native flow. Any implementation should preserve `events.log` authority, existing entity semantics, and bounded memory.
