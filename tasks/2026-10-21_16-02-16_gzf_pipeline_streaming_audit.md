# GZF End-to-End Streaming Audit

## Task Statement

Verify that importing a GZF archive does not load the complete archive or every migrated entity into RAM. The GZF reader should stream table records so projects with very large entity counts do not require memory proportional to the total number of table rows. Inspect the downstream snapshot, event-log, and projection path for whole-import buffering, and fix reader-level accumulation discovered during the audit.

## Execution Timeline

- 2026-10-21 16:02:16 UTC: Started tracing the GZF import from archive decompression through the entity sink, immutable snapshot, event log, and SQLite projection.
- 16:03 UTC: Confirmed archive decompression writes the expanded database to a temporary file and independent large tables are consumed through the callback reader. Found that streaming traversal still retained every visited B-tree node ID for the duration of a table walk.
- 16:04 UTC: Changed table traversal to retain node IDs only on the active recursion path; ordered key-range validation rejects aliases between completed sibling subtrees.
- 16:05 UTC: Updated module and port documentation to state the actual streaming bounds and remaining extractor working sets.
- 16:05–16:06 UTC: Ran the focused GZF build/test target and checked the diff.

## Implementation Details

- Updated [`gzf_database_reader.cppm`](../services/migrators/ghidra/gzf/gzf_database_reader.cppm). `for_each_table_record` now keeps a bounded set of active B-tree node IDs, proportional to tree height, instead of a set that grew with every node in the table. It still decodes one leaf at a time and sends each row to the synchronous callback. Parent key-range checks reject repeated sibling subtrees; the active path detects cycles.
- Confirmed [`gzf_packed_item_reader.cppm`](../services/migrators/ghidra/gzf/gzf_packed_item_reader.cppm) inflates the archive through fixed 64 KiB input/output buffers into a temporary `.gbf`; it does not hold the compressed archive or expanded database image in memory.
- Confirmed [`gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) streams independent large tables such as Instructions and Data, while the runtime callback writes each normalized entity as one NDJSON line. [`project_session.cppm`](../runtime/project/project_session.cppm) copies that file into immutable object storage as a stream. The migration event contains only the object reference and compact counts. [`sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm) replays the object in 1 MiB ranges, parses one record at a time, and inserts each entity separately.
- Updated [`README.md`](../services/migrators/ghidra/gzf/README.md) and [`GHIDRA_PORT.md`](../services/migrators/ghidra/gzf/GHIDRA_PORT.md) with the memory behavior and remaining limits.

## Problems and Resolutions

- The streaming table reader previously retained an ID for every visited B-tree node, which made its validation metadata O(number of table nodes). Replaced that with active-path cycle detection and existing ordered-range checks. The focused GZF test suite passes.
- The whole extraction path is not yet constant-memory: the extractor materializes tables used for joins and address/type indexes, reconstructed FileBytes content, and initialized memory entity/range data. The convenience API `read_table_records` also deliberately returns a vector. These are not all migrated entities, and independent large tables do stream, but peak migration RAM can still grow with those specific source datasets. The limits are documented for follow-up; this audit did not redesign the joins or byte-range representation.
- A documentation patch initially failed because its hunk included a stale comment context. Reapplied it with a narrower hunk; no source change was lost.

## Validation

- `cmd /c build.bat migration --test` — run once; successful `RelWithDebInfo` build and CTest result `1/1` passed (`ghidra_gzf_migrator_tests`, 3.85 s; total command elapsed about 30.2 s).
- `git diff --check` — passed with no whitespace errors. Git emitted its normal LF-to-CRLF working-copy notices for modified files.
- No full backend suite was rerun: this follow-up changed only B-tree traversal and its documentation; the focused GZF target covers the modified module and its archive fixture, while RPC/storage code was inspected but not changed.

## Performance and Process Reflection

- Total wall-clock duration: approximately 6 minutes 5 seconds (16:02:16–16:08:21 UTC).
- Estimated active time: about 3 minutes 40 seconds investigating reader/extractor/storage memory behavior; about 45 seconds editing and reviewing code/docs; about 30 seconds building and testing; the remainder was command/tool overhead. The estimates are based on the task start/end timestamps and tool elapsed time.
- The focused build/test command ran once. The registered GZF test itself took 3.85 seconds; compile/link and setup account for the remainder of the roughly 30.2-second command. `git diff --check` ran twice and passed both times (about 1.2 seconds combined).
- One small patch application failed on mismatched context and was immediately narrowed. No test retries, dependency setup, parallel worktree conflicts, or agent coordination were involved.
- A similar audit would be faster with an existing memory-boundary map for migrator stages and a synthetic high-cardinality GZF fixture. The current integration fixture verifies 11,178 callback-delivered instruction rows, but it does not measure peak RSS or stress enormous join tables.

## Final Outcome

The GZF archive and expanded database are disk-backed, and the production row callback path no longer retains one B-tree node ID per row. Independent large table records and downstream normalized snapshot/projection processing are streamed. The complete migration is not yet independent of source size because relationship tables and memory/FileBytes data remain resident; disk-backed join indexes and streamed byte-range entities remain follow-up work.

