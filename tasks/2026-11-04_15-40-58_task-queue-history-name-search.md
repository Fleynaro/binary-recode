# Task Queue History Dialog and Generic Task Name Search

## Task Statement

Update the Task Queue component so run history opens in a dialog over the task queue and appears inside that dialog rather than below the task table. Show function names in task titles and make them searchable. Apply task-type and other filters in SQLite before pagination; keep task history paginated and do not download all tasks to filter in the browser. Store a generic task name when a task is created and search that name through the ordinary paginated task-list query. Do not make the name part of task identity or create a function-specific search stream. Add focused tests, run relevant checks, and launch the integrated ready profile from the paired frontend worktree.

## Execution Timeline

- 2026-11-04 15:40:58 UTC — Started in the paired worktree created for this task: backend `re` and frontend `re-vscode`. Created this report before investigation.
- Inspected Task Queue paging, the existing SQLite FTS5 trigram index, task admission call sites, RPC DTO validation, and the existing run-history UI.
- An initial implementation added a second function-metadata search stream. After the user clarified that task names are generic task properties written at creation, replaced that design with persisted `task_name`, one FTS search, one `afterTaskId` cursor, and no function-specific cursor/response fields.
- Added bounded function metadata lookups at task admission so newly created function tasks receive a readable name/address title. Re-enqueueing a deduplicated task refreshes its title without changing its stable task ID.
- Added SQLite, RPC, and frontend coverage; added an opt-in diagnostic for 200,000 task rows to measure indexed name-search latency and incremental sidecar size.
- Built runtime/RPC targets, ran focused tests and a 200,000-row diagnostic, then launched `pnpm run dev:extension:real:ready` successfully.
- 2026-11-04 17:13:22 UTC — Final report and diff checks completed; approximately 1 hour 32 minutes 24 seconds elapsed from task start, including multiple user follow-ups and setup/build waits.

## Implementation Details

- Added `task_name` to `runtime_tasks`, with an incremental schema migration to version 8. FTS insert/update triggers now index the generic task name alongside existing task metadata. The migration does not scan or rebuild all retained tasks during project open; legacy rows keep their existing FTS text until that task is requested again.
- Populated function task names from bounded, batched function metadata queries in the direct artifact path, project-wide coordinator, dependency fan-out, and mutation refresh paths. Coordinator names are generic (`Decompile all functions`, `Dependency fan-out: …`). Fallback names are supplied for callers without metadata. The title is excluded from the stable task hash.
- Simplified `taskQueue/list` to one SQLite-backed page and one keyset cursor. Status, kind, identity-prefix, and literal text filters remain in SQL before `LIMIT`; text search includes persisted task names through the existing trigram FTS table. Removed the function-name metadata stream and its cursor and response fields.
- Added required `taskName` to the task DTO and boundary validators. The UI renders the stored name, searches it through `taskQueue/list`, and retains function identity/address as supporting row metadata. Run history remains in a modal over the queue.
- Updated API documentation and tests. Relevant files: [sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm), [project_session.cppm](../runtime/project/project_session.cppm), [task_queue.cppm](../runtime/rpc/service/task_queue.cppm), [API.md](../runtime/rpc/API.md), [task_queue_runtime_tests.cppm](../runtime/tests/task_queue_runtime_tests.cppm), [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts), [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx), and [taskQueuePresentation.ts](../../re-vscode/webview/src/lib/taskQueuePresentation.ts).

## Problems and Resolutions

- **Two-stream function search was the wrong model.** It required merging unrelated cursors and tied generic task history to function metadata. Replaced it with one persisted, generic task name and the normal SQLite FTS/page contract.
- **An early RPC fixture request was invalid.** The test omitted required `requestId` values and used a search page limit above the endpoint’s maximum. Added request IDs and used a bounded limit; the focused RPC test then passed.
- **A broad CTest invocation ignored the requested Google Test filter.** `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.TaskQueueRpcExposesBoundedStatusAndHistory` started the registered RPC shards; it was stopped after about 154 seconds as the shards continued running unrelated tests and using high memory. Replaced it with direct execution of the filtered test binary.
- **The integrated ready launch reconfigured `build` with `BUILD_TESTING=OFF`.** A subsequent direct test-target build failed with `ninja: error: unknown target 'recode_runtime_tests'`. Reconfigured with `-DBUILD_TESTING=ON`, rebuilt the focused target, and ran the diagnostic successfully.
- **CMake emitted analyzer module-location disagreement diagnostics** during the runtime/RPC build; they were nonfatal and the build exited successfully. A malformed direct command also failed immediately because of shell quoting; rerunning through `cmd.exe /c` with the Visual Studio developer environment worked.
- **Legacy task-name limitation:** preexisting task rows receive a display fallback, but their old FTS entries are not backfilled during open. They become searchable by the persisted function title when that task is requested/re-enqueued and its FTS row is refreshed. Avoiding a project-open history scan preserves the bounded open path.

## Validation

