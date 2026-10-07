# Hypothesis Grouping, Navigation History, and Bounded DFG Subgraphs

## Task Statement

Fix the hypothesis-list frontend so semantically identical `STRUCT FIELD` and `CALL TARGET` hypotheses are grouped as intended. Add browser-like back and forward navigation for selected hypotheses, including mouse side-button navigation. Limit the initial ancestors-and-descendants DFG subgraph to 50 nodes so users can reveal additional nodes through the existing expand interaction. Add focused regression tests, diagnose the grouping failure, and verify the affected behavior without running the full test suite.

## Execution Timeline

- 2026-10-07 18:00:39 UTC — Task started; began inspecting current frontend grouping, selection, and DFG subgraph behavior.
- 2026-10-07 18:04 UTC — Confirmed the list grouped only branch-condition hypotheses; all other rows were keyed by their unique hypothesis ID. Confirmed the DFG's selected whole-flow path used the general 1,200-node initial limit.
- 2026-10-07 18:08 UTC — Implemented complete-payload semantic grouping with expandable provenance variants, local selection history with visible and mouse side-button navigation, and a 50-node initial whole-flow cap.
- 2026-10-07 18:13 UTC — Added regression scenarios for StructField/CallTarget grouping, object-key canonicalization, back/forward controls, side-button events, and capped DFG expansion. Preparing focused validation.
- 2026-10-07 18:14 UTC — First focused run passed the DFG cap test but exposed a missing test selector in the new history test; the grouping test was skipped because the test-name filter did not match its full title. Added the selector and corrected the test filter before rerunning.
- 2026-10-07 18:14 UTC — The corrected run passed grouping and DFG cases. The history test exposed that this Testing Library version lacks the `fireEvent.auxClick` shortcut; changed the fixture to dispatch a standard DOM `MouseEvent('auxclick')`.
- 2026-10-07 18:15 UTC — The native mouse event run passed all three focused behavior tests. Typecheck then caught a generic RPC mock return-type mismatch in the new shared fixture; changed that fixture to return `unknown` at the test boundary and cast the adapter where it is mounted.
- 2026-10-07 18:20 UTC — After reviewing the backend schemas, refined grouping to compare display-level meaning: StructField layout excludes only endpoint applicability context, while CallTarget ignores DFG and p-code coordinates but retains caller body, callsite, target, call form, and target body.
- 2026-10-07 18:24 UTC — Final focused checks passed: 18 tests across the two affected test files, webview typecheck, ESLint, Prettier check, production build, and diff whitespace validation. No repository-wide test suite was run.
- 2026-10-07 18:26 UTC — Finished the execution report and verified all relative links to the frontend tests, components, and reviewed backend schemas resolve in the current worktrees.

## Implementation Details

- The root cause was frontend-only: `groupHypothesisListItems` in [`HypothesisListViewer.tsx`](../../re-vscode/webview/src/components/HypothesisListViewer.tsx) grouped branch conditions by DFG/value but assigned every other proposition a key containing its unique hypothesis ID. The list therefore never grouped identical StructField or CallTarget propositions.
- Non-condition rows now group by a complete, schema-aware display identity. StructField grouping retains type subject, offset, width, field type, guard, and scope while excluding the endpoint `conditionContext`; each context remains an expandable row. CallTarget grouping retains caller body, callsite, call kind, target entry, target body, and scope while excluding DFG IDs and graph-local operation/value indexes. Other kinds require identical kind, subject, scope, and payload. JSON object keys are canonicalized. Incomplete previews, unsafe address numbers, and invalid payload encodings stay ungrouped because they cannot prove equality.
- Backend schema review confirmed the grouping boundaries in [`call_target.cppm`](../core/domain/call_target.cppm) and [`struct_field.cppm`](../core/domain/struct_field.cppm): call targets retain exact graph evidence coordinates, while field candidates retain a separate call-context applicability reference. The UI groups readable meaning without discarding those per-record details.
- Matching rows collapse to one representative row, with an expand control that reveals each context- or evidence-specific record. The representative tracks the active selection so history navigation never points at an invisible row.
- The hypothesis list now maintains a panel-local selection trail and exposes back/forward buttons. Captured mouse back/forward button events move the same trail, with paired auxiliary clicks suppressed to avoid duplicate steps.
- The DFG starts whole-flow and separately opened subgraphs with at most 50 nodes. Existing node expansion remains bounded and reveals more of the selected flow. Whole-graph rendering retains its existing render and expansion budgets.
- Added focused component regressions in [`hypothesisListViewer.test.tsx`](../../re-vscode/webview/tests/hypothesisListViewer.test.tsx) and [`hypothesisGraphViewers.test.tsx`](../../re-vscode/webview/tests/hypothesisGraphViewers.test.tsx).

