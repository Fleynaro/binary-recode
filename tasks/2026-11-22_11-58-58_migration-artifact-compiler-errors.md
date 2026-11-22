# Migration Artifact Compiler Diagnostics

## Result

The initial all-artifact materialized-source build failed with 6 MSVC errors across 5 function translation units. The next snapshots had 5 errors across 4 translation units and then 3 errors across 3 translation units. The fourth fresh migration snapshot, after applying `rewrite_native_type_id_spellings()` before ordinary type-dependent conversion, compiled and linked both requested targets with no compiler or linker errors. The earlier `RtlUnwindEx`, `WriteFile`, `GetConsoleMode`, and three pointer-assignment errors are absent in this successful output. The successful materialized-source link emitted warnings including LNK4088 (`/FORCE`, image may not run); these are reported separately. No source fixes were applied by these operational runs.

## Snapshot and Coverage

- Profile: `pnpm run dev:extension:migration`, launched from the paired frontend checkout.
- RPC instance: `op_bde6c18776b0456e8c496adab368b7a6`, backend worktree `C:\RE\re`.
- Fresh migration project: `test_analyzers_integration.exe`, rooted under `%TEMP%\re-real-migration-0aKsVm`.
- The complete indexed project contained 356 functions. `taskQueue/startDecompileAll` created task 602; final `taskQueue/status` reported 355/355 scheduled functions complete, 0 pending, 0 running, 0 failed, 0 retry-wait, and no active workers. The project index was ready at revision 13380. The 355 task total is the body-backed queue coverage; the remaining indexed function had no queued body-decompilation job.
- The generated project configuration is `recode/build/materialized_sources.json`, identical to the all-mode template `sdk/patch/materialized_sources.json.in`: `mode: all`, `includeAllHeaders: true`, no path exclusions.
- CMake selected 1,310 generated source/header files for the all-mode build.
- Post-fix project: `%TEMP%\re-real-migration-2CQGMX`; indexed functions: 356; task 602: 355/355 queued body-backed functions completed; task queue and source-tree generation idle; no decompilation failures. Its all-mode build selected 1,309 generated source/header files.
- Latest project: `%TEMP%\re-real-migration-V1t18j`; indexed functions: 356; task 602: 355/355 queued body-backed functions completed; task queue and source-tree generation idle; no decompilation failures. Its all-mode build selected 1,309 generated source/header files.
- Fourth project: `%TEMP%\re-real-migration-3BLzz0`; indexed functions: 356; task 602: 355/355 queued body-backed functions completed; task queue and source-tree generation idle; no decompilation failures. Its all-mode build selected 1,309 generated source/header files.

## Initial Baseline Diagnostics

| Group | Code | Count | Generated source locations | Diagnostic |
|---|---:|---:|---|---|
| Integer-to-pointer assignment | C2440 | 3 | `functions/FUN_14000A650/FUN_14000A650.cpp:36:56`; `functions/FUN_14000A758/FUN_14000A758.cpp:36:56`; `functions/FUN_14000A874/FUN_14000A874.cpp:40:56` | Cannot convert `int8` to `void_t *` for assignment. |
| Recovered pointer argument mismatch | C2664 | 1 | `functions/FUN_140006690/FUN_140006690.cpp:47:17` | `RtlUnwindEx` argument 2 is `int8` (`param_10->ControlPc`), but the imported signature requires `winnt_h::PVOID`. |
| Recovered handle argument mismatch | C2664 | 1 | `functions/FUN_14000AB08/FUN_14000AB08.cpp:75:29` | `WriteFile` argument 1 is `int8`, but the imported signature requires `winnt_h::HANDLE`. |
| Recovered handle argument mismatch | C2664 | 1 | `functions/FUN_14000AB08/FUN_14000AB08.cpp:108:27` | `GetConsoleMode` argument 1 is `int8`, but the imported signature requires `winnt_h::HANDLE`. |

Totals: 6 errors, comprising 3 C2440 and 3 C2664 diagnostics, in `FUN_140006690`, `FUN_14000A650`, `FUN_14000A758`, `FUN_14000A874`, and `FUN_14000AB08`.

Generated-source inspection agrees with the errors: the `RtlUnwindEx` call casts its first argument but leaves `param_10->ControlPc` raw; `GetConsoleMode` casts the output pointer but leaves `osfhnd` raw. The `WriteFile` call also passes the `osfhnd` field without a handle conversion. These remaining forms were present in the final settled snapshot.

## Post-Fix Snapshot Diagnostics

The post-fix compiler output reported 5 errors in 4 function translation units:

| Group | Code | Count | Generated source locations | Diagnostic |
|---|---:|---:|---|---|
| Integer-to-pointer assignment | C2440 | 3 | `functions/FUN_14000A650/FUN_14000A650.cpp:36:56`; `functions/FUN_14000A758/FUN_14000A758.cpp:36:56`; `functions/FUN_14000A874/FUN_14000A874.cpp:40:56` | Cannot convert `int8` to `void_t *` for assignment. |
| Recovered handle argument mismatch | C2664 | 1 | `functions/FUN_14000AB08/FUN_14000AB08.cpp:75:29` | `WriteFile` argument 1 is `int8`, but the imported signature requires `winnt_h::HANDLE`. |
| Recovered handle argument mismatch | C2664 | 1 | `functions/FUN_14000AB08/FUN_14000AB08.cpp:108:27` | `GetConsoleMode` argument 1 is `int8`, but the imported signature requires `winnt_h::HANDLE`. |

The post-fix snapshot fixes the initial `RtlUnwindEx` argument-2 mismatch: `FUN_140006690/FUN_140006690.cpp:47` now uses `reinterpret_cast<::winnt_h::PVOID>(param_10->ControlPc)`, and the final compiler output contains no corresponding C2664. The `WriteFile` and `GetConsoleMode` calls in `FUN_14000AB08` still pass `osfhnd` without a handle conversion. The three `int8`-to-`void_t *` assignments are unchanged.

## Third Snapshot Diagnostics

The latest full build reports only 3 C2440 errors in 3 function translation units:

| Group | Code | Count | Generated source locations | Diagnostic |
|---|---:|---:|---|---|
| Integer-to-pointer assignment | C2440 | 3 | `functions/FUN_14000A650/FUN_14000A650.cpp:37:56`; `functions/FUN_14000A758/FUN_14000A758.cpp:37:56`; `functions/FUN_14000A874/FUN_14000A874.cpp:41:56` | Cannot convert `int8` to `void_t *` for assignment. |

Totals: 3 errors, all C2440, across `FUN_14000A650`, `FUN_14000A758`, and `FUN_14000A874`. No C2664 or linker diagnostic was emitted in this run. The compiler output therefore confirms that the previously reported `WriteFile` and `GetConsoleMode` `__pioinfo` handle mismatches are resolved in the generated snapshot; the pointer assignments remain.

The captured compiler output also contains non-fatal warnings, including repeated RESOURCE alignment warnings (C4359), pointer-width/truncation warnings (C4311/C4312), uninitialized decompiler locals (C4700), discarded `[[nodiscard]]` results (C4834), and inconsistent DLL linkage (C4273). MSBuild reports MSB8029 when its intermediate directory is under the temporary project root. These warnings do not account for the failed builds. The third snapshot's fatal diagnostics were the 3 C2440 errors above; the fourth snapshot has no compiler errors and proceeds through link.

## Fourth Snapshot Build and Link Results

The fourth all-mode build completed successfully for both wrapper targets. It selected all 1,309 generated source/header inputs and produced:

| Target | Output | Size | Result |
|---|---|---:|---|
| `ReCodeMaterializedSources` | `recode/build/bin/ReCodeMaterializedSources.exe` | 57,856 bytes | Built and linked; LNK4088 warns the image was emitted with `/FORCE` and may not run. |
| `ReCodeImportedApiFixture` | `recode/build/bin/ReCodeImportedApiFixture.exe` | 122,880 bytes | Built and linked; no target-specific linker error. |

There were no C/C++ compiler errors and no linker errors. Remaining linker warning groups were:

| Warning | Count | Meaning |
|---|---:|---|
| LNK4006 | 2 | Duplicate `__security_cookie` and `__doserrno` definitions; the second definition is ignored. |
| LNK4217 | 1 | `_msize_base` defined in `FUN_140005B80.obj` is imported by `FUN_1400059D0.obj` in `_recalloc_base`. |
| LNK4286 | 1 | `_msize_base` defined in `FUN_140005B80.obj` is also imported by `FUN_140005BC0.obj`. |
| LNK4088 | 1 | `ReCodeMaterializedSources.exe` is emitted with `/FORCE`; the image may not run. |

MSB8029 also appeared four times for temporary intermediate/output directories. Other non-fatal generated-source warnings include C4359 alignment differences, C4700 uninitialized decompiler locals, and C4273 inconsistent DLL linkage. The successful CMake tree and both executables were retained as requested.

Inspection of the three former C2440 sites confirmed they now materialize `hFile = reinterpret_cast<decltype(hFile)>(__pioinfo[...].osfhnd);`. This is the generated-source result of the reported native type-spelling fallback and allows the complete all-mode target to compile.

## Commands and Timing

Commands were run from the indicated working directories. Windows PowerShell reported local time as UTC+05:00; UTC equivalents are supplied for comparison.

