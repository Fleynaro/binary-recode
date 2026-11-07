# Task Execution Report: Data Type Picker Search Migration

## Task Statement

Inspect whether the data type picker used inside the structure editor and other editors uses the Global Search RPC. The picker is sluggish, so if it does not use Global Search, migrate it using the same approach as the recent task that moved the existing native VS Code picker/menu to Global Search RPC. Reuse the existing native picker behavior, and generalize shared logic where practical.

The user attached a screenshot showing the Data Type Editor for a structure named `Entit`. A field named `id` is being edited; the inline type input contains `uint8`, and a large autocomplete menu below it lists candidate data types such as `IMAGE_RICH_HEADER`, `ImageBaseOffset32`, and `TerminatedCString`. The reported issue is that this picker interaction lags.

## Execution Timeline

- Task start: 2026-11-07 16:58:46 UTC (precise timestamp recorded in the report filename).
- Created this report before repository investigation.
- 2026-11-07 16:58 UTC: Located the paired frontend checkout with `scripts/show_project_paths.bat`. Ran `scripts/setup_multi_workspace.bat`; its existing-workspace replacement prompt received no choice, so it kept the existing workspace and reported the pair ready. No workspace file was changed.
- 2026-11-07 17:00-17:08 UTC: Read the frontend `AGENTS.md`, confirmed the frontend worktree was clean, and reviewed the 2026-11-04 native picker task reports. Traced the inline picker from its React component through the data type, structure, global variable, and signature editors.
- 2026-11-07 17:08 UTC: Confirmed the inline picker is client-filtering the complete `types/get` summary array, while the native QuickPick already sends `search/global` with `filter: 'types'`, `typePicker: true`, a 140 ms debounce, and a 30-row cap. The shared inline component is used by structure fields, typedef targets, signature return/parameter types, and global variables.
- 2026-11-07 17:08 UTC: Estimated the change's effect before implementation: repeated client filtering becomes a bounded 30-result search after 140 ms idle; each active picker retains only one result page (roughly tens of result objects), with no disk growth. Existing editor-owned type summaries remain loaded for layout and validation, so this change does not remove those baseline editor caches or their initial RPC cost.
- Approximately 17:08-17:15 UTC: Updated the shared picker and extracted query/label helpers; adapted tests. Two test iterations exposed assumptions in browse-state handling and the mock search behavior, which were corrected before extending coverage for stale responses.
- Approximately 17:15-17:22 UTC: Ran focused typecheck, lint, formatting, and picker tests; fixed import ordering, assertions, and test setup. Repeated only the focused checks while iterating.
- Approximately 17:22-17:25 UTC: Launched the required real-ready integrated frontend session. The build and VS Code Extension Development Host startup completed successfully.
- Approximately 17:25-17:28 UTC: Exercised five type Global Search queries through the live backend, inspected correlated Tempo spans and Loki records, and completed final report evidence. Total elapsed wall-clock time from task start to report completion was about 29 minutes 32 seconds.

## Implementation Details

The shared inline picker in [`TypePicker.tsx`](../../re-vscode/webview/src/components/TypePicker.tsx) now uses the same `search/global` request contract as the native QuickPick. It sends `filter: 'types'`, `typePicker: true`, and `limit: 30` after 140 ms without input; a request sequence guard discards stale responses. [`typePickerSearch.ts`](../../re-vscode/webview/src/lib/typePickerSearch.ts) contains shared query and result-label helpers for pointer and array expressions. Selection preserves stable type IDs and resolves the corresponding summary only when selected. Users can still enter a complete type expression and press Enter to resolve or create wrappers. Search failures are surfaced in the picker.

The empty/browse state shows the current type; it does not retrieve the native picker’s extension-host recent-item list because the webview has no bridge to that list. The shared picker change covers structure fields, typedef targets, signature return and parameter types, and global variables. The request shape comment in [`index.ts`](../../re-vscode/contracts/src/index.ts) now describes `typePicker` as applying to native and inline pickers. Focused tests are in [`typePicker.test.tsx`](../../re-vscode/webview/tests/typePicker.test.tsx); behavior notes are in [`webview/README.md`](../../re-vscode/webview/README.md). The preceding native picker migration is documented in [`native_type_picker_recents.md`](../../re-vscode/tasks/2026-11-04_15-10-07_native_type_picker_recents.md).

Previously, each keystroke filtered the complete supplied type summary array and computed an expression for each candidate. `typeExpressionForId` constructs an ID map from the complete array, so repeating that operation per candidate made the picker work quadratic in the number of types. The new picker performs bounded result labeling and selection work on at most 30 server results per query. Parent editors still own their full type-summary arrays for editor layout and validation; their loading cost is outside this picker-search change.

## Problems and Resolutions

