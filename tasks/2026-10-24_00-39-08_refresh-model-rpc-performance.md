# Refresh Model RPC Performance Execution Report

## Task Statement

Start fixing the most important runtime performance issues in a separate paired backend/frontend worktree, beginning with `refresh_model`. Measure representative speed before changing code and again after each fix. Exercise the real extension/backend with `pnpm run dev:extension:real:ready`, call it through `runtime/rpc/rpc-agent.bat`, and inspect correlated Grafana spans. Add focused GoogleTests for consistency-sensitive paths, run focused checks, and compare the full backend test time. Commit every separately verified fix after its key tests pass. Keep the design simple, avoid excessive RAM use, and preserve consistency while replacing broad refreshes with targeted state updates.

## Execution Timeline

- 2026-10-24 00:39:08 UTC - Started the task, checked worktree instructions, and created this report.
- 2026-10-24 - Preserved the customized shared workspace and created paired worktrees with `scripts/create_agent_worktree.bat` on branches `re/refresh-model-rpc` and `re-vscode/refresh-model-rpc`.
- 2026-10-24 - Ran the baseline `cmd.exe /c build.bat all --test` before source changes. CTest total test time was 1,451.89 seconds (24:11.89); 62 of 64 CTest executables passed and 2 failed.
- 2026-10-24 - Ran `pnpm run dev:extension:real:ready`, checked the live backend through `rpc-agent.bat`, and measured the existing one-address `listing/data/setType` path. It took 1,685.059 ms; a compatibility materialization span took 1,424.435 ms for 11,285 instructions.
- 2026-10-24 - A second identical typed-data assignment failed during projection persistence. Reproduced the SQLite FTS5 failure with an isolated in-memory script, then added a minimal update/remove guard and regression coverage.
- 2026-10-24 - Focused runtime build/test passed. Committed the storage correctness fix as `9d558861` (`Fix FTS updates for non-string data objects`).
- 2026-10-24 - Removed `refresh_model(true)` from the typed-data setter, updated the Listing revision directly, and extended its RPC test. The first build attempt found a task-owned backend process holding DLLs; closing the test project and stopping only that process resolved the lock.
- 2026-10-24 - Focused RPC build/test passed. A fresh real-ready session verified that the setter and repeated setter both succeed, Listing version advances, typed fields remain visible, and the expensive materialization span is absent. Committed the performance fix as `fbcb7e4a` (`Avoid full model refresh for typed listing edits`).
- 2026-10-24 - Ran the post-change full `cmd.exe /c build.bat all --test`. CTest total test time was 841.07 seconds (14:01.07); 62 of 64 CTest executables passed and 2 failed.
- 2026-10-24 - Re-ran the new unrelated source-map failure in isolation. The focused RPC test timed out at 602.58 seconds while awaiting durable function decompilation, with the queued task reported as still available.
- 2026-10-24 02:23:40 UTC - Committed this completed execution report after final validation.

## Implementation Details

- All work remained in paired worktrees created with `scripts/create_agent_worktree.bat`. Backend branch: `re/refresh-model-rpc`; frontend branch: `re-vscode/refresh-model-rpc`.
- Baseline source tracing found the typed-data setter was the only runtime caller of `refresh_model(true)`. That helper clears and reloads cached functions, instructions, memory regions, and symbols; rebuilds function/instruction indexes and Listing rows; clears p-code cache state; and compatibility-materializes instructions. The user edit commits one `DataObject`. Listing range reads take a fresh SQLite query snapshot and resolve the typed row and its fields from the projection.
- [sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm) now applies the FTS delete subquery only when the existing data-object row meets the same `string_value` and non-empty text predicate used for FTS insertion. This covers both `DataObjectStateChanged` and `DataObjectRemoved` without changing indexed string behavior.
- [event_projection_runtime_tests.cppm](../runtime/tests/event_projection_runtime_tests.cppm) now updates and removes a non-string typed-data candidate, removes an indexed string candidate, verifies projected values, and checks full event-log replay.
- [backend_service.cppm](../runtime/rpc/backend_service.cppm) now updates `listing_state_.listing_version` from the committed revision after a typed-data edit. It does not rebuild unchanged code/symbol Listing indexes.
- [backend_service_query_tests.cppm](../runtime/rpc/tests/integration/backend_service_query_tests.cppm) now checks that the setter advances the Listing version, typed bytes and fields are still rendered, and the write does not create `projection.listing.compatibility_materialize`.
- The performance change adds no cache or retained RAM working set. Listing typed-data decoration continues to use the existing live SQLite query path.

