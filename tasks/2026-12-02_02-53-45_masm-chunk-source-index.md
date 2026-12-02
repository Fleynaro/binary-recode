# Backend Test Recovery and Staged Materialization Work

## Task Statement

The user's original request contained three sequential backend tasks. First, run the complete backend test suite, fix failures, rerun focused tests, and commit once all tests pass. Second, update `services/source_materialization/src/masm/data_section_materialization.cppm` to split large MASM data sections into independently generated `.inc` files (each with its own declarations such as `EXTERN`) and a root `data.asm` that includes them. Use a 4 KiB target and choose safe entity boundaries so no bytes are lost or duplicated and globals/structures are never split; validate with `dev:extension:migration` and inspect the generated boundaries. Third, index generated `.asm`/`.inc` entities through the existing SQLite source index, reusing `.cpp`/`.h` tables and logic so Entity Dependents can list section files, then run backend tests and do not commit this final indexing stage.

The user later narrowed the active goal to Stage 1 only: recover the backend suite, fix the failing behavior/tests, rerun focused checks, run the entire backend suite successfully, and commit those passing Stage 1 changes. Do not begin MASM splitting, migration validation, or `.asm`/`.inc` SQLite indexing in this goal.

## Execution Timeline

- 2026-12-02 02:53:45 UTC: Started the original staged task and created this report.
- 2026-12-02 (early run; exact elapsed values retained from the original run log): An uncapped full build failed in about 31 seconds with MSVC C3474 while emitting module IFCs. Capping build parallelism at four allowed the full build to complete.
- Initial full backend validation: 74 CTest registrations, 68 passed and six failed in 1505.17 seconds. Failures covered the runtime dependency index, PDB source generation, restored tail-jump arguments, source-breakpoint mapping, generic source-file members, and native function report snapshots.
- Focused follow-up: corrected a runtime fixture fingerprint so it actually changes, allowing the atomic-publication test to exercise invalidation. Added queue coverage for restarting a completed function task when its generated artifact is missing. Focused RPC reruns passed for the PDB, tail-jump, source-breakpoint, and generic source-file cases.
- Native report recovery required several attempts. Earlier report-page runs exposed incomplete coverage, queue retries, order-sensitive recovered prototypes, and an equivalent callback-cast spelling difference. The report E2E was changed to wait for function indexing and retry only its bounded page instead of waiting for unrelated queue items or starting project-wide decompilation.
- 2026-12-02 11:50 UTC: User explicitly limited the active goal to Stage 1; MASM splitting and SQLite source indexing were deferred.
- 2026-12-02 11:51 UTC: Reviewed the remaining report snapshot mismatch. The report already had a focused canonicalizer for equivalent guarded-callback ABI casts, but the second matching lambda report did not select it.
- 2026-12-02 11:53 UTC: Added that lambda report address to the existing normalizer selection. `ReportSnapshotCanonicalizationTest.CapturedGuardedCallbackArgumentsNormalizeConsistently` passed (CTest target 72, 0.25 seconds; command wall 22.6 seconds including build).
- 2026-12-02 11:53–11:55 UTC: The previously failing full report-generation E2E passed (CTest target 72 in 112.84 seconds; command wall 115.3 seconds). `git diff --check` also passed. Full backend validation is now the next milestone; no Stage 2/3 files have been edited.

## Implementation Details

Stage 1 changes currently in the worktree:

