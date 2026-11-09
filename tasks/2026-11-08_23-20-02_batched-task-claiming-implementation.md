# Batched Task Claiming Implementation — Execution Report

## Task Statement

Implement in the main checkout a bounded worker-claim batch for durable tasks of the same kind. Use work units as the task-cost measure, with all current tasks costing one unit; hardcode a per-worker budget of one unit for `decompile_function` and ten units for `regenerate_source_file`, leaving a clean path to move budgets into configuration later. Reduce SQLite queue-control overhead while preserving the shared worker-pool cap, priority behavior, task/run fencing, retry accounting, lease recovery, task controls, status reporting, and source publication correctness. Keep coordinators and unrelated task kinds on the single-task path. Use the reviewed plan at `todo/batched-task-claiming-plan.md`.

## Execution Timeline

- 2026-11-08 23:20:02 UTC — Created this report and goal before implementation work.
- 2026-11-09 — Confirmed the main checkout was clean apart from the existing task plan and report. Identified the existing dispatcher claim path, task/run transitions, lease recovery, materialized row counts, and status RPC.
- 2026-11-09 — Added run-scoped work-unit estimates, bounded homogeneous claims, per-item start fencing, group heartbeat/release/recovery, active worker-slot reporting, and queue documentation.
- 2026-11-09 — During scale review, replaced the initial task-row batch columns/index with `runtime_task_claim_batch_members`. Building an index over retained task history at first open would have violated the fast-open/resource constraints; the side table stays bounded by active claims and has no historical backfill.
- 2026-11-09 — Final review corrected SQL recovery delimiters and ensured expired or abandoned superseded runs receive a completion timestamp. It also moved `started_at_ms` from reservation time to the instant immediately before handler execution.
- 2026-11-09 — The final RPC target build, including the runtime queue and dispatcher dependencies, passed after the last SQL-string change. `git diff --check` passed. No tests were run.

## Implementation Details

- Added run-scoped `estimated_work_units`, defaulting to one, and hardcoded slot budgets of one for `decompile_function` and ten for `regenerate_source_file`; an oversized estimated task is admitted alone to avoid starvation.
- Added `runtime_task_claim_batches` and `runtime_task_claim_batch_members` in [runtime/task_queue/sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm). Claims preserve priority/FIFO order, select only a contiguous same-kind prefix within the work budget, and update all selected task rows in one transaction. The active-members table contains at most ten rows per current claim; adding it does not scan or index the historical task table. A group consumes one lane slot regardless of its row count.
- Updated [runtime/task_queue/dispatcher.cppm](../runtime/task_queue/dispatcher.cppm) to run each claimed group serially using the existing handler/shared-pool path. Attempts are reserved at group claim but corrected if a member never starts. Completion and failure remain per task to preserve publication/retry semantics.
- Added batch lease heartbeat, explicit release, stale-session/expired-lease recovery, and cancellation/pause/successor handling. Queue history continues to report running task-row counts, while `activeWorkers` now reports actual occupied slots.
- Added a schema-v9 migration that applies constant defaults without scanning historical tasks and narrows the FTS update trigger to searchable columns. The batch tables are created empty and require no row-by-row backfill. Updated [runtime/task_queue/README.md](../runtime/task_queue/README.md).
- Updated [runtime/rpc/service/task_queue.cppm](../runtime/rpc/service/task_queue.cppm) so `activeWorkers` uses the slot count.

## Problems and Resolutions

- The first build invocation used the configured Ninja tree without MSVC environment initialization. Compilation of the RPC dependency failed in an unrelated existing module because `nlohmann/json.hpp` could not resolve the standard header `<algorithm>`. The queue library target built, and the RPC build was restarted with the Visual Studio `vcvars64.bat` environment.
- One initial source inspection command used the parent directory instead of `C:\RE\re`; it failed immediately and was rerun from the correct main checkout. No files were changed by that command.
- An initial schema sketch placed active batch identifiers on `runtime_tasks`, which would have required a new index over retained task history. Replaced it with a separate active-members table indexed by batch ID; retained task rows need no scan or index rebuild on open.
- Final SQL review found an extra closing parenthesis in stale-session recovery and a missing completion timestamp for superseded runs. Both were corrected and the RPC target was rebuilt afterward.

## Validation

- `git diff --check` — passed twice, including after the final source edits.
- `cmake --build build --target recode_runtime --parallel 8` — passed once in 1.8 seconds before the final schema refactor.
- `cmake --build build --target recode_runtime recode_runtime_rpc --parallel 8` — failed once in 3.1 seconds because the shell lacked MSVC standard include paths (`fatal error C1083: Cannot open include file: 'algorithm'`). Queue compilation itself passed.
- `cmake --build build --target recode_runtime_rpc --parallel 8`, with the Visual Studio 18 Insiders `vcvars64.bat` environment — passed before and after the final SQL fix. The final build took about 66 seconds and rebuilt the queue, dispatcher, project, and RPC dependencies.
- No tests were added or run. The applicable developer instruction prohibits test execution unless requested. No queue benchmark or live-project run was performed, so throughput improvement is not measured.
- Final build check began with approximately 10.7 GB free on `C:`; it completed without a disk-space issue.

## Performance and Process Reflection

- Task start: 2026-11-08 23:20:02 UTC; final report update completed 2026-11-09 00:09:41 UTC, for about 49 minutes 39 seconds wall-clock.
- Estimated time split: roughly 44 minutes for code-path/schema investigation and implementation, about 3 minutes for builds and their waits (runtime 1.8 seconds; failed build 3.1 seconds; one earlier environment-correct RPC build around 35 seconds; final builds around 63 and 66 seconds), and about 2 minutes for final review/reporting. The estimate is derived from tool waits and the task timeline; per-edit timing was not instrumented.
- The code review uncovered a first-open scalability hazard in the original design before it was committed; switching to a bounded side table took additional investigation but avoided a historical task scan. No parallel-agent or worktree conflicts occurred. One wrong-directory command cost under a second, and the missing MSVC environment caused one 3.1-second failed build.
- The final backend build was intentionally run twice after a change to embedded SQL strings; the second validation rebuilt the module dependency chain and took about 66 seconds. Focused tests were not run because the current developer instruction forbids tests unless requested. No performance benchmark was run, so the speed benefit remains an expected claim-path reduction rather than a measured end-to-end result.
- A similar task would be faster by initializing the MSVC environment before the first build and validating the bounded schema design before compiling. A focused queue test/benchmark is the next useful evidence if the user requests runtime verification.

## Final Outcome

- Implemented homogeneous claim batches, 1 WU for `decompile_function`, 10 WU for `regenerate_source_file`, bounded active membership, worker-slot status, and recovery/control paths in the main checkout.
- Final backend compilation and diff validation pass. No tests or throughput benchmarks were run; measured speedup is therefore not claimed.
- Claim membership remains bounded by active workers times ten; no project-wide task-table walk or index build was added to project open. Completion/failure remains per task to preserve each task's fencing, retry, and publication semantics.
