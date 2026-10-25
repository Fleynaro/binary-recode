# Task Execution Report: Publish Generated Source During Decompilation Tasks

## Task Statement

Change durable decompilation queue work so a completed decompilation task saves its generated source result both to the existing project-local `runtime.sqlite` artifact store and to generated source files on disk. Source-file publication must be part of the task's completion lifecycle so `.cpp` and `.h` files do not continue appearing or updating after the queue reports all corresponding tasks complete. Work in the primary `main` checkout.

## Execution Timeline

- 2026-10-22 11:11:03 UTC: Started tracing durable decompilation, artifact persistence, generated-source publication, and task completion.
- Investigation found that durable tasks previously completed after persisting artifacts/dependencies in SQLite, while a separate source-generation worker later wrote per-function `.cpp` and `.h` files.
- Changed source-output tasks to persist the artifact first, keep the durable task `running`, write both generated files through the source RPC layer, and only then commit `completed`. Artifact-only dependency backfill remains file-free and honors the existing automatic-generation limit.
- Found and removed another late-write path in `GeneratedSourceTreeService`: cached function artifacts could be written to disk outside the task lifecycle. The tree now inventories per-function files and reports them materialized only when the source-output task has published a complete file pair.
- Added SQLite queue/index tests for the running-to-completed transition and for superseding stale source-output work when a newer function generation is queued.
- 2026-10-22 11:42 UTC (approx.): First focused runtime-test compilation exposed an incorrect assumption about `read_task()` returning an optional. Corrected the test to use the `Result<TaskRecord>` contract.
- 2026-10-22 11:42 UTC (approx.): Focused source-output runtime tests passed; the full runtime test target passed.
- 2026-10-22 11:50 UTC (approx.): The complete selected RPC test mode finished successfully, including its long backend integration executable.
- 2026-10-22 11:51 UTC (approx.): Rebuilt the RPC target after removing tree-inventory file writes and passed the focused generated-source integration test.
- 2026-10-22 11:56 UTC (approx.): Re-ran the full runtime test executable after the final code change; 143 tests passed and two process-isolation cases were intentionally skipped.

## Implementation Details

- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm): opted-in source-output tasks reuse a current SQLite artifact or run native decompilation, keep their queue lease while the source publisher writes files, and mark completion only after the output callback succeeds. Output result keys remain bounded and task payload options are versioned.
- [`runtime/decompilation_index/dependency_index.cppm`](../runtime/decompilation_index/dependency_index.cppm): added lease/generation-fenced artifact persistence that leaves source-output tasks running, output authorization, and completion after file publication. Ordinary publication still atomically stores artifact rows and completes artifact-only tasks.
- [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm) and [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm): registered the backend-owned source publisher, wrote per-function `.cpp`/`.h` files inside the running task lifecycle, and routed targeted refresh and background source generation through source-output tasks.
- [`runtime/rpc/service/source/tree.cppm`](../runtime/rpc/service/source/tree.cppm): removed cached-artifact file writes from tree inventory; verifies both files exist before reporting a function pair as materialized.
- [`runtime/api/project_facade.cppm`](../runtime/api/project_facade.cppm): exposes the optional source-output task behavior through the project facade.
- [`runtime/tests/decompilation_index_runtime_tests.cppm`](../runtime/tests/decompilation_index_runtime_tests.cppm): added state-transition and stale-generation authorization tests.
- Updated [`runtime/decompilation_index/README.md`](../runtime/decompilation_index/README.md) and [`runtime/rpc/service/source/README.md`](../runtime/rpc/service/source/README.md) to document task-owned function-file publication. Type/global headers and the source-tree manifest remain tree-level outputs.

## Problems and Resolutions