## Problems and Resolutions

- Grouping was not broken by a failed backend deduplication step; the current list UI had no general proposition grouping path. Fixed the display identity while retaining exact subject/scope/payload boundaries and an expand control so different evidence records are not lost.
- Mouse back/forward events can arrive as both a press and an auxiliary click. Added event pairing suppression so one physical side-button action causes one history step.
- A flow limit applied before expansion could hide the nodes users need to expand. The existing layout expansion path accepts explicit included node IDs, so the new initial cap composes with the existing incremental reveal behavior; focused integration coverage will confirm it.

## Validation

Focused test commands used the repository's single-worker Vitest setup; no full test suite was run.

- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/hypothesisListViewer.test.tsx tests/hypothesisGraphViewers.test.tsx` — final run passed 18/18 tests across 2 files. Vitest reported 7.94 seconds; command wall time was 9.84 seconds. One earlier run passed 17/17 before the additional standalone-subgraph regression was added (6.19 seconds reported by Vitest, 7.34 seconds wall time).
- A filtered run of the same files for the three initial new scenarios passed 3/3 (3.83 seconds wall time).
- `pnpm --filter @recode/webview typecheck` — final run passed (9.52 seconds wall time). One earlier run failed after 5.72 seconds because the new test RPC mock used the generic production request signature with a union return; the fixture was corrected and three later typechecks passed.
- `pnpm --filter @recode/webview exec eslint src/components/HypothesisListViewer.tsx src/components/DfgViewer.tsx tests/hypothesisListViewer.test.tsx tests/hypothesisGraphViewers.test.tsx` — final run passed (11.19 seconds wall time).
- `pnpm exec prettier --check webview/src/components/HypothesisListViewer.tsx webview/src/components/DfgViewer.tsx webview/tests/hypothesisListViewer.test.tsx webview/tests/hypothesisGraphViewers.test.tsx` — final run passed (2.11 seconds wall time).
- `pnpm --filter @recode/webview build` — final production build passed (1.22 seconds wall time; Vite reported 0.63 seconds). The generated JavaScript chunk is 838.07 kB and triggers Vite's existing 500 kB chunk-size advisory; the task added no dependencies and did not alter bundling configuration. An earlier build also passed in 2.57 seconds before the final schema-aware grouping refinement.
- `git diff --check` — passed after final edits; no whitespace errors.

The initial validation attempts and their outcomes were retained: the first filtered Vitest run took 4.93 seconds and failed because the test queried a missing selector; the second took 3.74 seconds and failed because this Testing Library version has no `fireEvent.auxClick`; the third passed once a native `MouseEvent('auxclick')` was dispatched. The grouping test was skipped in the first run because its name did not match the filter, then was included in subsequent runs. The final focused run covers the corrected fixtures and the complete affected test files. Full tests were intentionally skipped per the existing request to avoid repository-wide runs.

## Performance and Process Reflection


Total wall-clock duration was approximately 25 minutes 27 seconds (18:00:39–18:26:06 UTC). Estimated active time: about 10 minutes investigating frontend behavior and backend schemas, 9 minutes editing and writing regression tests, 4 minutes running checks and reviewing the diff, 1.5 minutes documenting and validating report links, and under 1 minute waiting on synchronous tool execution. Validation was mostly run concurrently to reduce wall time; final focused Vitest took 9.84 seconds wall time, typecheck 9.52 seconds, ESLint 11.19 seconds, Prettier check 2.11 seconds, production build 1.22 seconds, and final `git diff --check` under 1 second. The focused files were run several times while fixing test setup and type errors; no full test suite was run. Time lost to test harness/setup issues was approximately 15 seconds across the three failed attempts. No parallel agents or worktree conflicts occurred. A similar task would be faster if the list group identity were already extracted into a tested pure helper and if the event test harness documented its supported auxiliary mouse-event helpers.

## Final Outcome

All three requested frontend behaviors are implemented and covered: StructField/CallTarget display groups preserve expandable context variants; selection back/forward works through visible controls and mouse side buttons; and both in-place and separately opened whole-flow subgraphs start at 50 nodes with existing expansion available. The affected webview tests, typecheck, lint, formatting, production build, and diff hygiene all pass. No backend source changes were needed. The only validation advisory is the production bundle size warning (838.07 kB, over Vite's 500 kB advisory threshold). Incomplete previews or unsafe rounded numeric addresses intentionally remain ungrouped because they cannot safely establish a display match. Existing unrelated backend worktree changes were left untouched.
