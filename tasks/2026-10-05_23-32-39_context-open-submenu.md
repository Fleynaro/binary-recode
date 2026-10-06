# ReCode Editor Open Submenu

## Task Statement

Organize the ReCode actions in the source editor's context menu into a `ReCode: Open` submenu. Rename `ReCode: Show Hypothesis Graph` to `ReCode: Open Hypothesis Graph`. Add actions for opening the hypothesis list and the hypothesis-backed CFG and DFG graph viewers, alongside the existing native CFG and High P-Code commands. Group the submenu entries so the editor context menu has fewer top-level items.

The user attached a screenshot of a VS Code source-editor context menu. Its ReCode entries are currently separate top-level items: `Open CFG Viewer`, `Open High P-Code Subgraph`, `Open High P-Code Graph`, `Show Hypothesis Graph`, and `Open Code/Data Listing`. The user asks to place the `ReCode: Open...` actions in a submenu, rename “Show” to “Open”, add the hypothesis list and CFG/DFG hypothesis graph actions, and group the submenu entries.

## Execution Timeline

- 2026-10-05 23:32 UTC — Started task, verified the paired frontend checkout with `scripts/show_project_paths.bat`, and confirmed its worktree was clean.
- 2026-10-05 23:34 UTC — Located the editor menu items and existing `recode.sourceActions` submenu pattern in `extension/package.json`; confirmed the graph/list panel APIs exist but there are no editor command registrations for list or hypothesis-pinned CFG/DFG panels.
- 2026-10-05 23:37 UTC — Chose to add one `ReCode: Open` submenu with separate native and hypothesis groups. New editor commands will resolve a function-body root from `function/candidates`, then discover the exact graph hypothesis through snapshot-pinned `hypothesis/list` pages.
- 2026-10-05 23:39 UTC — Added editor command registrations, shared function-candidate resolution, bounded graph-ID discovery, command telemetry, submenu contributions, and pure kind/owner resolution tests.
- 2026-10-05 23:41 UTC — Added extension-host coverage for menu contribution grouping and direct hypothesis list/CFG/DFG panel routes; extension typecheck, test compile, focused root tests, lint, format, and build passed.
- 2026-10-05 23:43 UTC — First VS Code extension-host run reached the new menu test but failed because one legacy assertion still expected the graph command at the top-level editor context menu.
- 2026-10-05 23:44 UTC — Updated the assertion to check the new submenu. The complete VS Code extension-host suite then passed (10/10 tests).
- 2026-10-05 23:47 UTC — Preferred graph rows owned by the selected FunctionBodyHypothesis, fixed the page-cap boundary, reran typecheck/unit/lint/build checks, and removed `.vscode` fixture artifacts created by the integration harness.

## Implementation Details

- Added a `ReCode: Open` editor submenu in [`extension/package.json`](../../re-vscode/extension/package.json). Its Native group contains CFG Viewer, High P-Code Graph, High P-Code Subgraph, and Code/Data Listing. Its Hypotheses group contains Hypothesis List, Hypothesis Graph, Hypothesis CFG Graph, and Hypothesis DFG Graph. Replaced the separate top-level source-editor actions with this submenu and renamed the graph command to `ReCode: Open Hypothesis Graph`.
- Registered `recode.openHypothesisList`, `recode.openHypothesisCfgGraph`, and `recode.openHypothesisDfgGraph` in [`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts). They open the existing analysis-panel routes and accept either the clicked document URI/function item or a direct stable hypothesis ID.
- Centralized URI/function-root resolution through `function/candidates` and [`resolveFunctionHypothesisRoot`](../../re-vscode/extension/src/functionHypothesisRoot.ts); the existing provenance-graph command now uses the same resolver and retains its `selectedByUser` telemetry attribute.
- For CFG/DFG editor commands, scan at most 16 pages of 48 rows from the exact function-root inventory, keeping each cursor tied to its snapshot. Prefer a matching graph row whose required owners include the selected FunctionBodyHypothesis, then fall back to the first matching versioned graph kind. Missing graphs produce an informational message rather than opening a different function's graph.
- Added pure resolver coverage in [`extension/tests/functionHypothesisRoot.test.ts`](../../re-vscode/extension/tests/functionHypothesisRoot.test.ts) and manifest/command/panel integration assertions in [`extension/test/extensionHost.test.ts`](../../re-vscode/extension/test/extensionHost.test.ts).

## Problems and Resolutions

- No pre-existing frontend modifications were present at task start.
- The first extension-host integration run failed in 24.07 seconds only because the updated menu test retained an old assertion that expected a top-level `recode.openHypothesisGraph` entry. The assertion was changed to inspect `submenu/recode.open`; the next extension-host run passed all 10 tests in 13.01 seconds.
- The VS Code integration harness created/modified `extension/test/fixture/.vscode/settings.json` and generated `tasks.json`. The frontend was clean before that test run, so these harness side effects were inspected and removed/restored; final status contains only the five intended files.

## Validation

- `pnpm --filter recode-vscode typecheck` — passed twice, in 3.00 and 2.62 seconds.
- `pnpm --filter recode-vscode exec tsc -p test/tsconfig.json --noEmit` — passed twice, in 1.37 and 1.44 seconds.
- `pnpm --filter recode-vscode exec tsx --test tests/functionHypothesisRoot.test.ts` — passed twice, 4 tests each run, in 1.47 and 0.95 seconds.
- ESLint for `src/extension.ts`, `src/functionHypothesisRoot.ts`, `tests/functionHypothesisRoot.test.ts`, and `test/extensionHost.test.ts` — passed twice, in 4.89 and 4.42 seconds.
- `pnpm --filter recode-vscode build` — passed twice, in 2.24 and 2.19 seconds.
- `pnpm --filter recode-vscode test:integration:vscode` — first run failed on the stale menu assertion described above (24.07 seconds); the corrected rerun passed all 10 extension-host tests (13.01 seconds).
- Prettier write/check for the package manifest, command handlers, resolver, and tests — passed; `git diff --check` passed.
- The extension-host harness emitted existing environment warnings about disabled TLS verification and the missing `media/recode.svg`; neither affected test outcomes. Harness-modified fixture files were restored/removed, and final `git status` showed only the five intended implementation/test files.
- No full package unit suite or C++ build was run. Focused graph-ID tests, full extension-host integration, typechecks, lint, and extension build cover the touched VS Code command surface.

## Performance and Process Reflection

- The report was created at 2026-10-05 23:32:39 UTC and final verification completed at 23:47:07 UTC: approximately 14 minutes 28 seconds wall-clock.
- Approximate activity split from milestone timestamps: 289 seconds investigation, 328 seconds implementation/test authoring, 70 seconds effective validation wait (integration runs and build/typecheck/unit checks overlapped where possible), and 181 seconds review, integration-failure correction, fixture cleanup, and report maintenance.
- The extension-host suite ran twice because the first failure identified a stale assertion after changing the menu structure; no implementation defect remained. Command, test, and build durations are recorded above; no dependency or setup delay and no worktree conflict occurred.

## Final Outcome

- The source editor now exposes one `ReCode: Open` submenu, with Native and Hypotheses groups. The old “Show Hypothesis Graph” title is now “Open Hypothesis Graph”.
- New actions open the hypothesis list and the exact selected function's CFG/DFG graph hypothesis using existing panel routes; native CFG/High P-Code commands remain available in the same submenu.
- Resolver tests (4), extension typechecks, lint, build, formatting checks, and the complete 10-test VS Code extension-host suite pass. The integration harness's fixture side effects were removed; no known implementation risk remains.