## Problems and Resolutions

- Baseline `recode_runtime_rpc_tests` had 4 failures: `RuntimePatchPdbDebuggingCrossesTheInjectedModuleBoundary`, `GeneratedTypeDependenciesUseRootRelativePaths` (601.013-second timeout), `SparseModeInstructionMappingsUseExactOperationStatementOwners`, and `BitFieldPointerTypeRendersFixtureReadsAndWrites`. Baseline `architecture_end_to_end_tests` also failed `NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` because a generated report differed from its snapshot at line 56.
- The baseline real-ready project's repeated typed-data write returned `database disk image is malformed` after event history committed but projection persistence failed. Independent `PRAGMA quick_check` returned `ok` on both database files. An isolated in-memory repro identified unconditional external-content FTS deletion for non-string rows that were never indexed. The conditional delete and regression GTest passed, and repeated real RPC writes then succeeded.
- The first focused RPC build failed before compilation because the baseline backend held `abseil_dll.dll` open (`Access is denied`). The project was closed over RPC, then only the task-owned backend PID was stopped; the retry passed.
- The first new-session `listing/info` request omitted `imageId` and correctly returned `-32602`; the subsequent request used the image ID from `project/status`.
- A one-off JavaScript timing helper called unavailable `btoa` and failed before sending an RPC. Switched to `rpc-agent.bat call-file` with UTF-8 JSON files.
- In the post-change full suite, the same two CTest executables failed. The RPC executable had 3 failed GTests: the baseline PDB and bit-field failures remained, and `DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource` failed while looking up a generated structure-field source-map occurrence. The previously timing-out `GeneratedTypeDependenciesUseRootRelativePaths` completed in 2.530 seconds, and the baseline sparse-instruction failure did not recur. The architecture report snapshot failure remained.
- The isolated retry of `DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource` did not reach the source-map assertion: it timed out after 600.876 seconds waiting for durable function decompilation. This is a separate flaky/blocked test path; it does not call the changed `listing/data/setType` RPC, and the changed setter integration test passed both focused and full-suite runs.
- The raw baseline full-suite console log is not present in the worktree. The measured baseline CTest result and individual failures were recorded from the original command output in this report. The complete post-change console log is [after-full-backend-tests.log](after-full-backend-tests.log).

## Validation

