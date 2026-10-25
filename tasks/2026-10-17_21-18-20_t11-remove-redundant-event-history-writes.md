# T11 - Remove Redundant Bulk Event History Writes

## Task Statement

Implement T11 from the user-revised storage scaling roadmap in the dedicated backend worktree. Reduce redundant persistence and search writes for bulk events while preserving searchable user-meaningful history and exact selected-event inspection for the active event schema. Store compact searchable metadata in SQLite and load selected full payloads from authoritative event storage through stable event identity rather than persisted physical offsets. Ensure bulk analyzer publications remain accessible as operation or chunk summaries without per-instruction history and FTS rows. Measure SQLite storage and relevant write/query costs. Run focused checks during development, then the complete backend suite and T11-specific checks, and create a separate T11 commit only after validation passes. Reuse the single build directory and do not launch the frontend.

Compatibility tasks for the superseded storage model are explicitly excluded. Do not add legacy readers, dual reads, upcasters, rollback support, or migration tools. The project is in early development and its active storage model may change without preserving compatibility with the former model.

## Execution Timeline

- 2026-10-17 21:18:20 UTC - Started T11 and created this report before implementation work.
- 2026-10-17 21:27 UTC - Traced duplicate event-payload writes, history-detail consumers, event-log framing, and bulk listing publication. Confirmed SQLite's payload duplicate served the history inspector and prior-type description lookup.
- 2026-10-17 21:30 UTC - Added stable event-ID lookup to the event-store contract/recovery index, redirected selected details to authoritative storage, removed active SQLite payload-copy writes, and added relocation/corruption and bulk-history coverage.
- 2026-10-17 21:31-21:36 UTC - Built runtime targets; corrected two stale focused-test assumptions; reviewed and deliberately updated the full-pipeline golden report after compact history rows changed its display; restored VERIFY mode and passed the focused integration test.
- 2026-10-17 21:39-21:49 UTC - Compared 10K T10/T11 benchmark results in the same build directory; ran the 10M listing chunk benchmark; added exact >64 KiB selected payload coverage and stable two-page history checks across projection rebuild.
- 2026-10-17 22:00-22:20 UTC (approx.) - Ran full-suite validation, made final RPC payload-size/API/test updates, and reran affected RPC coverage. The first complete suite passed before those final RPC edits.
- 2026-10-17 22:20-22:29 UTC (approx.) - The post-edit parallel full suite exposed a shared report-directory cleanup race between architecture E2E and runtime RPC tests. Reran the same full suite serially; all 62 tests passed in 730.60 seconds.
- 2026-10-17 22:31 UTC - Final diff review passed; committed T11 separately as perf(history): remove redundant event payload writes after the serialized backend suite passed.

## Implementation Details

SqliteProjectionStore no longer writes full payloads to a duplicate SQLite table. History rows retain compact searchable metadata and FTS text. A selected event detail resolves its stable ID through the recovery-built index in AppendOnlyLog; lookup validates the containing frame and event identity and returns the complete payload. The projection store no longer persists process-local physical offsets. The active opener drops and vacuums the obsolete derived payload-copy table without reading or migrating its contents; this is cleanup for the current disposable projection, not compatibility support for the old storage model.

Bulk listing history now stores one summary/FTS row per chunk publication and user edit rather than per instruction. The runtime passes the authoritative event store into the projection store. RPC history returns full rawPayload on selected detail and reports its exact byte count; decoded field samples remain bounded. event_projection_runtime_tests.cppm checks stable two-page results across a full projection rebuild; event_history_description_tests.cppm checks an exact payload larger than 64 KiB; event_store_runtime_tests.cppm checks stable lookup after physical relocation and frame corruption rejection.

STORAGE_BASELINE.md, storage architecture documentation, the RPC API reference, analyzer architecture, benchmark documentation, integration report generator, and its golden report were updated to reflect compact history and authoritative selected-event detail.

Measured 10K comparison using the same benchmark command, seed, batch size, and build:
- T10: 5,172 SQLite pages; 3,141,632 bytes in projection_events and its autoindex; 71,414 SQL executions; 41.7 µs address-query P95.
- T11: 4,405 pages (767 fewer, exactly 3,141,632 fewer allocated bytes); no projection_events; 61,413 SQL executions (10,001 fewer). Final measured ingestion was 1,502.81 ms, replay 627.648 ms, and address-query P95 42.9 µs. The observed P95 is slightly higher, so no latency improvement is claimed.
- 10M listing benchmark: 39 chunk events, 40 history/FTS rows, 10M exact queries verified, 114,688 history bytes by dbstat, 512 maximum lazy page rows, 0.2619 ms selected detail lookup, and one sparse overlay after an edit.

## Problems and Resolutions

The first focused runtime run had 2 failures among 6 selected cases (33.8 s): one fixture reused a correlation-derived idempotency key, and one statement-count assertion still expected the removed payload INSERT. Updated both; the rerun passed 6/6 in 14.0 s.

