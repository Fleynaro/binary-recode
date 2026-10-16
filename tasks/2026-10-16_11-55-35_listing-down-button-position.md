# Listing Down Control Position Stability

## Task Statement

Investigate and fix the listing's lower step-scroll button, which still jumps vertically instead of remaining at the bottom of the visible listing scrollbar. The previous absolute positioning did not solve the issue: the user reports that the button alternates between the correct location and a position slightly above it. Inspect the attached screenshot and trace the actual viewport/container sizing and positioning logic; make the button stable at the real visible bottom edge.

The user attached a Code/Data Listing screenshot showing the down chevron several dozen pixels above the listing's bottom edge; a red arrow points at the displaced button.

## Execution Timeline

- 2026-10-16 11:55:35 UTC — Created this report before source investigation.
- 2026-10-16 11:56 UTC — Traced the vertical mismatch: the scroll viewport was nested below the optional pinned function header, while the scrollbar remained beside the whole column. Its bottom button therefore used a taller, differently positioned parent.
- 2026-10-16 11:57 UTC — Moved the scrollbar into the same flex row as the viewport, below the pinned header, and removed the scrollbar's separate pixel height so flex stretching follows the viewport bounds.
- 2026-10-16 11:58–12:00 UTC — Added a regression assertion for the pinned-header layout. The first broader focused run exposed a test selector mistake; corrected it to select the scrollbar container rather than its inner ARIA track.
- 2026-10-16 12:01 UTC — Reran the focused regression and scrollbar tests, typecheck, and diff check successfully.

## Implementation Details

The listing now uses an outer column for the optional pinned header and a content row beneath it. The viewport and custom scrollbar are siblings in that row, so the scrollbar's absolutely positioned endpoint buttons share the viewport's actual vertical start and end. The scrollbar root explicitly stretches to the row height instead of applying the separately measured `viewportSize` as an inline height; `viewportSize` remains in use for scroll range calculations.

- [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) places the viewport and scrollbar in a shared row below the pinned function header.
- [`ListingScrollbar.tsx`](../../re-vscode/webview/src/components/ListingScrollbar.tsx) relies on flex stretching for its visible bounds while retaining `viewportSize` for scroll geometry.
- [`codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx) verifies the pinned header sits above that shared row and the scrollbar root stretches beside the viewport.

## Problems and Resolutions

The first focused run failed because the regression test queried `role="scrollbar"`, which identifies the inner thumb track rather than the outer scrollbar container. The large assertion diff also triggered a Vitest worker update timeout after the test failure. The implementation itself typechecked; the test now queries `.listing-scrollbar`, and the focused regression passes. No product-code defect was found by that failed run.

## Validation

- `pnpm exec vitest run tests/codeDataListing.test.tsx tests/listingScrollbar.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — 99.42 seconds; 40 tests passed and the new regression assertion failed on the incorrect selector. Vitest then reported an `onTaskUpdate` worker timeout while printing the oversized assertion diff. This was a test-query issue, not an application failure.
- `pnpm exec vitest run tests/codeDataListing.test.tsx -t "pins the current function header and switches it as the listing scrolls" --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — rerun twice after the selector correction; both passed (3.75–4.09 seconds reported by Vitest, 5.39–5.64 seconds wall time from the command runner). One test ran; 37 unrelated cases were skipped.
- `pnpm exec vitest run tests/listingScrollbar.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — rerun twice; all 3 tests passed each time (2.01–2.20 seconds reported by Vitest, 3.42–4.13 seconds wall time from the command runner).
- `pnpm --filter @recode/webview typecheck` — passed twice (9.31–14.11 seconds reported by the command runner).
- `git diff --check` — passed; no whitespace errors.
- No production build or manual VS Code visual check was run; the focused layout regression, scrollbar suite, and TypeScript check cover the changed structure and component contract.

## Performance and Process Reflection

Total wall-clock duration was approximately 5 minutes 58 seconds, from report creation at 11:55:35 UTC to final verification at 12:01:33 UTC. Investigation took about 1 minute, source/test edits about 1 minute, and command execution plus waiting about 2 minutes; the remainder was review and report maintenance. The broad focused test command was run once and consumed 99.42 seconds because the full listing component suite is slow in this environment. After it exposed a selector mistake, validation was narrowed to the single pinned-header regression instead of repeating the entire suite. The filtered regression command ran twice, the scrollbar suite ran twice, typecheck ran twice, and `git diff --check` ran twice. There were no setup, worktree, agent, or merge conflicts. For a similar layout adjustment, adding the parent/child layout assertion before running a full component file would have avoided the expensive first run.

## Final Outcome

The lower step-scroll button is now anchored through flex layout to the exact visible viewport row, including when a pinned function header is shown. The regression assertion and focused validation pass. Remaining limitation: the rendered VS Code UI was not manually inspected in this task.