| Step | Exact command | Working directory | Timing and result |
|---|---|---|---|
| Resolve paired repositories | `scripts\show_project_paths.bat` | `C:\RE\re` | Succeeded; reported backend `C:\RE\re` and frontend `C:\RE\re-vscode`. |
| Launch migration profile | `pnpm run dev:extension:migration` | `C:\RE\re-vscode` | Command runner returned `Unknown: ChildProcess.kill` instead of a normal exit status. Follow-up RPC discovery found the live real backend, and `project/status` confirmed the fresh migration project open and analysis-ready. Backend PID 55928 started at 11:48:10 UTC (16:48:10 local), about six minutes after the profile command was issued. No relaunch was attempted. After the final compile and main-session coordination, only this task-owned backend PID was stopped. |
| Discover runtime backend | `runtime\rpc\rpc-agent.bat discover` | `C:\RE\re` | Found live instance `op_bde6c18776b0456e8c496adab368b7a6`. |
| Verify initial project | `runtime\rpc\rpc-agent.bat call op_bde6c18776b0456e8c496adab368b7a6 project/status "{}"` | `C:\RE\re` | Confirmed the fresh migration project was open and analysis-ready with 356 indexed functions. |
| Start decompilation | `runtime\rpc\rpc-agent.bat call op_bde6c18776b0456e8c496adab368b7a6 taskQueue/startDecompileAll "{}"` | `C:\RE\re` | Returned task 602 at approximately 11:53:59 UTC. Task settled completed at 355/355 by approximately 11:57:56 UTC; this includes task-queue settling while the first compilation pass ran. |
| Verify initial queue | `runtime\rpc\rpc-agent.bat call op_bde6c18776b0456e8c496adab368b7a6 taskQueue/status "{}"` | `C:\RE\re` | Final state: 356 indexed functions, 355/355 scheduled body-backed jobs, zero active, pending, failed, or retry-wait work; revision 13380. |
| First full compile | `.\build_materialized_sources.bat` | `%TEMP%\re-real-migration-0aKsVm\recode\build` | Failed with the same 6 errors in the 1,310-file all-mode selection. Approx. 2m13s from adjacent 16:54:22–16:56:35 local time samples; the project revision advanced during queue settling, so this pass was repeated. |
| Settled full compile | `.\build_materialized_sources.bat` | `%TEMP%\re-real-migration-0aKsVm\recode\build` | Failed with the same 6 errors in the same 5 translation units. Approx. 1m02s from adjacent 16:57:56–16:58:58 local time samples. This is the final stable-snapshot result. |
| Post-fix migration profile | `pnpm run dev:extension:migration` | `C:\RE\re-vscode` | Started as tracked process `bgp_203254e51001Fgjkke4pCM5U70`; fresh backend PID 13272 started at 12:07:08 UTC, approximately 2m18s after the launch request. Profile command exited after launching the VS Code migration profile; no RPC instance existed before PID 13272 appeared. |
| Post-fix full decompile | `runtime\rpc\rpc-agent.bat call op_ae5a74c3e168afe8272f83a00bf58ad6 taskQueue/startDecompileAll "{}"` | `C:\RE\re` | Task 602 completed 355/355 jobs within the first one-minute check. Final status: 356 indexed functions, 0 pending/running/failed/retry-wait tasks; source tree idle with 356 total functions and no errors. |
| Verify post-fix queue/tree | `runtime\rpc\rpc-agent.bat call op_ae5a74c3e168afe8272f83a00bf58ad6 taskQueue/status "{}"`; `runtime\rpc\rpc-agent.bat call op_ae5a74c3e168afe8272f83a00bf58ad6 source/tree/status "{}"` | `C:\RE\re` | Confirmed 355/355 queued jobs complete, 356 total functions, and idle source generation with no errors. |
| Post-fix full compile | `.\build_materialized_sources.bat` | `%TEMP%\re-real-migration-2CQGMX\recode\build` | Failed with 5 errors across 4 translation units after selecting all 1,309 source/header files. Approximate runtime under 1m36s from the 12:09:11 UTC pre-build checkpoint to the 12:10:47 UTC post-build checkpoint; exact wrapper start was not separately timestamped. The `RtlUnwindEx` C2664 disappeared; the three C2440 and two handle C2664 errors remain. |
| Latest fresh profile | `pnpm run dev:extension:migration` | `C:\RE\re-vscode` | Started as tracked process `bgp_2032f18fb001mEVXOcq1siz5jT`; fresh backend PID 45368 started at 12:18:40 UTC, about 2m56s after the profile request. Backend instance `op_b539913fb05dc55c37a960e2e3f8253c` opened `test_analyzers_integration.exe` from destination `%TEMP%\re-real-migration-V1t18j`. The launcher built successfully and exited after opening the VS Code migration profile. |
| Latest index/decompile | `runtime\rpc\rpc-agent.bat call op_b539913fb05dc55c37a960e2e3f8253c taskQueue/startDecompileAll "{}"`; `runtime\rpc\rpc-agent.bat call op_b539913fb05dc55c37a960e2e3f8253c taskQueue/status "{}"` | `C:\RE\re` | Initial status was `ready:false` with an uninitialized registry. After a 60s wait, the supported start call created task 602; by the 12:22:06 UTC check it was `completed`, 355/355, with 356 eligible/indexed functions and 0 pending/running/failed/retry-wait work. `source/tree/status` was idle at 356 functions with no errors. |
| Latest all-artifact compile | `.\build_materialized_sources.bat` | `%TEMP%\re-real-migration-V1t18j\recode\build` | Selected 1,309 read-only source/header files in `mode: all`. CMake configure/generation took 4.7s/1.4s. The wrapper failed with the three C2440 diagnostics above. End-to-end command time was bounded by the 12:22:22 UTC pre-build checkpoint and 12:25:41 UTC post-build checkpoint (under 3m20s including terminal RPC capture/handoff and build setup); the exact wrapper start was not separately timestamped. The output directory `%TEMP%\re-real-migration-V1t18j\recode\build\bin` was empty and no target executable existed. |
| Fourth fresh profile | `pnpm run dev:extension:migration` | `C:\RE\re-vscode` | Shared build succeeded; tracked profile process `bgp_2033c3766001u0E6WH4rFIkNUB`, backend PID 16352, instance `op_ca5750f73e30917614279d748b4ee513`; new migration project `%TEMP%\re-real-migration-3BLzz0`. Backend started at 12:32:33 UTC. |
| Fourth full decompile | `runtime\rpc\rpc-agent.bat call op_ca5750f73e30917614279d748b4ee513 taskQueue/startDecompileAll "{}"` | `C:\RE\re` | Task 602 completed 355/355 jobs; 356 indexed/eligible functions; zero pending/running/failed/retry-wait tasks; source tree idle with 356 total functions and no errors. |
| Fourth all-artifact compile | `.\build_materialized_sources.bat` | `%TEMP%\re-real-migration-3BLzz0\recode\build` | Succeeded with 1,309 selected source/header files. CMake configure/generation took 4.5s/0.8s. Both targets linked; no compiler or linker errors. LNK4006×2, LNK4217×1, LNK4286×1, and LNK4088×1 were emitted. Command ended by 12:47:42 UTC; from the 12:36:20 terminal-state checkpoint the complete handoff/inspection/build interval was at most 11m22s. |

