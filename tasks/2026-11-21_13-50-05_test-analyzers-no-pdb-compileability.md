# test_analyzers_integration_no_pdb Artifact Compileability

## Task Statement

Use the `dev:extension:test_analyzers_integration_no_pdb` profile (replacing the prior courier-shift profile). Launch the profile, decompile every function through `rpc-agent.bat` and wait for completion, then compile all type, global, and function artifacts. Write a detailed English report grouping compiler errors, affected functions, and possible general fixes. Add failing regression tests before implementing fixes, fix multiple feasible general error groups plus artifact-generation defects, relaunch the profile, request regeneration of all source artifacts through RPC without re-migrating or re-decompiling, wait for refresh completion, and compile everything again. Use focused tests and Grafana/Tempo where useful.

## Execution Timeline

- 2026-11-21 13:50:05 UTC: Started task and created this report before launching the profile or mutating the project.
- Launched `pnpm run dev:extension:test_analyzers_integration_no_pdb` from `C:\RE\re-vscode`. It reused the persisted project at `C:\RE\projects\test_analyzers_integration_no_pdb`, migrated/opened it, and started backend PID 65412.
- RPC discovery/status confirmed project `test_analyzers_integration_no_pdb.exe` open and analysis ready. The task queue reports 343 eligible/indexed functions, 342/342 completed project-decompilation work, zero failed/pending/running tasks. Per user clarification, did not issue a redundant initial decompile request.
- Ran `build_materialized_sources.bat` in the project's generated `recode/build`; CMake selected 717 artifacts in `all` mode. Baseline compile failed with 820 diagnostics across 199 `.cpp` files. Captured output in a temporary local log for grouping.
- Tried the focused GZF migration integration test. First invocation used PowerShell command resolution and did not run. Retried with `cmd.exe`; the build was initially blocked because backend PID 65412 held `C:\RE\re\build\abseil_dll.dll`. Verified its executable path, stopped that backend as authorized, and reran the focused test.
- Focused test build completed and test execution failed after 73.18 seconds at a pre-existing Ghidra/source comparison for `FUN_1400010C0` and `FUN_140001130` (literal-vs-global differences); the intended imported-call assertions occur later in the test and were not reached.
- Relaunched the target profile and used `source/refreshEntity` on already-decompiled `FUN_140001470` as a diagnostic-only refresh. The task queue returned to zero running/pending work and the function was published again, but its C++ still contains bare `OutputDebugStringA`/`GetTickCount` calls and does not include `types/libs/kernel32.h`. This defect reproduces in the current generator and is not only an old file on disk.

## Implementation Details

- No implementation fixes have been made yet. Initial artifacts already exist in the persisted target project; they will be refreshed after fixes without re-migration or another all-functions decompilation.
- The initial compiler error distribution by MSVC code was: C2660 230, C2065 168, C2440 166, C3861 102, C2059 46, C2143 37, C2664 14, C2556 10, C2146 9, C2371 6, C2666 5, C2760 4, C2040 4, C2100 3, C2398 3, C2061 2, C2653 2, C4430 2, C2860 2, and six single/low-frequency categories. These codes are symptom groups, not yet proven common root causes.
- High-frequency examples include imported API names unresolved in caller source (`GetLastError`, `SetLastError`, `WriteFile`, `LoadLibraryExW`), calls with argument counts inconsistent with generated declarations (`acrt::lock/unlock`, internal functions), undeclared locals (`extraout_RAX`, `unkbyte7`, `pauVar*`), undeclared globals (`DAT_*`), and assignments from `void`/`void_t` to non-void values.
- The generated `types/libs/kernel32.h` and `user32.h` do contain namespaced project-owned API stubs, while caller sources such as `FUN_140001470.cpp` contain unqualified `OutputDebugStringA` and `GetTickCount` and do not include the library header. This suggests imported-call target/dependency propagation is failing for at least this case; it is a hypothesis to verify with a focused failing-first test before changing the renderer.

## Problems and Resolutions

- The first build command was invoked without `cmd.exe`, so PowerShell could not resolve the `.bat`; reran correctly through `cmd.exe`.
- The project backend held a build DLL open. Stopped only the verified backend for this project checkout; it will be relaunched after test/build work.
- The selected integration test failed on `FUN_1400010C0`/`FUN_140001130` comparison before its imported-call checks. Root cause is not yet established; preserve this as a separate failing test case.
- The single-function RPC refresh confirmed the generated imported-call omission, but did not alter the inventory/decompilation state.

## Validation

- `pnpm run dev:extension:test_analyzers_integration_no_pdb` from `C:\RE\re-vscode`: succeeded; frontend/backend preparation completed and VS Code Extension Development Host launched. The profile's real backend opened the requested persisted project.
- `runtime/rpc/rpc-agent.bat discover`, `project/status`, `taskQueue/status`: project open/ready; 343 functions indexed, project decompilation already completed (342/342 progress units), zero failed/pending/running queue tasks.
- `cmd.exe /d /c build_materialized_sources.bat` from `C:\RE\projects\test_analyzers_integration_no_pdb\recode\build`: failed, selected 717 files, 820 MSVC errors. A second run redirected full output to a temporary log for exact counting.
- `cmd.exe /d /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive`: failed after rebuilding the backend test target; CTest reported the selected integration target failing at expected-source comparison for two float fixture functions. Other CTest shard targets passed. This was focused but not isolated to a single gtest because the repository test driver invokes the configured RPC test shards.
- Single-function RPC refresh of `FUN_140001470`: completed; inspection reproduced unqualified imported API calls and missing library-header include.

## Performance and Process Reflection

- Elapsed work so far is approximately 45 minutes. Profile launch ran twice at about 10 seconds each. Full artifact compilation ran twice (about 6-10 seconds each); the backend test build/test took about 3 minutes and failed. One backend process had to be stopped to release the locked build DLL. No source edits have been made; time so far was spent establishing the complete diagnostic baseline and isolating one imported-call failure.

## Final Outcome

- In progress. Baseline errors are documented; failing-first regression coverage and implementation fixes remain outstanding.