- Fixed the atomic publication fixture to use a changed successor input fingerprint and assert a fresh queued run. See [decompilation_index_runtime_tests.cppm](../runtime/tests/decompilation_index_runtime_tests.cppm).
- Added `MissingArtifactCanRetryCompletedFunctionTask`, covering same-input retry of a completed function task when its generated artifact is absent. The retry preserves task identity and fingerprint and does not replace active work. See [task_queue_runtime_tests.cppm](../runtime/tests/task_queue_runtime_tests.cppm), [project_session.cppm](../runtime/project/project_session.cppm), and [project_facade.cppm](../runtime/api/project_facade.cppm).
- Added an opt-in retry path for missing function artifacts used by physical source-file publication; ordinary source lookups retain their existing terminal-task behavior. See [backend_source_rpc_function_artifacts.cppm](../runtime/rpc/backend_source_rpc_function_artifacts.cppm) and [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm).
- Reused the bounded instruction span already fetched for report rendering when building report metadata, avoiding a second instruction query. Raised report workers to a fixed maximum of 16 while retaining the existing 16,384-instruction in-flight budget. See [backend_service.cppm](../runtime/rpc/backend_service.cppm) and [functions.cppm](../runtime/rpc/service/functions.cppm). The parallel working set remains bounded by the fixed worker count and instruction budget; the maximum worker count increases concurrency and bounded transient memory versus the former limit of four.
- Applied already recovered, current-version ABI signatures to a bounded direct-callee page (maximum 256 signatures and 2 MiB copied per artifact), avoiding order-dependent integer/pointer return typing without a project-wide scan or retained cache. See [backend_source_rpc_project_catalog.cppm](../runtime/rpc/backend_source_rpc_project_catalog.cppm) and [source README](../runtime/rpc/service/source/README.md).
- Made the report integration test page-scoped: it waits for the current function registry, requests bounded pages, and retries those pages while their required source tasks run. See [end_to_end_tests.cppm](../tests/integration/end_to_end_tests.cppm).
- Updated focused integration helpers to wait for durable function artifacts and physical source-file publication before asserting source maps. See [backend_service_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_analysis_tests.cppm) and [backend_service_source_map_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm).
- Applied the existing callback argument cast canonicalizer to the second guarded lambda report at `0x14000BD58`; this only normalizes equivalent pointer/integer ABI casts during snapshot comparison and does not rewrite snapshots. See [end_to_end_tests.cppm](../tests/integration/end_to_end_tests.cppm).

## Problems and Resolutions

- **MSVC IFC contention:** The default parallel build hit C3474. Limiting native build concurrency to four avoided the contention.
- **Runtime invalidation test used unchanged input:** The test's successor fingerprint was identical to the published artifact's input, so it did not trigger invalidation. The fixture now changes `input:5` to `input:6` and asserts a new run.
- **Completed native task with missing generated artifact:** The queue previously treated matching completed work as satisfied even if a separate source artifact was missing. Physical publication now opts into a bounded terminal retry; existing active work continues to coalesce.
- **PDB integration timing:** The test waited for physical source files after mutations that had invalidated the primed native artifact. It now waits for current native output before the separate file-publication wait.
- **Source-map integration timing:** The prior tree read could observe a source task admitted but not physically materialized. It now waits for the function's source files before checking the source map.
- **Report suite timeout/queue storm:** The earlier preflight started project-wide decompilation and waited on unrelated queue work. The test now waits for bounded indexing readiness and retries only the report page it needs.
- **Order-sensitive call signatures:** Snapshot metadata did not always contain the ABI signature recovered from a callee's durable native output. A bounded current-version cache lookup enriches only direct callee snapshots.
- **Equivalent callback casts differed from the oracle:** The final E2E difference used uncast arguments for the same guarded callback already handled by a test normalizer. Added the second report address to that normalizer; focused canonicalization and the complete report E2E pass.
- **Validation limitation:** The complete backend suite has not yet been rerun after these changes. Stage 1 is not ready to commit until it passes.

## Validation

