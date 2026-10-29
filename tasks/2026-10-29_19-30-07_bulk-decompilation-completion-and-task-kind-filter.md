# Bulk Decompilation Completion and Task Kind Filtering

## Task Statement

Investigate and fix why the project-wide "decompile all internal functions" action can finish its queue work while the project still reports internal functions without current generated source. The user reports that after starting all-function decompilation, the status continues to say that 253 functions still require decompilation. Trace the coordinator, child-task lifecycle, source publication, and the indexed completeness query so the action reaches a truthful, complete state.

Add a task-kind filter to the Task Queue history table. It must distinguish what operation a task represents, such as decompiling one function, decompiling all internal functions, or another registered task kind. Keep filtering bounded and compatible with existing queue paging/search behavior.

After implementation, run the full backend test suite, fix failures, and rerun only the affected failing tests. The user attached a screenshot showing a Task Queue panel with Pending 0, Running 0, Retry Wait 0, Paused 0, Completed 357, Failed 0, Cancelled 0, Superseded 0, and a banner saying the backend is not ready. Its project section reports "253 of 356 internal functions still need current generated source" while offering "Restart decompilation." Treat the backend banner as a disconnected session state, distinct from the completion-count inconsistency.

## Execution Timeline

- **2026-10-29 19:30:07 UTC** - Started this follow-up in the main backend and frontend checkouts. Captured the screenshot state and began tracing indexed decompilation completeness and Task Queue filtering.
- **2026-10-29 19:34 UTC (approx.)** - Found the source-count defect: the status view was deriving missing generated source from dependency extraction coverage, where partial and unknown describe incomplete dependency indexing rather than missing .cpp/.h output.
- **2026-10-29 19:39 UTC (approx.)** - Added separate generated-source fingerprints and a source-ready count; connected readiness to successful source publication. Added task-kind filtering and a supporting SQLite index through the backend RPC and webview.
- **2026-10-29 19:43 UTC (approx.)** - The first focused runtime run compiled successfully but one publication fixture failed because it did not provide the claimed execution run ID. Updated the fixture and reran the focused runtime cases successfully.
- **2026-10-29 19:45-19:47 UTC (approx.)** - Ran the focused RPC integration test. Its CMake dyndep phase printed module-location disagreement diagnostics, then completed; all three selected CTest targets passed.
- **2026-10-29 19:47-19:49 UTC** - Task Queue webview tests passed. Initial TypeScript checking found stale built contracts; rebuilding contracts fixed the typecheck.
- **2026-10-29 ~19:50 UTC** - Ran the requested full backend suite once with `cmd /c build.bat all --test`. It took 548.91 seconds and failed in several targets: four runtime cases, five RPC cases, the stack test executable was unavailable after an invalid linker output, and an architecture report snapshot differed. As requested, subsequent validation was focused rather than repeating this expensive full run.
- **2026-10-29 ~20:00 UTC** - Focused runs isolated the runtime publication/queue lifecycle expectations and a global-rename fan-out regression. The runtime publication cases passed after fixture fixes; the stack target rebuilt and passed. The global-rename RPC case initially waited for a new run that never started.
- **2026-10-29 ~20:10 UTC** - Fixed task restart propagation for generated-source mutations. A global rename can change process-local source overlays without advancing project revision, so completed fan-out and child task identities previously deduplicated as already complete. Mutation-triggered fan-out now restarts terminal reusable tasks and carries the restart intent through dependent child pages. The focused rename test passed.
- **2026-10-29 ~20:15 UTC** - A snapshot rewrite attempt exposed that the architecture report fixture still expected `source/tree(generateAll)` to decompile the whole project. That RPC is now inventory/publication only; the report fixture now explicitly waits for indexing, starts the durable decompile-all coordinator, waits for its current run, and then reads the tree. Restored the broad rewrite output and changed only the one confirmed stale no-return snapshot.
- **2026-10-29 20:35-20:42 UTC** - The architecture report snapshot case and the full PE architecture pipeline case passed in focused runs. Task-kind RPC history filtering passed, frontend component tests passed 5/5, contracts and webview typecheck passed, and `pnpm run dev:extension:real:ready` built and launched the integrated VS Code extension host.
- **2026-10-29 20:42-20:43 UTC** - Rechecked the full-PE snapshot case and the runtime SQLite task-kind paging test after the final CMake mode switch; both passed. Confirmed the ready-mode VS Code host and backend are still running, and ran whitespace checks on the touched backend/test/snapshot files.

