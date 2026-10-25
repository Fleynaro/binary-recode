# Full Backend Test Run and Focused Repairs

## Task Statement

Run the full backend test suite in the dedicated RPC performance audit worktree. Investigate and fix any failing tests. Run the full suite only once; after the initial run, validate repairs with focused tests for the affected behavior. Keep the existing low-RAM and simple, safe implementation constraints in mind.

## Execution Timeline

- 2026-10-25 09:31 UTC - Started the requested full backend test run in the dedicated backend worktree and confirmed `build.bat all --test` is the full build-and-test workflow.
- 2026-10-25 09:31-09:46 UTC (approximately) - Ran `build.bat all --test` with `CMAKE_BUILD_PARALLEL_LEVEL=4` and `CTEST_PARALLEL_LEVEL=2`. CMake enabled tests; Ninja compiled and linked the complete target graph, which regenerated to 1,032 steps after module dependency scanning. The build completed despite nonfatal CMake module-location diagnostics and compiler warnings.
- 2026-10-25 09:46-10:10 UTC - The single full CTest run executed 65 tests with two workers. It finished with 64 passing tests and one failure in `architecture_end_to_end_tests`; `recode_runtime_rpc_tests` passed after 1,431.41 seconds.
- 2026-10-25 10:10-10:12 UTC - Re-ran only `NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` through CTest with `GTEST_FILTER`; it passed in 61.49 seconds. Source inspection identified that the background source-tree observer reported completion before its final manifest refresh.
- 2026-10-25 10:16 UTC - Changed source-generation status and finalization ordering so the observer stays active until the final inventory and manifest refresh finishes.
- 2026-10-25 10:16-10:18 UTC - The first incremental `build.bat all` attempt failed when `debugger_worker_main.cpp` compiled before the `recode.runtime.storage.projection` BMI was available. Re-running the incremental build succeeded after Ninja had generated the BMI.
- 2026-10-25 10:18-10:21 UTC - Ran `build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles`; the production code and integration target built, and the focused test passed in 54.77 seconds.
- 2026-10-25 10:22-10:24 UTC - Added a regression assertion that generation status `complete` implies the final manifest already exists. Re-ran the same filtered integration target; the case passed in 56.11 seconds.
- 2026-10-25 10:25 UTC - Final `git diff --check` passed; completed the execution report.

## Implementation Details

The background source-tree observer previously set `generation_pending=false`, `generation_complete=true`, and `generation_worker_running=false` before performing its final `source_tree(true)` refresh. A caller polling `source/tree/status` could observe `complete` and start a second `source/tree` refresh while the observer was publishing `.function-generation.json` through the same `.tmp` path. The full run failed while opening that temporary file.

Updated [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) so ordinary source-tree requests defer function materialization while the observer owns finalization. The observer now refreshes the final inventory and manifest first, then publishes the completed status. This preserves the asynchronous generation contract and avoids concurrent manifest publication by the waiting caller. Added a regression assertion in [end_to_end_tests.cppm](../tests/integration/end_to_end_tests.cppm) requiring the final manifest to exist whenever generation is reported complete.

The backend worktree is the backend half of the paired checkout; the sibling frontend checkout is `C:\RE\wt\rpc-performance-audit\re-vscode`.

## Problems and Resolutions

- `NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` failed once in the full run with `Unable to write generated source: ...\\recode\\.function-generation.json`. The C: temporary drive had about 64 GB free. The focused pre-fix reproduction passed, confirming that the failure was intermittent. The root cause was a completion-state race: the observer reported completion before its final manifest refresh, allowing the waiting caller to publish the same manifest concurrently. The source-state ordering and finalization behavior were corrected, and the filtered case passed twice after the fix.
- The full `recode_runtime_rpc_tests` executable ran for 1,431.41 seconds, much longer than its recorded CTest cost estimate. It remained CPU-active and passed within its 1,800-second timeout. At peak it used about 1.8 GB of working set while the machine still had about 13.3 GB free. No process was interrupted.
- The build emitted nonfatal CMake module-location diagnostics for analyzer modules and normal compiler warnings; all targets in the initial full build linked successfully.
- The first post-fix incremental `build.bat all` failed after about 86 seconds with C++ compiler error C2230: `debugger_worker_main.cpp` could not find `recode.runtime.storage.projection`. The module BMI was generated in a later Ninja step. A second incremental build completed in about 42 seconds once the dependency artifact existed. This was a build-order/environment failure, not a source compile error.

## Validation

- `build.bat all --test` - full initial build and CTest run completed; 64/65 tests passed, with the one failure listed above. CTest total test time was 1,438.92 seconds. This command will not be repeated.
- `ctest --test-dir build -R '^architecture_end_to_end_tests$' --output-on-failure` with `GTEST_FILTER=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` - pre-fix focused reproduction passed (1/1; CTest duration 61.98 seconds and GoogleTest case duration 61.49 seconds).
- `build.bat all` - first incremental build failed with the missing BMI ordering issue described above; the second incremental build completed successfully. Neither command ran tests.
- `build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` - post-fix focused validation passed twice (1/1, GoogleTest durations 54.77 and 56.11 seconds). The second run included the new final-manifest assertion. The last CTest output is in [LastTest.log](../build/Testing/Temporary/LastTest.log).
- `git diff --check` - passed.

## Performance and Process Reflection

- Task start: 2026-10-25 09:31 UTC. Elapsed wall time at completion is approximately 54 minutes.
- The full build and suite were run once. Build time was about 15 minutes, estimated from the command start and CTest process start; CTest took exactly 1,438.92 seconds. The two-worker setting bounded ordinary parallelism, but one runtime RPC executable still took 1,431.41 seconds and peaked around 1.8 GB working set. No full-suite rerun is planned.
- One pre-fix focused reproduction took 61.98 seconds wall time (one case, 61.49 seconds in GoogleTest). The initial failure log contained 89,100 sampled OpenTelemetry warning occurrences; the focused pass also showed many exporter warnings. These warnings did not reproduce the file-publication failure and were not changed as part of this repair.
- Post-fix validation ran the same one-case integration test twice: 54.77 seconds and 56.11 seconds for the GoogleTest case. The first incremental build attempt cost about 86 seconds and failed on the module BMI ordering issue; its retry took about 42 seconds. CMake regenerated targets during the first integration build/test, which took about 144 seconds total; after adding the assertion, the incremental filtered build/test command took about 61 seconds.
- Most elapsed time was spent waiting for the explicitly requested full suite and its single long runtime RPC executable. Investigation and editing took about 10 minutes in total. There were no worktree conflicts, rebases, blocked files, or duplicated work.

## Final Outcome

The initial full backend suite ran once and completed with 64/65 tests passing. The single intermittent source-tree manifest failure was traced to a premature completion state and fixed. The affected case passed twice after the fix, including an assertion that the manifest exists before completion is reported. No full-suite rerun was made. The unrelated long runtime RPC suite passed within its configured timeout. The C++ module BMI ordering issue cleared on the incremental build retry. Remaining observation: the test emits a high count of OpenTelemetry SDK exporter warnings, but that did not reproduce the failed manifest publication and was outside this test-repair change.
