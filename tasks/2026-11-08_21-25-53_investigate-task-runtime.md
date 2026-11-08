# Task Queue Runtime Investigation

## Task Statement

Investigate the `runtime` value shown for tasks in the frontend Task Queue. Determine whether it represents task execution time and whether that value is calculated correctly. The user observes values around one minute even though no task appeared to run that long. Do not implement a change during this investigation; report findings and identify what would be needed for a later implementation that displays actual task execution time.

The user attached a screenshot of the Task Queue. It shows 1,081 completed tasks, no active workers, and history rows with a `Created / runtime` column. In particular, completed tasks #1082 and #1081, queued at 2:17:32 AM and each showing `Runtime 1m 23s`, have attempt counts 3; nearby completed tasks show runtimes from 0 to 4m 21s. The screenshot also shows the page polling controls and task history filters.

## Execution Timeline

- 2026-11-08 21:25:53 UTC — Started the read-only investigation and created this report before examining implementation details.
- Traced the `TaskQueueViewer` row and run-history formatters into the task-list and run-history RPC DTOs, SQLite transitions, retry/yield paths, and dispatcher instrumentation.
- Ran `runtime\rpc\rpc-agent.bat discover`; no live ReCode RPC instance was available for inspecting tasks #1082 and #1081 or their traces.
- 2026-11-08 21:34 UTC — Completed source inspection and updated the report. Total elapsed time was approximately eight minutes.

## Implementation Details

