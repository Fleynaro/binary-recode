# Batched Durable Task Claims with Work-Unit Budgets

## Decision

The feature fits the existing durable SQLite queue, but it is not a safe one-line change from `claim_next()` to `LIMIT 10`. The queue currently equates one running task row with one occupied worker slot. A source-file batch will have up to ten running rows on one dispatcher thread, so the capacity check and the `activeWorkers` status field must distinguish task rows from active worker claims.

Implement a bounded, homogeneous claim batch in the existing dispatcher and queue store. Keep handlers on the existing shared runtime worker pool and execute each claimed item sequentially on its dispatcher slot. Use normalized **work units (WU)** as the scheduling cost, and a per-worker **work-unit budget** as the batch limit. Current cost is 1 WU for every task, so budgets of 1 and 10 mean at most one decompilation task and ten source-file regeneration tasks per claim.

The main immediate throughput gain is for `regenerate_source_file`: up to ten candidate-selection/claim transactions become one bounded claim transaction. `decompile_function` stays at one WU as requested and therefore gets no batching speedup today. Do not claim a 10x end-to-end speedup: rendering, filesystem writes, SQLite row triggers, and per-task outcomes remain per task. Measure queue-control time and total drain throughput before/after.

## Current Flow and Relevant Code

- [`runtime/task_queue/sqlite_task_queue.cppm`](../runtime/task_queue/sqlite_task_queue.cppm) implements `claim_next()`. It takes an empty-queue fast path, then in one transaction promotes due retries, checks lane capacity, selects the next eligible row by `priority, task_id`, claims it, updates its run row, and reads the task record. The current dispatch index is `runtime_tasks_dispatch(queue_name,status,priority,task_id)`. Completion and failure independently read ownership and update the task and run rows.
- [`runtime/task_queue/dispatcher.cppm`](../runtime/task_queue/dispatcher.cppm) owns one dispatcher thread per configured lane slot. Each loop calls `claim_next()`, invokes one handler, and records that item’s result before claiming again.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) configures up to 14 decompilation dispatcher slots. Its handler submits one task to the shared runtime worker pool and waits for that task before returning. A batch can reuse this callback one item at a time without creating more native concurrency or queuing ten extra closures in RAM.
- `decompile_function` publishes its artifact and records the task/run outcome atomically through the dependency index; the handler returns `queue_state_recorded=true`. Its budget remains 1, so it continues through the one-item path.
- `regenerate_source_file` calls the source publisher, writes the generated file and dependency snapshot, then returns to the dispatcher for generic queue completion. Its queue state is not committed atomically with the file write, so delayed/batched acknowledgement has a different crash-replay tradeoff.
- [`runtime/rpc/service/task_queue.cppm`](../runtime/rpc/service/task_queue.cppm) currently reports `activeWorkers` as the number of running task rows. [`runtime/task_queue/sqlite_task_queue.cppm`](../runtime/task_queue/sqlite_task_queue.cppm) also enforces `concurrency_limit` by counting running task rows. Both assumptions break when one worker owns several rows.
- `queue_batches` already represents pre-append mutation dispatch gates. Do not reuse that name or table for worker claim batches.

## Work-Unit Policy

Use **work unit (WU)** for estimated task cost and **work-unit budget** for the amount one worker may reserve in a claim. Keep cost separate from priority:

| Task kind | Current task cost | Per-worker budget | Current maximum items |
| --- | ---: | ---: | ---: |
| `decompile_function` | 1 WU | 1 WU | 1 |
| `regenerate_source_file` | 1 WU | 10 WU | 10 |
| `source_refresh` and other kinds | 1 WU | 1 WU | 1 |

Add a small `TaskWorkPolicy` owned by the project-session/dispatcher composition layer. Hardcode the two budgets there for now, so moving them into configuration later is local. The queue store should receive the policy instead of embedding decompiler-specific tuning.

Persist `estimated_work_units` on each `runtime_task_runs` row, with a default of 1 and validation that the value is positive and bounded. The estimate belongs to a run because a newer task generation can have a different cost while an older run is still leased. It is scheduling metadata: do not include it in stable task identity or the artifact input fingerprint. All existing and newly created runs initially use 1.

