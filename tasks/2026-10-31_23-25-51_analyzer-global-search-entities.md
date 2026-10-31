# Execution Report: Analyzer Entities in Global Search

## Task Statement

During analyzer execution in `services/analyzers`, the system produces multiple entity types, including strings and bookmarks. The migration workflow (for example, `dev:extension:real:migration`) imports these entities successfully, and they are discoverable in global search. The ordinary analysis workflow (`dev:extension:real:ready`) does not make them available in global search. Investigate whether analyzers emit these entities and fix the ordinary-analysis path so strings and bookmarks become searchable without relying on migration.

## Execution Timeline

- 2026-10-31 23:25:51 UTC: Started the task, confirmed the worktree had no pre-existing changes, and created this report before code investigation.
- 2026-10-31 23:31:11 UTC: Traced analyzer outputs through the legacy adapter and SQLite search projection. The analyzer context retains strings as typed data, but the adapter promotes bookmarks without publishing data-object events for strings. Global string search reads the indexed typed-data projection. Existing integration coverage did not require a positive string-search result.
- 2026-10-31 23:32:40 UTC: The default focused RPC build was blocked before compilation because the live backend held the shared build outputs. Left that process untouched and switched to an isolated build.
- 2026-10-31 23:49:42 UTC: Added analyzer-string promotion and focused RPC regressions; the isolated RPC test build and filtered CTest run passed. Removed the isolated build artifacts and reviewed the final diff.

## Implementation Details

- `services/analyzers/shared/src/analyzer_context.cppm` records discovered strings in both its string and typed-data collections.
- `runtime/project/analysis/legacy_analysis_adapter.cppm` now promotes each discovered string as a selected `core::DataObject` event with a stable address-and-extent ID, string-search flag, and analyzer provenance. It rejects ranges that would overflow and adds only an aggregate string count to analysis telemetry; no string contents are logged.
- The adapter already promotes analyzer bookmarks into the durable project model; the SQLite bookmark index includes these events. That behavior was retained and is now covered by a global-search regression.
- `runtime/rpc/service/search.cppm` serves strings from the indexed SQLite typed-data query and bookmarks from the indexed listing-bookmark query.
- `runtime/rpc/tests/integration/backend_service_search_tests.cppm` now requires global search to return the fixture's analyzer-produced string and analyzer-generated bookmark IDs after ordinary analysis, not migration.
- No search RPC, schema, or API contract changed. Analysis emits the existing `DataObjectStateChanged` event, whose projection already maintains the FTS5 string-search index.

## Problems and Resolutions

- `build.bat rpc --test --gtest_filter=...` stopped before configuration because the active `recode-backend.exe` and a staged DLL were locked by the user's running backend. The process was not terminated. Ran the same RPC test target through the `rpc_debugger` build mode with an isolated `RECODE_BUILD_DIR`, which avoids clearing or publishing over the shared build.
- The existing build cache had `BUILD_TESTING=OFF`, so `cmake --build build --target recode_runtime_rpc_tests` could not find the target. Two attempted Ninja dry runs only rechecked/reconfigured CMake and did not provide a useful preview. The isolated build configured tests explicitly and completed successfully.
- CMake printed non-fatal C++ module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` while generating the test target's dependency file. Compilation, linking, and the filtered CTest run still completed successfully; neither analyzer module was changed.

## Validation

- Passed: `build.bat rpc_debugger --test --gtest_filter=BackendServiceIntegrationTest.GlobalSearchStringsFilterUsesIndexedSqlitePage:BackendServiceIntegrationTest.GlobalSearchReturnsStableEntityCategories`, with `RECODE_BUILD_DIR` set to an isolated temporary build and `CMAKE_BUILD_PARALLEL_LEVEL=4`. It built the RPC backend/test target and ran the focused RPC test executable; CTest reported `recode_runtime_rpc_tests` passed in 6.32 seconds (6.81 seconds total test time).
- The GoogleTest filter covered both modified integration cases: the known analyzer string returned exactly one string result, and analyzer-generated bookmark IDs were searchable after ordinary analysis.
- Passed: `git diff --check` (five runs). Git emitted only the working-copy LF-to-CRLF normalization warning for the two edited C++ module files.
- Did not run the full test suite or launch `dev:extension:real:ready`. The active backend made the default publication build unsafe; the isolated backend integration build covered the changed path without interrupting the user's session. No frontend files changed.
- The temporary build directory was deleted after validation. No test artifacts were added to the repository.

## Performance and Process Reflection

- Total wall-clock duration: 23 minutes 51 seconds, from 2026-10-31 23:25:51 UTC to 2026-10-31 23:49:42 UTC.
- Estimated time by phase: source investigation and regression design, about 7 minutes; code/test editing, about 2 minutes; isolated build and test, about 10 minutes; build troubleshooting and cleanup, about 5 minutes. The shell runner did not report per-command wall times, so these phase figures are estimates; the CTest duration is exact.
- Validation counts: the final isolated `build.bat` command ran once and its focused CTest executable passed once (6.32 seconds). The normal RPC wrapper was attempted once and stopped before compilation because of the live process lock. The existing-cache CMake test-target build was attempted once and found `BUILD_TESTING=OFF`; the dry-run preview was attempted twice and only rechecked/reconfigured CMake. `git diff --check` ran five times and passed with line-ending warnings.
- Scope stayed focused: no full project suite, performance benchmark, API, or frontend checks were run. A fresh isolated RPC build required about 1,600 Ninja actions because the active backend prevented safe reuse of the shared output; only the two relevant GoogleTests ran. No agents, worktrees, rebases, merge conflicts, or duplicated implementation work were involved, and no external wait was used.
- The change adds one durable data-object event and FTS posting per discovered string. Search-time behavior remains the existing indexed, paginated SQLite query, with no added cache or project-wide search scan. Analysis event staging grows with the number and text size of discovered strings, as does persistent event/projection storage; the string count for the 200,000-function / 10-million-instruction / 500,000-reference planning baseline was not available, so large-binary memory and disk growth were not benchmarked. The final temporary build was removed to restore disk space.
- For a similar task, checking the shared-build process lock and test cache before the first build would avoid the failed default build and dry-run attempts. A reusable isolated test-build directory would also avoid the one-time full dependency rebuild without touching the user's active backend.

## Final Outcome

- Ordinary analysis now promotes analyzer-produced strings into the same SQLite-backed string search path used by migration imports. Analyzer-produced bookmarks were already promoted on the ordinary full-analysis path and are now explicitly regression-tested as searchable.
- No migration behavior or RPC API changed. The live backend was intentionally left running and still uses its already-loaded binary; the source change takes effect after the backend is rebuilt/restarted.
- Remaining validation limitation: no large-binary resource benchmark or full VS Code `dev:extension:real:ready` launch was run. The focused RPC integration tests passed, and the isolated build artifacts were removed.
