# Task: Make backend tidy read-only by default

## Task Statement

Change the backend `tidy.bat` so it runs clang-tidy in check-only mode by default and applies fixes only when `--fix` is explicitly passed. Update `AGENTS.md` to instruct agents to run check-only mode and never run fix mode unless the user specifically requests it.

## Execution Timeline

- 2026-10-07 20:16:57 UTC — Started by inspecting the current backend tidy script and its agent guidance.
- 2026-10-07 20:17 UTC — Changed the default branch to check-only and documented explicit fix authorization in `AGENTS.md`.
- 2026-10-07 20:17:38 UTC — Inspected the diff and completed usage-path, static branch, and whitespace checks.

## Implementation Details

- Updated [tidy.bat](../tidy.bat) so `FIX_MODE` starts disabled. `tidy.bat` and `tidy.bat <mode>` now run clang-tidy without `-fix`; `tidy.bat --fix` and `tidy.bat <mode> --fix` explicitly enable fixes. `--check` remains accepted as a read-only spelling.
- Updated [AGENTS.md](../AGENTS.md) to direct agents to check-only usage and prohibit `--fix` unless the user specifically requests fixes.
- Added a short English script comment explaining the read-only default and explicit fix gate.

## Problems and Resolutions

- No implementation problems encountered.
- The working tree already contained a modification to `runtime/rpc/service/source/tree.cppm`; it was left untouched.

## Validation

- `cmd /c tidy.bat invalid` — printed the updated usage and exited with code 2 as expected for an invalid mode; this checks the batch usage path without invoking clang-tidy.
- PowerShell static assertions — passed; confirmed `FIX_MODE` defaults to `0`, `--fix` sets it, and the `-fix` command occurs only in the explicit fix-mode branch.
- `git diff --check` — passed. Git emitted its existing LF-to-CRLF working-copy warning for `AGENTS.md`.
- No build, clang-tidy run, or tests were performed; this was a batch-script control-flow and instruction update, and running the full default clang-tidy pass was unnecessary to validate the argument gate.

## Performance and Process Reflection

- Total wall-clock duration: approximately 41 seconds, from 2026-10-07 20:16:57 UTC to 20:17:38 UTC.
- Investigation: approximately 10 seconds. Editing: approximately 20 seconds. Validation: approximately 10 seconds. Build/test time and waiting: 0 seconds.
- Validation commands were each run once: usage-path invocation, static argument/branch assertions, and `git diff --check`. The full clang-tidy check was intentionally skipped because the change only controls its existing invocation flags; the explicit `-fix` gate was verified statically.
- No retries, setup delays, parallel-worktree conflicts, or duplicated work.
- For similar wrapper changes, a focused invalid-mode invocation plus static verification of the guarded command provides fast feedback without scanning the entire source tree.

## Final Outcome

- The backend tidy wrapper is read-only by default. Fixes require `--fix`, and agent guidance reserves that mode for explicit user requests.
- No follow-up work remains for this request.
