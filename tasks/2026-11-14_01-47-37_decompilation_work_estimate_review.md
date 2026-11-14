# Review Decompilation Work Estimates

## Task Statement

Evaluate how to estimate decompilation task work for weighted worker batching. Compare using the generated character count from a function's most recent decompilation, a batched SQLite lookup, storing prior work estimates on tasks, and instruction-count proxies. Recommend the fastest practical approach with negligible overhead. This is a design investigation; do not implement changes.

## Execution Timeline

- 2026-11-14 01:47:37 UTC: Report created before repository inspection.
- 2026-11-14 01:48 UTC: Confirmed `decompile_function` currently has a work-unit budget of 1, so each claimed batch is effectively one function; source-file regeneration has a 50-unit budget.
- 2026-11-14 01:52 UTC: Inspected function artifact persistence, generated source presentation, task enqueue paths, and indexed function/instruction range tables. Identified a low-cost exact prior-output estimate and a bounded indexed fallback for first-time functions.

## Implementation Details

Investigation and design recommendation only. `FunctionArtifactEnvelope.artifact_json` may hold generated source under `rpcArtifact.source`, while `function_artifacts` is keyed by function identity. Artifact fields at or above 4 KiB are stored compressed as Zstandard/Base64, making per-enqueue JSON extraction/decompression an avoidable cost. The queue persists `estimated_work_units` per task run at enqueue time. Current decompilation queue budget is 1; regenerated source-file tasks use 50.

Recommended design: capture `source.size()` when a decompilation source presentation is produced and persist the scalar source byte count beside the function artifact in the same publication transaction. Fetch these counts for one bounded function page with a batch SQLite lookup keyed by `function_identity`, then use them as new task runs' persisted estimates. This is constant work to read the size at production time and O(page size) indexed retrieval, without parsing or decompressing artifacts. For functions without prior artifacts, use a bounded set-oriented indexed query to count instructions in their current body ranges, or a body-size proxy if exact count plumbing is too invasive. Keep the task-count cap at 50 and raise the decompile work-unit budget from 1 to 50 so the estimate can shape batch membership. Choose the character-byte quantum after measuring source-size and task-duration distributions; size is a useful proxy, not a guarantee of linear decompiler CPU cost.

Do not store only a copied estimate on task history as the authoritative source: the durable artifact is the source of the last observed result size, while each new task run snapshots its estimate. A scalar in the artifact row avoids rescanning/decompressing historical source and updates atomically when a new artifact commits. New functions fall back to instruction count until they have an output-size observation.

## Problems and Resolutions

The artifact JSON is compressed per field at 4 KiB and above, so SQL `json_extract()` on the stored column cannot reliably get source length. A separate scalar column is the direct fix and costs one integer per artifact. Current `DecompilationFunction` queue-page entries carry identity and input fingerprint, not instruction count, so the fallback needs a batched projection query or small DTO/API extension. Avoid an instruction query per function.

## Validation

- Inspected `runtime/task_queue/sqlite_task_queue.cppm`: `task_work_unit_budget("decompile_function")` returns 1; estimate is persisted on `runtime_task_runs` when a run is created.
- Inspected `runtime/decompilation_index/dependency_index.cppm`: the artifact row is keyed by `function_identity`; fields are independently compressed at 4 KiB and above; publication commits the artifact and task completion together.
- Inspected `runtime/rpc/backend_source_rpc_publication.cppm`: saved source presentation is read from `rpcArtifact.source`.
- Inspected `runtime/storage/sqlite_projection_store.cppm`: current function body ranges and direct instructions have indexed tables (`function_current_by_range`, `instruction_current_by_address`), suitable for a bounded range-count query over requested function identities.
- No code changed; no builds or tests run, as this was a design-only investigation.

## Performance and Process Reflection

Investigation took approximately 5 minutes (01:47:37–01:52 UTC). Repository searches and bounded source reads completed in under a second each. No build/test was warranted because the user asked for a design recommendation, not implementation. Initial broad `rg` searches emitted truncated results; follow-up searches narrowed to the artifact schema, queue budget, enqueue code, and projection indexes. No retries, setup delays, worktree changes, or parallel-agent work occurred. For implementation, add focused telemetry for source bytes and compare it with task durations before selecting a work-unit quantum.

## Final Outcome

Best approach: store previous generated source byte count as a scalar alongside each durable function artifact, record it at output production with `source.size()`, and batch-read it for each bounded enqueue page. At enqueue, persist that value into the new task run's `estimated_work_units`. For functions with no prior artifact, fall back to one batched, indexed instruction count over their current body ranges. Then set decompilation batch budget to 50 while keeping the hard 50-task cap. Calibrate bytes-per-unit with observed task duration data; do not decompress/parse every artifact during scheduling and do not issue one instruction-count query per function. No implementation was performed, per the design-only request.