- Two investigation commands used an incorrect historical task filename and a nonexistent `mock-backend` path. Both were read-only lookup mistakes; corrected the filenames and searched the actual frontend/backend source trees. No files were changed by these failed commands.
- `setup_multi_workspace.bat` asked whether to replace the existing workspace template. No choice was provided to the noninteractive command, so it retained the existing workspace and finished successfully.
- The first focused picker test run failed 5 of 9 assertions because the browse-state UI treated an empty search query as browse mode even while displaying the current type. The component now distinguishes an active query from an empty input.
- The next picker test run failed 2 of 9 assertions because the test mock returned the full unfiltered catalog for a Global Search request. The mock now models the backend’s filtered page, and the test selects the intended wrapper result.
- An `rpc-agent.bat --help` probe exited because the CLI requires a `Mode`; a raw JSON invocation then failed Windows/PowerShell quoting (`Invalid JSON primitive: uint8`). A first attempt to base64-encode the payload in the isolated `functions.exec` JavaScript environment failed because `TextEncoder` is unavailable there. Resolved by using the CLI's `call-base64` mode with a small ASCII encoder. These were tooling invocation failures, not backend failures.
- One Loki query used a dotted structured-metadata key and was rejected by the selector parser. Retried with the normalized `recode_operation_id` key and retrieved the correlated records.

## Validation

Validation was performed in the paired frontend checkout `C:\RE\re-vscode`:

- Focused picker tests were run 5 times with `pnpm --filter @recode/webview exec vitest run tests/typePicker.test.tsx --maxWorkers=1 --minWorkers=1`. The first two runs failed for the test/UI issues described above; the next three passed, with final result 10/10 tests in 3.30 seconds. The preceding successful runs took 2.70 seconds (9/9) and 2.81 seconds (10/10). Durations for the first two failed runs were not captured.
- `pnpm typecheck` ran twice and passed both times (13.09 seconds and 12.13 seconds).
- `pnpm exec eslint contracts/src/index.ts webview/src/components/TypePicker.tsx webview/src/lib/typePickerSearch.ts webview/tests/typePicker.test.tsx` ran twice. First run found import ordering and two unnecessary assertions; those were fixed. Final run passed in 7.64 seconds.
- `pnpm exec prettier --write ...` ran 4 times while editing. Final `pnpm exec prettier --check contracts/src/index.ts webview/src/components/TypePicker.tsx webview/src/lib/typePickerSearch.ts webview/tests/typePicker.test.tsx webview/README.md; git diff --check` passed twice with no formatting or whitespace errors.
- The required `pnpm run dev:extension:real:ready` launch passed once in 17.55 seconds, built the extension and backend, and opened the VS Code Extension Development Host. Vite printed its existing large-chunk warning. Free space before the build was 12,475,330,560 bytes. The launched session's user data and fixtures remain in use by that session.
- Discovered the live backend through `runtime\\rpc\\rpc-agent.bat discover` and sent five successful `search/global` type-picker requests (`uint8`, `uint`, `int`, `float`, `bool`) with a 30-result limit. CLI wall times, including discovery/startup overhead, were 0.5947, 0.6003, 0.5996, 0.5855, and 0.5798 seconds (mean approximately 0.592 seconds; maximum 0.6003 seconds).
- Correlated the calls with Tempo and Loki. The observed `rpc.server` spans were 3.56-5.85 ms; `rpc.search.global` spans were 3.56-5.70 ms; SQLite `type_text_search` spans were 1.54-3.32 ms and reported `strategy=materialized_trigram_candidates`, with returned rows capped at 30. Loki returned matching “JSON-RPC request completed” and “Global search completed” records with the operation and trace IDs.
- The real-ready project was not the 200,000-function/10-million-instruction/500,000-reference planning-scale fixture. No backend SQL or index changed, so `EXPLAIN QUERY PLAN` was not rerun. Large-binary latency and memory validation therefore remain unmeasured; the RPC evidence verifies the existing search path on the available project, not the planning-scale baseline.
- No manual UI interaction was performed because the frontend `AGENTS.md` prohibits computer-use UI automation. The production integrated session was launched, and component behavior was exercised by the focused tests.

## Performance and Process Reflection

Elapsed wall-clock time was approximately 29 minutes 32 seconds (16:58:46-17:28:18 UTC). Approximate activity allocation: 10 minutes investigation and repository/setup tracing; 6 minutes implementation; 5 minutes test and lint iteration; 18 seconds for the integrated build/launch; about 5 minutes for live RPC/telemetry checks; and the remainder for reporting and coordination. These phase estimates are based on the timeline, not separately instrumented durations. Most individual commands ran synchronously; there were no long polling loops, parallel agents, worktree conflicts, rebases, or duplicated implementation work.

Focused validation was rerun after relevant fixes rather than running a full test suite. Command counts: picker test 5 runs (2 failed iterations, 3 passing); typecheck 2 runs; changed-file ESLint 2 runs (1 initial failure, 1 pass); Prettier write 4 runs; final Prettier check plus `git diff --check` 2 runs; integrated ready launch 1 run. The final picker run took 3.30 seconds, final typecheck 12.13 seconds, final ESLint 7.64 seconds, and integrated launch 17.55 seconds. Other than the fixed test/tool invocation issues above, measured command time was short and there was no significant waiting on external services. A similar change could be faster by configuring the search mock to enforce query filtering before the first test run and using the documented base64 RPC invocation shape from the outset.

## Final Outcome

The inline data type picker did not use Global Search RPC; it filtered the full editor-provided type catalog locally. It now issues debounced, bounded Global Search requests and shares the approach used by the native picker across the structure and other editors that use the common component. Focused tests, typecheck, lint, formatting, live RPC sampling, telemetry correlation, and the required integrated ready-profile launch passed.

Remaining limitation: editor-owned full type-summary caches remain in place, and the available project was not large enough to validate the planning-scale baseline. The real-ready session remains open as required by the frontend workflow.
