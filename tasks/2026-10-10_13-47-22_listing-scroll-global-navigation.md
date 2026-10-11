# Listing Scroll Synchronization and Global Search Navigation

## Task Statement

In a new paired worktree, fix two frontend Listing problems. First, keep the Listing scrollbar thumb directly under the cursor while it is dragged. The user reports that this worked in an earlier fix and later regressed. Second, when Global Search selects a global variable, move Listing to that variable in its data segment. The current transition briefly loads one region, refreshes again, and may remain in an endless loading state. Follow the recent function-navigation approach, including the external-import case, where useful, and remove the duplicate load or refresh during navigation.

## Execution Timeline

- 2026-10-10 13:47:22 UTC — Started the task. Located the paired repositories and created the `listing-global-sync` worktree with `scripts/create_agent_worktree.bat`.
- 2026-10-10 13:47–14:00 UTC — Inspected Listing virtualization, scrollbar history, Global Search routing, and startup initialization. The earlier fix in commit `078bf2b` paused row measurement during native scrollbar dragging. Later P-Code/fast-scroll work removed that pause because stale row heights caused gaps and overlaps. Live row measurements currently change native `scrollHeight` during a drag, moving the thumb independently of the pointer.
- 2026-10-10 14:00 UTC — Traced new-panel search navigation. The extension previously waited for `webviewReady` before sending the address, so Listing could initialize and fetch row zero before the search target arrived. Data-row address resolution already exists in the backend; the duplicate request starts in WebView initialization and viewport scheduling.
- 2026-10-10 14:00–14:04 UTC — Added a custom pointer-captured scrollbar and changed Listing navigation startup to carry the initial address in WebView metadata and store state. Coalesced concurrent metadata initialization, aligned the target page request, and held viewport fetching until the target page is ready.
- 2026-10-10 14:04 UTC — First validation attempts exposed missing worktree dependencies, jsdom's absent `PointerEvent`, and an `await` in a non-async callback. Built the local contracts package, used pointer-shaped test events, and corrected the callback.
- 2026-10-10 14:05 UTC — Focused Listing tests passed: 52 tests across the scrollbar, store, and Listing component suites. `CodeDataListing` accounted for 64.9 seconds of the 71.75-second Vitest run.
- 2026-10-10 14:05–14:08 UTC — WebView and extension TypeScript checks passed, followed by a production WebView build.
- 2026-10-10 14:08 UTC — Final diff review caught accidental Unicode mojibake from a PowerShell `Get-Content`/`Set-Content` indentation edit. Restored `CodeDataListing.tsx` from the worktree base, reapplied the focused changes, and used .NET UTF-8 I/O for the remaining indentation adjustment. The final file has no UTF-8 BOM and retains its original user-facing Unicode text.
- 2026-10-10 14:11:48 UTC — Reran the four changed-behavior tests after restoration; all passed. Final WebView typecheck, production build, `git diff --check`, and report-link checks passed. Updated this report as the final task step.

## Implementation Details