Select an ordered prefix and accumulate cost until the next task would exceed the budget. Do not skip a larger earlier task to fill the batch with later small tasks; that changes queue ordering and can starve work. If the first task alone exceeds the budget, admit it alone so a future heavy task can never become permanently unclaimable. With the current minimum cost of 1, the candidate read is bounded by `budget + 1` rows.

Interpret “random/whatever is convenient” as “do not rank by a new severity estimate yet.” Preserve the current indexed priority-then-task-ID order; do not use `ORDER BY RANDOM()`, which throws away stable priority behavior and can require a sort/scan. Form a batch only from the same queue and `task_kind`. To avoid skipping a higher-priority item of another kind, start with the globally next eligible task and take the contiguous same-kind prefix from the current queue order. A mixed-kind boundary may produce a smaller batch; that is a fair, bounded tradeoff.

## Recommended Queue and Worker Design

### 1. Add a typed batch-claim API

Add `claim_batch(queue, lease_owner, worker_slot, policy)` returning a bounded `TaskClaimBatch` with a claim ID, one task kind, total WU, and ordered `TaskRecord` items. Keep `claim_next()` as a compatibility wrapper using a budget of 1 so existing callers and focused queue tests do not need an immediate API-wide rewrite.

The dispatcher asks for a claim using the policies. A budget of 1 continues to return one task with the existing single-task lease path. A policy with a budget above 1 uses the batch record described below. Unknown kinds default to one item and are never accidentally batched.

### 2. Make selection and reservation one bounded SQLite operation

Inside one short transaction:

1. Recheck that the queue is enabled and has an available worker slot. Keep the existing read-only no-work fast path so idle polling does not take the SQLite writer lock.
2. Promote due retries once for this claim, not once per item.
3. Select at most `budget + 1` eligible rows in the existing priority/FIFO order, preserving pause, retry, parent, and dispatch-gate rules. Read each selected run’s WU estimate by its run primary key.
4. Choose the same-kind ordered prefix whose cumulative cost fits the budget, applying the single-over-budget-task rule.
5. For a multi-item policy, create one active `runtime_task_claim_batches` row and assign its `claim_batch_id` to every chosen task in one set-based update. Return all selected records using `UPDATE … RETURNING` if the SQLite connection abstraction supports it; otherwise use one bounded follow-up `SELECT` by the chosen IDs. Do not call `read_task_locked()` once per item.
6. Commit before running any handler. No filesystem, decompiler, source renderer, or shared worker-pool call belongs inside the SQLite transaction.

Keep a single-item fallback for rare rows with missing legacy run metadata rather than making the common bulk path issue per-row migration queries. The queue schema is currently at version 7; add the work estimate, claim-group metadata, and indexes through the existing versioned migration path. Default old runs to 1 without a project-wide backfill scan.

### 3. Count worker slots as claims, not rows

Create one durable `runtime_task_claim_batches` row per active multi-item worker claim, with queue name, session owner, worker slot, kind, claim time, and lease expiry. Add nullable `claim_batch_id` to task rows and a partial index for active batch members. Delete the group row after its last member is settled or released. Do not retain a second unbounded batch-history table.

Capacity must be calculated as:

- one slot for each active claim-batch row; plus
- one slot for each running task with no `claim_batch_id` (the existing single-task path).

Use this same calculation in both `claim_batch()` and `claim_next()`. Otherwise ten claimed file tasks would make a one-worker batch consume ten of the 14 slots and block function work, or a single-task claim could overfill the lane. It must remain correct across two backend sessions sharing the sidecar; process-local worker counts are not sufficient.

Keep `counts.running` as the number of running task records. Change `activeWorkers` to the number of occupied slots using the batch table plus unbatched running rows. Add a bounded task stage such as `assigned_to_batch` for rows that are leased but not yet started, so the queue UI does not imply ten tasks are executing simultaneously. Update task-queue API documentation and consumers accordingly.

### 4. Execute each batch serially on its existing worker slot

