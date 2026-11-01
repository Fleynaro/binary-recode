# Unicode Listing Page-Boundary Gap

## Task Statement

Determine whether the standalone `00` / `??` row at `0x14000CA9F`, shown between the UTF-16 `Jul` and `Aug` entries in the user's screenshot, is expected or a Listing coverage bug. Inspect the imported object range and byte semantics, explain the result, and fix the Listing if the row is incorrectly exposed.

The user attached a screenshot showing UTF-16LE month strings in `.rdata`: `Jul` begins at `0x14000CA98` and displays eight bytes (`4A 00 75 00 6C 00 00 00`), `Aug` begins at `0x14000CAA0`, and a separate-looking row at `0x14000CA9F` displays `00` / `??`.

## Execution Timeline

- 2026-11-01 11:29:33 UTC: Started this follow-up investigation and created the report before inspecting object ranges.
- Before 11:50 UTC (approx.): Extended the GZF migration integration case to query `Jul` and `0x14000CA9F` separately. It confirmed the `Jul` object has `byteLength=8` and bytes `4A 00 75 00 6C 00 00 00`, but the separately requested `CA9F` row had `kind=padding`, `bytes=00`, and no `coveredByDataType` field. This reproduced a Listing page-boundary bug.
- 2026-11-01 11:50–11:52 UTC (approx.): Added a project-query boundary lookup and selected-object SQLite index, then wired the preceding root into the page's bounded coverage ranges.
- 2026-11-01 11:52 UTC (approx.): First build attempt stopped at `sqlite_entity_query.cppm` with MSVC C2668 because a `uint64_t` telemetry attribute matched multiple overloads. Changed that attribute to a decimal string.
- 2026-11-01 11:53–12:02 UTC (approx.): Rebuilt the affected C++ module graph. The first build session disappeared before returning its final status; reran the focused command, which reported no pending build work and executed the GZF regression successfully.
- 2026-11-01 12:02 UTC: Confirmed the SQLite query plan uses both intended indexes and measured index/query costs with a synthetic 200,000-object in-memory dataset.
- 2026-11-01 12:04 UTC: Re-ran `git diff --check` and completed this report.

## Implementation Details

The gap was not normal: the UTF-16 terminator's second byte at `CA9F` is part of the `Jul` object's inclusive eight-byte range (`CA98–CA9F`). The Listing RPC already fetched selected objects whose starts fall inside the page, but a request beginning at `CA9F` omitted the root at `CA98`; the frontend therefore rendered the covered byte as `??`.

