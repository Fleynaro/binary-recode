# Listing Scrollbar and Navigation Latency Follow-up

## Task Statement

Continue the paired-worktree listing fix. The user reports that two vertical scrollbar thumbs remain side by side, even though dragging now moves them with the pointer. The listing must show one vertical thumb with a hand-pointer cursor. The user also expects an arbitrary listing jump, including a Global Search result for a global variable, to populate the destination viewport immediately without a multi-second delay, duplicate load, or repeated refresh. The user attached a screenshot showing two narrow vertical indicators at the right edge of the Code/Data Listing with a red arrow pointing at them.

## Execution Timeline

- 2026-10-10 17:55:06 UTC - Started this follow-up in the existing paired worktree and inspected the scrollbar layout, viewport request scheduler, navigation effect, and backend address resolver.
- 2026-10-10 17:55-18:02 UTC - Traced the remaining visual duplication to the native vertical scrollbar still being rendered beneath/next to the custom control. Found that settled viewport and reveal requests fetched 512 rows, while address resolution scanned all listing rows.
- 2026-10-10 18:02-18:08 UTC - Changed vertical scrolling to use a single custom control, reduced visible-page requests, made Global Search address resolution overlap listing initialization, and replaced the backend full scan with ordered lookup.
- 2026-10-10 18:08-18:11 UTC - Ran focused frontend typechecks/builds and the RPC backend build, reviewed the source diff, and ran `git diff --check` in both worktrees. Final report update: 2026-10-10 18:12:47 UTC.

## Implementation Details

- Updated [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) so the native viewport uses horizontal auto overflow and hidden vertical overflow. Vertical wheel movement updates `scrollTop` directly; shift-wheel and mixed-axis trackpad gestures keep horizontal movement available. The separate custom scrollbar is now adjacent to the viewport instead of relying on an overlay to cover native chrome, and its cursor is `pointer`.
- Visible viewport and address-jump loads now use 64-row aligned pages, with a 16 ms settle window. Address jumps request a small estimated viewport around the destination. Optional control-flow edge work runs after the target rows arrive.
- Updated [`store.ts`](../../re-vscode/webview/src/state/store.ts) so listing info is published as soon as `listing/info` returns, the initial visible page starts before optional marker/settings requests complete, and those decorations load in the background. A pending navigation still owns the first page, preventing an unwanted row-zero fetch. Page-size parameters remain capped at the backend's 512-row limit; existing callers retain the 512 default.
- Updated [`ListingScrollbar.tsx`](../../re-vscode/webview/src/components/ListingScrollbar.tsx), [`styles.css`](../../re-vscode/webview/src/styles.css), the component documentation, and the existing scrollbar E2E geometry assertion to match the adjacent single-track layout.
- Updated [`listing.cppm`](../runtime/rpc/service/listing.cppm) and [`backend_service.cppm`](../runtime/rpc/backend_service.cppm) to resolve exact rows with binary search over the sorted listing and in-instruction addresses with the existing ordered instruction index. Added a bounded `rpc.listing.resolve_position` span with row-count and outcome attributes.

## Problems and Resolutions

- The previous CSS overlay let the native vertical scrollbar remain visible, which produced a second thumb in the user's screenshot. The viewport now has `overflow-y: hidden`; pointer and wheel input use the custom scrollbar's programmatic scroll position. Horizontal overflow remains native.
- A random viewport request used to serialize up to 512 full row DTOs before the UI could finish a jump. The visible request is now limited to the 64-row page size, with estimated viewport coverage for semantic jumps. Global Search starts address resolution concurrently with listing info, while settings, bookmarks, breakpoints, and flow edges no longer delay the destination rows.
- `listing_resolve_position` previously traversed every listing row twice. It now uses the sorted row sequence and ordered instruction index, preserving exact data rows, selectable instruction rows, containing-instruction fallback, and standalone function headers.
- One source inspection command ran from the backend root while naming frontend paths and failed in about 0.6-1.2 seconds; a separate `rg` query referenced nonexistent `features` and `extension` directories from that root and failed in about 4.5 seconds. Correcting the worktree paths resolved both; no source issue was involved.
- Two patch applications failed immediately because their context did not match the current declarations. I reread the exact source and applied smaller patches. The first `build.bat rpc` invocation also failed in about 0.28 seconds because PowerShell does not search the current directory by bare name; invoking `.\build.bat rpc` succeeded.

## Validation

- `pnpm --filter @recode/webview typecheck` - passed twice (10.42 s and 12.78 s).
- `pnpm exec tsc -p e2e/tsconfig.json` - passed twice (4.17 s and 4.14 s). This typechecks the updated E2E source; it does not run the browser test.
- `pnpm --filter @recode/webview build` - passed twice (3.13 s and 4.39 s). Vite retained the existing warning for the approximately 923 KB main bundle.
- `.\build.bat rpc` - passed twice (28.39 s and 17.72 s) in the focused `RelWithDebInfo` RPC build. No CTest suite was requested or run.
- Final `git diff --check` passed in the frontend (0.12 s) and backend (0.13 s) worktrees.
- No unit, integration, or packaged-WebView E2E tests were run in this follow-up. The updated visual layout was not manually inspected in the user's active VS Code window.

## Performance and Process Reflection

- Elapsed wall-clock time was 17 minutes 41 seconds, from 17:55:06 to 18:12:47 UTC. Investigation took about 6 minutes, implementation and review about 9 minutes, and build/typecheck activity about 1 minute of elapsed time; individual validation commands accumulated about 85 seconds of process time while independent frontend checks ran concurrently.
- Each focused typecheck and build was run twice: the second pass covered the final edits. The first RPC build retry corrected only the PowerShell invocation; the successful focused RPC builds took 28.39 and 17.72 seconds. Full project builds and test suites were intentionally skipped.
- No dependency setup, agent coordination, worktree collision, rebase, or blocking wait occurred. Wrong-root inspection commands and two patch-context retries cost roughly 6-7 seconds. Starting the work with explicit paired-worktree roots and checking patch context before larger edits would avoid those retries.

## Final Outcome

The duplicate native vertical thumb is suppressed at the viewport level, the sole custom thumb uses a hand-pointer cursor, and vertical wheel scrolling continues to work while the native horizontal bar remains available. Visible rows and address jumps use smaller requests, optional metadata/decorations no longer hold up the destination, and address resolution no longer scans the full listing. Frontend typechecks, the Webview build, and the focused RPC build pass. Browser-level visual confirmation remains outstanding because the packaged E2E and manual VS Code interaction were not run after this follow-up.





