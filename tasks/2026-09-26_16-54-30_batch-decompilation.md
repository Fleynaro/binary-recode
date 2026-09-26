# Parallel Batch Decompilation

## Task Statement

Implement batched, multi-threaded function decompilation in the backend, with particular attention to `runtime/rpc`, shared mutable data, native decompiler mutexes, and race prevention. The main expected scenario is opening/analyzing a project and generating one `functions/*.cpp` source file per function; the implementation should substantially accelerate this path and be designed for projects with up to 100,000 functions. Add tests for the behavior and safety. Perform all work in a separate paired backend/frontend worktree created with the repository's required script.

## Execution Timeline

- 2026-09-26 16:54:30 UTC: Task started; recorded the user requirements and began creation of the required paired worktree.
- 2026-09-26 16:54 UTC: Created the `batch-decomp` backend/frontend worktree pair using `scripts/create_agent_worktree.bat`.
- 2026-09-26 17:00-17:25 UTC (approx.): Traced the `source/tree` startup request, the shared worker pool, provider reads, native identifier registries, and per-function RPC artifact caching.
- 2026-09-26 17:25-18:15 UTC (approx.): Implemented bounded parallel waves, streaming result consumption, project query/range indexes, cached analyzed P-code, shared-reader projection locking, and native shared-state isolation; added project/RPC tests.
- 2026-09-26 18:17 UTC: The focused project build and its integration test passed; began the RPC target build. The first RPC build attempt found malformed documentation text from escaped backslashes in a patch; the text was repaired and the RPC build was restarted.
- 2026-09-26 18:35-18:45 UTC (approx.): Passed RPC and native decompiler tests, read-only clang-tidy wrappers, and the final changed-file review; added module-local self-review addenda.
- 2026-09-26 18:51 UTC: `build.bat all` completed successfully; all 56 CTest targets passed in 355.64 seconds.
- 2026-09-26 19:49 UTC (approx.): During staged integration review, separated worker wakeups from queue-capacity notifications to avoid broadcast wakeups per dequeue; added a one-slot queue regression test and passed the focused runtime target.

## Implementation Details

