---
description: "Verify both main checkouts contain the current worktree changes, then remove the paired worktree safely."
---

# Remove Current Worktree

Safely remove the current paired backend/frontend agent worktree only after proving that its committed work is already integrated into both primary `main` checkouts.

## Procedure

1. Determine the current backend checkout path and branch with `git rev-parse --show-toplevel` and `git branch --show-current`.
2. Refuse to continue unless the current checkout is a script-managed backend worktree at `<workspace-root>\worktrees\<worktree-name>\binary-recode`, its branch is exactly `agent/<worktree-name>`, and the sibling frontend checkout exists at `<workspace-root>\worktrees\<worktree-name>\binary-recode-vscode`.
3. Derive the primary checkouts as `<workspace-root>\binary-recode` and `<workspace-root>\binary-recode-vscode`. Refuse to continue if either repository or either `main` branch is unavailable.
4. Before comparing history, require clean working trees in all four checkouts: current backend, current frontend, primary backend, and primary frontend. Use `git status --porcelain`; any output is a blocker because uncommitted changes cannot be proven safe to remove.
5. Verify independently in both repositories that `agent/<worktree-name>` is fully integrated into `main` by running `git merge-base --is-ancestor agent/<worktree-name> main`. Also report the exact branch tips with `git rev-parse` for the audit trail. If either check fails, stop and do not remove anything.
6. Only after every check succeeds, run the required removal script from the current repository:

   ```powershell
   cmd /c call "scripts\remove_agent_worktree.bat" "<worktree-name>"
   ```

7. Treat any non-zero exit code as a failed removal. Do not manually delete directories, branches, or worktrees as a fallback. Report the backend/frontend paths, branch tip checks, script output, and exit code.

## Safety Rules

- Never run the removal script before all checks pass.
- Never infer that work is merged from matching file contents, a clean status alone, or a pull request state; require the ancestry check in both repositories.
- Never operate on a `main` checkout or an unmanaged directory.
- If a check is ambiguous or a command fails, stop without modifying either worktree and explain the remediation.
