# Full Backend Test Rerun

## Task Statement

Run the complete backend test suite in the current materialized-global-initialization worktree. Fix any tests that fail, then rerun affected tests with focused test commands and record the results.

## Execution Timeline

- 2026-11-21 15:27:26 UTC - Began the validation task and created this report.
- 2026-11-21 ~15:35 UTC - Completed `build.bat all --test`: all 71 registered backend tests passed. No failing tests required fixes.
- 2026-11-21 ~15:36 UTC - Ran the global-initializer planner test filter through the source-materialization profile; it passed.
- 2026-11-21 ~15:41 UTC - Ran the filtered GZF migration integration test, including its `Ped` vtable symbol materialization assertions; it passed.
- 2026-11-21 15:41 UTC - Ran `git diff --check`; no whitespace errors were found.
- 2026-11-21 15:43 UTC - Ran `git diff --check HEAD` over staged and unstaged changes; no whitespace errors were found. Finalized this report.

## Implementation Details

This task validates the materialized global initialization changes. Since the full suite and focused reruns all passed, no product code was changed during this test pass. Focused coverage came from [`global_initializer_planner_tests.cppm`](../services/source_materialization/tests/global_initializer_planner_tests.cppm) and [`backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm). The RPC test `ProjectMigrationImportsTheGhidraGzfArchive` exercises a migrated project and verifies the `Ped` constructor source uses `__7Ped_engine_6B` rather than the numeric vtable address.

Existing implementation changes in the worktree were preserved. Test output is recorded in [`2026-11-21_15-27-26_backend-full-tests.log`](2026-11-21_15-27-26_backend-full-tests.log) and [`2026-11-21_15-27-26_backend-focused-rerun.log`](2026-11-21_15-27-26_backend-focused-rerun.log).

## Problems and Resolutions

No build or test failures occurred, so no fixes were needed. The focused GZF RPC scenario took 150.35 seconds of CTest time because it imports and exercises a full migrated project. The remaining filtered RPC shard entries skipped the selected test and completed successfully. One report patch attempt (under one second) failed to match because the report had no trailing newline and progress notes were appended on the final line. The report was then rewritten as a complete UTF-8 file; no source or test data was affected.

## Validation

- `CMAKE_BUILD_PARALLEL_LEVEL=4; CTEST_PARALLEL_LEVEL=4; .\build.bat all --test` - passed all 71 CTest tests. CTest time: 473.76 seconds; complete command time: 483.1 seconds. See [`2026-11-21_15-27-26_backend-full-tests.log`](2026-11-21_15-27-26_backend-full-tests.log).
- `.\build.bat source_materialization --test --gtest_filter=GlobalInitializerPlanner.*` - passed, 1/1 CTest target. CTest time: 0.19 seconds; complete command time: 12.9 seconds.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` - passed, 7/7 registered CTest entries. The selected RPC shard passed in 150.22 seconds; total CTest time: 150.35 seconds; complete command time: 168.5 seconds. See [`2026-11-21_15-27-26_backend-focused-rerun.log`](2026-11-21_15-27-26_backend-focused-rerun.log).
- `git diff --check` and `git diff --check HEAD` - both passed with no whitespace errors; the latter checks staged and unstaged changes. Git emitted line-ending normalization warnings for already-modified worktree files.

## Performance and Process Reflection

Total wall-clock duration was about 16 minutes 6 seconds (15:27:26-15:43:32 UTC). The three test/build commands ran once each and took 483.1, 12.9, and 168.5 seconds, respectively, for 664.5 seconds total. Their CTest portions took 473.76, 0.19, and 150.35 seconds. Remaining time - about 5 minutes 1 second, estimated by subtracting command durations from total wall time - went to reviewing logs and test scope, checking worktree status, and updating this report. Product-code editing took zero minutes; report and log updates were part of the remaining time. The full suite was run once at the validation milestone, followed by focused checks of the global initializer planner and GZF vtable path. No retries or test-failure debugging were needed. The report patch retry took under one second.

## Final Outcome

The full backend suite and both focused reruns passed. No tests failed, so no code fixes were necessary for this validation request. The implementation changes remain in the worktree, and this task added its execution report and test logs. No known test limitation remains for the requested validation.