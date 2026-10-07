# Hypothesis List Navigation and Large DFG Usability

## Task Statement

Improve the VS Code extension's hypothesis-list and DFG-viewer experience. In the inspector for a selected `CALL TARGET` hypothesis, make the call-site address clickable so the user can navigate directly to the caller location while keeping the target-entry link. When a DFG is opened from a hypothesis action, title it with the function that owns that DFG, not an unrelated globally selected function. For DFGs larger than 50 nodes, ask whether to show the whole graph or the selected node's whole-flow subgraph, including all ancestors and descendants. Add per-node expansion to reveal neighboring records omitted from a partial graph, with a bounded render budget. Add focused regression tests and verify the affected frontend paths.

The user attached two screenshots. The first shows a `CALL TARGET` hypothesis for `0x1400015F7 → 0x140001B00`; its inspector has a clickable target entry and an “Open call operation in DFG” action, but no call-site link. The second shows a DFG titled `filler_engine_a` with a 1,200-node render, 1,238 edges, and 106 deferred nodes even though it was opened from a hypothesis for `FUN_140001B00`.

## Execution Timeline

- **2026-10-07 17:18:58 UTC** — Started the task report and inspected the backend/frontend checkout layout and existing workspace setup.
- **17:21–17:29 UTC (estimated)** — Traced call-target navigation, the hypothesis DFG subject format, standalone-view title construction, current graph truncation, and existing whole-flow traversal. Confirmed `callSite` was already present in the payload, while the inspector rendered only `targetEntry`; confirmed the DFG header used global `activeFunction.name` even though the graph itself was loaded by hypothesis ID.
- **17:29–17:38 UTC (estimated)** — Added call-site navigation, parsed the canonical DFG owner subject and resolved its exact function entry for the title/register enrichment, added the large-graph choice and bounded neighbor expansion, and wrote focused regression tests.
- **17:36–17:40 UTC** — Iterated on focused checks. Fixed test expectations for normalized addresses and adapter-prefixed value IDs; corrected import ordering after ESLint feedback. Added one host-owned telemetry operation around owner resolution and propagated its operation context to each RPC.
- **17:40–17:42 UTC** — Focused test run, typecheck, lint, formatting, and whitespace checks passed. Final review then clarified that an explicit whole-graph choice should show the screenshot-sized graph in one view when it remains within a safe node cap.
- **17:42–17:45:19 UTC** — Raised whole-graph rendering to the 2,048-node safety cap while keeping whole-flow views at the 1,200-node initial cap. Added a 1,306-node whole-graph regression case and reran the focused suite and checks. No full test suite was run.

## Implementation Details

- Added call-site parsing next to target-entry parsing in [hypothesisListNavigation.ts](../../re-vscode/webview/src/lib/hypothesisListNavigation.ts), and rendered a second clickable Listing address in [HypothesisListViewer.tsx](../../re-vscode/webview/src/components/HypothesisListViewer.tsx). Both links use the same active image identity and Listing navigation bridge.
- Added a strict parser for the length-framed `function-body.v1` subject and an owner lookup in [hypothesisGraphViewerAdapters.ts](../../re-vscode/webview/src/lib/hypothesisGraphViewerAdapters.ts). It resolves the owning entry from the DFG itself, then asks the workspace for a readable function name. If name resolution fails, the exact entry address remains the fallback label. The lookup runs as one `hypothesis.dfg_owner.resolve` operation and propagates its operation context to the RPC child spans.
- Updated [App.tsx](../../re-vscode/webview/src/components/App.tsx) so hypothesis DFG and DFG-subgraph tabs use that owner for their title and register-label enrichment. Native graph tabs continue using the active function.
- Extended [highPcode.ts](../../re-vscode/webview/src/lib/highPcode.ts) with deterministic undirected adjacency indexing, bounded neighbor batches, and an explicit visible-node set that preserves nodes during relayout.
- Updated [DfgViewer.tsx](../../re-vscode/webview/src/components/DfgViewer.tsx): hypothesis DFGs above 50 renderable nodes first show “Show whole graph” and “Show selected node whole flow”; the latter is disabled if the incoming action did not identify a valid node. Whole-graph mode renders up to 2,048 nodes at once, covering the user's 1,306-node screenshot graph. Whole-flow mode starts with a 1,200-node render cap and can reveal up to 64 adjacent nodes per click, preserving previous nodes, with a 2,048-node safety cap. Flow-scoped expansion is constrained to the selected node's complete ancestor/descendant closure.
- Added or extended focused tests in [hypothesisListNavigation.test.ts](../../re-vscode/webview/tests/hypothesisListNavigation.test.ts), [hypothesisListViewer.test.tsx](../../re-vscode/webview/tests/hypothesisListViewer.test.tsx), [hypothesisGraphViewerAdapters.test.ts](../../re-vscode/webview/tests/hypothesisGraphViewerAdapters.test.ts), [hypothesisDfgOwnerApp.test.tsx](../../re-vscode/webview/tests/hypothesisDfgOwnerApp.test.tsx), [highPcode.test.ts](../../re-vscode/webview/tests/highPcode.test.ts), and [hypothesisGraphViewers.test.tsx](../../re-vscode/webview/tests/hypothesisGraphViewers.test.tsx).

## Problems and Resolutions

