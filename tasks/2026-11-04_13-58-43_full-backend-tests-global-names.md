# Task Execution Report: Full Backend Test Suite After Global Name Changes

## Task Statement

Run the full backend test suite after the recent global-symbol naming and durable-rename changes. Investigate any failures, fix failures caused by these changes, and rerun the relevant validation until the backend suite passes. Preserve unrelated worktree changes and the existing migration session.

## Execution Timeline

- 2026-11-04 13:58:43 UTC: Began the full-backend-test task and created this report before running validation.
- 2026-11-04 14:12 UTC (approx.): The first documented `build.bat all --test` run completed. Its full build passed; CTest reported 68 of 71 targets passing and 3 failing.
- 2026-11-04 14:13 UTC: Read `build/Testing/Temporary/LastTest.log` and isolated the failures: a PDB test expected an unsuffixed duplicate name; two RPC source tests hit an idempotency-key conflict after collision normalization changed a replayed event; six report snapshots contained the old global names.
- 2026-11-04 14:14 UTC (approx.): Ran `GeneratedFunctionParameterRenameUsesStableSourceMapIdentity` alone; it passed in about 22 seconds, confirming the idempotency failure depended on shared-project test order.
- 2026-11-04 14:17–14:22 UTC (approx.): Updated suffix-aware idempotency keys, PDB expectations, and six golden reports. A direct `cmake --build` attempt failed because the shell lacked MSVC's standard-library include environment; the repository wrapper supplied it.
- 2026-11-04 14:22–14:27 UTC (approx.): Rebuilt through `build.bat all --test` (93 Ninja tasks) and ran all 71 targets with 8 CTest workers. The build passed; one RPC test hit a transient SQLite/model revision mismatch.
- 2026-11-04 14:27–14:33 UTC (approx.): The 8-worker source-mutation pair passed in isolation. A second full CTest run at 4 workers exposed three load-sensitive RPC failures; the affected test trio passed in isolation.
- 2026-11-04 14:35–15:07 UTC: Ran the final full `build.bat all --test` suite with one CTest worker. All 71 targets passed; CTest reported 698.27 seconds total.
- 2026-11-04 15:07:02 UTC: Recorded final status, disk space, and diff checks. Total task wall-clock time was approximately 68 minutes 19 seconds.

## Implementation Details

- The initial full build compiled the changed project-session, source-mutation, backend RPC, and RPC test targets successfully.
- Updated the global-symbol commit normalizer in [project_session.cppm](../runtime/project/project_session.cppm). When normalization changes an incoming event, its deterministic idempotency key now includes the assigned suffix. Generated repairs include a digest of their canonical payload. This lets a replay with a newly assigned suffix coexist with the earlier event payload and keeps identical normalized events idempotent.
- Updated [backend_service_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_analysis_tests.cppm) to check that same-named PDB globals receive distinct suffixed names in Global Search and generated C.
- Refreshed six golden reports whose only content changes were the newly unique global identifiers: [FUN_140003A7C.md](../tests/integration/reports/native-function-report-generation/FUN_140003A7C.md), [FUN_140003C30.md](../tests/integration/reports/native-function-report-generation/FUN_140003C30.md), [FUN_140003C94.md](../tests/integration/reports/native-function-report-generation/FUN_140003C94.md), [FUN_140003CB0.md](../tests/integration/reports/native-function-report-generation/FUN_140003CB0.md), [FUN_140003DA4.md](../tests/integration/reports/native-function-report-generation/FUN_140003DA4.md), and [FUN_1400088CC.md](../tests/integration/reports/native-function-report-generation/FUN_1400088CC.md).
- The normalizer's indexed lookups and event count are unchanged. Normalized inputs incur one suffix-key digest; generated repairs incur a payload digest plus their key digest. No additional event rows or retained index structures are introduced. No standalone performance benchmark was run for this test-focused task.

## Problems and Resolutions

- Initial full CTest run: 3 of 71 targets failed. The RPC shard showed two `SymbolStateChanged` key/content conflicts after normalization rewrote a producer event under its old key. The suffix-scoped key fix resolved the order-dependent conflict; the formerly failing RPC shards passed afterward.
- The PDB assertion and six report snapshots expected pre-uniqueness spellings; the assertions and expected reports now use distinct suffixed names.
- Two post-fix parallel CTest runs exposed unrelated load-sensitive failures. At 8 workers, `GeneratedLocalArrayMapsDimensionsAndAcceptsMultidimensionalPointerType` saw SQLite checkpoint 3335 while the model was at 3334. At 4 workers, `GlobalTypeOverlaySkipsFullListingMaterialization` observed queued source generation and the two global-search pin-count assertions each observed two snapshots instead of one. The local-array/source-map pair and the three affected source/search tests passed in focused runs. The final complete suite passed with CTest serialization; the underlying parallel-load sensitivity remains a test-environment risk.
- A direct `cmake --build build --target recode_runtime_rpc_tests architecture_end_to_end_tests --parallel 8` attempt failed after 1.34 seconds with `C1083: Cannot open include file: 'algorithm'` because standalone PowerShell lacked the Visual Studio environment. Retried through `build.bat`, which initialized MSVC/vcpkg correctly.
- During dependency regeneration, CMake printed nonfatal module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; Ninja completed the build. `git diff --check` passed, with only Git line-ending conversion notices for the six refreshed Markdown reports.

