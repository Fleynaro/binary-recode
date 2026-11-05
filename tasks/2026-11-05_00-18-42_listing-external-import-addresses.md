# External Import Addresses at the Start of Listing

## Task Statement

Investigate whether external import functions newly shown at the beginning of the migration-profile Listing have zero addresses or were moved there by recent changes. Trace their address data and Listing ordering, inspect live project data, identify and fix the cause if it is a regression, and validate the result.

The user attached a screenshot of the Listing scrolled to the top. It shows 76,981 entries and imports including `OutputDebugStringA`, `GetTickCount`, `GetCurrentProcessId`, `LocalAlloc`, `GetSystemTimeAsFileTime`, `ExitProcess`, `CreateFileW`, `RtlCaptureContext`, `RtlLookupFunctionEntry`, and `RtlVirtualUnwind`. Address and byte columns are blank for these rows.

## Execution Timeline

- 2026-11-05 00:18:42 UTC - Started the investigation and created this report before editing code.
- Traced GZF external function address decoding and Listing ordering. Opaque `ghidra-key:0x...` entries become offsets in the `ghidra-external` address space, which has no mapped memory region and sorts before `ram`.
- An initial renderer-only filter exposed a mismatch with persisted Listing counts. Removed the experimental per-function snapshot reads and aligned page generation and rank counts around mapped executable addresses.
- Added a migration integration assertion that the fixture contains `ghidra-external` functions and that the page at Listing position zero has no unmapped external address rows.
- Updated the Listing rank schema version so old projections recalculate derived counts with the existing bounded background worker.
- 2026-11-05 01:30 UTC - Final test-enabled build linked the RPC test executable; the focused migration test passed when run directly.
- 2026-11-05 01:33 UTC - Reviewed the final diff and reran `git diff --check`; it passed with only the three intended source/test files and this report modified.

## Implementation Details

GZF external function keys are decoded by [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm#L123) into the distinct `ghidra-external` address space. They are opaque source identities, not addresses in the binary's `ram` space. The screenshot's blank address/bytes columns are consistent with declarations that have no mapped memory.

The Listing regression came from treating entities in address spaces without memory regions as visible Listing functions. Since address spaces sort before `ram`, those declarations appeared first. [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm#L4353) now emits function headers only for mapped executable regions and omits imported external symbols from unmapped spaces. The fix removes the temporary paged function-snapshot fallback, so it adds no per-function reads.

[`runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm#L4072) applies the same visibility rule when calculating persisted Listing counts. The rank schema version is now 3; existing projections use the established bounded background rank backfill. The migration test in [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm#L306) verifies that external functions exist in the GZF fixture and that no external-space rows are returned at Listing position zero.

## Problems and Resolutions

- The first renderer filter did not update the persisted count index. A fresh Listing request failed with `Mixed Listing scope rows disagree with the persisted exact count index`. The rank builder now excludes the same unmapped function/import rows as the renderer.
- The first build after editing reported undeclared `start_address` and `end_address` variables in an experimental fallback query. That fallback was removed; the final path does not perform those extra reads.
- Direct `cmake --build build --target recode_runtime_rpc_tests --parallel 4` found no target while `BUILD_TESTING=0`. A direct configure outside the Visual Studio Developer shell then failed with `LNK1104: kernel32.lib`. The repository `build.bat` supplies the required shell and built the targets.
- `build.bat rpc --test` invoked the RPC CTest registrations and their shards instead of just one executable case. One run launched four RPC processes with overlapping migration filters; one passed after 111.46 seconds and the remaining duplicate runs were stopped. Later wrapper runs were stopped after linking, and the exact case was run directly.
- A test invocation against the old `build\backend-tests` executable passed but did not contain the current edits, so it was not counted as validation. A fresh executable first reproduced the rank-count mismatch and passed after the fix.

## Validation

- `git diff --check` - passed after the final edits and again during final review.
- `.\build.bat rpc` - production RPC build completed successfully in `RelWithDebInfo` before the final rank-count update. The final test-enabled build also recompiled and linked `recode-backend`.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationUsesCanonicalEntityAndListingProjections` - test target compiled and linked. The CTest wrapper stage was interrupted to avoid repeated shard execution.
- `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationUsesCanonicalEntityAndListingProjections` - final run passed 1/1 test; test body 7,965 ms and total command 9,435 ms. It verifies the migrated fixture has external functions in `ghidra-external`, the first Listing page has no external-space rows, and the existing canonical migration projections remain valid.
- Failed checks were recorded: the early compile error for the experimental range query; a fresh test failure from the count mismatch (6,026 ms); the test-disabled missing target; and direct CMake configure failing outside the VS Developer shell.
- `runtime\rpc\rpc-agent.bat discover` returned no live RPC instance, so the currently open user project database could not be queried. The GZF integration fixture and code path were used to validate the explanation and fix.

## Performance and Process Reflection

Total wall-clock time was approximately 74 minutes 24 seconds (2026-11-05 00:18:42-01:33:06 UTC). Estimated effort: 34 minutes investigating, 10 minutes editing, 18 minutes building and waiting for C++ module builds, 4 minutes running focused checks, 6 minutes on configuration and CTest retries, and about 2 minutes on final review and report updates. There were no parallel agents or worktree conflicts.

The test-disabled `.\build.bat rpc` build ran once and took about 152 seconds. Three test-enabled build attempts took approximately 6 minutes, 5.5 minutes, and 3 minutes; each compiled through linking, but their CTest wrappers ran multiple registered filters/shards. The direct focused GoogleTest was invoked four times: once against a stale binary (15.5 seconds, not counted), once failing on the count mismatch (7.4 seconds), once passing before the rank-version update (12.2 seconds), and the final passing run (9.4 seconds). `git diff --check` was run twice and passed both times.

Two CMake configuration retries cost under 10 seconds each: the test target was absent with tests disabled, and direct configure lacked the VS linker environment. Switching the shared build between test-disabled and test-enabled modes invalidated many C++ module outputs. For a similar task, keep the test-enabled CMake configuration stable and invoke the exact test executable with `--gtest_filter`, instead of running CTest's multi-shard set for a single case. The temporary migration projects self-cleaned; no task-generated project data was retained. The initial free-space check showed about 26.86 GB available.

## Final Outcome

External imports did not become `ram:0`. Migration stores them in `ghidra-external` under opaque GZF keys; because that address space has no mapped memory, treating its declarations as Listing rows placed them before `ram`. Listing now omits those unmapped declarations, and its persisted counts follow the same rule. The focused migration integration test passes on the final build.

The exact offsets in the user's currently open database remain uninspected because no live RPC instance was discoverable. Existing projections with rank schema version 2 will recalculate the derived Listing rank through the existing bounded background worker. The user's large archive migration duration was not benchmarked in this turn; the fix removes the experimental paged function reads and adds no PE-loader or per-function reads to migration.
