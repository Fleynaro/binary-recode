# Structure Field Name Uniqueness

## Task Statement

When opening a structure editor in the GTA 5 migration frontend, duplicate field names imported during GZF migration cause validation and layout errors. Move field-name uniqueness resolution out of source materialization and into structure creation/persistence: within each structure, preserve the first field name and suffix later collisions as `_`, `_2`, `_3`, and so on, following the existing namespace uniqueness behavior for functions, types, and globals. Persist the resolved names in storage (SQLite projection and event log). The materializer must emit the stored names without inventing `recode_field_*` suffixes. Complete the fix and launch the `dev:extension:gta5` profile.

## Execution Timeline

- 2026-11-13 11:26:50 UTC — Started; searched recent task reports and found `recode_field_*` collision rewriting in both source text generation and source-map construction. Confirmed field uniqueness is validated by the core descriptor but no canonical normalization was applied before migration persistence.
- 2026-11-13 11:29 UTC — Added ordinal-stable field-name resolution in the core datatype model. Applied it before GZF migration event creation and project type upsert; then moved the final persistence guarantee into the shared `TypeStateChanged` event factory after finding direct legacy/PDB type-event producers.
- 2026-11-13 11:32 UTC — Removed synthetic field collision suffixes from source rendering and source-map generation; updated core, renderer, and source-map regressions and module documentation.
- 2026-11-13 11:35 UTC — Ran focused core and source-materialization validation. Both test targets passed.
- 2026-11-13 11:35–11:39 UTC — Ran `pnpm run dev:extension:gta5` from `C:\RE\re-vscode`; frontend and real backend builds passed and the isolated Extension Development Host started against `C:\RE\projects\gta5` with the GTA 5 GZF archive.
- 2026-11-13 11:39–11:48 UTC — Waited for import/projection writes. The project marker records `migrationFormat: ghidra.gzf`, the GTA5 archive path, and `analysisComplete: true`. The event log stabilized; the generated `source_000.h` shows the example vtable members using `vfunction3`, `vfunction3_`, `vfunction4_`, `vfunction4_2`, and later numeric suffixes.
- 2026-11-13 11:49 UTC — Queried SQLite's persisted type-search index: 14,130 structure rows, 139,193 field rows, and zero groups with duplicate field names within one structure.
- 2026-11-13 11:50 UTC — Added a direct event-factory regression after the producer audit; reran the focused core tests successfully.
- 2026-11-13 11:52–11:54 UTC — `build.bat rpc_compile` passed, compiling the current core event factory, project session, GZF migration, source materialization, and runtime RPC library targets.
- 2026-11-13 11:59 UTC — Updated core and materialization documentation, reran `git diff --check`, confirmed no implementation-side `recode_field_*` remains, and finalized this report.

## Implementation Details

[`core/domain/data_type.cppm`](../core/domain/data_type.cppm) now resolves duplicate structure field names in stable ordinal order: first occurrence remains unchanged, then `_`, `_2`, `_3`, skipping any already occupied spelling. [`core/events/type_events.cppm`](../core/events/type_events.cppm) applies normalization at the shared type-event boundary, covering direct producers as well as edits. [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) also normalizes explicitly before upsert and while promoting GZF migration descriptors, so the in-memory DTO, event log, and SQLite projection all receive canonical names.

[`services/source_materialization/src/text_builder.cppm`](../services/source_materialization/src/text_builder.cppm) now emits the stored field spelling after identifier sanitization, and [`source_map_builder.cppm`](../services/source_materialization/src/source_map_builder.cppm) maps that same spelling to the stable field ID. Neither creates `recode_field_*` names. The renderer still reserves emitted names for synthetic padding fields. Core and service documentation now record this ownership contract.

## Problems and Resolutions

- A first SQLite inspection assumed `data_types.payload` contained JSON. It is an empty projection column in this schema, so that query could not inspect descriptors. Switched to the persisted `data_type_search_documents` index, which stores one row per structure field and supports an exact duplicate-group query.
- Two `project/status` calls through `rpc-agent.bat` did not return while the large import/backend work was active; each was canceled after waiting. This did not block verification through the project marker, SQLite index, generated header, and visible ReCode Listing window.
- Computer Use could read the Extension Development Host window but could not activate it for opening the structure-editor command. The project remained open on ReCode Listing. The generated GZF header for the user's example and the SQLite field index were checked directly instead.
- An early inline Python/SQL command had shell-quoting errors and exited immediately; corrected the invocation. No repository or project data was changed by the failed command.