- `CMAKE_BUILD_PARALLEL_LEVEL=4 CTEST_PARALLEL_LEVEL=16 .\build.bat patch --test`: passed 2/2 during initial environment validation (~18 seconds).
- `CMAKE_BUILD_PARALLEL_LEVEL=4 CTEST_PARALLEL_LEVEL=16 .\build.bat all --test`: build succeeded; 74 CTest registrations ran in 1505.17 seconds; 68 passed and six failed before the Stage 1 fixes. This was the initial full-suite baseline, not final validation.
- Focused runtime queue test `RuntimeTaskQueue.MissingArtifactCanRetryCompletedFunctionTask`: passed after correcting the test to inspect the persisted task row rather than nonexistent enqueue-result fields (~0.76 seconds for the test; initial test-code compile attempt failed and was corrected).
- `CMAKE_BUILD_PARALLEL_LEVEL=4 CTEST_PARALLEL_LEVEL=1 .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames`: passed; selected test took 169.87 seconds, seven selected CTest registrations passed.
- Focused RPC rerun for `RestoredSnapshotScenarios/SnapshotRestoredIntegrationTest.SnapshotRestoredCase/CapturesComputedDirectTailJmpArguments`, `BackendServiceIntegrationTest.SourceBreakpointMappingSeparatesConditionAndBodyCommands`, and `BackendServiceIntegrationTest.GenericSourceFileSharesTypeFunctionAndGlobalMembers`: passed; seven selected CTest registrations passed in 64.9 seconds.
- Several report E2E attempts failed before the final test-harness and deterministic-signature fixes (including queue/coverage timeouts and snapshot drift); a previous successful page-16 attempt passed all 396 oracle snapshots but did not satisfy the average-latency assertion. The latest failed run after signature enrichment took about 153.3 seconds and differed only at the guarded-callback cast spelling.
- `CMAKE_BUILD_PARALLEL_LEVEL=4; CTEST_PARALLEL_LEVEL=1; .\build.bat integration --test --gtest_filter=ReportSnapshotCanonicalizationTest.CapturedGuardedCallbackArgumentsNormalizeConsistently`: passed 1/1 CTest target; 0.25 seconds in CTest, 22.6 seconds wall including build.
- `CMAKE_BUILD_PARALLEL_LEVEL=4; CTEST_PARALLEL_LEVEL=1; .\build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles`: passed 1/1 CTest target in 112.84 seconds; 115.3 seconds wall. This run validated all report pages and oracle comparisons.
- `git diff --check`: passed.
- Final full suite after fixes: pending. Commit: pending.

## Performance and Process Reflection

- Elapsed wall time from original task start (2026-12-02 02:53:45 UTC) to the latest check (11:55 UTC) is about 9 hours 2 minutes, including intervening user turns and idle time. The Stage 1-only continuation began around 11:50 UTC and has taken about 5 minutes so far.
- The initial full build/test command consumed 1505.17 seconds; this was the only full-suite run so far. The native report E2E required multiple iterations; its slowest recorded failed attempt was about 338 seconds, and the latest focused pass took 115.3 seconds including wrapper/build overhead.
- The report test's existing page size and instruction budget were retained. Page size eight was tried once and rejected because it was slower and produced snapshot drift. The fixed worker cap increased from four to sixteen to improve report throughput; the instruction in-flight cap remains 16,384. No project-wide RAM index or persistent storage was added.
- An early default-parallel build failed once from IFC contention. Subsequent build work used four native build jobs. No subagents, extra worktrees, rebases, or shared-file conflicts were involved.
- Editing and read-only investigation time were not instrumented separately. In this continuation, the main wait was the final 112.84-second report E2E; tool setup and retry overhead were small relative to test runtime.
- A faster workflow would have been to capture and compare report page outputs as soon as the first snapshot drift appeared; the final issue was selection of an existing normalizer for a second equivalent lambda report.

## Final Outcome

Stage 1 implementation and focused validations are complete, including the full native report-generation E2E. The complete backend test suite remains to be run after the fixes; the Stage 1 commit must wait for that suite to pass. MASM section splitting, `dev:extension:migration`, and SQLite indexing of `.asm`/`.inc` files are intentionally deferred under the user's scope instruction.

## Pause Update (2026-12-02 12:18 UTC)

The full backend suite was started with four build jobs and 16 CTest workers. At the user's explicit pause it had reached about 19 minutes and was still running RPC tests; no final CTest summary was available, so this run is incomplete and is not a pass. The `build.bat all --test` process tree was stopped after confirming its command line and process IDs. The complete backend suite must be rerun before Stage 1 can be committed. Focused checks completed before the pause are passing, including the PDB, tail-jump, source-breakpoint, generic source-file, runtime queue, callback-cast canonicalization, and full function-report E2E cases. The Stage 1 goal is paused at the user's request; MASM splitting and `.asm`/`.inc` indexing remain untouched.
