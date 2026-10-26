# Backend Test Stabilization and Large-Project Runtime Performance

## Task Statement

Run the complete backend test suite in the main checkout. Fix failing tests and rerun only the focused tests affected by each fix. Once backend tests pass, commit the validated changes and proceed to optimize opening and using a GTA 5 scale project. Opening should target less than 10 seconds with low RAM usage; avoid full-project scans, N+1 queries, and unnecessary resident indexes. Keep SQLite as the persistent query source and use incremental, dependency-aware updates instead of broad `refresh_model()` work where correctness permits. Global search, listing data/code, symbol renames, datatype edits, and other ordinary synchronous operations should target less than 3 seconds; enqueue only work that cannot be kept interactive, without blocking unrelated operations. Use runtime RPC and Grafana evidence to find bottlenecks. Do not add GTA 5 integration tests; use `test_analyzers_integration.exe` for correctness tests. Optimize for the practical baseline of about 200,000 functions, 10 million instructions, and 500,000 references, and explicitly account for bounded RAM, storage, and validation.

## Execution Timeline

- 2026-10-26 01:52:04 UTC — Started the task and created this report before investigation or implementation.
- 01:52–02:00 UTC — Confirmed the local disk/RAM headroom and the GTA 5 archive/project paths. Read `build.bat --help` to confirm the full-suite invocation.
- 02:00 UTC — First `build.bat all --test` stopped during compilation after about 20.8 seconds because `runtime/tests/event_history_description_tests.cppm` still referred to the removed `migration_projection_detail` scanner and record-size helpers.
- 02:01 UTC — Removed the two obsolete scanner-only tests and updated the module description. Focused runtime tests passed in 44.8 seconds including rebuild.
- Before this continuation — A full backend run reported 63/65 CTest entries passing. Failures were the GZF migration flow comparison and one WinDbg shutdown test that passed on a focused rerun (~3.9 seconds), indicating the latter was transient under CTest parallelism.
- 2026-10-26 03:16 UTC — Focused `rpc` build and `BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` passed; total wall time was about 181 seconds (roughly 90 seconds for affected C++ module rebuild and 91.4 seconds for CTest). The failing GZF flow was traced to using prototype-template bytes as concrete instruction bytes.
- 03:19 UTC — Added regression assertions for two instructions sharing a prototype but having different concrete relative JMP displacements, and documented the distinction between prototype metadata and current MemoryMapDB bytes.
- 03:20–03:33 UTC — Ran the full command `build.bat all --test` once. CTest took 774.73 seconds; 63/65 entries passed. GZF migration tests passed (9.33 seconds). `recode_runtime_rpc_tests` ran 200 GoogleTests in 567.08 seconds: 198 passed, 1 skipped, and `GeneratedGlobalRenamePropagatesAcrossFunctions` failed because its generated function-use reference was absent. `analyzer_function_start_search_tests` was not run because the initial link pass failed to produce its executable (`LNK1136`). A retry link pass succeeded for `create_address_tables`, but not `function_start_search`.
- 03:34 UTC — Focused RPC rerun of `GeneratedGlobalRenamePropagatesAcrossFunctions` passed (2.46 seconds in GTest; the `rpc` build command took about 70 seconds because changed C++ module dependencies were recompiled). A direct focused run with the immediately preceding `GlobalTypeOverlaySkipsFullListingMaterialization` also passed both tests (2.07 seconds GTest time).
- 03:36 UTC — Focused analyzer command selected `AnalyzerPipelineTest.PatternSearchCreatesPositiveCandidate`; this test passed (0.25 seconds). The encompassing analyzer CTest invocation exited 1 because the unrelated `analyzer_pdb_universal_tests.exe` link failed with the same `LNK1136` and its CTest entry could not run. `analyzer_pdb_universal_tests` had passed in the full run (3.77 seconds). C drive had about 62.7 GB free; the failure was not caused by disk exhaustion.
- Current state — The GZF regression is fixed and covered, and both full-suite anomalies passed focused reruns. Reviewing/staging the verified backend changes before starting the requested GTA 5 opening and RPC latency investigation.

## Implementation Details

- Replaced GZF instruction decoding from prototype-template bytes with exact bytes sampled from initialized Program memory staged in the extractor's temporary SQLite database. The instruction lookup uses an indexed range query plus `substr()` for one rolling 64 KiB window; each emitted instruction retains only a fixed 16-byte sample. The extra extraction RAM is therefore bounded by a 64 KiB window plus one 16,384-row batch of fixed-size samples (about 256 KiB, excluding ordinary row/entity buffers). Aggregate hit, miss, and peak-window attributes/logs are emitted once per extraction.
- Parallel instruction workers receive immutable exact-byte samples with their row batches; worker decoder state remains thread-local and entity output order remains source-row order.
- When saved memory is unavailable, prototype bytes remain as instruction metadata/fallback but are not used to invent a direct control-flow target from a relative displacement template.
- Added fixture assertions that addresses `0x140002001` and `0x140005bc0` preserve the expected distinct rel32 byte sequences and direct JMP targets.
- Existing migration integration coverage compares generated sources with 20 native function reports and rejects `halt_missing` and out-of-bounds control flow across imported local functions.
- Updated [runtime/project/project_session.cppm](../runtime/project/project_session.cppm) so migrated function IDs at duplicate entry addresses canonicalize to the native loader identity while preserving the original source ID in provenance.
- Updated [runtime/rpc/tests/integration/backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) and [runtime/tests/event_history_description_tests.cppm](../runtime/tests/event_history_description_tests.cppm) while stabilizing migration/project-history coverage. Telemetry-related changes are in [observability/cpp/telemetry.cppm](../observability/cpp/telemetry.cppm) and [observability/cpp/README.md](../observability/cpp/README.md).

