# Task Execution Report

## Task Statement

The user reported that **Show Hypothesis Graph** is missing from the context menu shown in their VS Code screenshot. The screenshot shows a generated function source file, a right-click on code in the editor, and existing ReCode actions including CFG Viewer, High P-Code Subgraph/Graph, and Code/Data Listing; the hypothesis graph action is absent. Make the new action available from this editor context alongside those existing function actions, resolve the exact function identity from the generated-source editor context, and verify the behavior with an Extension Host test. Preserve the existing Functions tree action and generic stable-ID viewer command.

## Execution Timeline

- 2026-10-05 13:38:17 UTC: Created this report before investigating the menu contributions and command routing.
- 2026-10-05 13:39 UTC: Confirmed the screenshot's CFG/High P-Code entries come from `editor/context`, while the graph command existed only in the Functions tree context menu. Located the frontend checkout using `scripts/show_project_paths.bat`.
- 2026-10-05 13:40 UTC: Added the graph command to the generated analysis-source editor context menu and extended its handler to resolve the function from the clicked document URI.
- 2026-10-05 13:41-13:42 UTC: Added an Extension Host regression covering the editor contribution, URI invocation, and `function/candidates` route. Corrected the test-state type and reran using the root build-and-test command after discovering the direct package test used a stale extension build.
- 2026-10-05 13:43-13:44 UTC: Rebuilt and passed all 10 Extension Host tests, ran typecheck/ESLint/Prettier, removed generated fixture artifacts, and reviewed the final diff.

## Implementation Details

- Added `recode.openHypothesisGraph` to the `editor/context` menu beside the existing CFG and High P-Code actions. The menu uses the same generated analysis-source and backend-ready context conditions as those actions, excluding generated type files.
- Extended the command to accept a VS Code document URI as well as a Functions tree item or direct stable hypothesis ID. When called from the editor, it maps the clicked URI through generated-source metadata, so an unrelated active tab cannot redirect the request. It then uses the existing exact Function Hypothesis root resolution and graph panel path.
- Extended the existing Extension Host regression in [extensionHost.test.ts](../../re-vscode/extension/test/extensionHost.test.ts) to assert both menu contributions, invoke the command with a generated function URI, verify the candidate-resolution RPC is reached, and retain the existing generic stable-ID panel check.
- Updated [package.json](../../re-vscode/extension/extension/package.json) and [extension.ts](../../re-vscode/extension/extension/src/extension.ts). The screenshot's editor context menu should now show the graph option next to the other ReCode analysis commands.

## Problems and Resolutions

- The first Prettier invocation supplied repository-root paths to a command running in the `extension` package, so it reported that no files matched. Re-ran with package-relative paths; formatting then passed. This was a command-path issue, not a source failure.
- The first Extension Host attempt via `pnpm --filter recode-vscode test:integration:vscode` failed its new RPC assertion because that package script does not rebuild the extension bundle. The extension was still the previous compiled version. Re-ran the test through the documented root script `pnpm test:integration:vscode`, which performs the full workspace build first; the new test and full host suite passed.
- The host test modifies its fixture `.vscode/settings.json` and creates `tasks.json`. Inspected and restored the known fixture settings change and removed the generated untracked task file after validation.

## Validation

- `pnpm --filter recode-vscode exec prettier --write src/extension.ts test/extensionHost.test.ts`: passed; package metadata was also formatted earlier and reported unchanged.
- `pnpm --filter recode-vscode typecheck`: passed (`tsc -p tsconfig.json --noEmit`, about 6 seconds on the final run).
- `pnpm --filter recode-vscode exec eslint src/extension.ts test/extensionHost.test.ts`: passed.
- `pnpm test:integration:vscode`: passed; performs the frontend build and VS Code Extension Host run. Result: 10 passing tests, including the editor context URI route; about 19 seconds total.
- `git diff --check`: passed. Final review confirmed only the intended editor contribution, command URI resolution, and host regression are unstaged additions on top of the prior hypothesis-viewer work. Test-generated fixture changes were cleaned.
- The full WDIO visual E2E suite was not run; the focused Extension Host integration exercises the registered editor menu contribution and command route without simulating a physical right-click.

## Performance and Process Reflection

- Start time: 2026-10-05 13:38:17 UTC; final verification completed around 13:44 UTC (approximately 6 minutes wall-clock).
- Investigation and implementation took about 3 minutes; validation and correcting the test invocation took about 2 minutes; the final root build and Extension Host run took 19 seconds. No parallel agents or worktrees were used.
- The initial formatting command failed in under 3 seconds because paths were relative to the package working directory. The first direct Extension Host run took about 15 seconds and failed because it ran against stale compiled extension output. The root-level integration script rebuilt all packages and passed in about 19 seconds. This extra retry was avoidable by checking the root script before running the host suite.
- The root integration script rebuilt contracts, webview, extension, and the mock backend. The backend reported no work, and the webview emitted its existing large-chunk advisory; neither affected the result. A narrow unit-only run would not cover VS Code contribution discovery or editor URI argument routing, so the Extension Host suite was the appropriate focused integration check.

## Final Outcome

- Completed: the user can right-click a generated function source and choose **ReCode: Open Hypothesis Graph** from the editor context menu, alongside the CFG and High P-Code actions. The Functions tree action and stable-ID entry point remain available.
- The URI route is covered by the Extension Host test, which verifies that invoking the contributed editor action for a generated function reaches `function/candidates`; the existing stable-ID test still confirms creation of the graph webview.
- No RPC/API or backend behavior changed. Full graphical mouse automation was not run; menu contribution discovery and command dispatch were validated inside the VS Code Extension Host.
