# Hypothesis List Grouping and DFG Expressions

## Task Statement

Improve the hypothesis list in two ways: group related hypotheses visually so related records, such as the two `CONDITION EDGE GUARD` hypotheses in the user's screenshot, appear together; and show a readable expression for DFG-value hypotheses such as `v55`, following the existing rendering in `webview/src/components/HighPcodeViewer.tsx` and the behavior documented in the referenced readable-hypothesis-node-summaries task.

The user attached a screenshot of an eight-row Hypothesis List. It shows a `FUNCTION BODY`, `HIGH CONTROL FLOW GRAPH`, a `CONDITION EDGE GUARD`, `CALL TARGET`, `FUNCTION DATA FLOW GRAPH`, `FUNCTION NAME`, `CONDITION EXPRESSION`, and another `CONDITION EDGE GUARD`. A red arrow points from the first edge-guard area toward the second, indicating the related guards should be visually grouped. A blue arrow points to the condition expression labeled `DFG value v55`, indicating the SSA value should be rendered as a readable expression.

## Execution Timeline

- 2026-10-05 23:02 UTC — Started implementation; checked the prior readable-node-summary execution report and current frontend worktree state.
- 2026-10-05 23:04 UTC — Confirmed condition and guard payloads expose exact DFG graph/value identities. Existing `hypothesisGraphExpressions.ts` already resolves those DFG-local SSA values with the formatter used by the graph viewer.
- 2026-10-05 23:04 UTC — Chose to group rows by shared DFG graph/value identity, placing the condition-expression row first and its edge guards together after it; unrelated hypotheses retain their backend order.
- 2026-10-05 23:06 UTC — Added snapshot-bound lazy expression enrichment for loaded condition rows and visual branch-condition groups; added an integration-style list fixture for `v55` and both branch polarities.
- 2026-10-05 23:07 UTC — First focused list test exposed an initialization bug: two absent optional snapshot IDs compared equal and dereferenced an undefined expression state. Added an explicit defined-state check; the next focused run passed.
- 2026-10-05 23:08 UTC — Added regression assertions for readable `param_1 < 1`, an inverse `!(param_1 < 1)` guard, expression-first group order, and consecutive guard rows. Began final package validation.
- 2026-10-05 23:09 UTC — Corrected one ESLint import-order finding and reran validation; grouped-list and existing graph-viewer tests passed together (16/16).
- 2026-10-05 23:10 UTC — Final typecheck, ESLint, Prettier on edited UI/test files, production build, and whitespace checks passed; reviewed the three-file diff.

## Implementation Details

- Group condition and edge-guard rows using the DFG `graphId` plus DFG-local `valueId` extracted by [`hypothesisConditionValueReference`](../../re-vscode/webview/src/lib/hypothesisGraphExpressions.ts). This links the screenshot's `CONDITION EXPRESSION` and both guards through the exact node that owns `v55`, avoiding a kind-only sort that might merge unrelated branches.
- Resolve those references through [`loadHypothesisExpressionContext`](../../re-vscode/webview/src/lib/hypothesisGraphExpressions.ts), the same snapshot-pinned High P-Code traversal already used by [`HypothesisGraphViewer.tsx`](../../re-vscode/webview/src/components/HypothesisGraphViewer.tsx). Pass its summaries into [`hypothesisGraphPresentation.ts`](../../re-vscode/webview/src/lib/hypothesisGraphPresentation.ts), whose condition/guard renderers already enforce exactness and safe SSA fallbacks.
- The referenced prior task [`readable-hypothesis-node-summaries`](../../re-vscode/tasks/2026-10-05_20-17-30_readable-hypothesis-node-summaries.md) documents the expected expression `param_1 < 1`, inverse guard formatting, and bounded DFG loading behavior.
- Exposed the optional expression-context argument on `summarizeHypothesisListPayload` in [`hypothesisGraphPresentation.ts`](../../re-vscode/webview/src/lib/hypothesisGraphPresentation.ts), so list rows and the provenance graph share one condition/guard formatter.
- In [`HypothesisListViewer.tsx`](../../re-vscode/webview/src/components/HypothesisListViewer.tsx), collect DFG/value references from bounded condition and guard previews, page only the referenced value/operation records under the list snapshot, and preserve explicit `DFG value vN` fallbacks on read failure.
- Group visible condition-expression and edge-guard rows by the pair of DFG hypothesis ID and local value ID. Each group renders as a labeled branch-condition section; the expression row is ordered first, followed by all related guards, while non-condition items keep their original order.
- Added a UI regression fixture in [`hypothesisListViewer.test.tsx`](../../re-vscode/webview/tests/hypothesisListViewer.test.tsx) with an `INT_SLESS` value graph resolving `v55` to `param_1 < 1` and two guards with opposite branch polarity.
- Scope stays bounded to visible inventory previews and the referenced DFG value/operation pages; no eager whole-graph read or new RPC method is introduced.

