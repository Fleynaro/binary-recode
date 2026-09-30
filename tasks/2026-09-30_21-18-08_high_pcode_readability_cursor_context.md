# High P-Code Readability and Cursor Context Action

## Task Statement

Improve High P-Code graph readability and the generated-C subgraph context action. Format operation expressions with the operator between operands everywhere they are displayed, including node labels and hover details. When a node's text does not fit, reduce its text size until it fits within the existing node rather than enlarging the node. Show the destination of operation results when available, such as `param_1 + 0x18 -> RAX`. Make the generated-C editor context-menu action available at the mouse cursor without requiring a text selection; when the cursor is on a variable, resolve that variable and open its High P-Code subgraph.

The user attached three screenshots. The first shows a selected subgraph where an equality node is rendered as `==` and `== param_1, 0x0 -> reg_0x206`; the requested display is `param_1 == 0x0`. The second shows `load` and `store` nodes whose operation detail is clipped with ellipses, including a truncated destination. The third shows arithmetic nodes such as `param_2 + 0x7` and `RAX + param_1` without their available `RAX` result, beside a copy node already displayed as `copy RAX -> RAX`. The user also requests a context-menu command based on the pointer's variable location when no token range is selected.

## Execution Timeline

- 2026-09-30 21:18:08 UTC: Started the task, created this report, and reviewed the three attached graph screenshots.
- Investigation: located the frontend-only formatter, identified that comparison operations and details reused raw prefix displays, confirmed the backend operation response already includes output SSA IDs, and traced the selection-only editor menu condition.
- Implementation: expanded shared binary formatting to arithmetic/comparison/Boolean opcodes, included readable output destinations, routed details and search through the same display, fitted full labels inside existing node dimensions, and enabled cursor-word invocation from the generated-C context menu.
- Documentation: updated extension and webview READMEs; added module-local extension and webview self-review addenda.
- Validation: frontend typechecks, builds, targeted ESLint/Prettier, and final diff checks passed. No tests were run.
- 2026-09-30 21:43:45 UTC: Completed final diff/report review and recorded this outcome.
## Implementation Details

