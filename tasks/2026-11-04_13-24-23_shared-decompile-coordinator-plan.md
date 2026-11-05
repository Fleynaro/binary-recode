# Shared Global Decompilation and Coordinator Plan

## Objective

Make one durable function task reusable by every request that needs the same function output generation, independent of which workflow discovered it. Preserve one active execution lease per stable function task and make fan-out progress visible through the same bounded coordinator lifecycle used by whole-project decompilation.

## Current Behavior and Constraints

- `runtime_tasks` has a stable unique identity per queue, kind, and canonical parameters. `decompile_function` uses function identity, so multiple callers already normally find the same task row.
- `parent_task_id` is a scalar stored on that shared row. A later non-null parent may replace the previous parent. Parent child-count and stop/pause behavior therefore become incorrect under shared use.
- Queue enqueue/claim is serialized by short SQLite transactions. A stable row has one active lease, but changed inputs and `restart_if_terminal` can create a successor run.
- `decompile_all_functions` is a persistent bounded coordinator (up to 2,000 functions per page) that currently puts the parent run ID in child payload, attaches its task ID as parent, and waits by parent-scoped status counts.
- `dependency_fanout` already reuses one stable task row per dependency key, but scans 500 functions per handler invocation and enqueues a continuation with a changed cursor payload. Each page is currently a successor run; the fan-out run ends after admission and has no completion progress for child decompilations.
- Mutation queue admission uses a pre-append gate. Keep this event/projection consistency boundary.
- Project scale target is about 200,000 functions, 10 million instructions, and 500,000 references. RPC work must stay bounded and below 3 seconds; project open must not bulk hydrate queue/decompilation rows.

## Target Model

### Global function work

- Keep one stable `decompile_function` logical task per `(project queue, function identity)`.
- New function requests do not set `parent_task_id`; legacy stored parent values are ignored for function claim eligibility and are not allowed to cascade from coordinator control.
- Keep function identity as the stable task identity and use the projected request revision plus canonical output options as its queue generation. Artifact builders continue computing the actual function-content fingerprint for cache and publication validity. Keep queue input fingerprints consistent across all admission paths so a direct request, project scan, and dependency fan-out at the same revision/options coalesce. Include a source-overlay generation when an overlay refresh must fence a currently publishing task. Exclude parent IDs, coordinator run IDs, trace context, priority, cursor, and discovery source.
- Within the queue's `BEGIN IMMEDIATE` transaction, an identical active generation joins the current task/run and cannot create a second lease. A newer semantic generation advances the stable row to a successor run and fences stale publication as today.
- Make `restart_if_terminal` retry only a matching failed/cancelled/superseded generation; a matching completed result is already satisfied and a pending/running/retry-wait generation must be joined. A force-native option change advances the generation. Repeated callers with the same request revision/options join.
- A direct global stop of a function task is explicitly global. Stopping/pausing a coordinator stops its discovery/wait loop; it never pauses or cancels shared function tasks.

### Shared coordinator mechanics

- Retain the public all-functions start API and stable coordinator identity for compatibility.
- Introduce common bounded page helpers for child admission, status aggregation, wait/yield, progress, and cursor advancement. Keep source-specific persisted state for the project scan and reverse-dependency scan while sharing the mechanics.
- Support at least two page sources: project-wide pending/stale function scan and reverse-dependency lookup for one `DependencyKey`. Keep source-specific SQL and limits configurable and explicit (initially 2,000 and 500 unless bounded measurements justify a change).
- Convert fan-out into a persistent task: update its durable cursor and progress with `yield_task` under the same run, instead of enqueuing a cursor successor. Keep one stable fan-out identity per dependency key. Semantic changes start a new run; cursor advancement is state, not a new generation.
- Use the shared function enqueue helper for both coordinators. It must omit parent linkage and caller `parentRunId`, use the same generation inputs for the same desired function work, and only retry failed terminal work when required by stale/missing output policy. New coordinator children use no run-specific signature-artifact watermark; legacy payload parsing remains supported during recovery.
- Preserve old task kinds/payloads as readable during rollout/recovery, or provide a bounded, safe migration path. Do not make project open scan or rewrite every function task.

### Progress and completion contract

