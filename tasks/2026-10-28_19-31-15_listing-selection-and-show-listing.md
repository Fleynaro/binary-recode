# Execution Report: Listing Selection and Show Listing Navigation

## Task Statement

Investigate why selecting text in a decompiled function does not select its corresponding instructions in the current Listing, even though the reverse direction appears to work. Find the slow operation triggered by the function CodeLens action named "Show Listing", prevent it from opening a second Listing panel, and make it reuse the existing Listing without the long pause. Implement and validate the fixes with focused checks; do not run frontend E2E tests.

The user attached a screenshot of the `test_analyzers_integration.exe` project. It shows the Listing beside `FUN_140001000.cpp`, with source text selected while the corresponding instruction rows are not selected. The Listing reports about 70,792 entries and displays `.text`, function headers, and instruction rows. The user reported that "Show Listing" opened a second Listing, caused a long pause, and then highlighting began to work.

## Execution Timeline

- 2026-10-28 19:31:15 UTC: Created this report before investigation.
- 19:34-19:41 UTC (approx.): Traced CodeLens, editor-selection, Webview state, Listing-panel routing, and correlated Grafana traces from the migration fixture.
- 19:41 UTC: Identified repeated full function-selection RPC work and delayed source-selection replays as the main amplification path; began implementing bounded source-to-listing synchronization.
- 19:42-19:51 UTC (approx.): Changed CodeLens navigation to reuse the retained Listing, removed redundant function loads from source selection, and added focused regression coverage.
- 19:51-19:52 UTC (approx.): Focused tests, typechecks, ESLint, and `git diff --check` passed.
- 19:53-19:54 UTC (approx.): Ran `pnpm run dev:extension:real:ready`; build succeeded and opened an Extension Development Host with a live backend.
- 19:55-19:56 UTC: Checked launch discovery and final worktree state. Attempted to initialize the available Windows UI automation helper, but it failed before exposing any app windows.
- 19:58 UTC: Finalized the execution report and rechecked frontend and report worktree status.

## Implementation Details

### Reduce source-to-listing work

`selectSourceInstructions` now resolves only the selected source addresses through bounded `listing/resolvePositions` batches and loads the required Listing viewport. It no longer invokes `selectFunction`, which previously caused `function/get`, `cfg/get`, decompiler/source retrieval, and instruction loading even though the Listing highlight only needs address-to-position mapping. Duplicate and in-flight source selections are rejected before those RPCs. The delayed 100/500/1500 ms selection replays were removed. Listing-only views no longer select and decompile an initial function during store initialization.

`GeneratedSourceController.updateContext` now starts the bounded source-map selection and the independent cursor-symbol lookup concurrently. The instruction highlight can be published without waiting for symbol resolution.

### Reuse the current Listing for CodeLens navigation

The "Show Listing" CodeLens passes the function ID, source path, and first mapped instruction address from its already-loaded source map. `showListingForFunction` reveals the retained Listing in its existing editor group, or creates the single Listing view if one does not exist, then selects the mapped address. It does not route through full `selectFunction` initialization. The source-map fallback is limited to the target function and is used only when the CodeLens did not carry an address.

### Focused tests

- Added coverage for choosing the first instruction address for a function while ignoring mappings for other functions.
- Updated source-selection tests to verify the path avoids `function/get`, `cfg/get`, and `decompiler/get`, and suppresses duplicate requests.
- Added coverage that a Listing-only store initializes its workspace without loading the initial function.

Relevant files:

- [analysisPanels.ts](../../re-vscode/extension/src/analysisPanels.ts)
- [extension.ts](../../re-vscode/extension/src/extension.ts)
- [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts)
- [sourceMapping.ts](../../re-vscode/extension/src/sourceMapping.ts)
- [App.tsx](../../re-vscode/webview/src/components/App.tsx)
- [store.ts](../../re-vscode/webview/src/state/store.ts)
- [store.test.ts](../../re-vscode/webview/tests/store.test.ts)
- [sourceMapping.test.ts](../../re-vscode/extension/tests/sourceMapping.test.ts)

## Problems and Resolutions

### Redundant full function selection and queued RPC work

- **Symptom:** Selecting generated source did not promptly select Listing instructions; using "Show Listing" created another Listing and briefly stalled the application.
- **Trace evidence:** Grafana traces showed repeated `function/get` and `cfg/get` requests in a burst, taking approximately 4.0-5.8 seconds end-to-end. The backend handlers themselves were about 240 ms and 29 ms; the repeated requests spent roughly 5.5 seconds in client-to-backend delay/queueing. `source/map` was generally 18-23 ms, so it was not the dominant pause.
- **Root cause:** Source-selection synchronization could trigger `selectFunction` in addition to loading the mapped instruction addresses. That selection loaded full function/CFG/decompiler state. The CodeLens command opened Listing with a function ID, causing a new Listing to initialize and select a function, then sent another function selection. The panel also replayed source selections on three delayed timers.
- **Resolution:** Keep source-to-listing synchronization address-based, suppress identical in-flight/recent requests before RPC, remove delayed retries, and have CodeLens reveal the retained Listing and navigate to the already mapped function entry.