Loop through the returned records in order and invoke the existing one-task handler for each. Restore the task’s own operation/trace context and create one task span per item; add one parent batch span with item count, WU total, kind, and claim/settlement timings. Keep each task’s result key, error, active run ID, and retry decision independent.

Do not submit all ten handlers concurrently. The existing dispatcher already waits for one shared-pool task at a time; preserving this means the batch reduces queue-control overhead without increasing native parallelism, memory retention, or pressure on the shared worker pool.

Track whether an item actually started. A batch reservation should not increment every item’s retry attempt count or `started_at_ms` before its handler begins. Use a small `start_claimed_task()` transition immediately before execution to validate ownership, pause/cancel state, and `current_run_id == active_run_id`, then increment that item’s attempt and start its run. If an input update made a reserved run stale, mark only that run superseded and return the task row to pending for its successor without executing old work. This prevents a worker shutdown or repeated crash before item 10 from burning retry attempts for items it never ran.

On orderly dispatcher stop or batch cancellation, finish/settle the active item according to current stop-token semantics, return unstarted members to pending in one bounded update, and release the claim group. Never leave reserved rows leased until a project reopen.

### 5. Keep task outcomes fenced and durable

Initially preserve per-item `complete()`/`fail()` semantics after each handler result. They enforce lease ownership, active/current run fencing, pause requests, retry limits, per-task backoff, and supersession. Function artifacts already complete their task atomically and remain single-item. A failed source-file regeneration must not prevent later independent members in the same batch from running.

A set-based `settle_batch()` could reduce terminal-status SQL calls further, but it must apply each item’s distinct run ID, error, result key, retry time, and pause/supersession outcome. Do not simply defer all file-task completion until the final item without addressing replay: source files and dependency snapshots are published before generic queue completion, and replaying a completed file publication can advance its source generation again. First establish a durable per-run publication receipt or otherwise prove replay has no unwanted generation churn; then benchmark whether grouped terminalization is worth that extra coupling. If it is not, immediate per-item settlement is the safer design and claim batching still removes the repeated candidate/claim transaction overhead.

Extend lease recovery for claim groups. The heartbeat should renew one batch row rather than rewriting ten task rows every second. On stale-session/expired-batch recovery, requeue unstarted members without incrementing attempts, requeue started unfinished members under existing at-least-once semantics, preserve completed members, update run states consistently, clear membership, and release exactly one worker slot. The existing generic single-task lease recovery path must continue to handle rows with no claim group.

## Implementation Steps

1. **Measure the baseline.** Instrument `claim_next`, claim transaction time, per-task completion/failure time, handler time, and source-file drain throughput. Use a synthetic queue large enough to represent 200,000 task rows without running expensive decompilation.
2. **Introduce WU metadata and policy.** Add the per-run cost default and validation, policy values 1/10/1, and unit-selection helper tests. Do not add configuration files or RPC request parameters yet.
3. **Add durable claim groups and recovery.** Add schema migration, group membership, batch heartbeat/recovery, and the corrected active-slot calculation. Keep history row counts separate from active worker counts.
4. **Implement bounded `claim_batch()`.** Use the existing indexed global ordering, select a bounded same-kind prefix, atomically assign it, and load records set-wise. Keep `claim_next()` as a one-item wrapper.
5. **Integrate the dispatcher.** Process each member sequentially through the existing handler; add item-start checks, independent spans/results, per-item completion/failure, and release of unstarted work on stop.
6. **Update queue status and docs.** Preserve `counts.running` as task count; report actual active worker slots separately and show batch-assigned items accurately.
7. **Optimize terminal writes only with evidence.** If per-task completion is still a substantial cost, design a durable regeneration receipt and add set-based settlement after testing replay/crash behavior.
8. **Benchmark and inspect plans.** Compare one-task claims with 10-file batches, inspect `EXPLAIN QUERY PLAN`, and verify no full scan, `ORDER BY RANDOM()`, or per-item readback query was introduced.

## Critical Cases and Required Tests

