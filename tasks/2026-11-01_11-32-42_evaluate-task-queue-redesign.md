# Task Queue Redesign Proposal Evaluation

## Task Statement

Evaluate the proposed runtime task-queue redesign in `C:\Users\Fleynaro\Downloads\runtime-task-queue-architecture-and-redesign.md` against the user's goal for `/runtime`. Today, a project-wide `decompile_all_functions` task creates `decompile_function` children, and the durable task rows can be reused across runs. The user wants the same function work to remain one shared logical item when requested by different operations, such as a project-wide pass and a targeted refresh after a source edit. Matching requests must share computation, while each requesting operation must retain correct progress and lifecycle behavior. Evaluate the proposal's many-to-many run dependencies, generation identity, cancellation model, migration, and scalability against the current implementation; give a clear recommendation. This is an investigation-only review, not an implementation request.

## Execution Timeline

- 2026-11-01 11:32:42 UTC — Began the review, read the proposal and task instructions, and created this report before continuing.
- 2026-11-01 11:32–11:35:09 UTC — Compared the proposal with task queue storage/enqueue/claim/control code, project-session decompilation and mutation callers, focused queue tests, and queue documentation.
- 2026-11-01 11:35:09 UTC — Completed the assessment and recorded the recommendation. No runtime files were changed.

## Implementation Details

No runtime implementation changes were made. The assessment was based on:

- The supplied proposal, `C:\Users\Fleynaro\Downloads\runtime-task-queue-architecture-and-redesign.md`.
- [`runtime/task_queue/sqlite_task_queue.cppm`](../runtime/task_queue/sqlite_task_queue.cppm), which defines stable task identity, run creation/coalescing, `parent_task_id`, leases, parent gating/cancellation, and run-history retention.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm), which admits project-wide function pages, dependency fan-out pages, and mutation refresh work.
- [`runtime/tests/task_queue_runtime_tests.cppm`](../runtime/tests/task_queue_runtime_tests.cppm), whose focused cases cover unchanged requests during a running task, changed-input successor runs, and terminal-parent detachment.
- [`runtime/task_queue/README.md`](../runtime/task_queue/README.md), which documents queue contracts and has one mismatch with current implementation behavior noted below.

**Assessment:** The proposal has the right core architecture. Keep a reusable work identity for a function and model each parent as demand on a specific semantic output generation. A single `parent_task_id` cannot represent this fan-in, and moving that scalar to a child run would still allow only one parent per run. A many-to-many dependency relation is warranted because the system also needs per-operation progress, stop/pause isolation, and durable outcomes.

The proposal is not yet a complete implementation specification. Resolve these points before coding:

1. **Make generation identity enforceable in storage.** The example edge table points at `child_run_id` and stores `required_generation_key`, but does not define a unique durable generation record or constraint that guarantees two concurrent enqueues for the same work item and generation resolve to the same run. Add a canonical `generation_key` and transactional uniqueness, such as a work-generation row unique on `(work_item_id, generation_key)`. Specify how completed generations are reused and how force tokens intentionally create distinct generations.
2. **Separate operation identity from reusable work identity.** `runtime_task_runs` belongs to a stable `runtime_tasks` row, and the stable identity index coalesces identical requests. The target says each mutation/selection batch gets its own operation run, but does not yet say how two distinct caller-visible requests remain distinct when they have identical parameters. Define an operation/request ID and idempotency behavior, then connect operations to shared generations. Otherwise the new edge graph may still collapse two user operations into one lifecycle record.
3. **Choose latest-state or pinned-snapshot semantics before schema/API work.** Current task storage has one `current_run_id` and one `active_run_id` per stable task, so different generations are serialized and a newer generation supersedes the old one. That fits latest-state work, but pinned snapshots may need multiple generations/artifacts to coexist and survive run-history pruning. This choice affects generation retention, edge retargeting, and whether an older operation may complete as superseded/rebased.
4. **Define progress and terminal rules.** Specify when a parent completes (children admitted, native artifacts completed, or generated source published), how repeated requirements for one child are counted, and how failure/supersession propagates. Use durable membership or counters so progress never depends on the latest status of a stable task row. Keep page admission and cursor advancement atomic.
5. **Preserve bounded RPC and cancellation behavior.** The proposal correctly calls for detaching one subscriber without stopping work needed by another, and for retaining a lease while an uninterruptible native call exits. Parent stop must not synchronously update an unbounded graph: orphan cleanup should be batched or otherwise proven below the 3-second RPC limit. Distinguish “stop my workflow” from an explicit global cancellation of shared work.
6. **Treat the listed scale checks as rollout gates, not evidence.** One all-functions run can create about 200,000 edges, with more rows for concurrent/recent operations and indexes. The existing child-page count filters by function identity while its current index begins `(parent_task_id,status,task_id)`; the proposal correctly flags that a query-plan check is needed. Measure admission, child progress, subscriber lookup, retention, and stop at representative scale before claiming the model is bounded.

