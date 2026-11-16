# Execution Report: Limit Global Search Functions to Function Snapshots

## Task Statement

Correct the Global Search `Functions` filter so it contains only materialized function snapshots. A snapshot with a matching import entry belongs to `Import`; a snapshot with a PE export belongs to `Export`; every other snapshot belongs to `Internal`. Non-function symbols, including switch labels or other symbol-table entries, must not be presented as functions. Preserve the snapshot as the function identity so navigation and decompilation work.

The user attached screenshots showing a migration project with 3,121 combined function-category results, 1,164 exports, 1,957 imports, and zero internal results, and another view where `nNumberOfBytesToWrite`, `nNumberOfCharsToWrite`, and `_dcrt_write_console` appear under Import as external symbols. The user had reverted the previous attempt because it left Internal empty. Implement the classification from FunctionSnapshots, investigate why migration/search currently mixes symbols with functions, and validate through the `dev:extension:migration` profile using `rpc-agent.bat` as applicable.

## Execution Timeline

- 2026-11-15 23:34:45 UTC — Started task, created goal and report; checking repository state and existing search paths after the user's revert.
- 2026-11-15 23:38 UTC — Confirmed search mixed two independent sources: materialized functions and general symbols. Found the false-export rule treated every non-global/non-import symbol as an export; the GZF fixture explicitly contains no PE export-ID symbols.
- 2026-11-15 23:43 UTC — Changed function-category selection to filter snapshots by external linkage and explicit PE export-table identity. Updated search coverage so demangled symbol aliases resolve to the FunctionSnapshot and are not separate function results.
- 2026-11-15 23:49 UTC — First focused build reached the compile target but was interrupted after about four minutes at single-job parallelism; restarted the same filtered build at parallelism 8.
- 2026-11-15 23:54 UTC — Build completed. The initial two focused test cases exposed an obsolete “symbol query unavailable” fallback; removed that fallback for the dedicated Functions filter.
- 2026-11-15 23:58 UTC — Rebuilt and reran the focused checks successfully: CTest 7/7 elements passed, including the filtered RPC search and GZF migration cases.
- 2026-11-16 00:00 UTC — `pnpm run dev:extension:migration` completed frontend/backend build and launched the real migration Extension Development Host.
- 2026-11-16 00:02 UTC — Used `rpc-agent.bat` to query the live migration project and verify category totals, a symbol-only import name, and `WriteFile`.

## Implementation Details

- Extended `ProjectModelFunctionTextSearchRequest` with a validated category filter (`internal`, `import`, `export`, or `all`). SQLite now filters the current FunctionSnapshot index by category while preserving the existing bounded literal search, cursor, and page contract.
- Classified imported functions by `FunctionSnapshot.external`. Classified exports only when an actual `export-*` PE function symbol exists at the snapshot's exact address. Ordinary function symbols no longer mark snapshots as exports. Internal means a non-external snapshot with no PE export entry.
- Changed the dedicated `Functions` RPC path to query all three snapshot categories. It no longer calls the general symbol search, so labels, switch-related symbols, and symbol-only imports/exports cannot become function results or inflate the category counts. Non-requested groups still get exact counts but fetch only a one-row page.
- Kept combined `All` and `Globals` search behavior on the existing symbol query path.
- Updated the RPC API description and regression coverage. The migration integration test now asserts that category counts partition function snapshots exactly once, at least one internal function exists, the selected function gets its real stored category, and the screenshot's symbol-only `nNumberOfBytesToWrite` import is absent. The regular RPC search integration test verifies demangled aliases return the concrete function ID and never a `symbol.*` result.
- Changed files: [project_query.cppm](../core/contracts/project_query.cppm), [sqlite_entity_query.cppm](../runtime/storage/sqlite_entity_query.cppm), [search.cppm](../runtime/rpc/service/search.cppm), [backend_service_search_tests.cppm](../runtime/rpc/tests/integration/backend_service_search_tests.cppm), [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), and [API.md](../runtime/rpc/API.md).

## Problems and Resolutions