- [`webview/src/lib/highPcode.ts`](../../re-vscode/webview/src/lib/highPcode.ts) now renders known binary arithmetic, integer/float comparisons, and Boolean operations in infix order. It appends the readable output SSA label when an operation has a destination, replaces an existing raw output suffix instead of duplicating it, and uses this formatted display for operation search and details metadata.
- [`webview/src/components/HighPcodeViewer.tsx`](../../re-vscode/webview/src/components/HighPcodeViewer.tsx) supplies the value-label map to the node renderer, uses the node's formatted label in both SVG hover details and the selected-node details panel, and scales long text to fit the existing node width. Nodes retain their current width/height; only text shrinks, with SVG glyph fitting for exceptionally long labels.
- [`extension/package.json`](../../re-vscode/extension/package.json) no longer requires `editorHasSelection` for the generated-C context command. [`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts) resolves a non-empty selection as before or the word under the active caret when the selection is empty, including a preceding-character lookup at a token's exclusive end. [`extension/README.md`](../../re-vscode/extension/README.md) documents both invocation paths.
- [`webview/README.md`](../../re-vscode/webview/README.md) now describes infix operation labels, result destinations, and fixed-size label fitting. Review evidence is recorded in [`extension/REVIEW_REPORT.md`](../../re-vscode/extension/REVIEW_REPORT.md) and [`webview/REVIEW_REPORT.md`](../../re-vscode/webview/REVIEW_REPORT.md).
## Problems and Resolutions

- The initial broad source-inspection commands reached the runner's 10-second yield while searching multiple frontend files. One bounded wait returned their output; subsequent explicit file slices were fast. This was a tooling delay, not a code failure.
- A ripgrep invocation used the Windows-invalid wildcard path `webview/src/**/*.css` and returned an invalid-path error; a separate contract lookup used `contracts/src/index.ts` from the backend checkout and could not find that frontend-relative path. Replaced both with explicit source paths in the correct checkout; no repository files were affected.
- The first final report verifier was accidentally run from `C:\RE\re-vscode` and could not find the report under `tasks/`; rerunning from `C:\RE\re` confirmed all sections and no trailing whitespace.
- Extension/webview typechecks and ESLint ran concurrently at first and took about 40-70 seconds apiece under local process contention, but passed. A final standalone webview typecheck and lint also passed.
- No code/build/static-check failure remains. Tests and live VS Code/webview visual interaction were intentionally not run.
## Validation

- Passed: `pnpm --filter recode-vscode typecheck` (one run, about 40 s) and `pnpm --filter @recode/webview typecheck` (two runs, about 40 s and 58 s; final run after the last functional edit).
- Passed: `pnpm --filter recode-vscode build` (one run, 11.95 s) and `pnpm --filter @recode/webview build` (two runs, 5.04 s and 7.49 s; final bundle built in 3.27 s). Vite reported the existing 601.92 kB minified chunk advisory.
- Passed: targeted ESLint ran twice: the combined extension/webview invocation passed after an estimated 60-70 s; the final webview-only invocation passed in about 40.5 s. Time ranges come from the command runner's 30-second yield and 10-second bounded waits.
- Passed: `pnpm exec prettier --write webview/src/lib/highPcode.ts webview/src/components/HighPcodeViewer.tsx extension/src/extension.ts extension/package.json extension/README.md webview/README.md` (three runs: 3.59 s, 4.27 s, 0.84 s). Targeted `pnpm exec prettier --check ...` passed twice (18.88 s during parallel validation, 6.33 s during final checks).
- Passed: `git diff --check` in the frontend worktree and backend worktree. The task report structure and trailing whitespace were also checked.
- Not run: tests (zero test commands and zero tests), because the user requested fixes rather than test execution. No live context-menu or SVG appearance check was performed.
## Performance and Process Reflection

- Total wall-clock duration: 25 minutes 37 seconds, from 2026-09-30 21:18:08 UTC to the final report update at 2026-09-30 21:43:45 UTC.
- Phase estimates, not separately timed: 7 minutes investigation, 8 minutes editing, about 4 minutes running builds/typechecks/lint/format checks, about 2 minutes waiting for long validation commands, and about 4 minutes review/report work.
- Build and test counts/durations are recorded in Validation: extension build ran once (11.95 s), webview build twice (5.04/7.49 s); extension typecheck once (about 40 s), webview typecheck twice (about 40/58 s); tests ran zero times. The webview production build was repeated after the final display formatter change, while the extension build did not need repetition because its behavior had not changed since its passing build.
- Checks were package-focused because this task touched only the extension and webview. A full repository build/test pass was not run; no C++ files changed. Typechecks and ESLint were first launched concurrently, which did not improve wall time on this machine. Running them sequentially on the final pass made completion easier to observe.
- No parallel agents, worktrees, rebases, file conflicts, or duplicated edits were involved. About 10 seconds were lost to the initial broad search hitting the command runner's yield, and immediate path errors were corrected in the same investigation phase. No retries were needed for code failures.
- For a similar change, start with explicit frontend source paths, run typecheck before ESLint instead of competing them, and do one webview build after the formatter and label sizing changes are complete.
## Final Outcome

- All four requested changes are implemented: binary operations display infix; available output destinations appear in labels/details; long labels shrink to fit the unchanged node dimensions instead of being replaced by ellipses; and the generated-C context command works with either a text selection or the cursor word.
- Relevant extension/webview documentation and module-local self-review records were updated. Self-review found no critical, high, or medium findings.
- Remaining validation limits: no tests or live VS Code/webview visual session were run. Cursor-to-word behavior relies on VS Code's active caret being placed at the right-click location, and final label sizing was not visually inspected.
- Final execution report update: 2026-09-30 21:43:45 UTC.
