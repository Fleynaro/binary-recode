# Execution Report: Generated Layout Names and Ordering

## Task Statement

In the existing paired worktree, update generated file layout so function declarations and definitions display their complete emitted C++ names, including namespaces, rather than synthetic `FUN_*` IDs. Ensure the order shown in the layout always matches the order of corresponding entities in the generated source file. Diagnose and fix the discrepancy visible with automatic name sorting; preserve the relationship between explicit layout order and emitted source order.

The user attached a screenshot of `classes/Ped.cpp` with `Automatic, by name` selected and `Group declarations by namespace` enabled. The layout lists six function definitions in the order `FUN_140001320`, `FUN_140001ED0`, `FUN_140001FF0`, `FUN_140002080`, `FUN_1400020A0`, `FUN_140002160`, while the source shows those function blocks in a different order: `FUN_140001ED0`, `FUN_140001FF0`, `FUN_140002080`, `FUN_1400020A0`, `FUN_140001320`, `FUN_140002160`. The source shows qualified C++ names such as `engine::Ped_1::Ped`, `engine::Ped_1::damage`, `engine::Ped_1::kind`, `snapshot_damage`, and `engine::Ped_1::update`. Red arrows call out that the first layout member appears in the middle of the source.

## Execution Timeline

- 2026-11-09 15:13:09 UTC — Task started in the existing paired worktree from the preceding fix.
- Inspected `source/file/get` and the generated source markers. The layout response used persisted member identity order and did not populate function display names; the materialized source independently applied its selected ordering, so the two views diverged.
- Added bounded file-local ordering from the generated type, global, and function markers. Added function labels from indexed function metadata and the source namespace renderer, applying active rename overlays.
- Tightened the size/member boundary so a materialized file that exceeds the ordering budget returns an RPC error instead of displaying an unaligned member list.
- Added a focused namespace-qualified name test and extended the structure-grouping integration test to compare layout function IDs with source marker order.
- The initial direct build could not find the RPC test target because testing was disabled. A direct backend build compiled the changed RPC module but failed later because the shell lacked Visual Studio's MSVC include environment. Switched to the repository build wrapper and then to explicit VS Developer Command Prompt invocations.
- `build.bat rpc --test --gtest_filter=...` first encountered a task-worktree backend holding a DLL. Stopped that process only, then retried. CTest still started the full four-shard RPC suite because each test's CTest environment overrode the wrapper's `GTEST_FILTER`; stopped those task-worktree test processes and ran the selected cases directly.
- Corrected the qualified-name fixture to run the PDB analyzer for `engine::Asset::Asset`. The focused name test then passed for both declaration and definition files. In the grouping test, the layout/name/order assertions passed before its later materialized-source compile check failed on a stale include path.
- 2026-11-09 16:10 UTC — `pnpm run dev:extension:real:ready` rebuilt the paired frontend/backend and launched the ready-mode VS Code Extension Development Host successfully.
- After reviewing the strict “always match” requirement, changed the over-budget behavior to fail explicitly instead of returning persisted order for an oversized materialized file. Compiled the changed module; the first link was blocked because the ready-profile backend held the executable. Stopped only that worktree backend, linked successfully, and relaunched the ready profile with the final binary.
- 2026-11-09 16:19:22 UTC — Final `git diff --check` passed; task report completed.

## Implementation Details

- In [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), `generated_source_file_get` batch-reads metadata for only the selected file's function IDs (at most 500 identities per query), applies function rename overlays, and formats the full source-namespace-qualified label. This supplies readable labels for both declaration and definition rows.
- The same RPC now orders returned members by the marker sequence in the corresponding materialized file. Type, global, and function markers share one source ordinal sequence, so auto sorting, grouping, and file composition are reflected in the layout response. The scan is read-only and file-local; it does not enumerate project functions or other entities.
- The scan is streamed and bounded to 64 MiB and 200,000 members. Exceeding either limit returns an RPC error instead of an incorrectly ordered list. If no materialized source file exists yet, the saved order is retained because there is no current source order to compare.
- [backend_service_source_artifact_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm) verifies a PDB-backed `engine::Asset::Asset` label in both the generated header and implementation layouts.
- [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm) checks declaration/definition display names and compares the implementation layout's function IDs against the exact `// <recode-function>` marker sequence.
- No frontend files changed in this follow-up. The prior paired-worktree frontend changes remain present; the ready-profile launch rebuilt and started that frontend with the updated backend.

## Problems and Resolutions

- **Testing disabled in the initial CMake cache:** the direct `recode_runtime_rpc_tests` target lookup failed because `BUILD_TESTING=OFF`. Enabled testing using the project/VS toolchain and built the target.
- **MSVC environment missing in direct invocations:** one direct backend build failed in a downstream file with `C1083: cannot open include file 'sstream'`; a test run without VS setup similarly failed on `cstddef`. The changed RPC module itself compiled. Re-ran builds and tests from `VsDevCmd.bat`.
- **Wrapper filter did not limit CTest shards:** the wrapper passed `GTEST_FILTER`, but CTest's per-shard environment selected the full suite. Stopped only this worktree's shard processes and invoked the focused GoogleTest case directly.
- **Wrong initial name fixture:** `demangle_fixture::Calculator::add` was not PDB-analyzed in the test setup and had an empty namespace in the current function metadata. Changed the focused test to import `engine::Asset::Asset` through `ensure_snapshot_functions_analyzed`; the fully qualified name test passed.
- **Grouping test's later compile check:** after its layout-name and source-order assertions completed, the test failed compiling the regrouped implementation because it still included `classes/initial/EntityMethods.h`, a path removed by regrouping. The failure is in the test's subsequent generated-source compile check and is outside this read-only layout response change; it remains a follow-up limitation and means the entire grouping integration test did not pass.
- **Incremental CMake module metadata diagnostics:** two incremental test-target builds printed CMake module-location disagreement diagnostics for analyzer modules, while compiling/linking the RPC test executable and returning exit code 0. The ready-profile wrapper subsequently completed its backend build successfully.
- **Final backend link held by the integrated session:** after tightening the scan-limit behavior, an incremental `recode-backend` build compiled the changed module but failed to link with `LNK1168` because the first ready-profile launch still had the executable open. Stopped only that task-worktree backend, linked successfully, and reran the ready profile against the final binary.

