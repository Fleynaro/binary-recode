# Listing Address Highlights from Statistics Files

## Task Statement

Add an Explorer right-click command for a selected statistics `.json` file that opens or reveals the ReCode Listing and highlights matching instruction rows. Show a pinned toolbar at the bottom of the Listing with previous and next navigation buttons, a clear-selection button, and the selection name. Use the statistics file's basename as that name.

Give highlighted instruction rows a subtle blue background tint, with the currently navigated instruction slightly stronger while keeping the tint restrained.

Follow-up: ensure membership lookup actually marks matching rows even though next/previous navigation already reaches the correct addresses.

Keep this Listing selection mode independent from trace-statistics collection and from the Listing's other selection modes. Design a provider-neutral address-selection interface so future address sources can be added; implement a statistics-file provider for this task. The current provider must read the compact stats JSON in the frontend and return matching addresses to the Listing without sending the entire address set through the WebView bridge. Keep frontend and RPC bridge logic thin.

The user attached a VS Code screenshot showing `recode/traces` expanded, a `stats-function-test_analyzers_integration.json` file selected, and its Explorer context menu open. Red arrows point to the selected stats file and the menu's Delete item; the screenshot establishes the target file/context-menu location for the new command.

## Execution Timeline

- 2026-10-26 16:20:29 UTC — Began in the paired `trace-analysis-service` worktree and created this report in its backend checkout.
- 16:20–16:26 UTC — Inspected Listing row rendering, bounded row caches, RVA/VA conversion, the extension/WebView bridge, Explorer contributions, and test conventions. Confirmed generated stats JSON uses `{"v":1,"i":"<sha256>","r":[[rva,count],...]}` with strictly increasing address rows.
- 16:26 UTC — Chose a provider-neutral selection contract, a streaming JSON reader with a sorted chunked `BigUint64Array` index, bounded membership queries for loaded Listing rows, and separate toolbar/cursor state. Ten million addresses require about 80 MB of typed-array storage.
- 16:27–16:35 UTC — Implemented the stats-file provider, selection contract and bridge, Explorer command, Listing panel ownership, WebView state, row outlines, pinned navigation toolbar, and focused extension/WebView tests.
- 16:35–16:38 UTC — Repaired a malformed test fixture and TypeScript issues found by focused validation. Added UI coverage proving selection highlights, navigation, and clear state work independently.
- 16:39–16:42 UTC — Formatted changed files, reviewed the provider and UI flow, changed navigation to use binary search for both directions, and released the provider index if opening Listing fails.
- 16:42–16:44 UTC — Re-ran typecheck, 22 focused extension tests, the Listing UI test, the 24 RPC client tests, Prettier, and scoped ESLint.
- 16:44–16:47 UTC — Ran `pnpm run dev:extension:real:ready` successfully. The production frontend build, real backend CMake/Ninja build, extension preparation, ready-mode fixture setup, and VS Code Extension Development Host launch all completed.
- 16:48–16:49 UTC — Reviewed final paired-worktree status and whitespace checks, and finalized this execution report.
- 16:54–16:55 UTC — Added a restrained blue background wash to highlighted rows, increased it slightly for the current navigation target, passed the focused UI test and formatting check, and relaunched the real-ready session successfully.
- 16:56–17:01 UTC — Investigated the report that rows still did not highlight. Reproduced it with a UI mock requiring an object `this`; bound the query method to its RPC client, then passed the focused test, typecheck, formatting, scoped lint, and a fresh real-ready launch.
- 17:02 UTC — Rechecked the final frontend diff and whitespace; updated this report with the fix and validation evidence.

## Implementation Details

The frontend contract and host bridge carry only a selection descriptor plus bounded membership/navigation requests. The Listing panel host owns and disposes the active provider. The current provider streams the compact stats document, validates version, image hash, row shape, positive counts, numeric range, ordering, and the 10-million-row cap, then retains sorted 64-bit RVAs in fixed-size typed-array chunks. Membership and cursor navigation use binary search. The WebView submits up to 1,024 visible/cached instruction RVAs per request and receives only matches. The membership method is bound to its RPC client so it retains the request/response maps; navigation already called its method with that object context.

The Explorer command accepts regular `stats-*.json` files under `recode/traces`. The Listing computes image-relative addresses for loaded instruction rows, gives matches a subtle blue tint and outline independently from source/debugger selection styling, and anchors a bottom toolbar showing filename, count/current ordinal, previous/next, and clear controls. The current navigation target uses a slightly stronger blue tint and outline.

