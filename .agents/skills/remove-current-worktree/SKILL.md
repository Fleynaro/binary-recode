---
name: remove-current-worktree
description: Safely remove the paired backend and frontend worktrees only after verifying clean state and integration into both primary main branches.
---


# Remove Current Worktree

Safely remove the paired backend/frontend agent worktree associated with the current task only after proving that its committed work is already integrated into both primary `main` checkouts.

## Procedure

1. Resolve the backend checkout belonging to the **currently executing task**, using the task/session/Agent Manager worktree context supplied to the agent as the authoritative source. Do not use `environment_details`, the command's process working directory, or the workspace root as the task checkout when task context identifies another path. If the task context provides a worktree ID, resolve it to its backend checkout path before running Git commands. Record the resolved path and source of the resolution.
2. Determine the resolved task checkout's branch with `git -C "<task-backend-checkout>" branch --show-current` (and its canonical path with `git -C "<task-backend-checkout>" rev-parse --show-toplevel`). If no task/worktree context is available, fall back to the process checkout only after explicitly stating that fallback; never silently treat the primary checkout as the current task worktree.
3. Refuse to continue unless the resolved checkout is a script-managed backend worktree at `<workspace-root>\wt\<worktree-name>\re`, its branch is exactly `re/<worktree-name>`, and the sibling frontend checkout exists at `<workspace-root>\wt\<worktree-name>\re-vscode`.
4. Derive the primary checkouts as `<workspace-root>\re` and `<workspace-root>\re-vscode`. Refuse to continue if either repository or either `main` branch is unavailable.
5. Before comparing history, require clean working trees in all four checkouts: task backend, task frontend, primary backend, and primary frontend. Use `git -C "<path>" status --porcelain`; any output is a blocker because uncommitted changes cannot be proven safe to remove.
6. Verify independently in the backend and frontend repositories that `re/<worktree-name>` and `re-vscode/<worktree-name>` respectively are fully integrated into `main` by running `git -C "<path>" merge-base --is-ancestor <branch> main`. Also report the exact branch tips with `git -C "<path>" rev-parse` for the audit trail. If either check fails, stop and do not remove anything.
7. Only after every check succeeds, run the required removal script from the repository containing the command:

   ```powershell
   cmd /c call "scripts\remove_agent_worktree.bat" "<worktree-name>"
   ```

8. Treat any non-zero exit code as a failed removal. Do not manually delete directories, branches, or worktrees as a fallback. Report the task-context source, resolved backend/frontend paths, branch tip checks, script output, and exit code.

## Safety Rules

- Never run the removal script before all checks pass.
- The current task/session worktree context takes precedence over the process working directory. A primary checkout shown by the environment is not evidence that the task ran there.
- Never infer that work is merged from matching file contents, a clean status alone, or a pull request state; require the ancestry check in both repositories.
- Never operate on a `main` checkout or an unmanaged directory.
- If a check is ambiguous or a command fails, stop without modifying either worktree and explain the remediation.

