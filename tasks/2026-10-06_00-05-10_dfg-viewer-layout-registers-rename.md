# Hypothesis DFG Layout and Register Labels

## Task Statement

In `re-vscode/webview/src/components/HighPcodeViewer.tsx`, fix graph layout for hypothesis-backed DFGs and check CFG rendering as well; native graph layout is reportedly correct, but some hypothesis graphs collapse into a tiny horizontal strip (as in the screenshot), potentially across other functions too. Improve hypothesis DFG value labels so registers display readable names instead of raw `register:0x8`-style identities, matching native rendering. Rename the `HighPcodeViewer` React component and source file to `DfgViewer` everywhere in the frontend.

The user attached a screenshot of the ReCode Hypotheses DFG Viewer. The toolbar reports 9 nodes and 8 edges, but the graph is laid out as a very small horizontal row near the bottom of a large empty canvas. The user says this is hypothesis-specific and native rendering is normal. The screenshot is of a hypothesis DFG; CFG behavior must also be checked. The requested register-label example is currently an unclear `register:0x8`, while native mode shows readable register names.

## Execution Timeline

- 2026-10-06 00:05 UTC — Started task; checked the clean paired frontend worktree and located the viewer, adapter, tests, and prior hypothesis graph-viewer work.
- 2026-10-06 00:10 UTC — Confirmed native and hypothesis DFGs share `layoutHighPcode`, but hypothesis rows do not provide a stable vertical source for shallow graphs. The screenshot's nine-node/eight-edge graph is susceptible to an extreme aspect ratio when most nodes occupy one rank.
- 2026-10-06 00:14 UTC — Traced opaque register labels to empty `HypothesisGraphValue.highVariableName`; the hypothesis DTO only carries register space/offset. Native `highPcode/get` supplies readable labels, so the exact function identity must be carried separately into pinned hypothesis panels to avoid using ambient editor selection.
- 2026-10-06 00:25 UTC — Added adaptive TB/LR high-Pcode layout for hypothesis graphs while preserving native TB layout, introduced function-context propagation through pinned panel messages, and started DfgViewer source/file rename.
- 2026-10-06 00:37 UTC — Added native register-label enrichment with exact/unique storage matching and tests for adaptive layout, register aliases, and CFG layout geometry; final compilation and UI verification are next.
- 2026-10-06 00:42 UTC — Corrected the first validation findings: forwarded layout direction when manually repositioning edges, changed the DFG fixture to represent an unnamed register, rebuilt the contracts package, and fixed the resulting import/type checks.
- 2026-10-06 00:45 UTC — Focused Webview tests (59), package typechecks, ESLint, extension builds, and protocol tests passed.
- 2026-10-06 00:47 UTC — The VS Code extension-host suite passed all 10 tests with the function-context panel metadata changes. Restored/removed integration-harness fixture settings/tasks and ran final formatting/diff checks.

## Implementation Details

- `layoutHighPcode` previously always placed graph rank across vertical rows. Hypothesis graphs now pass `direction: 'auto'`; the layer-size aspect estimator chooses LR for shallow/wide DAGs and TB for deep/narrow graphs. Native graphs still use the established TB default. LR gets direction-aware orthogonal routing in [`highPcode.ts`](../../re-vscode/webview/src/lib/highPcode.ts).
- Pinned DFG panels now carry a dedicated hypothesis-function identity, separate from the active native-function selection, through [`OpenHypothesisDerivedGraphMessage`](../../re-vscode/contracts/src/index.ts), [`analysisPanels.ts`](../../re-vscode/extension/src/analysisPanels.ts), [`main.tsx`](../../re-vscode/webview/src/main.tsx), and [`App.tsx`](../../re-vscode/webview/src/components/App.tsx). List and provenance navigation preserve this optional context so the DFG resolver never guesses from unrelated global selection.
- Renamed the file/export from `HighPcodeViewer` to [`DfgViewer.tsx`](../../re-vscode/webview/src/components/DfgViewer.tsx) and updated source, tests, and the current Webview README. High P-Code remains the native graph mode/feature name.
- `loadHypothesisDataFlowGraph` uses the exact optional function ID to read native High P-Code values only when a register value lacks `highVariableName`. It prefers matching ID plus exact storage; a storage-only native alias is accepted only when unique. Failed optional enrichment keeps the graph renderable with its explicit storage fallback. See [`hypothesisGraphViewerAdapters.ts`](../../re-vscode/webview/src/lib/hypothesisGraphViewerAdapters.ts).
- CFG still uses its independent native `layoutCfg` path. Added a hypothesis-CFG geometry assertion; no CFG layout change was needed.
- Adaptive hypothesis orientation is also applied when a truncated layout is expanded for a search result; native graph positions and edge-routing default remain top-to-bottom.

