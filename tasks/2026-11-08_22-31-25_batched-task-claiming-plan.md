# Batched Task Claiming Plan — Investigation Report

## Task Statement

Investigate the current task queue, worker scheduling, function decompilation, and source-file regeneration paths in the main checkout. Create a detailed English Markdown implementation plan for allowing one worker to claim multiple tasks of one task kind in a batch, primarily to reduce SQL and queue-transition overhead. Keep decompilation at a hardcoded work budget of one unit per worker and source-file regeneration at ten units per worker; make the settings easy to move into configuration later. Introduce a weighted work-unit selection mechanism, with every current task costing one unit and one work unit currently equivalent to one task. Analyze critical correctness, fairness, retry, lease, cancellation, concurrency, and performance concerns; determine whether the feature fits the current architecture; account for missing critical requirements. This task is planning and investigation only; do not modify implementation code.

## Execution Timeline

- 2026-11-08 22:31:25 UTC — Created this report before inspecting the implementation.
- 2026-11-08 22:34–22:49 UTC — Traced the queue store, dispatcher, project-session handler, status RPC, schema migrations, retry/lease recovery, pause/stop paths, existing indexes, and focused runtime tests.
- 2026-11-08 22:56 UTC — Wrote and reviewed the implementation plan at [todo/batched-task-claiming-plan.md](../todo/batched-task-claiming-plan.md), checked both new files for whitespace, and confirmed this remains planning only with no implementation changes.

## Implementation Details

- Investigation only. The plan describes a weighted, homogeneous claim batch; hardcoded budgets of 1 WU for `decompile_function` and 10 WU for `regenerate_source_file`; active worker-slot accounting distinct from running task rows; bounded SQL selection and assignment; item-level run fencing, retries, pause/stop handling, and crash recovery; and a measured path for later grouped completion updates.
- The key finding is that the feature fits the existing SQLite queue and dispatcher, but requires durable batch-slot accounting. Today one running task row equals one worker slot, and the status RPC derives `activeWorkers` from running rows. A naive ten-row claim would starve worker slots and report false worker counts.
- The plan recommends retaining current priority/FIFO order rather than literal random ordering, and keeping `decompile_function` on the one-item path. Its immediate throughput benefit is limited to source-file regeneration.

## Problems and Resolutions

- The first report-creation tool script failed to parse because an unescaped backtick ended its JavaScript template literal. It made no filesystem changes; the report was created in the immediately following call before repository inspection.
- No implementation defect blocked the investigation. A grouped terminal-status update has a real replay tradeoff because source bytes and dependency snapshots publish before generic queue completion; the plan makes safe replay/idempotency a prerequisite for that optimization.

## Validation

- Read-only inspection covered `runtime/task_queue/sqlite_task_queue.cppm`, `runtime/task_queue/dispatcher.cppm`, `runtime/project/project_session.cppm`, `runtime/rpc/service/task_queue.cppm`, `runtime/task_queue/README.md`, and the relevant runtime queue tests.
- `rg -n '[ \t]+$' todo/batched-task-claiming-plan.md tasks/2026-11-08_22-31-25_batched-task-claiming-plan.md` returned no whitespace findings.
- `git diff --check` exited 0. Both the plan and this report are new untracked files, so the explicit `rg` check was used for their whitespace in addition to checking tracked changes.
- No build or test command was run: the user requested a plan only, and no implementation was changed.

## Performance and Process Reflection

- Wall-clock time was about 25 minutes 28 seconds (22:31:25–22:56:53 UTC). Approximately 18 minutes went to code inspection and design analysis, 6 minutes to drafting the plan, and about 1.5 minutes to validation/report updates; these are estimates based on the tool-call timeline.
- The investigation used about two dozen read-only PowerShell search/read commands bundled into parallel tool calls. No builds or tests ran (0 runs) because this turn was plan-only. No long waits, external setup, parallel agents, or worktree conflicts occurred.
- One JavaScript tool-call parse error was retried immediately before any repository command ran. The queue documentation and existing indexed ordering were sufficient; no broader project scans or expensive builds were needed.
- For implementation, the plan calls for measuring claim/settlement and total source-file drain throughput against a synthetic 200,000-row queue, inspecting `EXPLAIN QUERY PLAN`, and retaining a bounded maximum of 14 active batches × 10 task records.

## Final Outcome

- Completed the requested detailed English implementation plan in the main checkout at [todo/batched-task-claiming-plan.md](../todo/batched-task-claiming-plan.md). No implementation code or tests were changed or run. The plan concludes that the feature fits the current architecture, with worker-slot accounting, per-task run/retry fencing, and safe source-publication replay as the critical design points.