## Validation

- `git diff --check` — passed on the final diff.
- `cmake --build build --config RelWithDebInfo --target recode_runtime_rpc_tests --parallel 4` — initially failed in about 0.2 s with `unknown target` because `BUILD_TESTING=OFF`.
- `cmake --build build --config RelWithDebInfo --target recode-backend --parallel 4` — failed after about 21.5 s at downstream `backend_service.cppm` because the direct shell did not initialize MSVC includes; `backend_source_rpc.cppm`, which contains this change, compiled successfully.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedFunctionLayoutDisplaysItsQualifiedCppName:BackendServiceIntegrationTest.StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles` — first attempt failed in about 0.6 s because the worktree's existing backend held `abseil_dll.dll`. After stopping that process, the build completed and CTest started all four RPC shards. The shard run was stopped after roughly 5 minutes when inspection showed the per-test CTest environment overrode the requested filter; no full-suite result is claimed.
- Direct filtered test run without VS setup — 2 tests ran in about 12.8 s and failed: one fixture lacked PDB namespace metadata, and the grouping compile check lacked the MSVC include path (`cstddef`). This was diagnostic; both causes were addressed in subsequent validation setup.
- Direct VS-initialized filtered run — 2 tests ran in about 25.6 s. The name case still used the un-analyzed fixture. The grouping test reached and passed its layout display-name and marker-order equality assertions, then failed at the later compile step because `classes/initial/EntityMethods.h` was missing after regrouping.
- Final focused name test, run directly from a VS Developer Command Prompt with `--gtest_filter=BackendServiceIntegrationTest.GeneratedFunctionLayoutDisplaysItsQualifiedCppName` — passed (1 test; 4.52 s GoogleTest time, 9.3 s command wall time). It checks a namespace-qualified method name in both header and implementation layout responses.
- Two incremental `cmake --build build --target recode_runtime_rpc_tests --parallel 4` invocations under VS — each completed in about 8–9 s and linked the focused test binary; CMake printed the module-location diagnostics recorded above.
- After the ready build had switched `BUILD_TESTING` off, a later test-target build correctly failed in about 1.5 s with `unknown target`; no source failure was involved. The final changed RPC module then compiled, and the rebuilt backend linked successfully after the running task-worktree backend was stopped.
- `pnpm run dev:extension:real:ready` in the paired frontend checkout — passed twice. The first launch rebuilt the project and started the Extension Development Host; after the final backend link, the second launch rebuilt/started the final version successfully (Vite reported 0.96 s; command wall time 15.2 s).
- No unfiltered RPC suite was run to completion. The wrapper's filter behavior caused it to start all four shards, so validation stayed focused after that was identified.

## Performance and Process Reflection

- Total wall-clock duration: **1 hour 6 minutes 13 seconds**, from 15:13:09 UTC to 16:19:22 UTC.
- Approximate time allocation: 18 minutes investigating source ordering/name flow and fixture behavior; 8 minutes editing implementation/tests/report; 27 minutes in CMake configuration and build waits; 10 minutes in focused test runs/CTest diagnosis; about 1.75 minutes in the two ready-profile launches. These categories are estimates from command/session timing and overlap slightly due to wrapper setup.
- The first filtered wrapper invocation spent roughly 5 minutes running four full CTest shards before the CTest environment override was identified. This was the main avoidable wait; next time inspect generated `CTestTestfile.cmake` before trusting a wrapper-level GoogleTest filter.
- `GeneratedFunctionLayoutDisplaysItsQualifiedCppName` ran four times while correcting its fixture/setup; one final focused run passed in 9.3 seconds. `StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles` ran twice and did not pass as a whole: one run lacked MSVC include setup, and the VS-initialized run reached the ordering checks before the stale-include compile failure. The backend was compiled more than once because direct CMake first had testing disabled and then the cache/toolchain had to be reconfigured under VS. The final two test-target rebuilds took about 8–9 seconds each. The first ready-profile launch took about 90 seconds; the final incremental relaunch took 15.2 seconds.
- No sub-agents, parallel worktrees, rebase conflicts, or duplicated implementation work were used. Existing changes from the preceding task were kept in their paired worktree.
- For a similar task, inspect `CTestTestfile.cmake` before starting the project wrapper with a filter, keep `BUILD_TESTING` configured from the outset, and use the VS Developer Command Prompt for all C++ builds and generated-source compile checks.

## Final Outcome

- Function declarations and definitions now display the indexed function name with its current C++ namespace and rename overlay instead of exposing the stable `FUN_*` identity.
- Layout rows are reordered to match the actual source marker order for the corresponding materialized file, including automatic ordering and namespace grouping.
- The focused namespace label test passed, and the grouped-layout test reached/passed its ordering assertions. The full grouped-layout integration test remains red at its later compile assertion because regrouping leaves a stale `classes/initial/EntityMethods.h` include.
- Exceptionally large source files (>64 MiB) and files with >200,000 layout members return an explicit RPC error so the UI does not present mismatched ordering. If source has not yet been materialized, the saved order remains available. No full RPC test suite result is claimed.
