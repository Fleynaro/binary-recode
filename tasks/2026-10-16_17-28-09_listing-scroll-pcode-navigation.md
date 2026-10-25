# Listing Scroll, P-Code Toggle, and Bundled-Edge Navigation

## Task Statement

Implement three Code/Data Listing interactions. (1) Holding either listing scroll button should continuously scroll in that direction at a smooth, moderate pace, matching familiar scrollbar behavior. (2) A double-click on an instruction should toggle P-Code display for that instruction only: the first double-click opens its P-Code, a second closes it. When listing-wide P-Code display is enabled, instruction double-click must not change or hide P-Code. (3) Clicking a bundled control-flow arrow should navigate to the farthest source endpoint represented by that arrow; in particular, when currently at its target, navigation should go to the most distant source rather than the nearest one. The user attached a screenshot of several jumps converging on address `0x14000621b` and marked the combined route in the listing.

Add focused unit tests for the changed behaviors. Do not modify or run end-to-end tests.

## Execution Timeline

- 2026-10-16 17:28:09 UTC — Created this report before implementation work.
- 2026-10-16 17:28–17:30 UTC — Inspected the listing scrollbar, row click handlers, P-Code rendering state, and edge-bundling layout. Confirmed bundled routes group incoming edges by target and that the listing already preserves single-click source mapping.
- 2026-10-16 17:30–17:34 UTC — Added held-button scrolling, per-instruction P-Code expansion, and bundled-arrow endpoint selection, with focused unit coverage and component documentation.
- 2026-10-16 17:34–17:36 UTC — Fixed test harness issues found by the first run, validated the targeted interactions, and reviewed the documentation diff.
- 2026-10-16 17:36–17:38 UTC — Ran all three affected unit suites and the WebView TypeScript check; reviewed the final diff, comments, documentation links, and whitespace.

## Implementation Details

- [`ListingScrollbar.tsx`](../../re-vscode/webview/src/components/ListingScrollbar.tsx) now treats a short press as the existing one-row step and starts continuous scrolling after a 220 ms hold. Animation frames move the native viewport at 170 CSS pixels per second, cap long frame gaps to prevent large jumps, and stop on pointer release, cancellation, capture loss, or unmount.
- [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) keeps an image-scoped set of instruction IDs whose P-Code is locally expanded. Double-click toggles only the clicked instruction while global P-Code display is off; global display remains authoritative when enabled. The existing single-click source mapping path is unchanged. Parent-owned state survives virtual row unmounts.
- [`edges.ts`](../../re-vscode/webview/src/listing/edges.ts) exposes a pure endpoint-selection helper. From a converged target it chooses the farthest represented source; from a source it navigates back to the target. [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) uses that result for both the destination and retained edge lane.
- Added coverage in [`listingScrollbar.test.tsx`](../../re-vscode/webview/tests/listingScrollbar.test.tsx), [`listingEdges.test.ts`](../../re-vscode/webview/tests/listingEdges.test.ts), and [`codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx). Updated [`components/README.md`](../../re-vscode/webview/src/components/README.md) to document endpoint hold behavior.
- These changes are local UI interactions and pure route selection; they add no RPC, worker, or service boundary that would benefit from telemetry instrumentation.

## Problems and Resolutions

- The first scrollbar test run exposed a missing Testing Library `act` import in the new test. Added the import; the test then reached the gesture setup.
- The next gesture-test attempts did not observe an animation frame because the test replaced the global RAF binding instead of `window.requestAnimationFrame`, and passed a `MouseEvent` through the pointer-specific Testing Library helper. The test now stubs the exact window scheduler used by the component and dispatches the pointer-shaped event directly with `fireEvent(element, event)`. The held-scroll and release behavior then passed.
- A PowerShell edit of the README introduced an extra blank line at EOF, which `git diff --check` reported. Restored the file and reapplied the one-sentence documentation change as a patch; the final whitespace check is clean.
- The full `CodeDataListing` suite takes about 55 seconds in this environment. It was run once at the final milestone rather than repeated after every small test-harness edit.

## Validation

- Passed: `pnpm --filter @recode/webview typecheck` — final runs took 7.47 s and 6.54 s. The initial run failed with TS2304 because the new test lacked the `act` import; that was corrected.
- Passed: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/listingScrollbar.test.tsx tests/listingEdges.test.ts tests/codeDataListing.test.tsx` — all 67 tests passed; Vitest duration 55.60 s.
- Passed: focused interaction run across those same three files using `-t "scrolls smoothly at a moderate rate while an endpoint button is held|chooses the farthest source when following a bundled arrow from its target|toggles PCode for only the double-clicked instruction|ignores instruction double-clicks while global PCode is enabled|opens the mapped source location when an instruction is clicked|renders converging jumps"` — 6 passed, 61 skipped; duration 4.27 s. The scrollbar suite was rerun after adding an explicit one-row short-click assertion and passed all 4 tests in 1.13 s.
- Passed: `git diff --check` — no whitespace errors. The final status contains only the seven intended frontend files; no E2E file was changed or run.
- No frontend production build or E2E validation was run: the affected TypeScript code is covered by the WebView typecheck and three complete focused unit suites, and the user explicitly excluded E2E changes.

## Performance and Process Reflection

The task took 10 minutes 20 seconds wall-clock from report creation at 17:28:09 UTC through the final review at 17:38:29 UTC. Approximate time allocation was 1 minute 45 seconds investigating behavior, 4 minutes 10 seconds editing implementation/tests/docs, 2 minutes 20 seconds running validation, 45 seconds waiting for command output, and 1 minute 20 seconds reviewing and reporting. The final three-suite unit run took 55.60 seconds (one run), and the final typecheck took 6.54 seconds (one run); a prior successful typecheck took 7.47 seconds. A focused six-test run took 4.27 seconds, and the final scrollbar-only rerun took 1.13 seconds. Several early test-harness attempts failed quickly or within the first parallel validation window; they are recorded above rather than hidden. One suite exceeded the command runner's initial 30-second synchronous window, so it returned a session and required one 22.9-second wait for completion. No agent/worktree conflicts or duplicated implementation occurred. Using the component's existing RAF test pattern from the start and making the README change with a patch rather than PowerShell would have avoided the test harness and newline retries.

## Final Outcome

All three requested listing interactions are implemented. Short scrollbar clicks still move one visible item; holding scroll buttons moves continuously at a gentle rate. Instruction double-click toggles only its P-Code unless global P-Code is enabled, and bundled control-flow arrows navigate from a shared target to their farthest represented source. All 67 affected unit tests and the WebView typecheck pass. E2E tests were left untouched and were not run, as requested. No known implementation limitation remains.
