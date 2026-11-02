# Global Shared Decompilation Work Review

## Task Statement

Assess whether `decompile_function` work should be globally reusable with `parent_task_id = NULL`, allowing multiple workflow tasks to request the same function decompilation concurrently. The user notes that the queue already deduplicates a function task so only one stable task row is created. Evaluate whether null parent ownership preserves that deduplication while making concurrent requests safe, and identify consequences for execution generations, parent progress, pause/stop, and completion. Give a clear recommendation. This is a design review; no implementation change was requested.

## Execution Timeline

- 2026-11-02 17:47:45 UTC — Began review and created this report before continuing.
- 2026-11-02 17:47:45–17:48:30 UTC — Rechecked enqueue/claim, coordinator page tracking, payload construction, publication fencing, and the two recent task-model reviews.
- 2026-11-02 17:48:30 UTC — Completed recommendation; no runtime files were changed.

## Implementation Details

No implementation changes were made. The review also considered [`2026-11-02_16-28-34_one-shot-task-model-review.md`](2026-11-02_16-28-34_one-shot-task-model-review.md) and [`2026-11-02_17-07-22_remove-decompile-coordinator-review.md`](2026-11-02_17-07-22_remove-decompile-coordinator-review.md), which cover one-shot child ownership and removing the all-functions coordinator.

**Recommendation:** This is a good simplification for work ownership, as long as it means one reusable `decompile_function` task per function/generation with no parent owner. It is not one-shot-per-request work. Different parent workflows can enqueue the same stable function task, and the queue's SQLite transaction plus stable-identity uniqueness serialize creation/claim. For unchanged inputs, requests join the existing row/run; a stable task row has only one active lease. No mutex-style lock held across decompilation is needed.

A useful model is:

```text
Workflow A ─┐
            ├── requests function F at generation G ──> one shared function task, parent_task_id = NULL
Workflow B ─┘
```

The key distinction is between *one stable task row* and *one computation forever*. The current queue can create a successor run when revision, input fingerprint, payload, or `restart_if_terminal` changes. `restart_if_terminal=true` is an unconditional force-new-run flag in enqueue logic, and the all-functions coordinator currently sets it on every admitted function child. So the existing deduplication prevents duplicate stable task rows; it does not guarantee that every request joins the same computation. For the same-generation guarantee, all producers need a canonical output-relevant generation key. Parent IDs, parent run IDs, trace context, and cursor state must not alter that key.

Two current code paths make a direct `parent_task_id = NULL` edit incomplete:

- `decompile_all_functions` currently sets `.parent_task_id = task.task_id`, then waits through `child_counts(parent_task_id, page_start, page_end)`. With children detached, this query sees zero children and the coordinator can report that it lost the page. Replace that accounting with a bounded operation requirement set/counter or stop treating the coordinator as a wait-for-children parent.
- `serialize_task_options(..., parent_run_id)` places `parentRunId` in each all-functions child's payload. Payload participates in ordinary task input comparison. Different parent runs can therefore request different child inputs and force successor runs, even though the decompilation semantics match. Remove caller/run metadata from the work payload or store it in separate causality/operation metadata.

Global work also changes lifecycle meaning. A parent pause should stop that parent's future admission, not gate a shared function task. A parent stop should stop its own operation and leave the shared child runnable; if no reference counting is implemented, let already-admitted decompilations finish and reuse their artifacts later. A direct user command that stops a shared function task is a global cancellation affecting every requester and should be exposed as such. Existing `parent_task_id` cascading stop behavior will no longer apply to these null-parent tasks.

A many-to-many subscription table is only necessary if each parent must query exact required generations, report aggregate completion, or cancel orphaned work. It is not an execution lock and need not block another parent. If parents only admit work and expose global function status, a lightweight operation/batch ID plus bounded per-page function identities can be enough. Keep the bounded producer even if the coordinator is removed; do not replace it with a synchronous project-wide enqueue. Considered with the prior reviews, this global-work approach is a middle ground: it retains stable per-function deduplication while removing exclusive parent ownership and avoids one-shot duplicate native work.

## Problems and Resolutions

- **Nulling the parent link breaks current all-functions page accounting.** The coordinator's page-completion query is indexed by `parent_task_id`. Resolution: parent accounting must move to an independent operation/page record or a bounded query of the page's function IDs before detaching children.
- **Parent run identity currently leaks into child execution payload.** This makes otherwise matching work look different. Resolution: keep origin/correlation outside semantic work inputs.
- **“Deduplicated task” can be mistaken for “exactly one run.”** Changed inputs and force-restart can create successor runs. Resolution: distinguish stable task identity from generation reuse and define which inputs create a generation.
- **The workspace already contains extensive staged and modified files.** Resolution: left them untouched; only this task report was created.

## Validation

Read-only source and prior-review inspection. No builds or tests were run because the request was for design feedback, not implementation or runtime verification.

Commands used:

- `rg -n "parent_task_id|needs_new_run|runtime_tasks_stable_identity|runtime_tasks_parent|child_counts\(|parentRunId|restart_if_terminal|decompile_function" runtime\task_queue\sqlite_task_queue.cppm runtime\project\project_session.cppm runtime\tests\task_queue_runtime_tests.cppm`
- `Get-Content 'runtime\project\project_session.cppm' | Select-Object -Skip 1165 -First 60`
- `Get-Content 'runtime\project\project_session.cppm' | Select-Object -Skip 4208 -First 155`
- `rg -n "latest_function_run_locked|MAX\(run_id\)|run_id.*function_identity|parent_task_id" runtime\decompilation_index\dependency_index.cppm runtime\rpc\service\task_queue.cppm`
- Read the recent task-model reports listed above.

Source inspection confirms `BEGIN IMMEDIATE` enqueue transactions, a stable task identity index, same-input active-request coalescing, one active run/lease per stable task row, the coordinator's parent-scoped child count, and `parentRunId` serialization. No query plan, latency, memory, or disk measurements were collected.

## Performance and Process Reflection

- **Total wall-clock duration:** approximately 45 seconds, from 17:47:45 to 17:48:30 UTC.
- **Source/review investigation:** approximately 30 seconds; **report creation/update:** approximately 10 seconds. Estimates based on the session timeline.
- **Shell/tool execution:** approximately 2 seconds across the read-only commands, based on command-runner timings; included in total duration.
- **Build/test time:** 0; validation was intentionally source-only because no code changed.
- **Waiting/retries/setup:** none. No agents or worktrees were used. Existing staged/modified project files were preserved.
- **Efficiency improvement:** checking the prior two task-model reviews first clarified that global deduplicated work is distinct from both one-shot duplicate children and removal of bounded admission.

## Final Outcome

Using `parent_task_id = NULL` for shared per-function work is a sound ownership model and should allow multiple parent workflows to join one unchanged function run under the queue's existing SQLite serialization. It does not by itself provide parent-specific progress or cancellation, and it does not prevent successor runs when callers send different payloads, revisions, fingerprints, or force flags. Before implementation, detach parent metadata from work inputs and replace the all-functions coordinator's parent-child accounting. Keep per-operation membership only to the extent needed for progress and lifecycle; it is demand bookkeeping, not a worker lock. No runtime code was changed.
