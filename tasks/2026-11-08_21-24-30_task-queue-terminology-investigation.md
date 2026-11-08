# Task Queue Terminology Investigation

## Task Statement

Investigate the meaning and origin of the task queue UI's `Attempts` value and coordinator progress values such as `6 / 7`, and assess whether the current wording is misleading and could be renamed. Do not change application code. Explain the findings plainly and identify any terminology improvement that would clarify retries versus coordinator work progress.

The user attached a screenshot of the ReCode Task Queue. It shows `Attempts` values including 8 for `Refresh changed source dependencies` and 3 for `Regenerate source file`, plus coordinator progress rows such as `6 / 7`, `10 / 10`, and `9 / 10` beneath completed task states.

## Execution Timeline

- 2026-11-08 21:24:30 UTC — Started read-only investigation and created this report before inspecting the implementation.
- 2026-11-08 21:28 UTC — Traced the displayed count from SQLite claim/yield transitions through RPC fields to both history-table labels. Confirmed that coordinator progress combines function tasks and source-file tasks, and that terminal child errors count as processed work.

## Implementation Details

No application code was changed. The UI's `Attempts` cell reads `TaskQueueTask.attemptCount` in [`TaskQueueViewer.tsx`](../../re-vscode/webview/src/components/TaskQueueViewer.tsx#L646); the same label is used for each logical run in the task details panel. The backend increments both task and run attempt counters on every worker claim in [`sqlite_task_queue.cppm`](../runtime/task_queue/sqlite_task_queue.cppm#L976). A `source_refresh` coordinator deliberately persists a bounded step and releases its lease in [`project_session.cppm`](../runtime/project/project_session.cppm#L5071); when it is claimed again, the counter increments again. Therefore coordinator values such as 8 are worker claims/execution slices, not eight failures or eight user retries. Explicit task restarts reset the task-row counter for the new run, while the run history preserves the per-run counter.

The impact-coordinator progress value is computed as `(completed functions + completed source files) / (discovered functions + discovered source files)` in [`project_session.cppm`](../runtime/project/project_session.cppm#L5074). A unit is either a function decompilation task or one distinct physical source-file regeneration task. The coordinator advances this count after each child reaches a terminal state: successful, failed, cancelled, or superseded. Thus the numerator means “work items that reached a result,” not “successful outputs.” The UI currently shows only the ratio, while its hover title says “work items processed”; it does not show that definition inline. The project-wide all-functions coordinator uses a separate progress contract that counts functions only.

The parent coordinator can have queue status `completed` while its result is partial: the handler returns `source_refresh_partial` as a normal terminal result when it detects errors or incomplete coverage. In that case, `COMPLETED` means the coordinator finished its pass, not that every child succeeded. The task details/run history carries the result key and last error, but the task-history row does not surface the partial result inline.

Recommended terminology if the user later authorizes a UI change:

- Rename `Attempts` to **Worker claims** (or a plainer **Worker pickups**) and add a tooltip explaining that a coordinator yields between batches, so multiple claims do not necessarily indicate failure. Apply the same label in the task row and run-history table.
- Label the ratio **work items** and explain that it includes function tasks and source-file tasks. Say “reached a result” or “processed,” not “completed successfully,” because terminal failures also advance it.
- Consider displaying partial coordinator outcomes as **Finished with issues** or **Partial** instead of plain `COMPLETED`, based on the stored result key.

The screenshot's `#1083` row shows a completed coordinator with `6 / 7`. From source semantics, one cannot infer that one child failed: terminal failures also count as processed. A successful final pass would ordinarily settle all discovered work items, so the ratio remaining at 6/7 is not explained by the word “Attempts” or by a failed child alone. The screenshot does not expose that task run's result key/error, so the exact reason for this particular numerator cannot be established from the image; it may reflect a partial/stale progress snapshot or a tracking mismatch and would need that row's run details to distinguish.

## Problems and Resolutions

- The UI label `Attempts` suggests retry count, but storage increments it at claim time. For yielding coordinators, normal continuation causes additional increments. Resolved the semantic ambiguity by tracing the claim and yield paths and documenting the accurate meaning as worker claims.
- A completed parent row can hide partial child outcomes because task lifecycle status and task result key are separate. Documented that `COMPLETED` is not a guarantee of all-success and that the screenshot alone cannot explain its 6/7 ratio.

## Validation

- Read-only source searches and targeted file inspection in the backend and frontend confirmed field plumbing and counter transitions. No code was changed, so tests/builds were not run.

## Performance and Process Reflection

Wall-clock investigation time was about 4 minutes (21:24:30–21:28:29 UTC). Time was spent tracing the SQLite task claim/yield lifecycle, coordinator counters, RPC serialization, and the React task-history rendering. No builds or tests were run, as this was a read-only investigation. The main efficiency improvement for a future UI terminology change would be to keep the backend field names and wire format unchanged while updating the two presentation labels and adding an explanatory tooltip.

## Final Outcome

The `Attempts` value counts worker claims, not just failure retries; coordinator claims repeat on normal bounded-step yields. `6 / 7` is impact-coordinator progress across function and source-file work items, and includes terminal errors in its numerator. The screenshot's exact shortfall cannot be diagnosed without that row's run result details. No application code was modified. Suggested UI terminology is documented above for a separately authorized follow-up.
