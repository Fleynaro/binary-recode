# One-Shot Task Model Review

## Task Statement

Evaluate the user's alternative task-queue design for `/runtime`: make task submissions one-shot instead of reusing a stable task row through deduplication; allow each parent operation to create its own child tasks, including duplicates where function sets overlap; delete a completed parent and its children by default to limit retained queue data; let an environment variable disable deletion; and preserve pause, stop, restart, and related lifecycle controls. Compare this proposal with the current SQLite-backed queue and the prior shared-generation proposal. Recommend whether it is a sound simplification and identify correctness, lifecycle, storage, and performance trade-offs. This is an architecture discussion; no queue implementation change was requested.

## Execution Timeline

- 2026-11-02 16:28:34 UTC — Began the review and created this report before inspecting the current implementation.
- 2026-11-02 16:28–16:31 UTC — Read task identity, parent/run lifecycle, project-wide page scheduling, mutation fan-out admission, task retention, and function artifact publication fencing.
- 2026-11-02 16:31 UTC — Completed the recommendation; no runtime files were changed.

## Implementation Details

No runtime implementation changes were made. The one-shot design has a real advantage: if each child belongs to exactly one parent operation, a scalar parent relationship is sufficient, and a generic many-to-many parent graph is unnecessary. It can also make operation identity simpler: each submission gets its own task ID, while runs remain useful for retries and restart attempts.

A safe implementation would need to define parent ownership per **parent run**, not just per reusable parent task. The current permanent `decompile_all_functions` task can have multiple runs, while its children currently carry only `parent_task_id`. A `parent_run_id` (one-to-many, not many-to-many) or a unique parent task per operation would prevent children from one coordinator run being mixed with another.

Key repository evidence:

- [`runtime/task_queue/sqlite_task_queue.cppm`](../runtime/task_queue/sqlite_task_queue.cppm) stores queue rows and run history in SQLite. It has a stable-identity unique index, parent-task index, task status counters, and run-history pruning; no task-tree deletion API currently exists. `runtime_tasks.parent_task_id` has a foreign key without `ON DELETE CASCADE`, and task-run rows reference their task rows.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) pages `decompile_all_functions` through at most 2,000 functions at a time and waits on each page. Dependency fan-out pages are at most 500 functions. Mutation refresh currently creates direct function and fan-out tasks without a durable parent operation, and fan-out completes after admitting work rather than after all function decompilations finish.
- [`runtime/decompilation_index/dependency_index.cppm`](../runtime/decompilation_index/dependency_index.cppm) fences artifact publication using the maximum `run_id` for a function identity across task rows. That works with the current stable function task identity, but independent one-shot child rows for the same function would produce separate run IDs. A later queued duplicate can therefore make an earlier same-input computation appear superseded; if the later task is then stopped, the earlier output can still be denied publication. Publication fencing must become based on current semantic generation (or a shared per-function generation lease), rather than run-ID ordering across independent request rows.

The user's storage rationale needs one correction: queue rows are persisted in SQLite, and current project-wide work is admitted in bounded pages rather than bulk-loaded as 200,000 task objects in application RAM. Deleting rows primarily limits live database/index/WAL usage and retained history. SQLite can reuse freed pages, but ordinary row deletion does not necessarily shrink the database file or return all cached memory immediately. Avoid a project-wide `VACUUM` as a cleanup mechanism.

Recommended shape if choosing this direction:

- Give each caller-visible operation a unique request/task identity; keep `decompile_all_functions` as a deliberate reusable coordinator only if desired.
- Keep child ownership exclusive to one operation run. A `parent_run_id` is appropriate when the parent has restartable runs.
- Preserve bounded admission. For the all-functions coordinator, delete successful child task/run rows after each completed bounded page, after updating durable parent progress. This keeps retained child rows near the active page size per parent instead of accumulating 200,000 rows until the whole scan ends.
- Persist a compact parent outcome/receipt if the UI needs completed history. Deleting the parent row means its completed task ID can no longer be restarted or shown in task history; a later rerun must create a new operation ID. Keep a permanent all-functions coordinator as an explicit exception, or retain only a compact receipt.
- Make mutation refreshes and selected-function batches actual parent operations. Flatten discovered function tasks under the operation run or make fan-out coordinators wait for their descendants before marking the parent complete. The present fan-out completion point is too early for safe subtree cleanup.
- Delete runs before task rows and children before parents, respecting foreign keys and status/FTS/revision triggers. Use idempotent bounded cleanup batches outside latency-sensitive RPC work. Save counts and errors before deleting child details.
- Define whether failed/stopped trees are retained for restart/debugging or pruned with a summary. A task that was deleted cannot support the existing `restart` operation under the same ID.
- Add an environment setting such as `RECODE_TASK_QUEUE_RETENTION=delete|retain`, default `delete`, and document it. Keep this setting separate from work correctness; it controls history retention only.
- Decide explicitly whether duplicate native work is acceptable. Two overlapping broad operations can admit up to roughly 400,000 child request rows for a 200,000-function project and repeat expensive native decompilation across much of the binary. This is O(number of operations × overlap), not necessarily a small overhead. If accepted, measure it and make publication generation-safe. A useful compromise is one-shot operation/child request rows with a minimal shared lease or generation key around the expensive function computation.

