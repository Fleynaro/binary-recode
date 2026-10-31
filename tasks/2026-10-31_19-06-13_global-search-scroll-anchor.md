# Execution Report: Stable Listing Navigation Under Pinned Headers

## Task Statement

Fix incomplete Listing navigation from Global Search. After selecting a global variable or function, its destination sometimes remains partly hidden under the yellow pinned section header because the rendered Listing geometry changes after navigation begins. The fix must cover functions and global variables, including destinations in unloaded regions, and must reliably leave the selected destination visible below sticky headers after the Listing finishes rendering.

The user attached a screenshot where Global Search has navigated to an address in `.rdata`, but the target content appears clipped beneath the yellow pinned section header. The user reports the same behavior when selecting a function and describes the current positioning as an estimate that becomes invalid as the Listing's actual size changes.

## Execution Timeline

- **2026-10-31 19:06:13 UTC** - Started this follow-up and created the report before editing.
- **19:06-19:08 UTC (approx.)** - Reviewed the previous header-alignment implementation and sparse virtualizer. Grafana Loki showed recent navigation events ending with `aligned=true` after one attempt, while source inspection showed row measurements can continue asynchronously afterward. `rpc-agent discover` found no live runtime instance.
- **19:08-19:09 UTC (approx.)** - Added a virtualizer regression for a late height change in the overscan row immediately before a navigated destination. It failed as expected: the target offset stayed at 13000 instead of moving to 13024 with the measured prefix.
- **19:09-19:10 UTC (approx.)** - Added a persistent one-index measurement anchor to programmatic row navigation, retained it across measurement-key/width invalidation, and released it on manual scroll input. The first combined test run caught a stale virtual-item assertion in the test after the intentional animation-frame stub; adjusted the assertion to inspect synchronous offset and total-size state.
- **19:10-19:11 UTC (approx.)** - Focused Listing and helper tests passed. A broader three-file run produced no output for 40 seconds and was stopped; the complete virtualizer test file then passed independently.
- **19:11-19:12 UTC (approx.)** - Typecheck and ESLint passed, `git diff --check` passed, and `pnpm run dev:extension:real:migration` built the frontend and started the VS Code Extension Development Host.
- **19:13 UTC** - Performed the final source/status and report checks; `git diff --check` remained clean.

## Implementation Details

Updated [virtualizer.ts](../../re-vscode/webview/src/listing/virtualizer.ts) so `scrollToIndex` records its destination as the current measurement anchor. When any earlier mounted row changes height, the virtualizer now adjusts its logical offset by the same height delta. This keeps the selected row at the position established by header-aware alignment while late row measurements arrive, including changes inside overscan that the old top-of-range check missed. The anchor uses one integer of additional state, adds constant work per changed row, and does not scan or retain listing rows.

The anchor also survives a measurement-key or width reset by preserving the destination's current viewport-relative position while the sparse height index is rebuilt. It is released for manual wheel, pointer, keyboard, native-scrollbar, and free-form logical-offset scrolling. Because Global Search and function navigation both use the same `scrollToIndex`/reveal path, the behavior covers both kinds of destination.

Updated [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx) to release the navigation anchor when the user starts interacting with the viewport. Added virtualizer regression tests in [virtualizer.test.ts](../../re-vscode/webview/tests/virtualizer.test.ts) for late overscan measurement, explicit anchor release, and layout measurement invalidation. Existing Global Search header-alignment coverage remains in [codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx).

## Problems and Resolutions

- Grafana Loki showed recent `listing.navigation.viewport_alignment_completed` events reporting `aligned=true`, usually after one attempt, with zero measured header overlap. The event was emitted immediately after the initial DOM correction, before later ResizeObserver-driven row measurements. Source review identified the underlying drift: `rangeAt(...).startIndex` includes overscan, so a changed row before the selected row but still inside overscan did not satisfy the old `index < currentFirst` preservation condition. Added a semantic destination anchor so each later prefix-height delta is applied to the logical scroll offset as well.
- The new regression failed against the original code with an exact 24-pixel drift (`expected 13024, received 13000`); it passed after the virtualizer began preserving the selected row.
- The first combined focused test attempt after adding the release assertion failed because the test read cached virtual-item geometry before its stubbed animation-frame invalidation. The synchronous scroll offset was already correct. The assertion now checks the logical document size and offset instead; the focused suite passes.
- Running all three related test files together produced no output for 40 seconds. The command was cancelled. This was not a reported assertion failure; focused navigation tests and the full virtualizer test file pass independently. No full component suite result is claimed.
- `rpc-agent discover` found no live runtime RPC instance. Used the existing read-only Grafana traces/logs and local regression tests instead of a live backend operation.

