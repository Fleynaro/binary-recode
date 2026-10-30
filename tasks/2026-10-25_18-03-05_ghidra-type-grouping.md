# Ghidra Type Migration Grouping

## Task Statement

Fix Ghidra type migration so related imported types are grouped into source-like headers instead of producing one header per type. When the GZF archive identifies a source grouping such as `winnt.h`, place its related declarations together in `recode/types/ghidra/winnt/winnt.h`. Do not emit empty placeholder headers named `ghidra_type_*.h`. Preserve a practical balance: do not put all imported types in one `ghidra.h`, and do not create tens of thousands of individual headers for a large project such as GTA V. Validate the changes by launching `dev:extension:real:migration` against the fixture generated from `services/analyzers/tests/data/test_analyzers_integration.exe`, then inspect the resulting type files.

## Execution Timeline

- 2026-10-25 18:03 UTC - Started the focused type-grouping task in the main checkout after the user reprioritized the active work.
- 18:05 UTC - Confirmed the extractor created one type-file binding per canonical type. Read Ghidra `DataType.java`, `CategoryPath.java`, `DataTypesXmlMgr.java`, and `CreateDefaultGDTArchivesScript.java`; the default Windows GDT script lists `winnt.h`.
- 18:12 UTC - Changed the extractor to group by normalized saved category, map a leaf category such as `winnt.h` to `types/ghidra/winnt/winnt.h`, and separate uncategorized manager rows by manager. Updated focused tests and module docs.
- 18:14 UTC - First focused GZF test failed after 7.04 seconds because this fixture has `LPCSTR` and `WCHAR` but no `LPSTR`; removed only the unsupported fixture assertion.
- 18:17 UTC - Focused GZF test passed 1/1 in 6.20 seconds.
- 18:22 UTC - First RPC migration integration run failed after 116.59 seconds because test assertions still expected one `Entity.h` per type, 4,837 generated headers, and a deferred workspace inventory. The actual grouped result contained 497 headers. Updated the stale assertions to check category grouping and eager inventory.
- 18:25 UTC - An RPC build attempt was blocked in under one second by the task-owned development backend locking DLLs. Gracefully closed that development host and rebuilt.
- 18:28 UTC - Focused RPC migration integration passed: CTest 3/3, total 101.41 seconds; the migration test itself passed in 101.33 seconds.
- 18:31 UTC - Ran `pnpm run dev:extension:real:migration`; frontend build, backend build, packaging, and Extension Development Host launch succeeded. The command took approximately 139 seconds, including a 332-step native backend rebuild.
- 18:36 UTC - Confirmed the real migration generated 497 type headers, zero empty headers, zero `ghidra_type_*.h` placeholders, and `types/ghidra/winnt/winnt.h` containing `LPCSTR` and `WCHAR`. The imported project has a 3,390-byte `events.log` and a 53,166,080-byte primary SQLite projection.
- 18:37 UTC - Closed the migration host cleanly. A PowerShell cleanup command for its two temporary directories was rejected by the automatic safety review before execution; the directories were left intact.

## Implementation Details

The GZF records retain saved category paths but do not identify an individual generated C++ file for each datatype. The previous extractor used each type name as a header filename and emitted a one-element binding. The updated approach uses a normalized category as the binding identity and aggregates type IDs into one shared binding. A leaf category named `winnt.h` produces `types/ghidra/winnt/winnt.h`; uncategorized manager families get separate `_root` headers. Path components are normalized for stable portable paths, collisions get deterministic suffixes, and deep paths remain bounded. The category-count prepass computes progress denominators and retains a maximum of 131,072 distinct source keys.

Changed repository files:

- [`services/migrators/ghidra/gzf/gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm)
- [`services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm`](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm)
- [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm)
- [`services/migrators/ghidra/gzf/README.md`](../services/migrators/ghidra/gzf/README.md)
- [`services/migrators/ghidra/gzf/GHIDRA_PORT.md`](../services/migrators/ghidra/gzf/GHIDRA_PORT.md)
- [`services/migrators/ghidra/gzf/tests/README.md`](../services/migrators/ghidra/gzf/tests/README.md)

## Problems and Resolutions

The integration fixture does not contain `LPSTR`, even though it contains other `winnt.h` types. The test now asserts the fixture's actual `LPCSTR` and `WCHAR` types instead of assuming `LPSTR` is present. The first RPC migration test failure was due to stale expectations for the old one-type-per-header layout, not an import error; those assertions now require grouped files and the new `engine/engine.h` path. VS Code displayed its first-run sign-in overlay after launch, but the migration still completed in the background; the live backend and generated project were confirmed by RPC discovery and filesystem inspection. An initial read-only PowerShell inspection used the reserved `$Host` variable and failed without changing files; it was corrected to `$targetWindows`. A cleanup command for the closed host's temporary test output was blocked by automatic safety review before execution, so the generated workspace and isolated VS Code user-data directory remain available for manual cleanup.

## Validation

- Passed `.\build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress`: CTest 1/1 in 6.20 seconds. The first run failed in 7.04 seconds on the unsupported fixture-only `LPSTR` assumption. Initial build/configuration took approximately 86 seconds.
- Passed `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive`: CTest 3/3 in 101.41 seconds, including the selected migration integration test at 101.33 seconds. The preceding run took 116.59 seconds and failed only on stale type-file path/count/inventory assertions. An earlier attempt was blocked in under one second by a locked task-owned backend DLL; after closing the development host, the test passed.
- Passed `pnpm run dev:extension:real:migration` from the frontend checkout. Frontend production build completed (Vite 4.85 seconds); backend rebuilt and linked; extension packaging and Extension Development Host launch succeeded. A Vite large-chunk warning and npm dependency/TLS configuration warnings were emitted, but the command exited successfully. The generated real migration contains 497 non-empty `.h` files, zero `ghidra_type_*.h` files, `winnt/winnt.h` with `LPCSTR` and `WCHAR`, and the grouped `engine/engine.h`.
- Passed focused `git diff --check` for the implementation, tests, and module documentation.
- No frontend code changed, so frontend unit/integration suites were not run. No full backend suite was run; validation stayed focused on the extractor and RPC migration path.
- The temporary-output cleanup command was rejected before execution by the automatic safety review; no project files were deleted.

## Performance and Process Reflection

Wall-clock task time was approximately 34 minutes from 18:03 to 18:37 UTC. About 7 minutes went to source investigation, 5 minutes to implementation and docs, 4-5 minutes to native builds and focused tests, roughly 2.3 minutes to the real-extension build/launch command, and the remainder to inspecting the running project and updating the report. The GZF selected test ran twice (one fixture assertion failure, then pass); the RPC migration integration ran twice (first stale assertions, then pass), plus one sub-second attempt blocked on a file lock. The real extension command ran once. The RPC retry reused the build graph but still needed roughly 101 seconds. No full suites were repeated, and no frontend tests were run because the frontend was unchanged. Time was lost to one locked-DLL retry, manual inspection of the VS Code host's first-run overlay, and one reserved-variable command retry. The temporary cleanup was rejected before execution. No parallel agents or worktree conflicts occurred.

## Final Outcome

Ghidra migration now emits one header per saved category group rather than one header per type. The focused GZF and RPC migration tests pass, and the real migration produced 497 populated type headers with no placeholder or empty headers. `winnt.h` grouping is validated with the fixture's `LPCSTR` and `WCHAR` records. The broader GTA V import and its performance validation are outside this focused task. The migration Extension Development Host was closed, but its temporary workspace and isolated VS Code user-data directory remain because automatic review rejected their deletion.

