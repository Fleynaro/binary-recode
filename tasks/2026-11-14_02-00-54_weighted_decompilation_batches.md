# Weighted Decompilation Batches

## Task Statement

Implement weighted batching for function decompilation. Estimate work from the line count of that function's latest completed decompilation. If a function has never been decompiled (no prior output estimate), assign the fallback weight so a worker can take 30 such functions. Raise the decompilation work-unit claim budget from 1 to 30, keeping the batching fast and simple. Preserve a hard task-count cap and report the implementation and validation.

## Execution Timeline

- 2026-11-14 02:00:54 UTC: Created the report before repository inspection.
- 2026-11-14 02:02 UTC: Confirmed task claims already cap both work units and task count at 50, and the first task is permitted to exceed the budget to avoid starvation. Identified that native `decompilation.c_source` is available while building the durable artifact.
- 2026-11-14 02:05 UTC: Added source-line counting and persistent per-function estimates, batch lookup at all three decompilation enqueue paths, and a 30-unit decompilation claim budget. Updated queue/dependency-index docs and the existing budget assertion.
- 2026-11-14 02:06–02:07 UTC: `build.bat project` compiled the task queue, dependency index, decompilation snapshot, and project session; build succeeded.
- 2026-11-14 02:11 UTC: `git diff --check` passed and final diff/status review completed.

## Implementation Details

Added a `function_artifact_work_metrics` table keyed by `(project_id,function_identity)`. Native source line count is measured once from `decompilation.c_source` during snapshot serialization and stored atomically with the artifact publication. A single bounded batch query loads metrics for each enqueued function page. New function task runs snapshot that line count as `estimated_work_units`; absent/zero history maps to weight 1. `decompile_function` now gets a work-unit budget of 30, while the queue's existing hard claim cap remains 50 tasks and 50 units. Updated [task queue docs](../runtime/task_queue/README.md), [decompilation-index docs](../runtime/decompilation_index/README.md), and the existing task-budget assertion.

Existing artifacts created before the metric exists do not have a line-count record and therefore use the unknown one-unit fallback until that function is decompiled again. The implementation does not scan/decompress the project-wide artifact table to backfill old rows at open.

## Problems and Resolutions

No implementation blocker. The source line count is available in the native decompilation result itself, so no artifact JSON parse or decompression is needed. Artifact metric writes occur only after the artifact generation fence accepts the new artifact, preventing a stale decompilation from overwriting a newer estimate. Older persisted artifacts lack this newly introduced scalar and use the requested unknown-work fallback until republished.

## Validation

- `git diff --check` — passed.
- ` .\build.bat project` (actual command had no leading space) — succeeded in approximately 45.2 seconds (`RelWithDebInfo`). It compiled the modified runtime task queue, dependency index, decompilation snapshot, and project-session composition.
- Updated the existing expectation for `task_work_unit_budget("decompile_function")` from 1 to 30; tests were not run.
- No frontend files changed, so no extension profile launch was needed.

## Performance and Process Reflection

The task began at 02:00:54 UTC and finished at approximately 02:11 UTC (about 10 minutes wall clock). Investigation and edits took about 5 minutes; the focused project build took 45.2 seconds and required one continuation after the command runner's 30-second output window. `git diff --check` ran once and passed. No test suite was run because the user did not request test execution; the existing task-budget assertion was updated but remains unexecuted. No retries, setup delays, worktree changes, parallel-agent conflicts, or duplicated work occurred. The narrow `project` build was chosen because all modified runtime modules are in its dependency graph; no full executable build was run. The additive metrics table makes old rows unknown without a startup scan, keeping project open bounded and preserving the requested fast estimate path.

## Final Outcome

Implemented 30-unit weighted decompilation batching. Each completed native source artifact records its newline-derived source line count; a bounded page-level SQLite lookup assigns that count to new task runs. Functions with no stored estimate weigh one unit, so a batch can take up to 30 unknown functions. Known tasks are grouped by summed line-count weight, with the existing hard cap of 50 task records; one oversized function may run alone. Build succeeded and `git diff --check` passed. Test execution was intentionally skipped. Historical artifacts have no metric until they are republished, so they temporarily take the one-unit fallback; no project-wide read/decompression was added.
