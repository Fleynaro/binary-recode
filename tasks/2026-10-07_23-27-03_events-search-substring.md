# Execution Report: Improve Project Events Search Matching

## Task Statement

Investigate and fix Project Events Log search behavior where searching for `count` returns no results even though a visible `GetTickCount` event appears in the timeline. Preserve complete-history backend search and the currently selected filters, and add regression coverage for searching within a symbol name.

## Execution Timeline

- 2026-10-07 23:27:03 UTC — Began investigation and created this report.
- 2026-10-07 23:27 UTC — Traced search from the RPC filter through the SQLite FTS query and confirmed the existing index used whole-token prefix matching.
- 2026-10-07 23:28 UTC — Verified SQLite FTS5 trigram `LIKE` matches `count` inside `GetTickCount`; implemented index migration, substring query patterns, and a real RPC fixture regression.
- 2026-10-07 23:31 UTC — Focused native RPC build/test and diff checks passed; finalized this report.

## Implementation Details

- In [`../runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm), replaced word-prefix event search with literal substring patterns against an FTS5 trigram index (`detail=none`). Multiple search terms remain AND-combined, exact filters and snapshot pagination are unchanged, and longest terms are emitted first so FTS5 can narrow matching rows efficiently.
- Existing project databases receive a one-time rebuild of the replacement index from their durable `event_history.search_text`; only after the rebuild succeeds is the old word-token FTS table dropped. Future event writes update the trigram index in the same SQLite transaction, with duplicate identities guarded explicitly.
- Added a production RPC regression in [`../runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm): under the `SymbolStateChanged` filter, the query `count` must return the imported `GetTickCount` symbol event.
- Updated [`../runtime/rpc/API.md`](../runtime/rpc/API.md) and [`../runtime/storage/README.md`](../runtime/storage/README.md) to describe substring matching and the persisted-index migration.

## Problems and Resolutions

- The old FTS tokenizer indexed `GetTickCount` as one token. Its prefix query could match `get` or `gettick`, but not the suffix `count`, which explains the empty result despite the event being visible under the selected kind filter.
- FTS5's trigram tokenizer supports indexed `LIKE '%term%'` substring matching. A local SQLite 3.50.4 experiment confirmed that `count` matches `GetTickCount`; the configured native dependency is SQLite 3.53.4 with FTS5.
- The native test fixture contains the same imported symbol event, so the focused RPC integration test verifies the user-reported case end to end rather than only testing a standalone query helper.

## Validation

- `python -` SQLite FTS5 trigram experiment — confirmed `%count%`, `%GetTickCount%`, and multi-term patterns match the expected indexed text; confirmed two-character fragments are also supported by the `LIKE` fallback path.
- `\.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectEventHistorySearchesAndPagesTheFullSnapshot` — build completed and the focused GoogleTest passed (1/1, test body 39 ms; the executable setup took about 7.2 seconds). The build refreshed 454 Ninja actions after detecting a different MSVC toolchain in this worktree; wall time was about 2 minutes, estimated from process start and CTest log timestamps.
- [`../build/Testing/Temporary/LastTest.log`](../build/Testing/Temporary/LastTest.log) records the matching event-history integration case passing. Other CTest entries in the filtered wrapper run had no matching GoogleTest cases.
- `git diff --check` — passed.

## Performance and Process Reflection

- Total wall-clock duration was about 4 minutes 37 seconds (23:27:03–23:31:40 UTC).
- Investigation and SQLite behavior verification took about 1 minute; edits and report updates about 1.5 minutes; the focused build and CTest took about 2 minutes. No separate full-project test run was repeated.
- The build was slower than the narrow feature iteration because CMake detected a newer MSVC toolchain and refreshed 454 Ninja actions. No command failures, worktree conflicts, or duplicated implementation work occurred.
- A future optimization would be a dedicated storage migration test so the old-index upgrade can be exercised without rebuilding the broad RPC dependency graph.

## Final Outcome

Searching `count` now matches the visible `GetTickCount` event while the backend still searches all matching history and honors active filters and snapshot paging. Existing indexed history is migrated on project open, and the focused native regression passes. The running backend must be rebuilt/restarted before the user's current VS Code session uses the updated index and query behavior.