- The original split lifecycle allowed queue completion to precede per-function disk writes. Source-output tasks now remain `running` through both file writes, and write failures return an error to the durable dispatcher for retry.
- Cached artifacts could still be written later by source-tree inventory. Removed those direct function-file writes; the inventory now queues missing output work and reports pending files until they exist.
- An initial runtime test compile failed because `read_task()` returns `Result<TaskRecord>`, not an optional record. Updated test assertions to inspect the contained record directly.
- A PowerShell line-normalization attempt used `Set-Content -NoNewline` and temporarily concatenated the modified `dependency_index.cppm` lines. The file had no pre-existing user edits; it was restored from the clean `HEAD` version and the patch was reapplied. `git diff --check` subsequently passed.
- The RPC build emitted a CMake module-IFC location disagreement for two analyzer modules during regeneration. Ninja continued compiling and linking, and both the full selected RPC test mode and the later focused integration run passed.

## Validation

- `.\\build.bat rpc`: production RPC/backend build completed successfully (estimated duration: about 1 minute 55 seconds, including CMake regeneration).
- `.\\build.bat runtime --test --gtest_filter=RuntimeDependencyIndex.SourceArtifactRemainsRunningUntilOutputIsPublished:RuntimeDependencyIndex.SourceOutputAuthorizationSupersedesOlderGeneration`: passed twice after the test fix, with 2 focused GoogleTest cases; the latest focused run took about 11.6 seconds.
- An earlier focused runtime build failed to compile because the new test treated `read_task()` as an optional instead of `Result<TaskRecord>`; the failed attempt took about 40 seconds and was corrected before subsequent checks.
- `.\\build.bat runtime --test`: passed twice. The latest run completed 1/1 CTest entry, with 145 GoogleTests: 143 passed and 2 process-isolation tests skipped; the CTest duration was 23.22 seconds.
- `.\\build.bat project --test`: passed 1/1 CTest entry (`recode_project_tests`) in 15.37 seconds, covering project startup and deferred task-dispatch configuration.
- `.\\build.bat rpc --test`: passed all 3/3 selected CTest entries. The long `recode_runtime_rpc_tests` executable took 979.99 seconds; total CTest time was 980.68 seconds.
- `.\\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes`: after the final source-tree changes, passed the focused generated-source integration test; selected CTest entries completed 3/3 in 27.04 seconds, including a 26-second integration executable.
- `git diff --check`: passed during patch recovery and again during final review. The final diff contains no whitespace errors.

## Performance and Process Reflection

- Total wall-clock time at final review: approximately 46 minutes 57 seconds from report creation to final diff review.
- Approximate active editing/investigation time: 24 to 27 minutes; build/test waiting: about 18 to 21 minutes. These are estimates from command durations and observed session time; editing and investigation were not separately instrumented.
- Validation command counts: `build.bat rpc` once; full selected `build.bat rpc --test` once; focused RPC integration command once; `build.bat project --test` once; full `build.bat runtime --test` twice; focused runtime command twice (one initial compile failure, then passes); `git diff --check` at least three times.
- The full selected RPC test run took about 16 minutes 21 seconds and was run once because it covers the durable RPC queue and source integration end to end. Faster focused runtime and project runs were used for iteration; final checks also included the full runtime executable and a targeted RPC integration rerun after the last source-tree edit.
- No agents were spawned. Work remained in the primary `main` checkout. An independent CTest process was observed in a separate pre-existing worktree and was left untouched; it uses a distinct build directory.
- The line-ending mistake added avoidable recovery work. A safer workflow would use `apply_patch` for whitespace edits and inspect the edited file immediately before launching another build.

## Final Outcome

The task is complete in the primary `main` checkout. Per-function `.cpp`/`.h` output is now owned by durable source-output tasks: artifact and dependency rows are persisted to `runtime.sqlite`, the task stays `running` while files are written, and its result becomes `completed` only after both paths are published. Cached artifacts with missing files use the same output task without repeating native decompilation. Tree inventory no longer writes function files outside the queue lifecycle. Artifact-only dependency backfill remains separate and continues to honor the project-wide source-generation limit; type/global headers and the source-tree manifest remain tree-level outputs. Focused and broader backend validations passed as recorded above. No backend/frontend commits were created because this task did not request committing changes.
