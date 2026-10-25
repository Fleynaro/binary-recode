# Migration Progress Streaming and Completion Fix

## Task Statement

Fix project migration completion and progress presentation. The user reports that the migration progress dialog appears only after migration finishes, although it should open immediately in the current view and show progress while work is running, with usable scrollbars for the entity ledger. The final dialog also reports `Malformed response for project/migrate: required fields are missing` after migration has completed. Trace the RPC result and progress notification paths, correct the underlying issues, add focused regression coverage, run relevant validation, and launch the integrated real-backend ready session after frontend changes.

The user attached a screenshot showing a `Migration did not finish` dialog at 100%, the error `Malformed response for project/migrate: required fields are missing`, a populated entity ledger labeled `25 types`, and a visible vertical scrollbar. The screenshot demonstrates that migration work and per-entity counts completed before the final response was rejected. The user additionally states that the dialog opens only at the end and requests that it appear during migration in the current view with scrollbars visible.

## Execution Timeline

- 2026-10-21 01:53 UTC — Started follow-up investigation in the paired `ghidra-migration` worktrees; confirmed prior GZF migration and selector-fix changes remain uncommitted.
- 2026-10-21 01:53 UTC — Confirmed the extension-host `assertRpcResult` switch has no `project/migrate` case, while the Webview already validates the declared final-result schema. The successful native response is rejected by the host as malformed.
- 2026-10-21 01:53 UTC — Traced delayed progress UI to the closed-project loading guard: migration sets `isLoadingWorkspace` while awaiting RPC, and that guard returned a loading-only view without rendering the migration dialog. Backend progress notifications were already routed into the store; the modal was simply unmounted during the request.
- 2026-10-21 01:54 UTC — Added the extension-host migration result validator, mounted the progress dialog through the loading branch, and made the ledger keyboard-scrollable with a persistent vertical scrollbar.
- 2026-10-21 01:54 UTC — Extension tests (17/17) and both frontend typechecks passed. The first targeted UI test failed before exercising progress because its textbox query used an exact label that includes additional label text; corrected the test to use the stable input placeholder.
- 2026-10-21 01:57 UTC — Corrected the test locator and reran the streaming UI test successfully (1 passed). It verifies the pending request keeps the dialog visible, intermediate progress updates render before completion, and the ledger's computed vertical overflow is `scroll`.
- 2026-10-21 01:57 UTC — `pnpm run dev:extension:real:ready` completed successfully. It built the frontend, reused the unchanged real backend build, packaged the extension, prepared the ready workspace, and launched the Extension Development Host.
- 2026-10-21 01:57 UTC — Reviewed the focused diff and passed `git diff --check` for every changed implementation and test file.

## Implementation Details

- The backend's successful `project/migrate` response contains `project`, `manifest`, and `storage`, matching the shared contract and Webview validator. The extension host omitted its matching schema branch.
- Migration progress notifications are already validated, delivered to the active Webview, and retained in the workspace store while the RPC is pending. The dialog was hidden because `WorkspaceGate` short-circuited to `LoadingProject` while `isLoadingWorkspace` was true.
- The entity ledger now has an explicit keyboard-focusable vertical scroll container with a persistent scrollbar.

## Problems and Resolutions

- The extension-host validator had no `project/migrate` branch, causing a successfully completed import to report `Malformed response for project/migrate: required fields are missing`. Add full nested validation for the final project descriptor, manifest, entity rows, and storage sizes.
- The loading guard skipped `renderMigrationDialog()` while migration was active, unmounting the progress surface until the RPC completed. Preserve the dialog in that branch and cover a deliberately pending RPC in a UI test.

## Validation

- `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts` — passed once, 17/17 tests; command wall time 14.24 s, test-runner duration 13.08 s.
- `pnpm --filter recode-vscode typecheck` — passed once in 4.76 s.
- `pnpm --filter @recode/webview typecheck` — passed once in 9.72 s.
- Extension tests, both typechecks, and the first UI test attempt ran concurrently; the batch completed in 14.42 s.
- First UI test command failed before reaching progress assertions because its exact textbox query omitted the rest of the accessible label (Vitest duration 7.05 s; command duration about 8.60 s). This was a test-query failure, not an implementation failure; the stable placeholder locator resolved it.
- `pnpm --filter @recode/webview exec vitest run tests/ui.test.tsx -t "shows streaming migration progress before the import request completes"` — passed, 1 selected test (33 skipped); command wall time 4.66 s, Vitest duration 3.60 s.
- `pnpm run dev:extension:real:ready` — exited 0 in 27.38 s; frontend build succeeded, backend build was reused because native sources were unchanged, extension packaging completed, and VS Code Extension Development Host started in ready mode.
- `git diff --check -- extension/src/backendClient.ts extension/tests/backendClient.test.ts webview/src/components/WorkspaceGate.tsx webview/src/components/MigrationProgressDialog.css webview/tests/ui.test.tsx` — passed.

## Performance and Process Reflection

- Total wall-clock duration: about 4 minutes 59 seconds from 2026-10-21 01:53:07 UTC through final review at 01:58:06 UTC.
- Investigation and editing: about 4 minutes 12 seconds combined, estimated by subtracting recorded validation/build and diff-check waits from total duration; the individual split was not measured.
- Validation/build waits: about 47 seconds combined. This includes the 14.42-second initial parallel validation batch, 4.66-second passing UI rerun, 27.38-second integrated build/launch, and under one second for diff review. The ready workflow spent about 14 seconds installing 85 packaging dependencies.
- The real RPC backend was reused as unchanged; no native rebuild or backend tests were necessary for this frontend-boundary fix. One UI-test rerun was needed to correct its input locator; there were no operational retries, environment failures, parallel-worktree conflicts, or duplicated implementation work.
- No parallel agents were used.
- Focused backend-client and streaming UI tests were used because the defect is at those boundaries; full frontend test suites and unrelated native suites were intentionally skipped. The required ready command built all frontend bundles and verified real-backend integration startup.
- The frontend build emitted Vite's existing advisory that the main bundle exceeds 500 kB, and npm reported existing `msvs_version`/OpenTelemetry deprecation warnings. Packaging and launch still succeeded.

## Final Outcome

- Complete. Successful `project/migrate` results now pass extension validation, the progress dialog remains visible while the import RPC is pending, intermediate updates appear during that request, and the ledger has an explicit accessible vertical scrollbar. Focused tests and typechecks pass, and the real ready-mode Extension Development Host launched successfully.
- No code-level follow-up remains. Build warnings were non-blocking.