- `pnpm build:contracts` — passed once (about 1.3 seconds).
- `pnpm --filter @recode/webview test -- tests/taskQueueViewer.test.tsx` — passed once, 8/8 tests (Vitest duration 2.88 seconds). Covers modal run history, SQL-request filters, and single-cursor task-name pagination.
- `pnpm --filter @recode/webview typecheck` — passed once (about 7.1 seconds).
- `pnpm --filter @recode/webview test -- tests/rpcClient.test.ts` — passed once, 28/28 tests (Vitest duration 1.16 seconds).
- `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts` — passed once, 26/26 tests (about 1.5 seconds total).
- `cmd.exe /c 'call "%ProgramFiles%\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64 && cmake --build build --target recode_runtime_tests recode_runtime_rpc_tests --parallel'` — passed once (about 115 seconds). CMake printed nonfatal module-location diagnostics.
- `RuntimeTaskQueue.TaskNameIsSearchableAndExcludedFromStableIdentity` — passed twice (first run 293 ms; final focused run 259 ms). Verifies persisted-name FTS updates and that renaming does not create a new task ID or run.
- `RuntimeTaskQueue.TaskHistorySearchUsesTheDurableTrigramIndexAcrossTheFullBacklog` — passed once in the final focused run (940 ms; 1,200-row history fixture).
- `BackendServiceIntegrationTest.TaskQueueRpcExposesBoundedStatusAndHistory` — passed twice (33 ms and 32 ms test-body duration).
- Opt-in diagnostic command, run three times while refining the fixture: `build\runtime\tests\recode_runtime_tests.exe --gtest_also_run_disabled_tests --gtest_filter=RuntimeTaskQueue.DISABLED_TaskNameSearchPlanningScaleDiagnostic`. Final run passed in 16.27 seconds on 200,000 synthetic task rows. Ten rare-name queries averaged 0.44 ms (maximum 1.06 ms); ten broad `Decompile function` searches averaged 621.8 ms (maximum 644.8 ms). `EXPLAIN QUERY PLAN` showed `SCAN search VIRTUAL TABLE INDEX 0:L0`, primary-key row lookups, and a temporary B-tree for descending order. Persisting representative long task names increased SQLite sidecar files by 76,689,408 bytes (about 77 MB, or 383 bytes per task). The diagnostic creates data through a SQLite recursive CTE and its scoped temporary directory is removed on exit.
- `pnpm run dev:extension:real:ready` — passed once (about 111 seconds); built contracts, webview, extension, and real backend, then started the ready VS Code Extension Development Host.
- `git diff --check` and `git diff --cached --check` — clean in both worktrees.
- After validation, the C: drive had about 11.9 GiB free. The opt-in diagnostic fixture was temporary; build outputs and the running ready-profile backend were retained for the worktree session.

## Performance and Process Reflection

- Total elapsed wall time was approximately 92 minutes 24 seconds. Exact hands-on investigation and editing time was not recorded; estimate about 66 minutes, including the design correction and tracing all admission paths. Build/test commands and diagnostics consumed about 8 minutes; the remaining time was setup, the aborted broad CTest run, and waits across the user-follow-up turns.
- Successful major builds: focused runtime/RPC build about 115 seconds; ready-profile full build and launch about 111 seconds; test-enabled reconfigure plus runtime-test build about 20 seconds; later focused test rebuilds about 9–10 seconds each. The test-enabled reconfigure was necessary only because the ready profile sets `BUILD_TESTING=OFF`.
- The 200,000-row diagnostic was run three times (5.55, 8.69, and 16.27 seconds) to add measured latency, query-plan, and disk-growth data. That repeated focused diagnostic was intentional; the final run includes both rare and broad searches. No full runtime suite was run.
- The broad CTest attempt cost about 154 seconds before interruption. Direct Google Test executable filters avoided repeating unrelated RPC shards. The focused RPC binary itself took about 1.6 seconds including setup.
- No parallel agents or worktree conflicts occurred. The task used the required paired backend/frontend worktree. A faster repeat would start with `BUILD_TESTING=ON` before the ready-profile launch or use a separate test build directory, then keep the first CTest command on the direct executable.
- Performance evidence covers the SQLite task-history query against a synthetic 200,000-row task backlog and the RPC against the repository fixture. It does not measure end-to-end RPC metadata enrichment on a real binary at the full 200,000-function baseline, nor process peak RAM. The query plan’s temporary ordering B-tree is retained as a consideration for very broad searches.

## Final Outcome

- Completed the run-history modal and generic persisted task-name search with one SQL-filtered, paginated task stream. Type/status filters execute in SQLite; the webview does not download the complete history for filtering.
- New and re-enqueued function tasks persist a readable function title and address; task names do not alter task identity. Fan-out and project-wide tasks also have generic names.
- Focused frontend, backend, RPC, large-backlog diagnostic, and integrated ready-profile checks passed.
- Existing task rows are not globally backfilled on project open. Their display fallback remains available; name search for those rows becomes available when they are re-enqueued and their FTS row is refreshed.