- **Wrong DFG title:** The title read the global active function, which can belong to a different editor. The DFG's canonical subject already identifies its owner; resolving the subject entry fixes the title and the function identity passed for register-label enrichment.
- **Call site not navigable:** The payload already contained `callSite`; only target-entry formatting/rendering existed. Added symmetric validation and a Listing button for the call site.
- **Large graph hidden records:** The renderer had a 1,200-node limit but only suggested search. Added an explicit scope choice and a real neighbor expansion path over the complete semantic edge set. Expansion is capped to protect the webview.
- **Initial focused-test failures:** The first run exposed test-only expectation mistakes: the DFG adapter normalizes decimal operation addresses, and its SSA value IDs use a `vn.` prefix. Assertions were adjusted to the actual DTO contract; the final focused run passed.
- **Typecheck and lint iteration:** Early typechecks exposed narrowing, unsupported revision-field, and SVG attribute issues; these were corrected before final checks. ESLint found three import-order issues, which were fixed. One Prettier invocation used a mistaken `.tsx` suffix for a `.ts` file; the corrected command formatted the intended files. These were tooling/test iteration issues, not unresolved product failures.
- **Workspace setup:** `setup_multi_workspace.bat` reported that the existing shared workspace differs from its template. The customized workspace was preserved; the frontend checkout already existed and was usable.

## Validation

- **Passed — focused webview typecheck, 4 successful runs:** `pnpm --filter @recode/webview typecheck` (final run 5.24 s). Two earlier runs failed while implementation was incomplete (6.96 s and 5.42 s); other successful runs took 5.20 s, 4.96 s, 5.22 s, and final 5.24 s.
- **Passed — focused tests:** `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/hypothesisListNavigation.test.ts tests/hypothesisListViewer.test.tsx tests/hypothesisGraphViewerAdapters.test.ts tests/hypothesisGraphViewers.test.tsx tests/hypothesisDfgOwnerApp.test.tsx tests/highPcode.test.ts` — **6 files, 56 tests passed**, final run 9.94 s (Vitest reported 9.17 s). No full test suite was run.
- **Focused test iteration:** An earlier five-file run took 21.69 s and had three failing assertions across the new checks. A targeted three-file rerun took 3.92 s and isolated one remaining test expectation; the single corrected High P-Code test passed in 1.72 s. The six-file suite passed twice before the final scope adjustment (9.72 s and 10.04 s); after the 1,306-node whole-graph case was added, the six-file suite passed again in 9.94 s. The affected graph-viewer file also passed independently (4.00 s).
- **Passed — targeted ESLint:** `pnpm --filter @recode/webview exec eslint` over the 12 changed source/test files passed in 8.34 s and 7.82 s; after the final DFG adjustment, ESLint on `DfgViewer.tsx` and `hypothesisGraphViewers.test.tsx` passed in 5.69 s. The first run took 20.14 s and found three import-order errors, fixed before the passes.
- **Passed — formatting:** `pnpm exec prettier --check` over the 12 changed source/test files passed in 1.02 s; the final changed-file check passed in 0.64 s. `prettier --write` was run on changed files during implementation, including after the final scope adjustment. One invocation failed in about 0.9 s because a `.ts` path was mistakenly entered as `.tsx`; the corrected formatting command passed.
- **Passed — diff whitespace validation:** `git diff --check` passed twice on the frontend diff (0.08 s and final 0.07 s).
- **Not run:** Full frontend tests, complete repository tests, and production build. The user previously requested focused checks instead of full test runs; changes are frontend-only and were validated with targeted typecheck, behavioral tests, lint, and formatting.

## Performance and Process Reflection

- **Total wall-clock duration:** approximately 26 minutes 21 seconds, from 17:18:58 to 17:45:19 UTC.
- **Time distribution (estimated):** workspace/setup 1.5 minutes; code and contract investigation 6 minutes; editing and test development 14 minutes; waiting for checks about 2 minutes 20 seconds; final diff/report review about 2 minutes 30 seconds. The estimates sum to the observed task duration within rounding.
- **Validation command counts:** typecheck 6 runs (2 initial failures, 4 passes); focused Vitest 7 runs (2 failures during iteration, 5 passes); targeted ESLint 4 runs (1 import-order failure, 3 passes); Prettier write 4 successful invocations plus 1 corrected-path invocation after a path typo; Prettier check 2 passes; frontend `git diff --check` 2 passes.
- The 20-second lint attempt and 22-second first focused test run were worthwhile milestone checks, not repeated full suites. Later retries narrowed to the failing files/test names. No broad suite or full build was run.
- No parallel agents, extra worktrees, rebase, file contention, or duplicated implementation occurred. The only setup cost was preserving the customized workspace after the setup script offered replacement.
- A similar change would be faster by running typecheck immediately after the first UI/type changes, and by adding normalized-address/ID expectations to the fixtures before the first focused test batch.

## Final Outcome

All requested frontend behavior is implemented and covered by focused regression tests. `CALL TARGET` now exposes both call-site and target-entry Listing links; DFG and DFG-subgraph headers use their own function owner; large DFGs require a deliberate whole-graph or selected whole-flow choice; and truncated layouts can reveal adjacent graph nodes incrementally.

All focused validation passes. Whole-graph mode shows graphs of up to 2,048 nodes at once. Whole-flow mode starts at 1,200 nodes and reveals up to 64 neighboring nodes per expansion, stopping at the 2,048-node safety cap. Users can still search for deferred nodes in larger graphs. No backend behavior changed.
