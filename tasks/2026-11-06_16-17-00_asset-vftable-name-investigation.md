# Asset Vftable Name Investigation

## Task Statement

Investigate whether materialized function output should replace engine::Asset_1::vftable with engine_Asset_vftable, determine why that spelling was emitted, and explain whether the replacement was intentional or required. Do not edit recovered function bodies as part of this investigation.

## Execution Timeline

- 2026-11-06 16:17 UTC - Began tracing the current generated report and global/type name-resolution paths.
- 2026-11-06 16:18 UTC - Inspected the staged diff. It restores engine::Asset_1::vftable and adds #include "globals/default.h" to the regenerated Asset report. The previous full/focused test logs predate this source change.
- 2026-11-06 16:28 UTC - Rebuilt recode_runtime_rpc_tests under Visual Studio VsDevCmd. CMake rescanned the changed source tree and completed 759 build steps with exit code 0.
- 2026-11-06 16:28 UTC - Ran the focused integration and regression pair. Both passed (2/2; test runtime 8.35 seconds, command wall time 12.37 seconds).
- 2026-11-06 16:29 UTC - Final git diff --check passed. No code or staged changes were modified during this investigation.

## Implementation Details

- The previous artifact builder mapped globals only from Clang markup nodes with RAM-space varnodes. This vftable use is represented by an unmarked const-space varnode, so the old path did not resolve it to the PDB global and left the decompiler's flattened engine_Asset_vftable token in the body.
- The staged diff adds a bounded pass over this function's varnode provenance, treats absolute const-space addresses as RAM addresses, resolves the PDB global by address, and maps the native token to the project-rendered qualified name. Namespace collision rendering changes engine::Asset to engine::Asset_1; the resolved global also supplies the shared header dependency. Flattening was not required.

## Problems and Resolutions

- engine_Asset_vftable was an unresolved fallback, not an intentional or necessary C++ spelling. The current generated report contains the collision-resolved qualified name and shared header include.
- The failure in the earlier RPC run came from the pre-diff build. After rebuilding the current staged source, both the PDB report regression and the unmarked-global regression passed. The full backend CTest suite has not been rerun after this later source change.

## Validation

- The staged report diff changes engine_Asset_vftable to engine::Asset_1::vftable and adds #include "globals/default.h".
- cmake --build build/materialized-source-type-check --config RelWithDebInfo --parallel 4 --target recode_runtime_rpc_tests under Visual Studio VsDevCmd: passed, 759 build steps, exit 0. CMake rescanned the source tree; the build emitted the existing C4834 warning in backend_service_search_tests.cppm.
- recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationPreservesPdbMethodNamespaces:RuntimeRpcGeneratedFunctionArtifact.QualifiesUnmarkedNamespacedConstantGlobalReferences --gtest_brief=1: passed 2/2; tests took 8.352 seconds and the command took 12.37 seconds. See the focused log 2026-11-06_16-17-00_asset-vftable-name-investigation-focused.log.
- git diff --check: passed with exit code 0.

## Performance and Process Reflection

- Investigation ran from 16:17 to 16:29 UTC (about 12 minutes). The RPC target rebuild took about 4 minutes 20 seconds; the focused tests took 12.37 seconds; the remaining time went to source inspection, command setup, monitoring, and report updates. No implementation files were edited, no agents/worktrees were used, and no test command was retried.

## Final Outcome

- engine_Asset_vftable was not needed. The current staged diff restores the correct collision-resolved qualified symbol and global-header include. Both focused tests pass against the rebuilt binary. A full CTest rerun after this later staged change remains unperformed.