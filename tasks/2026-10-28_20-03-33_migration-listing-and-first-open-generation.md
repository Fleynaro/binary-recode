# Execution Report: Reuse the Migrated Listing and Open Queued Sources Reliably

## Task Statement

After project migration, make the normal Code/Data Listing open and remain usable without creating a second listing tab. Investigate whether the migration lifecycle panel titled `ReCode Project` is being treated as a separate Listing from the standard `ReCode Listing`, and route navigation through the correct existing view. Also fix the first click on a function from Listing, which currently fails with `The selected function <id> was queued without a generated source path.` even though a second click succeeds. Ensure the selected function can be queued, its generated source path is resolved safely, and the source opens once it has been materialized. Keep large-project paths bounded, preserve focused testing, and do not run E2E.

The user attached a screenshot showing a `ReCode Project` tab and a separate `ReCode Listing` tab, with the Listing open beside `FUN_140001000.cpp`. The user reports that migrated projects show the Listing under `ReCode Project`, and that the first function-open click reports that the queued function has no generated source path while a second click succeeds.

## Execution Timeline

- 2026-10-28 20:03:33 UTC: Began investigating the two panel identities and first-click failure.
- 20:03-20:05 UTC: Located the separate listing-mode lifecycle panel and the generated-source open path that depends on `this.tree?.rootPath`; confirmed the refresh RPC returns canonical relative source paths even when the function is only queued.
- 20:05-20:11 UTC: Confirmed the `ReCode Project` tab is the migration-owned lifecycle Webview rendered in Listing mode, separate from `AnalysisPanelProvider`'s standalone Listing. Implemented primary-listing routing for source highlights, CodeLens, sidebar open, and Global Search navigation. Added a project-root fallback to resolve the queued function path before the source tree arrives.
- 20:11-20:14 UTC: Added regression coverage, fixed type/lint issues from the first check, passed focused tests and extension typecheck/ESLint, then built and launched `dev:extension:real:ready`.
- 20:15 UTC: Finalized the report and rechecked the worktrees.

## Implementation Details

The migration lifecycle Webview now takes the standard `ReCode Listing` title after it switches to Listing mode. `GlobalSearchViewProvider` reuses that Webview for explicit Listing open, source-instruction highlights, CodeLens `Show Listing`, and Global Search address navigation. If the lifecycle Listing is already present, the duplicate standalone Listing panel is closed so navigation does not create a second listing. Pending selection/navigation messages are held until the Webview readiness handshake completes.

`GeneratedSourceController` now receives the verified project root synchronously at the start of workspace reconciliation, before awaiting `workspace/initialize`. When a selected internal function is queued before `source/tree` is populated, the returned `functions/...cpp` path resolves against `<project>/recode`. Once the canonical source tree is available, its root takes precedence. The path helper rejects missing paths and traversal outside the generated `functions/` directory. Existing bounded filesystem polling still waits for the queued `.cpp` to appear before opening it.

Relevant source areas:

- [globalSearchView.ts](../../re-vscode/extension/src/globalSearchView.ts) owns the project lifecycle Webview, including the migration-completion Listing mode.
- [analysisPanels.ts](../../re-vscode/extension/src/analysisPanels.ts) owns the standalone `ReCode Listing` panel.
- [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts) opens a function selected from a Listing and currently requires a loaded generated-source tree to resolve its absolute path.
- Backend `source/refreshEntity` in [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) returns the selected function's canonical `functions/...cpp` relative path in `invalidatedFiles` after queue admission.

The focused path helper and tests are in [functionSourceReadiness.ts](../../re-vscode/extension/src/functionSourceReadiness.ts) and [functionSourceReadiness.test.ts](../../re-vscode/extension/tests/functionSourceReadiness.test.ts).

## Problems and Resolutions

### Duplicate Listing panel identity

- **Symptom:** A migrated project can have a lifecycle Webview titled `ReCode Project` rendering Listing mode, while CodeLens/navigation opens a separate standard panel titled `ReCode Listing`.
- **Root cause:** Migration reuses the `GlobalSearchViewProvider` project panel and switches its Webview mode to `listing`. The standalone Listing is separately managed and cached by `AnalysisPanelProvider`, so its existing-panel lookup cannot see the lifecycle Webview.
- **Resolution:** Treat the migration-owned Webview as the canonical Listing while it is in Listing mode; route source selection and navigation to it, rename the tab to `ReCode Listing`, and close the duplicate standalone Listing when the canonical view is revealed.