- No product source was changed. The only file created/updated for this task is this execution report.
- The main history row in [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx#L736) and the expanded run history at [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx#L984) both calculate `Runtime` as `floor((endMs - startedAtMs) / 1000)`. They use `completedAtMs` if positive, otherwise `Date.now()`. The formatter at [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx#L1102) only converts that difference into hours/minutes/seconds; the subtraction itself is arithmetically sound.
- On claim, [sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm#L976) sets task and run `started_at_ms` with `COALESCE`, so it records the first claim, not each worker invocation. Successful completion writes the terminal wall-clock time at [sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm#L1075). These values come from `system_clock` Unix milliseconds at [sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm#L50).
- This makes the displayed value a wall-clock lifecycle span from first claim to final completion. It includes retry backoff and time between bounded worker invocations. Persistent work can yield to the queue while retaining the same run start time; see [yield_task](../runtime/task_queue/sqlite_task_queue.cppm#L1957). The dispatcher instead executes one handler invocation per claim and emits a `task_queue.execute` span with task ID and attempt attributes at [dispatcher.cppm](../runtime/task_queue/dispatcher.cppm#L233); that span is closer to one active worker invocation, but its duration is not persisted as a Task Queue field.
- There are additional state/history mismatches. A task-level row uses `Date.now()` for every state with `completedAtMs == 0`, without checking whether it is running. Thus a started task can appear to keep accruing runtime while pending after a yield, in retry backoff, or paused. Terminal task failure updates the task status but not its `completed_at_ms` at [sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm#L1189), so a failed task row can continue growing indefinitely. Run records set terminal completion times through [update_run_locked](../runtime/task_queue/sqlite_task_queue.cppm#L2120), but the run-row UI also uses `Date.now()` during `retry_wait`.
- A stable task row can span multiple logical runs. When changed inputs create a successor run, the task-row update at [sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm#L684) does not clear its original start/completion timestamps or aggregate attempt count. Explicit restart clears `completed_at_ms` and attempts but leaves `started_at_ms` intact at [sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm#L1926). Each logical run gets its own fresh record from [create_run_locked](../runtime/task_queue/sqlite_task_queue.cppm#L2075), so the run-history table is the better existing boundary for per-run data, although its start-to-terminal span still includes retry gaps.
- The RPC exposes the timestamp fields but no execution-duration field: see [taskQueue/runs and taskQueue/list](../runtime/rpc/API.md#L248) and [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts#L2790). The frontend refreshes queue status every two seconds while polling is enabled at [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx#L67); it has no separate elapsed-time clock, so a running display is refreshed only when some render occurs and can freeze when polling is paused.
- The screenshot shows completed tasks #1082 and #1081, each with three attempts and `Runtime 1m 23s`; their queue timestamps are both 2:17:32 AM. The code confirms the UI is showing first-claim-to-terminal elapsed time, not summed active handler time. The screenshot and current environment do not establish which part of those 83 seconds came from handler work versus retry or scheduling gaps.
- For a later implementation of actual execution time, define it as cumulative time inside each worker's handler invocation, measured with a monotonic clock and durably accumulated per logical run. Return it in both list and run DTOs; keep lifecycle elapsed time separate if it remains useful. The task row should show a clearly defined current/latest-run value, while the run table shows per-run values. For an active run, add only the current handler invocation's live elapsed time; freeze the value outside `running`. Existing records do not contain this metric, so it cannot be reconstructed reliably from their lifecycle timestamps alone. Historical telemetry may help only where the corresponding trace is retained.

## Problems and Resolutions

- Several initial batched `rg` searches crossed the backend/frontend checkout roots and returned exit code 1 with path-not-found diagnostics (for example, `runtime/rpc/API.md` from `C:\RE\re-vscode`, and `webview/tests/taskQueueViewer.test.tsx` from `C:\RE\re`). These search batches completed in under one second except for the final status batch (10.5 seconds); rerunning against each owning checkout found the intended source. This was a command-path issue, not a code or environment failure.
- No live backend RPC instance was discoverable, so the exact stored timestamps or telemetry for screenshot task IDs #1082 and #1081 could not be queried. The source semantics are established; attributing their exact 83-second interval to specific retry/handler delays remains unverified.
- The final backend `git status` showed modifications in `runtime/rpc/service/backend_source_rpc.cppm` and `runtime/rpc/tests/integration/backend_service_source_map_tests.cppm`. These were not edited as part of this investigation and were left untouched. The frontend checkout remained clean.

## Validation

- Source inspection covered the formatter and polling behavior, RPC DTO serialization/contracts, queue claim/completion/failure/yield/restart transitions, run-history timestamps, and per-claim dispatcher spans.
- `runtime\rpc\rpc-agent.bat discover` — completed successfully; reported `No ReCode runtime RPC instances were discovered.` This prevents live inspection of the two screenshot rows.
- Existing frontend viewer test inspection found a `Runtime 1s` presentation assertion in [taskQueueViewer.test.tsx](../../re-vscode/webview/tests/taskQueueViewer.test.tsx#L417); it verifies short-difference formatting, not active-duration semantics across retries, yields, pauses, failed tasks, or successor runs.
- No builds or tests were run. This was a read-only investigation, not an implementation request; no behavioral change was made to validate.

## Performance and Process Reflection

- Total wall-clock duration: approximately 8 minutes (21:25:53–21:34 UTC, from the session clock).
- Time split, estimated from the work sequence: approximately 7 minutes 20 seconds for investigation, 30 seconds creating/updating this report, about 10 seconds in command/tool waiting, and 0 seconds building or testing.
- Validation command durations: `rpc-agent.bat discover` completed in under one second. Source searches completed in under one second per batch except the final combined status/search batch at 10.5 seconds. No test or build command was run.
- Search commands were rerun only after checkout-relative path mistakes; no source was edited, so a broad validation suite would not have been useful. No parallel-agent or worktree conflicts occurred.
- For a similar investigation, starting with a narrowly scoped search in both known checkout roots would avoid the wrong-root `rg` calls. A live RPC session plus a task trace would be needed to attribute the two specific 83-second spans.

## Final Outcome

- The current `Runtime` value is a lifecycle wall-clock interval, not actual cumulative worker execution time. Its arithmetic is correct for the stored timestamps, but the label and behavior do not satisfy the user's intended meaning of task work time. It can include retry/yield/pause intervals, can span successor logical runs on a stable task row, and can continue increasing for some non-running or failed states.
- The exact source of the 1m 23s shown for #1082 and #1081 is not confirmed because no live backend instance or corresponding trace was available. Their three attempts are consistent with the lifecycle-span explanation but do not prove how much time was spent executing.
- No implementation was requested or made. A later implementation should persist monotonic cumulative handler duration per logical run through the backend/RPC contract and display that value separately from lifecycle elapsed time; older rows lack enough data for reliable backfill.