### Bounded Listing viewport cost

- **Evidence:** A correlated `listing/range` operation took about 2.25 seconds in the backend; `projection.listing.view_scope_rows` was about 449 ms. `listing/edges` took about 4.34 seconds end-to-end, with about 0.91 seconds in the backend and a 3.42-second client-to-backend delay; its bounded scope-row work was about 866 ms. A `source/resolveSymbol` outlier took about 833 ms, mostly in one event-store read.
- **Resolution:** The change avoids reopening/reinitializing Listing and avoids waiting for symbol resolution before publishing instruction highlighting. Existing viewport and edge-query costs remain separate backend work; this task does not redesign those SQL paths.

### Manual UI verification unavailable

- **Symptom:** The new Extension Development Host launched, but the computer-use helper failed before listing or capturing app windows (`failed to write kernel assets: The system cannot find the path specified`). The alternate Node-based UI helper returned the same environment error.
- **Resolution/status:** No UI automation or E2E tests were run. Build, focused tests, typechecks, and the required real extension launch succeeded. The source changes therefore have automated coverage, but visual confirmation of selection and same-tab navigation remains to be done in the launched host.

## Validation

All commands below ran from the frontend checkout `C:\RE\re-vscode`, except `git diff --check`, which ran from both worktrees.

- `pnpm --filter @recode/webview exec vitest run tests/store.test.ts` — passed, 23 tests, about 2.16 seconds.
- `pnpm --filter recode-vscode exec tsx tests/sourceMapping.test.ts` — passed; the command runner did not expose a separate elapsed time.
- `pnpm --filter @recode/webview typecheck` — passed.
- `pnpm --filter recode-vscode typecheck` — passed.
- `pnpm --filter @recode/webview exec eslint src/state/store.ts src/components/App.tsx tests/store.test.ts` — passed with zero errors and one existing warning in `App.tsx` about the `initialListingTarget` effect dependency.
- `pnpm --filter recode-vscode exec eslint src/sourceMapping.ts src/generatedSource.ts src/analysisPanels.ts src/extension.ts tests/sourceMapping.test.ts` — passed.
- `git diff --check` — passed.
- `pnpm run dev:extension:real:ready` — passed; frontend build/package completed and opened a new Extension Development Host. Total build/launch time was about 60 seconds. The launch created a temporary ready workspace and registered a live backend discovery instance (`op_8046a218d62be8f56a05927bfefdd352`, PID 5132, endpoint on loopback port 60582). No bearer token was included in the report.
- Full frontend suites and E2E were intentionally not run, as requested.
- The newly launched VS Code host is available for user inspection. An older development host was also live; it was left untouched.

## Performance and Process Reflection

- Total wall-clock time from report creation to final report update was about 27 minutes 3 seconds (19:31:15-19:58:18 UTC).
- Approximate time allocation from the timeline: investigation and trace review, about 10 minutes; implementation and focused regression coverage, about 10 minutes; checks and real-extension build/launch, about 4 minutes; final reporting and tool recovery, about 3 minutes. These phase values are estimates because the command runner did not expose individual durations for every check.
- Focused test/typecheck/ESLint commands were each run once after the edits; the webview store test duration was 2.16 seconds. The integrated build/launch ran once and took about 60 seconds. No expensive full suite or E2E run was repeated.
- Tooling lost about one minute on two UI-helper initialization failures. This prevented direct visual confirmation; it did not affect code changes or build/test results.
- An earlier frontend change was already staged in the shared checkout (`generatedSourceInventory.ts` and its test). Those staged edits were preserved; this task's edits remain unstaged. No cross-worktree changes or agent conflicts occurred.
- A future pass can shorten turnaround by using the runtime UI automation bridge that is available in this environment, or by adding a focused webview/component test for CodeLens reveal and source selection alongside the existing store tests.

## Final Outcome

- Implemented address-only source-to-listing selection without full function/CFG/decompiler loads.
- Removed delayed duplicate selection replays and guarded duplicate/in-flight selections before RPC work.
- Changed "Show Listing" to reveal and navigate the retained Listing panel instead of opening a second panel and loading the function again.
- Focused tests, typechecks, lint, and the real extension build/launch passed.
- No backend RPC was used for this task, and no full frontend or E2E suite was run.
- Remaining validation: visually confirm in the launched host that source selection highlights the matching Listing rows and "Show Listing" retains the existing tab without a long pause.