## Problems and Resolutions

- The user's screenshot and the referenced task report are being treated as evidence for the desired visual grouping and expression behavior; implementation should reuse existing schema-aware summaries rather than inventing a second DFG formatter.
- The initial focused UI test failed in 2.11 seconds with `Cannot read properties of undefined (reading 'contexts')`: absent `expressionState` and absent list snapshot IDs both compared as `undefined`. The snapshot-state condition now requires `expressionState !== undefined` before accessing its context. The rerun passed all three list tests.
- The first final ESLint invocation failed in 8.14 seconds because the new expression import followed the presentation import contrary to `import/order`; reordered those imports and reran ESLint successfully.
- Prettier rewrote a few unrelated legacy expressions in `hypothesisGraphPresentation.ts`; reverted those formatting-only hunks to keep the source diff focused. The edited list component and test pass Prettier check; the shared presentation file retains its prior formatting outside the new parameter.

## Validation

- First `pnpm --filter @recode/webview test -- hypothesisListViewer.test.tsx` — failed all 3 tests in 2.11 seconds due the optional expression-state bug; rerun passed all 3 in 2.43 seconds.
- `pnpm --filter @recode/webview test -- hypothesisListViewer.test.tsx hypothesisGraphViewer.test.tsx` — passed twice, 16 tests across 2 files each run, in 7.37 and 7.19 seconds.
- `pnpm --filter @recode/webview typecheck` — passed twice, in 8.04 and 7.58 seconds.
- ESLint on `src/components/HypothesisListViewer.tsx`, `src/lib/hypothesisGraphPresentation.ts`, and `tests/hypothesisListViewer.test.tsx` — first invocation failed on import order in 8.14 seconds; after reordering, both reruns passed in 6.10 and 7.79 seconds.
- `pnpm --filter @recode/webview build` — passed twice, in 1.92 and 2.00 seconds. Both builds emitted the existing large-chunk warning; the final minified bundle was 794.90 kB.
- `pnpm --filter @recode/webview exec prettier --write src/components/HypothesisListViewer.tsx src/lib/hypothesisGraphPresentation.ts tests/hypothesisListViewer.test.tsx` — passed in 0.57 seconds; unrelated formatting in the shared presentation file was reverted afterward.
- Final `pnpm --filter @recode/webview exec prettier --check src/components/HypothesisListViewer.tsx tests/hypothesisListViewer.test.tsx` — passed. `hypothesisGraphPresentation.ts` was excluded because its unchanged legacy lines do not match the installed Prettier version.
- `git diff --check` — passed twice. Final status contains only the three intended frontend files; no staged or untracked changes were present before this task.
- The full Webview suite was not run; the list UI and existing graph-viewer suites, package typecheck, lint, and production build provide focused and integration coverage.

## Performance and Process Reflection

- The report was created at 2026-10-05 23:02:33 UTC and final verification completed at 23:10:35 UTC: approximately 8 minutes 2 seconds wall-clock.
- Approximate time split from the activity timeline: 120 seconds investigation, 190 seconds implementation and test authoring, 15 seconds effective command wait after parallel overlap, 25 seconds correcting the two surfaced issues, and 132 seconds diff review/report maintenance. Individual measured command durations are listed above; phase estimates are approximate.
- The full test suite was intentionally skipped in favor of two focused suites plus typecheck, lint, and bundle build. One initialization defect and one import-order issue were caught by fast focused checks and fixed immediately; no environment/setup delay, duplicate work, or worktree conflict occurred.

## Final Outcome

- Related condition-expression and edge-guard hypotheses now render in a visual branch-condition group, with the condition first and guards adjacent.
- The list resolves referenced DFG values through the existing High P-Code expression machinery; the fixture confirms `v55` displays as `param_1 < 1` and the inverse edge as `!(param_1 < 1)`.
- Focused list/graph tests (16), typecheck, final ESLint, Prettier checks, whitespace checks, and production build pass. The build retains the large-chunk advisory; the full Webview suite was intentionally not run.