## Implementation Details

The completeness count had conflated dependency indexing with source materialization. dependency_backfill_functions.status describes whether dependency extraction is complete; it does not prove that current .cpp and .h files were published. The project status therefore reported 253 incomplete functions even though the queue had completed its generated-source work.

Added a source_fingerprint marker to the existing function registry and a source_ready_functions aggregate to the existing coverage row. Source tasks mark the matching fingerprint ready only after the output publisher confirms the files reached disk and the active run still owns the lease. SQLite triggers update the aggregate for affected registry rows; the RPC status path reads the singleton instead of scanning every function. Schema version 8 seeds existing ready markers from completed source-producing task rows.

The paged decompilation selector now uses source fingerprint freshness for ordinary runs and still selects all eligible functions for an explicit forced restart. This keeps dependency extraction coverage independent from whether source exists.

Added an optional exact taskKind filter to Task Queue history from the extension contract through the RPC facade and SQLite store. The list query applies it before descending keyset paging, and the new (queue_name, task_kind, task_id DESC) index supports kind-filtered history. The webview exposes All task types, Decompile function, Decompile all functions, and Dependency fan-out; the active kind is included in refresh, search, and page requests.

Fixed global-source mutation refresh behavior. A global rename can change process-local source overlays without advancing the project revision, so completed fan-out and child task identities previously deduplicated as already complete. Mutation-triggered fan-out now marks reusable terminal tasks for restart, serializes the intent in its payload, and applies it to dependent function tasks and continuations. The focused global-rename RPC scenario verifies dependent source refresh.

Updated the architecture report test to explicitly wait for function indexing, request `taskQueue/startDecompileAll`, wait for its current durable run, and then read `source/tree`. This keeps project-wide decompilation opt-in while ensuring the test requests all source artifacts before comparing reports. Verification found one stale oracle line: the decompiler correctly identifies `TerminateProcess` as noreturn and omits the unreachable `return;`, so that single snapshot was updated.

Relevant files: [dependency_index.cppm](../runtime/decompilation_index/dependency_index.cppm), [project_session.cppm](../runtime/project/project_session.cppm), [project_facade.cppm](../runtime/api/project_facade.cppm), [sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm), [task_queue.cppm](../runtime/rpc/service/task_queue.cppm), [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), [end_to_end_tests.cppm](../tests/integration/end_to_end_tests.cppm), [updated function snapshot](../tests/integration/reports/native-function-report-generation/FUN_140008D50.md), [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx), and [taskQueueViewer.test.tsx](../../re-vscode/webview/tests/taskQueueViewer.test.tsx).

## Problems and Resolutions

1. The initial focused runtime test failed in SourceArtifactRemainsRunningUntilOutputIsPublished with an artifact-generation identity validation error. The fixture used a stable task ID but omitted the active run_id required by the current publisher lease. Set the generated artifact's run ID from the claimed task run; the focused rerun passed.
2. The first webview typecheck failed because the workspace's built @recode/contracts output lagged its TypeScript source. Rebuilt contracts before typechecking again; the repeat passed.
3. The focused RPC build emitted CMake dyndep module-location disagreement diagnostics for analyzer modules while rebuilding a broad dependency graph. The build continued and exited successfully; all selected CTest targets passed. This was a build-system diagnostic, not a test or compile failure.
4. The first RPC-focused build hit the Windows `max` macro in a test helper using `std::max`; the helper was replaced with a direct comparison and the RPC tests were rerun. A later global-rename test waited for a task run that deduplication never created; terminal-task restart propagation fixed the cause.
5. The architecture report fixture still expected `source/tree(generateAll)` to materialize functions. The updated RPC only publishes shared files and inventory, so the first rewrite/verification attempt produced queued-source errors. The broad accidental snapshot rewrite was restored, the fixture was changed to use the durable decompile-all task, and the test then exposed one intended noreturn snapshot difference.
6. The updated report fixture initially failed to compile because a JSON numeric field needs an explicit `std::int64_t`; corrected that literal. The next run passed after updating the one stale noreturn snapshot.