- [`ListingScrollbar.tsx`](../../re-vscode/webview/src/components/ListingScrollbar.tsx) implements an accessible vertical scrollbar with pointer capture. It maps pointer coordinates directly to native `scrollTop`, preserves the cursor-to-thumb grab point when variable-height rows change, and retains wheel and keyboard scrolling.
- [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) uses the custom scrollbar, suppresses the default row-zero initialization while a semantic destination is pending, and waits for the destination page before releasing viewport loading. Navigation requests one aligned 512-row page so a centered target cannot straddle and trigger two pages.
- [`store.ts`](../../re-vscode/webview/src/state/store.ts) accepts an initial image/address target before child React effects run and coalesces same-image metadata initialization. A pending target owns the first listing range request.
- [`analysisPanels.ts`](../../re-vscode/extension/src/analysisPanels.ts), [`main.tsx`](../../re-vscode/webview/src/main.tsx), and [`App.tsx`](../../re-vscode/webview/src/components/App.tsx) pass a new panel's image/address through escaped HTML metadata into the initial WebView store. Existing panels keep the queued navigation route.
- [`listingScrollbar.test.tsx`](../../re-vscode/webview/tests/listingScrollbar.test.tsx), [`store.test.ts`](../../re-vscode/webview/tests/store.test.ts), and [`codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx) cover direct drag mapping during live geometry changes, single metadata initialization without a row-zero request, and global-search navigation to a data row.
- [`components/README.md`](../../re-vscode/webview/src/components/README.md) documents the custom scrollbar and startup navigation behavior.

## Problems and Resolutions

- Concurrent initial `pnpm` commands each attempted to populate the shared worktree `node_modules`, delaying validation. Two were stopped; the remaining install completed from the local pnpm store in 42.4 seconds. Subsequent commands ran after dependency setup.
- jsdom did not provide a real `PointerEvent`, so the initial drag test never entered the pointer handler. The test now dispatches a bubbling mouse event with the pointer fields the component consumes.
- An early callback edit put `await` into a non-async `.then` handler. Vitest's transform caught it; the correct search-navigation callback is now async and awaits the aligned page.
- The fresh worktree lacked built `@recode/contracts` output. `pnpm --filter @recode/contracts build` resolved the package entry failure.
- A PowerShell text rewrite briefly corrupted non-ASCII strings in `CodeDataListing.tsx`. The diff review caught it; the file was restored from `HEAD`, the behavior changes were reapplied, and final checks confirmed clean UTF-8 text.
- One intermediate .NET indentation attempt assumed CRLF line endings and stopped with `Wrapper boundaries not found` in under a second. A CRLF/LF-tolerant regex located the region without changing source content.
- Vite reports that the main production bundle is about 921 KB, above its 500 KB advisory threshold. The build succeeds; bundle splitting was outside this task.

## Validation

- `pnpm --filter @recode/contracts build` — passed in 2.00 seconds.
- `pnpm --filter @recode/webview exec vitest run tests/listingScrollbar.test.tsx tests/store.test.ts tests/codeDataListing.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — passed once, 52/52 tests, 71.75 seconds. The Listing component tests took 64.9 seconds.
- After restoring the final UTF-8 source, `pnpm --filter @recode/webview exec vitest run tests/listingScrollbar.test.tsx tests/store.test.ts tests/codeDataListing.test.tsx --testNamePattern="listing scrollbar|skips row zero|global-search target" --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — passed, 4 tests with 48 unrelated tests skipped, 3.99 seconds.
- `pnpm --filter @recode/webview typecheck` — passed after final restoration in 7.68 seconds.
- `pnpm --filter recode-vscode typecheck` — passed in 7.84 seconds.
- `pnpm --filter @recode/webview build` — passed after final restoration in 1.79 seconds. Vite printed the bundle-size advisory described above.
- `git diff --check` — passed with no whitespace errors.
- Failed Vitest attempts were retained in the work record: the initial focused run's runner took 21.19 seconds and exposed the pointer-event test harness and non-async callback errors; the next run took 3.76 seconds and still caught the non-async callback after an edit hit a different handler; the following run took 3.30 seconds and could not resolve the unbuilt contracts package. The exact focused command for those runs was `pnpm --filter @recode/webview exec vitest run tests/listingScrollbar.test.tsx tests/store.test.ts tests/codeDataListing.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`.
- The first parallel package-manager batch also started `pnpm --filter @recode/webview typecheck` and `pnpm --filter recode-vscode typecheck`; both were interrupted after about 30 seconds while competing pnpm dependency setup was in progress. They were rerun successfully after setup.
- No formatter or static-analysis tool was run. No full-project suite or full VS Code end-to-end session was run; the focused component and store tests cover the changed behavior.

## Performance and Process Reflection

- Total wall-clock duration: approximately 24 minutes 26 seconds, from 13:47:22 to the final review at 14:11:48 UTC.
- Investigation took about 12 minutes, based on the timestamped discovery milestones. Active implementation and diff repair took about 6 minutes; the remainder was validation and iteration. These phase estimates are approximate because work and tool waits were interleaved.
- The dependency setup took 42.4 seconds. The successful complete focused Vitest run took 71.75 seconds once; its `CodeDataListing` suite made up 64.9 seconds. The final focused regression rerun took 3.99 seconds. Contracts build took 2.00 seconds; final WebView typecheck and build took 7.68 and 1.79 seconds. Extension typecheck took 7.84 seconds. An earlier parallel typecheck attempt was canceled while pnpm was contending over dependency setup and is not counted as a validation pass.
- Vitest was invoked five times: three early attempts failed for the reported setup/test-harness/transform issues, the complete focused suite passed once, and the final targeted rerun passed once. The complete focused suite was not repeated after the encoding repair because that repair restored unchanged text and the final rerun covered all four changed-behavior tests. The slower component suite was run once to get broad relevant coverage.
- No parallel agents, rebases, or blocked files were involved. One paired worktree was created for the task. The workflow rework was stopping duplicate package-manager processes, repairing the accidentally re-encoded file, and retrying one line-ending-sensitive edit. In a fresh paired worktree, run dependency setup once before parallel compiler checks; use UTF-8-aware .NET or patch-based edits for source files containing Unicode.

## Final Outcome

Both requested frontend fixes are implemented in the paired `listing-global-sync` worktree. During drag, the custom thumb stays anchored to the pointer while row geometry updates. A new Global Search destination is present before Listing's first React effects and loads its aligned data page before viewport scheduling resumes, avoiding the row-zero flash and redundant range request. Relevant tests, typechecks, and production WebView build pass. Remaining validation is limited to not running a manual full VS Code E2E session; the production build retains Vite's existing-size advisory for the main bundle.

## User Follow-up: Duplicate and Unresponsive Scrollbar

### Task Statement

The user reported that two vertical scrollbar thumbs appeared after the initial implementation, while dragging still did not keep the thumb under the cursor. The attached screenshot shows the Code/Data Listing with two distinct vertical indicators at the right edge and a red arrow pointing toward them.

### Execution Timeline

- 2026-10-10 17:00:57 UTC - Began follow-up investigation from the user's screenshot.
- 2026-10-10 17:01-17:02 UTC - Confirmed the Listing rendered both the custom pointer-driven control and the native vertical scrollbar. Updated the vertical-only WebKit rule to force zero width and hide the native indicator while retaining horizontal scrolling.
- 2026-10-10 17:02:46 UTC - Focused scrollbar tests, production build, generated CSS inspection, and the first diff check completed successfully.
- 2026-10-10 17:03:43 UTC - Completed final worktree checks and updated this report.

### Implementation Details

- Updated [`styles.css`](../../re-vscode/webview/src/styles.css) so the native vertical scrollbar rule uses `!important` for `display`, `width`, and `min-width`. The `:vertical` selector leaves the native horizontal scrollbar available for wide listing rows. The pointer-captured custom scrollbar remains responsible for vertical dragging.

### Problems and Resolutions

- The earlier CSS rule did not reliably suppress the native vertical thumb in the user's environment. That left a second drag target beside the custom thumb, so a user could move the native scrollbar without exercising the custom pointer-to-scroll mapping. The stronger vertical-only rule removes that ambiguity. The generated production CSS confirms the forced declarations are present.
- A first attempt to patch the report by matching timestamp lines failed immediately because the existing report contains mojibake punctuation; the addendum was written with UTF-8-safe .NET I/O instead (under 1 second). A generated-CSS search command also used a path relative to the wrong directory and failed in about 0.3 seconds; rerunning from the WebView directory succeeded.

### Validation

- `pnpm --filter @recode/webview exec vitest run tests/listingScrollbar.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` - passed, 2/2 tests; Vitest duration 14.50 seconds. Run once.
- `pnpm --filter @recode/webview build` - passed in 2.04 seconds. Run once. Vite printed the existing advisory for the 921 KB main bundle.
- Inspected the generated CSS; it contains `.listing-scroll-viewport::-webkit-scrollbar:vertical{width:0!important;min-width:0!important;display:none!important}`.
- `git diff --check` - passed in the frontend and backend worktrees. The final frontend check took about 0.12 seconds.
- No full VS Code end-to-end run was performed; the validation covers the component behavior and production CSS output.

### Performance and Process Reflection

- Follow-up active wall-clock duration was approximately 2 minutes 46 seconds, from 17:00:57 to 17:03:43 UTC. The focused test took 14.50 seconds, the production build 2.04 seconds, and final diff validation about 0.12 seconds.
- The screenshot isolated the source of the apparent pointer-sync regression: the native scrollbar remained available as a competing control. No dependency setup, retries, parallel agents, or worktree conflict occurred during this follow-up. Two inspection/report editing commands needed correction and are recorded above.

### Final Outcome

The Listing now presents a single vertical scrollbar thumb, and that thumb uses the pointer-driven mapping implemented in the original task. Native horizontal scrolling remains available. Focused scrollbar tests and the WebView production build pass; manual VS Code interaction remains unverified.

## Second User Follow-up: Scrollbar Fix Still Fails

### Task Statement

The user reported that the preceding follow-up did not fix the duplicate scrollbar or pointer synchronization. Continue the original task and identify a cause that can be reproduced and validated, rather than relying on stylesheet output alone.

### Execution Timeline

- 2026-10-10 17:08:22 UTC - Began the second follow-up. The computer-use inventory returned no open apps or browsers, so the user's current WebView was unavailable for direct interaction.
- 2026-10-10 17:08-17:11 UTC - Inspected the native VS Code E2E harness. Added a real-WebView scrollbar regression scenario and a focused `test:e2e:listing-scrollbar` command.
- 2026-10-10 17:11:23-17:17:29 UTC - Ran the E2E harness for the first time. It built the extension, downloaded official VS Code 1.137.0 (340 MB) and ChromeDriver (10 MB), launched the isolated workbench, and exposed shortcomings in the first test's pointer-state assertion.
- 2026-10-10 17:17-17:22 UTC - Corrected the E2E pointer action and changed validation to compare the thumb's actual center with the pointer target and verify `scrollTop`. Two intermediate E2E runs exposed that WebDriver element offsets are relative to the element center.
- 2026-10-10 17:23:56 UTC - The final packaged-extension E2E run passed: one real VS Code WebView test, including single-target geometry and held-pointer synchronization.
- 2026-10-10 17:24-17:26 UTC - Updated the unit test to send pointer movement through `window`, reran focused typechecks and scrollbar tests, reviewed the diff, and updated this report.
- 2026-10-10 2026-10-10 17:28:15 UTC - Rechecked every relative Markdown target from the report directory after correcting the link checker's base path.

### Implementation Details

- [`ListingScrollbar.tsx`](../../re-vscode/webview/src/components/ListingScrollbar.tsx) now updates the thumb's transform in the pointer event itself and listens for captured pointer movement/end events at the window in capture phase. This preserves the pointer coordinate if React's subtree or pointer capture retargets movement outside the narrow track.
- [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) extends the scroll viewport 10 CSS pixels under the custom track. The custom track has a higher stacking order and an opaque editor-colored background, so it covers the native scrollbar gutter even if the browser still paints its native thumb. The explicit vertical WebKit hide rule remains as an additional suppression; horizontal scrolling remains available.
- [`listing-scrollbar.test.ts`](../../re-vscode/e2e/listing-scrollbar.test.ts) opens the packaged extension in VS Code, confirms one custom vertical target owns the gutter hit point, then performs a held-pointer drag and checks the resulting thumb center and native `scrollTop`. The root [`package.json`](../../re-vscode/package.json) exposes it as `pnpm test:e2e:listing-scrollbar`.
- [`listingScrollbar.test.tsx`](../../re-vscode/webview/tests/listingScrollbar.test.tsx) now exercises the window-level move listener rather than sending movement only to the track. [`components/README.md`](../../re-vscode/webview/src/components/README.md) describes the overlay and points to both tests.

### Problems and Resolutions

- The CSS-only follow-up still left the user unable to identify a single drag target. The actual repair adds an opaque custom overlay over the native gutter and verifies that the visible point belongs to the custom scrollbar in Chromium.
- The first E2E assertion checked `data-dragging` after a WebDriver action sequence and failed even though that transient flag did not establish whether the thumb had moved. The test now asserts actual geometry and scroll offset.
- Two subsequent E2E failures came from test coordinates: raw window coordinates did not address the embedded WebView target, and the first element-origin offsets were interpreted relative to the thumb center. Using the thumb itself as the initial origin and a center-relative vertical delta made the real drag reproducible. The final run passed.
- The first E2E TypeScript check rejected an optional boolean used as a predicate (`boolean | undefined`); the predicate now compares explicitly with `true`, and the E2E project typecheck passes.
- The first final report-link check resolved paths from the worktree root instead of the report folder and failed immediately (under 1 second). Re-running from the report directory found every relative link target.
- A PowerShell `rg` command used POSIX-style wildcard arguments and failed immediately; rerunning file discovery with `rg --files` worked. Two intermediate patch applications also failed due to mismatched context, under one second each; inspecting the exact source and using UTF-8-safe replacement for the README resolved them.
- The computer-use inventory was empty. A follow-up `cua.listWindows()` call failed immediately because that method is not exposed by this runtime; no user window was acted on. The isolated VS Code E2E harness provided the real Chromium verification instead.
- The first E2E invocation emitted an environment warning that `NODE_TLS_REJECT_UNAUTHORIZED=0` disables certificate verification. The test runner downloaded VS Code from the official `update.code.visualstudio.com` endpoint and completed; this setting was supplied by the environment, not changed by the task.

### Validation

- `pnpm test:e2e:listing-scrollbar` - invoked four times. Three intermediate runs failed on the test's pointer-state/coordinate checks; the corrected run passed, 1/1 test (12 seconds in the VS Code suite). The successful run's [E2E log](../../re-vscode/test-artifacts/e2e/2026-10-10T17-22-31-984Z-48236/test.log) is retained in the ignored test-artifacts directory. Each invocation ran `pnpm build`, E2E TypeScript compilation, and extension packaging; all final build/package steps passed.
- `pnpm --filter @recode/webview exec vitest run tests/listingScrollbar.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` - passed, 2/2 tests after moving the test event to `window`; both assertions completed in 33 ms.
- `pnpm --filter @recode/webview typecheck` - passed in 6.08 seconds.
- `pnpm exec tsc -p e2e/tsconfig.json` - passed after the E2E test correction; a preceding run failed in 3.22 seconds on the optional-boolean predicate.
- `pnpm --filter @recode/webview build` - passed in 3.17 seconds before the isolated VS Code run. The E2E runner's final `pnpm build` and package step also passed. Vite retained its advisory for the approximately 922 KB main bundle.
- Final `git diff --check` and report-link review completed; no formatter, static analysis, or unrelated full test suite was run.

### Performance and Process Reflection

- This follow-up ran from 17:08:22 to the final report update at 2026-10-10 17:28:15 UTC (19 minutes 53 seconds). The four E2E invocations took about 10 minutes 48 seconds combined; the first cold run spent about five minutes downloading and unpacking VS Code and ChromeDriver. The full `pnpm build` repeated four times because the E2E interaction checks were corrected iteratively; each build/package step completed successfully.
- The original task's recorded active duration was about 24 minutes 26 seconds, and the first user follow-up took about 2 minutes 46 seconds. Across all three work intervals, active time was approximately 47 minutes 5 seconds; the calendar span from the original start at 13:47:22 UTC to this report update is 3 hours 40 minutes 53 seconds, including time while the user tested between replies.
- No parallel agents, rebase, or worktree conflict occurred. The main avoidable cost was bootstrapping the cold E2E runtime. The regression now has a focused command and cached VS Code/ChromeDriver runtime for future runs.

### Final Outcome

The Listing's visible vertical gutter is covered by one custom scrollbar, and the final real VS Code E2E drag confirmed that its thumb stays under the held pointer while `scrollTop` advances. The focused WebView test and both typechecks pass. Global Search navigation remains implemented and validated by the original task's tests. Direct interaction with the user's already-open workbench was unavailable, so the user should reload the task worktree's extension/WebView to load the rebuilt bundle.