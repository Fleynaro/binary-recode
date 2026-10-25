# Bounded-Memory GZF Extraction

## Task Statement

Verify that the GZF reader and extraction pipeline stream large source projects without loading the archive, expanded database, or all entity rows into RAM. Fix any count-dependent accumulation found while preserving the imported entities and their current semantics. Use bounded streaming or disk-backed staging for joins and saved byte ranges where practical, and run focused validation against the checked-in GZF integration fixture.

## Execution Timeline

- 2026-10-21 16:09:31 UTC: Started the follow-up after the user reiterated the RAM concern; broadened the audit from B-tree traversal to all extractor working sets.
- Confirmed that raw DEFLATE expands through fixed 64 KiB buffers into a temporary LocalBufferFile and that callback B-tree traversal retains only one active root-to-leaf path and one leaf's decoded rows.
- Found that the extractor still collected dependency tables, FileBytes content, and initialized memory ranges in process-wide vectors/maps. Replaced these entity-count-proportional collections with an extraction-scoped temporary SQLite index and byte cache.
- Re-ran the focused integration suite after staging changes. The byte-cache implementation initially increased fixture test time to 19.68 seconds; reused prepared statements for row scans, joins, and writes, reducing it to about 5.7 seconds.
- Released the temporary Program/Metadata/ADDRESS MAP row vectors immediately after building the Program payload and address decoder, then completed the final focused build and diff check.
- 2026-10-21 16:36:50 UTC: Completed implementation review, final diff check, and report update.

## Implementation Details

[`gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) now stages source rows and function body ranges in a private temporary SQLite database. The connection uses `cache_size=-2048` (2 MiB), `mmap_size=0`, and file-backed temporary storage. Reusable prepared statements keep per-row SQLite overhead bounded without preparing a new query for every entity. The source row, function/symbol join, namespace lookup, datatype lookup, and function-body range paths all consume one row or one function's ranges at a time.

Reconstructed FileBytes original/current blobs and initialized memory ranges are also cached in that database. FileBytes-backed memory blocks read only their requested slice; memory entities are emitted as soon as each initialized sub-block is decoded. The string decoder performs an indexed predecessor lookup and loads only the single non-overlapping initialized range containing the current string. The no-overlap property is grounded in Ghidra's `MemoryMapDB.checkRange` implementation. Type-resolution caches and namespace/typedef traversal are capped at 256 entries/depth.

`CMakeLists.txt` now links the vcpkg SQLite target. [`README.md`](../services/migrators/ghidra/gzf/README.md) and [`GHIDRA_PORT.md`](../services/migrators/ghidra/gzf/GHIDRA_PORT.md) describe the new RAM/disk boundary and its remaining largest-record limit.

## Problems and Resolutions

- The original extractor's whole-table/vector design was the main RAM risk even though archive decompression and B-tree traversal were already callback-based. Disk-backed source/index tables remove growth with function, symbol, datatype, instruction, FileBytes, and initialized-memory entity counts.
- A first broad statement-cache patch overlapped the existing class tail and briefly left duplicate source-index methods in the working file. A symbol search caught it before compilation; the duplicate tail was removed and the class was rechecked. No build was run against that transient state.
- The complete FileBytes entity format still encodes both original and modified bytes into one JSON record, and each memory entity contains one sub-block's hex bytes. RAM therefore depends on the largest current source record/entity, not solely on the fixed SQLite cache. Runtime snapshot rows over 16 MiB are rejected. Chunking these entity formats would require a separate migration schema change.
- Temporary SQLite files shift storage pressure to the system temporary directory; a full temporary volume is reported as a migration I/O failure. The compact decoded ADDRESS MAP base table remains resident because address conversion needs random access to those bases.

## Validation

- `cmd /c build.bat migration --test` was run four times; every run exited successfully and CTest reported `1/1` GZF test target passed.
  - Initial source-row staging run: 39.4 seconds wall time; CTest 6.30 seconds, test case 5.94 seconds.
  - Byte-cache run before statement reuse: 30.2 seconds wall time; CTest 19.68 seconds. Passed, but exposed avoidable per-row prepare/finalize overhead.
  - After statement reuse: 30.8 seconds wall time; CTest 5.84 seconds. Passed.
  - Final implementation, including early release of structural row vectors: 22.45 seconds wall time; CTest 5.73 seconds. Passed.
- The focused fixture test checks family counts, 408 named functions, decoded instructions, 800 string-family entities including the known literal at `0x14000c290`, the PE image header bytes from both FileBytes and initialized memory, and exact progress completion. Its pass verifies the disk staging preserved the currently supported output.
- `git diff --check -- services/migrators/ghidra/gzf/gzf_entity_extractor.cppm services/migrators/ghidra/gzf/CMakeLists.txt services/migrators/ghidra/gzf/README.md services/migrators/ghidra/gzf/GHIDRA_PORT.md` exited 0. Git printed only its standard LF-to-CRLF conversion notices for the CMake/Markdown files.
- No RSS/memory profiler was run. RAM bounds are established by the code path and SQLite settings; the largest-current-record/entity caveat above remains.
- The full backend suite was not rerun for this focused reader/extractor follow-up; only the directly relevant GZF target was run.

## Performance and Process Reflection

Elapsed wall time was 27 minutes 19 seconds (16:09:31–16:36:50 UTC). Activity was not separately timed; rounded estimates from the turn timeline are about 5 minutes of source/workflow investigation, 18 minutes of implementation and review, 2 minutes 3 seconds inside the four build/test commands, and about 2 minutes 16 seconds final diff/report work. The recorded build wall times include CMake/Ninja work and test execution; explicit tool wait time after early yields was minimal.

The 19.68-second test run was the only notable validation slowdown. Reusing prepared SQLite statements brought the next run back to 5.84 seconds, and the final run completed in 5.73 seconds. The repeated focused builds were intentional: they validated each structural stage and measured the statement reuse improvement. No parallel agents, worktree conflicts, failed build commands, or dependency installation delays occurred. A faster similar workflow would design the disk-backed index together with statement reuse before the first integration run and record RSS in a dedicated benchmark if an empirical peak-memory number is required.

## Final Outcome

The GZF archive reader remains streamed from compressed input through 64 KiB DEFLATE buffers to disk. B-tree traversal is bounded by tree height and one leaf. The extractor no longer retains every join row, FileBytes payload, or initialized memory range in RAM; temporary SQLite staging has a 2 MiB page cache and mmap disabled, and reusable prepared statements keep the checked-in fixture test near its original runtime.

All focused GZF tests pass, and the test fixture confirms names, strings, instructions, image bytes, family totals, and progress remain intact. Remaining RAM scales with the largest current source/output record and the compact address-base map; temporary disk usage scales with staged records and saved bytes. No source entities were intentionally omitted by this follow-up.