## Validation

| Check | Command | Result |
|---|---|---|
| Focused runtime (first attempt) | cmd /c build.bat runtime --test --gtest_filter=RuntimeDependencyIndex.SourceArtifactRemainsRunningUntilOutputIsPublished:RuntimeTaskQueue.TaskHistoryPagesNewestFirstAndAppliesFilters | Build passed; source-publication test failed on missing fixture run_id. Approx. 21.8 s. |
| Focused runtime (after fixture fix) | Same command | Passed; 7.5 s. |
| Focused RPC integration | cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.TaskQueueRpcExposesBoundedStatusAndHistory | Passed, 3/3 selected CTest targets; approx. 90 s including broad recompile. |
| Runtime task-history type filter | `cmd /c build.bat runtime --test --gtest_filter=RuntimeTaskQueue.TaskHistoryPagesNewestFirstAndAppliesFilters` | Passed; 0.22 s test time and approx. 30 s total command/build time. |
| Task Queue RPC filter and mutation rerun | `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.TaskQueueRpcExposesBoundedStatusAndHistory:BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions` | Passed all 3 CTest entries; RPC target 7.29 s, approx. 102 s total including module rebuild. |
| Task Queue webview test | pnpm --filter @recode/webview test -- taskQueueViewer.test.tsx | Passed, 5/5 tests; 3.2 s command duration. |
| Webview typecheck (first attempt) | pnpm --filter @recode/webview typecheck | Failed because generated contracts package was stale; 5.6 s. |
| Contracts build and webview typecheck | pnpm build:contracts; pnpm --filter @recode/webview typecheck | Passed; 6.7 s total. |

The first requested full backend suite run did not pass cleanly. It reported failures in the following CTest targets/cases:

- Four runtime test cases around task generation/publication and durable task/run lifecycle.
- Five RPC integration cases, including generated-source publication and global-rename propagation.
- `analyzer_stack_tests` could not start because its executable was invalid/unavailable after a linker output error.
- One architecture snapshot comparison.

After fixes, all failures that could be identified from the full run were rerun through the narrowest affected checks. The full suite was deliberately not repeated; therefore this report does not claim a clean post-fix full-suite run. The focused checks below are the post-fix evidence.

