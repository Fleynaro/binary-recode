# Listing Flow-Arrow Trace Recheck

## Task Statement

Inspect Listing traces from the running `dev:extension:gta5` profile after the latest flow-arrow navigation change, determine why clicking the JMP arrow at `0x14002590F` still navigates to the wrong location even though clicking its operand address works, undo the ineffective change, and fix the navigation based on trace evidence.

The user attached screenshots in this task chain. One shows `JMP` at `0x14002590F` targeting `0x140628814`; another earlier screenshot shows `JMP` at `0x140025902` targeting `0x140FF405C`, followed by the Listing at `0x140FF3EBD`, which is not the intended destination.

## Execution Timeline

- 2026-11-13 19:54:44 UTC: Started the trace recheck and created this report.
- Queried Grafana Tempo for the active `recode-vscode` Listing flow-arrow operations and their viewport-alignment events. The retrieved alignment events requested row `1,645,764`; one exhausted 12 attempts without mounting the target and ended with mounted rows starting at `1,649,531`, while another mounted the target but retained a `-142.375 px` offset at a scroll scale of about `184.7`.
- Rechecked Grafana later in the task; the earlier trace IDs were no longer retrievable and the current 24-hour search returned no results. Used the retrieved event payloads above together with the current frontend and host-validation code.
- Restored the pre-attempt `flowNavigationTarget` behavior from the frontend `HEAD`, undoing the uncommitted change that forced every flow-arrow click to its target.
- Traced the large-list alignment math: rendered rows are positioned relative to the logical viewport, while only native scroll input/output is compressed. The alignment helper incorrectly multiplied local DOM pixel error by the global scroll scale.
- Updated endpoint selection to consult the bounded set of mounted rows when collapsed ranges make the logical viewport midpoint misleading. Added navigation expansion for a folded destination function.
- Renamed flow trace keys to pass the extension-host allowlist and added assertions for the edge, endpoint, and chosen row.
- Launched `pnpm run dev:extension:gta5`; frontend/extension compilation succeeded, the cached backend and existing GTA5 project were reused, and the Extension Development Host started.
- Ran the requested `dev:extension:gta5` integrated launch after the focused tests and checks passed. The frontend and extension compiled; the existing real backend build and GTA5 project were reused; the VS Code Extension Development Host started successfully.

## Implementation Details

- In `../re-vscode/webview/src/listing/viewportAlignment.ts`, removed the global scroll-scale multiplier from correction of a mounted row. For a rendered row, its client position changes one pixel per logical local scroll pixel because the row is rebased against the current viewport; scaling that correction by the global ratio overshoots the target on the 56.8-million-row GTA5 listing.
- In `../re-vscode/webview/src/components/CodeDataListing.tsx`, retained the original bidirectional `flowNavigationTarget` choice and passed the actual nonzero-height mounted-row set to it. This lets a visible source follow an offscreen/folded target even when hidden logical rows skew the range midpoint. Revealing a row inside a collapsed function now expands that function before loading and aligning the target.
- In the same component, flow navigation now emits `nav_kind`, `flow_edge_id`, `flow_from_row`, `flow_to_row`, and `flow_endpoint`, and labels its operation `listing.navigation.flow_arrow`. These bounded field names pass the host's existing allowlist.
- Added regression coverage in `../re-vscode/webview/tests/viewportAlignment.test.ts`, `../re-vscode/webview/tests/listingEdges.test.ts`, and `../re-vscode/webview/tests/codeDataListing.test.tsx`. Updated `../re-vscode/extension/tests/protocolBridge.test.ts` to verify safe flow metadata reaches the extension host while the rejected legacy key is dropped.

## Problems and Resolutions

- The prior attempt changed arrows to always select the target, which did not address the viewport error. The user asked to undo it; the frontend was restored to the bidirectional helper before implementing the corrected viewport behavior.
- Grafana showed the wrong visual destination despite the correct requested row. The scale multiplier in `alignListingRowInVisibleViewport` used the native-scroll compression ratio for a row whose local DOM coordinates were already logical. Replaced it with a one-to-one local correction and covered it with a focused test.
- The first folded-destination regression exposed that the old helper used the midpoint of a logical range that included thousands of hidden rows. Selection now checks which edge endpoints are actually mounted before applying midpoint heuristics.
- Trace metadata from the failed attempt used the key `navigation_source`, which the host validator rejects, dropping the whole event. Replaced it with allowlisted names and added a host-boundary test.
- A broad `CodeDataListing` test run took about 115 seconds and reported one failure in the test's operation-list assertion because viewport-alignment tracing adds its own operation. The assertion was narrowed to flow-arrow operations; the focused flow test then passed. No production failure remained from that run.