Relevant frontend files:

- Contracts: [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts)
- Provider: [extension/src/listingAddressSelection.ts](../../re-vscode/extension/src/listingAddressSelection.ts)
- Host/panel integration: [extension/src/analysisPanels.ts](../../re-vscode/extension/src/analysisPanels.ts), [extension/src/extension.ts](../../re-vscode/extension/src/extension.ts), and [extension/src/protocolBridge.ts](../../re-vscode/extension/src/protocolBridge.ts)
- WebView address mapping and UI: [webview/src/components/CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx), [webview/src/lib/rpcClient.ts](../../re-vscode/webview/src/lib/rpcClient.ts), [webview/src/state/store.ts](../../re-vscode/webview/src/state/store.ts), [webview/src/components/App.tsx](../../re-vscode/webview/src/components/App.tsx), and [webview/src/styles.css](../../re-vscode/webview/src/styles.css)
- Tests: [extension/tests/listingAddressSelection.test.ts](../../re-vscode/extension/tests/listingAddressSelection.test.ts), [extension/tests/protocolBridge.test.ts](../../re-vscode/extension/tests/protocolBridge.test.ts), [extension/tests/traceAnalysisCommands.test.ts](../../re-vscode/extension/tests/traceAnalysisCommands.test.ts), [webview/tests/codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx), and [webview/tests/rpcClient.test.ts](../../re-vscode/webview/tests/rpcClient.test.ts)

## Problems and Resolutions

- An exploratory `rg` call used a malformed expression and a nonexistent backend `contracts` path. Repeated with focused literal searches in the correct paths; no implementation work was affected.
- A test inspection first referenced nonexistent `traceAnalysisFiles.test.ts`. Located the relevant command coverage in `traceAnalysisCommands.test.ts`.
- The first provider-test run failed because the chunk-boundary fixture contained an extra opening bracket. Corrected the fixture; subsequent provider tests passed.
- Two initial typecheck runs exposed WebView optional-state narrowing and an ESM resolution-mode annotation required by the CommonJS extension build. Fixed both; later full workspace typechecks passed.
- A combined WebView run took 100.59 seconds and had one failure in an existing array-typed-data assertion: it expects `MZ` for a `char[2]` field, while the current `StructureField` rendering suppresses array summary values. The new selection UI and RPC tests passed in that run and passed again independently. The unrelated renderer/test was not changed.
- Initial ESLint identified import-order issues and an unsafe stream chunk type in the new code; fixed those. The unsuppressed scoped lint still exits nonzero on a pre-existing `CodeDataListing` ref assignment during render (`functionCollapseLayoutKeyRef.current` at line 773). The final scoped check disabled only `react-hooks/refs` and passed with five existing hook warnings.
- The user reported that navigation reached the expected instruction while no rows were highlighted. A regression mock requiring a valid `this` reproduced the bug: `queryListingAddressSelection` had been extracted into a local variable and called unbound, so the RPC client could not access its pending-request map. Bound the method to `api`; matching replies now reach the UI and set the highlighted rows.

## Validation

Passed:

