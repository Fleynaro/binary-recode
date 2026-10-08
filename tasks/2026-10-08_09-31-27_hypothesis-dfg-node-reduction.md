# Hypothesis and Native DFG Node Reduction

## Task Statement

In a separate paired worktree, improve `DfgViewer.tsx` rendering for hypothesis DFGs: improve graph layout, label result edges with their storage (for example, `RAX`), and replace opaque strings such as `register:0x0` with readable register/storage labels.

The clarified requirements apply the same node-reduction model to both hypothesis DFGs and native High P-Code DFGs. Provide **Full** and **Simplified** display modes for both. In **Full**, omit standalone intermediate storage nodes for registers, `unique`/`tmp_x` temporaries, and globals; move storage names and value information onto edges. Keep entry vertices (including parameters and constants), merge equivalent parameter/constant entries into one vertex with multiple outgoing edges when possible, and preserve final storage vertices.

Always lay out disconnected graph islands in separate readable regions, including isolated components such as the `return` component shown in the first screenshot.

In **Simplified**, additionally collapse operations, initially COPY only. Remove COPY operation nodes, put one or more `COPY` labels on the resulting edge, and keep a final storage vertex. When a COPY chain follows an arithmetic operation, show the final destination on the arithmetic node (for example, `param_1 + 0x10 -> DAT_14000302c`). The overall goal is to reduce vertices by moving detail onto edges while retaining entry and final vertices.

The first user screenshot (954 by 745 pixels) shows a dark graph canvas. It contains an isolated `0x0` input feeding a `return` operation, a `DAT_14000302c` value feeding an arithmetic operation whose result edge is labeled `RAX`, and COPY operations that create repeated `DAT_14000302c` value nodes. Red arrows identify redundant intermediate `DAT_14000302c` and `RAX` storage vertices; the disconnected return island is visibly separated from the main graph.

The second user screenshot (663 by 481 pixels) is a close-up of two sequential COPY operations: `Copy RAX -> DAT_14000302c` followed by `Copy DAT_14000302c -> DAT_14000302c`, with duplicate storage vertices between and after them. Red arrows identify the COPY operations and repeated storage nodes to collapse while preserving the final storage vertex.

## Execution Timeline

- 2026-10-08 09:31:27 UTC — Started work in the existing paired worktree and created this report. The frontend and backend branches were `re-vscode/hypothesis-dfg-layout` and `re/hypothesis-dfg-layout`; both checkouts were clean before edits.
- Investigation — Inspected `DfgViewer`, the pure High P-Code layout model, hypothesis graph adapters, existing SVG interactions, and focused tests. The hypothesis adapter already supported exact same-function native register-name enrichment; the shared graph renderer still treated display mode as backend payload mode and only handled older edge-only annotations.
- Implementation — Added a shared graph projection for both sources, entry merging, storage edge labels, Simplified COPY contraction, final destination labels, identity aliases for interactions, and component-aware island packing. Added tests and synchronized webview documentation.
- 2026-10-08 09:50:47 UTC — Re-ran typecheck and focused projection/UI/viewer tests after the final assertion adjustment; all focused checks passed.
- 2026-10-08 09:52:56 UTC — Started the complete webview test suite. It passed all 321 tests in 122.38 seconds.
- 2026-10-08 09:58:31 UTC — Completed paired-worktree status review and finalized this execution report.
- Final validation — The production build succeeded; the final diff and whitespace check were reviewed.

## Implementation Details

- [`highPcode.ts`](../re-vscode/webview/src/lib/highPcode.ts) owns the source-independent Full/Simplified topology, entry merging, readable storage labels, COPY route contraction and provenance, identity aliases, connected-component packing, and projected node counts. Native mode remains top-to-bottom by default; hypothesis mode can choose orientation from packed island bounds. Source records remain available for details and search.
- [`DfgViewer.tsx`](../re-vscode/webview/src/components/DfgViewer.tsx) requests one complete native SSA payload, offers Full/Simplified controls for both graph sources, uses projection-aware large-graph counts, and redirects focus, selection, search, and subgraph actions through merged/hidden identities.
- [`hypothesisGraphViewerAdapters.ts`](../re-vscode/webview/src/lib/hypothesisGraphViewerAdapters.ts) continues to enrich hypothesis register values from exact same-function native storage matches; unmatched opaque storage tokens receive readable space/offset fallbacks in the shared renderer.
- [`highPcode.test.ts`](../re-vscode/webview/tests/highPcode.test.ts) covers Full intermediate-node removal, equivalent entry merging, storage edge labels, opaque-register cleanup, COPY-chain contraction/provenance/final outputs, and separated islands in both directions. [`ui.test.tsx`](../re-vscode/webview/tests/ui.test.tsx) and [`hypothesisGraphViewers.test.tsx`](../re-vscode/webview/tests/hypothesisGraphViewers.test.tsx) cover mode behavior and interactions.
- [`webview/README.md`](../re-vscode/webview/README.md), [`components/README.md`](../re-vscode/webview/src/components/README.md), and [`lib/README.md`](../re-vscode/webview/src/lib/README.md) describe the shared projection.
- No backend or C++ files changed. All code changes are in the paired frontend checkout; this report is the only backend-worktree change.

