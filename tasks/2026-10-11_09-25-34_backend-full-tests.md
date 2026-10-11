# Run the Full Backend Test Suite

## Task Statement

Run the complete ReCode backend build and test suite in the current isolated worktree. If any tests fail, investigate each failure, implement the required fixes, and rerun focused checks followed by the full suite until it passes. Record failures, fixes, and validation results. The user explicitly authorized this full backend test run.

## Execution Timeline

- 2026-10-11 09:25:34 UTC - Started the task and confirmed the backend worktree was clean at commit `336d78d8`.
- 2026-10-11 09:25-09:33 UTC (approx.) - Ran `build.bat all --test`. All targets compiled; default parallel CTest reported 56/59 passing in 113.07 seconds.
- 2026-10-11 09:37-09:42 UTC (approx.) - Inspected the failed tests and generated report, then reran the full CTest suite serially. Architecture integration passed; project and RPC tests still failed.
- 2026-10-11 09:42-09:45 UTC (approx.) - Reproduced the project failure alone, added a quiescence wait after candidate decompilations, rebuilt the project test target, and verified the focused test passes.
- 2026-10-11 09:45-10:10 UTC (approx.) - Isolated the RPC failures. Corrected the PDB integration scenario to load the adjacent portable PDB explicitly, and fixed global function search to accept namespace-qualified function names while preserving the canonical basename in returned results. The focused PDB test passes.
- 2026-10-11 10:11-10:19 UTC (approx.) - Built and launched the paired real Extension Development Host, confirmed the backend read TRACE logging settings from dotenv, and reproduced the imported-wrapper mismatch through `rpc-agent` and `function/reports/generate`. Tempo attributes showed that the wrapper's one-instruction body was not counted as a tail-jump candidate despite the exact `BRANCHIND` p-code.
- 2026-10-11 10:20-10:25 UTC (approx.) - Updated the provider to use exact branch-indirect p-code when listing flow metadata is absent, and strengthened provider unit coverage for missing metadata, `CALLIND`, and conditional branches.
- 2026-10-11 10:25-10:51 UTC (approx.) - The focused decompiler unit passed. The first RPC rebuild attempt lost its execution session before CTest; an incremental retry completed, and the imported-wrapper RPC regeneration test passed.

## Implementation Details

The first full run's architecture golden report mismatch was caused by a `bad allocation` recovery failure in `mutual_alpha` under parallel load; the complete architecture test passed in the serial run, so its golden was not changed.

`ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` captured an expected revision while candidate completion had queued a native delta publication. The test now waits for project analysis quiescence after both candidate decompilations and before capturing the revision. This preserves the optimistic-concurrency contract while making the scenario deterministic. See [`project_tests.cppm`](../runtime/project/tests/project_tests.cppm).

The PDB name integration test had two setup/behavior problems: it used the compact fixture without requesting the sidecar PDB analyzer, and RPC function search only matched the basename even though PDB namespace and function name are stored separately. The test now selects the expanded fixture, opens without claiming analysis is complete, invokes registered portable-PDB analyzers with the adjacent PDB path, derives global addresses from that fixture, and verifies `engine::Entity::update` can be found while retaining result name `update`. Search now matches both basename and namespace-qualified spelling. See [`search.cppm`](../runtime/rpc/service/search.cppm) and [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).

The wrapper trace showed `root_instruction_count=1` but `candidate_jump_count=0`, even though the same request's decoded instruction yielded `BRANCHIND ram[0x14000c0d8]`. The project snapshot can omit or misclassify mnemonic/flow metadata, so the provider previously rejected the wrapper before consulting decoded p-code. It now decodes one-instruction bodies, requires exact non-conditional `BRANCHIND` evidence, and still rejects explicit calls, conditional transfers, and non-`JMP` mnemonics. The provider unit covers the missing-metadata case and negative call/conditional cases; the RPC test confirms regenerated wrapper reports preserve import names, ABI signatures, return values, and omit the jumptable warning. See [`decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm), [`decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm), and [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).

The live Extension Development Host was launched from the paired worktree. Loki startup telemetry confirmed both the global level and component overrides used `dotenv` with `TRACE`, build revision `123cd50368e2`. Live `rpc-agent` reproduced the pre-fix output for `function-5368724620`; its successful request used operation `op_926b9bbbe37c4e20814c3c08084d7daf` and trace `578aa6ce96add49229349f4fb554a3b5`. The live backend disappeared from discovery after report generation, so subsequent fix validation used isolated tests. Earlier test spans remain queryable in Tempo; unrelated broad traces were not attributed to this failure.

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
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationPreservesImportedTailWrapperCalls` - pre-fix reproduction failed in 21.11 seconds; generated `__acrt_FlsGetValue` body retained the import-slot dereference and warning.
- `pnpm run dev:extension:real:ready` from the paired frontend worktree - completed successfully in about 108 seconds, rebuilding the extension/backend and starting the real ready-mode host. Startup configuration was verified in Loki as dotenv/TRACE. `rpc-agent discover`, `project/status`, `workspace/load`, `instructions/get`, and one-function `function/reports/generate` were used; the generated report reproduced the wrapper defect. No auth material was logged.
- `build.bat decompiler --test --gtest_filter=DecompilerServicePrototypeProvider.IdentifiesOnlyExactImportedIndirectTailJumps` - passed; all 6 selected CTest executables completed in 0.95 seconds (only the matching GoogleTest case ran). The focused build took about 47 seconds.
- First post-fix `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationPreservesImportedTailWrapperCalls` attempt - execution session vanished after about 90 seconds while CMake/Ninja was compiling; the command did not reach CTest. The follow-up session lookup returned `Unknown process id`; this was a command-runner failure, not a code/test failure.
- Repeated `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationPreservesImportedTailWrapperCalls` - passed all 3 selected CTest targets in 20.54 seconds, including `recode_runtime_rpc_tests` in 20.03 seconds. Incremental RPC build took about 110 seconds. CMake printed module-location disagreement warnings for the PDB and Microsoft demangler analyzers, but completed successfully.
- The all-report generation crash, RPC hypothesis-list decompilation case, and final full-suite rerun remain pending.

## Performance and Process Reflection

Elapsed wall-clock time is about 85 minutes 44 seconds as of 10:51 UTC. Estimated effort: 48 minutes investigating/diagnosing, 9 minutes editing and report maintenance, 20 minutes building/testing, and 9 minutes in command-runner/session overhead and final review. Timed builds/checks include the 6 minute 20 second initial backend build, full CTest runs of 113.07 and 98.74 seconds, project focused build/test around 44 seconds, PDB RPC focused build/test about 122 plus 24 seconds, the failing RPC target run at 90.76 seconds, real Extension Host build at about 108 seconds, decompiler focused build/test at about 47 plus 0.95 seconds, and the successful RPC wrapper build/test at about 110 plus 20.54 seconds. Full CTest has run twice; the PDB test has one focused pass after its fix; the wrapper RPC case has one pre-fix failure and one post-fix pass; the new provider unit has one post-fix pass. The first post-fix RPC build attempt lost its session after about 90 seconds and was retried incrementally. A CDB attempt lasted about 60 seconds and was stopped because first-chance exceptions prevented useful diagnosis. No agents or worktree conflicts were involved. Starting the live extension caused one broad C++ rebuild; future runs can reuse an already available ready-mode host. Broad CTest remains deferred until all known focused failures are resolved.


## Final Outcome

In progress. The project revision race, qualified PDB function search/setup, and imported-tail wrapper resolution are fixed and their focused tests pass. The all-report generation crash and RPC hypothesis-list decompilation case remain outstanding, followed by the required final full-suite rerun.
