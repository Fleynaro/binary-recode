# Task: Clarify MigrationEntity storage and backend use

## Task Statement

Explain what `MigrationEntity` represents, whether it is stored in the project''s SQLite projection or elsewhere, whether it is used only for strings and bookmarks or for other migration data too, and how the backend consumes it. Resolve the user''s observation that the backend currently uses this table.

## Execution Timeline

- 2026-10-28 17:01:36 UTC — Started follow-up source investigation and created this report.
- 2026-10-28 17:01–17:02 UTC — Traced the contract, backend producer-consumer queue, GZF''s separate temporary SQLite staging index, project normalization, and projection schema/test assertions.
- 2026-10-28 17:02:59 UTC — Completed investigation and finalized this report.

## Implementation Details

Investigation only; no product source changes were made.

- `MigrationEntity` is a provider-neutral transport record with `kind`, `source_id`, and JSON `payload_json`; its contract defines generic entity streams for migration providers, not only strings and bookmarks. The GZF provider emits families such as functions, symbols, instructions, data types, strings, references, bookmarks, comments, memory records, and auxiliary records.
- The backend does use `MigrationEntity`, but it passes instances through an in-memory bounded `MigrationEntityPipe`: up to 64 MiB or 8,192 queued entities, with producer backpressure. The importer reads into bounded normalization batches (up to 8,192 records or 16 MiB) and emits canonical project events/listing chunks for supported families.
- Current canonical promotions include functions, symbols, data types, type-file bindings, strings, references, and instructions. A string becomes `DataObjectStateChanged`; bookmarks are intercepted into backend Listing state; unrecognized/unmapped families are counted as unsupported or handled through ordinary input loading.
- The project SQLite schema does not create a `migration_entities` table. Initialization drops that legacy table and its old indexes. Integration tests assert that `migration_entities` and `migration_imports` are absent after a current migration.
- A distinct temporary SQLite database, `source-rows.sqlite`, is created under a unique temporary directory by the GZF extractor. Its `source_rows` and related staging tables index saved source records and joins during extraction; its owner removes the directory when extraction finishes. It is not a table of `MigrationEntity` objects and is not part of the project projection.
- The destination project retains canonical events, current SQLite projections, and listing objects. The migration entity stream/snapshot itself is not retained as a project-sized intermediate object.

Relevant sources: [MigrationEntity contract](../core/contracts/migration.cppm), [bounded backend pipe and consumer](../runtime/rpc/backend_service.cppm), [GZF temporary source index](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm), [project stream importer](../runtime/project/project_session.cppm), [projection schema cleanup](../runtime/storage/sqlite_projection_store.cppm), [storage migration notes](../runtime/storage/README.md), and [integration assertions](../runtime/rpc/tests/integration/backend_service_project_tests.cppm).

## Problems and Resolutions

- The phrase “uses this table” could refer to the `MigrationEntity` transport contract, the removed legacy `migration_entities` project table, or the extractor''s temporary `source_rows` SQLite table. Searched all three paths and distinguished them by ownership, lifecycle, and schema.
- No implementation failure or unresolved source ambiguity remained.

## Validation

- Read-only source inspection with focused `rg -n` searches and PowerShell `Get-Content` slices. Confirmed the entity contract fields, queue bounds, batch bounds, emitted family mapping, temporary source-index path/schema/cleanup, explicit legacy-table drop, and integration-test assertion that legacy tables are absent.
- No build or tests were run; this task only explains existing behavior and makes no code changes.

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 1 minute(s) 23 second(s), based on the UTC clock from task start through final report update.
- Investigation and synthesis took approximately 82 seconds; report file creation/update commands completed in under 2 seconds total.
- Build/test durations and invocation counts: not applicable; no validation executable was run.
- Time lost to retries/setup: none material. The three similarly named concepts were handled by following their separate code paths.
- No parallel agents or worktrees were used. Starting with the `MigrationEntity` contract and searching exact legacy table names kept the investigation focused.

## Final Outcome

- Confirmed that the backend currently uses `MigrationEntity` as an in-memory streamed transport DTO, not as a persistent project SQLite table.
- Confirmed that it represents many migration families, not just strings and bookmarks.
- Confirmed that the legacy `migration_entities` project table is dropped, while GZF has a separate temporary `source_rows` SQLite database used only to stage/query source records during extraction.
- Confirmed that canonical project facts are written to the ordinary event log, current SQLite entity tables, and listing object store.
- No source changes or follow-up implementation were requested.


