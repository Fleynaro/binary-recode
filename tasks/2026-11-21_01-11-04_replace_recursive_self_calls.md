# Replace Recursive Self-Calls in Editable Sources

## Task Statement

Fix editable-source generation so calls from a function back to itself are transformed into SDK `function_reference` calls. Add focused regression coverage, inspect the generated `recursive_score` source, and exercise its migration snapshot test without manually editing generated build files. The user said the `overloaded_sum_float` issue can be ignored for this task.

The user attached a screenshot of `recode/functions/FUN_140001150/build/FUN_140001150.cpp` showing `recursive_score(int4)` with a direct `recursive_score(param_1 + -1)` call at line 17. That call should route through the SDK reference.

## Execution Timeline

- 2026-11-21 01:11:04 UTC — Started the task, created this report, and set the explicit goal.
- 2026-11-21 — Investigated source materialization mapping and found recursive calls absent from the callee candidates.
- 2026-11-21 — Added the self-call mapping candidate and an RPC integration regression test.
- 2026-11-21 — Stopped the profile backend after the first build hit locked backend binaries; reran the focused RPC validation successfully.
- 2026-11-21 — Rebuilt/launched `dev:extension:migration`; discovered the backend via `rpc-agent.bat` and confirmed the migration project reached `analysisStatus: ready`.
- 2026-11-21 — Materialized `recursive_score`, called Edit Source and Create Tests, created one snapshot from the prepared TTD trace, and inspected the generated reference call.
- 2026-11-21 — Compiled the generated function and snapshot runner successfully. The snapshot CTest failed at runtime because the project module identity and trace schema module identity differ; no generated files were manually edited.
- 2026-11-21 01:38:36 UTC — Final diff and report review.

## Implementation Details

- In [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm), build `source_call_targets` from dependency callees and add the selected function itself if absent. Use that list for `funcname` matching, call source-map entries, and function-symbol mapping. Keep the persisted dependency list unchanged so recursion does not create a self-edge in invalidation/ownership graphs.
- In [backend_service_source_artifact_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm), add `RuntimePatchArtifactRpcRewritesRecursiveSelfCalls`. It materializes `recursive_score` through `runtimePatch/editFunction` and asserts the editable source contains the SDK alias and call, and no direct self-call.
- No generated `build` source was manually changed. `overloaded_sum_float` was not addressed.

## Problems and Resolutions

- First focused build/test attempt could not refresh `build/abseil_dll.dll` because the migration profile backend held it open. Closed the profile project using `rpc-agent.bat`, verified the executable/worktree, stopped that backend, then reran successfully.
- The first direct Edit Source RPC call on the new migration project returned `The selected function has no indexed definition file.` The migration had completed but had not yet materialized this function. Calling `decompiler/get` for `FUN_140001150` generated the function source; retrying Edit Source succeeded.
- An optional `function/resolveAddress` probe returned `Unknown image ID` because it used the project ID rather than the separate image ID. No state was changed by that failed probe.
- The first Node invocation of the extension's project-preparation helper omitted its `RECODE_TEST_ROOT` environment variable and failed with a missing path argument. Retried with the variable set; the helper prepared the generated CMake project successfully.
- The actual snapshot test compiles, but CTest fails before replay: `Snapshot target module or RVA no longer matches the edited function.` The runner expects `migration-primary.exe` while the recording schema identifies the trace module as `test_analyzers_integration.exe`; both use RVA `0x1150`. This is a migration-profile fixture identity mismatch, separate from the recursive-call source mapping. The snapshot test has not been claimed as passing.

## Validation

- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.RuntimePatchArtifactRpcRewritesRecursiveSelfCalls` — passed after resolving the locked DLL. It built the RPC target and ran all 7 registered RPC-related CTest entries; CTest reported 100% pass in 8.41 seconds. The initial attempt failed only because of the locked DLL.
- `.\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.RuntimePatchArtifactRpcRewritesRecursiveSelfCalls` — passed once: 1 focused test, case duration 4.16 seconds (about 8.2 seconds process duration).
- `pnpm run dev:extension:migration` from the paired frontend worktree — build and profile launch completed. `rpc-agent.bat discover` found the backend, and `project/status` returned `state: open`, `analysisStatus: ready`.
- On the live profile, `decompiler/get` returned the `recursive_score` C source. `runtimePatch/editFunction` created the isolated `build/FUN_140001150.cpp` and `.h`. Inspection confirmed `recursive_score_reference` is declared as `function_reference` at RVA `0x1150` and the recursive call is `recursive_score_reference(param_1 + -1)`.
- `runtimePatch/createTests` created the adapter/runner. `traceTestSnapshot/create` against `recode/traces/test_analyzers_integration.run` created one snapshot, with 1 invocation scanned and 0 target failures.
- Generated-project preparation through `ensureRuntimePatchProject` succeeded (`sdkVersion: 2.1.0`, no updates/conflicts).
- `VCPKG_ROOT=C:\dev\vcpkg cmake --workflow --preset recode-runtime-patch-tests` — configure and compilation passed, including `FUN_140001150.cpp`, snapshot runner, and snapshot test module. The CTest step ran one test and failed with the module-identity error documented above. CMake emitted MSB8029 warnings because the migration profile stores build outputs under the system Temp directory.
- `git diff --check` passed. Final source diff is limited to the materialization builder and focused RPC integration test, plus this report.

## Performance and Process Reflection

- Wall-clock task duration at final update: approximately 27 minutes 32 seconds (01:11:04–01:38:36 UTC).
- Investigation and implementation: approximately 8 minutes. Focused RPC build/test and resolving the locked process: approximately 6 minutes. Migration-profile rebuild and source/snapshot setup: approximately 5 minutes. Generated snapshot CMake configure/build/test and final report: approximately 8 minutes. These are estimates from command timing/order; the focused test durations are reported above.
- The focused `build.bat` command ran twice: first failed immediately due to the locked DLL, second passed. The standalone focused executable ran once and passed. The migration profile command ran once. The generated CMake workflow ran once; compile passed and its test step failed on target module identity.
- Time spent on environment/tooling was about 3 minutes: stopping the profile backend before build, materializing the migration project's function before Edit Source, correcting the missing Node environment variable, and tracing the snapshot mismatch.
- No parallel-agent or worktree conflicts occurred. A similar task would be faster if the test profile's executable/module naming were aligned with its prepared trace, and if active profile file locks were checked before building.

## Final Outcome

Recursive self-calls now receive stable source-map identity and are rewritten to the SDK function reference. The focused regression test passes, the generated editable source was confirmed in the migration profile, and that source plus its snapshot runner compile. The newly created migration snapshot test does not pass yet because the fixture records `test_analyzers_integration.exe` while the generated runner validates against `migration-primary.exe`; resolve that independent profile identity mismatch before claiming end-to-end snapshot replay success. `overloaded_sum_float` remains intentionally out of scope.
