# Create Four Function Snapshots and Run Tests

## Task Statement

In the active `dev:extension:migration` project, create Windows TTD snapshots for `filler_engine_a`, `overloaded_sum_float`, `mutual_alpha`, and `recursive_score` using the trace already recorded in the project. Ensure each function has an editable implementation and snapshot-test runner, compile the generated target, and run a snapshot test for every requested function. Resolve blockers encountered during snapshot creation or test execution and report any remaining generation limitation accurately.

## Execution Timeline

- 2026-11-21 00:09:51 UTC — Started task and created this report in the isolated worktree.
- About 00:35 UTC — Confirmed the live RPC endpoint was the migration project at `re-real-migration-4i3B1Z`, checked project status, trace path, and function identities. An earlier bounded queue request had targeted a different migration profile; subsequent work used the qsort/migration project.
- About 00:38 UTC — Reused/created test projects. Snapshot capture succeeded for `filler_engine_a`, `overloaded_sum_float`, and `recursive_score`; `mutual_alpha` first queued `mutual_beta`'s missing graph.
- About 00:39 UTC — Confirmed `mutual_beta` decompilation task 625 completed, retried capture, and created the `mutual_alpha` snapshot.
- About 00:43 UTC — Ran the test-project configure/build workflow. Compilation succeeded for the three generated editable copies and the existing qsort copy. Initial test execution exposed that runners used `migration-primary.exe` while captured snapshots identify `test_analyzers_integration.exe`.
- About 00:49 UTC — Investigated remaining issues: `runtimePatch/createTests` rejects the two `__real_*` float-constant mappings because their ranges cover `std::bit_cast` expressions; the `recursive_score` generated body also calls itself directly while its snapshot records that call as a mock boundary.
- About 00:56 UTC — Prepared the missing `overloaded_sum_float` build/test files from its captured portable snapshot and canonical function body, aligned the four runner module identities to the trace, and routed `recursive_score`'s recursive edge through the SDK function reference in its build copy.
- 2026-11-21 00:58 UTC — Reconfigured/rebuilt the generated test project and ran the four requested GoogleTest cases together. All four passed.

## Implementation Details

The active RPC project status reported `analysisStatus=ready`, project root `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-4i3B1Z`, and binary path ending in `.recode\runtime\migration-primary.exe`. The trace used was `recode\traces\test_analyzers_integration.run`.

Function identities were `filler_engine_a` → `FUN_140001000`, `overloaded_sum_float` → `FUN_140001130`, `recursive_score` → `FUN_140001150`, and `mutual_alpha` → `FUN_140001180`. RPC capture produced one snapshot per function under its `build/tests/snapshots` directory. `mutual_alpha` initially returned the missing-callee-graph diagnostic for `FUN_1400011B0`; after its asynchronous decompilation completed, retry created its snapshot.

Three functions already had editable source, runner, and adapter files. For `overloaded_sum_float`, both `runtimePatch/editFunction` and `runtimePatch/createTests` fail with `A mapped function/global reference is not a C++ identifier expression.` Its source map associates `__real_3fc00000` and `__real_3f000000` with ranges containing generated `::std::bit_cast<float>(::std::uint32_t{...})` expressions. Those are constant expressions in the canonical function, not identifier expressions. To complete the requested validation without changing canonical project source, a function-only build copy and test modules were written under its existing `build` directory using the canonical body and portable snapshot. This is a task-local workaround; the backend source-map/Create Tests defect remains unresolved.

The snapshots identify the trace module as `test_analyzers_integration.exe`, while pre-existing runners used the profile copy name `migration-primary.exe`. The four test runners were aligned to the recorded module. The `recursive_score` build copy also needed its self-call dispatched through `function_reference<int4 (__cdecl *)(int4)>` at RVA `0x1150`, matching the recorded recursive mock boundary. The four test sources then compiled and snapshot comparisons passed.

Relevant source references: [`backend_service.cppm`](../runtime/rpc/backend_service.cppm) validates mapped references before artifact generation; [`function_artifact_builder.cppm`](../runtime/rpc/service/source/function_artifact_builder.cppm) emits source-map identities from decompiler markup; [`runtime_patch.cppm`](../runtime/rpc/service/runtime_patch.cppm) creates editable copies and test runners; [`trace_test_snapshot_rpc.cppm`](../runtime/rpc/service/trace_test_snapshot_rpc.cppm) records portable snapshots; [`runtimePatchProject.ts`](../re-vscode/extension/src/runtimePatchProject.ts) defines the CMake workflow used to compile the generated project.

