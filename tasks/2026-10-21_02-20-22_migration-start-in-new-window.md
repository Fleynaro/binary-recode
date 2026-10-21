# Run Migration in Its New Project Window

## Task Statement

Change the GZF migration flow so that clicking Migrate opens the selected destination as a new VS Code project window immediately. In that new project window, automatically show the Project Migration dialog and start the migration there, with its progress bars and entity ledger updating in that window.

## Execution Timeline

- 2026-10-21 02:20:22 UTC — Started investigation in the existing paired migration worktrees and created this report before editing.
- 2026-10-21 02:21–02:26 UTC — Traced the setup form, extension-host folder opening, backend startup/reconciliation, lifecycle panel readiness handshake, and progress notification ownership. Chose an extension-global, destination-keyed, expiring single-use handoff so the new window can claim the request after its backend is ready.
- 2026-10-21 02:26–02:30 UTC — Implemented typed setup-to-host and host-to-Webview messages, handoff persistence/claiming, automatic lifecycle panel launch in the destination window, and startup migration dispatch. Added focused unit and UI coverage; validation is pending.
- 2026-10-21 02:30–02:33 UTC — Built the updated contracts package, reran both TypeScript checks successfully, and passed the migration handoff/protocol tests (12/12) plus focused Webview UI/RPC tests (55/55).
- 2026-10-21 02:33–02:35 UTC — Ran the required real-ready launch. Frontend packaging and backend reuse succeeded, and VS Code reported that its Extension Development Host started.
- 2026-10-21 02:35–02:38 UTC — Inspected the launched host, found it in Restricted Mode with ReCode stopped, added the handoff test to the default extension test script, strengthened the source-window assertion, reran the focused tests, and completed the final diff review.

## Implementation Details

The source setup now sends the selected provider, source path, destination path, and optional project name to the extension host. The host stores the bounded request in extension-global state under a SHA-256 key derived from a canonicalized destination path, then opens that destination with VS Code's new-window folder command. The record expires after 15 minutes and is removed as soon as the matching workspace claims it, preventing stale or duplicate imports.

After the destination window starts its backend and reconciles the workspace, activation claims a matching request and opens the full-width project lifecycle panel. The panel queues a typed start event until the Webview reports that initial workspace hydration and event subscriptions are ready. The Webview then opens the migration progress dialog and starts `project/migrate` in that destination window. It no longer opens a second window after the import completes. Handoff and startup boundaries emit bounded structured telemetry without recording paths.

Relevant implementation and coverage:

- [`projectMigrationHandoff.ts`](../re-vscode/extension/src/projectMigrationHandoff.ts) — bounded request validation, destination normalization, TTL, claim, and cleanup.
- [`protocolBridge.ts`](../re-vscode/extension/src/protocolBridge.ts) and [`contracts/src/index.ts`](../re-vscode/contracts/src/index.ts) — typed host boundary messages and validated routing.
- [`extension.ts`](../re-vscode/extension/src/extension.ts) — persist/open-folder handoff and destination-window startup claim with telemetry.
- [`globalSearchView.ts`](../re-vscode/extension/src/globalSearchView.ts) — lifecycle panel reveal and readiness-gated startup delivery.
- [`WorkspaceGate.tsx`](../re-vscode/webview/src/components/WorkspaceGate.tsx), [`rpcClient.ts`](../re-vscode/webview/src/lib/rpcClient.ts), and [`store.ts`](../re-vscode/webview/src/state/store.ts) — destination-side dialog and migration dispatch.
- [`projectMigrationHandoff.test.ts`](../re-vscode/extension/tests/projectMigrationHandoff.test.ts), [`protocolBridge.test.ts`](../re-vscode/extension/tests/protocolBridge.test.ts), [`rpcClient.test.ts`](../re-vscode/webview/tests/rpcClient.test.ts), and [`ui.test.tsx`](../re-vscode/webview/tests/ui.test.tsx) — focused handoff, message, and visible progress coverage.

## Problems and Resolutions

An initial source inspection used a frontend-relative path while the command was in the backend worktree. PowerShell reported the missing file; no files changed, and the inspection was rerun from the frontend checkout.

The real-ready launch returned success and left the Extension Development Host open, but its isolated VS Code profile opened the workspace in Restricted Mode and showed `ReCode: stopped`. The Computer Use safety instructions prohibit changing application trust/security settings without confirmation, so the click-through handoff could not be exercised in that window. Protocol, request lifecycle, destination UI, and progress behavior are covered separately by automated tests.

## Validation

Completed checks so far:

- `pnpm build:contracts` — passed, 1.37 seconds, one run.
- `pnpm exec tsc -p tsconfig.json --noEmit` from `extension` — first run failed in 9.23 seconds because the contracts package output was stale; passed after rebuilding contracts in 13.13 seconds, two runs total.
- `pnpm exec tsc -p tsconfig.json --noEmit` from `webview` — first run failed in 20.46 seconds for the same stale contracts output; passed after rebuilding contracts in 19.38 seconds, two runs total.
- `pnpm run test:migration-handoff` from `extension` — passed 12/12 tests twice: first run 16.31 seconds, final run 3.87 seconds (1.76 seconds reported test duration).
- `pnpm exec vitest run tests/ui.test.tsx tests/rpcClient.test.ts --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` from `webview` — passed 55/55 tests across two files in 75.11 seconds. An initial invocation yielded after 30 seconds; the wrapper did not retain its session handle, so the command was launched again and its completed result was captured.
- `pnpm exec vitest run tests/ui.test.tsx -t "hands the selected migration to a new destination window" --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — final targeted rerun passed 1/1 selected test in 12.13 seconds; 34 unrelated UI tests were filtered out.
- `pnpm run dev:extension:real:ready` from the frontend checkout — exited successfully in about 90 seconds. It built contracts, Webview, and extension; reused the unchanged real backend; packaged the extension; and started an Extension Development Host. Vite emitted a large-chunk warning, and npm printed configuration/deprecation and TLS environment warnings; there were no build errors.
- `git diff --check` — passed in both worktrees (five frontend and three backend checks); `git diff --cached --check` passed three times in the frontend checkout.

The workspace-level click-through remains unverified because the launched VS Code host is in Restricted Mode; this did not prevent the real-ready command itself from succeeding.

## Performance and Process Reflection

Total wall-clock duration was about 18 minutes 23 seconds (02:20:22–02:38:45 UTC). By timestamp-based estimate, investigation took about 4.5 minutes, source/test edits about 5 minutes, build and test work about 5 minutes, and launch/UI inspection/final reporting about 3.8 minutes. Exact individual command timings are listed above. The focused test set was chosen because the change is confined to migration handoff, lifecycle routing, and the Webview migration surface; the complete extension/Webview suites were not run. Two first-pass typecheck failures came from checking against stale contract build output and were resolved by building contracts first. One Vitest run yielded at 30 seconds and its session handle was lost by the command wrapper; the captured repeat took 75.11 seconds. No parallel-agent or worktree conflicts occurred. A similar task would be faster by building shared contracts before typechecks and retaining command session IDs when a test process exceeds the initial yield window.

## Final Outcome

Implemented destination-window migration startup, single-use handoff persistence, progress-dialog startup, and focused regression coverage; added the helper test to the standard extension test command. Typechecks, focused tests, real-ready build/launch, and whitespace checks passed. The launched dev host remains open, but interactive click-through is unverified because VS Code opened the workspace in Restricted Mode and ReCode showed `stopped`; trust settings were left untouched under the Computer Use safety instructions. No code follow-up is known; a click-through can be confirmed after the workspace trust state is resolved.