The project wrapper internally ran:

```bat
cmake -S "%BUILD_SOURCE%" -B "%BUILD_BINARY%" -G "Visual Studio 18 2026" -A x64 -DRECODE_BUILD_READONLY_SOURCES_ONLY=ON
cmake --build "%BUILD_BINARY%" --config Release --target ReCodeMaterializedSources ReCodeImportedApiFixture --parallel 4 -- /verbosity:quiet
```

The first settled CMake configure selected 1,310 read-only source/header files; configure and generation took 0.8s and 0.7s. The next two failed snapshots selected 1,309 files and took 3.1s/0.7s and 4.7s/1.4s. The fourth fresh snapshot selected 1,309 files and took 4.5s/0.8s. MSVC was 19.51.36257.0. The first four wrapper attempts returned on compiler errors; the fifth completed linking and emitted both `Built` lines.

## Process and Workspace Safety

- The backend worktree contained staged and unstaged source-materialization/RPC changes before and during this run. They were preserved; no product code, tests, generated source, or project configuration was edited by this operational task.
- The frontend checkout was clean at the initial baseline.
- The generated CMake tree was isolated beneath the temporary migration project. The shared backend `build` directory was not used for artifact compilation.
- After terminal RPC capture, stopped only task-owned backend PIDs (55928, 13272, 45368, and 16352) using exact executable-path guards so the main session could use the shared build. An earlier `rpc-agent discover` listed non-owned PID 70508 in a separate worktree; it was not stopped. The immediate discovery after PID 16352 release returned `ChildProcess.kill`, but global process enumeration confirmed there were no remaining backend processes.
- Failed-pass CMake intermediate trees were removed only after capturing diagnostics and confirming their `build/bin` directories were empty. The fourth/final successful CMake tree and both executables remain intact by explicit request. All migration project/source trees remain intact.
- Initial free disk was approximately 34.5 GB; before the fourth run it was approximately 33.0 GB. After the successful build and preserving its CMake tree/executables, free disk was approximately 32.6 GB (32,593,264,640 bytes).

## Full Output

The command runner retained full output for all five wrapper attempts. The report reproduces every fatal compiler-error group from the four failed attempts and the successful fifth attempt's linker-warning groups. The successful CMake tree and both outputs are preserved under the latest temporary project build directory.