## Problems and Resolutions

- Frontend worktree was clean at task start. Preserve existing native graph behavior while correcting the hypothesis path.
- No live RPC backend was discoverable during investigation, so the screenshot's exact graph records could not be queried. Regressions are covered with a nine-node/eight-edge shallow DFG fixture and exact native register-value fixtures instead.
- The first combined UI run failed one new label-enrichment assertion because the test DFG register still had a non-empty `highVariableName`, so the optimized adapter correctly skipped the extra native graph request. Clearing the fixture name exercised the intended native alias path; all 59 focused Webview tests then passed.
- Initial Webview typecheck caught one manual-drag edge-route call missing the new direction argument; updated it to compare x-coordinates for LR layouts and pass the retained layout direction.
- Initial extension typecheck/lint read the previously built `@recode/contracts/dist` declarations, which predated the new optional `functionId` message fields. Building the contracts package refreshed declarations; extension typecheck, test compile, and lint then passed. The same lint run also found one App import-order issue, which was corrected.
- The VS Code extension-host suite emitted existing environment warnings for disabled TLS verification and absent `media/recode.svg`; the 10 tests passed. It generated fixture settings/tasks, which were inspected and restored/removed after the run.

## Validation

- `pnpm --filter @recode/contracts build` — passed in 1.12 seconds.
- `pnpm --filter @recode/webview test -- highPcode.test.ts hypothesisGraphViewerAdapters.test.ts hypothesisGraphViewers.test.tsx ui.test.tsx` — first run failed one new enrichment assertion (58/59 tests passed) in 62.91 seconds; after correcting the fixture, passed all 59 tests across 4 files in 40.63 seconds.
- `pnpm --filter @recode/webview typecheck` — initial run failed in 11.34 seconds due one missed edge-routing argument; after correction, passed in 7.85 seconds.
- `pnpm --filter recode-vscode typecheck` — initial run failed in 4.21 seconds against stale generated contracts declarations; after the contracts build, passed in 3.78 seconds.
- `pnpm --filter recode-vscode exec tsc -p test/tsconfig.json --noEmit` — passed twice, in 1.88 seconds per run.
- `pnpm --filter recode-vscode exec tsx --test tests/protocolBridge.test.ts tests/functionHypothesisRoot.test.ts` — passed twice, 11 tests each run, in 6.38 and 1.96 seconds.
- ESLint across all changed contracts, extension, Webview, and test files — first invocation reported stale-contract unsafe-argument errors and one import-order issue (56.92 seconds); after rebuilding contracts and fixing import order, passed in 13.82 seconds.
- `pnpm --filter @recode/webview build` — passed in 1.56 seconds; emitted the existing >500 kB warning with a 797.19 kB minified JavaScript chunk.
- `pnpm --filter recode-vscode build` — passed in 2.94 seconds.
- `pnpm --filter recode-vscode test:integration:vscode` — passed all 10 extension-host tests in 14.31 seconds.
- Prettier writes/checks and `git diff --check` passed. The final fixture status was clean; only the 18 intended implementation/test/documentation paths remain.
- The full Webview suite was not run; the four directly affected UI/layout suites (59 tests), contract/protocol tests (11), typechecks, lint, builds, and extension-host integration cover the changed paths.

## Performance and Process Reflection

The report was created at 2026-10-06 00:05:10 UTC and final verification completed at 00:48:42 UTC: approximately 43 minutes 32 seconds total wall-clock.

- Approximate work split based on milestones: 540 seconds tracing layout, DTO, and navigation context; 1,380 seconds editing/renaming and adding tests; about 155 seconds measured validation wait after command parallelism; and 537 seconds correcting early failures, reviewing the diff, cleaning the test fixture, and updating this report. Phase totals are estimates; individual command durations above are measured.
- Fast focused feedback caught one test-fixture issue, one missed route parameter, and stale generated contract declarations before the final builds/integration run. No agents, worktree conflicts, rebase, or dependency setup were involved.

## Final Outcome

- Hypothesis DFG graphs now auto-select the orientation with a less extreme aspect ratio; native High P-Code retains TB layout. Hypothesis CFG layout was checked and remains on its independent hierarchical layout path.
- Hypothesis DFG registers use readable names from the exact compatibility function's native values when ID/storage matching is unambiguous; missing or ambiguous context retains the existing explicit storage fallback rather than guessing.
- Renamed the viewer component/file and current source references to `DfgViewer`. Focused UI/layout tests (59), protocol tests (11), all typechecks/lint/builds, extension-host tests (10), formatting, and diff checks pass. Full Webview suite was intentionally not run; the bundle-size warning remains non-fatal.