## Problems and Resolutions

- The first combined focused run reported 15 failures across 65 tests. Two causes were identified: the viewer still gated its canvas on a backend graph-mode response although Full/Simplified are local projections of one full payload, and category focus tried to emphasize hidden storage aliases as though they were visible values. The viewer now renders from the full payload and category focus only emphasizes retained value nodes; focused reruns passed.
- A later UI assertion queried `data-edge-label` on the SVG path, although the renderer places that attribute on the label text element. The assertion was corrected to check the path separately and query `text[data-edge-label]`; the focused UI rerun passed.
- Two PowerShell search commands initially misparsed embedded quotes, and an early patch hunk did not match the current source context. The searches and patch were rerun with corrected quoting/smaller patch context; each command retry took less than one second and caused no code changes or lost work.
- Malformed COPY endpoints and cycles retain a visible diagnostic endpoint instead of being contracted into a dangling edge. This is a deliberate robustness fallback.
- Register aliases reuse native names only for exact same-function storage matches. If no native alias or semantic register name is available, the display uses a readable space/offset description; a numeric offset alone cannot identify a physical register name.

## Validation

- `pnpm --filter @recode/webview typecheck` — passed three times during implementation; the final invocation completed successfully (about 7 seconds including a concurrent diff check).
- `pnpm --filter @recode/webview exec vitest run tests/highPcode.test.ts --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — final focused run passed 30/30 tests in 1.65 seconds. It was also run once earlier and passed 30/30.
- `pnpm --filter @recode/webview exec vitest run tests/ui.test.tsx -t "selects a High P-Code node|shows contracted SSA provenance|focuses a selected node|focuses the whole data flow|highlights only matching nodes|keeps the graph viewport|renders intermediate temporaries|projects the native graph" --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — passed 8 selected tests; 20 unrelated tests were skipped; Vitest duration 5.32 seconds.
- `pnpm --filter @recode/webview exec vitest run tests/hypothesisGraphViewers.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — passed 7/7 tests; Vitest duration 4.90 seconds.
- `pnpm --filter @recode/webview test` — passed all 33 test files and 321 tests; Vitest duration 122.38 seconds.
- `pnpm --filter @recode/webview build` — passed; Vite transformed 1,795 modules and built in 640 ms. It emitted the advisory that the minified JS chunk is 872.38 kB (251.51 kB gzip), above the 500 kB threshold.
- `git diff --check` — passed after implementation and again after documentation updates.
- Formatting/lint tools were not run because they were not requested. No backend/C++ build was needed because no backend/C++ source changed.

## Performance and Process Reflection

- Total wall-clock duration: 27 minutes 4 seconds from 2026-10-08 09:31:27 UTC to final review at 09:58:31 UTC, measured from task start/end timestamps.
- Estimated phase allocation: investigation about 4 minutes; editing about 13 minutes; focused validation and build commands about 2 minutes; waiting for the complete test suite about 2 minutes; remaining time was code review, reporting, and tool communication. Phase estimates are rounded from work milestones and command runtimes.
- Validation counts: typecheck 3 runs; focused `highPcode.test.ts` 2 passing runs plus the initial combined failing run; selected UI tests rerun after the label-selector correction and passed; hypothesis viewer tests rerun and passed; complete test suite 1 passing run; production build 1 passing run; `git diff --check` 2 passing runs.
- The initial combined test run cost about 49 seconds before the rendering/focus assumptions were fixed. The complete webview suite was intentionally run once at the final milestone rather than repeated during iteration; its reported duration was 122.38 seconds. The production build took 640 ms.
- No agents, worktree conflicts, rebases, blocked files, setup delays, or duplicated implementation were involved. A small amount of time was lost to two PowerShell quoting mistakes and one patch-context retry.
- For similar work, begin with a fixture that exercises both graph sources and both modes, then run pure projection tests before React interaction tests; this would expose local-vs-backend mode assumptions before the first combined batch. The shared projection also prevents source adapters from duplicating layout rules.

## Final Outcome

- Implemented both modes for native and hypothesis DFGs. Full hides intermediate storage nodes and reports their labels on edges; equivalent parameter/constants share entry nodes; terminal storage remains visible; independent islands are packed apart in either orientation.
- Simplified also contracts valid COPY operations, labels resulting routes with COPY steps, keeps final storage nodes, displays ultimate destinations on producer operations, and retains bypassed operation/value provenance for details.
- Register aliases reuse exact native storage matches where available; opaque `space:offset` labels are replaced with readable fallbacks. Search, selection, focus, category highlighting, and subgraph actions resolve through projected identities.
- All relevant focused checks, the complete 321-test webview suite, the production build, and `git diff --check` passed. The build still emits its chunk-size advisory, and physical names remain unavailable when the payload provides no semantic or native alias.
- No follow-up work is required for the requested behavior. The changes remain uncommitted in the existing paired worktree for review.