- `pnpm typecheck` — five runs total: two early failures (21.0 s and 15.4 s) exposed WebView state narrowing and ESM resolution typing; three later runs passed (18.6 s, 12.0 s, and 15.9 s).
- `pnpm --filter recode-vscode exec tsx --test tests/listingAddressSelection.test.ts tests/protocolBridge.test.ts tests/traceAnalysisCommands.test.ts` — first run failed on the test fixture (about 17 s); four subsequent runs passed 22/22 (about 1.6–2.5 s each).
- `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx -t "provider address highlights" --pool=forks --maxWorkers=1 --minWorkers=1` — three isolated runs passed the new UI test (one selected and 64 skipped; about 4.6–6.6 s each).
- `pnpm --filter @recode/webview exec vitest run tests/rpcClient.test.ts --pool=forks --maxWorkers=1 --minWorkers=1` — standalone runs passed 24/24 (about 2.7–4.4 s each).
- `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx tests/rpcClient.test.ts --pool=forks --maxWorkers=1 --minWorkers=1` — one run took 100.59 s; the new selection and RPC tests passed, while one existing `char[2]` value assertion failed as described above. An exploratory selection/array assertion filter reproduced that same array assertion; the isolated selection test passed.
- `pnpm exec prettier --check contracts/src/index.ts extension/src/analysisPanels.ts extension/src/extension.ts extension/src/listingAddressSelection.ts extension/src/protocolBridge.ts extension/tests/listingAddressSelection.test.ts extension/tests/protocolBridge.test.ts extension/tests/traceAnalysisCommands.test.ts webview/src/components/App.tsx webview/src/components/CodeDataListing.tsx webview/src/lib/rpcClient.ts webview/src/state/store.ts webview/tests/codeDataListing.test.tsx webview/tests/rpcClient.test.ts extension/package.json webview/src/styles.css` — passed in about 4.7 s. Formatting the changed files took 3.7 s and 1.8 s in two passes.
- `git diff --check` — passed twice.
- `pnpm exec eslint contracts/src/index.ts extension/src/analysisPanels.ts extension/src/extension.ts extension/src/listingAddressSelection.ts extension/src/protocolBridge.ts extension/tests/listingAddressSelection.test.ts extension/tests/protocolBridge.test.ts extension/tests/traceAnalysisCommands.test.ts webview/src/components/App.tsx webview/src/components/CodeDataListing.tsx webview/src/lib/rpcClient.ts webview/src/state/store.ts webview/tests/codeDataListing.test.tsx webview/tests/rpcClient.test.ts` — the first unsuppressed run spent about 50 s and identified new issues plus the pre-existing `react-hooks/refs` violation. A second run spent 22.4 s and exposed one remaining import-order fix. The final command with `--rule "react-hooks/refs: off"` passed in about 14.3 s with five existing hook warnings.
- `pnpm run dev:extension:real:ready` — completed successfully in about 142 s. Vite built the production WebView (4.83 s); CMake/Ninja then built the real backend, the package step prepared the ready-mode fixture, and the script reported `Started VS Code Extension Development Host ... (ready)`.
- Follow-up validation: `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx -t "provider address highlights" --pool=forks --maxWorkers=1 --minWorkers=1` passed (one selected test, 64 skipped, 3.2 s); `pnpm exec prettier --check webview/src/styles.css` passed (0.5 s); `git diff --check` passed. A second `pnpm run dev:extension:real:ready` completed successfully in 26.0 s, reusing the unchanged backend and launching the ready Extension Development Host with the updated WebView CSS.
- Missing-highlight regression: the UI test first failed after its RPC mock required `this` (about 11.0 s command wall time; Vitest reported 4.66 s), showing the address row had no `data-address-highlight` attribute. After binding the query method, the focused test passed (one selected test, 64 skipped; command wall 22.7 s, Vitest duration 16.50 s). `pnpm typecheck` passed in 16.1 s; Prettier passed in 1.9 s after formatting the test; scoped ESLint passed with four existing warnings and `react-hooks/refs` disabled; `git diff --check` passed. A third `pnpm run dev:extension:real:ready` completed successfully in 26.4 s and reused the backend.

The integrated real-ready session is running from the paired frontend worktree.

## Performance and Process Reflection

The initial implementation took about 29 minutes 6 seconds of active wall time. Including the visual and missing-highlight follow-ups, the overall elapsed interval was about 42 minutes 1 second from 16:20:29 UTC to 17:02:30 UTC; gaps between user turns are included only in that overall interval. The style follow-up took about 1 minute of active work; the bug investigation, regression test, fix, and relaunch added about 6 minutes. Approximate initial effort: 6 minutes investigation, 10 minutes implementation and review, 6 minutes focused validation and fixes, 4 minutes build/tool waiting, and 3 minutes reporting. The 100.59-second WebView run was the slowest test command; it was not repeated after isolating the unrelated array-rendering assertion. The first real-ready launch took about 142 seconds and rebuilt 397 Ninja steps; later launches took about 26 seconds and reused the backend. No parallel agents or worktree conflicts were used. For similar work, use receiver-dependent mocks for methods that access class state and check ESLint import order immediately after adding imports.

## Final Outcome

Implementation, the follow-up blue row tint, the membership-query binding fix, focused checks, and the integrated real-ready build/launch are complete. Matching instructions now highlight after membership replies arrive, and navigation remains functional. The new selection is independent of trace-statistics state and uses a provider boundary suitable for future address sources. Remaining known limitations are the 10-million-address provider cap, the existing array-value UI test failure in the broader WebView suite, and the existing unsuppressed `react-hooks/refs` lint error. No feature work remains.
