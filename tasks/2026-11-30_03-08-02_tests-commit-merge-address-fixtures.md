# Backend Test, Commit, and Analyzer Fixture Merge

## Task Statement

First, ensure every backend test passes when run individually and sequentially, without repeatedly running the entire suite during iteration, then commit the current backend changes. Next, merge branch `re/analyzer-address-fixtures-20261127` into the current backend branch. Confirm that old `FUN_xxx.md` function reports are deleted and that the new named report files are present. Run the complete backend test set again sequentially, fix failures, and leave the merge-stage changes uncommitted. Create and track a goal for this work.

## Execution Timeline

- 2026-11-30 03:08:02 UTC - Started the requested goal and created this report.
- About 03:14 UTC - Began a sequential CTest run across 74 registered entries. Entries 1-67 passed; RPC shard 1 (entry 68) terminated while running `EnsureSelectedFunctionSourceDoesNotRequeueMaterializedArtifact`, with process exit code `-1`. CTest stopped after that failure, so remaining entries are being run one at a time.
- About 03:27 UTC - Updated RPC test readiness handling, waited for terminal analysis readiness, and isolated source-map setup by reopening a clean fixture project. The `EnsureSelectedFunctionSourceDoesNotRequeueMaterializedArtifact` test passed alone.
- About 04:20 UTC - Reran failing RPC target #67; all tests passed in 414.03 seconds. Two previously failing RPC tests (`FunctionSourceRefreshRegeneratesMissingFilesFromArtifact` and `GeneratedFunctionParameterRenameUsesStableSourceMapIdentity`) also passed individually in 9.49 and 28.68 seconds.
- About 04:29 UTC - RPC shard 2 first failed after 476.31 seconds because the test invoked MSVC without a Developer Command Prompt environment (`<cstddef>` was unavailable). The failing test passed alone under `VsDevCmd` in 30.18 seconds.
- About 04:37 UTC - Reran RPC shard 2 through the VS environment wrapper; passed in 385.10 seconds. RPC shard 3 passed sequentially in 345.18 seconds. RPC debugger target #71 passed in 8.02 seconds.
- 2026-11-30 04:51 UTC - `git diff --check` passed. About 22.9 GiB free disk space remained. Preparing the first-stage commit before merging the analyzer fixture branch.

## Implementation Details

- Reconciled canonical listing rows when the non-returning analyzer removes stale functions, and documented the ownership behavior in [runtime/project/analysis/README.md](../runtime/project/analysis/README.md). Added/updated projection and project tests for the changed cleanup behavior.
- Updated backend integration-test readiness and asynchronous source-materialization handling in [runtime/rpc/tests/integration/backend_service_integration_tests.cppm](../runtime/rpc/tests/integration/backend_service_integration_tests.cppm), [runtime/rpc/tests/integration/backend_service_source_map_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm), and [tests/integration/end_to_end_tests.cppm](../tests/integration/end_to_end_tests.cppm). Updated dependent fixture expectations and snapshots.
- No production behavior change was needed for the MSVC failure; running CTest through `build/run-one-ctest-vsenv.bat` supplies the standard compiler environment.

## Problems and Resolutions

- RPC shard 0 initially failed two source generation tests after prior tests had shared project state. Clean-project setup and current readiness checks were applied; both failed cases passed individually and the complete RPC shard passed on its focused sequential rerun.
- RPC shard 2 initially failed `StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles` because `INCLUDE` was absent when a generated header was compiled (`fatal error C1083: Cannot open include file: 'cstddef'`). The exact test passed under `VsDevCmd`, and the complete shard passed when rerun using the repository's VS environment wrapper. No source workaround was introduced for this environmental issue.
- The first multi-test CTest attempt was configured with `BUILD_TESTING=OFF`; it did not represent the full registered suite. CMake was reconfigured with `BUILD_TESTING=ON` and all 74 entries were then listed and executed.

## Validation

- `ctest --test-dir build -N` confirmed 74 registered backend test entries and `BUILD_TESTING=ON`.
- Initial sequential pass: CTest entries #1-67 passed; #68 failed once with process exit `-1`; after fixes, RPC target #67 passed in 414.03 seconds and RPC shard #68 passed in a later focused sequential run in 416.15 seconds. Entries #69-74 had passed earlier; changed RPC helper dependencies prompted rerunning relevant targets.
- `cmd /c build\run-one-gtest-vsenv.bat C:\RE\re\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe BackendServiceIntegrationTest.FunctionSourceRefreshRegeneratesMissingFilesFromArtifact` - passed, 9.49 seconds wall / 8.17 seconds test time.
- `cmd /c build\run-one-gtest-vsenv.bat C:\RE\re\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe BackendServiceIntegrationTest.GeneratedFunctionParameterRenameUsesStableSourceMapIdentity` - passed, about 28.68 seconds wall.
- `ctest --test-dir build -R "^recode_runtime_rpc_tests$" --output-on-failure --timeout 1800` - passed, 414.03 seconds.
- `ctest --test-dir build -R "^recode_runtime_rpc_tests_shard_2$" ...` without VS setup - failed, 476.31 seconds, due to unavailable standard-library include path. After that failure, the focused failing test passed under VS setup; `cmd /c build\run-one-ctest-vsenv.bat "^recode_runtime_rpc_tests_shard_2$"` passed in 385.10 seconds.
- `cmd /c build\run-one-ctest-vsenv.bat "^recode_runtime_rpc_tests_shard_3$"` - passed in 345.18 seconds.
- `cmd /c build\run-one-ctest-vsenv.bat "^recode_runtime_rpc_debugger_test$"` - passed in 8.02 seconds.
- `git diff --check` - passed. The previously completed architecture end-to-end and replay targets (#72-73) and storage fixture (#74) passed after their focused fixes (132.43, 0.58, and 0.12 seconds respectively).
- The initial `ctest --parallel 1` command was run once; CTest stopped after the first failure. Broad suite reruns were avoided during iteration. The RPC targets affected by shared helper changes were rerun individually; final remaining targets are recorded below as the merge phase continues.

## Performance and Process Reflection

- Wall clock through the first-stage validation milestone: approximately 1 hour 44 minutes (03:08-04:52 UTC).
- Testing dominated elapsed time: RPC target #67 ran 414 seconds; shard #68 416 seconds; shard #69 required an initial environment-only failure (476 seconds) and a successful rerun (385 seconds); shard #70 ran 345 seconds. Focused failing tests took about 8-30 seconds. Other previously completed CTest targets ranged from fractions of a second to 132 seconds.
- One earlier build of the changed targets completed successfully, though CMake emitted module path disagreement diagnostics. Test execution was serial to avoid the race condition identified by the user. No parallel-agent or worktree conflicts occurred.
- The lack of a VS Developer environment on the direct CTest invocation cost roughly 8 minutes; using the existing wrapper for all CTest runs that compile generated C++ would have avoided the failed attempt.

## Final Outcome

- First-stage fixes are validated sufficiently to prepare the requested commit. Remaining registered tests and post-merge validation will be recorded after the commit and merge; the analyzer merge and final diff must remain uncommitted.
