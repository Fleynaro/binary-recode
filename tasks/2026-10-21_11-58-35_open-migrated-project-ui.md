# Open Migrated Projects in the Workspace

## Task Statement

The user reports that migration now completes, but the imported project does not open in VS Code: migrated project entities, functions, the Listing, and Global Search are not visible. Diagnose the post-migration lifecycle and workspace data flow, then make the migrated project become an active and usable ReCode workspace in the destination VS Code window. Verify that project metadata and imported entities are reflected in the UI, including Listing and Global Search, using the existing GZF integration scenario where possible.

## Execution Timeline

- 2026-10-21 11:58:35 UTC - Started investigation in the paired migration worktrees; traced the destination editor, React workspace gate, app store, and migration RPC result flow.
- 2026-10-21 12:03 UTC (approx.) - Found that migration destination panels were always rendered in `search` mode, so the full-width editor never mounted `CodeDataListing`; added a Listing-mode migration handoff and automatic first-function selection.
- 2026-10-21 12:08-12:11 UTC - Added store and UI E2E assertions. The first E2E compile exposed an unchecked array access; after fixing it, the runtime E2E showed that Listing worked but the backend Global Search index returned zero imported functions.
- 2026-10-21 12:12-12:18 UTC (approx.) - Traced search to the normal SQLite function-event index, which does not contain rows for compact migration snapshots. Added a snapshot-backed fallback and extended the GZF RPC integration test.
- 2026-10-21 12:18-12:24 UTC - Rebuilt the RPC backend, passed the GZF integration test, corrected the E2E selector to include category-suffixed function groups, and passed the full migration handoff E2E.
- 2026-10-21 12:24-12:27 UTC - Ran final diff checks and launched `pnpm run dev:extension:real:ready`; it exited successfully and opened the real ready-mode VS Code window.

## Implementation Details

- The destination migration editor now opens in Listing mode and is titled `ReCode Project`; migration setup in the source window remains in Search mode. If an existing setup editor is reused for a destination, its Webview reloads into Listing mode and replays the migration only after the fresh Webview readiness handshake. See [globalSearchView.ts](../../re-vscode/extension/src/globalSearchView.ts).
- After `project/migrate` and `workspace/load` succeed, the frontend selects and loads the first imported function and its initial instruction page, matching ordinary workspace initialization. See [store.ts](../../re-vscode/webview/src/state/store.ts).
- Global Search uses the bounded in-memory function snapshots when SQLite's ordinary function-event search returns no rows. This preserves the compact single-snapshot event log while making imported names pageable and searchable through the existing RPC response contract. See [search.cppm](../runtime/rpc/service/search.cppm).
- Added store assertions for active function/instruction loading in [store.test.ts](../../re-vscode/webview/tests/store.test.ts), GZF RPC assertions for all 408 imported functions and name lookup in [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), and UI assertions for visible Listing instructions plus Global Search function results in [project-migration.test.ts](../../re-vscode/e2e/project-migration.test.ts).

## Problems and Resolutions

- Initial Listing implementation opened correctly, but the first real E2E confirmed `search/global` returned `totalCount: 0` for a 408-function migration. The search service queried only native function-event rows; GZF imports store function payloads in the migration snapshot projection. Added a fallback over already-materialized snapshots and asserted the full count plus ID-based search in the backend integration test.
- The first UI store/typecheck run failed because an edit removed the existing RPC call counter declaration from a neighboring test; restored that declaration. The migration regression itself passed in that run, and the complete store test file passed on retry.
- The first E2E test compilation failed with TS2532 because the test indexed a possibly missing result; added an explicit guard. A later E2E run proved the backend results were visible but timed out on an overly narrow selector; Global Search groups carry a category suffix such as `functions-internal`, so the test now matches that prefix. The next E2E passed.
- PowerShell does not resolve a script in the current directory by bare name; the initial `build.bat` command failed immediately and was rerun as `.\build.bat`.
- Several early source lookups used the repository root instead of the frontend's `extension` or `webview` subdirectories, and one `rg` expression was malformed. Those read-only commands failed quickly; corrected paths and targeted reads provided the needed evidence.
- The successful real UI run still displays a nonfatal `decompiler/get` warning for the initially selected imported function (`No decoded function/decompiler is available`). Listing instructions and Global Search results load correctly; decompiler materialization from the imported GZF snapshot remains a separate limitation.

