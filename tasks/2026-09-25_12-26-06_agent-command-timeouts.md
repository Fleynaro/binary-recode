# Agent Command Timeout Guidance

## Task Statement

Update the agent rules in both the backend and frontend projects to require agents to bound potentially long-running synchronous commands with an explicit timeout, or run long work asynchronously and check its progress at controlled intervals. The guidance must prevent agents from waiting indefinitely on commands that hang. Keep the change focused and preserve existing project rules.

## Execution Timeline

- 2026-09-25 12:26:06 UTC: Began task; inspected repository rule-file locations, task-report directory, and backend working-tree status.
- 2026-09-25 12:26 UTC: Located the paired frontend checkout with `scripts/show_project_paths.bat`; inspected `AGENTS.md` in both repositories and confirmed pre-existing unrelated modifications.
- 2026-09-25 12:26 UTC: Added command-timeout guidance to both rule files, covering explicit finite synchronous timeouts and bounded asynchronous monitoring with deadlines.
- 2026-09-25 12:27:00 UTC: Reviewed both diffs and repository statuses; both focused whitespace checks passed.

## Implementation Details

- Added a `Command Timeouts` section to backend [`AGENTS.md`](../AGENTS.md).
- Added equivalent command-execution guidance to frontend [`AGENTS.md`](../../re-vscode/AGENTS.md), adjacent to `Testing Strategy`.
- The rules require finite timeouts for long synchronous work. Work exceeding synchronous limits must run asynchronously under an overall deadline, with status/log checks at bounded intervals and finite sleeps; unbounded polling is prohibited, and over-deadline work must be stopped and reported.
- Created this execution report at [`tasks/2026-09-25_12-26-06_agent-command-timeouts.md`](2026-09-25_12-26-06_agent-command-timeouts.md).

## Problems and Resolutions

- The backend worktree already contains unrelated user changes, including modifications to `AGENTS.md` and runtime RPC files. Preserve them and make only a focused addition to the existing agent rules.

## Validation

- `git status --short` in `C:\RE\re` and `C:\RE\re-vscode`: confirmed unrelated pre-existing changes; only the intended rules and this report were added for this task.
- `git diff -- AGENTS.md` in both repositories: manually reviewed the focused additions. The backend diff also shows pre-existing user changes to `AGENTS.md`; those were preserved.
- `git diff --check -- AGENTS.md` in `C:\RE\re`: passed; Git printed its existing LF-to-CRLF working-copy warning.
- `git diff --check -- AGENTS.md` in `C:\RE\re-vscode`: passed with no output.
- No build or test suite was run because only agent documentation changed.
- A supplementary time-capture command, `Get-Date -AsUTC -Format 'yyyy-MM-dd HH:mm:ss'`, failed immediately because Windows PowerShell 5.1 does not support `-AsUTC`; retried successfully using `[DateTime]::UtcNow.ToString('yyyy-MM-dd HH:mm:ss')`. This did not affect implementation or validation.

## Performance and Process Reflection

- Total wall-clock duration: approximately 54 seconds (2026-09-25 12:26:06 to 12:27:00 UTC).
- Time spent investigating: approximately 25 seconds; editing: approximately 10 seconds; diff/status/whitespace validation and reporting: approximately 19 seconds. Build and test time: 0 seconds. Waiting time: 0 seconds.
- Each focused `git diff --check -- AGENTS.md` command ran once and passed. No behavior tests or builds were applicable to documentation-only changes.
- One command retry was needed for UTC time capture: unsupported `Get-Date -AsUTC` failed in under one second; the .NET `DateTime.UtcNow` replacement succeeded. No time was lost to setup or environment delays.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation work.
- The authoritative path script avoided guessing the paired frontend checkout; no further process changes are indicated for this small change.

## Final Outcome

- Both backend and frontend agent rules now prohibit potentially unbounded synchronous commands and require asynchronous deadline-based monitoring when necessary.
- Existing user changes were preserved. No executable behavior changed, and no tests/builds were needed; focused diff and whitespace checks passed.
- No follow-up work or known risks remain.
