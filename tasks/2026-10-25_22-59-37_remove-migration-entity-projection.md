# Remove the Migration-Only Entity Projection

## Task Statement

Remove the GZF-specific `migration_entities` persistence and make migrated instructions and project records use the same canonical event, object, listing-chunk, and SQLite paths as analyzer-created projects. Migration records may exist in temporary staging while extraction and conversion run, but completed projects must use the ordinary ReCode model without a separate migration entity store or query API. Preserve legacy history decoding where needed, but do not emit migration-only durable state for new imports.

## Execution Timeline

- 2025-10-25 22:59:37 UTC — Began auditing the migration projection and the user's request to remove the parallel entity storage path.
- 2025-10-26 — Removed migration-only reads from project-model enumeration, decompiler symbol lookup, source generation, and SQLite query APIs. Removed the now-unused migration paging types from the generic contract.
- 2025-10-26 — The RPC build exposed import-time record converters still referenced by `ProjectSession`; moved the conversion boundary into the import path and mapped records to existing core models and event/listing publishers.
- 2025-10-26 — The first focused integration attempt found a GZF opaque reference endpoint that the address parser rejected. Added a tagged non-memory address space for opaque reference keys.
- 2025-10-26 — The canonical-projection integration test passed twice, including after removing the unused snapshot paging types from the migration contract.

## Implementation Details

- [project_session.cppm](../runtime/project/project_session.cppm) now converts the temporary normalized stream into ordinary function, symbol, datatype, type-file, string, and reference models. Instructions are published with the regular `ListingChunkPublisher` and `ListingChunkPublished` events. Event drafts continue through the usual `events.log` and SQLite projection commit path.
- Removed migration snapshot paging and query fallbacks from [software_model_projection.cppm](../runtime/projections/software_model_projection.cppm), [project_query.cppm](../core/contracts/project_query.cppm), [sqlite_entity_query.cppm](../runtime/storage/sqlite_entity_query.cppm), [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm), and [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm).
- Removed the dead migration snapshot parser from [sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm). Schema setup drops legacy migration entity and type-search tables only to clean up projections created by older versions.
- Removed `MigrationEntityPage` and `MigrationEntityKeysetPage` from [migration.cppm](../core/contracts/migration.cppm); the provider-neutral contract now describes extraction streams, progress, and manifests without implying a durable imported snapshot.
- Updated the storage and GZF port documentation to describe temporary staging and canonical post-import storage.
- The canonical migration integration test checks entity counts, absence of migration-only entity/type-search tables and `ProjectMigrationImported` events, listing-chunk publication, ordinary SQLite tables, DELETE journal mode, absence of WAL files, and `PRAGMA integrity_check`.

## Problems and Resolutions

- The initial RPC build failed because import-time converter calls remained after migration query decoders were removed. The converters were implemented in the project import helper namespace rather than restoring any projection query or persistence fallback.
- The first focused import test failed on a GZF reference whose source endpoint was encoded as `ghidra-key:0x…`. Such identities are now retained in a tagged `ghidra-key` address space and are never treated as RAM offsets. The final test-mode build also printed CMake module-location disagreement diagnostics while scanning the existing graph; Ninja completed successfully, and the selected test passed with exit code 0.
- A patch attempt initially targeted the wrong insertion context and made no source changes. The patch was reapplied against the actual namespace boundary.
- Test-mode configuration caused a large C++ module rebuild after the generic contract interface changed. This was build-graph recompilation, not a runtime or test infrastructure failure.

## Validation

- `.\build.bat rpc` — passed once after the import conversion helpers were added; approximately 60 seconds wall time.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationUsesCanonicalEntityAndListingProjections` — run four times:
  - First run failed in the test body after 6.94 seconds because opaque reference source addresses were not yet handled. The full build-and-test command took approximately 159 seconds.
  - Second run passed the selected GoogleTest case in 26.21 seconds; CTest reported 3/3 selected/dependent targets passed. The command took approximately 201 seconds.
  - Third run, after removing the unused migration paging contract types, passed in 19.53 seconds; CTest reported 3/3 selected/dependent targets passed. The command took approximately 245 seconds.
  - Final run, after expanding the schema assertion to include both legacy migration type-search tables, passed in 24.97 seconds; CTest reported 3/3 selected/dependent targets passed. The command took approximately 63 seconds. CMake printed stale module-location disagreement messages during graph scanning, then completed the build and test successfully with exit code 0.
- `git diff --check` — passed on the final source state. Git printed existing LF-to-CRLF working-copy notices for several files, but no whitespace errors.
- A source audit found no active migration entity read/write/query API or table creation. The only remaining runtime references are `DROP TABLE/INDEX IF EXISTS` cleanup statements for older projections.
- The full backend suite was not run: this task was validated with the focused migration test, as requested by the repository's fast-feedback guidance. The focused integration test also runs SQLite integrity and WAL assertions.

## Performance and Process Reflection

- Elapsed wall time from the recorded task start (2025-10-25 22:59:37 UTC) to final validation (2026-10-26 01:43:38 UTC) was approximately 2 hours 44 minutes. This spans multiple conversation turns and includes coordination time.
- Measured build/test command time in this task was approximately 12 minutes: about 1 minute for the compile-only RPC build, 159 seconds for the first focused attempt, 201 seconds for the second attempt, 245 seconds for the third attempt, and 63 seconds for the final attempt. The previous failed compile from the earlier continuation added roughly another 2.5 minutes.
- The selected test itself took 6.94 seconds on the failed first attempt, then 26.21, 19.53, and 24.97 seconds on the three passing runs. Most elapsed command time was CMake/C++ module compilation and relinking.
- Exact editing-versus-investigation time was not tracked separately; together they account for the remaining elapsed time after build/test waits. No agents or additional worktrees were used.
- No full suite was repeated. The first test failure was a code defect and was corrected before the final pass. The test-mode build was repeated because the contract interface had changed and dependent modules needed recompilation.

## Final Outcome

- New GZF imports no longer retain normalized entities in a dedicated SQLite table or expose migration-specific read/query APIs.
- Imported instructions use ordinary immutable listing-chunk objects and publication events. Functions, symbols, types, strings, and references use ordinary model events and SQLite projections.
- Legacy migration tables are removed when opening older projects; legacy completion-event decoding remains for existing event histories, while new imports do not emit that event.
- The focused canonical migration test and RPC build pass on the final code. The complete backend test suite was not run. This change does not add import mappings for auxiliary GZF families that lack a current canonical model; in particular, bookmarks, comments, and saved-memory metadata remain unsupported or skipped and need separate follow-up work.