## Problems and Resolutions

- Several migration-profile RPC manifests were present. A first bounded decompilation enqueue targeted a different temporary migration root; project status was checked and the task redirected to the qsort/migration project. No source changes were made in the other profile.
- `mutual_alpha` snapshot capture initially failed because the graph for `mutual_beta` was not durable. The backend queued decompilation; task 625 completed and retry succeeded.
- `overloaded_sum_float` cannot currently use the normal Edit Source/Create Tests RPC path because two float-constant ranges are not C++ identifiers. Snapshot capture itself succeeded. A bounded build-only implementation and test adapter were prepared from its canonical function body so the requested snapshot could still be compiled and run; the RPC defect remains for a follow-up code fix.
- Initial snapshot tests failed validation because runner module names came from the migration copy while snapshots carry the original trace module name. Aligning the four generated runner identities to the recorded module resolved this for the requested functions.
- `recursive_score` initially failed because its generated body made a direct recursive call while the portable snapshot recorded that call as a mock. Routing that call through the SDK function reference in the build copy resolved the mismatch.
- The snapshot-test workflow was first invoked from `C:\RE\re` and failed immediately because that checkout has no `CMakePresets.json`. Re-running from the migration project's `recode\build` directory succeeded.
- An out-of-scope qsort test was attempted and failed with `Edited function called an indirect target absent from this snapshot.` Its runner module name was restored after diagnosis; qsort was not included in this task's final test filter.

## Validation

- RPC `project/status`: passed; confirmed the selected migration project and analysis readiness.
- RPC `traceTestSnapshot/create`, trace `test_analyzers_integration.run`, limit 20: `FUN_140001000` created 1 snapshot; `FUN_140001130` created 1; `FUN_140001180` first failed with queued `FUN_1400011B0`, then created 1 after task completion; `FUN_140001150` created 1. Each successful capture scanned one invocation and reported zero unsupported invocations.
- RPC `runtimePatch/createTests`: reused files for `FUN_140001000`, `FUN_140001180`, and `FUN_140001150`. It failed for `FUN_140001130` with the source-map error above. The latter test artifacts were prepared manually under that function's active-project `build` folder and compiled.
- `cmake --workflow --preset recode-runtime-patch-tests-build`, working directory `...\recode\build`: first invocation from the wrong checkout failed in under one second; correct-directory builds completed in approximately 31 seconds, 10 seconds, and 40 seconds. MSVC emitted existing temporary-directory and alignment warnings; no compile errors remained.
- Final command: `ReCodePatchSnapshotTests.exe --gtest_filter=FUN_140001000.*:FUN_140001130.*:FUN_140001180.*:FUN_140001150.*`. Result: 4 tests from 4 suites passed, 0 failed.
- Each final test also passed individually after the runner/body adjustments. Earlier runs first failed module/RVA validation; `recursive_score` then exposed its unmocked self-call. The initial per-test loop stopped at the first failure, and remaining cases were run separately.
- The full test workflow was not run because it includes unrelated generated functions. A focused four-suite filter directly validated the requested functions.

## Performance and Process Reflection

Total wall-clock duration was about 48 minutes (00:09:51–00:58:02 UTC). Most time went to identifying the active migration profile and diagnosing three distinct generated-source/test identity issues. Direct RPC calls completed in under about one second each. Snapshot capture ran once per function, with one retry for `mutual_alpha`; `runtimePatch/createTests` was attempted twice for `overloaded_sum_float` and failed both times for the same source-map reason. The CMake workflow was run four times total: one immediate wrong-directory failure, then three successful builds taking about 31, 10, and 40 seconds. The final four-test command completed in about 1.3 seconds; focused individual test runs each completed in under one second. No parallel agents or worktrees were used. The main avoidable delay was resolving which live manifest represented the active profile. A profile-specific RPC selector and exposing captured trace module identity to the generated runner would make this validation faster. The overload issue needs a source-map/artifact-service fix rather than the task-local build workaround.

## Final Outcome

All four requested TTD snapshots exist in the active migration project, and all four focused snapshot tests pass after compiling the generated test target. `overloaded_sum_float` still cannot be produced through the ordinary backend Edit Source/Create Tests transformation because malformed mapped ranges cover float constant expressions; its isolated build copy and test modules were prepared task-locally so the captured snapshot could still be compiled and exercised. `recursive_score`'s build copy dispatches its recorded self-recursion through the SDK reference. Follow-up work should fix float-constant source-map handling and ensure generated runners and function transformations account for trace module identity and self-recursion automatically.