Added `data_object_covering_before` to [`core/contracts/project_query.cppm`](../core/contracts/project_query.cppm), implemented it in [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm), and added a revision-pinned SQLite lookup in [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm). [`runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm) now creates a partial index on selected data-object starts. The Listing decorator in [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) checks at most one predecessor for the first mapped page address and includes its range when marking covered rows. The existing exact-address lookup remains capped at 512 addresses. [`runtime/rpc/API.md`](../runtime/rpc/API.md) documents the boundary seek and its cost.

The regression assertions in [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) verify the full eight-byte `Jul` object and that a separate request for `CA9F` reports `coveredByDataType=true`. Earlier task reports document the related fixes for removing synthetic `s_` labels, rendering complete strings, and stopping UTF-16 byte previews before the following addresses: [`2026-11-01_10-34-17_listing-string-display-fixes.md`](2026-11-01_10-34-17_listing-string-display-fixes.md) and [`2026-11-01_10-56-25_unicode-string-listing.md`](2026-11-01_10-56-25_unicode-string-listing.md).

## Problems and Resolutions

- The first boundary regression run failed as expected: `listing/range` at `CA9F` returned an uncovered padding row, despite the `Jul` root ending at `CA9F`. The bounded predecessor lookup now supplies that root's range to the page decorator.
- The first post-change compile failed at `Span::attribute` because `uint64_t` had ambiguous signed/double overloads. Recording the offset as a decimal string resolved the compile error.
- The first post-fix build session did not return a final status and later reported an unknown process ID. A fresh invocation found the build up to date and reran the focused integration test; it passed.

## Validation

- Initial reproduction: `build.bat rpc_debugger --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` rebuilt 649 Ninja steps in approximately 8–9 minutes. Its CTest run took about 30.52 seconds and failed only on the new expectation that `CA9F` be covered. The preceding `Jul` length and byte assertions passed.
- First post-change build: `build.bat rpc_debugger --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive:RuntimeInfrastructureTest.SqliteProjectionProvidesAddressOrderedEntityIndexes` stopped after about 65 seconds at Ninja step 86/280 with C2668. No tests ran in that attempt.
- Post-fix build/test: `build.bat rpc_debugger --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` completed with no pending Ninja work and passed. CTest ran `recode_runtime_rpc_tests`; its filtered GZF test passed in 22.136 seconds (23.995 seconds for the GoogleTest suite, 24.16 seconds for CTest). The test also retains assertions for readable `Friday`/`LocalAlloc` values, their full byte strings, and the following addresses.
- SQLite plan check: a Python `sqlite3` in-memory check of the exact boundary query reported `SEARCH d USING COVERING INDEX data_objects_selected_by_start` and `SEARCH current USING COVERING INDEX current_entity_events_identity`; its result was the `Jul` root ending at padded address `51871` (`0xCA9F`).
- Synthetic scale check: inserted 200,000 selected objects into an in-memory SQLite database. Building the partial selected-start index took 121.59 ms and added 13,096 KiB at a 4 KiB page size. Across 1,000 point lookups, average query time was 0.0041 ms and maximum was 0.0539 ms. This measured the boundary index/query only, not full project-open latency. At 500,000 selected data objects, the observed index size extrapolates to roughly 32 MiB; the request retains at most one additional object/event and no persistent RAM cache.
- `git diff --check` passed on the final changes; Git only printed existing LF-to-CRLF working-copy notices. No full project suite or representative 200,000-function / 10-million-instruction / 500,000-reference cold-open benchmark was run. The query uses an indexed seek and hydrates no more than one predecessor, but first-open cost for creating this new index in a real large on-disk project remains unmeasured.

## Performance and Process Reflection

Total wall-clock duration was approximately 34 minutes 50 seconds, from 11:29:33 to 12:04 UTC. Investigation and implementation took about 11 minutes; native build and test waiting took about 22 minutes; the manual SQLite plan/scale checks and final report took about 1 minute 50 seconds. The validation commands ran four build/test invocations: the initial reproduction failed at the expected coverage assertion; the first implementation build failed at compile step 86 after about 65 seconds; the post-fix build session completed its 293-step module graph but lost its final tool status; the final no-op build invocation passed the filtered GZF integration test. Its CTest duration was 24.16 seconds. The separate in-memory SQLite plan and 200,000-row checks completed in under two seconds each. `git diff --check` ran twice and passed. Three workers and one CTest worker were used to keep build pressure bounded. No parallel agents, worktree conflicts, or duplicated edits occurred. The compile retry cost one minute; the lost build-session result required a repeat no-op build/test invocation. A similar change would be faster with clearer final-status handling for long builds and an existing representative project available for cold-open measurement.

## Final Outcome

The `CA9F` row is a real Listing coverage bug, not an extra byte after `Jul`: it is the final byte of the UTF-16 terminator and belongs to the root range. When a Listing page starts inside a selected data object, the backend now checks the nearest preceding selected root with a bounded indexed seek and marks its continuation bytes as covered. The GZF regression passes, and prior work continues to display full string values without `s_` prefixes and to stop previews before the next address. The remaining validation limitation is that full cold-open time was not measured on a planning-baseline binary; the synthetic index measurement is only a proxy for the additional first-open work.