build.bat integration without --test exited 1 in 5.9 s because the wrapper disables test targets by default. Re-ran with --test. The first snapshot VERIFY correctly failed after the history report changed; inspected the complete generated/fixed diff, confirmed sampling and row counts stayed stable, updated the golden, then passed both rewrite and VERIFY runs.

After final RPC edits, the parallel full-suite run passed 61/62 tests. architecture_end_to_end_tests failed while removing a shared build/test-reports directory because it was not empty; architecture E2E and runtime RPC tests had written under that shared root concurrently. The serial rerun passed all 62 tests, supporting a test artifact race rather than a code failure. One diagnostic process lookup and two Windows path/glob inspection commands also returned nonzero because requested process names/path patterns did not exist; corrected process inspection confirmed the relevant tests had exited. The RPC incremental build printed CMake module dyndep location disagreement diagnostics but completed and its selected test passed. The 10M benchmark printed one OpenTelemetry SDK error diagnostic, but exited 0 with all integrity checks passing. No source-level resolution was needed for these diagnostic-only issues.

## Validation

- .\build.bat runtime passed in 39.0 s.
- Focused runtime selection of six cases: first run 4/6 passed and 2 failed in 33.8 s; corrected run 6/6 passed in 14.0 s.
- .\build.bat integration without --test failed in 5.9 s due to test targets being disabled. Corrected invocation used --test.
- Filtered full-pipeline integration test: initial VERIFY failed as expected in 3.14 s after a 119 s dependency build; snapshot rewrite passed (2.13 s test, about 67 s build/reconfigure); VERIFY passed (1.74 s test, about 86.8 s build/reconfigure).
- .\build.bat storage_scaling passed in 15.7 s. Three T11 10K benchmark runs took 3.58 s, 2.78 s, and 2.91 s. The same T10 benchmark took 2.84 s after a 48.1 s T10 build.
- .\build\tests\storage_scaling\recode_storage_scale_benchmark.exe --seed=20261016 --instructions=10000 --functions=0 --batch-size=64 --queries=1000 --timeout-seconds=600 passed after final code changes.
- .\build\tests\storage_scaling\recode_listing_chunk_import_benchmark.exe --instructions=10000000 passed in 268.738 s.
- Focused final runtime validation passed 3/3 GoogleTests, 1/1 CTest target, 1.24 s test time (53.6 s including compilation).
- RPC focused command .\build.bat rpc --test --gtest_filter="BackendServiceIntegrationTest.ProjectEventHistorySearchesAndPagesTheFullSnapshot" passed 3/3 CTest tests in 0.89 s (about 70 s including build).
- ctest --test-dir build -N listed 62 backend tests.
- Complete suite before final RPC edits passed 62/62 (CTest total 437.10 s). Post-edit parallel suite passed 61/62, with the shared test-artifact race described above (CTest total 396.54 s). Final post-edit serialized command $env:CTEST_PARALLEL_LEVEL='1'; .\build.bat all --test passed 62/62, CTest total 730.60 s, wrapper exit code 0.
- git diff --check passed; Git noted only expected LF-to-CRLF normalization for STORAGE_BASELINE.md. The single root build directory was reused. The frontend was not launched.
- Final diff review passed; T11 was committed separately after the serialized full backend suite passed.

## Performance and Process Reflection

Start: 2026-10-17 21:18:20 UTC. At 22:32:23 UTC, elapsed wall time was 74 min 03 s. Validation command wall times include compilation where noted and should not be added again to their CTest sub-times. Explicit longer waits were the 10M benchmark (268.738 s) and serialized full suite (730.60 s CTest time); full-suite CTest time across the three runs was 1,564.24 s, with the first run occurring before the final RPC edits. Build/configuration time was measured where available: 39.0 s runtime, 119 s integration dependency build, approximately 67 s snapshot rewrite, 86.8 s snapshot VERIFY, 15.7 s storage benchmark build, 48.1 s T10 comparison build, 53.6 s focused runtime build/test, and about 70 s RPC build/test. Editing and source investigation took an estimated 25-30 minutes; the balance was builds, tests, benchmark runs, diff/report review, and short tool interactions. The post-edit parallel test race cost one extra 396.54 s CTest run; serializing CTest was the effective workaround. No agents, worktree conflicts, rebases, duplicate implementations, frontend processes, or extra build directories were involved. Future runs can avoid the artifact race by keeping tests that clean build/test-reports from overlapping with tests that write there; a test-specific report root would also remove this shared-directory coupling.

## Final Outcome

T11 implementation and focused checks are complete. The post-edit full backend suite passed 62/62 serially. T11 is committed in its separate commit after the full backend suite passed. No compatibility work for the superseded storage model was performed; this remains excluded from the roadmap execution.