## Validation

- Passed: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/codeDataListing.test.tsx -t "expands a folded destination function|keeps a clicked flow arrow in place while navigation refreshes the local edge window"` (2 selected tests; 2 passed).
- Passed: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/codeDataListing.test.tsx -t "keeps a clicked flow arrow"` (1 selected test; 1 passed).
- Passed: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/viewportAlignment.test.ts tests/listingEdges.test.ts` (26 tests passed).
- Passed twice: `pnpm --filter recode-vscode exec tsx --test tests/protocolBridge.test.ts` (19 tests passed on each run).
- Passed: `pnpm typecheck` (contracts build and both webview/extension TypeScript checks).
- Passed: `pnpm exec prettier --check webview/src/components/CodeDataListing.tsx webview/src/listing/edges.ts webview/src/listing/viewportAlignment.ts webview/tests/codeDataListing.test.tsx webview/tests/listingEdges.test.ts webview/tests/viewportAlignment.test.ts extension/tests/protocolBridge.test.ts`.
- Failed first formatting check, then fixed with Prettier: the component and alignment helper needed line wrapping.
- A combined run of the entire `codeDataListing.test.tsx` file and viewport tests took 114.84 seconds. It reported 83 passing tests and one test-only failure caused by including the separate alignment operation in an expected flow-operation array; this was corrected and the focused arrow regression passed. The expensive full-file check was not repeated.
- Passed: `pnpm run dev:extension:gta5` from `C:\RE\re-vscode` (9.31 seconds). Frontend and extension builds completed, the cached backend build and existing GTA5 project were reused, and the VS Code Extension Development Host launched. Vite emitted its existing large-chunk advisory; the command exited successfully.

## Performance and Process Reflection

- Investigation used the requested trace evidence plus the local frontend/transport validators. The first combined component test run was unnecessarily broad and took 114.84 seconds; later narrow test-name filters completed in about 3–4 seconds. The pure geometry/edge tests took about 2 seconds and the protocol bridge test about 1–6 seconds.
- Total wall-clock time was 32 minutes 28 seconds (2026-11-13 19:54:44–20:27:12 UTC). Editing and investigation subtotals were not separately timed; approximate allocation is 17 minutes for trace/code investigation, 8 minutes for implementation and test updates, 3 minutes for validation commands, and 4 minutes for report/tool coordination.
- TypeScript validation took about 11 seconds. Prettier initially reported two formatting issues; formatting and the passing recheck took about 2 seconds. The integrated GTA5 build/launch took 9.31 seconds.
- The initial narrow component test run took 5.2 seconds and exposed two test issues: logical-range midpoint selection over a folded span and reading the last trace event after the separate alignment event. These were corrected, then the focused Listing tests passed. The first full component test took 114.84 seconds and exposed a separate test assertion mismatch; it was not repeated.
- No backend source build, database walk, or project-wide listing scan was run; the launch script reused the current backend build. No parallel agents or worktrees were used. Filtering the large UI test file by name from the start would have avoided the 115-second broad run.

## Final Outcome

- The ineffective always-target arrow change has been undone. Flow arrows again use bidirectional endpoint selection, corrected for collapsed logical ranges; mounted-row alignment no longer multiplies local pixel errors by the large-list native-scroll scale. Folded destinations expand before reveal, and safe edge metadata is now visible to Grafana.
- Focused regression tests, host telemetry validation, TypeScript checks, formatting, and `pnpm run dev:extension:gta5` all passed. The user can verify behavior in the newly launched profile.
- No broader user-interface E2E was run. The previously retrieved traces are no longer available for another Grafana query; the next arrow click in the relaunched profile should emit the corrected `listing.navigation.flow_arrow` trace attributes.
