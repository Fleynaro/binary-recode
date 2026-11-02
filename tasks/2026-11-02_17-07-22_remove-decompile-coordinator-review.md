# Removing the Decompilation Coordinator Review

## Task Statement

Evaluate the user's proposal to remove the `decompile_all_functions` parent coordinator and start independent per-function tasks instead, with dependency fan-out handled the same way. Assess whether parent links currently block children, and compare coordinator-free scheduling against the current `/runtime` queue for ownership, pause/stop/restart behavior, progress, fan-out, duplicate work, artifact publication, and the project's 200,000-function, 10-million-instruction, 500,000-reference planning scale. Recommend a design that keeps request latency, SQLite growth, and working memory bounded. This is architecture review only; no implementation change was requested.

## Execution Timeline

- 2026-11-02 17:07:22 UTC — Began the review and created this report before inspecting the current coordinator and fan-out paths.
- 2026-11-02 17:07:22–17:08 UTC — Inspected claim gating, coordinator paging, fan-out admission, RPC contract, and task lifecycle code; completed the assessment.

## Implementation Details

No runtime implementation changes were made.

**The parent link does not lock a child while the parent is active.** The claim query in [`runtime/task_queue/sqlite_task_queue.cppm`](../runtime/task_queue/sqlite_task_queue.cppm) only excludes children when the parent is paused or pause-requested, or its task status is `cancelled`, `failed`, or `superseded`. A pending/running parent is compatible with child claims, and `completed` is also allowed. Parent pause gates future child claims; parent stop cascades cancellation to its children. The relationship is lifecycle control, not a single-owner execution lock.

There is still a valid concern: the parent determines the pause/stop scope, and the scalar parent can be overwritten when a stable child row is reused by another request. Removing that control relationship—or separating it from scheduling eligibility—would avoid this coupling.

The current coordinator does useful bounded admission. [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) selects at most 2,000 functions per step, persists its cursor, enqueues that page, waits for its children, then advances. The coordinator yields between steps, so it does not hold a worker slot while the functions in a page decompile. Removing it does not inherently improve native decompilation throughput; it mainly changes progress, pause/stop grouping, and the producer path.

The all-functions RPC contract in [`runtime/rpc/API.md`](../runtime/rpc/API.md) returns a task ID for the persistent coordinator. Removing that task requires a replacement operation/batch ID if callers need progress or a way to pause/stop the requested batch. At the 200,000-function planning scale, the RPC must not synchronously enumerate and enqueue every function. Keep a bounded background producer (for example, page admission or claim-on-demand) even if it is no longer a parent task. A batch ID can group children for reporting/control without gating their eligibility or owning their leases.

For dependency fan-out, keep the reverse-index scan paged at the current limit of 500. The `dependency_fanout` task already has no `parent_task_id`; it scans a cursor page, admits function work, and continues. It completes after admission, not after all dependent decompilations finish. If the fan-out request also loses its coordinator/operation status, there is no durable way to report that scan's progress. If it keeps an independent cursor task, that task is a bounded producer, not a parent that owns and blocks the function tasks.

The queue currently stores data in SQLite rather than hydrating all function tasks into RAM. At scale, one synchronous enqueue of 200,000 child rows would create a large write/working set and violate the RPC's 3-second hard limit; independent execution does not remove that cost. A bounded producer can keep the pending window small. Track completion by batch metadata if needed, without using it as a claim gate.

If the previous one-shot proposal is combined with removing the hierarchy, there is a separate correctness prerequisite. [`runtime/decompilation_index/dependency_index.cppm`](../runtime/decompilation_index/dependency_index.cppm) obtains the newest run by `MAX(run_id)` for a function identity and fences lower run IDs. With separate one-shot task rows for overlapping requests, a later same-input run can make an earlier one appear superseded. If the later request is then stopped, the earlier result may also fail publication. Publication fencing must use semantic input generation or a shared per-function generation lease before independent duplicate task rows can run concurrently.

Recommended direction: keep bounded admission/progress as a non-owning operation or batch record; do not set `parent_task_id` on independent function tasks; keep fan-out cursor work standalone; and decide whether task rows remain deduplicated by function generation or become per-request one-shot records. A unique batch/operation ID may support aggregate status and optional stop without suppressing child claims. If one-shot rows are used, bound the producer and cleanup, and fix publication fencing first. Pausing a batch should stop further admission; already admitted children should continue unless an explicit batch-stop policy cancels them.

## Problems and Resolutions

- **The premise that an active parent blocks its children is broader than current behavior.** Source shows that only pause/pause-request and cancelled/failed/superseded parent states gate claims. Resolution: corrected the model and separated lifecycle coupling from worker scheduling.
- **Removing the coordinator also removes the current async admission/progress mechanism.** Bulk enqueueing all functions in the RPC would violate latency and bounded-work constraints. Resolution: retain a bounded producer or claim-on-demand path and a lightweight operation/batch identity, without parent-based claim gating.
- **Independent duplicate tasks interact with function-level publication fencing.** Resolution: require generation-aware fencing or a shared function lease before enabling uncoordinated duplicate decompilation.

## Validation

Read-only source and API review only. No build, test, RPC, or benchmark was run; the user asked for an architecture assessment, and no code changed.

Commands used included:

- `rg -n "parent_task_id|parent\.paused|pause_requested|decompile_all_functions|dependency_fanout|maximum_decompile_all_page_size|enqueue_mutation_refresh|taskQueue/start" runtime/task_queue/sqlite_task_queue.cppm runtime/project/project_session.cppm runtime/rpc/service/task_queue.cppm runtime/rpc/API.md`
- `rg -n "latest_function_run_locked|parent_task_id|decompile_function.*enqueue|decompile_function" runtime/decompilation_index/dependency_index.cppm runtime/project/project_session.cppm runtime/task_queue/sqlite_task_queue.cppm`
- Read the relevant coordinator, fan-out, claim, and publication sections with `Get-Content ... | Select-Object -Skip ... -First ...`.

No `EXPLAIN QUERY PLAN`, large-project latency, memory, disk, or duplicate-work measurement was collected. These remain required before adopting a producer or cleanup optimization. In particular, validate bounded enqueue and progress costs, concurrency on duplicate function requests, and batch stop/pause latency at representative scale.

## Performance and Process Reflection

- **Total wall-clock duration:** approximately 1 minute, from 2026-11-02 17:07:22 to 17:08 UTC.
- **Investigation/synthesis:** approximately 45 seconds; **report creation and final update:** approximately 15 seconds; estimates based on the session timeline.
- **Shell/tool execution:** approximately 15 seconds across the read-only inspections and report operations, based on command-runner timings; included in the total.
- **Build/test time:** 0; no implementation was changed, so builds and tests were intentionally skipped.
- **Waiting, retries, or setup:** none. No agents or worktrees were used.
- **Efficiency improvement for a similar review:** read the child eligibility SQL first, then distinguish ownership gates from the coordinator's page-producer role. This exposed that removing parent links and removing bounded admission are separate decisions.

## Final Outcome

Removing `decompile_all_functions` as a parent owner is feasible, and children do not need parent-based gating to run concurrently. Removing every bounded coordinator/producer is not feasible if it means enqueuing all functions synchronously; a background page producer or claim-on-demand scheduler is still needed. Keep a batch ID for progress and optional control without using it as a claim gate. Apply the same separation to dependency fan-out. If one-shot duplicate tasks are also enabled, fix function-level publication fencing before rollout. No runtime code was changed.
