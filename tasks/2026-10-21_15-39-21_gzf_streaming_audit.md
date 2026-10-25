# GZF Streaming Memory Audit

## Task Statement

Audit the GZF reader's memory behavior and ensure it streams archive data and database contents with bounded buffers instead of retaining entire large inputs in RAM where streaming is feasible. Trace archive decompression, file extraction, database reading, entity payload retention, and implement bounded-memory streaming where practical. Validate behavior and existing migration correctness on the GZF fixture. Report unavoidable in-memory structures and limitations.

## Execution Timeline

- 2026-10-21 15:39:21 UTC: Started the follow-up by inspecting archive validation, DEFLATE expansion, database traversal, entity extraction, and migration persistence.
- 2026-10-21 15:41-15:43 UTC: Confirmed archive inspection is header-bounded and DEFLATE already uses fixed 64 KiB buffers writing to a temporary `.gbf`; found the extractor retained every primary table in `rows_by_table`.
- 2026-10-21 15:43-15:46 UTC: Added callback B-tree traversal, switched independent large tables to streaming, added a real-fixture streaming assertion, and updated module documentation.
- 2026-10-21 15:46-15:54 UTC: Ran focused migration tests and the RPC import test. The shared backend executable was locked by the open VS Code session, so the RPC build was isolated. Fixed its test resource path and reran the integration test successfully.
- 2026-10-21 15:54-16:01 UTC: Removed an unsafe eager reserve from the vector convenience API, reran GZF tests and RPC integration, reviewed the diff, and completed this report.

## Implementation Details

- [`services/migrators/ghidra/gzf/gzf_packed_item_reader.cppm`](../services/migrators/ghidra/gzf/gzf_packed_item_reader.cppm) already decompresses with two fixed 64 KiB buffers into a temporary on-disk `.gbf`; it does not load the compressed archive or expanded database image into RAM.
- [`services/migrators/ghidra/gzf/gzf_database_reader.cppm`](../services/migrators/ghidra/gzf/gzf_database_reader.cppm) now exposes `for_each_table_record`. It traverses B-tree nodes in key order, validates separator ranges and declared row count, decodes and delivers each leaf record synchronously, then releases it. It keeps a node-ID set for cycle/alias detection. Existing `read_table_records` remains a collecting convenience API and no longer reserves memory directly from the untrusted declared row count.
- [`services/migrators/ghidra/gzf/gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) retains only tables currently needed for address, type, function, symbol, and memory joins. Independent tables such as Instructions and Data stream through the callback. Data is traversed once to count string records for progress and once to emit rows.
- [`services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm`](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm) asserts that the callback visits all 11,178 saved instruction rows and that each decoded record stays below the 1 MiB test ceiling. The GZF README, test README, and [`GHIDRA_PORT.md`](../services/migrators/ghidra/gzf/GHIDRA_PORT.md) describe the streaming boundary and remaining memory costs.
- This is bounded with respect to independent table rows, not the whole migration. Cross-table join indexes remain resident, and current FileBytes reconstruction plus initialized memory ranges are retained for memory mapping, string recovery, and entity construction. Peak memory therefore still scales with those required indexes and byte regions; converting the byte payload contract to chunked persistence remains follow-up work for extremely large individual regions.

## Problems and Resolutions

- **Whole-table accumulation:** Before this change, the extractor eagerly read every primary table into vectors before emitting any entities. This duplicated large independent tables in RAM. The callback traversal and dependency-table allowlist now avoid that accumulation for independent tables.
- **Shared RPC build output was locked:** The first RPC build attempt could not replace backend/DLL files used by the already-open VS Code backend. I left that process untouched and built in `build-streaming-audit` with a temporary publication root.
- **Isolated test resource path:** The isolated CMake configuration compiled the SLEIGH resource directory from the temporary root, so its first integration run could not find `x86-64.sla`. The source override is compiled into the target and cannot be corrected by changing the process environment alone. I copied the two repository `.sla` fixtures into that isolated resource path and reran; the RPC import test passed.
- **Non-fatal build diagnostics:** The fresh CMake/Ninja build printed module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`, plus existing MSVC DLL-interface warnings in analyzer code. Ninja completed the targets, and the focused tests passed. No GZF compile error was observed.

## Validation

- `cmd /c build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsAndValidatesNativeBufferFile` — passed; the selected GZF test passed in 0.05 seconds and validated callback traversal over the 11,178-row Instructions table.
- `cmd /c build.bat migration --test` — passed twice after implementation changes: command wall times were 20.9 and 29.9 seconds, with GZF CTest target durations of 3.86 and 5.09 seconds.
- `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` — final isolated build/test passed; the GZF RPC import case passed in 9.75 seconds, and all three CTest registrations selected by the RPC wrapper passed in 9.79 seconds (the RPC binary ran the requested GoogleTest case). The final incremental build took 47.1 seconds.
- `git diff --check` — passed; only the repository's existing LF/CRLF conversion warnings were printed.
- The complete backend suite was not rerun; it had passed in the preceding task, and this follow-up used the focused GZF and GZF RPC import coverage.

## Performance and Process Reflection

- Total wall-clock duration: 21 minutes 54 seconds (start timestamp 15:39:21 UTC; final report update 16:01:15 UTC).
- Estimated active investigation and implementation: about 8 minutes, including source tracing, the callback traversal, extractor changes, test assertions, and documentation.
- Build/test time: about 5 minutes 30 seconds. The isolated first RPC build took about 3 minutes 8 seconds and was the dominant wait; the incremental RPC retry took about 47 seconds. The GZF builds took about 30, 21, and 30 seconds respectively, including CMake/Ninja work.
- Validation command counts: the focused GZF filter ran once; the full GZF target ran twice because a final safety edit removed an eager reserve; the RPC build wrapper ran four times (two blocked by shared output locks, one isolated build whose test environment lacked SLEIGH resources, and one successful isolated retry); direct CTest was attempted three times to establish the correct isolated resource path, with the final direct run passing. `git diff --check` was run during review and final validation.
- Setup/retry cost was about 2 minutes beyond normal build work. An early attempt to switch the shared build output was rejected by the active VS Code process; using isolated build and publication paths avoided disrupting it. The temporary isolated build directory was used only for validation; its untracked CMake metadata was cleaned from the worktree.
- A faster repeat would configure the alternate test build with the real source resource path while routing only build/publication output to a separate directory. That avoids the missing-SLA retry. The full initial dependency graph still needs a fresh compile when no isolated RPC test build exists.

## Final Outcome

The GZF compressed input and expanded LocalBufferFile are disk-backed, DEFLATE uses 64 KiB buffers, and independent database tables stream one B-tree leaf at a time into the migration sink. The real archive reader tests and GZF RPC import integration test pass. Node-ID cycle detection, cross-table relation indexes, and current FileBytes/initialized-memory data still use RAM proportional to their size; those are explicitly documented limitations rather than a claim of constant-memory migration.



