# Run the Full Backend Test Suite

## Task Statement

Run the complete ReCode backend build and test suite in the current isolated worktree. If any tests fail, investigate each failure, implement the required fixes, and rerun focused checks followed by the full suite until it passes. Record failures, fixes, and validation results. The user explicitly authorized this full backend test run.

## Execution Timeline

- 2026-10-11 09:25:34 UTC - Started the task and confirmed the backend worktree was clean at commit `336d78d8`.
- 2026-10-11 09:25-09:33 UTC (approx.) - Ran `build.bat all --test`. All targets compiled; default parallel CTest reported 56/59 passing in 113.07 seconds.
- 2026-10-11 09:37-09:42 UTC (approx.) - Inspected the failed tests and generated report, then reran the full CTest suite serially. Architecture integration passed; project and RPC tests still failed.
- 2026-10-11 09:42-09:45 UTC (approx.) - Reproduced the project failure alone, added a quiescence wait after candidate decompilations, rebuilt the project test target, and verified the focused test passes.

## Implementation Details

The first full run's architecture golden report mismatch was caused by a `bad allocation` recovery failure in `mutual_alpha` under parallel load; the complete architecture test passed in the serial run, so its golden was not changed.

`ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` captured an expected revision while candidate completion had queued a native delta publication. The test now waits for project analysis quiescence after both candidate decompilations and before capturing the revision. This preserves the optimistic-concurrency contract while making the scenario deterministic. See [`project_tests.cppm`](../runtime/project/tests/project_tests.cppm).

Two RPC symptoms remain under investigation. The integration test `BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` reproducibly receives a failed status when decompiling its first indexed callee. Its assertion currently omits the diagnostic payload. A debugger attempt reached that assertion but was too slow to provide a useful native crash stack. No RPC source changes have been made.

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
- Full-suite rerun after fixes remains pending.

## Performance and Process Reflection

Elapsed wall-clock time so far is about 19 minutes 37 seconds. Investigation and diagnosis account for approximately 10 minutes, including a roughly 60-second CDB attempt. The initial build took approximately 6 minutes 20 seconds, the first and serial CTest runs took 113.07 and 98.74 seconds, and the focused project target rebuild/test took approximately 44 seconds. Full CTest was run twice; the project case was run three times (one pre-fix failure, one failure in the serial suite, one focused pass); the RPC case was run twice, plus one debugger attempt. No agents or worktree conflicts were involved. Serial CTest eliminated the resource-sensitive architecture mismatch and made project/RPC diagnosis clearer. The command runner allows only 30-second foreground waits, so longer build/test commands needed one or two session reads.

## Final Outcome

In progress. The project test race is fixed and focused validation passes. RPC failure diagnosis, remaining fixes, and a passing final full-suite run remain outstanding.