## Problems and Resolutions

- **One-shot rows interact with publication fencing.** Current publication logic compares a run ID with the newest run ID for that function across all task rows. Separate request rows invalidate older runs even when they require the same output generation. Resolution: call this a prerequisite for any no-dedup implementation and recommend generation-based fencing or shared work leases.
- **The current hierarchy is not universal.** Mutation refresh creates direct children/fan-out rows without a caller-visible parent operation, and fan-out only guarantees admission, not descendant completion. Resolution: recommend introducing an operation root for every batch and define its completion boundary before enabling tree deletion.
- **Deleting completed tasks conflicts with history/restart.** The current queue retains terminal task rows and exposes them through task listing; deleting them removes their restart/history identity. Resolution: distinguish active task lifecycle from a compact post-completion receipt, or accept that a rerun creates a new task ID.
- **The workspace contained extensive unrelated staged and modified files.** Resolution: left them untouched; only this report was created/updated.

## Validation

Read-only source review only. No build or tests were run because the user asked for architecture advice rather than an implementation or measured optimization.

Commands included:

- `rg -n "latest_function_run_locked|parent_task_id|decompile_function.*enqueue|decompile_function" runtime/decompilation_index/dependency_index.cppm runtime/project/project_session.cppm runtime/task_queue/sqlite_task_queue.cppm`
- `Get-Content 'runtime\decompilation_index\dependency_index.cppm' | Select-Object -Skip 2505 -First 45`
- `Get-Content 'runtime\task_queue\sqlite_task_queue.cppm' | Select-Object -Skip 1980 -First 35`
- `Get-Content 'runtime\project\project_session.cppm' | Select-Object -Skip 4020 -First 115`
- `Get-Content 'runtime\project\project_session.cppm' | Select-Object -Skip 5820 -First 110`
- `rg -n "DELETE FROM runtime_tasks|DELETE FROM runtime_task_runs|erase_task|delete_task|trim.*run|runs.*keep|task history" runtime/task_queue/sqlite_task_queue.cppm runtime/rpc/service/task_queue.cppm runtime/tests/task_queue_runtime_tests.cppm`

No query plan, benchmark, RAM profile, WAL/database growth, or cleanup timing was measured. Before implementing, validate peak queued rows, duplicate decompilation time, cleanup throughput/WAL growth, and concurrent publication/cancellation at the 200,000-function planning baseline. Preserve the 3-second hard RPC limit and do not delete a large subtree synchronously from a user-facing request.

## Performance and Process Reflection

- **Total wall-clock duration:** approximately 2 minutes 30 seconds, from 2026-11-02 16:28:34 to 16:31 UTC.
- **Investigation and synthesis:** approximately 1 minute 50 seconds; **report creation and final update:** approximately 35 seconds. These are estimates from the session timeline.
- **Shell/tool execution:** approximately 2 seconds across the read-only commands, based on command-runner timings; included in the wall-clock duration.
- **Build/test time:** 0; no tests were run because no implementation changed.
- **Waiting/retries/setup:** none. No agents or worktrees were used. No unrelated source edits were made.
- **Efficiency improvement for a similar review:** inspect code at the interaction boundary first—in this case publication fencing—then verify scheduling and cleanup contracts. This surfaced the main correctness risk quickly.

## Final Outcome

The one-shot parent-owned task tree is a reasonable simplification if the project intentionally accepts duplicate computation. It avoids the general many-to-many subscription graph and gives each operation clear exclusive children. However, one-shot request identity should not automatically mean uncoordinated duplicate native work: the current global per-function run-ID fence makes that unsafe for publication. Use bounded per-page cleanup, add parent-run ownership and parent operations for mutation/selected batches, and preserve a compact result receipt if task history matters. A small shared per-function generation lease is the safer compromise if duplicate work across overlapping operations is not reliably small. No runtime implementation was changed.