| Check | Command | Result |
|---|---|---|
| Initial full backend suite | `cmd /c build.bat all --test` | Failed after 548.91 s with the targets listed above. This was the only full-suite run. |
| Runtime dependency-index lifecycle cases | `cmd /c build.bat runtime --test --gtest_filter=RuntimeDependencyIndex.SourceOutputAuthorizationSupersedesOlderGeneration:RuntimeDependencyIndex.RunningSuccessorFencesAndSupersedesTheOlderPublication:RuntimeDependencyIndex.SchemaVersionFiveAddsAutomaticAdmissionCount:RuntimeDependencyIndex.OlderTaskGenerationCannotReplaceNewerArtifactAndEdges` | Passed 4/4 focused cases; approx. 13.9 s including incremental build. |
| Runtime task-history kind filter | `cmd /c build.bat runtime --test --gtest_filter=RuntimeTaskQueue.TaskHistoryPagesNewestFirstAndAppliesFilters` | Passed; one CTest target, 0.22 s test time, approx. 30 s command/build time. |
| RPC task history and global rename | `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.TaskQueueRpcExposesBoundedStatusAndHistory:BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions` | Passed all 3 CTest entries; RPC test target 7.29 s, approx. 102 s total with module rebuild. |
| RPC rename regression before restart fix | `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions` | Failed once after waiting on a completed fan-out that had been deduplicated instead of restarted; approx. 180 s was spent in that failed test. Fixed by propagating `restart_if_terminal` through mutation fan-out. |
| RPC source/import and type scenarios | `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive:BackendServiceIntegrationTest.GeneratedCallerAndCalleeHeadersOmitUnknownCallingConvention:BackendServiceIntegrationTest.GeneratedLocalArrayMapsDimensionsAndAcceptsMultidimensionalPointerType:BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions:BackendServiceIntegrationTest.BitFieldPointerTypeRendersFixtureReadsAndWrites` | After a first compile correction, four of five passed; the remaining rename test passed in the later targeted rerun above. |
| Stack tests | `cmd /c build.bat stack --test` | Passed 1/1 after the full build had left the test executable invalid/unavailable; test time 0.25 s. |
| Exploratory report snapshot rewrite | `cmd /c build.bat integration --test --snapshot-mode=rewrite --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` | Failed semantically before the fixture fix and wrote queued-source error text into 356 generated snapshots. Restored the tracked snapshot directory; approx. 110 s. |
| Pre-fix report snapshot verification | `cmd /c build.bat integration --test --snapshot-mode=verify --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` | Failed across the reports on queued-source errors before the fixture fix; approx. 112 s. |
| Architecture function report generation | `cmd /c build.bat integration --test --snapshot-mode=verify --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` | Initial compile attempt failed on a JSON integer literal type (4.2 s); corrected. The first executable run then found one stale no-return snapshot. After updating that expected output, passed 1/1; final test 46.29 s. |
| Architecture full PE pipeline | `cmd /c build.bat integration --test --snapshot-mode=verify --gtest_filter=ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport` | Passed 1/1; 3.93 s test time, approx. 88 s total because the integration mode rebuilt its module graph. |
| Task Queue viewer tests | `pnpm --filter @recode/webview test -- taskQueueViewer.test.tsx` | Passed 5/5; 3.35 s. |
| Contracts and webview typecheck | `pnpm build:contracts`, then `pnpm --filter @recode/webview typecheck` | Passed; 1.45 s and 7.16 s respectively. |
| Integrated frontend launch | `pnpm run dev:extension:real:ready` from `C:\RE\re-vscode` | Succeeded; frontend build, real backend build, packaging, and VS Code Extension Development Host launch completed in approx. 139 s. |
| Whitespace check | `git diff --check -- <changed backend and snapshot files>` | Passed; only existing LF-to-CRLF notices were printed. |

One exploratory snapshot rewrite run produced queued-generation error text in generated reports because it ran before the test fixture had been updated. The tracked snapshot directory was restored immediately; after the fixture fix, verification mode found only the single legitimate no-return output change. No GTA 5 migration or E2E suite was run for this task.

## Performance and Process Reflection

At the last measured checkpoint, 2026-10-29 20:43:38 UTC, approximately 73 minutes 31 seconds had elapsed since task start. Recorded build/test/launch commands consumed roughly 28 minutes cumulatively; investigation, implementation, and reviewing output account for the remainder, but were not separately timed. The largest costs were the requested full backend run (548.91 s), wide RPC/integration rebuilds (about 90-102 s each), the integrated frontend build/launch (about 139 s), and repeated report checks (about 3.5 minutes before the fixture correction). No agent or worktree parallelism was used. Reconfiguring between `rpc`, `integration`, `runtime`, and `all` test modes triggered broad MSVC module rebuilds even when the selected GoogleTest case was narrow; keeping one CMake mode active through a validation batch would reduce repeat build time. Investigation/edit timings are estimates because they were not separately instrumented.

## Final Outcome

The source-readiness count now reflects successful generated-source publication instead of dependency-backfill coverage. Task Queue history can be filtered by exact task kind with bounded SQLite-backed paging. Global source mutations restart completed reusable fan-out/child tasks so dependent generated source is refreshed even when a process-local overlay does not increment project revision. The architecture report test follows the explicit task-queue decompilation workflow, and the one stale no-return snapshot is updated.

All observed full-suite failures were addressed and their affected cases/targets passed focused post-fix validation. The complete `build.bat all --test` command was not repeated after fixes, so a clean post-fix full-suite result is not claimed. Webview tests/typecheck passed, and the real ready-mode Extension Development Host is running from the frontend checkout. No GTA 5 migration or frontend E2E was run.
