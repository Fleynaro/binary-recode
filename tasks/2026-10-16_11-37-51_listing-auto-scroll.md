# Listing Scrollbar Stability and Middle-Mouse Auto-Scroll

## Task Statement

Stabilize the listing's lower step-scroll button so it remains anchored to the bottom of the scrollbar container as the listing content and viewport change. Add middle-mouse-button auto-scroll to the listing: pressing the mouse wheel should show a special cursor and a visible anchor; moving the pointer above or below that point should scroll the listing in the corresponding direction. The interaction must continue to use the shared virtualized listing viewport, including expanded P-Code rows, and provide clear ways to stop auto-scroll.

The user attached a screenshot of the Code/Data Listing with its scrollbar rail at the right edge; a red arrow points to the lower step-scroll button near the bottom of the listing.

## Execution Timeline

- 2026-10-16 11:37:51 UTC — Created this report before source investigation.
- Around 11:38 UTC — Located the frontend checkout with `scripts/show_project_paths.bat`; inspected `ListingScrollbar`, `CodeDataListing`, existing component tests, styles, and frontend agent instructions.
- Around 11:39–11:42 UTC — Moved the step buttons to absolute viewport-edge positions, inset the thumb track between them, and added the listing auto-scroll hook, global cursor style, anchor indicator, and component documentation.
- Around 11:42–11:45 UTC — Added focused tests for auto-scroll direction, activation anchor, cancellation, scroll boundaries, and scrollbar edge positioning. Replaced an unsupported test helper event constructor after the first run exposed the mismatch.
- 2026-10-16 11:47:07 UTC — Final focused checks passed; reviewed source, tests, and working-tree changes.

## Implementation Details

- [ListingScrollbar.tsx](../../re-vscode/webview/src/components/ListingScrollbar.tsx) now positions the up and down controls at the top and bottom of the scrollbar container. Its measured thumb track occupies the inset area between the controls, so flex sizing of the track cannot move the lower button.
- [useListingAutoScroll.ts](../../re-vscode/webview/src/components/useListingAutoScroll.ts) owns middle-click activation, pointer-distance-based vertical speed, an animation-frame loop capped at 1,600 CSS pixels per second, a 12-pixel dead zone, viewport-bound clamping, and cleanup. A second middle click, any other click, or Escape exits the mode.
- [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx) connects the hook to the existing viewport and renders a fixed anchor at the activation point. The animation loop changes the same `scrollTop` used by virtualization, so ordinary instructions and expanded P-Code continue to share the listing's scroll model.
- [styles.css](../../re-vscode/webview/src/styles.css) applies a vertical resize cursor while auto-scroll is active. [components README](../../re-vscode/webview/src/components/README.md) documents both interactions.
- [listingAutoScroll.test.tsx](../../re-vscode/webview/tests/listingAutoScroll.test.tsx) covers downward and upward scrolling, anchor display, browser auxiliary-click suppression, Escape and outside-click cancellation, and stopping at the top boundary. [listingScrollbar.test.tsx](../../re-vscode/webview/tests/listingScrollbar.test.tsx) checks that the step buttons stay at the viewport edges while the track stays inset.

## Problems and Resolutions

- An initial test tried `createEvent.auxClick`, which this Testing Library version does not provide. Vitest and TypeScript both reported the unsupported method (5.05 s and 8.10 s, respectively). Replaced it with a cancellable native `MouseEvent`; the focused tests and typecheck then passed.
- The first filtered Vitest invocation printed all six passing tests but returned at its 30-second command boundary without a captured exit code. Re-running Vitest directly from `webview/` captured exit code 0 in 3.74 seconds; later focused runs also exited normally.
- Three exploratory lookup commands failed because PowerShell has no `tail` alias in this environment, `rg` does not expand the supplied wildcard path, and the guessed top-level `node_modules/lucide-react` path was absent. Each took about 0.3–0.4 seconds; used PowerShell selection and repository source instead. These did not affect implementation.

## Validation

- `pnpm exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/listingAutoScroll.test.tsx tests/listingScrollbar.test.tsx` from `C:\RE\re-vscode\webview` — final run passed 2 files and 7 tests; wall time 3.95 s, Vitest reported 2.69 s. Six focused runs total: the first wrapper attempt had no captured exit status, one passed 6 tests before the final case was added, one failed on `createEvent.auxClick`, and the remaining three passed all 7 tests after the fix.
- `pnpm --filter @recode/webview typecheck` from `C:\RE\re-vscode` — final run passed in 6.99 s. Five runs total during implementation: four passed (20.82 s, 10.13 s, 8.41 s, and 6.99 s); one failed on the unsupported event helper (8.10 s).
- `git diff --check` from `C:\RE\re-vscode` — passed in 0.31 s on the final validation pass. Five runs total; all passed. Git printed its existing working-copy warning that `components/README.md` will be normalized from CRLF to LF.
- No full frontend or E2E suite was run; focused component tests cover the changed UI behavior.

## Performance and Process Reflection

Total wall-clock duration was 9 minutes 16 seconds, from report creation at 11:37:51 UTC through final review at 11:47:07 UTC. Based on the command timeline, investigation took about 1 minute, implementation and focused test authoring about 4 minutes, and validation, retry, and final review about 4 minutes. The six focused test invocations took 30.00 seconds for the first wrapper attempt, then 3.74, 5.05, 5.40, 3.35, and 3.95 seconds; the 5.05-second run exposed the unsupported helper and the following run passed after correction. Typecheck ran five times (20.82, 10.13, 8.10, 8.41, and 6.99 seconds); only the 8.10-second run failed for the same helper issue. Diff checking ran five times (1.39, 0.28, 0.21, 0.39, and 0.31 seconds). There were no parallel-agent or worktree conflicts. Running Vitest from its package directory avoided the wrapper startup delay and provided a captured exit status. For similar tasks, inspect test-library event helpers before using specialized event constructors and run package-local focused validation early.

## Final Outcome

Both requested interactions are implemented and documented. The scrollbar buttons remain pinned to the rail endpoints with the thumb track between them. Middle-button auto-scroll shows a vertical cursor and activation marker, follows pointer movement in either direction, respects document boundaries, and exits on a second middle click, another click, or Escape. Focused tests, TypeScript validation, and diff checks passed. No known implementation gaps remain.
