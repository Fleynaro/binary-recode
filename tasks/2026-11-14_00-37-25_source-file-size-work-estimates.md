# Schedule Source Regeneration by Output Size

## Task Statement

Implement variable work estimates for generated-source-file regeneration using file size as the cost proxy, since generated entities differ substantially in size. Retain 50 as the hard maximum number of file tasks claimed in one worker batch. Keep estimation overhead very low, preserve durable task semantics, build and perform focused validation, and do not change unrelated frontend/UI behavior.

## Execution Timeline

- 2026-11-14 00:37:25 UTC: Started implementation after the user selected output file size as the estimate instead of entity count.
- 2026-11-14 00:39 UTC (approx.): Confirmed the queue's existing run-weight persistence and 50-unit selector; added metadata-only size weighting to all three file-task enqueue paths.
- 2026-11-14 00:40 UTC (approx.): First `rpc_compile` run exposed a designated-initializer order error; corrected the field order.
- 2026-11-14 00:42 UTC (approx.): Focused `rpc_compile` completed successfully; reviewed all enqueue paths and ran `git diff --check`.

## Implementation Details

Implemented the weight calculation in [project_session.cppm](../runtime/project/project_session.cppm). Before enqueuing each file task, the coordinator derives the generated file path from its `generated-source:` identity and calls `std::filesystem::file_size`; it never reads file contents. Each 64 KiB, rounded up, counts as one work unit, with a minimum of one. Missing files, invalid paths, and identities without the standard path prefix fall back to one unit. The calculation is repeated only for the current bounded file page (up to 500 entries).

The computed weight is copied to `TaskRequest.estimated_work_units`, which the existing queue persists on the task run and uses for weighted claim selection. Regeneration claims retain their 50 work-unit budget and now state a separate 50-task candidate/claim maximum explicitly. A file larger than the budget can still run by itself. Updated [task_queue README](../runtime/task_queue/README.md) with the weight scale and claim behavior. No persistent project schema or task identity change was needed.

## Problems and Resolutions

The first focused build failed after 14.2 seconds because C++ designated initializers must follow `TaskRequest` member declaration order; `estimated_work_units` was initially placed before `task_name`. Moved the initializer after `task_name`, then the RPC library build succeeded. No runtime blockers found. The initial estimate is a size proxy rather than a calibrated duration model; `64 KiB` is the chosen scale, so telemetry can later show whether 50 units gives an appropriate batch duration.

## Validation

- `.\build.bat rpc_compile` - first run failed after 14.2 seconds on the initializer-order compile error described above.
- `.\build.bat rpc_compile` - second run succeeded; about 59 seconds total, compiling and linking `recode_runtime_rpc` and its dependent runtime/project libraries.
- `git diff --check` - passed with no whitespace errors.
- Source search confirmed all three `make_regenerate_source_file_task_request` call sites supply the computed size weight. No tests were run.

## Performance and Process Reflection

Total wall-clock duration was about 6 minutes from 00:37:25 to 00:43:28 UTC. Investigation and implementation took about 4 minutes; focused build time was about 73 seconds across two invocations (14.2 seconds for the failed compile and 58.8 seconds for the successful build); report/diff review took the remainder. One compile retry was needed for the initializer-order error. The RPC library build was selected because the code change is in the runtime project and task queue, and it rebuilt those libraries and their direct dependents without running a full test suite. No tests were run because the user requested implementation, not a test run. No agent/worktree conflicts or setup delays occurred. Starting the first compile immediately after checking designated-initializer declaration order would avoid the one retry.

## Final Outcome

Regeneration work is now estimated from prior output-file size with negligible data-read overhead, while keeping both the weighted budget and hard task-count limit at 50. The implementation compiled and passed `git diff --check`. The exact 64 KiB-per-unit scale has not been calibrated against handler durations, and there is no test execution evidence in this task. The earlier design-only report now notes that its member-count recommendation was superseded by this implementation direction.
