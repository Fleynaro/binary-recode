# Display Task Run Duration

## Task Statement

Investigate why the Task Queue's existing runtime display can show about one minute even when the worker did not spend that long on a task, then implement duration for individual execution runs. A run's start is when a worker claims it; its end is when the worker finishes it. Keep those timestamps in SQLite and calculate/format the duration in the frontend. Add a column to the main task-history table showing the newest run's duration, and show a duration for each retained run in the task-runs dialog. Choose a simple, efficient SQLite lookup for the newest run and avoid unnecessary database work.

The user attached a screenshot of the Task Queue. It shows completed task rows, including task IDs #1082 and #1081 with `Runtime 1m 23s` under `Created / runtime`; the user said none had worked that long and asked whether the displayed interval was being calculated correctly. The screenshot also shows queue status, task history, and per-task controls.

## Execution Timeline

- 2026-11-08 22:36:47 UTC — Started the task, checked backend/frontend checkout state and free space, and created this report before implementation.
- Investigation — Confirmed `runtime_task_runs.started_at_ms` is set on the first worker claim and `completed_at_ms` is set on terminal run transitions. These timestamps already persist in SQLite, so no data-column migration was needed. The old main table used the logical task's lifetime timestamps, which can span more than one run.
- Implementation — Extended the bounded task-page query and RPC contract with the current run's status/start/end; added latest-run and per-run duration presentation; documented the query and updated existing fixtures.
- Performance review — The first query-plan inspection exposed a temporary sort for the default all-task-kinds page. Added a queue-history index, rechecked the plan, and measured its footprint/build time against 200,000 synthetic task rows.
- Frontend completion — Ran `pnpm run dev:extension:real:ready` from the frontend checkout. The integrated build succeeded and launched the ready Extension Development Host.
- 2026-11-08 23:09:12 UTC — Final diff checks, focused SQL plan/footprint checks, and report update. Total elapsed wall time: 32 minutes 25 seconds.

## Implementation Details

- [runtime/task_queue/sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm) now selects the latest logical run through `runtime_tasks.current_run_id`, using a `LEFT JOIN` to the `runtime_task_runs.run_id` primary key. It returns the run status and Unix-millisecond start/completion values in the existing bounded task page. No run-history scan or per-row SQL request is added.
- The same SQLite module adds `runtime_tasks_queue_history(queue_name, task_id DESC)`. This supports newest-first, unfiltered queue pages without sorting the full task history. The existing task-kind index continues to serve pages filtered to one handler.
- [runtime/rpc/service/task_queue.cppm](../runtime/rpc/service/task_queue.cppm) serializes `lastRunStatus`, `lastRunStartedAtMs`, and `lastRunCompletedAtMs`. The response contract is described in [runtime/rpc/API.md](../runtime/rpc/API.md), and storage/query behavior in [runtime/task_queue/README.md](../runtime/task_queue/README.md).
- [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx) splits creation time from a new **Last run duration** column. The run dialog has separate creation and duration columns and shows each run's start/finish timestamps. Completed runs use their persisted timestamps; an active run displays a live elapsed value on the existing queue refresh cadence; an unstarted run displays `Not started`.
- [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts), the frontend RPC validators, and [taskQueuePresentation.ts](../../re-vscode/webview/src/lib/taskQueuePresentation.ts) carry the additional latest-run fields. Existing test fixtures were updated to satisfy the required DTO shape; no new test assertions were added.
- [webview/src/components/README.md](../../re-vscode/webview/src/components/README.md) now documents latest-run and per-run duration presentation.

The displayed interval is derived from first claim to terminal completion for one logical run. A logical run may contain multiple retry attempts, so the wall-clock span can include retry backoff; the persisted run model does not store a separate duration per attempt. Legacy task rows without a linked run have no recoverable per-run timestamps and display `Not started` until a run exists.

At the 200,000-task synthetic scale, the new index added 1,067 SQLite pages (about 4.17 MiB at 4 KiB/page) and took 0.074 seconds to build in an in-memory SQLite benchmark. It adds one B-tree insertion for each new task and no updates for ordinary status transitions. The page query remains bounded by its requested limit (100 by default, 500 maximum), with one indexed run lookup per returned row. The benchmark estimates index cost; it is not a cold-open measurement against a representative real project.