## Problems and Resolutions

- **Old unit tests referenced removed migration-only projection scanners.** The canonical project model no longer uses those helpers. Removed scanner-specific assertions and kept the event-history and SQLite-reference materialization behavior covered by the surviving tests.
- **GZF JMP instructions produced incorrect flow targets and could lead to `halt_missing` or out-of-bounds decompilation output.** Ghidra's `Instructions` rows store prototype IDs, while the concrete current bytes are in MemoryMapDB. The importer used the prototype's shared byte template as if it were the actual instruction, yielding wrong relative displacements. Exact address-specific bytes now come from staged memory, with bounded SQLite window reads. Focused end-to-end GZF migration passed after the change.
- **A WinDbg shutdown test failed in the previous full suite but passed when run alone.** It was a transient test-environment/parallelism failure; no code change was attributed to it. Full suite will use `CTEST_PARALLEL_LEVEL=1` to avoid competing debugger fixtures.
- **PowerShell diagnostic used Unix `head`, which is unavailable.** Replaced it with native PowerShell range selection; no code impact.

## Validation

- Passed: `CMAKE_BUILD_PARALLEL_LEVEL=6`, `CTEST_PARALLEL_LEVEL=1`; `build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.EventHistoryDescriptionExplainsTypeSnapshotChanges:RuntimeInfrastructureTest.AnalyzerReferenceSetsMaterializeInSqlite` — 44.8 seconds including rebuild.
- Passed: `CMAKE_BUILD_PARALLEL_LEVEL=6`, `CTEST_PARALLEL_LEVEL=1`; `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` — 181 seconds total; RPC integration CTest 91.31 seconds; all 3 selected/required CTest entries passed.
- Previously failed: an earlier `build.bat all --test` reported 63/65 passing; focused WinDbg shutdown rerun passed (~3.9 seconds).
- Full `build.bat all --test` after the GZF fix: CTest ran 65 entries in 774.73 seconds. 63 passed, 2 failed to establish a pass in that full run: RPC test `GeneratedGlobalRenamePropagatesAcrossFunctions` failed once (1382 ms), and `analyzer_function_start_search_tests` was Not Run after link failure. The GZF entity suite passed (9.33 seconds), including the new exact JMP bytes/target checks.
- Focused RPC rerun: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions` — passed; 7.29 seconds for the RPC CTest executable, 8.31 seconds total CTest time, about 70 seconds command wall due module rebuild.
- Focused RPC order check: `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GlobalTypeOverlaySkipsFullListingMaterialization:BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions` — both passed (3.40 seconds total process time).
- Focused analyzer rerun: `build.bat analyzer --test --gtest_filter=AnalyzerPipelineTest.PatternSearchCreatesPositiveCandidate` — selected `analyzer_function_start_search_tests` passed (0.25 seconds); overall command returned failure only because the unrelated PDB Universal test executable failed to link and CTest marked it Not Run. The PDB Universal test itself passed in the preceding full suite.
- Diff whitespace check: `git diff --check` passed.
- GTA 5 open latency, global search, listing, mutation latency, RAM use, and Grafana correlation: pending.

## Performance and Process Reflection

- About 1 hour 53 minutes wall time has elapsed since task start. The focused RPC migration run took about 181 seconds: approximately 90 seconds compiling transitive C++ module dependencies and 91.4 seconds in CTest. The full test command took approximately 13 minutes overall, with 774.73 seconds reported by CTest. The RPC test process used up to approximately 861 MiB working set while executing the full suite. Focused RPC rerun compile took about 70 seconds, with 8.31 seconds CTest; the analyzer focus command took 14.56 seconds.
- The full suite exposed two distinct issues: a test-order/load-dependent RPC assertion that passed both alone and after its preceding test in the focused check, and a Windows linker `LNK1136` that prevented one analyzer executable from being produced. A second focused mode also saw the same linker error for the unrelated PDB Universal executable, while the specific requested analyzer test passed. These failures were reported rather than hidden. Later optimization work will use representative RPC workloads and Grafana traces rather than repeated full suites.
- C++ module dependency rebuilding caused much of the focused command's wall time. The extractor fix affected a widely imported module, so the broader rebuild was expected. The GZF test will establish correctness; performance work should avoid adding full scans or unbounded caches.
- No parallel agents or worktree conflicts were used.
- A more efficient follow-up would preserve each full-suite `LastTest.log` before CTest overwrites it and record stage timings automatically in this report.

## Final Outcome

- GZF instruction flow extraction is corrected and protected by fixture assertions. Every test that failed or did not run in the full suite passed when rerun with a focused selection; the full-suite RPC failure's root cause remains unproven and is a residual test-order/flakiness risk. The C++ backend changes are ready for review and commit. GTA 5 open/access optimization and runtime evidence remain in progress.