- One `decompile_function` claim contains exactly one task; ten eligible source-file tasks produce one batch with total 10 WU; mixed kinds never enter one batch; unknown/coordinator kinds remain single-item.
- Weighted boundaries: exact budget, next item would exceed budget, first item above budget, invalid zero/overflow weights, and stable FIFO behavior.
- Existing priority semantics: interactive/high-priority work remains ahead of lower-priority work at the next claim. Measure and document the bounded head-of-line delay of at most the current source-file batch (up to ten items); do not claim preemption.
- Multiple dispatcher threads and multiple processes cannot reserve more active worker slots than `concurrency_limit`; one 10-item file batch consumes one slot, not ten. A normal function claim can still use another available slot.
- Gate-closed, paused, due-retry, parent-gated, and disabled-queue rows are excluded exactly as today. Retry promotion occurs once per claim transaction.
- Changing a task’s input while it is reserved produces a successor; the old run must be skipped/superseded and must never publish over the newer generation.
- Stop, pause, resume, restart, handler exception, one-item failure among successes, and worker shutdown between items preserve each task’s independent outcome and do not strand the batch slot.
- Crash/reopen after reservation but before starting an item does not consume that item’s retry budget. Crash after output publication but before queue completion replays safely; if grouped completion is added, verify the durable publication receipt prevents duplicate source-generation churn.
- Queue history still exposes one row per task with its own run, attempts, output/error, and stable identity. `counts.running` may exceed `concurrencyLimit`; `activeWorkers` must not.
- Regression tests belong mainly in [`runtime/tests/task_queue_runtime_tests.cppm`](../runtime/tests/task_queue_runtime_tests.cppm), with project composition/handler tests in [`runtime/project/tests/project_tests.cppm`](../runtime/project/tests/project_tests.cppm) and RPC status/history coverage in [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm).

## Performance and Resource Budget

At the current maximum of 14 dispatcher slots, a 10-WU source policy can hold at most 140 source task records in active batches. A generated-source task carries a bounded identity/path payload; cap each selected candidate read at budget plus one and retain no project-wide task list. This is a small bounded working set and does not load function instructions or references.

Persisting one integer WU estimate per task run adds a small amount of SQLite storage. Keep that column out of indexes. Active batch rows are bounded by the queue concurrency limit; a partial `claim_batch_id` index contains only currently reserved/running batch members (at most 140 under the current 14-slot cap) and is cleared as tasks settle. Do not retain completed claim groups. Measure actual sidecar growth at 200,000 task/run rows rather than relying on byte estimates.

With all costs equal to one, the source-file claim path should perform one bounded claim transaction for up to ten files instead of ten separate candidate/claim transactions. A 10x reduction in claim transactions per full batch is the theoretical control-path ceiling, not a promised total speedup. The decompilation path remains one task per claim. If queue overhead is a small share of source rendering time, batching may produce a modest total improvement; the baseline and after-run measurements decide whether to pursue terminal-status batching.

## Risks, Scope, and Conclusion

**Critical complexity:** the lane’s configured concurrency and UI currently count task rows, not worker claims. This must be corrected together with batch claim; otherwise batching can reduce concurrency and lie about active workers.

**Important correctness complexity:** one task row can have an active run and a newer successor; attempts, pause requests, retries, lease recovery, and output publication are per task/run. A worker batch is only an assignment container, never a shared task generation. Keep every task independently fenced.

**Priority tradeoff:** a worker cannot preempt an already assigned homogeneous batch, so a newly queued interactive task can wait behind up to nine source-file handlers on each busy slot. Existing global priority/FIFO is preserved for choosing the next batch, and batch size is hard-bounded at ten. If that delay is unacceptable, reduce the source budget or stop a batch at a priority boundary.

**Fit:** no queue rewrite or new worker pool is needed. The feature fits `SqliteTaskQueue` plus `DurableTaskDispatcher` and a small project-session policy table. It is a moderate queue-state change because durable worker-slot accounting and recovery are necessary. The safest first release bulk-claims source tasks and keeps per-item terminal fencing; grouped completion is a measured follow-up after safe publication replay is demonstrated. This meets the user’s immediate 1/10 WU policy without introducing unbounded work or speculative priority scoring.