- The first category exclusion treated any ordinary symbol at a function address as a PE export. In GZF migrations those symbols are often ordinary labels/function names, so that rule removes real internal functions. Replaced it with the explicit `export-*` PE export-table identity plus matching function symbol kind/address.
- On the first build attempt, single-job compilation was too slow after CMake regenerated the C++ module graph; stopped at 294/628 tasks after approximately four minutes and reran with `CMAKE_BUILD_PARALLEL_LEVEL=8`.
- The first focused test run failed both selected cases because the symbol-search fallback still rejected `filter=functions` after the dedicated snapshot path stopped invoking symbol search. Removed `functions` from that fallback. The next focused run passed.
- The first `rpc-agent.bat discover` ran before the profile backend published its manifest and reported no instances. A subsequent discovery found the live instance; no project or service failure occurred.
- Passing nested JSON directly through `rpc-agent.bat call` was mangled by Windows command-line quoting. Switched to the tool's documented `call-base64` mode and captured clean JSON responses.

## Validation

- Passed filtered build and focused checks: `$env:CMAKE_BUILD_PARALLEL_LEVEL='8'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GlobalSearchPinsOneProjectionSnapshotForEntityTimestamps:BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive`. The first run compiled successfully but two selected tests failed at the obsolete fallback; after fixing it, the rerun passed all 7 CTest elements (37.15 seconds total). The two targeted GoogleTest cases passed; unrelated backend GoogleTests were filtered out. The one-job attempt was interrupted and is recorded above.
- Passed migration-profile launch: `pnpm run dev:extension:migration` from `C:\RE\re-vscode`. Frontend compilation, real backend build, packaging preparation, and Extension Development Host launch completed. Vite emitted its existing advisory that some chunks exceed 500 kB.
- Passed live RPC verification through `runtime/rpc/rpc-agent.bat` against the launched migration project: `workspace/load` reported 414 FunctionSnapshots; `search/global` with `filter=functions` returned `totalCount=414`, `internal=356`, `import=58`, `export=0`; searching `nNumberOfBytesToWrite` returned zero results; `WriteFile` returned one `import` result at `0x14000C1A0` with ID `FUN_14000C1A0`.
- Passed `git diff --check` with no whitespace errors.
- The full backend suite was not run. `build.bat --test` executed the filtered test configuration plus its CTest wrapper targets; the GoogleTest filter remained restricted to the two relevant integration cases.

## Performance and Process Reflection

- Wall-clock duration: approximately 28 minutes from 23:34:45 UTC to 00:02 UTC.
- Investigation took roughly 5 minutes; edits and test changes about 8 minutes; focused single-job build investigation about 4 minutes before it was interrupted; parallel build and focused test about 2 minutes; migration profile build/launch about 3 minutes; RPC and final diff checks under 2 minutes. These are estimates from tool timestamps and output.
- The first focused CTest run took 29.73 seconds and failed on the stale fallback. The passing rerun took 37.15 seconds. The profile's initial build/launch completed in about 75 seconds after its first 30-second yield. No full backend suite ran.
- Serial compilation was the main avoidable delay. Setting the C++ build parallelism to 8 at the start would have avoided the stopped build attempt. Direct JSON CLI quoting was another small tool cost; using `call-base64` from the first live RPC call would have avoided the malformed requests.
- No agents or separate worktrees were used. The query remains indexed: function candidates come from the current-function search indexes, and export membership checks look up symbols by function address.

## Final Outcome

- The dedicated Global Search Functions filter now returns only existing FunctionSnapshots. Imports, actual PE exports, and other functions are partitioned into Import, Export, and Internal respectively, and category totals equal the snapshot count without symbol duplicates.
- The dev:extension:migration profile compiled and launched; its live RPC results confirmed the counts and the WriteFile import identity/address, and excluded a non-function import symbol.
- The GZF test program has no `export-*` PE function symbols, so its live export category correctly has a count of zero. Export classification is covered by the indexed PE export ID/address predicate; the active migration fixture itself cannot exercise a nonzero export category.
- No schema or stored project format changed. No full backend suite was run.
