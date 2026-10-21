# Ghidra GZF Migration Record

## Status

- **Complete for the checked-in fixture:** native envelope validation, raw-DEFLATE unpacking, LocalBufferFile and DBHandle catalog reading, primary-table extraction, saved address reconstruction, function/symbol joins, saved instruction decoding, FileBytes chain reconstruction, initialized memory chunks, and string-literal extraction.
- **Complete for durable lossless preservation:** one compact `ProjectMigrationImported` event references an immutable versioned NDJSON object. Projection replay validates its framing and manifest totals, then rebuilds the provider-neutral `migration_imports` and `migration_entities` tables.
- **Partial for native ReCode model integration:** functions, instructions, and symbols are adapted into the workspace's established query views. All remaining saved rows, including types, memory, strings, bookmarks, comments, and references, remain queryable as migration entities with their original typed source fields. They are not falsely represented as analyzer-produced event families where invariants differ.
- **Pending beyond this archive:** other Ghidra LocalBufferFile versions, uncommon DB schema/key encodings, Ghidra project folders, ZIP64 archives, archive formats other than a packed Program GZF, and logical reference-object reconstruction from Ghidra's bidirectional indexes.

## Original Ghidra Sources Studied

The paths below are relative to `GHIDRA_SOURCE_DIR`.

### Packed archive and DB storage

- `Ghidra/Framework/FileSystem/src/main/java/ghidra/framework/store/local/ItemSerializer.java` and `ItemDeserializer.java` define ObjectStream framing, packed-item metadata, streaming ZIP contents, and descriptor checks.
- `Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/GzfLoader.java` recognizes packed Program archives and delegates the contained program to Ghidra's normal loader.
- `Ghidra/Framework/FileSystem/src/main/java/ghidra/framework/store/db/PackedDatabase.java` connects the packed item to the database implementation.
- `Ghidra/Framework/DB/src/main/java/db/buffers/LocalBufferFile.java`, `db/DBParms.java`, `db/DBBuffer.java`, and `db/ChainedBuffer.java` define the database header, master root, direct/indexed chained buffers, sparse overlay sentinel, and byte transform.
- `Ghidra/Framework/DB/src/main/java/db/MasterTable.java`, `db/TableRecord.java`, `db/NodeMgr.java`, `db/Schema.java`, `db/Field.java`, and `db/DBRecord.java` define table catalogs, schemas, typed fields, and record storage.
- `Ghidra/Framework/DB/src/main/java/db/LongKeyInteriorNode.java`, `VarRecNode.java`, `FixedRecNode.java`, `VarKeyNode.java`, `VarKeyInteriorNode.java`, `VarKeyRecordNode.java`, `FixedKeyNode.java`, `FixedKeyInteriorNode.java`, `FixedKeyVarRecNode.java`, and `FixedKeyFixedRecNode.java` define the B-tree node families needed by the fixture.

### ProgramDB managers

- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/ProgramDB.java` stores Program properties and constructs versioned state.
- `.../map/AddressMapDB.java` and `.../map/AddressMapDBAdapterV1.java` define encoded address keys and address-space bases.
- `.../function/FunctionAdapterV3.java`, `.../function/FunctionManagerDB.java`, and `.../function/FunctionDB.java` define function records, bodies, and the symbol identity relation.
- `.../symbol/SymbolDatabaseAdapterV5.java` defines names, namespaces, types, sources, flags, and primary symbols.
- `.../code/InstDBAdapterV1.java`, `.../code/DataDBAdapterV0.java`, `.../code/CommentsDBAdapterV1.java`, and `.../code/CommentHistoryAdapter.java` define saved listing, data, and comment records.
- `.../bookmark/BookmarkDBAdapterV3.java` defines persisted bookmark addresses, types, and categories.
- `.../data/ArrayDBAdapterV1.java`, `.../data/ComponentDBAdapterV0.java`, `.../data/CategoryDBAdapterV0.java`, and `.../data/CallingConventionDBAdapterV0.java`, along with the datatype adapters, define stored type-manager records.
- `.../mem/MemoryMapDBAdapterV3.java`, `.../mem/FileBytesAdapterV0.java`, `.../mem/FileBytes.java`, `.../mem/FileBytesSubMemoryBlock.java`, and `.../mem/BufferSubMemoryBlock.java` define memory block variants and source-byte relationships.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/mem/MemoryMapDB.java` enforces non-overlapping memory-block ranges in `checkRange`, which permits indexed predecessor lookup of the single initialized sub-block containing a string address.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/StringDataInstance.java`, `ArrayStringable.java`, `StringLayoutEnum.java`, and `PascalUnicodeDataType.java` define recognized string families and encoding behavior. `ArrayStringableTest.java` provides the original array-family test examples.

## Transferred Behavior and ReCode Mapping

- [`gzf_archive_reader.cppm`](gzf_archive_reader.cppm) follows the ObjectStream and packed ZIP framing, including Java modified UTF-8, and accepts only a structurally valid Program GZF. A filename suffix alone does not validate a source.
- [`gzf_packed_item_reader.cppm`](gzf_packed_item_reader.cppm) streams raw DEFLATE through fixed 64 KiB compressed/expanded buffers into a temporary `.gbf` file and verifies the ZIP data descriptor, CRC-32, LocalBufferFile block structure, free-buffer chain, and DBHandle parameters. The expanded image remains disk-backed.
- [`gzf_database_reader.cppm`](gzf_database_reader.cppm) reads MasterTable descriptors and primary rows from the fixture's long-key, variable-key, fixed-key, fixed-record, and variable-record B-trees. Its callback traversal keeps bounded node buffers on the active root-to-leaf path and one leaf's records at a time; key-range checks reject repeated sibling subtrees, while the path set detects cycles without retaining one node ID per source row. The vector-returning helper remains available for callers that explicitly need a table in memory.
- [`gzf_chained_buffer_reader.cppm`](gzf_chained_buffer_reader.cppm) implements direct DBBuffer reads and indexed ChainedBuffer traversal. It applies each node's XOR transform, respects indexed data offsets, and overlays sparse modified FileBytes over the original content.
- [`gzf_entity_extractor.cppm`](gzf_entity_extractor.cppm) decodes ProgramDB address-map keys, joins function rows to saved symbols, uses Sleigh to decode stored instruction bytes, reconstructs initialized memory, and applies Ghidra's string-family and saved-byte decoding rules. Source manager rows used for joins, function body ranges, reconstructed FileBytes views, and initialized memory ranges are staged in an extraction-scoped temporary SQLite database. Its page cache is capped at 2 MiB and mmap is disabled. The extractor scans one source row at a time, reads FileBytes slices for memory sub-blocks, emits memory entities immediately, and loads only one initialized range when decoding a string. It retains the compact decoded ADDRESS MAP base table for address conversion but does not keep entity-heavy manager tables or all reconstructed bytes in RAM.
- [`gzf_project_migrator.cppm`](gzf_project_migrator.cppm) implements the provider-neutral [`IProjectMigrator`](../../../../core/contracts/migration.cppm). The runtime path is native C++ and has no Ghidra installation, Java script, subprocess, or tool-specific contract dependency.
- [`core/events/migration_events.cppm`](../../../../core/events/migration_events.cppm) records one snapshot reference and family totals. [`runtime/storage/sqlite_projection_store.cppm`](../../../../runtime/storage/sqlite_projection_store.cppm) verifies and rebuilds migration entity rows when applying or replaying the event, so entity payloads do not inflate `events.log`.
- [`runtime/rpc/backend_service.cppm`](../../../../runtime/rpc/backend_service.cppm) exposes format discovery, migration, bounded entity pages, per-family progress, and final event-log/projection/object-store/project sizes. Functions, instructions, and symbols also feed the normal workspace query models.
- [`tests/gzf_migrator_tests.cppm`](tests/gzf_migrator_tests.cppm) checks the archive readers, corrupt input, DB layouts, progress, all key entity counts, image bytes, saved strings, and named functions. [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../../../../runtime/rpc/tests/integration/backend_service_project_tests.cppm) verifies the actual RPC import, one compact event, durable entity-family rows, workspace functions, progress, and storage reporting.
- [`CMakeLists.txt`](CMakeLists.txt) and [`tests/CMakeLists.txt`](tests/CMakeLists.txt) register the native module and its focused tests, including its SQLite dependency. The parent module build is [`../CMakeLists.txt`](../CMakeLists.txt), and the focused repository wrapper is [`../../../../build.bat`](../../../../build.bat).

## Verified Fixture and Differences

The saved tables contain 408 named functions, 4,828 symbols, 4,837 datatype records, 3,179 defined-data records, 11,178 saved instructions, 19 bookmarks, 940 current comments, 942 comment-history rows, 10 memory blocks, 11 sub-blocks, and one File Bytes row. The extractor emits 800 string-family items after matching Ghidra's built-in String/Unicode datatypes and character arrays; a broad `Data.hasStringValue()` query also counts 297 `AlignmentDataType` rows, which Ghidra's string data-instance rules do not classify as strings. The original user estimate of 356 functions and 837 strings differs from the persisted archive and MCP-backed inventory; the importer preserves the saved rows rather than filtering to the estimate.

The integration test compares the image base and PE header bytes with Ghidra, and verifies the literal at `0x14000c290` (`GTA-like native analysis integration fixture`). It confirms 408 named function records and the committed family counts. The exporter experiment that initially supplied an oracle was removed from the production source tree; no Java or PowerShell exporter participates in the implementation.

## Preserved Invariants, Limits, and Follow-up

- Source table values retain their typed fields, source key, table name, and schema version. Unsupported record encodings fail with a bounded diagnostic instead of being guessed or silently dropped.
- `FROM REFS` and `TO REFS` are retained as raw `reference_storage` entities. Their saved records are bidirectional database indexes, not already-deduplicated logical reference objects, so decoding them into ReCode's canonical reference projection remains pending.
- Ghidra bookmarks are preserved losslessly as `bookmark` migration entities. Their source category/type metadata does not directly match ReCode's process-local colored listing-marker API, so they are not presented as native editable bookmarks yet.
- Data-type manager rows and their component/category/enum records are preserved without fabricating a `DataTypeDescriptor` graph where source dependencies or unsupported data-type encodings have not been translated.
- Computed P-Code/SSA, plugin-private payloads, GUI/session state, and unsaved analysis state are absent from a saved GZF database and are outside this migration boundary.
- Only the fixture's packed single-Program GZF variants are validated. Other DB key encodings and LocalBufferFile versions need focused compatibility fixtures before they can be accepted.
- Temporary SQLite staging shifts memory pressure to temporary disk usage, which grows with staged source rows and saved bytes and must have sufficient free space. Peak RAM is bounded by the current B-tree/source record and current output entity plus the compact decoded address-base map, not by the number of entities; a single very large File Bytes or memory sub-block can still require a correspondingly large transient JSON/hex value, and snapshot records above the runtime's 16 MiB record limit are rejected.
- Follow-up work is to normalize saved data-type graphs, map bookmarks and logical references to native ReCode contracts, and broaden version coverage while preserving the compact snapshot event.