## Validation

From `C:\RE\re-vscode\webview`:

- `pnpm exec vitest run tests/virtualizer.test.ts tests/codeDataListing.test.tsx tests/viewportAlignment.test.ts --pool=forks --maxWorkers=1 --minWorkers=1 -t "keeps the programmatically navigated row anchored|preserves a navigated row through width or display-layout measurement invalidation|keeps an unloaded global-search destination below its pinned section header|pins the current function header|navigates a global-search target|listing viewport alignment"` - passed: 9 tests, 76 skipped; Vitest duration 4.45 seconds.
- `pnpm exec vitest run tests/virtualizer.test.ts --pool=forks --maxWorkers=1 --minWorkers=1` - passed: all 10 tests; Vitest duration 1.66 seconds.
- `pnpm run typecheck` - passed in 8.11 seconds.
- `pnpm exec eslint src/listing/virtualizer.ts src/components/CodeDataListing.tsx tests/virtualizer.test.ts` - passed in 11.80 seconds with four existing React Hook dependency warnings in `CodeDataListing.tsx` and no errors.
- `git diff --check` - passed.
- `pnpm run dev:extension:real:migration` from `C:\RE\re-vscode` - exited successfully in 13.84 seconds. The frontend production build completed; the unchanged real backend build was reused; VS Code Extension Development Host started in migration mode. As before, no source archive was configured, so the launcher created an empty migration destination. Vite printed its existing large-chunk advisory, but the build succeeded.

Failed/unfinished validation commands:

- Initial regression run against the old implementation - failed as intended in 1.97 seconds of command wall time (Vitest duration 1.07 seconds), showing the 24-pixel target drift.
- First combined regression attempt after adding the anchor-release assertion - failed in 5.50 seconds of command wall time (Vitest duration 4.59 seconds) because the test inspected cached geometry before a queued animation-frame render; assertion corrected.
- `pnpm exec vitest run tests/virtualizer.test.ts tests/codeDataListing.test.tsx tests/viewportAlignment.test.ts --pool=forks --maxWorkers=1 --minWorkers=1` - emitted only the Vitest startup line for 40 seconds, then was cancelled. This broad combined run did not produce a test result.

C: had 16.6 GB free before the build and 16.16 GB after it.

## Performance and Process Reflection

Elapsed wall time was about 7 minutes 12 seconds from 19:06:13 to 19:13:25 UTC. Investigation took about 2 minutes, implementation and regression development about 2 minutes, and validation plus launch about 3 minutes. Validation used one red regression (1.97 seconds wall), one failed focused iteration (5.50 seconds), one passing focused run (5.36 seconds; Vitest reported 4.45 seconds), the full virtualizer file (3.30 seconds wall; Vitest reported 1.66 seconds), typecheck (8.11 seconds), ESLint (11.80 seconds), and migration build/launch (13.84 seconds). The combined three-file suite was attempted once and cancelled after 40 seconds without output; no repeated expensive full suite was run. No backend work or large-binary benchmark was needed because the change is frontend-only and adds O(1) anchor state with constant work per row measurement. No agents or worktrees were used. C: retained over 16 GB free after the build. A faster follow-up would add a reusable test harness for advancing ResizeObserver and animation-frame callbacks, avoiding the stale-geometry assertion retry and making the combined suite's silent stall easier to isolate.

## Final Outcome

Programmatic navigation now keeps the selected Listing row fixed as preceding rows are measured, including function and global-variable destinations selected through Global Search. Header-aware alignment establishes the visible position; the virtualizer preserves that exact row position through late measurement and geometry invalidation. Manual scrolling releases the anchor. Focused tests, the complete virtualizer test file, typecheck, lint, frontend build, and migration-mode launch succeeded. The broader three-file suite was cancelled after a 40-second silent stall; this remains the validation limitation. The migration launcher used its empty default destination because no archive path was supplied.
