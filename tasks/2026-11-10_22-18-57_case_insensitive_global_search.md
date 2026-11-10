# Task Execution Report

## Task Statement

Make entity search case-insensitive if it is straightforward. The user attached a screenshot of Global Search with the Functions filter selected and the qualified query `engine::Ped::`; results include names such as `engine::Ped::damage`, `engine::Ped::kind`, and `engine::Ped::update`. Implement case-insensitive matching for qualified entity search while preserving the SQLite-backed bounded-search design and current namespace-rename behavior. The user's existing preference is to run focused tests rather than complete suites.

## Execution Timeline

- 2026-11-10 22:18:57 UTC - Started the task and created this report in the existing paired worktree.
- 2026-11-10 22:19 UTC - Initial inspection found entity-name matching already uses SQLite LIKE/FTS behavior that folds ASCII case, while qualified namespace resolution and subtree ranges use binary equality/ranges. An existing NOCASE namespace index appears reusable, so the likely fix needs no new index or migration work.
- 2026-11-10 22:23 UTC - Added focused regressions for mixed-case qualified type/function searches, namespace-prefix function results, and a global variable searched through a renamed namespace. Replaced single exact-path lookups with bounded SQL CTEs over the existing NOCASE index.
- 2026-11-10 22:36 UTC - Focused type/function integration and namespace-rename/type-picker integration both passed after the case-insensitive implementation; the final backend diff check passed.

## Implementation Details

- [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm) now resolves both a qualified query's direct namespace and its namespace-prefix interpretation through `project_namespaces_by_search_path` with `COLLATE NOCASE`. The CTEs return stable IDs for all ASCII-case-equivalent path rows, including paths whose spellings differ only by case, then the existing namespace-first symbol/function/type indexes select matching entities.
- Entity-name matching continues to use the existing SQLite LIKE and FTS predicates, which fold ASCII case. The same qualified type query path serves the type picker, so no frontend normalization or new picker-specific index is required.
- This change adds no schema or index and retains no extra in-memory namespace catalog. It uses two indexed path lookups per qualified query and does not affect bulk/GZF migration index maintenance. Updated [`runtime/rpc/API.md`](../runtime/rpc/API.md) and [`runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md`](../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md) to document matching and query cost.
- Added integration coverage in [`runtime/rpc/tests/integration/backend_service_search_tests.cppm`](../runtime/rpc/tests/integration/backend_service_search_tests.cppm) and [`runtime/rpc/tests/integration/backend_service_source_map_tests.cppm`](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm) for case variants of type, function, global variable, namespace-prefix, type-picker, and renamed-namespace queries.

## Problems and Resolutions

- An exact process lookup for the prior worktree's migration host returned no matching VS Code process. No process was terminated; the backend test build proceeded without a locked executable.
- The first RPC build emitted nonfatal CMake module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` while regenerating C++ module dependencies. The build continued, linked the backend and RPC test executable, and exited successfully; the incremental focused rerun also completed successfully despite the same diagnostics.
- MSVC emitted an existing C4834 warning at the invalid-type-picker `EXPECT_THROW` assertion in `backend_service_search_tests.cppm`; it predates the added regression block and did not fail compilation or tests.

## Validation

- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.DependentLookupFindsEngineAggregateTypesAndFields` passed. The selected RPC integration target took 9.99 seconds; all 7 selected/companion CTest checks passed in 10.63 seconds. It verifies mixed-case direct qualified type and function search plus case-insensitive namespace-prefix results.
- After extending the rename fixture to send an uppercase qualified query with `typePicker: true`, `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.NamespaceRenamePersistsAcrossNestedAndAncestorSourceRefreshes` passed; the selected target took 7.97 seconds and all 7 selected/companion checks passed in 8.10 seconds. The same test verifies a case-insensitive global-variable query after the namespace rename.
- The direct namespace-rename binary was also run once before the final type-picker assertion and passed 1/1 in 7.24 seconds; the final wrapper rerun above includes the latest assertion.
- `git diff --check` passed in the backend worktree; it also passed in the paired frontend worktree, which has no changes from this task.
- No frontend source changed, so frontend or E2E suites were not run. No full backend suite was run, honoring the user's focused-test preference.

## Performance and Process Reflection

The task took about 18 minutes 48 seconds wall-clock, from 22:18:57 UTC to the final checks at 22:37:45 UTC. Investigation took an estimated 5-6 minutes, editing and review 4-5 minutes, and build/test waiting about 6 minutes; the remaining time covered report updates and short validation commands. The first `build.bat rpc --test` invocation took about 5 minutes 40 seconds because CMake regenerated the toolchain and rebuilt 659 C++ module/test steps. Its later focused rerun took 28.15 seconds and rebuilt 48 steps. The direct integration binary took 7.45 seconds. RPC CTest command counts: the qualified type/function test ran once; the namespace-rename/type-picker test ran once through the build wrapper and once directly before adding the final type-picker case. Both wrapper commands selected one integration case plus 6 fast companion checks rather than running the full suite. The direct and wrapped test runs all passed. CMake's module-location diagnostics were nonfatal but consumed review time; they did not require code changes. No worktree conflicts, frontend edits, retries of failed tests, or additional indexes were introduced. The query uses an existing NOCASE B-tree, so persistent disk, RAM, and bulk-migration costs are unchanged. Full-scale query latency/RSS was not benchmarked because this change reuses indexed access paths and the user requested focused checks.

## Final Outcome

Qualified Global Search and type-picker matching now ignores ASCII case in entity names and qualified namespace paths. The implementation uses the existing NOCASE namespace index and stable namespace IDs, so renamed paths remain current, case variants can resolve to all matching namespaces, and no new migration/index cost is introduced. Focused backend checks passed for types, functions, globals, namespace-prefix results, the type picker, and namespace rename.

Matching follows SQLite's built-in `NOCASE`/LIKE and FTS behavior, which folds ASCII case; full Unicode case folding is not added. Full backend/frontend suites and real E2E tests were intentionally not run per the user's focused-test preference.
