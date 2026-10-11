# Run the Full Backend Test Suite

## Task Statement

Run the complete ReCode backend build and test suite in the current isolated worktree. If any tests fail, investigate each failure, implement the required fixes, and rerun focused checks followed by the full suite until it passes. Record failures, fixes, and validation results. The user explicitly authorized this full backend test run.

## Execution Timeline

- 2026-10-11 09:25:34 UTC - Started the task and confirmed the backend worktree was clean at commit `336d78d8`.
- 2026-10-11 09:25-09:33 UTC (approx.) - Ran `build.bat all --test`. All targets compiled; default parallel CTest reported 56/59 passing in 113.07 seconds.
- 2026-10-11 09:37-09:42 UTC (approx.) - Inspected the failed tests and generated report, then reran the full CTest suite serially. Architecture integration passed; project and RPC tests still failed.
- 2026-10-11 09:42-09:45 UTC (approx.) - Reproduced the project failure alone, added a quiescence wait after candidate decompilations, rebuilt the project test target, and verified the focused test passes.
- 2026-10-11 09:45-10:10 UTC (approx.) - Isolated the RPC failures. Corrected the PDB integration scenario to load the adjacent portable PDB explicitly, and fixed global function search to accept namespace-qualified function names while preserving the canonical basename in returned results. The focused PDB test passes.

## Implementation Details

The first full run's architecture golden report mismatch was caused by a `bad allocation` recovery failure in `mutual_alpha` under parallel load; the complete architecture test passed in the serial run, so its golden was not changed.

`ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` captured an expected revision while candidate completion had queued a native delta publication. The test now waits for project analysis quiescence after both candidate decompilations and before capturing the revision. This preserves the optimistic-concurrency contract while making the scenario deterministic. See [`project_tests.cppm`](../runtime/project/tests/project_tests.cppm).

The PDB name integration test had two setup/behavior problems: it used the compact fixture without requesting the sidecar PDB analyzer, and RPC function search only matched the basename even though PDB namespace and function name are stored separately. The test now selects the expanded fixture, opens without claiming analysis is complete, invokes registered portable-PDB analyzers with the adjacent PDB path, derives global addresses from that fixture, and verifies `engine::Entity::update` can be found while retaining result name `update`. Search now matches both basename and namespace-qualified spelling. See [`search.cppm`](../runtime/rpc/service/search.cppm) and [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).

The imported-tail wrapper report still emits a jumptable warning and an indirect call through the import slot instead of `FlsGetValue(param_1)`. The all-reports generation integration test also segfaulted during the full RPC target run. These two symptoms remain under investigation.

The task report is the only other change. The initial full suite and serial full-suite logs are in [`LastTest.log`](../build/Testing/Temporary/LastTest.log).

## Problems and Resolutions

- Parallel full CTest initially failed the end-to-end golden report because `mutual_alpha` fell back after `bad allocation`; serial execution passed that test. This points to resource contention and did not require a source or baseline change.
- The project test repeatedly lost an optimistic revision race (`expected 348/349, current 349/350`). Waiting for the automatically queued native delta work before the test's expected-revision publication resolves the race; the focused rerun passed.
- The RPC test process segfaulted in the full suite and failed when isolated. The isolated run reached its first candidate decompilation; under CDB the explicit assertion showed that `array_callee_decompiled.status` was `failed` instead of `complete`, but the failure payload was not printed. The decompiler/RPC root cause remains open.
- A CDB run was stopped after about 60 seconds because first-chance C++ exception handling greatly slowed this optimized test and did not produce a crash stack.

## Validation

- `build.bat all --test` - all targets compiled; CTest: 56/59 passed, 3 failed. Build approximately 6 minutes 20 seconds; CTest 113.07 seconds.
- `ctest --test-dir build --output-on-failure -j1` - 57/59 passed in 98.74 seconds. Architecture integration passed; `recode_project_tests` and `recode_runtime_rpc_tests` failed.
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` - passed after the quiescence fix; target rebuild about 41 seconds and selected test 3.08 seconds.
- `build/runtime/project/tests/recode_project_tests.exe --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` - failed before the fix in 1.47 seconds with revision conflict (`expected 348, current 349`).
- `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` - failed before the fix in 2.80 seconds; CDB diagnostic exposed a failed decompilation status at the first indexed callee.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames` - passed after the fixture and qualified-name search changes; RPC test target 23.41 seconds and selected CTest run 23.58 seconds (incremental build about 122 seconds).
- `build.bat rpc --test` - failed 1/3 RPC CTest targets in 90.76 seconds. PDB name coverage and tail-wrapper generation reported assertion failures; all-oracle-report generation crashed. Focused reruns for the remaining symptoms and the final full-suite rerun are pending.

## Performance and Process Reflection


## Final Outcome

In progress. The project revision race and qualified PDB function search/setup are fixed and their focused tests pass. The imported-tail wrapper and all-report generation failures, RPC hypothesis-list decompilation case, and a passing final full-suite run remain outstanding. At 10:10 UTC the task has run for about 45 minutes; approximately 15 minutes have been spent investigating the subsequent RPC failures, and additional focused builds/tests are underway.