- Baseline full suite: `cmd.exe /c build.bat all --test`; clean build completed 1,977 Ninja steps. CTest: 64 executables, 62 passed, 2 failed, 1,451.89 seconds total test time. The exact clean-build wall duration was not separately captured.
- Baseline real RPC on the 70,969-row test image: successful setter trace `69cc0b63152c102056a87925eead5987`, operation `op_a821ae8595de4849b79af4c55659ffff`. Tempo showed RPC duration 1,685.059 ms, setter span 1,683.989 ms, compatibility materialization 1,424.435 ms / 11,285 instructions, projection commit 115.085 ms, event append 0.851 ms, and SQLite persist batch about 4.246 ms.
- The second baseline setter failed: trace `73b051f0a01aa9f93a4dd573a1d8567f`, operation `op_93504a4534a04b369c432217080b7b2b`. History advanced to revision 1947 while the projection remained at 1946. This failure is not used as a latency sample.
- FTS correctness check: `cmd.exe /c build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.TypedDataCandidatesPersistPageAndReplayRemovalTombstones` passed. The GTest took 1.29 seconds; total CTest time was 2.14 seconds. The command took about 108 seconds, estimated from tool waits.
- Focused performance check: `cmd.exe /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingChangeTypePersistsAndDecoratesMappedHeaderData` passed. The RPC CTest target took 15.18 seconds; three selected/associated CTest entries took 15.59 seconds total. The build command took about 136 seconds, estimated from tool waits.
- Full-suite execution also passed `ListingChangeTypePersistsAndDecoratesMappedHeaderData` in 1.963 seconds. It passed the existing typed-data field and byte rendering checks, checked version advancement, and found no compatibility materialization span.
- Post-change real-ready first setter: trace `da03fdd4d04a457e7892fe8dac3a177c`, operation `op_771b8c346f9d46319e34f10731c5ba54`. Tempo `rpc.server` was 95.7605 ms, setter span 95.5679 ms, and there was no `projection.listing.compatibility_materialize` span. The setter was 17.6 times faster, or 94.3% lower latency, than the baseline setter.
- Post-change repeated setter: trace `a013393385f48395c7ba4ec87428d563`, operation `op_ccc9e9057c27496f8e900ec7d960a6ee`. It succeeded in 120.9951 ms and also had no compatibility materialization.
- Post-change live reads returned Listing version 1947 and the typed root at `0x140000000`, its two `uint32_t` fields, original image bytes, and covered continuation bytes. The same fresh project reported 70,969 rows and 11,285 instructions in the earlier baseline materialization span.
- Grafana Loki confirmed the new backend started with global TRACE level and component overrides sourced from `dotenv`.
- Post-change full suite: `cmd.exe /c build.bat all --test`; CTest: 64 executables, 62 passed, 2 failed, 841.07 seconds total test time (14:01.07). This is 610.82 seconds (10:10.82), or 42.1%, below the baseline CTest time. The RPC executable took 835.01 seconds and reported 191 passed / 3 failed GTests. Most of the wall-time difference is explained by `GeneratedTypeDependenciesUseRootRelativePaths` completing in 2.530 seconds instead of timing out after 601.013 seconds, a 598.483-second difference. That test does not establish that the `refresh_model` fix caused the suite-wide time reduction; the focused setter benchmark is the direct performance evidence.
- Focused retry of the unrelated source-map case: `cmd.exe /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource`. It timed out after 602.75 seconds total CTest time; the GTest reported 600.876 seconds waiting for durable function decompilation. This failed validation is not hidden or treated as a pass.
- `git diff --check` passed before both implementation commits. Final commits: `9d558861` and `fbcb7e4a`.

## Performance and Process Reflection

- Elapsed wall time at the final report update: 1 hour 44 minutes 32 seconds (from 00:39:08 UTC to 02:23:40 UTC).
- Long validation durations: baseline full CTest 24:11.89; post-change full CTest 14:01.07; isolated source-map retry 10:02.75 before CTest timeout. The full `build.bat all --test` command's build phase duration was not separately captured.
- Focused runtime build/test took about 108 seconds, focused RPC build/test about 136 seconds, and the second `dev:extension:real:ready` run about 2 minutes; estimates are based on recorded tool waits. Toolchain changes between the standalone build prompt and extension launcher caused broad module recompilation.
- Investigation covered call-site tracing, the live RPC comparison, Grafana Tempo/Loki inspection, and an isolated in-memory SQLite repro. Code edits were limited to two source files and two tests; no cache or broader refresh framework was introduced.
- The task-owned backend initially blocked DLL replacement until its project was closed and process stopped. Full CTest was run without that backend to avoid file locks and CPU contention. No agent, branch, or worktree conflicts occurred.
- Long tests required periodic waits because the command tool only returns control in bounded intervals. Full output was retained in one post-change log rather than repeatedly printing build/test noise. To reduce future iteration time, keep one MSVC toolchain active across wrappers and capture baseline CTest output to a file at the start.

## Final Outcome

- Completed and separately committed: the FTS update/remove correctness fix (`9d558861`) and the `listing/data/setType` targeted revision update (`fbcb7e4a`).
- Direct setter performance improved from 1,685.059 ms to 95.7605 ms on the same 70,969-row fixture, with fresh typed Listing output and repeat writes verified through real RPC. No additional retained RAM was introduced.
- Full CTest time was 10:10.82 lower in the post run, but nearly all of that difference matches one previously timed-out unrelated decompilation test completing normally; do not attribute the full-suite delta to this fix.
- The full suite remains non-green with the same two failing CTest executables. The changed focused RPC test passes; one independent source-map integration test is nondeterministic and timed out in isolation. Existing PDB, bit-field, and architecture snapshot failures remain to be addressed separately.
- This task addressed the highest-priority `refresh_model` setter path and the projection write bug found during its baseline. Other runtime RPC optimizations remain follow-up work; the next item should be selected from the earlier RPC audit and validated with the same before/after evidence.