### First function-open click fails while source tree is not ready

- **Symptom:** First click reports the function was queued without a generated source path; the second succeeds.
- **Confirmed code path:** `source/refreshEntity` returns canonical relative `.cpp` and `.h` paths for the accepted task. The frontend then combines that path with `this.tree?.rootPath`; if migration/project initialization has not populated `GeneratedSourceController.tree` yet, it throws despite successful queue admission. The subsequent click succeeds after workspace reconciliation supplies the tree.
- **Resolution:** Set a project-root fallback before the first asynchronous initialization call. Use the canonical generated-source root when available and otherwise resolve the returned relative path under `<project>/recode`. Do not start another `source/tree` scan to resolve one function.

## Validation

- `pnpm --filter recode-vscode exec tsx --test tests/functionSourceReadiness.test.ts` — run twice; both runs passed all 8 tests (about 0.63 s and 0.56 s test durations). Coverage includes resolving against the project root before the tree is ready, preferring the canonical generated root, rejecting traversal, and waiting for queued output publication.
- `pnpm --filter recode-vscode typecheck` — first run failed with three TypeScript narrowing errors around the optional response path and optional `file`; fixed by validating the path before constructing a concrete queued-file record. Second run passed (about 2.8 s).
- `pnpm --filter recode-vscode exec eslint src/globalSearchView.ts src/analysisPanels.ts src/extension.ts src/generatedSource.ts src/functionSourceReadiness.ts tests/functionSourceReadiness.test.ts` — first run found two `import/order` errors in the new helper/test; imports were reordered. Second run passed (about 5.0 s).
- `pnpm exec prettier --check extension/src/globalSearchView.ts extension/src/analysisPanels.ts extension/src/extension.ts extension/src/generatedSource.ts extension/src/functionSourceReadiness.ts extension/tests/functionSourceReadiness.test.ts` — failed once (about 1.6 s). Read-only checks against the current `HEAD`/index versions of `globalSearchView.ts`, `analysisPanels.ts`, `extension.ts`, and `generatedSource.ts` also failed Prettier, confirming those files were already not formatter-clean before this task. The two newly formatted path-helper files pass `pnpm exec prettier --check extension/src/functionSourceReadiness.ts extension/tests/functionSourceReadiness.test.ts`.
- `git diff --check` — passed in both the frontend and report checkouts.
- `pnpm run dev:extension:real:ready` — passed once (22.5 s). It built the contracts, webview, and extension, reused the unchanged backend binary, packaged the real extension, and opened a new Extension Development Host with a ready-mode analyzed fixture. The build emitted existing Vite large-chunk and npm/TLS/deprecation warnings but exited successfully.
- No backend files changed. No full frontend suite or E2E test was run.
- Visual interaction with the migrated Listing was not manually confirmed. The real-ready window is open; UI automation helpers previously failed to initialize in this environment, so this validation remains a limitation.

## Performance and Process Reflection

The report was created about two minutes after the first investigation action; the requested timestamp records the task start (20:03:33 UTC). Total wall time through the final report update was about 11 minutes 31 seconds (20:03:33-20:15:04 UTC). Approximately 2 minutes went to source/contract investigation, 5 minutes to implementation, 3 minutes to focused checks and build/launch, and 1.5 minutes to reporting. The initial broad search returned truncated output; subsequent reads were narrowed. Focused tests ran twice, typecheck twice (one failed before the type-narrowing fix), ESLint twice (one failed before import ordering was fixed), the real-ready build once, and `git diff --check` once in each checkout. The broad Prettier check failed because four target files were already not clean at HEAD/index; the new helper and its test passed focused formatting. The optimized feedback loop was useful: the path helper isolated first-click behavior without building or querying the full source tree.

## Final Outcome

The migration-owned Listing is now exposed as `ReCode Listing` and reused by CodeLens, editor-to-listing selection, sidebar Listing open, and Global Search navigation. A standalone duplicate is closed when the migration-owned Listing is revealed. First-click function navigation resolves the backend-returned source path using a project-root fallback, then waits for the queued `.cpp` publication before opening it.

Focused tests, extension typecheck, ESLint, and the real-ready launch passed. No E2E or full-suite tests were run. Remaining limitation: without manual interaction with the migrated project window, the final visual confirmation that the correct single tab highlights instructions and opens a queued function on its first click is still pending.