## Validation

- Full run 1: `$env:CMAKE_BUILD_PARALLEL_LEVEL='8'; $env:CTEST_PARALLEL_LEVEL='8'; .\build.bat all --test` — build passed; CTest ran 71 targets in 289.43 seconds; 3 targets failed (idempotency conflicts, a stale PDB assertion, and six expected report diffs).
- Failed focused build: `cmake --build build --target recode_runtime_rpc_tests architecture_end_to_end_tests --parallel 8` — failed in 1.34 seconds because the shell did not initialize MSVC's standard-library include path.
- Full run 2: same `build.bat all --test` command at CTest parallelism 8 — rebuild of 93 Ninja tasks passed; CTest took 364.70 seconds; 1 target failed on a transient revision mismatch.
- Focused diagnostic before the fix: `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GeneratedFunctionParameterRenameUsesStableSourceMapIdentity` — 1 test passed; GTest time 20.11 seconds, process time about 22 seconds.
- Focused check after the fix: `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GeneratedFunctionParameterRenameUsesStableSourceMapIdentity:BackendServiceIntegrationTest.GeneratedLocalArrayMapsDimensionsAndAcceptsMultidimensionalPointerType` — 2 tests passed; GTest time 18.74 seconds, process time 20.09 seconds.
- Full run 3: CTest parallelism 4 — CTest took 344.62 seconds; 3 RPC targets failed under concurrent load. A focused run of `GlobalTypeOverlaySkipsFullListingMaterialization`, `GlobalSearchPinsOneProjectionSnapshotForEntityTimestamps`, and `GlobalSearchStringsFilterUsesIndexedSqlitePage` passed all 3 in 2.89 seconds.
- Final full run: `$env:CMAKE_BUILD_PARALLEL_LEVEL='8'; $env:CTEST_PARALLEL_LEVEL='1'; .\build.bat all --test` — build completed (3 final link steps); all 71/71 CTest targets passed in 698.27 seconds. CTest output: [LastTest.log](../build/Testing/Temporary/LastTest.log).
- Final whitespace validation: `git diff --check -- runtime/project/project_session.cppm runtime/rpc/tests/integration/backend_service_analysis_tests.cppm tests/integration/reports/native-function-report-generation` — passed.

## Performance and Process Reflection

- Total wall-clock duration: about 68 minutes 19 seconds (13:58:43–15:07:02 UTC).
- Four full CTest runs consumed 1,697.02 seconds total: 289.43, 364.70, 344.62, and 698.27 seconds. The final serial run took 11 minutes 38 seconds and passed all targets.
- Build work took an estimated 12–13 minutes overall: the initial full build is estimated at 8–9 minutes from the recorded task start and CTest launch; the 93-task rebuild took about 4 minutes 30 seconds; later wrapper builds relinked three targets and took a few seconds. The standalone CMake attempt failed after 1.34 seconds.
- Focused GTest validation ran three times: one pre-fix test (about 22 seconds), a post-fix pair (20.09 seconds), and a post-fix trio (2.89 seconds). The full test command ran four times; no focused reruns were needed after the final 71/71 pass.
- The remaining roughly 27 minutes were spent reading CTest logs, tracing the normalizer and test fixtures, applying the code/assertion/snapshot changes, and preparing the execution report. An initial log extraction included excessive repeated telemetry notices; subsequent queries filtered to test names and diagnostics.
- The first complete build used existing build outputs and 8 build workers. C: free space was about 29.6 GB before the task, about 27.36 GB during that build, and 14.88 GB after the repeated builds/tests. The build products were retained; the test fixtures cleaned their temporary project roots.
- No agents, worktrees, rebases, or parallel-edit conflicts were used. For a repeat, inspect the concise CTest log sections before editing; run the full suite serially when parallel RPC shards contend for CPU and delay asynchronous source generation.

## Final Outcome

- The suffix-aware event idempotency fix, PDB expectations, and six generated-report snapshots are in place. The final complete backend suite passed all 71 registered CTest targets.
- Parallel CTest runs at 8 and 4 workers exposed transient RPC-test load sensitivity; the affected tests passed in focused runs and all passed in the final serial full-suite run. Keep that parallel-load sensitivity as a follow-up if the CI environment needs reliable multi-worker RPC sharding.
- The already-running `dev:extension:real:migration` session was left undisturbed. Existing unrelated worktree edits and the user's stash were preserved.
