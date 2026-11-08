# Task: Restore Migration Status Bar Actions

## Task Statement

Fix the VS Code extension so the Task Queue and “Decompile All Functions” status bar controls appear in `dev:extension:real:migration`, as they already do in `dev:extension:real:ready`. Preserve ready-profile behavior. The user asked for an implementation fix.

The user attached a comparison screenshot showing the bottom VS Code status bar with `ReCode: Analysis complete`, `Queue: 155 active`, and `Decompiling 0 / 0`; the user says these controls are present in the ready profile but absent in the migration profile.

## Execution Timeline

- 2026-11-08 10:35:26 UTC — Began implementation investigation. Both backend and frontend checkouts initially reported clean working trees.
- 10:36 UTC (approx.) — Located the queue readiness gate in the frontend extension. The migration launcher starts with an empty destination, so initial workspace reconciliation closes the project before the later `project/migrate` write.
- 10:38 UTC (approx.) — Added lifecycle-write reconciliation so project create/migrate/close completion updates the queue polling gate from the returned project status and refreshes or hides the native status items. Added a focused readiness helper and unit test.
- 10:39–10:41 UTC (approx.) — Ran focused tests and typecheck. The first Prettier check found formatting in the new test; applied Prettier and reran checks successfully.
- 10:41 UTC (approx.) — Ran `pnpm run dev:extension:real:migration`. Frontend build and packaging succeeded, the existing real backend build was reused, and the migration Extension Development Host launched.
- 10:44 UTC (approx.) — Reviewed the final source diff and confirmed `git diff --check` was clean.
- 10:46 UTC (approx.) — Re-ran focused tests, typecheck, ESLint, formatting, and final status checks; completed this report.

## Implementation Details

- [`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts) now uses the project-state reconciliation result for `project/create`, `project/migrate`, and `project/close` writes to update `taskQueueStatusReadyForProject`. Once a create or migration reports an open project and the backend is ready, it immediately requests a fresh queue snapshot. A closed or unavailable project keeps both items hidden. This covers migration, where the initial empty-folder reconciliation cannot enable polling.
- [`extension/src/taskQueueStatusPresentation.ts`](../../re-vscode/extension/src/taskQueueStatusPresentation.ts) now owns the pure predicate that requires both an open project and a ready backend before queue polling.
- [`extension/tests/taskQueueStatusPresentation.test.ts`](../../re-vscode/extension/tests/taskQueueStatusPresentation.test.ts) covers the open/ready, closed/ready, and open/not-ready cases.
- [`extension/src/README.md`](../../re-vscode/extension/src/README.md) documents that create and migration lifecycle reconciliation can re-enable queue polling.
- Ready-profile startup continues to use the same readiness predicate from its normal workspace reconciliation. Existing rules still hide the queue item when there is no active queue work and hide project decompilation when no functions remain pending.

## Problems and Resolutions

- An initial `rg` search ran from the backend checkout with frontend-relative paths, and another used a PowerShell wildcard path that `rg` rejected. Corrected the working directory and searched the frontend directories directly.
- An initial test-path search guessed `extension/tests/extensionHost.test.ts`; the actual VS Code host test is under `extension/test/`. This did not affect the implementation.
- One `apply_patch` attempt did not match the current function comment after an intermediate refinement. Inspected the exact source context, applied a smaller patch, then kept the version already compiled and launched for the migration profile.
- The first Prettier check failed only because the new test import needed formatting. Ran Prettier on that test and all subsequent format checks passed.
- Focused ESLint took about 31.9 seconds: it returned a running session at the 30-second command limit and completed successfully after one wait. No lint diagnostics were emitted.
- The Vite production build reported an existing large-chunk advisory for the main application bundle; the build completed successfully.
- No unresolved code or environment issues remain. The migration window was launched, but its status bar was not independently inspected through UI automation.

## Validation

- `pnpm --filter recode-vscode exec tsx --test tests/taskQueueStatusPresentation.test.ts` — run 4 times; all 4 tests passed on every run. Reported test durations were approximately 750 ms, 225 ms, 181 ms, and 277 ms.
- `pnpm --filter recode-vscode typecheck` — run 4 times; all passed. Wall times were approximately 6.2 s, 2.5 s, 2.8 s, and 2.8 s.
- `pnpm exec eslint extension/src/extension.ts extension/src/taskQueueStatusPresentation.ts extension/tests/taskQueueStatusPresentation.test.ts` — run once; passed with no diagnostics in approximately 31.9 s.
- `pnpm exec prettier --check extension/src/extension.ts extension/src/taskQueueStatusPresentation.ts extension/tests/taskQueueStatusPresentation.test.ts extension/src/README.md` — initial check failed on the new test's import formatting; after `pnpm exec prettier --write extension/tests/taskQueueStatusPresentation.test.ts`, all subsequent checks passed.
- `pnpm run dev:extension:real:migration` — run once; exited successfully in 14.37 s. It built contracts, webview, and extension; reused the real backend binary because its sources were unchanged; packaged the extension and started the migration Extension Development Host.
- `git diff --check` — passed on final source changes. The frontend working tree contains only the four intended source/test/documentation edits; the backend working tree contains only this execution report.
- Disk space was checked before and after the build/launch. The C: volume reported about 3.17 GB free before and 9.98 GB after; no temporary build outputs were manually removed because the packaged extension is used by the launched profile.
- No full test suite or separate real-migration E2E suite was run; the focused unit test, typecheck, lint, production build, and required migration-profile launch provided feedback for this change.

## Performance and Process Reflection

- Total wall-clock duration: approximately 11 minutes 22 seconds, from 10:35:26 to 10:46:48 UTC.
- Estimated time allocation: about 2 minutes investigating the startup/migration lifecycle, about 3 minutes editing and reviewing source/docs/tests, and about 6 minutes running focused validation and the profile build/launch. These are estimates from the milestone timestamps.
- Tests: 4 focused runs, each under one second of test runtime. Repeated runs were used after formatting and final source cleanup; no broad suite was repeated.
- Typecheck: 4 focused runs, approximately 14.3 seconds total. ESLint: 1 run, approximately 31.9 seconds. Profile build/launch: 1 run, 14.37 seconds; the native backend compile was skipped through its unchanged-source reuse check.
- The initial formatting failure and path/search mistakes cost only a few seconds of tool time. ESLint consumed the longest wait; one wait completed it, with no polling loop. No parallel agents, worktree conflicts, rebases, or duplicated implementation occurred.
- A similar task would be faster by beginning in the paired frontend checkout and using `rg --files extension` before searching for tests; a more direct UI assertion would require adding a migration-profile automation hook for native status-bar item visibility.

## Final Outcome

- The migration lifecycle now re-arms queue polling after the imported project is confirmed open, allowing both status bar controls to render from the refreshed queue/work summary. Ready-profile readiness remains unchanged.
- The focused test, typecheck, lint, formatting checks, and migration-profile build/launch succeeded.
- The launched migration window was not inspected visually, so this report validates build and launch plus the readiness path in code/tests, not the rendered status bar in that specific window.