## Problems and Resolutions

- The unfiltered history query initially used a temporary B-tree for `ORDER BY task_id DESC`; the current task-kind index could not provide global ordering across task kinds. Added the queue-first history index and confirmed the default query now reads directly from it.
- A Git diff command was first run from `C:\RE` rather than the backend repository and failed with “not a git repository”; reran from `C:\RE\re` and `C:\RE\re-vscode`.
- The PowerShell version did not support `Get-Date -AsUTC`; used the clock tool for UTC timestamps instead.
- Visual inspection in the launched VS Code host could not be completed: computer-use failed to activate the captured window twice, including one recovery attempt. The host launch/build itself succeeded. No source change was needed for this tooling limitation.
- The ready build emitted the existing Vite warning that one generated chunk exceeds 500 kB; compilation and launch completed successfully.

## Validation

- `scripts\show_project_paths.bat` — confirmed backend `C:\RE\re` and frontend `C:\RE\re-vscode` paths.
- `scripts\setup_multi_workspace.bat` — completed successfully and reported the multi-workspace ready. It presented a prompt because the existing workspace differed from its template; the existing workspace was retained.
- `git diff --check` in each checkout — passed after implementation; also run once before the queue-history index adjustment. No whitespace errors were reported.
- `pnpm run dev:extension:real:ready` from `C:\RE\re-vscode` — exit 0, about 90 seconds from the build/launch tool intervals. Contract and extension TypeScript compilation, webview production build (4.20 seconds), and the native Ninja build succeeded; the ready Extension Development Host launched. This was run once.
- Python standard-library SQLite `EXPLAIN QUERY PLAN` using the task-page predicates and indexes — returned `SEARCH t USING INDEX runtime_tasks_queue_history (queue_name=?)` and `SEARCH latest_run USING INTEGER PRIMARY KEY (rowid=?) LEFT-JOIN`; no temporary sort was reported. This focused query-plan check was run once.
- Python standard-library in-memory SQLite benchmark with 200,000 synthetic task rows — index creation took 0.074 seconds and added 1,067 4 KiB pages (about 4.17 MiB). Population took 0.317 seconds and was measured separately. This was a focused index-cost estimate, not a test suite.
- No test suite was run. The request was implementation, and the active agent instructions prohibit running tests unless the user asks for tests or verification. Visual inspection was attempted but blocked as described above.

## Performance and Process Reflection

- Total wall-clock duration was 32 minutes 25 seconds. The integrated ready build/launch took about 90 seconds; query-plan and synthetic index measurements each completed in under one second. The webview production build portion reported 4.20 seconds.
- Approximate time allocation from the work sequence: source investigation and SQL review, 8 minutes; editing and diff review, 10 minutes; build/launch and its waits, 2 minutes; visual inspection attempts, 3 minutes; focused SQL checks and reporting, 9 minutes. These phase estimates are not independently timed; command durations are reported above where captured.
- The only build was the integrated ready profile because frontend completion instructions require compiling and launching that profile. No broad test run or repeated build was used. `git diff --check` ran four times per checkout: once before the index adjustment and three times during final review.
- Tooling overhead was small: one wrong-working-directory Git invocation (<1 second), one unsupported PowerShell date option (<1 second), and two failed computer-use window activations. No parallel agents or worktree conflicts occurred.
- A similar task could be faster by checking the active worktree paths before the first Git command and relying on repository/clock tools for Windows-specific environment details. The query-plan check directly identified the only extra index needed.

## Final Outcome

The main Task Queue table now displays the newest run's worker-claim-to-completion duration, and the run-history dialog displays that interval for each retained run. The timestamps reuse the existing SQLite run records; the RPC page adds three fields and performs one primary-key lookup per bounded task row. The all-kinds history page uses a matching queue-order index to avoid a full-history sort.

The integrated build and launch succeeded. Automated tests were not run, and visual verification of the launched window remains unavailable due to computer-use activation failure. The 200,000-row index benchmark was in-memory and does not replace a real-project cold-open measurement. Retry backoff remains included in the logical run's wall-clock interval because timing is stored per run, not per attempt.