## Validation

- Passed: `pnpm build:contracts` (2.33 s).
- Passed: `pnpm --filter @recode/webview exec vitest run tests/store.test.ts --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` (19/19 tests; final run 3.45 s). The earlier run failed because of the missing neighboring counter described above.
- Passed: `pnpm --filter @recode/webview typecheck` (final run 9.32 s) and `pnpm --filter recode-vscode typecheck` (4.05 s). The earlier Webview typecheck failed on the same counter edit; extension typecheck passed on its first run.
- Passed: `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive`. The RPC GZF integration case passed; CTest reported 3/3 executables passed, with the RPC test taking 15.29 s. The CMake graph regenerated and compiled 606 C++ steps in this focused RPC mode, taking approximately 3m15s.
- Passed: `node tools/run-real-e2e.mjs --test-file project-migration.test.js` (1/1 test; final run approximately 75 s, UI case 19.7 s). It verifies the success report, event log and projection, a populated Listing with instruction rows, and Global Search results for migrated functions. Two earlier runs exposed and resolved the backend search gap and selector mismatch; the initial run stopped at test compilation.
- Passed: `pnpm run dev:extension:real:ready` from the frontend checkout (exit code 0). It rebuilt frontend artifacts and the real backend, prepared the integration workspace, and started the ready-mode VS Code Extension Development Host. Its incremental C++ build compiled 318 steps and took approximately 75 s.
- Passed: `git diff --check` in both backend and frontend worktrees.
- Intentionally skipped full-repository builds/tests, formatters, and static analysis; focused RPC, store, typecheck, and real UI E2E coverage exercised the changed paths.

## Performance and Process Reflection

- Total wall-clock duration: approximately 29 minutes, from 11:58:35 UTC to 12:27:40 UTC.
- Approximate effort: 9 minutes investigating frontend/backend data flow, 6 minutes editing, 11 minutes building and running validation, and 3 minutes on command waits, retries, diff review, and reporting. These estimates are based on the task timestamps and command durations and sum to the approximately 29-minute wall-clock duration.
- Validation commands were run once per final check except: `node tools/run-real-e2e.mjs --test-file project-migration.test.js` was invoked four times total: one compile-only attempt failed on a test type error, then three VS Code runtime attempts (the first exposed missing backend search results, the second exposed a selector mismatch, and the final run passed). The four invocations consumed about 5 minutes total, of which roughly 4 minutes 46 seconds were runtime E2E. The focused store test and Webview typecheck were each retried once after correcting the accidentally removed RPC counter.
- The `rpc --test` build took about 3m15s because CMake regenerated the broader dependency graph (606 steps). The required ready-mode launch rebuilt 318 steps in about 75s. Repeating these builds was necessary: the first produced the integration-tested backend, and the second was the mandated integrated frontend launch using the paired real backend.
- The three runtime E2E attempts consumed approximately 4 minutes 46 seconds in total; about 3 minutes were spent on failures that revealed backend/search and selector issues, rather than environment or infrastructure problems. The separate compile-only E2E attempt took about 14 seconds. The cached VS Code installation avoided a download.
- No agent delegation, parallel-worktree conflict, rebase, or blocked file occurred. Fast feedback came from the Webview store test and typechecks; the real E2E and C++ build were reserved for after the data-flow fixes.
- A similar task would be faster if the paired workspace's extension build reused the existing CMake dependency graph without regenerating the full RPC dependency set, and if the migration E2E asserted actual search/listing data from its first run rather than only checking that the Global Search surface mounted.

## Final Outcome

- Completed: migrated GZF functions and instructions open in a populated central Listing; the first function is active; Global Search exposes all 408 imported functions; the existing compact event history is unchanged.
- Completed: focused frontend and backend regression coverage passes, the real migration E2E passes, and the real ready-mode VS Code development window is running.
- Remaining limitation: the imported GZF snapshot does not provide a decoded decompiler artifact for the first selected function, so VS Code shows a nonfatal decompiler warning even though Listing and Global Search are ready. Further work to produce ReCode decompiler artifacts for imported functions is outside this workspace-visibility fix.
