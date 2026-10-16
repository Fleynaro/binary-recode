# Execution Report: Require the Ready Frontend Launch

## Task Statement

Update the backend and frontend `AGENTS.md` files to require agents who make frontend changes to run `pnpm run dev:extension:real:ready` from the frontend checkout after implementing the feature, running relevant tests, and confirming they pass. Explain that this command compiles the frontend and backend and opens the VS Code window, so the user does not need to start the frontend manually.

## Execution Timeline

- 2026-10-16 19:21:02 UTC - Began by locating both repositories' agent instructions and checking existing worktree changes.
- 2026-10-16 19:21 UTC - Added the completion requirement in both instruction files and reviewed the focused diff.

## Implementation Details

- Added a `Frontend Change Completion` section to the backend [AGENTS.md](../AGENTS.md), so backend-side guidance governs coordinated frontend work.
- Added a completion step under `Testing Requirements` in the frontend [AGENTS.md](../../re-vscode/AGENTS.md), next to the existing test workflow.
- Both instructions require reporting failures or inability to leave the launch running, preventing a false claim of successful startup.

## Problems and Resolutions

- Both repositories had unrelated modified files. The changes were limited to the two `AGENTS.md` files and this task report; existing work was left untouched.

## Validation

- Inspected the relevant sections in both instruction files and checked the resulting diff.
- No tests or build were run because this task changes agent documentation only.

## Performance and Process Reflection

- Total duration: approximately 1 minute; investigation and editing were completed in one focused pass.
- No builds, tests, waits, retries, parallel agents, or worktree operations were used. No validation command was repeated.
- The narrow documentation diff was appropriate; a faster similar task would not need broader validation.

## Final Outcome

- Both repositories now require agents to launch `pnpm run dev:extension:real:ready` after successful implementation and relevant tests for frontend changes, and to report launch failures honestly.
- No implementation or test changes were in scope. No known follow-up work remains.