- `ProjectFacade::decompile_batch` and `ProjectSession::decompile_batch` now schedule bounded waves sized to the worker pool, use lower-priority background jobs, wait for queue capacity without blocking a worker, drain each wave, and pass ordered result spans to a consumer before releasing their storage. This keeps outstanding tasks and temporary decompilation results bounded instead of queueing 100,000 jobs/results at once. See [`project_facade.cppm`](../runtime/api/project_facade.cppm) and [`project_session.cppm`](../runtime/project/project_session.cppm).
- The RPC `source_tree()` path now finds uncached functions, sends them through the batch facade, and materializes each completed wave into cached generated artifacts before writing files. Backend RPC state remains protected by the existing dispatch lock. Function/instruction ownership indexes avoid rescanning the whole project for each generated function. See [`backend_service.cppm`](../runtime/rpc/backend_service.cppm).
- Worker execution and producer-capacity waits now use separate condition variables, so releasing a queue slot does not wake every idle worker. A focused one-worker/one-slot test observes the blocked submitter and verifies that dequeue releases it; see [`worker_pool.cppm`](../runtime/workers/worker_pool.cppm) and [`runtime_tests.cppm`](../runtime/tests/runtime_tests.cppm).
- Native decompilation no longer holds a process-wide mutex around each function. Identifier registries use `call_once`, capability registration shares one `once_flag`, markup IDs and the grammar parser's active parse pointer are thread-local, project type descriptors are revision-indexed immutable snapshots, and the projection supports concurrent shared reads. Analyzed instructions' persisted P-code is reused before falling back to the shared Sleigh decoder. See [`marshal.cppm`](../services/decompiler/src/marshal.cppm), [`decompiler_impl.cppm`](../services/decompiler/src/decompiler_impl.cppm), [`interface_rendering.cppm`](../services/decompiler/src/interface_rendering.cppm), [`grammar.cppm`](../services/decompiler/src/grammar.cppm), and [`decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm).
- Added tests that verify bounded `2+2+1` decompilation waves, ordered and nonempty function results, function-body range queries, and equal source/header counts for the complete generated function tree. See [`project_tests.cppm`](../runtime/project/tests/project_tests.cppm) and [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).
- Added self-review addenda for each changed module/test directory: [`core/REVIEW_REPORT.md`](../core/REVIEW_REPORT.md), [`core/contracts/REVIEW_REPORT.md`](../core/contracts/REVIEW_REPORT.md), [`runtime/REVIEW_REPORT.md`](../runtime/REVIEW_REPORT.md), [`runtime/api/REVIEW_REPORT.md`](../runtime/api/REVIEW_REPORT.md), [`runtime/project/REVIEW_REPORT.md`](../runtime/project/REVIEW_REPORT.md), [`runtime/project/tests/REVIEW_REPORT.md`](../runtime/project/tests/REVIEW_REPORT.md), [`runtime/projections/REVIEW_REPORT.md`](../runtime/projections/REVIEW_REPORT.md), [`runtime/rpc/REVIEW_REPORT.md`](../runtime/rpc/REVIEW_REPORT.md), [`runtime/rpc/tests/REVIEW_REPORT.md`](../runtime/rpc/tests/REVIEW_REPORT.md), [`runtime/tests/REVIEW_REPORT.md`](../runtime/tests/REVIEW_REPORT.md), [`runtime/workers/REVIEW_REPORT.md`](../runtime/workers/REVIEW_REPORT.md), and [`services/decompiler/REVIEW_REPORT.md`](../services/decompiler/REVIEW_REPORT.md).

## Problems and Resolutions

- The first focused project build rejected an unavailable `DiagnosticCode::internal_error` enumerator in the new batch failure path. Replaced it with the existing `resource_unavailable` code; the subsequent project build and test passed.
- The first RPC build rejected worker-pool declarations after documentation-only patch text interpreted `\returns`/`\remarks` as carriage returns. Replaced these comments with plain English and inspected the declarations.
- The next RPC build found a second use of unavailable `DiagnosticCode::internal_error` in the RPC batch-range guard. Replaced it with `resource_unavailable`; the complete RPC integration suite then passed.
- The RPC compiler reported one `[[nodiscard]]` warning on the artifact-builder return; explicitly discarded the cached reference and verified a later no-test backend build was warning-free for changed files.
- The full build emitted three existing C4834 warnings from untouched `services/decompiler/tests/decompiler_tests.cppm` lines 52, 153, and 165. They do not affect build or test success.

## Validation

- Formatting: repository wrappers `format.bat core`, `format.bat runtime`, and `format.bat decompiler` were used. Runtime/decompiler formatting was rerun after final changes. The core-wide formatter's unrelated `core/contracts/bsim.cppm` and `core/events/symbol_events.cppm` line-ending-only changes were restored and are absent from the final status.
- `cmd.exe /d /c build.bat project`: run 3 times; the first compile failed on the unavailable diagnostic enum, and the next two focused builds/tests passed. Final `recode_project_tests` duration was 20.31 seconds.
- `cmd.exe /d /c build.bat rpc`: run 3 times; two compile attempts failed as documented above, then the full `recode_runtime_rpc_tests` CTest target passed in 261.19 seconds.
- `cmd.exe /d /c build.bat rpc --no-test`: passed after the final warning cleanup.
- `cmd.exe /d /c build.bat decompiler`: passed all 7 registered decompiler targets; total CTest time was 3.77 seconds.
- `cmd.exe /d /c build.bat all`: full build passed and all 56 CTest targets passed in 355.64 seconds.
- `cmd.exe /d /c build.bat runtime`: passed after separating producer/worker notifications and adding the saturated-capacity regression; `recode_runtime_tests` passed in 0.17 seconds (0.52 seconds total CTest).
- The full `build.bat all` pass preceded this final worker wakeup refinement; the focused runtime target validates the refinement. The integration procedure requires another full build on primary `main` after merge.
- `tidy.bat core --check`, `runtime --check`, `decompiler --check`, and `rpc --check`: each wrapper exited successfully; all changed sources are MSVC module consumers that the wrappers skipped, so 0 files were analyzed.
- `git diff --check`: passed with no whitespace errors; Git emitted only line-ending normalization notices for touched files.

## Performance and Process Reflection

- Total wall-clock duration was approximately 117 minutes 26 seconds, measured from the task-start environment timestamp (16:54:30 UTC) to final validation at 18:51:56 UTC. Estimated phase split: investigation 18 minutes; implementation/test edits 57 minutes; builds and formatting 27 minutes; waiting for long RPC/full-suite tests 9 minutes; report/review cleanup 6 minutes. Estimates are based on recorded checkpoints; CTest durations are exact.
- Validation command counts: project build 3 runs (1 compile failure, 2 passing); RPC full target 3 runs (2 compile failures, 1 passing); RPC no-test build 1 pass; decompiler target 1 pass; runtime target 1 pass after the final worker queue refinement; full all-target build/test 1 pass before that refinement; each of four tidy wrappers 1 run. The slow RPC suite ran once successfully after compile fixes (261.19 seconds); the full suite ran once (355.64 seconds); native decompiler tests took 3.77 seconds; focused project tests took 20.31 seconds; final runtime tests took 0.17 seconds.
- Time was spent fixing two compile-time enum mistakes, repairing malformed comment text caused by escaped backslashes in patch JSON, and rerunning the affected incremental targets. No dependency installation was needed; vcpkg packages were already present. The first fresh-worktree configure/module dependency scan and full all-target build were the largest setup costs.
- No coding worktree conflicts, rebases, or duplicated implementation occurred. One read-only explore subagent inspected captured build output; no parallel code agents were used.
- The narrow project/RPC/decompiler checks were run before the final full build to get fast feedback; the full `build.bat all` pass was still run as the final integration milestone. Clang-tidy could not analyze the changed `.cppm` module consumers; MSVC builds/tests are the available static/build validation.
- For a similar task, validate enum/API names before launching broad builds, avoid backslash-leading comment commands in JSON patch text, and add a lightweight concurrency observation or 100,000-function benchmark before claiming a numeric throughput improvement.

## Final Outcome

- Implemented bounded parallel source-tree decompilation, safe concurrent native state, p-code reuse, query indexes, queue backpressure/wakeup coverage, and module-local self-review reports. The pre-refinement full suite and final focused runtime tests pass; the integration command will run the final full suite on primary `main`. No quantitative pre/post speedup or synthetic 100,000-function benchmark was run; missing-P-code fallback still uses the shared Sleigh decoder lock.
