# Task: Investigate Missing Status Bar Actions

## Task Statement

Investigate why the VS Code status bar no longer shows the task queue and “Decompile All Functions” after launching `dev:extension:real:migration`. Determine whether the actions still exist in the code and whether a commit removed or changed them. This is investigation only; do not modify application code.

The user attached a screenshot of a VS Code window with a functions tree at the left, a listing view at the right, and the bottom status bar showing `ReCode: Ready`. A red arrow points to the status bar area where the user expects the task queue and decompile action.

## Execution Timeline

- 2026-11-07 18:30:47 UTC — Began read-only investigation from `C:\RE\re` and located the paired frontend checkout at `C:\RE\re-vscode`. Both checkouts were on `main` with no pre-existing tracked changes.
- 18:31 UTC (approx.) — Searched the extension manifest and source. Confirmed both commands and both status bar items remain implemented.
- 18:32 UTC (approx.) — Inspected visibility conditions and Git history. Found commit `6a7fcb3` (`fix(extension): defer task queue polling until project opens`, 2026-11-06) added a project-open gate around status polling.
- 18:33 UTC (approx.) — Traced migration launch and completion: migration opens an empty destination, initial project reconciliation sees no project, then `project/migrate` updates the UI/project state without re-enabling the gated queue poll.
- 2026-11-07 18:34:34 UTC — Rechecked both checkout statuses and recorded the current frontend HEAD (`e7405e3`).
- 2026-11-07 18:35:53 UTC — Completed and updated this report.

## Implementation Details

- No application source, tests, or configuration were changed. This report is the only task artifact.
- The commands still exist in [`extension/package.json`](../../re-vscode/extension/package.json#L341) and are registered in [`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts#L2825). `ReCode: Show Task Queue` remains a Command Palette entry guarded by `recode.backendReady`.
- The extension creates a Task Queue status item and a project-decompilation status item in [`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts#L1550). Their visibility is intentionally conditional: Task Queue is hidden when active task count is zero; project decompilation is hidden unless a coordinator is active or indexed work reports pending functions.
- Commit `6a7fcb3` added `taskQueueStatusReadyForProject`. The 5-second poll returns without querying `taskQueue/status` unless this flag is true. The flag is set only at the end of `reconcileWorkspace`, after `project/status` confirms an open project.
- `dev:extension:real:migration` starts with an empty destination, as implemented by [`tools/launch-real-extension.mjs`](../../re-vscode/tools/launch-real-extension.mjs#L49) and `prepareMigrationWorkspace` at line 150. Initial reconciliation therefore has no project marker and calls `project/close`.
- Later, the webview runs `project/migrate` in [`webview/src/state/store.ts`](../../re-vscode/webview/src/state/store.ts#L974). The extension's `synchronizeProjectStateAfterWrite` refreshes project context and generated files for that write, but does not set `taskQueueStatusReadyForProject` or request a queue refresh ([`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts#L3495)). Thus the migration window remains ineligible for status polling after the project is imported. This is the likely migration-specific regression introduced by `6a7fcb3`.
- The screenshot's `ReCode: Ready` item is separate from the hidden queue/decompilation items. The backend-ready state alone does not pass the new project-open gate.

## Problems and Resolutions

- An initial search included a nonexistent frontend-root `src` directory; corrected it to search `extension` and `webview`.
- One exploratory `rg` invocation used a PowerShell wildcard path that `rg` did not accept, and one source read guessed `globalSearch.ts` instead of the actual `globalSearchView.ts`. Follow-up searches used the directory and correct filename; neither affected the investigation.
- No unresolved repository-access or environment issues remain. The running VS Code instance and its live RPC/log state were not inspected, so runtime-specific state such as whether any pending functions remain is not confirmed.

## Validation

- Read-only searches confirmed manifest declarations and implementation: `rg -n -i "task.?queue|decompile all|decompileAll|decompile_all|decompile-all|status.?bar" extension webview package.json .vscode scripts`.
- Inspected status item creation, hide/show branches, and project-ready flag references in `extension/src/extension.ts`.
- Inspected history and the regression commit: `git log --all --date=short --format='%h %ad %s' -S 'taskQueueStatusItem' -- extension/src/extension.ts` and `git show 6a7fcb3 -- extension/src/extension.ts extension/src/README.md`.
- Traced migration setup and completion through `tools/launch-real-extension.mjs`, `webview/src/state/store.ts`, and `extension/src/extension.ts`.
- Both checkout status checks were clean except for this untracked report in `C:\RE\re`.
- No tests or builds were run: the request was investigation only and no code changed. Runtime UI/RPC validation was not performed.

## Performance and Process Reflection

- Total wall-clock duration: approximately 5 minutes 6 seconds (18:30:47–18:35:53 UTC).
- Investigation and source/history reading: approximately 4 minutes. Report writing and final status check: approximately 1 minute. Individual command groups completed in under one second; most elapsed time was source and history inspection.
- Editing application code: 0 seconds. Builds: 0 runs, 0 seconds. Tests: 0 runs, 0 seconds. Waiting on external processes: 0 seconds. Agent/worktree conflicts or duplicated work: none.
- Three exploratory path mistakes were corrected. Their exact individual durations were not retained; each command group completed in under one second according to the tool interaction cadence. Focused source and Git history checks were sufficient for this read-only task.
- A similar investigation could be faster by starting with the frontend repo layout (`extension/`, `webview/`) and searching `git log -S` after locating the current visibility gate.

## Final Outcome

- Neither action was removed. `ReCode: Show Task Queue` and `ReCode: Decompile All Internal Functions` remain declared and registered.
- The likely migration-specific cause is commit `6a7fcb3` from 2026-11-06: status polling is gated on a project-open reconciliation that happens before the empty migration destination becomes a project. The subsequent migration completion path does not clear or re-arm that gate, so both dynamic status items stay hidden in the migration session.
- Independently, both items are normally hidden when there is no active queue work and no pending function decompilation. The queue command remains available from the Command Palette when the backend is ready.
- No fix was made, per request. A live run would be needed to confirm the status DTO values and verify the diagnosis against the user's specific migration session.