## Validation

- `cmd /d /c "build.bat core --test --gtest_filter=CoreDataTypeTest.ResolvesRepeatedStructureFieldNamesBeforePersistence"` — passed; 25.6 seconds; 1 run.
- `cmd /d /c "build.bat source_materialization --test --gtest_filter=SourceMaterializationTypeRendering.RendersPersistedResolvedMemberNames:SourceMaterializationSourceMap.MapsTypeFieldsAndBitWidthsToStableIdsAndCurrentGeneration"` — passed; 33.5 seconds including the final 3.3-second wait for the build session; 1 run.
- `cmd /d /c "build.bat core --test --gtest_filter=CoreDataTypeTest.ResolvesRepeatedStructureFieldNamesBeforePersistence:CoreDataTypeTest.TypeEventsPersistResolvedStructureFieldNames"` — passed; 19.4 seconds; 1 run.
- `cmd /d /c "build.bat rpc_compile"` — passed; approximately 2 minutes 28 seconds; 1 run. This compiled the current changed core, migration, project, and runtime RPC library graph. The already-running backend executable was not relinked after this final direct-event-boundary addition.
- `pnpm run dev:extension:gta5` from `C:\RE\re-vscode` — exited successfully in about 4 minutes 11 seconds, built frontend/real backend, and started the GTA 5 Extension Development Host. Migration completion was checked through the project marker (`analysisComplete: true`, `migrationFormat: ghidra.gzf`), the stable event log, the populated projection and generated source files. The persisted field-search index had 14,130 structures and 139,193 field rows; query `GROUP BY type_id,name HAVING COUNT(*) > 1` returned zero rows. The sample generated vtable header contains `vfunction3_`, `vfunction4_`, and `vfunction4_2`, with no `recode_field_*` fields.
- `git diff --check` — passed once.
- Two `project/status` RPC attempts each waited more than 10 seconds without a response and were canceled; project status was instead verified from the persisted marker and projection. A structure-editor UI open was not verified because the Extension Development Host window could not be activated through Computer Use.

## Performance and Process Reflection

- Total wall-clock duration: approximately 32 minutes 32 seconds (11:26:50–11:59:22 UTC). Investigation and design took about 4 minutes; source edits and review about 8 minutes; focused builds/tests about 1 minute 20 seconds; the GTA profile build/launch about 4 minutes 11 seconds; migration/projection observation and waiting about 12 minutes; the final dependency rebuild and report/doc updates about 5 minutes.
- Validation command counts: core focused test command ran twice (25.6 and 19.4 seconds); source-materialization focused test ran once (33.5 seconds); `rpc_compile` ran once (about 148 seconds); GTA profile launch ran once (about 4m11s); `git diff --check` ran once. No full test suite was run; focused test cases cover the changed core invariant, event serialization boundary, renderer output, and source mapping.
- The full compile graph rebuilt 423 steps after the core event-factory module changed; that broader rebuild was run once to validate downstream C++ module compatibility. It passed. The launcher itself built 509 backend steps because the checkout had not recently built the real backend; this was required by the requested GTA profile.
- RPC checks spent about 60 seconds waiting before cancellation, and UI activation attempts failed immediately. No parallel agents/worktrees were used. The first SQLite query took one retry after the wrong payload assumption. A more targeted query-plan-first inspection of the type-search schema would have saved that query and its truncated output.

## Final Outcome

- Duplicate structure field names are resolved before durable type events and during both project upsert and GZF promotion. SQLite/event data stores the resolved names; materialization no longer invents `recode_field_*` suffixes. Core, renderer, source-map, and current C++ compile validation passed.
- `dev:extension:gta5` launched successfully and imported the GTA5 GZF archive. SQLite reported no duplicate field-name groups; the generated header demonstrates the requested `_`, `_2`, `_3` convention. The extension host remained on ReCode Listing; the Structure Editor itself could not be opened through UI automation, and the real backend's `project/status` RPC did not return while backend work was active.
- The current `rpc_compile` build validated changed C++ libraries. The already running backend executable came from the earlier successful GTA profile build, before the final shared event-factory change; GZF migration itself had the explicit normalization in that build. A relink/restart of the active project session remains useful for exercising all changes together in one fresh backend process.