- Show both coordinator discovery/admission progress and child materialization progress when feasible. At minimum persist `discovered`, `admitted`, `completed`, and terminal error counts; distinguish unknown total (`0`) from a final total.
- Do not materialize an unbounded dependent set to calculate a total. Use bounded/indexed count if supported by the reverse index; otherwise report discovered/completed against an unknown total until enumeration ends.
- Keep at most one explicit page (plus small fixed metadata) in coordinator payload. For fan-out, preserve enough page membership to wait for that page's function generations after detaching `parent_task_id`. Replaying an admitted page after a crash must not restart already completed children. Advance the cursor only after page membership/admission is durable.
- Check child statuses in bounded set-oriented queries by the page's function identities, not one query per row and not a scan over all task rows. If SQLite binding limits require it, use fixed chunks and cap them. Validate the query plan.
- Parent completion policy: discovery complete plus all admitted child generations terminal. Report completed-with-errors as an explicit result, consistent with current all-functions retry workflow. Restart re-enumerates stale/missing/failed work and joins valid active generations.
- If coordinator progress should mean only admission, state that in the API/UI and expose child work separately. Default implementation should use completion progress because the requested motivation is to observe large fan-out decompleting its dependents.

### Concurrency, overlap, and lifecycle

- Two coordinators can admit the same function generation concurrently. SQLite identity/generation resolution must produce one logical function work item/run and one active lease; both coordinators' independent page membership checks may observe the same shared result.
- Overlapping different dependency keys share the function row when desired output generations match. Different output generations are serialized/fenced by the row's current run.
- Coordinator pause prevents new discovery and waits at a yield boundary. Resume continues its cursor. Stop stops only that coordinator operation. Already admitted function work remains available to other callers and may finish for cache reuse.
- Retain function leases until workers leave native decompilation/publication; do not clear a running lease simply because a coordinator stopped.
- A coordinator's stop/pause must remain isolated from function work even for legacy task rows that still contain `parent_task_id`; remove parent gating/cascade specifically for `decompile_function` while preserving generic hierarchy behavior for other task kinds.
- Priority may be promoted by incoming requests as today; do not include priority in semantic generation identity. Avoid stale priority pinning only if implementation can do so without widening scope; document the current min-priority behavior if retained.
- Pre-append gates remain transactionally tied to mutation append/projection; only release or recover gates as existing logic specifies.

## Implementation Sequence

1. Inspect local `AGENTS.md`, queue schema/version, runtime RPC API, decompilation index generation/publication fencing, callers, and focused tests. Record any local dirty changes in the clean worktree context.
2. Correct task-queue restart/coalescing behavior and make function claim/control independent of legacy parent links. Add queue-level tests first.
3. Add bounded set-oriented function-page status aggregation, shared function admission helpers, and parentless all-functions children.
4. Persist dependency fan-out cursor/page/progress in one persistent run. Reuse the shared status/admission/wait helpers, and retain legacy payload parsing plus pre-append gates.
5. Add source-overlay generation fencing where the source mutation caller has a reliable overlay revision. Keep the existing RPC shape unchanged.
6. Update `runtime/task_queue/README.md`, frontend task-history progress display/tests, and relevant comments. Runtime RPC data is already present, so avoid schema changes unless inspection shows otherwise.
7. Add focused tests for duplicate same-generation admission/claim through two SQLite connections; completed/failed retry distinctions; overlap across coordinators; fan-out multi-page progress and restart; pause/stop isolation; and mutation pre-append gate recovery.
8. Run focused task queue/project/frontend checks through supported scripts. Inspect query plan and timing for bounded status aggregation. Do not run full project suites; record skipped validations and reasons.

## Risks and Open Decisions to Resolve from Source

- Existing fan-out and direct function requests use an empty queue input fingerprint, while the all-functions scanner supplies a function-content fingerprint. Standardize queue generation inputs across the three paths; keep actual function fingerprints in artifact/index records.
- Current function task payload includes `parentRunId` for all-functions work, changing ordinary payload comparison. Remove it from new work and support legacy payload parsing.
- `restart_if_terminal` currently forces a new run regardless of task status, including active work. Restrict it to failed terminal generations; use changed semantic options/revisions to advance work and keep page replay idempotent.
- Function artifact publication fencing compares run IDs for a function identity. Confirm that parentless stable task reuse keeps a single authoritative row and that old sidecar task rows do not violate generation fencing.
- Existing parent-linked children in user sidecars must not be synchronously mass-updated during open. Make function claim/control behavior safe for legacy links without a project-wide rewrite.
- The current all-functions child payload carries a coordinator-derived signature-artifact watermark. Such a value makes equivalent requests differ by parent/run; stop attaching it to new global function tasks while keeping legacy payload parsing. Validate the effect on signature recovery; new tasks will use the existing zero-watermark behavior and accept currently available durable signatures.
- Progress fields already exist on task history records, but the frontend does not render them. Display bounded coordinator progress there so fan-out progress is visible without a new RPC.
- Run history retention currently trims old runs. Any durable membership must not point to a pruned run; use semantic generation identity and preserve only active/current references or protect edge rows transactionally.
- A coordinator can discover an input revision that changes mid-run. Reuse current all-functions revision restart behavior, and make fan-out restart from a valid cursor when its dependency-index/project snapshot changes; never skip dependents due to mixing revisions.
- The current fan-out page handler invalidates generated-source entries and marks functions pending before enqueue. Confirm recovery/transaction ordering so a crash cannot lose an invalidation or skip the cursor page.
- Mutation refresh currently does not have a durable caller-visible operation root. This plan should at least expose/reuse the per-key coordinator task ID; adding a general mutation batch operation is out of scope unless needed for correct progress or existing RPC semantics.
- Avoid creating one task row per dependency event. Keep one fan-out coordinator per dependency key, with distinct runs for semantic refresh generations.