The proposal is also right to reject literal exactly-once native execution as a crash-safe promise. The practical guarantee is one active lease per semantic generation, joining duplicate requests, retry after uncertain failure, and generation-fenced/idempotent artifact publication. Keep separating native artifact generation from source materialization as a possible later optimization; it is not necessary to solve shared ownership first.

One repository contract discrepancy is accurately identified by the proposal: the README says a same-input request after claim creates a successor, but the current enqueue logic and `StableParametersReuseTaskAcrossPendingAndRunningInputChanges` test coalesce an unchanged request during execution. The source/test behavior should remain the review's basis; reconcile the documentation in a follow-up implementation change.

## Problems and Resolutions

- **Documentation disagrees with behavior.** `runtime/task_queue/README.md` describes unconditional successor creation after claim; current code and a focused test show unchanged input coalesces. Resolution: treated source and test as evidence and recorded the documentation fix as follow-up work; no out-of-scope edit was made.
- **No workload/query-plan evidence was available in this review.** The proposal itself labels its performance findings as static. Resolution: separated architectural assessment from measured performance claims and listed specific large-scale checks required before rollout.

## Validation

Read-only source/document review only. No builds or tests were run, and none were added.

Read-only commands used included:

- `rg -n "needs_new_run|parent_task_id|CREATE TABLE.*runtime_task_runs|CREATE TABLE.*runtime_tasks|start_decompile_all|restart_if_terminal|parentRunId|child_counts|stop_task|cancel.*child|dependency_fanout|enqueue_mutation_refresh|decompile_function" runtime/task_queue/sqlite_task_queue.cppm runtime/project/project_session.cppm runtime/rpc/service/task_queue.cppm runtime/tests/task_queue_runtime_tests.cppm runtime/rpc/tests/integration/backend_service_project_tests.cppm runtime/decompilation_index --glob '*.cppm' --glob '*.md'`
- `Get-Content 'runtime\tests\task_queue_runtime_tests.cppm' | Select-Object -Skip 340 -First 200`
- `Get-Content 'runtime\task_queue\sqlite_task_queue.cppm' | Select-Object -Skip 1530 -First 85`
- `Get-Content 'runtime\task_queue\sqlite_task_queue.cppm' | Select-Object -Skip 1640 -First 120`
- Read the proposal with `Get-Content` and `Select-Object -Skip` for its relevant sections, then read `runtime\task_queue\README.md` with `Get-Content -Raw`.

The source confirms that a new non-null parent can overwrite the previous scalar parent on a coalesced task row; `child_counts` and task stop also use that single parent link. Tests were inspected, not executed. No query plans, representative project timings, RAM measurements, or disk-growth measurements were collected, so performance conclusions remain requirements for implementation validation rather than observed results.

## Performance and Process Reflection

- **Total wall-clock duration:** approximately 2 minutes 30 seconds, from 11:32:42 to 11:35:09 UTC.
- **Investigation and synthesis:** approximately 1 minute 50 seconds; **report creation and final update:** approximately 35 seconds. These are estimates based on the session timeline.
- **Shell/tool execution:** approximately 32 seconds total across the read-only commands, based on command-runner timings; included in the wall-clock duration.
- **Build/test time:** 0; validation was intentionally limited to source and test inspection because the request was to review an architecture proposal.
- **Waiting, retries, or setup:** none. No agents/worktrees were used. An unrelated modified integration-test file and a separate untracked task report were visible in the initial `git status`; neither was changed.
- **Efficiency improvement for a similar review:** inspect proposal headings and source references first, then read only matching implementation/test slices. This review followed that approach; no long validation command was needed.

## Final Outcome

The proposal is a strong architectural direction and directly addresses the user's central problem: one shared child generation can satisfy multiple independent parent operations. Do not implement it verbatim yet. First specify generation uniqueness, caller-visible operation identity/idempotency, latest-state versus pinned semantics, progress/failure rules, and bounded stop/retention behavior. Then implement additively with the proposal's two-connection race tests, migration coverage, `EXPLAIN QUERY PLAN`, and large-project latency/storage/memory validation. No runtime code was changed in this review.
