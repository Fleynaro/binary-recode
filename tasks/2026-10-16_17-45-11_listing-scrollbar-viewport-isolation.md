# Listing Scrollbar Viewport Isolation

## Task Statement

Fix the Code/Data Listing's upper scroll control jumping when a fixed/sticky function header overlaps the listing. Keep the scrollbar in a separate, stable viewport-aligned area so its position is independent of listing rows, sticky headers, P-Code expansion, and other content. The user attached two screenshots of the same listing and pointed to the upper scrollbar control at two cursor positions; they report that the control jumps and attribute it to the fixed header.

## Execution Timeline

- 2026-10-16 17:45:11 UTC - Created this report before investigation or implementation.
- 2026-10-16 - Work paused after the user interrupted the initial inspection, then resumed when the user asked to continue.
- 2026-10-16 18:03-18:04 UTC - Traced the layout and confirmed that the scrollbar was nested in the row below the conditional pinned function header, so that header's insertion moved the endpoint controls.
- 2026-10-16 18:04 UTC - Moved the scrollbar to a sibling body column, inset only the thumb track below the pinned header, and updated the structural unit assertions and component documentation.
- 2026-10-16 18:04-18:05 UTC - Ran the focused header/scrollbar unit cases, WebView typecheck, and final diff whitespace review.

## Implementation Details

- [`ListingScrollbar.tsx`](../../re-vscode/webview/src/components/ListingScrollbar.tsx) now accepts an optional `trackTopInset`. Its endpoint buttons stay at the stable top and bottom of the listing body; only the thumb track moves below fixed UI that occupies space above the native scroll viewport.
- [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) places the scrollbar beside the entire listing content column, rather than inside the instruction viewport row. The conditional pinned function header therefore cannot move the endpoint buttons. The existing 40 px header plus 8 px gap is supplied as the track inset, preserving thumb alignment to the actual scrollable rows and measured viewport height.
- Updated [`codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx) to assert that the scrollbar is a sibling of the content column and that its thumb track starts below the pinned header while the up control remains anchored at the body top. Updated [`listingScrollbar.test.tsx`](../../re-vscode/webview/tests/listingScrollbar.test.tsx) to assert the default track inset.
- Updated [`components/README.md`](../../re-vscode/webview/src/components/README.md) to document the stable scrollbar column and header-aware track inset.
- This is a local layout change; it does not introduce a service, RPC, or worker boundary that needs telemetry.

## Problems and Resolutions

- The initial layout search passed a Windows wildcard path (`webview/src/components/*.css`) literally to `rg`, which rejected it. Re-ran the search against the source tree with `--glob` filters and found the relevant layout.
- The first patch attempt used a documentation context that was not present in the current component source. Inspected the actual prop and component declarations, then applied smaller targeted hunks.
- The task was interrupted before source edits and resumed after the user said to continue. No partial source edit was left by the interruption.

## Validation

- Passed: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/codeDataListing.test.tsx tests/listingScrollbar.test.tsx -t "pins the current function header and switches it as the listing scrolls|keeps both step controls outside the flexible thumb track"` - 2 selected tests passed; 48 unrelated tests were skipped. Vitest duration 19.39 s; command wall time 22.56 s.
- Passed: `pnpm --filter @recode/webview typecheck` - exit code 0 in 7.85 s. It ran concurrently with the focused unit command.
- Passed: `git diff --check` - no whitespace errors.
- No production build or E2E test was run. The change affects the frontend layout; focused structural tests and the WebView typecheck cover the edited behavior, and E2E was not needed for this correction.

## Performance and Process Reflection

Total wall-clock time from report creation at 17:45:11 UTC to validation review at 18:05:34 UTC was 20 minutes 23 seconds. Most elapsed time was the user-requested interruption before resuming; active investigation, editing, and review after resumption took about 3 minutes, while validation commands took 22.56 seconds for the selected unit cases and 7.85 seconds for typecheck. Those were each run once. No build, full test suite, or E2E command was repeated. One failed search command took about 0.3 seconds; one patch-context retry took under a second. There were no agent/worktree conflicts or duplicated changes. On a similar correction, finding the component tree first and immediately constraining the search with ripgrep `--glob` filters would avoid the small search and patch retries.

## Final Outcome

The scrollbar now occupies a separate listing-body column, so the pinned function header no longer shifts its upper or lower endpoint controls. The thumb track starts below the pinned header area and remains aligned with the actual scroll viewport. The focused unit tests and typecheck pass; no known limitation remains.
