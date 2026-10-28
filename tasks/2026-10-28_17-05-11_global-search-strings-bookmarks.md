# Task: Trace Global Search storage paths for strings and bookmarks

## Task Statement

Explain how Global Search can find migrated strings and bookmarks given that they do not share the same persistence model. Trace the actual search and storage paths for both kinds and correct any misleading implication from the previous explanation.

## Execution Timeline

- 2026-10-28 17:05:11 UTC — Started focused source review and created this report.
- 2026-10-28 17:05–17:06 UTC — Traced the Global Search bookmark and string branches, the SQLite string query, and migration integration coverage.
- 2026-10-28 17:05:46 UTC — Completed the investigation and finalized the report.

## Implementation Details

Investigation only; no product changes were made.

- Global Search combines result groups from different sources. The bookmark branch iterates the backend's `context_.bookmarks` array and matches against bookmark ID, name, comment, and address. Migrated bookmarks are placed in this array by the migration backend, so they are searchable while present in that backend state. This path does not use SQLite.
- The string branch requires a pinned SQLite project query and calls `project_model_string_text_search_page`. That query filters current `data_objects` rows with `string_value=1`; searches of 3+ characters join the external-content trigram FTS table, and shorter/empty searches use bounded SQL matching. Results carry the string text and address.
- Integration coverage verifies imported bookmarks can be found through the bookmark filter and returned by Listing, and verifies imported strings can be found through the strings filter. A focused search integration test explicitly asserts that string search invokes the SQLite indexed query span.

Relevant sources: [Global Search implementation](../runtime/rpc/service/search.cppm), [SQLite string query](../runtime/storage/sqlite_entity_query.cppm), [migration search integration coverage](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), and [SQLite search-path integration coverage](../runtime/rpc/tests/integration/backend_service_search_tests.cppm).

## Problems and Resolutions

- The user correctly pointed out that searchability could sound inconsistent with the prior statement that bookmarks are not in SQLite. Traced each Global Search filter separately: strings are retrieved from SQLite, while bookmarks are searched directly from the in-memory backend bookmark collection. The two claims are consistent because Global Search merges multiple sources.

## Validation

- Read-only `rg -n` searches and focused PowerShell `Get-Content` slices confirmed the separate search branches and integration assertions.
- No build or tests were run; this was an explanation-only follow-up and source/tests were inspected without executing them.

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 0 minute(s) 35 second(s), measured from the UTC clock at task start through report completion.
- Investigation and synthesis took approximately 33 seconds; report file commands took under 2 seconds.
- Build/test durations and invocation counts: none; no build or test command was run.
- Time lost to retries/setup: none. The distinction was resolved by following each Global Search branch.
- No parallel agents or worktrees were used. Searching the two filter branches and SQLite query directly was sufficient.

## Final Outcome

- Confirmed that migrated strings are searchable from the SQLite typed-data projection, with trigram FTS for query strings of length three or more.
- Confirmed that bookmarks are searchable from the backend-owned bookmark collection in memory, not from the SQLite projection.
- Clarified that Global Search combines sources, so a result appearing in Global Search does not imply it is stored in one shared table.
