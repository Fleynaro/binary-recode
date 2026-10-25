# T17 - Active Storage Schema Validation

## Task Statement

Implement T17 from the revised storage-scaling roadmap in the dedicated backend worktree, after committing T16. Centralize validation of active event, object-pack, and SQLite projection formats. SQLite remains a derived projection: create its active tables and indexes, and rebuild it from the active event log when it is missing or invalid. Reject unsupported formats clearly and direct the developer to recreate the project from primary inputs. Document supported versions and cover active-format round trips, unsupported-version rejection, projection rebuild, interrupted recovery, no silent field loss, and preservation of unrelated listing chunks.

The user authorized roadmap items T13-T18 only and explicitly excluded compatibility work for superseded storage models and hypothesis-system work. The user later instructed that full backend suites and stress tests must not run until requested; use focused checks only and conserve RAM. Use one build directory, keep build and test parallelism low, do not launch the frontend, and commit T17 before starting T18.

## Execution Timeline

- 2026-10-18 13:09:50 UTC - Began T17 after T16 commit `c00be90b`. Created this report before further implementation work.
- Centralized the active event-family schemas and physical storage format constants. Removed superseded event decoders, reference upcasting, and SQLite column/row migrations so unsupported project formats fail or trigger derived-cache recreation from the active event log.
- Added a focused build-parallelism limit to `build.bat` after confirming its previous bare `--parallel` did not honor the requested single-job limit.
- Ran targeted runtime and project checks. Initial attempts exposed one compile error and two test-fixture/resource-lifetime issues; each was corrected and rerun successfully with a narrower filter.
- 2026-10-18 13:49 UTC - Focused validation and diff review completed. T17 is ready for its separate commit; T18 has not started.

## Implementation Details

- Added [`core/events/schema_registry.cppm`](../core/events/schema_registry.cppm) with the 17 active durable event types and their only accepted payload versions. Producers, commit validation, replay, and history presentation now share the same registry.
- Added [`runtime/storage/format_versions.cppm`](../runtime/storage/format_versions.cppm) for active event-log frames, retained-payload descriptors, object-pack headers/codecs, SQLite projection/resolver versions, listing chunks, and primary-input artifacts.
- Updated event log, event codec, object store, listing chunk, and input-manifest readers/writers to use the centralized constants. Unsupported formats return actionable errors that direct users to recreate a project from its primary inputs.
- Updated [`runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm) to verify the active schema version and required table set. An unversioned non-empty, unsupported, or incomplete database is discarded as derived state and recreated from the event log; no historical columns or rows are translated. Checkpoint schema/resolver values use the centralized active versions.
- Removed reference-schema-1 decoding and identity upcasting, SQLite reference-column additions/backfills, and superseded event-frame replay. Active reference schema 2 is required. Projection commit validation rejects unknown event families before appending any part of a batch.
- Updated storage and architecture documentation with the supported formats and disposable-projection behavior. Updated [`build.bat`](../build.bat) and the environment table in [`AGENTS.md`](../AGENTS.md) so `CMAKE_BUILD_PARALLEL_LEVEL` is passed explicitly as `cmake --build --parallel N`; tests were run with both build and CTest concurrency set to one.

## Problems and Resolutions

- The first focused runtime build stopped after 22.9 seconds because a schema-1 fallback identifier remained referenced after compatibility decoding was removed. The active schema-2 decoder now requires typed location fields directly.
- The first 10-case runtime execution took 122 seconds and found the new SQLite rebuild assertions passed, but test cleanup failed because open SQLite/event-log resources kept the temporary project directory locked on Windows. The next run took 17.2 seconds and confirmed the same cleanup issue. The test now scopes all file-owning resources before deleting the directory; the rebuild case then passed by itself in 18.1 seconds.
- The initial four-case project filter took 368.6 seconds to build the previously unbuilt project dependency chain. Three cases passed; the unsupported-manifest case received a malformed-checksum error because its test fixture omitted the required final newline. The fixture now preserves the manifest checksum-record format; the unsupported-version case passed on rerun in 7.6 seconds.
- `git diff --check` emitted Git line-ending conversion warnings for LF files in this Windows checkout but no whitespace errors. No code or infrastructure failure remains in the focused checks.

## Validation

All build and CTest commands used `CMAKE_BUILD_PARALLEL_LEVEL=1` and `CTEST_PARALLEL_LEVEL=1`. The same `build` directory was reused throughout.

| Focused check | Wall time | Result |
|---|---:|---|
| `build.bat runtime --test --gtest_filter=<10 T17 event, SQLite, object-pack, and chunk cases>` | 22.9 s first compile attempt; 122.0 s and 17.2 s test retries; 18.1 s for the repaired SQLite case plus 3.2 s for the other nine | Final 10 distinct cases passed. Initial compile and cleanup failures are recorded above. |
| `build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.ListingChunkPublicationReplacesScopesIdempotentlyAndReplays:InstructionChunkTest.ReplacesAndRepairsOnlyRequestedScopes` | 2.9 s | Both listing-scope preservation cases passed. |
| `build.bat project --test --gtest_filter=<unsupported manifest, reference-schema rejection, function-schema rejection, discontiguous function replay>` | 368.6 s initial build and run | Three of four passed; the fixture newline issue was fixed and the unsupported-manifest case passed separately. |
| `build.bat project --test --gtest_filter=ProjectInputManifestTest.RejectsUnsupportedPrimaryInputManifestVersion` | 7.6 s | Passed. |
| `build.bat project --test --gtest_filter=ProjectInputManifestTest.CapturedProjectReopensAfterOriginalPathIsRemoved` | 2.2 s | Active manifest round trip passed. |
| `git diff --check` | Under 1 s per run | Three runs; no whitespace errors. Git reported only LF-to-CRLF conversion warnings. |

The final focused set covers 12 runtime cases and five project cases; all 17 distinct cases pass. Focused test logs are under `build/logs/t17_*.log`. Full backend suites, stress tests, scale benchmarks, formatting, static analysis, and frontend launch were intentionally omitted under the user's current constraints.

## Performance and Process Reflection

- Elapsed wall time from task start through the 2026-10-18 13:49 UTC review checkpoint was about 39 minutes. The focused build/test commands accounted for about 9 minutes 23 seconds; the remaining time was investigation, implementation, review, and reporting. Those categories were not independently timed.
- Nine focused `build.bat` invocations were run: six runtime and three project. The longest was the first project-target build at 368.6 seconds because it had to compile the cold 281-step dependency chain, including decompiler and analyzer modules. The target then completed incrementally. No full test command was run.
- The build wrapper now applies an explicit `--parallel 1`; process inspection confirmed the T17 build had one compiler job. The task's compiler working set peaked at approximately 655 MiB and later fell below 320 MiB. One unrelated compiler process from another worktree was observed but left untouched; no source changes or worktree conflicts resulted.
- A few tool sessions exceeded the runner's 30-second synchronous window during the cold project build; progress was checked at bounded intervals. No build directory was deleted or duplicated, and the frontend was not launched.
- For a similar task, preserve the single-job setting before the first build and build the project test target early if it is likely to require a cold dependency chain. Keep regression tests filtered so repeated failure fixes do not rerun unrelated suites.

## Final Outcome

T17 implementation and focused validation are complete and ready for the required separate commit. Old storage-model compatibility and hypothesis-system work were not added. Full backend, stress, and scale checks remain deferred until the user asks. T18 is the next authorized roadmap item and has not started.