## Acceptance Criteria

- Per-function decompilation requests from all-functions, dependency fan-out, and direct selection share the same stable row and same run when their semantic generation matches.
- Concurrent duplicate enqueues through separate SQLite connections cannot produce two active leases for one function task.
- All-function and fan-out coordinators persist cursor and counters in their run; fan-out no longer creates a new run for every page.
- A duplicate same-generation enqueue while pending/running/retry-wait returns the same stable row/run and does not fence its lease; completed work is not repeated unless its semantic generation changes.
- Both coordinators show meaningful bounded progress; fan-out completion semantics explicitly cover child decompilation outcomes.
- Stopping/pausing one coordinator does not pause, cancel, or clear the lease of shared function work.
- Existing task queue files open without a global function/task walk or synchronous mass migration; old in-flight coordinator payloads recover safely.
- Mutation pre-append dispatch gates remain correct.
- Tests cover concurrency, overlap, page continuation/recovery, progress, lifecycle isolation, force/retry distinctions, and regressions for existing incomplete all-functions retry behavior.
- RPC/query work remains bounded; inspect query plans and validate queue progress requests stay within the 3-second limit without scanning unrelated project entities.
- Execution report records exact validation commands, pass/fail results, and durations.

## Implementation Decisions and Outcome

- A function task's stable identity remains `(queue, task kind, function identity)`. Its requested project/source revision and normalized decompile options determine whether work can be joined or needs a successor run. The artifact builder remains responsible for the actual content fingerprint and publication validity.
- New `decompile_function` requests omit `parent_task_id`. Claim readiness, pause gates, and parent stop cascades ignore legacy parent links for this task kind; unrelated task kinds retain their existing hierarchy behavior. No mass sidecar migration is needed.
- Same-generation requests join active work. A completed generation is already satisfied. Page replay retries failed terminal work only, while changed options or revisions fence stale work through the existing run-generation checks.
- The two coordinator handlers remain source-specific for scanning (project index versus reverse dependency index) and payload recovery, but share global function request construction, bounded 400-identity status aggregation, persistent page admission/wait semantics, and the same queue lifecycle/progress fields. This keeps bounded mechanics common without forcing incompatible cursor sources into one opaque payload format.
- Dependency fan-out now yields progress under the same persistent run instead of creating a successor run per page. It persists one page of at most 500 identities, counts terminal successes and errors, and reports an unknown total until discovery ends. The task viewer renders coordinator progress for both coordinator kinds.
- Query-plan inspection used a 200,000-row in-memory SQLite fixture and a 400-identity page: SQLite searched `runtime_tasks_function_history` by `(queue_name, function_identity)`, and the measured query was about 2.7 ms. This validates the query shape, not end-to-end performance on a production project.
- Focused validation passed for queue concurrency/lifecycle/page aggregation, coordinator page recovery, all-functions retry behavior, source-mutation fan-out integration, frontend rendering, frontend type checking, and the integrated ready profile. The execution report records exact commands, failures, and durations.

## Remaining Limits

- Function pages are admitted transactionally by the queue, while reverse-dependency invalidation and pending markers are maintained by their owning index/source subsystems. If a coordinator crashes between those operations, the persisted unadvanced page is replayed; enqueue is idempotent and the invalidation can safely repeat.
- Stopping a coordinator intentionally leaves already admitted global function tasks runnable so another request can use their result. A direct stop of a global function task remains an explicit global action.
- Query-plan timing came from a synthetic in-memory SQLite fixture. No representative 200,000-function binary was available for cold-open, peak-RAM, or full end-to-end latency measurement.
- Validation was focused. The full CTest suite was not run; one `build.bat rpc --test` attempt reached CTest but its registered shard environment overrode the requested filter, so that wrapper was interrupted and the exact integration test was run directly instead.
