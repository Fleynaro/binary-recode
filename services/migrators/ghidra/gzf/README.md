# Ghidra GZF Migrator

This C++23 module imports saved Ghidra Program archives without starting Java or requiring an installed Ghidra runtime. It validates the packed-item envelope, expands Ghidra's compressed LocalBufferFile, reads its DBHandle tables and B-trees, reconstructs ProgramDB addresses and chained memory bytes, and streams normalized entities through the provider-neutral [migration contract](../../../../core/contracts/migration.cppm). Runtime commits one compact migration event that references an immutable snapshot; SQLite rebuilds the migration entity projection from that snapshot.

## Module map

- [`gzf_archive_reader.cppm`](gzf_archive_reader.cppm) validates the ObjectStream, modified UTF-8 metadata, Program content type, ZIP entry, and declared bounds.
- [`gzf_packed_item_reader.cppm`](gzf_packed_item_reader.cppm) expands raw DEFLATE and verifies the ZIP descriptor, CRC, LocalBufferFile layout, and DBHandle parameters.
- [`gzf_database_reader.cppm`](gzf_database_reader.cppm) reads the MasterTable, typed schemas, and primary rows from long-key, variable-key, and fixed-key B-trees.
- [`gzf_chained_buffer_reader.cppm`](gzf_chained_buffer_reader.cppm) reads direct DBBuffers and indexed ChainedBuffers, including Ghidra's sparse overlays and XOR transform.
- [`gzf_entity_extractor.cppm`](gzf_entity_extractor.cppm) decodes ProgramDB addresses, joins function rows with symbols, decodes instructions and saved strings, and reconstructs memory byte ranges while preserving all supported source rows.
- [`gzf_project_migrator.cppm`](gzf_project_migrator.cppm) implements the generic migrator contract and owns temporary expanded database cleanup.
- [`tests/`](tests/README.md) describes the focused unit suite and imported-archive integration assertions.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) documents the original Ghidra sources, transferred layouts, compatibility boundaries, and known limitations.
- [`CMakeLists.txt`](CMakeLists.txt) registers module sources, dependencies, and the focused test target; parent wiring lives in [`../CMakeLists.txt`](../CMakeLists.txt) and [`../../CMakeLists.txt`](../../CMakeLists.txt).

## Checked-in archive inventory

The [`integration fixture`](../../../../tests/data/test_analyzers_integration.exe.gzf) currently yields 408 named functions, 4,828 symbols, 4,837 datatype rows, 3,179 defined-data rows, 800 string-family items, 11,178 instructions, 19 bookmarks, 940 current comments, 942 comment-history rows, 10 memory blocks, 11 memory sub-blocks, one File Bytes record, and initialized memory-byte entities. Ghidra's `StringDataInstance`/`ArrayStringable` rules identify 800 string-family items; this excludes 297 `AlignmentDataType` false positives from a broad `hasStringValue()` query. Counts are saved database rows and can differ from older public-API snapshots.

Tests verify the source archive's named functions and representative saved values against the open Ghidra project: image base `0x140000000`, the PE header bytes, and the string at `0x14000c290`. They also assert saved instruction bytes, family totals, migration event compactness, durable entity rows, and reported storage sizes.

## Dependencies and focused validation

The module uses repository C++23 modules, core contracts, nlohmann_json, Zlib, and the shared Sleigh runtime decoder through the existing vcpkg/CMake setup. Run its focused tests from the repository root with:

```powershell
cmd /c build.bat migration --test
```

The runtime RPC import test is registered with the RPC test target and can be selected with:

```powershell
cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive
```

The separate frontend checkout contains the migration picker and progress dialog. No Java exporter or Ghidra subprocess is part of the production path.
