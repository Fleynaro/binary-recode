# Ghidra GZF Migration Record

## Status

- **GZF reader: complete for the checked-in fixture.** The native C++ reader validates the packed Program envelope, expands raw DEFLATE to a temporary disk-backed `.gbf`, reads Ghidra DBHandle tables and B-trees, and extracts functions, symbols, datatypes, instructions, memory, strings, bookmarks, comments, and reference records.
- **Project persistence: canonical for mapped families.** Current migration code emits ordinary `FunctionStateChanged`, `SymbolStateChanged`, `TypeStateChanged`, and `TypeFileStateChanged` events. Instructions use the regular `ListingChunkPublisher`, immutable listing objects, `ListingChunkPublished` events, and SQLite listing manifests. The imported PE is passed through the ordinary primary-input loader and input manifest.
- **No migration-only durable entity projection or intermediate entity snapshot.** New imports do not emit `ProjectMigrationImported`, do not create `migration_entities` or `migration_imports`, and do not stage a project-sized normalized NDJSON file. A bounded producer-consumer stream sends provider-neutral entities directly to the canonical project importer. SQLite schema initialization drops legacy migration tables when opening an older project. The old event schema remains readable for history compatibility only.
- **Partial source-family mapping.** Functions, instructions, symbols, datatypes, type-file bindings, strings, and references are promoted to canonical records. The extractor also reports bookmarks, comments, memory rows, and auxiliary database records; families without a current canonical event/domain mapping are counted as unsupported and are not persisted by `ProjectSession::import_migration_stream`. The standard PE loader materializes the primary executable and ordinary memory/input state, but it does not replace every saved Ghidra memory fact.
- **Pending archive variants.** Other LocalBufferFile/database versions, uncommon key encodings, Ghidra project folders, ZIP64 archives, and formats other than a packed Program GZF require additional fixtures and compatibility work.

## Original Ghidra Sources Studied

The paths below are relative to `GHIDRA_SOURCE_DIR`.

### Packed archive and DB storage

- `Ghidra/Framework/FileSystem/src/main/java/ghidra/framework/store/local/ItemSerializer.java` and `ItemDeserializer.java` define ObjectStream framing, packed-item metadata, streaming ZIP contents, and descriptor checks.
- `Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/GzfLoader.java` recognizes packed Program archives and delegates the contained Program to Ghidra's normal loader.
- `Ghidra/Framework/FileSystem/src/main/java/ghidra/framework/store/db/PackedDatabase.java` connects the packed item to the database implementation.
- `Ghidra/Framework/DB/src/main/java/db/buffers/LocalBufferFile.java`, `db/DBParms.java`, `db/DBBuffer.java`, and `db/ChainedBuffer.java` define the database header, master root, direct/indexed chained buffers, sparse overlay sentinel, and byte transform.
- `Ghidra/Framework/DB/src/main/java/db/VarRecNode.java`, `VarKeyRecordNode.java`, `FixedKeyVarRecNode.java`, `MasterTable.java`, `TableRecord.java`, `NodeMgr.java`, `Schema.java`, `Field.java`, and `DBRecord.java` define indirect records, table catalogs, schemas, typed fields, and row storage.

### ProgramDB managers

- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/ProgramDB.java` stores Program properties and constructs versioned state.
- `.../map/AddressMapDB.java` and `.../map/AddressMapDBAdapterV1.java` define encoded address keys and address-space bases.
- `.../function/FunctionAdapterV3.java`, `.../function/FunctionManagerDB.java`, and `.../function/FunctionDB.java` define function records, bodies, and symbol identity.
- `.../symbol/SymbolDatabaseAdapterV5.java` and `ghidra/program/model/symbol/SymbolType.java` define saved names, namespaces, source priority, primary symbols, and persisted symbol kinds.
- `.../code/InstDBAdapterV1.java`, `DataDBAdapterV0.java`, `CommentsDBAdapterV1.java`, and `CommentHistoryAdapter.java` define listing, defined-data, and comment records.
- `.../bookmark/BookmarkDBAdapterV3.java` defines persisted bookmark addresses, types, and categories.
- `.../data/CategoryDBAdapterV0.java`, `CategoryDB.java`, `DataTypeManagerDB.java`, the datatype adapters, and `ghidra/program/model/data/DataType.java` define datatype identities, category paths, layouts, and signatures.
- `.../mem/MemoryMapDBAdapterV3.java`, `FileBytesAdapterV0.java`, `FileBytes.java`, `FileBytesSubMemoryBlock.java`, `BufferSubMemoryBlock.java`, and `MemoryMapDB.java` define mapped ranges and saved initialized bytes.
- `ghidra/program/model/data/StringDataInstance.java`, `ArrayStringable.java`, `StringLayoutEnum.java`, and `PascalUnicodeDataType.java` define string families and encodings.
- `Ghidra/Features/Base/ghidra_scripts/CreateDefaultGDTArchivesScript.java` and `ghidra/app/util/cparser/CParserUtils.java` show how default headers such as `winnt.h` enter a type archive. The saved ProgramDB category tree is not always sufficient to recover a distinct source header; grouping therefore preserves only identities present in the source.

## Transferred Behavior and ReCode Mapping

- [`gzf_archive_reader.cppm`](gzf_archive_reader.cppm) validates ObjectStream and packed ZIP framing, including Java modified UTF-8. A `.gzf` suffix by itself is not accepted as proof of format.
- [`gzf_packed_item_reader.cppm`](gzf_packed_item_reader.cppm) streams raw DEFLATE through fixed 64 KiB buffers into a temporary `.gbf` and validates the ZIP descriptor, CRC-32, LocalBufferFile blocks, free-buffer chain, and DBHandle parameters.
- [`gzf_database_reader.cppm`](gzf_database_reader.cppm) traverses supported Ghidra B-tree families and materializes bounded rows, including indirect DBRecord buffers. It detects malformed links and cycles instead of collecting whole tables in memory.
- [`gzf_chained_buffer_reader.cppm`](gzf_chained_buffer_reader.cppm) reconstructs logical DBBuffer chains, indexed FileBytes, and sparse overlays while preserving disk-backed traversal.
- [`gzf_type_file_grouping.cppm`](gzf_type_file_grouping.cppm) groups types by saved source-header/category information, preserving paths such as `types/ghidra/winnt/winnt.h`; large unnamed category trees are deterministically sharded rather than creating one file per type.
- [`gzf_entity_extractor.cppm`](gzf_entity_extractor.cppm) decodes addresses, joins function records with their symbols and parameter rows, builds datatype descriptors, reconstructs saved instruction flow and memory bytes, and emits normalized source entities in stable order. Large tables use bounded worker pools and bounded temporary-SQLite staging; datatype tables with at least 512 rows use up to eight independent readers to build each row model. Opaque database-record/reference-storage tables with at least 2,048 rows decode row fields on up to eight workers; the owner wraps those rows, emits entities, and advances progress in source order. Aggregate OTel records report phase and family progress without logging payloads.
- [`gzf_project_migrator.cppm`](gzf_project_migrator.cppm) implements the provider-neutral [`IProjectMigrator`](../../../../core/contracts/migration.cppm); the production reader does not launch Java or depend on an installed Ghidra runtime.
- [`runtime/project/project_session.cppm`](../../../../runtime/project/project_session.cppm) consumes the bounded provider stream directly. It batches canonical entity event drafts to the normal event log/projection path and publishes ordered instructions through [`runtime/storage/listing/instruction_chunk_publisher.cppm`](../../../../runtime/storage/listing/instruction_chunk_publisher.cppm). Listing chunk bytes live in ordinary immutable objects; SQLite stores their active scope/publication rows, not a duplicate instruction JSON table.
- [`runtime/rpc/backend_service.cppm`](../../../../runtime/rpc/backend_service.cppm) orchestrates format validation, transient extraction, project creation, canonical conversion, progress notifications, and storage reporting. The executable extracted from Ghidra File Bytes is materialized as the project's primary input and loaded by the ordinary PE loader.

## Storage, Memory, and Performance Boundaries

- GZF archive expansion remains disk-backed and uses 64 KiB I/O buffers. The source index is a temporary SQLite database, uses a fixed page-cache limit, disables mmap, spills temporary sorts to disk, and is removed when extraction ends.
- Data, function, instruction, large datatype, and high-cardinality opaque-row decoding use bounded worker pools. Datatype batches cap source input at 512 rows or 2 MiB, with one oversized row handled alone; up to eight worker readers each have an 8 MiB SQLite cache ceiling (64 MiB combined configured maximum). Results return to the owner in source order. The runtime queue is capped at 64 MiB or 8,192 entities, and project normalization batches cap at 8,192 entities or 16 MiB of JSON payload. The primary FileBytes record is the documented oversized-item exception: its original executable bytes are still represented as hexadecimal JSON, so peak memory can temporarily scale with executable size. The modified FileBytes view stays in the temporary source SQLite index and is read as bounded memory sub-blocks; it is not duplicated in the primary-input entity.
- The runtime no longer writes or rereads a normalized NDJSON staging file. Entity payload JSON is parsed once for canonical promotion, while the authoritative event log keeps its existing JSON envelope. Instructions are grouped into ordinary listing chunks rather than one event per instruction. Function/type/symbol facts do create ordinary entity events, so `events.log` grows with those records.
- The object store retains standard primary-input and listing-chunk objects. It does not retain the normalized migration snapshot. The project directory and user-visible query model have no `migration_entities` table/API dependency.
- Recent GTA5 extraction-only diagnostics measured a 169,884-function prefix and a 6,382,139-instruction decode stage. Those diagnostics stop before canonical event writing, full SQLite projection, and application startup; they are not evidence of complete migration latency or correctness.

## Differences, Limits, and Follow-up

- The port reads supported GZF database layouts directly and currently rejects unsupported archive/database variants; it does not reproduce all Ghidra storage backends.
- The extractor can decode bookmarks, strings, references, comments, and other source records, but persistence must first map each family to an existing canonical ReCode event/domain/query model. It must not restore a parallel migration-only table as a shortcut.
- Source-header grouping is best-effort when ProgramDB category metadata does not retain original header provenance. `winnt.h` grouping has fixture coverage, but this is not equivalent to recovering Ghidra's original DataTypeArchive object graph.
- Type identity, primitive/void mapping, parameter types, body ranges, and saved flow targets are fixture-tested. Decompiler output can still differ from Ghidra where the archive omits a concrete signature or the native loader/decompiler has different semantics.
- Focused reader and migration coverage is in [`tests/gzf_migrator_tests.cppm`](tests/gzf_migrator_tests.cppm) and [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../../../../runtime/rpc/tests/integration/backend_service_project_tests.cppm). Module wiring is in [`CMakeLists.txt`](CMakeLists.txt) and [`tests/CMakeLists.txt`](tests/CMakeLists.txt); build entry points are [`../../../../build.bat`](../../../../build.bat) and [`README.md`](README.md).
