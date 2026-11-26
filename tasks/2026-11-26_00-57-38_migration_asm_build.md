# Migration MASM Build

## Task Statement

Launch `dev:extension:migration`, decompile every function in the migrated project, then compile every generated `.asm` file through the materialized source selection configuration and link the resulting objects into an `.exe`. Compile only `.asm` inputs; exclude `.h` and `.cpp`. If compilation fails, report the compile errors in chat. If compilation succeeds but linking fails, record every linker error in this English Markdown report in detail.

## Execution Timeline

- 2026-11-26 00:57:38 UTC: Began task and created this report before running profiles or builds.
- 2026-11-26 00:57 UTC: Checked free disk space (about 30 GB available), then launched `pnpm run dev:extension:migration`; frontend/backend preparation and profile startup succeeded.
- 2026-11-26 00:58 UTC: Selected the live migration backend through `rpc-agent`; project analysis became ready and function indexing completed for 356 functions.
- 2026-11-26 00:59 UTC: Started `taskQueue/startDecompileAll`. The decompilation queue reached zero pending functions and zero failures. The source-tree refresh then completed 356/356 functions; it also drained the MASM companion queue.
- 2026-11-26 01:00 UTC: Confirmed 356 function `.cpp` files, 356 function `.asm` files, and 393 assembly inputs under the CMake-supported source families. The project contained `kernel32.def` and `user32.def`.
- 2026-11-26 01:01 UTC: Copied an assembly-only selection into both the generated project's `materialized_sources.json.in` and active `build/materialized_sources.json`: mode `selected`, headers disabled, `.asm` rules for each supported source family. Staged the required manifest-selected fallback entry.
- 2026-11-26 01:02 UTC: Configured the materialized-source CMake target with Ninja and MSVC x64. CMake confirmed 393 selected inputs and zero `.h/.cpp` inputs.
- 2026-11-26 01:03 UTC: Built all 393 MASM objects and generated `kernel32.lib` and `user32.lib` from the two `.def` files. The C++ linker driver then reported 138 unresolved symbols in 289 LNK diagnostics; the complete diagnostic list is appended below.
- 2026-11-26 01:07 UTC: Verified the response file includes both import libraries, no unresolved `__imp_*` symbols remain, and no `.exe` was produced. Recorded all linker diagnostics and passed `git diff --check`.
- 2026-11-26 01:56:03 UTC: Began iteration 2 as a validator only. Confirmed there was no active Ninja or new profile command, verified PID 13488 was the authorized isolated `C:\RE\re\build\recode-backend.exe`, stopped only that process, and coordinated pass ownership on the shared board.
- 2026-11-26 01:56-01:58 UTC: The first migration-profile invocation used the named pass-1 project directory. The launcher recognized its existing `.recode/project.json` and switched to ready/reopen mode; this invocation is excluded from pass-2 migration validation. The first profile's build succeeded and its backend was left running.
- 2026-11-26 01:59 UTC: Started a second `pnpm run dev:extension:migration` without `--project-dir`. It created fresh destination `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EQaKsL` from the bundled GZF fixture. The selected migration backend was PID 32052.
- 2026-11-26 02:02:22 UTC: `project/status` reported ready, and `taskQueue/status` showed 356 eligible functions with 355 pending artifacts. Started the documented `taskQueue/startDecompileAll` coordinator (task 667).
- 2026-11-26 02:07 UTC: Confirmed the coordinator completed 355/355 with zero failures. Read-only SQLite reported all 366 MASM tasks completed: 1 section-inventory refresh, 356 function companions, and 9 mapped data sections. Physical counts matched: 356 function `.asm`, nine mapped section `.asm`, and 29 global `.asm` files.
- 2026-11-26 02:08:51-02:08:56 UTC: Configured a fresh Ninja/MSVC x64 tree. CMake selected 395 MASM inputs (including the staged fallback entry) and explicitly stated no `.h` or `.cpp` files would compile.
- 2026-11-26 02:09:29-02:09:31 UTC: The iteration-2 build stopped during MASM compilation at `FUN_140001150.asm:43` with A2076. The linker was not reached; the `.exe` does not exist. The full output is retained in the fresh project's `build/iteration-2-build.log` and reproduced below.

## Implementation Details

- Configured the generated project's `sdk/patch/materialized_sources.json.in` and `build/materialized_sources.json` for MASM-only selection. The selected paths were `asm`, `functions`, `globals`, and `types` where present, each restricted to `.asm`; `includeAllHeaders` was `false`. The separate SDK template under the repository was not changed.
- Iteration 2 made no repository implementation changes. On the fresh bundled-GZF project, both generated manifests used mode `selected`, `includeAllHeaders=false`, and `.asm`-only recursive rules for `asm`, `functions`, `classes`, `globals`, and `types`. The nine mapped section inputs were `Headers.asm`, `_RDATA.asm`, `data.asm`, `data_rva_140017c00.asm`, `fptable.asm`, `pdata.asm`, `rdata.asm`, `reloc.asm`, and `rsrc.asm`; the documented fallback `recode_materialized_entry.asm` was staged separately, not counted as a mapped section.
- The MASM-only executable had previously selected MASM as its own linker language, which invokes `ml64` with link options. Set the read-only executable's `LINKER_LANGUAGE` to `CXX` for all selections in [`sdk/patch/recode_materialized_sources.cmake`](../sdk/patch/recode_materialized_sources.cmake). This keeps assembly compilation on `ml64` and routes the final object set through MSVC `link.exe` and CRT startup. Updated [`sdk/patch/README.md`](../sdk/patch/README.md) to document the driver selection.
- The existing CMake rule scans `libs/*.def`, creates an import library for each file, and links the generated libraries into `ReCodeMaterializedSources`. This run generated `kernel32.lib` and `user32.lib`; both were present in the response file.

## Problems and Resolutions

- The generated Visual Studio batch build had previously failed to create nested MASM object directories for sources outside the CMake source directory. This run used the same materialized-source CMake target and manifest with Ninja, which compiled all selected assembly inputs successfully and allowed the actual MSVC linker to run.
- The final link failed with 138 unique unresolved external symbols (289 error diagnostics, including repeats and the final LNK1120 summary). The import libraries were generated and linked; no unresolved `__imp_*` symbol was reported. The unresolved set includes project globals referenced by function assembly but defined in excluded `.cpp` files, PE metadata/section symbols, and other data/vftable symbols. See the complete diagnostic appendix below.
- Compilation produced no MASM errors. No executable was produced because of the unresolved externals.
- Automatic command review rejected deleting the temporary build log and launch scripts after their diagnostics were copied into this report. Those small files remain in the system temporary directory.
- Iteration 2's first profile command reopened the pass-1 project instead of rerunning migration because the destination contained a valid project marker. The mode switch was confirmed in launcher code/logs, and a fresh no-argument migration was launched without deleting or modifying the pass-1 project.
- Iteration 2's Ninja build stopped on generated `CALL 140001150h` in `functions/_global/FUN_140001150/FUN_140001150.asm`; ML64 A2076 requires a label as the call destination. No implementation or generated function source was changed and the build was not retried, because the assignment was validation-only. No linker diagnostics were produced in pass 2.

## Validation

- `pnpm run dev:extension:migration`: passed; the profile started successfully and imported the fixture project.
- `project/status`: `analysisStatus=ready`.
- `taskQueue/status`: 356 total/eligible functions, 355/355 parent-task progress, zero pending functions, zero failed tasks. `source/tree` reported `state=complete`, 356/356 functions, zero source errors. SQLite task counts showed 356 completed `decompile_function` jobs and 356 completed `regenerate_masm_companion` jobs.
- Generated file counts: 356 function `.cpp`, 356 function `.asm`, 393 CMake-selected `.asm` across `asm/`, `functions/`, `globals/`, and `types/`. The additional `.asm` under `sdk/patch` is a template, not a build input.
- CMake configure command (Visual Studio developer environment): `cmake -S <migration-root>/recode/build -B <migration-root>/recode/build/.ninja-masm-only -G Ninja -DRECODE_BUILD_READONLY_SOURCES_ONLY=ON`. Configure output: “Selected 393 read-only .h/.cpp/.asm files” and “MASM-only; ... compile no .h or .cpp files.”
- Build command: `cmake --build <migration-root>/recode/build/.ninja-masm-only --target ReCodeMaterializedSources --parallel 4`. It assembled 393 objects, generated two import libraries, and reached `link.exe`; the link failed with LNK2001/LNK2019 and LNK1120, detailed in the appendix.
- The linker response file contained `generated_import_libraries/kernel32.lib` and `generated_import_libraries/user32.lib`. The generated executable does not exist after the failed link.
- `git diff --check`: passed.
- Iteration 2 used the fresh destination `...\re-real-migration-EQaKsL`; logging prerequisites were verified before RPC (`RECODE_LOG_LEVEL` and TRACE component overrides from dotenv, confirmed by startup telemetry sources). `taskQueue/status` completed task 667 at 355/355 with zero failures; SQLite queue counts were decompilation 1,724 completed and MASM 366 completed, with no pending, running, retry, or failed work. `source/tree/status` was idle with no reported errors.
- Iteration-2 generated assembly counts were 356 function files, 9 mapped section files, 29 global files, and one staged entry shim (395 selected `.asm` total). The `classes` directory did not exist; `types` had zero `.asm` files. The manifests still contain `.asm`-only rules for both families. `kernel32.def` and `user32.def` produced their import libraries in the Ninja build log.
- Iteration-2 configure command, in the Visual Studio 2026 x64 developer environment: `cmake -S "<fresh-root>\recode\build" -B "<fresh-root>\recode\build\.ninja-masm-only" -G Ninja -DRECODE_BUILD_READONLY_SOURCES_ONLY=ON`. CMake selected 395 inputs and confirmed no `.h` or `.cpp` compilation. Full log: `<fresh-root>\recode\build\iteration-2-configure.log` (2,424 bytes; log span 4.56 seconds).
- Iteration-2 build command: `cmake --build "<fresh-root>\recode\build\.ninja-masm-only" --target ReCodeMaterializedSources --parallel 4`. ML64 failed on `...\functions\_global\FUN_140001150\FUN_140001150.asm(43): error A2076: jump destination must specify a label`; Ninja stopped before `link.exe`. Full log: `<fresh-root>\recode\build\iteration-2-build.log` (52,446 bytes; log span 1.60 seconds). No pass-2 LNK diagnostics exist. The target's expected path, `...\recode\build\bin\ReCodeMaterializedSources.exe`, is absent.
- Focused source-materialization data-section, RPC MASM, project queue, and `NativeFunctionReportGeneration` E2E tests were not run in iteration 2 because its validation plan required a successful link before those checks.

## Performance and Process Reflection

- Task elapsed time through the final report is approximately 9 minutes 20 seconds (00:57:38-01:07 UTC). Editing the manifest/CMake/docs and report took about 2 minutes; profile startup and backend build about 20 seconds; indexing, decompilation, and source refresh about 50 seconds; CMake configure about 3 seconds; MASM compile/import-library generation/link about 4 seconds. Remaining time was spent inspecting generated counts, queue state, the linker response file, and error diagnostics.
- The migration profile and full decompilation were each run once. CMake configure was run twice: first to inspect the manifest selection, then after copying the generic C++ linker-driver fix into the generated SDK. The complete materialized-source build was run once. No compile retry was needed.
- The Ninja generator was chosen because the generated Visual Studio project had previously failed before MASM compilation while creating nested object output paths. Ninja completed all assembly steps, so the observed final errors are genuine linker diagnostics rather than assembler/generator failures.
- No parallel agents or worktrees were used. For similar tasks, using a short, task-specific build tree and capturing the full linker output to a log before parsing would reduce path/tooling retries and avoid truncating diagnostics in chat.
- Iteration 2 lasted approximately 15 minutes 18 seconds (01:56:03-02:11:21 UTC at final inspection). The task coordinator ran once and drained within the single 25-second wait window. CMake configure ran once (4.56-second log span); the actual Ninja build ran once and failed in 1.60 seconds of captured log time. The migration profile command ran twice: the first was a ready-mode misroute caught before validation, and the second created the fresh migration. Report/manifest editing and investigation together took an estimated 5 minutes; profile startup/migration and queue waiting took about 4 minutes; configure/build took under 10 seconds; the remainder was spent reading outputs, checking exact queue/file counts, coordinating, and updating the reports.
- Iteration-2 tooling retries/failures: `Wait-Process -Id 35748 -Timeout 600` returned immediately because the launcher PID had already exited (recovered by checking the tracked process); a direct Python `-c` SQLite query was malformed by PowerShell quoting (recovered with a base64-encoded read-only query); one `taskQueue/runs` call was rejected with usage text due nested-JSON quoting (the completed status was independently confirmed through `taskQueue/status` and SQLite); terminal `rg` was not installed (Glob plus read-only file-count queries supplied counts); an initial PowerShell count enumerated strings instead of an array and was corrected; the first Ninja preflight matched its own PowerShell command line and exited 3 before starting Ninja, then succeeded after excluding its own PID. Each was a short tooling/setup failure under 10 seconds; none altered source or build inputs.
- No focused tests ran in iteration 2 because compilation failed before linking. The task's rule made those tests conditional on a successful link. The pass-1 full linker audit was not repeated.

## Final Outcome

- All 356 functions were decompiled and all 393 selected `.asm` files compiled successfully. The two `.def` files generated import `.lib` files and those libraries were passed to the linker.
- Linking failed with 138 unresolved symbols, so no `.exe` was created. There were no compilation errors. The full 289-line LNK diagnostic list follows this report's summary.
- Iteration 2 verified a fresh 356-function migration and the additional virtual-tail section, selected 395 assembly files including the documented fallback entry, and generated both `.def` import libraries. Compilation failed at `FUN_140001150.asm:43` with ML64 A2076 before linking, so this pass has no LNK diagnostics and no executable. The tests conditioned on successful linking were not run. The recovered-source entrypoint caveat remains: this fixture has no recovered `main`; the selected MASM fallback only supports a link-only validation artifact, which must not be run as a behavior-equivalent executable.

## Complete Linker Error Diagnostics

The Ninja/MSVC link step emitted 289 error diagnostics: LNK1120: 1 diagnostic(s), LNK2001: 184 diagnostic(s), LNK2019: 104 diagnostic(s). LNK1120 reports 138 unresolved externals. The following block contains every LNK diagnostic line from the build log; repeated references are preserved. The executable path is normalized to avoid recording a machine-specific temporary directory.

```text
Headers.asm.obj : error LNK2001: unresolved external symbol "unsigned int __IMPORT_DESCRIPTOR_KERNEL32" (?__IMPORT_DESCRIPTOR_KERNEL32@@3IA)
Headers.asm.obj : error LNK2001: unresolved external symbol "struct PE::IMAGE::DIRECTORY_ENTRY_EXPORT _edata" (?_edata@@3UDIRECTORY_ENTRY_EXPORT@IMAGE@PE@@A)
Headers.asm.obj : error LNK2001: unresolved external symbol "struct PE::IMAGE::LOAD_CONFIG_DIRECTORY64 _load_config_used" (?_load_config_used@@3ULOAD_CONFIG_DIRECTORY64@IMAGE@PE@@A)
FUN_1400013C0.asm.obj : error LNK2001: unresolved external symbol "int engine_selector" (?engine_selector@@3HA)
FUN_1400018B0.asm.obj : error LNK2001: unresolved external symbol "int engine_selector" (?engine_selector@@3HA)
FUN_140001C30.asm.obj : error LNK2001: unresolved external symbol "int engine_selector" (?engine_selector@@3HA)
Headers.asm.obj : error LNK2001: unresolved external symbol "int engine_selector" (?engine_selector@@3HA)
rdata.asm.obj : error LNK2001: unresolved external symbol "int engine_selector" (?engine_selector@@3HA)
FUN_140001360.asm.obj : error LNK2001: unresolved external symbol "int engine_selector" (?engine_selector@@3HA)
FUN_140001390.asm.obj : error LNK2001: unresolved external symbol "int engine_selector" (?engine_selector@@3HA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * _xdata" (?_xdata@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned int switchD::n_1400011f9::switchdataD_140001234" (?switchdataD_140001234@n_1400011f9@switchD@@3IA)
FUN_140006690.asm.obj : error LNK2001: unresolved external symbol "unsigned int switchD::n_1400011f9::switchdataD_140001234" (?switchdataD_140001234@n_1400011f9@switchD@@3IA)
FUN_140007214.asm.obj : error LNK2001: unresolved external symbol "unsigned int switchD::n_1400011f9::switchdataD_140001234" (?switchdataD_140001234@n_1400011f9@switchD@@3IA)
FUN_140001630.asm.obj : error LNK2001: unresolved external symbol "unsigned int switchD::n_1400011f9::switchdataD_140001234" (?switchdataD_140001234@n_1400011f9@switchD@@3IA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_10" (?xdatasym_10@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_11" (?xdatasym_11@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_12" (?xdatasym_12@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_2" (?xdatasym_2@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_3" (?xdatasym_3@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_4" (?xdatasym_4@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_5" (?xdatasym_5@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_6" (?xdatasym_6@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_7" (?xdatasym_7@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_8" (?xdatasym_8@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_9" (?xdatasym_9@@3PAEA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned char * xdatasym_" (?xdatasym_@@3PAEA)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct _CONTEXT_ GS_ContextRecord" (?GS_ContextRecord@@3U_CONTEXT_@@A)
FUN_140008D50.asm.obj : error LNK2001: unresolved external symbol "struct _CONTEXT_ GS_ContextRecord" (?GS_ContextRecord@@3U_CONTEXT_@@A)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct EXCEPTION::RECORD_conflict GS_ExceptionRecord" (?GS_ExceptionRecord@@3URECORD_conflict@EXCEPTION@@A)
FUN_140008D50.asm.obj : error LNK2001: unresolved external symbol "struct EXCEPTION::RECORD_conflict GS_ExceptionRecord" (?GS_ExceptionRecord@@3URECORD_conflict@EXCEPTION@@A)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct ehdata_h::TypeDescriptor std_::bad::exception::RTTI::Type_Descriptor" (?Type_Descriptor@RTTI@exception@bad@std_@@3UTypeDescriptor@ehdata_h@@A)
FUN_140008814.asm.obj : error LNK2001: unresolved external symbol "struct ehdata_h::TypeDescriptor std_::bad::exception::RTTI::Type_Descriptor" (?Type_Descriptor@RTTI@exception@bad@std_@@3UTypeDescriptor@ehdata_h@@A)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct ehdata_h::TypeDescriptor std_::exception::RTTI::Type_Descriptor" (?Type_Descriptor@RTTI@exception@std_@@3UTypeDescriptor@ehdata_h@@A)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct ehdata_h::TypeDescriptor type::info::RTTI::Type_Descriptor" (?Type_Descriptor@RTTI@info@type@@3UTypeDescriptor@ehdata_h@@A)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct EngineConfig engine_config" (?engine_config@@3UEngineConfig@@A)
FUN_140002190.asm.obj : error LNK2001: unresolved external symbol "unsigned __int64 engine_global_ticks" (?engine_global_ticks@@3_KA)
rdata.asm.obj : error LNK2001: unresolved external symbol "unsigned __int64 engine_global_ticks" (?engine_global_ticks@@3_KA)
FUN_140001470.asm.obj : error LNK2001: unresolved external symbol "unsigned __int64 engine_global_ticks" (?engine_global_ticks@@3_KA)
FUN_1400018B0.asm.obj : error LNK2001: unresolved external symbol "unsigned __int64 engine_global_ticks" (?engine_global_ticks@@3_KA)
FUN_140001C30.asm.obj : error LNK2001: unresolved external symbol "unsigned __int64 engine_global_ticks" (?engine_global_ticks@@3_KA)
FUN_1400021C0.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001C30.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001070.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001090.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140002140.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001390.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_1400013C0.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_1400013F0.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001890.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001060.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_1400012B0.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001340.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001360.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
rdata.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001000.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001020.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
FUN_140001040.asm.obj : error LNK2001: unresolved external symbol "unsigned int engine_state" (?engine_state@@3IA)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotHeapNode * snapshot::heap_graph_published" (?heap_graph_published@snapshot@@3PEAUSnapshotHeapNode@@EA)
FUN_140001550.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotHeapNode * snapshot::heap_graph_published" (?heap_graph_published@snapshot@@3PEAUSnapshotHeapNode@@EA)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotFileTime * snapshot::heap_published_object" (?heap_published_object@snapshot@@3PEAUSnapshotFileTime@@EA)
FUN_140001500.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotFileTime * snapshot::heap_published_object" (?heap_published_object@snapshot@@3PEAUSnapshotFileTime@@EA)
rdata.asm.obj : error LNK2001: unresolved external symbol "unsigned int snapshot::output::only_global" (?only_global@output@snapshot@@3IA)
FUN_1400015D0.asm.obj : error LNK2001: unresolved external symbol "unsigned int snapshot::output::only_global" (?only_global@output@snapshot@@3IA)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotLinkNode snapshot::retarget_new" (?retarget_new@snapshot@@3USnapshotLinkNode@@A)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotLinkNode snapshot::retarget_old" (?retarget_old@snapshot@@3USnapshotLinkNode@@A)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotLinkNode * snapshot::retarget_replacement" (?retarget_replacement@snapshot@@3PEAUSnapshotLinkNode@@EA)
FUN_140001840.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotLinkNode * snapshot::retarget_replacement" (?retarget_replacement@snapshot@@3PEAUSnapshotLinkNode@@EA)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotLinkNode snapshot::retarget_root" (?retarget_root@snapshot@@3USnapshotLinkNode@@A)
FUN_140001840.asm.obj : error LNK2001: unresolved external symbol "struct SnapshotLinkNode snapshot::retarget_root" (?retarget_root@snapshot@@3USnapshotLinkNode@@A)
FUN_140002FD0.asm.obj : error LNK2019: unresolved external symbol "long acrt::locale::changed_data" (?changed_data@locale@acrt@@3JA) referenced in function "void __cdecl acrt::set_locale_changed(void)" (?set_locale_changed@acrt@@YAXXZ)
FUN_140003FD8.asm.obj : error LNK2001: unresolved external symbol "long acrt::locale::changed_data" (?changed_data@locale@acrt@@3JA)
FUN_140002828.asm.obj : error LNK2001: unresolved external symbol "long acrt::locale::changed_data" (?changed_data@locale@acrt@@3JA)
FUN_140009BD8.asm.obj : error LNK2001: unresolved external symbol "long acrt::locale::changed_data" (?changed_data@locale@acrt@@3JA)
FUN_14000A004.asm.obj : error LNK2001: unresolved external symbol "long acrt::locale::changed_data" (?changed_data@locale@acrt@@3JA)
FUN_14000A004.asm.obj : error LNK2019: unresolved external symbol "struct crt::locale::pointers acrt::initial_locale_pointers" (?initial_locale_pointers@acrt@@3Upointers@locale@crt@@A) referenced in function "int __cdecl fclose(struct _iobuf *)" (?fclose@@YAHPEAU_iobuf@@@Z)
FUN_140003FD8.asm.obj : error LNK2001: unresolved external symbol "struct crt::locale::pointers acrt::initial_locale_pointers" (?initial_locale_pointers@acrt@@3Upointers@locale@crt@@A)
FUN_140002828.asm.obj : error LNK2001: unresolved external symbol "struct crt::locale::pointers acrt::initial_locale_pointers" (?initial_locale_pointers@acrt@@3Upointers@locale@crt@@A)
FUN_140004384.asm.obj : error LNK2001: unresolved external symbol "struct crt::locale::pointers acrt::initial_locale_pointers" (?initial_locale_pointers@acrt@@3Upointers@locale@crt@@A)
FUN_140009BD8.asm.obj : error LNK2001: unresolved external symbol "struct crt::locale::pointers acrt::initial_locale_pointers" (?initial_locale_pointers@acrt@@3Upointers@locale@crt@@A)
FUN_140006690.asm.obj : error LNK2019: unresolved external symbol "struct EXCEPTION::RECORD_ ExceptionTemplate" (?ExceptionTemplate@@3URECORD_@EXCEPTION@@A) referenced in function "void __cdecl FrameHandler3_ns::UnwindNestedFrames(unsigned __int64 *,struct EHExceptionRecord_ *,struct _CONTEXT_ *,unsigned __int64 *,void *,struct _s_FuncInfo *,int,int,struct _s_HandlerType *,struct _xDISPATCHER_CONTEXT *,unsigned char)" (?UnwindNestedFrames@FrameHandler3_ns@@YAXPEA_KPEAUEHExceptionRecord_@@PEAU_CONTEXT_@@0PEAXPEAU_s_FuncInfo@@HHPEAU_s_HandlerType@@PEAU_xDISPATCHER_CONTEXT@@E@Z)
FUN_140001290.asm.obj : error LNK2019: unresolved external symbol "void * engine_callbacks" (?engine_callbacks@@3PEAXEA) referenced in function "unsigned int __cdecl invoke_callback(unsigned int,unsigned int)" (?invoke_callback@@YAIII@Z)
FUN_140001720.asm.obj : error LNK2001: unresolved external symbol "void * engine_callbacks" (?engine_callbacks@@3PEAXEA)
FUN_140001470.asm.obj : error LNK2019: unresolved external symbol "char const * const engine_banner" (?engine_banner@@3QBDB) referenced in function "void __cdecl system_calls(void)" (?system_calls@@YAXXZ)
FUN_140001C30.asm.obj : error LNK2001: unresolved external symbol "char const * const engine_banner" (?engine_banner@@3QBDB)
FUN_1400018B0.asm.obj : error LNK2019: unresolved external symbol "unsigned int __real_40000000" (?__real_40000000@@3IA) referenced in function "unsigned int __cdecl engine_tick(int,signed char *)" (?engine_tick@@YAIHPEAC@Z)
FUN_1400018B0.asm.obj : error LNK2019: unresolved external symbol "unsigned int engine_static_cache" (?engine_static_cache@@3IA) referenced in function "unsigned int __cdecl engine_tick(int,signed char *)" (?engine_tick@@YAIHPEAC@Z)
FUN_1400028C4.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64_ acrt::invalid_parameter_handler" (?invalid_parameter_handler@acrt@@3Uglobal_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64_@state@dual@state_management@crt@@A) referenced in function "void __cdecl _invalid_parameter_internal(unsigned short *,unsigned short *,unsigned short *,unsigned int,unsigned __int64,struct crt::cached_ptd_host_ *)" (?_invalid_parameter_internal@@YAXPEAG00I_KPEAUcached_ptd_host_@crt@@@Z)
FUN_140002AD8.asm.obj : error LNK2019: unresolved external symbol "unsigned long doserrno_no_memory" (?doserrno_no_memory@@3KA) referenced in function "unsigned long * __cdecl __doserrno(void)" (?__doserrno@@YAPEAKXZ)
FUN_140002AFC.asm.obj : error LNK2019: unresolved external symbol "int errno_no_memory" (?errno_no_memory@@3HA) referenced in function "int * __cdecl _errno(void)" (?_errno@@YAPEAHXZ)
FUN_140002B38.asm.obj : error LNK2019: unresolved external symbol "unsigned int __abort_behavior" (?__abort_behavior@@3IA) referenced in function "void __cdecl abort(void)" (?abort@@YAXXZ)
FUN_140004F98.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global___crt_locale_data__ acrt::current_locale_data" (?current_locale_data@acrt@@3Uglobal___crt_locale_data__@state@dual@state_management@crt@@A) referenced in function "void __cdecl acrt::update_locale_info_explicit(struct acrt::ptd *,struct crt::locale::data * *,unsigned __int64)" (?update_locale_info_explicit@acrt@@YAXPEAUptd@1@PEAPEAUdata@locale@crt@@_K@Z)
FUN_140002F60.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_locale_data__ acrt::current_locale_data" (?current_locale_data@acrt@@3Uglobal___crt_locale_data__@state@dual@state_management@crt@@A)
FUN_140002C18.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_locale_data__ acrt::current_locale_data" (?current_locale_data@acrt@@3Uglobal___crt_locale_data__@state@dual@state_management@crt@@A)
FUN_140002DA0.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_locale_data__ acrt::current_locale_data" (?current_locale_data@acrt@@3Uglobal___crt_locale_data__@state@dual@state_management@crt@@A)
FUN_14000396C.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_locale_data__ acrt::current_locale_data" (?current_locale_data@acrt@@3Uglobal___crt_locale_data__@state@dual@state_management@crt@@A)
FUN_140004F64.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_locale_data__ acrt::current_locale_data" (?current_locale_data@acrt@@3Uglobal___crt_locale_data__@state@dual@state_management@crt@@A)
FUN_140002C18.asm.obj : error LNK2019: unresolved external symbol "struct crt::signal_action_t * acrt::exception_action_table" (?exception_action_table@acrt@@3PAUsignal_action_t@crt@@A) referenced in function "void __cdecl construct_ptd_array(struct acrt::ptd *)" (?construct_ptd_array@@YAXPEAUptd@acrt@@@Z)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "struct crt::multibyte_data acrt::initial_multibyte_data" (?initial_multibyte_data@acrt@@3Umultibyte_data@crt@@A) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_140003E08.asm.obj : error LNK2001: unresolved external symbol "struct crt::multibyte_data acrt::initial_multibyte_data" (?initial_multibyte_data@acrt@@3Umultibyte_data@crt@@A)
FUN_140002C18.asm.obj : error LNK2001: unresolved external symbol "struct crt::multibyte_data acrt::initial_multibyte_data" (?initial_multibyte_data@acrt@@3Umultibyte_data@crt@@A)
FUN_1400040F4.asm.obj : error LNK2001: unresolved external symbol "struct crt::multibyte_data acrt::initial_multibyte_data" (?initial_multibyte_data@acrt@@3Umultibyte_data@crt@@A)
FUN_140004384.asm.obj : error LNK2001: unresolved external symbol "struct crt::multibyte_data acrt::initial_multibyte_data" (?initial_multibyte_data@acrt@@3Umultibyte_data@crt@@A)
FUN_1400045F4.asm.obj : error LNK2001: unresolved external symbol "struct crt::multibyte_data acrt::initial_multibyte_data" (?initial_multibyte_data@acrt@@3Umultibyte_data@crt@@A)
FUN_140002CE8.asm.obj : error LNK2019: unresolved external symbol "unsigned long acrt::flsindex" (?flsindex@acrt@@3KA) referenced in function "struct acrt::ptd * __cdecl internal_get_ptd_head_slow(void)" (?internal_get_ptd_head_slow@@YAPEAUptd@acrt@@XZ)
FUN_140002E24.asm.obj : error LNK2001: unresolved external symbol "unsigned long acrt::flsindex" (?flsindex@acrt@@3KA)
FUN_140002E68.asm.obj : error LNK2001: unresolved external symbol "unsigned long acrt::flsindex" (?flsindex@acrt@@3KA)
FUN_140002EF8.asm.obj : error LNK2001: unresolved external symbol "unsigned long acrt::flsindex" (?flsindex@acrt@@3KA)
FUN_140002DA0.asm.obj : error LNK2019: unresolved external symbol "struct crt::locale::data acrt::initial_locale_data" (?initial_locale_data@acrt@@3Udata@locale@crt@@A) referenced in function "void __cdecl replace_current_thread_locale_nolock(struct acrt::ptd *,struct crt::locale::data *)" (?replace_current_thread_locale_nolock@@YAXPEAUptd@acrt@@PEAUdata@locale@crt@@@Z)
FUN_1400039DC.asm.obj : error LNK2001: unresolved external symbol "struct crt::locale::data acrt::initial_locale_data" (?initial_locale_data@acrt@@3Udata@locale@crt@@A)
FUN_140002F60.asm.obj : error LNK2001: unresolved external symbol "struct crt::locale::data acrt::initial_locale_data" (?initial_locale_data@acrt@@3Udata@locale@crt@@A)
FUN_140003218.asm.obj : error LNK2019: unresolved external symbol "char const * const s_CorExitProcess" (?s_CorExitProcess@@3QBDB) referenced in function "void __cdecl try_cor_exit_process(unsigned int)" (?try_cor_exit_process@@YAXI@Z)
FUN_140003218.asm.obj : error LNK2019: unresolved external symbol "char const * const u_mscoree_dll" (?u_mscoree_dll@@3QBDB) referenced in function "void __cdecl try_cor_exit_process(unsigned int)" (?try_cor_exit_process@@YAXI@Z)
FUN_140003300.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_void____cdecl_int_ abort_action" (?abort_action@@3Uglobal_void____cdecl_int_@state@dual@state_management@crt@@A) referenced in function "int __cdecl raise(int)" (?raise@@YAHH@Z)
FUN_140003288.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_void____cdecl_int_ abort_action" (?abort_action@@3Uglobal_void____cdecl_int_@state@dual@state_management@crt@@A)
FUN_140003300.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_void____cdecl_int_ ctrlbreak_action" (?ctrlbreak_action@@3Uglobal_void____cdecl_int_@state@dual@state_management@crt@@A) referenced in function "int __cdecl raise(int)" (?raise@@YAHH@Z)
FUN_140003300.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_void____cdecl_int_ ctrlc_action" (?ctrlc_action@@3Uglobal_void____cdecl_int_@state@dual@state_management@crt@@A) referenced in function "int __cdecl raise(int)" (?raise@@YAHH@Z)
FUN_140003300.asm.obj : error LNK2019: unresolved external symbol "unsigned __int64 acrt::signal_action_first_fpe_index" (?signal_action_first_fpe_index@acrt@@3_KA) referenced in function "int __cdecl raise(int)" (?raise@@YAHH@Z)
FUN_140003300.asm.obj : error LNK2019: unresolved external symbol "unsigned __int64 acrt::signal_action_fpe_count" (?signal_action_fpe_count@acrt@@3_KA) referenced in function "int __cdecl raise(int)" (?raise@@YAHH@Z)
FUN_140003300.asm.obj : error LNK2019: unresolved external symbol "unsigned __int64 acrt::signal_action_table_count" (?signal_action_table_count@acrt@@3_KA) referenced in function "int __cdecl raise(int)" (?raise@@YAHH@Z)
FUN_140003300.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_void____cdecl_int_ term_action" (?term_action@@3Uglobal_void____cdecl_int_@state@dual@state_management@crt@@A) referenced in function "int __cdecl raise(int)" (?raise@@YAHH@Z)
FUN_140005430.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140005450.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_1400053F0.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140005B80.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140005BD0.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140005400.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140003560.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_1400035E0.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140003630.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140004CB0.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140003A7C.asm.obj : error LNK2019: unresolved external symbol "char const * const u_api_ms" (?u_api_ms@@3QBDB) referenced in function "void * __cdecl try_get_function_slow(enum anon::n_391CF84C::function_id,signed char *,enum anon::n_391CF84C::module_id *,enum anon::n_391CF84C::module_id *)" (?try_get_function_slow@@YAPEAXW4function_id@n_391CF84C@anon@@PEACPEAW4module_id@23@2@Z)
FUN_1400088CC.asm.obj : error LNK2001: unresolved external symbol "char const * const u_api_ms" (?u_api_ms@@3QBDB)
FUN_140003A7C.asm.obj : error LNK2019: unresolved external symbol "char const * const u_ext_ms" (?u_ext_ms@@3QBDB) referenced in function "void * __cdecl try_get_function_slow(enum anon::n_391CF84C::function_id,signed char *,enum anon::n_391CF84C::module_id *,enum anon::n_391CF84C::module_id *)" (?try_get_function_slow@@YAPEAXW4function_id@n_391CF84C@anon@@PEACPEAW4module_id@23@2@Z)
FUN_140003CB0.asm.obj : error LNK2001: unresolved external symbol "char const * const u_ext_ms" (?u_ext_ms@@3QBDB)
FUN_140004074.asm.obj : error LNK2019: unresolved external symbol "int fSystemSet" (?fSystemSet@@3HA) referenced in function "int __cdecl getSystemCP(int)" (?getSystemCP@@YAHH@Z)
FUN_140004728.asm.obj : error LNK2001: unresolved external symbol "int fSystemSet" (?fSystemSet@@3HA)
FUN_140004F98.asm.obj : error LNK2019: unresolved external symbol "int __globallocalestatus" (?__globallocalestatus@@3HA) referenced in function "void __cdecl acrt::update_locale_info_explicit(struct acrt::ptd *,struct crt::locale::data * *,unsigned __int64)" (?update_locale_info_explicit@acrt@@YAXPEAUptd@1@PEAPEAUdata@locale@crt@@_K@Z)
FUN_140004FD0.asm.obj : error LNK2001: unresolved external symbol "int __globallocalestatus" (?__globallocalestatus@@3HA)
FUN_140005004.asm.obj : error LNK2001: unresolved external symbol "int __globallocalestatus" (?__globallocalestatus@@3HA)
FUN_140004384.asm.obj : error LNK2001: unresolved external symbol "int __globallocalestatus" (?__globallocalestatus@@3HA)
FUN_1400045F4.asm.obj : error LNK2001: unresolved external symbol "int __globallocalestatus" (?__globallocalestatus@@3HA)
FUN_14000396C.asm.obj : error LNK2001: unresolved external symbol "int __globallocalestatus" (?__globallocalestatus@@3HA)
FUN_140004F64.asm.obj : error LNK2001: unresolved external symbol "int __globallocalestatus" (?__globallocalestatus@@3HA)
FUN_140004728.asm.obj : error LNK2019: unresolved external symbol "struct code_page_info * __rgcode_page_info" (?__rgcode_page_info@@3PAUcode_page_info@@A) referenced in function "int __cdecl _setmbcp_nolock(int,struct crt::multibyte_data *)" (?_setmbcp_nolock@@YAHHPEAUmultibyte_data@crt@@@Z)
FUN_140004728.asm.obj : error LNK2019: unresolved external symbol "char const * const __rgctypeflag" (?__rgctypeflag@@3QBDB) referenced in function "int __cdecl _setmbcp_nolock(int,struct crt::multibyte_data *)" (?_setmbcp_nolock@@YAHHPEAUmultibyte_data@crt@@@Z)
FUN_140004728.asm.obj : error LNK2019: unresolved external symbol "wchar_t * * _mb_locale_names" (?_mb_locale_names@@3PAPEA_WA) referenced in function "int __cdecl _setmbcp_nolock(int,struct crt::multibyte_data *)" (?_setmbcp_nolock@@YAHHPEAUmultibyte_data@crt@@@Z)
FUN_140005300.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_int____cdecl_unsigned___int64_ acrt::new_handler" (?new_handler@acrt@@3Uglobal_int____cdecl_unsigned___int64_@state@dual@state_management@crt@@A) referenced in function "struct func::__cdecl_int_ulong64 * __cdecl _query_new_handler(void)" (?_query_new_handler@@YAPEAU__cdecl_int_ulong64@func@@XZ)
FUN_140005340.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_int____cdecl_unsigned___int64_ acrt::new_handler" (?new_handler@acrt@@3Uglobal_int____cdecl_unsigned___int64_@state@dual@state_management@crt@@A)
FUN_1400052F0.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_int____cdecl_unsigned___int64_ acrt::new_handler" (?new_handler@acrt@@3Uglobal_int____cdecl_unsigned___int64_@state@dual@state_management@crt@@A)
FUN_1400053B0.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_long_ acrt::global_new_mode" (?global_new_mode@acrt@@3Uglobal_long_@state@dual@state_management@crt@@A) referenced in function "int __cdecl _query_new_mode(void)" (?_query_new_mode@@YAHXZ)
FUN_1400053C0.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_long_ acrt::global_new_mode" (?global_new_mode@acrt@@3Uglobal_long_@state@dual@state_management@crt@@A)
FUN_140005C80.asm.obj : error LNK2019: unresolved external symbol "int __favor" (?__favor@@3HA) referenced in function "void __cdecl memset(void)" (?memset@@YAXXZ)
FUN_140006A70.asm.obj : error LNK2001: unresolved external symbol "int __favor" (?__favor@@3HA)
FUN_140005C80.asm.obj : error LNK2019: unresolved external symbol "int __isa_available" (?__isa_available@@3HA) referenced in function "void __cdecl memset(void)" (?memset@@YAXXZ)
FUN_140006A70.asm.obj : error LNK2001: unresolved external symbol "int __isa_available" (?__isa_available@@3HA)
FUN_140005C80.asm.obj : error LNK2019: unresolved external symbol "__int64 __memset_fast_string_threshold" (?__memset_fast_string_threshold@@3_JA) referenced in function "void __cdecl memset(void)" (?memset@@YAXXZ)
FUN_140005C80.asm.obj : error LNK2019: unresolved external symbol "__int64 __memset_nt_threshold" (?__memset_nt_threshold@@3_JA) referenced in function "void __cdecl memset(void)" (?memset@@YAXXZ)
FUN_140008CA8.asm.obj : error LNK2019: unresolved external symbol "void * guard::dispatch_icall_fptr" (?dispatch_icall_fptr@guard@@3PEAXEA) referenced in function "void __cdecl _CxxThrowException(void *,struct _s__ThrowInfo *)" (?_CxxThrowException@@YAXPEAXPEAU_s__ThrowInfo@@@Z)
FUN_14000B3E0.asm.obj : error LNK2001: unresolved external symbol "void * guard::dispatch_icall_fptr" (?dispatch_icall_fptr@guard@@3PEAXEA)
FUN_140008A1C.asm.obj : error LNK2001: unresolved external symbol "void * guard::dispatch_icall_fptr" (?dispatch_icall_fptr@guard@@3PEAXEA)
FUN_140008A64.asm.obj : error LNK2001: unresolved external symbol "void * guard::dispatch_icall_fptr" (?dispatch_icall_fptr@guard@@3PEAXEA)
FUN_140006008.asm.obj : error LNK2001: unresolved external symbol "void * guard::dispatch_icall_fptr" (?dispatch_icall_fptr@guard@@3PEAXEA)
FUN_14000633C.asm.obj : error LNK2001: unresolved external symbol "void * guard::dispatch_icall_fptr" (?dispatch_icall_fptr@guard@@3PEAXEA)
FUN_140007358.asm.obj : error LNK2001: unresolved external symbol "void * guard::dispatch_icall_fptr" (?dispatch_icall_fptr@guard@@3PEAXEA)
FUN_140007F20.asm.obj : error LNK2001: unresolved external symbol "void * guard::dispatch_icall_fptr" (?dispatch_icall_fptr@guard@@3PEAXEA)
FUN_140006144.asm.obj : error LNK2019: unresolved external symbol "void (__cdecl* _pDestructExceptionObject)(void *,int)" (?_pDestructExceptionObject@@3P6AXPEAXH@ZEA) referenced in function "enum EXCEPTION::DISPOSITION_ __cdecl __C_specific_handler(struct EXCEPTION::RECORD_ *,void *,struct _CONTEXT_ *,struct _DISPATCHER_CONTEXT *)" (?__C_specific_handler@@YA?AW4DISPOSITION_@EXCEPTION@@PEAURECORD_@2@PEAXPEAU_CONTEXT_@@PEAU_DISPATCHER_CONTEXT@@@Z)
FUN_140007214.asm.obj : error LNK2019: unresolved external symbol "void * guard::check_icall_fptr" (?check_icall_fptr@guard@@3PEAXEA) referenced in function "void __cdecl __except_validate_context_record(struct _CONTEXT_ *)" (?__except_validate_context_record@@YAXPEAU_CONTEXT_@@@Z)
FUN_140002B20.asm.obj : error LNK2001: unresolved external symbol "void * guard::check_icall_fptr" (?check_icall_fptr@guard@@3PEAXEA)
FUN_140007358.asm.obj : error LNK2019: unresolved external symbol "void * (__cdecl* __WinRTOutOfMemoryExceptionCallback)(void)" (?__WinRTOutOfMemoryExceptionCallback@@3P6APEAXXZEA) referenced in function "int __cdecl BuildCatchObjectHelperInternal___FrameHandler3(struct EHExceptionRecord_ *,void *,struct _s_HandlerType *,struct _s_CatchableType *)" (?BuildCatchObjectHelperInternal___FrameHandler3@@YAHPEAUEHExceptionRecord_@@PEAXPEAU_s_HandlerType@@PEAU_s_CatchableType@@@Z)
FUN_1400088CC.asm.obj : error LNK2019: unresolved external symbol "void * * function_pointers_" (?function_pointers_@@3PAPEAXA) referenced in function "void * __cdecl try_get_function(enum anon::n_14174AEA::function_id,signed char *,enum anon::n_14174AEA::module_id *,enum anon::n_14174AEA::module_id *)" (?try_get_function@@YAPEAXW4function_id@n_14174AEA@anon@@PEACPEAW4module_id@23@2@Z)
FUN_1400088CC.asm.obj : error LNK2019: unresolved external symbol "struct HINSTANCE__ * * module_handles_2" (?module_handles_2@@3PAPEAUHINSTANCE__@@A) referenced in function "void * __cdecl try_get_function(enum anon::n_14174AEA::function_id,signed char *,enum anon::n_14174AEA::module_id *,enum anon::n_14174AEA::module_id *)" (?try_get_function@@YAPEAXW4function_id@n_14174AEA@anon@@PEACPEAW4module_id@23@2@Z)
FUN_140008D50.asm.obj : error LNK2019: unresolved external symbol "struct EXCEPTION::POINTERS_ GS_ExceptionPointers" (?GS_ExceptionPointers@@3UPOINTERS_@EXCEPTION@@A) referenced in function "void __cdecl __report_gsfailure(unsigned __int64)" (?__report_gsfailure@@YAX_K@Z)
FUN_140008D50.asm.obj : error LNK2019: unresolved external symbol "unsigned __int64 __security_cookie_complement" (?__security_cookie_complement@@3_KA) referenced in function "void __cdecl __report_gsfailure(unsigned __int64)" (?__report_gsfailure@@YAX_K@Z)
FUN_140009170.asm.obj : error LNK2019: unresolved external symbol "struct _Mbstatet_ internal_state" (?internal_state@@3U_Mbstatet_@@A) referenced in function "int __cdecl _mbtowc_internal(unsigned short *,signed char *,unsigned __int64,struct crt::cached_ptd_host_ *)" (?_mbtowc_internal@@YAHPEAGPEAC_KPEAUcached_ptd_host_@crt@@@Z)
FUN_1400098B8.asm.obj : error LNK2019: unresolved external symbol "struct crt::stdio_stream_data * * __piob" (?__piob@@3PEAPEAUstdio_stream_data@crt@@EA) referenced in function "int __cdecl _fcloseall(void)" (?_fcloseall@@YAHXZ)
FUN_140009708.asm.obj : error LNK2001: unresolved external symbol "struct crt::stdio_stream_data * * __piob" (?__piob@@3PEAPEAUstdio_stream_data@crt@@EA)
FUN_140009828.asm.obj : error LNK2001: unresolved external symbol "struct crt::stdio_stream_data * * __piob" (?__piob@@3PEAPEAUstdio_stream_data@crt@@EA)
FUN_140009A08.asm.obj : error LNK2001: unresolved external symbol "struct crt::stdio_stream_data * * __piob" (?__piob@@3PEAPEAUstdio_stream_data@crt@@EA)
FUN_1400098B8.asm.obj : error LNK2019: unresolved external symbol "int _nstream" (?_nstream@@3HA) referenced in function "int __cdecl _fcloseall(void)" (?_fcloseall@@YAHXZ)
FUN_140009708.asm.obj : error LNK2001: unresolved external symbol "int _nstream" (?_nstream@@3HA)
FUN_140009A08.asm.obj : error LNK2001: unresolved external symbol "int _nstream" (?_nstream@@3HA)
FUN_14000A09C.asm.obj : error LNK2019: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A) referenced in function recode_masm_50DB9D80A6128037
FUN_14000AFB4.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009708.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009D58.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009D80.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000AE38.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A9E8.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000AB08.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000B02C.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000B0F0.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A1BC.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A650.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A758.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A874.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009CF8.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009DA8.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009E64.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A128.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A9E8.asm.obj : error LNK2019: unresolved external symbol "int _nhandle" (?_nhandle@@3HA) referenced in function "int __cdecl _write_internal(int,void *,unsigned int,struct crt::cached_ptd_host_ *)" (?_write_internal@@YAHHPEAXIPEAUcached_ptd_host_@crt@@@Z)
FUN_14000B02C.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_140009CF8.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_140009DA8.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_140009E64.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_14000A128.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_14000AEF0.asm.obj : error LNK2019: unresolved external symbol "enum crt::app_type acrt::app_type" (?app_type@acrt@@3W40crt@@A) referenced in function "enum crt::app_type __cdecl _query_app_type(void)" (?_query_app_type@@YA?AW4app_type@crt@@XZ)
FUN_14000B21C.asm.obj : error LNK2019: unresolved external symbol "void * __dcrt_lowio_console_output_handle" (?__dcrt_lowio_console_output_handle@@3PEAXEA) referenced in function "int __cdecl __dcrt_lowio_ensure_console_output_initialized(void)" (?__dcrt_lowio_ensure_console_output_initialized@@YAHXZ)
FUN_14000B270.asm.obj : error LNK2001: unresolved external symbol "void * __dcrt_lowio_console_output_handle" (?__dcrt_lowio_console_output_handle@@3PEAXEA)
FUN_14000B28C.asm.obj : error LNK2001: unresolved external symbol "void * __dcrt_lowio_console_output_handle" (?__dcrt_lowio_console_output_handle@@3PEAXEA)
FUN_14000B21C.asm.obj : error LNK2019: unresolved external symbol "char const * const u_CONOUT" (?u_CONOUT@@3QBDB) referenced in function "int __cdecl __dcrt_lowio_ensure_console_output_initialized(void)" (?__dcrt_lowio_ensure_console_output_initialized@@YAHXZ)
FUN_14000B28C.asm.obj : error LNK2001: unresolved external symbol "char const * const u_CONOUT" (?u_CONOUT@@3QBDB)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "void (__cdecl** __xp_a)(void)" (?__xp_a@@3PAP6AXXZA) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "void (__cdecl** __xp_z)(void)" (?__xp_z@@3PAP6AXXZA) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "void (__cdecl** __xt_a)(void)" (?__xt_a@@3PAP6AXXZA) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "void (__cdecl** __xt_z)(void)" (?__xt_z@@3PAP6AXXZA) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "struct _onexit_table_t acrt::at_quick_exit_table" (?at_quick_exit_table@acrt@@3U_onexit_table_t@@A) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "struct _onexit_table_t acrt::atexit_table" (?atexit_table@acrt@@3U_onexit_table_t@@A) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "bool c_exit_complete" (?c_exit_complete@@3_NA) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "long c_termination_complete" (?c_termination_complete@@3JA) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_140002F60.asm.obj : error LNK2001: unresolved external symbol "long c_termination_complete" (?c_termination_complete@@3JA)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "void (__cdecl* thread_local_exit_callback_func)(void *,unsigned long,void *)" (?thread_local_exit_callback_func@@3P6AXPEAXK0@ZEA) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_1400029E4.asm.obj : error LNK2019: unresolved external symbol "struct anon::n_31FDB9EC::errentry * errtable" (?errtable@@3PAUerrentry@n_31FDB9EC@anon@@A) referenced in function "int __cdecl acrt::errno_from_os_error(unsigned long)" (?errno_from_os_error@acrt@@YAHK@Z)
FUN_140002E68.asm.obj : error LNK2019: unresolved external symbol "bool acrt::use_tls2_apis" (?use_tls2_apis@acrt@@3_NA) referenced in function "struct acrt::ptd * __cdecl acrt::getptd_noexit(void)" (?getptd_noexit@acrt@@YAPEAUptd@1@XZ)
FUN_140003638.asm.obj : error LNK2019: unresolved external symbol "wchar_t * acrt::wide_c_locale_string" (?wide_c_locale_string@acrt@@3PA_WA) referenced in function "void __cdecl acrt::add_locale_ref(struct crt::locale::data *)" (?add_locale_ref@acrt@@YAXPEAUdata@locale@crt@@@Z)
FUN_1400036C4.asm.obj : error LNK2001: unresolved external symbol "wchar_t * acrt::wide_c_locale_string" (?wide_c_locale_string@acrt@@3PA_WA)
FUN_1400038C4.asm.obj : error LNK2001: unresolved external symbol "wchar_t * acrt::wide_c_locale_string" (?wide_c_locale_string@acrt@@3PA_WA)
FUN_1400036C4.asm.obj : error LNK2019: unresolved external symbol "struct lconv acrt::lconv_c" (?lconv_c@acrt@@3Ulconv@@A) referenced in function "void __cdecl acrt::free_locale(struct crt::locale::data *)" (?free_locale@acrt@@YAXPEAUdata@locale@crt@@@Z)
FUN_1400049F0.asm.obj : error LNK2001: unresolved external symbol "struct lconv acrt::lconv_c" (?lconv_c@acrt@@3Ulconv@@A)
FUN_140004AFC.asm.obj : error LNK2001: unresolved external symbol "struct lconv acrt::lconv_c" (?lconv_c@acrt@@3Ulconv@@A)
FUN_140003A44.asm.obj : error LNK2019: unresolved external symbol "struct RTL::CRITICAL::SECTION_ * acrt::lock_table" (?lock_table@acrt@@3PAUSECTION_@CRITICAL@RTL@@A) referenced in function "void __cdecl acrt::lock(enum acrt::lock_id)" (?lock@acrt@@YAXW4lock_id@1@@Z)
FUN_140003A60.asm.obj : error LNK2001: unresolved external symbol "struct RTL::CRITICAL::SECTION_ * acrt::lock_table" (?lock_table@acrt@@3PAUSECTION_@CRITICAL@RTL@@A)
FUN_140003C30.asm.obj : error LNK2019: unresolved external symbol "char const * const s_AppPolicyGetProcessTerminationM" (?s_AppPolicyGetProcessTerminationM@@3QBDB) referenced in function "long __cdecl acrt::AppPolicyGetProcessTerminationMethodInternal(enum AppPolicyProcessTerminationMethod *)" (?AppPolicyGetProcessTerminationMethodInternal@acrt@@YAJPEAW4AppPolicyProcessTerminationMethod@@@Z)
FUN_140003C30.asm.obj : error LNK2019: unresolved external symbol "char const * const s_LocaleNameToLCID" (?s_LocaleNameToLCID@@3QBDB) referenced in function "long __cdecl acrt::AppPolicyGetProcessTerminationMethodInternal(enum AppPolicyProcessTerminationMethod *)" (?AppPolicyGetProcessTerminationMethodInternal@acrt@@YAJPEAW4AppPolicyProcessTerminationMethod@@@Z)
FUN_140003DA4.asm.obj : error LNK2001: unresolved external symbol "char const * const s_LocaleNameToLCID" (?s_LocaleNameToLCID@@3QBDB)
FUN_140003CB0.asm.obj : error LNK2019: unresolved external symbol "char const * const s_LCMapStringEx" (?s_LCMapStringEx@@3QBDB) referenced in function "int __cdecl acrt::LCMapStringEx(unsigned short *,unsigned long,unsigned short *,int,unsigned short *,int,struct _nlsversioninfo *,void *,__int64)" (?LCMapStringEx@acrt@@YAHPEAGK0H0HPEAU_nlsversioninfo@@PEAX_J@Z)
FUN_140003DA4.asm.obj : error LNK2001: unresolved external symbol "char const * const s_LCMapStringEx" (?s_LCMapStringEx@@3QBDB)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_unsigned_char__ _mbcasemap" (?_mbcasemap@@3Uglobal_unsigned_char__@state@dual@state_management@crt@@A) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_140003E08.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_unsigned_char__ _mbcasemap" (?_mbcasemap@@3Uglobal_unsigned_char__@state@dual@state_management@crt@@A)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "unsigned char (* _mbcasemaps)[256]" (?_mbcasemaps@@3PAY0BAA@EA) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_unsigned_char__ _mbctype" (?_mbctype@@3Uglobal_unsigned_char__@state@dual@state_management@crt@@A) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_140003E08.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_unsigned_char__ _mbctype" (?_mbctype@@3Uglobal_unsigned_char__@state@dual@state_management@crt@@A)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "unsigned char (* _mbctypes)[257]" (?_mbctypes@@3PAY0BAB@EA) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global___crt_multibyte_data__ acrt::current_multibyte_data" (?current_multibyte_data@acrt@@3Uglobal___crt_multibyte_data__@state@dual@state_management@crt@@A) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_14000470C.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_multibyte_data__ acrt::current_multibyte_data" (?current_multibyte_data@acrt@@3Uglobal___crt_multibyte_data__@state@dual@state_management@crt@@A)
FUN_140004FD0.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_multibyte_data__ acrt::current_multibyte_data" (?current_multibyte_data@acrt@@3Uglobal___crt_multibyte_data__@state@dual@state_management@crt@@A)
FUN_140005004.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_multibyte_data__ acrt::current_multibyte_data" (?current_multibyte_data@acrt@@3Uglobal___crt_multibyte_data__@state@dual@state_management@crt@@A)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "bool initialized" (?initialized@@3_NA) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_140009708.asm.obj : error LNK2019: unresolved external symbol "struct crt::stdio_stream_data * _iob" (?_iob@@3PAUstdio_stream_data@crt@@A) referenced in function "int __cdecl acrt::initialize_stdio(void)" (?initialize_stdio@acrt@@YAHXZ)
FUN_14000AF00.asm.obj : error LNK2019: unresolved external symbol "int __fma3_is_available" (?__fma3_is_available@@3HA) referenced in function "int __cdecl acrt::initialize_fma3(void)" (?initialize_fma3@acrt@@YAHXZ)
FUN_14000AF00.asm.obj : error LNK2019: unresolved external symbol "int __use_fma3_lib" (?__use_fma3_lib@@3HA) referenced in function "int __cdecl acrt::initialize_fma3(void)" (?initialize_fma3@acrt@@YAHXZ)
FUN_14000383C.asm.obj : error LNK2019: unresolved external symbol "struct crt::lc_time_data __lc_time_c" (?__lc_time_c@@3Ulc_time_data@crt@@A) referenced in function "long __cdecl acrt::locale::add_lc_time_reference(struct crt::lc_time_data *)" (?add_lc_time_reference@locale@acrt@@YAJPEAUlc_time_data@crt@@@Z)
FUN_140003864.asm.obj : error LNK2001: unresolved external symbol "struct crt::lc_time_data __lc_time_c" (?__lc_time_c@@3Ulc_time_data@crt@@A)
FUN_14000389C.asm.obj : error LNK2001: unresolved external symbol "struct crt::lc_time_data __lc_time_c" (?__lc_time_c@@3Ulc_time_data@crt@@A)
FUN_140008F40.asm.obj : error LNK2019: unresolved external symbol "int scrt::debugger_hook_flag" (?debugger_hook_flag@scrt@@3HA) referenced in function "void __cdecl crt::debugger_hook(int)" (?debugger_hook@crt@@YAXH@Z)
FUN_140009320.asm.obj : error LNK2019: unresolved external symbol "struct _Mbstatet_ internal_pst" (?internal_pst@@3U_Mbstatet_@@A) referenced in function "unsigned __int64 __cdecl crt::mbstring::__mbrtoc32_utf8(unsigned int *,signed char *,unsigned __int64,struct _Mbstatet *,struct crt::cached_ptd_host_ *)" (?__mbrtoc32_utf8@mbstring@crt@@YA_KPEAIPEAC_KPEAU_Mbstatet@@PEAUcached_ptd_host_@2@@Z)
FUN_140009320.asm.obj : error LNK2019: unresolved external symbol "char const * const s__" (?s__@@3QBDB) referenced in function "unsigned __int64 __cdecl crt::mbstring::__mbrtoc32_utf8(unsigned int *,signed char *,unsigned __int64,struct _Mbstatet *,struct crt::cached_ptd_host_ *)" (?__mbrtoc32_utf8@mbstring@crt@@YA_KPEAIPEAC_KPEAU_Mbstatet@@PEAUcached_ptd_host_@2@@Z)
FUN_140001E90.asm.obj : error LNK2019: unresolved external symbol "void * __7Asset_engine_6B" (?__7Asset_engine_6B@@3PEAXEA) referenced in function "struct engine::Asset_ * __cdecl engine::Asset::Asset(struct engine::Asset_ *,unsigned int)" (?Asset@Asset@engine@@YAPEAUAsset_@2@PEAU32@I@Z)
FUN_140001FD0.asm.obj : error LNK2001: unresolved external symbol "void * __7Asset_engine_6B" (?__7Asset_engine_6B@@3PEAXEA)
FUN_140001EB0.asm.obj : error LNK2019: unresolved external symbol "void * __7Entity_engine_6B" (?__7Entity_engine_6B@@3PEAXEA) referenced in function "struct engine::Entity_ * __cdecl engine::Entity::Entity(struct engine::Entity_ *,int,signed char *)" (?Entity@Entity@engine@@YAPEAUEntity_@2@PEAU32@HPEAC@Z)
FUN_140001FE0.asm.obj : error LNK2001: unresolved external symbol "void * __7Entity_engine_6B" (?__7Entity_engine_6B@@3PEAXEA)
FUN_140002090.asm.obj : error LNK2019: unresolved external symbol "char const * const s_Entity" (?s_Entity@@3QBDB) referenced in function "signed char * __cdecl engine::Entity::kind(struct engine::Entity_ *)" (?kind@Entity@engine@@YAPEACPEAUEntity_@2@@Z)
FUN_140001ED0.asm.obj : error LNK2019: unresolved external symbol "void * __7Ped_engine_6B" (?__7Ped_engine_6B@@3PEAXEA) referenced in function "struct engine::Ped_ * __cdecl engine::Ped::Ped(struct engine::Ped_ *,int,signed char *,int)" (?Ped@Ped@engine@@YAPEAUPed_@2@PEAU32@HPEACH@Z)
FUN_140001FF0.asm.obj : error LNK2001: unresolved external symbol "void * __7Ped_engine_6B" (?__7Ped_engine_6B@@3PEAXEA)
FUN_1400020A0.asm.obj : error LNK2019: unresolved external symbol "char const * const s_Ped" (?s_Ped@@3QBDB) referenced in function "signed char * __cdecl engine::Ped::kind(struct engine::Ped_ *)" (?kind@Ped@engine@@YAPEACPEAUPed_@2@@Z)
FUN_140001F00.asm.obj : error LNK2019: unresolved external symbol "void * __7Player_engine_6B" (?__7Player_engine_6B@@3PEAXEA) referenced in function "struct engine::Player_ * __cdecl engine::Player::Player(struct engine::Player_ *,int,signed char *,int,unsigned int)" (?Player@Player@engine@@YAPEAUPlayer_@2@PEAU32@HPEACHI@Z)
FUN_140002010.asm.obj : error LNK2001: unresolved external symbol "void * __7Player_engine_6B" (?__7Player_engine_6B@@3PEAXEA)
FUN_1400020B0.asm.obj : error LNK2019: unresolved external symbol "char const * const s_Player" (?s_Player@@3QBDB) referenced in function "signed char * __cdecl engine::Player::kind(struct engine::Player_ *)" (?kind@Player@engine@@YAPEACPEAUPlayer_@2@@Z)
FUN_140001F30.asm.obj : error LNK2019: unresolved external symbol "void * __7ScriptAsset_engine_6B" (?__7ScriptAsset_engine_6B@@3PEAXEA) referenced in function "struct engine::ScriptAsset_ * __cdecl engine::ScriptAsset::ScriptAsset(struct engine::ScriptAsset_ *,unsigned int,unsigned int)" (?ScriptAsset@ScriptAsset@engine@@YAPEAUScriptAsset_@2@PEAU32@II@Z)
FUN_140001F60.asm.obj : error LNK2019: unresolved external symbol "void * __7TextureAsset_engine_6B" (?__7TextureAsset_engine_6B@@3PEAXEA) referenced in function "struct engine::TextureAsset_ * __cdecl engine::TextureAsset::TextureAsset(struct engine::TextureAsset_ *,unsigned int,unsigned int,unsigned int)" (?TextureAsset@TextureAsset@engine@@YAPEAUTextureAsset_@2@PEAU32@III@Z)
FUN_140001FA0.asm.obj : error LNK2019: unresolved external symbol "void * __7Vehicle_engine_6B" (?__7Vehicle_engine_6B@@3PEAXEA) referenced in function "struct engine::Vehicle_ * __cdecl engine::Vehicle::Vehicle(struct engine::Vehicle_ *,int,signed char *,int)" (?Vehicle@Vehicle@engine@@YAPEAUVehicle_@2@PEAU32@HPEACH@Z)
FUN_140002050.asm.obj : error LNK2001: unresolved external symbol "void * __7Vehicle_engine_6B" (?__7Vehicle_engine_6B@@3PEAXEA)
FUN_1400020C0.asm.obj : error LNK2019: unresolved external symbol "char const * const s_Vehicle" (?s_Vehicle@@3QBDB) referenced in function "signed char * __cdecl engine::Vehicle::kind(struct engine::Vehicle_ *)" (?kind@Vehicle@engine@@YAPEACPEAUVehicle_@2@@Z)
FUN_140008160.asm.obj : error LNK2019: unresolved external symbol "void * * std_::bad::exception::vftable" (?vftable@exception@bad@std_@@3PAPEAXA) referenced in function "struct std_::bad::exception_ * __cdecl std_::bad::exception::exception(struct std_::bad::exception_ *,struct std_::bad::exception_ *)" (?exception@exception@bad@std_@@YAPEAUexception_@23@PEAU423@0@Z)
FUN_14000819C.asm.obj : error LNK2001: unresolved external symbol "void * * std_::bad::exception::vftable" (?vftable@exception@bad@std_@@3PAPEAXA)
FUN_140008248.asm.obj : error LNK2019: unresolved external symbol "void * * std_::exception::vftable" (?vftable@exception@std_@@3PAPEAXA) referenced in function "void * __cdecl std_::exception::scalar_deleting_destructor(struct std_::exception_ *,unsigned int)" (?scalar_deleting_destructor@exception@std_@@YAPEAXPEAUexception_@2@I@Z)
FUN_140008160.asm.obj : error LNK2001: unresolved external symbol "void * * std_::exception::vftable" (?vftable@exception@std_@@3PAPEAXA)
FUN_1400081F0.asm.obj : error LNK2001: unresolved external symbol "void * * std_::exception::vftable" (?vftable@exception@std_@@3PAPEAXA)
FUN_140008204.asm.obj : error LNK2001: unresolved external symbol "void * * std_::exception::vftable" (?vftable@exception@std_@@3PAPEAXA)
FUN_1400081BC.asm.obj : error LNK2001: unresolved external symbol "void * * std_::exception::vftable" (?vftable@exception@std_@@3PAPEAXA)
FUN_14000819C.asm.obj : error LNK2019: unresolved external symbol "char const * const s_bad_exception" (?s_bad_exception@@3QBDB) referenced in function "struct std_::bad::exception_ * __cdecl std_::bad::exception::exception_(struct std_::bad::exception_ *)" (?exception_@exception@bad@std_@@YAPEAU023@PEAU023@@Z)
FUN_1400088B8.asm.obj : error LNK2019: unresolved external symbol "char const * const s_Unknown_exception" (?s_Unknown_exception@@3QBDB) referenced in function "signed char * __cdecl std_::exception::what(struct std_::exception_ *)" (?what@exception@std_@@YAPEACPEAUexception_@2@@Z)
FUN_140008FB0.asm.obj : error LNK2019: unresolved external symbol "void * * type::info::vftable" (?vftable@info@type@@3PAPEAXA) referenced in function "void * __cdecl type::info::scalar_deleting_destructor(struct type::info_ *,unsigned int)" (?scalar_deleting_destructor@info@type@@YAPEAXPEAUinfo_@2@I@Z)
FUN_140007104.asm.obj : error LNK2019: unresolved external symbol "unsigned long vcrt::flsindex" (?flsindex@vcrt@@3KA) referenced in function "struct vcrt::ptd * __cdecl vcrt::getptd_noexit(void)" (?getptd_noexit@vcrt@@YAPEAUptd@1@XZ)
FUN_140008A1C.asm.obj : error LNK2019: unresolved external symbol "char const * const s_FlsGetValue" (?s_FlsGetValue@@3QBDB) referenced in function "void * __cdecl vcrt::FlsGetValue(unsigned long)" (?FlsGetValue@vcrt@@YAPEAXK@Z)
FUN_140008A64.asm.obj : error LNK2001: unresolved external symbol "char const * const s_FlsGetValue" (?s_FlsGetValue@@3QBDB)
FUN_140008A1C.asm.obj : error LNK2019: unresolved external symbol "char const * const u_api_ms_win_core_14" (?u_api_ms_win_core_14@@3QBDB) referenced in function "void * __cdecl vcrt::FlsGetValue(unsigned long)" (?FlsGetValue@vcrt@@YAPEAXK@Z)
FUN_140008A64.asm.obj : error LNK2019: unresolved external symbol "char const * const s_FlsSetValue" (?s_FlsSetValue@@3QBDB) referenced in function "int __cdecl vcrt::FlsSetValue(unsigned long,void *)" (?FlsSetValue@vcrt@@YAHKPEAX@Z)
<migration-project>\build\bin\ReCodeMaterializedSources.exe : fatal error LNK1120: 138 unresolved externals
```

## Revalidation 2026-11-26 (Current Implementation)

### Preliminary queue check before fresh migration

- The prior live migration project is `<prior-migration-root>`. It is an older import and does not expose PE section/MASM generation work in its task list, so it will not be treated as validation of the current section renderer.
- `taskQueue/status` operation `op_531f552a6c674999ba93035dbb62cf74` / trace `25c8e8928b6cb3efff390516fd35394b` reported 1,724 completed tasks, zero pending/running/failed, zero active workers, 356 eligible functions, and the project decompile coordinator at 355/355. `taskQueue/list` with `status=running` returned no rows. A `MASM` task-name query returned no rows; a `section` query found only two unrelated decompile tasks for `_FindPESection` and `acrt::InitializeCriticalSectionEx`.
- The original 393-input / 138-unresolved / 289-LNK-line baseline and its complete diagnostic appendix above remain unchanged. Current fresh-project link results and every remaining diagnostic are recorded below.
- The old idle profile was stopped to release the shared backend executable. The migration profile was launched from `C:\RE\re-vscode` against a fresh bundled-GZF import; process evidence confirms its project opened. C: had 27.6 GiB free before profile build and 27.3 GiB before assembly-only configure.

### Fresh Migration MASM-Only Link: First Iteration

- Built the current backend/profile at approximately 2026-11-26 01:27:18 UTC. This binary includes the renderer fixes and the first PE-section declarator/ABI-helper batch; the main's later pass-2 edits were reported after the profile build started and are not included in this first link result.
- Fresh migrated fixture project: `<fresh-migration-root>`; imported binary: `.recode/runtime/test_analyzers_integration.exe`. `project/status` operation `op_2a621c8bad4b4d0eb33152e534a4a68b` / trace `98fe7f86afcdd16f9367674b611a6314` reported `state=open`, `analysisStatus=ready`, 356 fixture functions.
- `taskQueue/status` after `taskQueue/startDecompileAll` task 666 drained: 1,724 completed tasks; zero pending, running, failed, and active workers; 356 eligible functions and coordinator progress 355/355. All 8 generated PE section files were present under `recode/asm`: `Headers.asm`, `_RDATA.asm`, `data.asm`, `fptable.asm`, `pdata.asm`, `rdata.asm`, `reloc.asm`, and `rsrc.asm`. The manifest-selected SDK fallback `recode_materialized_entry.asm` was staged into `recode/asm`.
- During the initial asynchronous source phase, 14 active workers were listed under `decompilation-dispatcher`; after the decompilation queue drained, `taskQueue/list status=running` was empty and `activeWorkers=0`. Because the public RPC task-list handler returns only the `decompilation` queue, a read-only grouped query of `<fresh-migration-root>/.recode/runtime/runtime.sqlite` was used to inspect the actual `masm_generation` lane: 365 tasks total, all completed, with no pending/running/retry/failed/cancelled/superseded rows. This comprised one `refresh_masm_data_section_inventory` task (ID 3), eight `regenerate_masm_data_section` tasks (IDs 4-11), and 356 `regenerate_masm_companion` tasks (IDs 1734-2089). The generated eight PE-section `.asm` files and all 394 successful MASM object steps establish that section outputs were included in this link. `source/tree/status` separately reported `idle`/0 of 356 at its sample and was not used as the completion criterion.
- Applied the preserved selected manifest to both `sdk/patch/materialized_sources.json.in` and `build/materialized_sources.json`: `mode=selected`, `includeAllHeaders=false`, and `.asm`-only `asm`, `functions`, `globals`, and `types` rules. No C++ source or header was selected.
- CMake configure command: `cmake -S <fresh-migration-root>/recode/build -B <fresh-migration-root>/recode/build/.ninja-masm-only -G Ninja -DRECODE_BUILD_READONLY_SOURCES_ONLY=ON`. MSVC x64 19.34 / MASM `ml64` configured successfully in 3.7 seconds; output said `Selected 394 read-only .h/.cpp/.asm files` and explicitly `MASM-only; ... compile no .h or .cpp files`.
- Build command: `cmake --build <fresh-migration-root>/recode/build/.ninja-masm-only --target ReCodeMaterializedSources --parallel 4`. Started 2026-11-26 01:45:21.516 UTC; finished in approximately 23 seconds. Ninja completed 394/394 `ASM_MASM` objects without assembly diagnostics and generated `kernel32.lib` and `user32.lib`. It attempted the link at step 397/398 and failed with exit code 1120.
- Exact diagnostics: 58 LNK2001, 23 LNK2019, one LNK2005 duplicate definition, and one LNK1120 summary (83 linker-diagnostic lines total). There are 29 unresolved externals, down from the preserved baseline's 138 (109 fewer, approximately 79% reduction), plus the separate duplicate `__security_cookie` definition. The complete output was captured for this report. No `ReCodeMaterializedSources.exe` exists after the failed link.

#### Exact Remaining Linker Diagnostics

```text
MSVCRTD.lib(gs_cookie.obj) : error LNK2005: __security_cookie already defined in data.asm.obj
data.asm.obj : error LNK2001: unresolved external symbol "wchar_t * acrt::lconv_static_W_null" (?lconv_static_W_null@acrt@@3PA_WA)
data.asm.obj : error LNK2001: unresolved external symbol "signed char * acrt::lconv_static_null" (?lconv_static_null@acrt@@3PACA)
FUN_140001630.asm.obj : error LNK2001: unresolved external symbol "unsigned int switchD::n_1400011f9::switchdataD_140001234" (?switchdataD_140001234@n_1400011f9@switchD@@3IA)
pdata.asm.obj : error LNK2001: unresolved external symbol "unsigned int switchD::n_1400011f9::switchdataD_140001234" (?switchdataD_140001234@n_1400011f9@switchD@@3IA)
rdata.asm.obj : error LNK2001: unresolved external symbol "unsigned int switchD::n_1400011f9::switchdataD_140001234" (?switchdataD_140001234@n_1400011f9@switchD@@3IA)
FUN_140006690.asm.obj : error LNK2001: unresolved external symbol "unsigned int switchD::n_1400011f9::switchdataD_140001234" (?switchdataD_140001234@n_1400011f9@switchD@@3IA)
FUN_140007214.asm.obj : error LNK2001: unresolved external symbol "unsigned int switchD::n_1400011f9::switchdataD_140001234" (?switchdataD_140001234@n_1400011f9@switchD@@3IA)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct _CONTEXT_ GS_ContextRecord" (?GS_ContextRecord@@3U_CONTEXT_@@A)
FUN_140008D50.asm.obj : error LNK2001: unresolved external symbol "struct _CONTEXT_ GS_ContextRecord" (?GS_ContextRecord@@3U_CONTEXT_@@A)
rdata.asm.obj : error LNK2001: unresolved external symbol "struct EXCEPTION::RECORD_conflict GS_ExceptionRecord" (?GS_ExceptionRecord@@3URECORD_conflict@EXCEPTION@@A)
FUN_140008D50.asm.obj : error LNK2001: unresolved external symbol "struct EXCEPTION::RECORD_conflict GS_ExceptionRecord" (?GS_ExceptionRecord@@3URECORD_conflict@EXCEPTION@@A)
FUN_140005430.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140005450.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_1400053F0.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140005B80.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140005BD0.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140005400.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140003560.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_1400035E0.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140003630.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140004CB0.asm.obj : error LNK2001: unresolved external symbol "void * acrt::heap" (?heap@acrt@@3PEAXEA)
FUN_140004074.asm.obj : error LNK2019: unresolved external symbol "int fSystemSet" (?fSystemSet@@3HA) referenced in function "int __cdecl getSystemCP(int)" (?getSystemCP@@YAHH@Z)
FUN_140004728.asm.obj : error LNK2001: unresolved external symbol "int fSystemSet" (?fSystemSet@@3HA)
FUN_140005300.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_int____cdecl_unsigned___int64_ acrt::new_handler" (?new_handler@acrt@@3Uglobal_int____cdecl_unsigned___int64_@state@dual@state_management@crt@@A) referenced in function "struct func::__cdecl_int_ulong64 * __cdecl _query_new_handler(void)" (?_query_new_handler@@YAPEAU__cdecl_int_ulong64@func@@XZ)
FUN_140005340.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_int____cdecl_unsigned___int64_ acrt::new_handler" (?new_handler@acrt@@3Uglobal_int____cdecl_unsigned___int64_@state@dual@state_management@crt@@A)
FUN_1400052F0.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_int____cdecl_unsigned___int64_ acrt::new_handler" (?new_handler@acrt@@3Uglobal_int____cdecl_unsigned___int64_@state@dual@state_management@crt@@A)
FUN_1400053B0.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_long_ acrt::global_new_mode" (?global_new_mode@acrt@@3Uglobal_long_@state@dual@state_management@crt@@A) referenced in function "int __cdecl _query_new_mode(void)" (?_query_new_mode@@YAHXZ)
FUN_1400053C0.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_long_ acrt::global_new_mode" (?global_new_mode@acrt@@3Uglobal_long_@state@dual@state_management@crt@@A)
FUN_140005C80.asm.obj : error LNK2019: unresolved external symbol "int __favor" (?__favor@@3HA) referenced in function "void __cdecl memset(void)" (?memset@@YAXXZ)
FUN_140006A70.asm.obj : error LNK2001: unresolved external symbol "int __favor" (?__favor@@3HA)
Hint on symbols that are defined and could potentially match:
    __favor
FUN_140007358.asm.obj : error LNK2019: unresolved external symbol "void * (__cdecl* __WinRTOutOfMemoryExceptionCallback)(void)" (?__WinRTOutOfMemoryExceptionCallback@@3P6APEAXXZEA) referenced in function "int __cdecl BuildCatchObjectHelperInternal___FrameHandler3(struct EHExceptionRecord_ *,void *,struct _s_HandlerType *,struct _s_CatchableType *)" (?BuildCatchObjectHelperInternal___FrameHandler3@@YAHPEAUEHExceptionRecord_@@PEAXPEAU_s_HandlerType@@PEAU_s_CatchableType@@@Z)
FUN_1400088CC.asm.obj : error LNK2019: unresolved external symbol "void * * function_pointers_" (?function_pointers_@@3PAPEAXA) referenced in function "void * __cdecl try_get_function(enum anon::n_14174AEA::function_id,signed char *,enum anon::n_14174AEA::module_id *,enum anon::n_14174AEA::module_id *)" (?try_get_function@@YAPEAXW4function_id@n_14174AEA@anon@@PEACPEAW4module_id@23@2@Z)
FUN_1400088CC.asm.obj : error LNK2019: unresolved external symbol "struct HINSTANCE__ * * module_handles_2" (?module_handles_2@@3PAPEAUHINSTANCE__@@A) referenced in function "void * __cdecl try_get_function(enum anon::n_14174AEA::function_id,signed char *,enum anon::n_14174AEA::module_id *,enum anon::n_14174AEA::module_id *)" (?try_get_function@@YAPEAXW4function_id@n_14174AEA@anon@@PEACPEAW4module_id@23@2@Z)
FUN_140009170.asm.obj : error LNK2019: unresolved external symbol "struct _Mbstatet_ internal_state" (?internal_state@@3U_Mbstatet_@@A) referenced in function "int __cdecl _mbtowc_internal(unsigned short *,signed char *,unsigned __int64,struct crt::cached_ptd_host_ *)" (?_mbtowc_internal@@YAHPEAGPEAC_KPEAUcached_ptd_host_@crt@@@Z)
FUN_1400098B8.asm.obj : error LNK2019: unresolved external symbol "struct crt::stdio_stream_data * * __piob" (?__piob@@3PEAPEAUstdio_stream_data@crt@@EA) referenced in function "int __cdecl _fcloseall(void)" (?_fcloseall@@YAHXZ)
FUN_140009708.asm.obj : error LNK2001: unresolved external symbol "struct crt::stdio_stream_data * * __piob" (?__piob@@3PEAPEAUstdio_stream_data@crt@@EA)
FUN_140009828.asm.obj : error LNK2001: unresolved external symbol "struct crt::stdio_stream_data * * __piob" (?__piob@@3PEAPEAUstdio_stream_data@crt@@EA)
FUN_140009A08.asm.obj : error LNK2001: unresolved external symbol "struct crt::stdio_stream_data * * __piob" (?__piob@@3PEAPEAUstdio_stream_data@crt@@EA)
FUN_1400098B8.asm.obj : error LNK2019: unresolved external symbol "int _nstream" (?_nstream@@3HA) referenced in function "int __cdecl _fcloseall(void)" (?_fcloseall@@YAHXZ)
FUN_140009708.asm.obj : error LNK2001: unresolved external symbol "int _nstream" (?_nstream@@3HA)
FUN_140009A08.asm.obj : error LNK2001: unresolved external symbol "int _nstream" (?_nstream@@3HA)
FUN_14000A09C.asm.obj : error LNK2019: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A) referenced in function recode_masm_50DB9D80A6128037
FUN_14000AFB4.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009708.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009D58.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009D80.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000AE38.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A9E8.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000AB08.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000B02C.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000B0F0.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A1BC.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A650.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A758.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A874.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009CF8.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009DA8.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_140009E64.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A128.asm.obj : error LNK2001: unresolved external symbol "struct crt::lowio_handle_data * * __pioinfo" (?__pioinfo@@3PAPEAUlowio_handle_data@crt@@A)
FUN_14000A9E8.asm.obj : error LNK2019: unresolved external symbol "int _nhandle" (?_nhandle@@3HA) referenced in function "int __cdecl _write_internal(int,void *,unsigned int,struct crt::cached_ptd_host_ *)" (?_write_internal@@YAHHPEAXIPEAUcached_ptd_host_@crt@@@Z)
FUN_14000B02C.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_140009CF8.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_140009DA8.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_140009E64.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_14000A128.asm.obj : error LNK2001: unresolved external symbol "int _nhandle" (?_nhandle@@3HA)
FUN_14000AEF0.asm.obj : error LNK2019: unresolved external symbol "enum crt::app_type acrt::app_type" (?app_type@acrt@@3W40crt@@A) referenced in function "enum crt::app_type __cdecl _query_app_type(void)" (?_query_app_type@@YA?AW4app_type@crt@@XZ)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "struct _onexit_table_t acrt::at_quick_exit_table" (?at_quick_exit_table@acrt@@3U_onexit_table_t@@A) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_140003044.asm.obj : error LNK2019: unresolved external symbol "struct _onexit_table_t acrt::atexit_table" (?atexit_table@acrt@@3U_onexit_table_t@@A) referenced in function "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_unsigned_char__ _mbcasemap" (?_mbcasemap@@3Uglobal_unsigned_char__@state@dual@state_management@crt@@A) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_140003E08.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_unsigned_char__ _mbcasemap" (?_mbcasemap@@3Uglobal_unsigned_char__@state@dual@state_management@crt@@A)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global_unsigned_char__ _mbctype" (?_mbctype@@3Uglobal_unsigned_char__@state@dual@state_management@crt@@A) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_140003E08.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global_unsigned_char__ _mbctype" (?_mbctype@@3Uglobal_unsigned_char__@state@dual@state_management@crt@@A)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "struct crt::state_management::dual::state::global___crt_multibyte_data__ acrt::current_multibyte_data" (?current_multibyte_data@acrt@@3Uglobal___crt_multibyte_data__@state@dual@state_management@crt@@A) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_14000470C.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_multibyte_data__ acrt::current_multibyte_data" (?current_multibyte_data@acrt@@3Uglobal___crt_multibyte_data__@state@dual@state_management@crt@@A)
FUN_140004FD0.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_multibyte_data__ acrt::current_multibyte_data" (?current_multibyte_data@acrt@@3Uglobal___crt_multibyte_data__@state@dual@state_management@crt@@A)
FUN_140005004.asm.obj : error LNK2001: unresolved external symbol "struct crt::state_management::dual::state::global___crt_multibyte_data__ acrt::current_multibyte_data" (?current_multibyte_data@acrt@@3Uglobal___crt_multibyte_data__@state@dual@state_management@crt@@A)
FUN_1400046AC.asm.obj : error LNK2019: unresolved external symbol "bool initialized" (?initialized@@3_NA) referenced in function "bool __cdecl acrt::initialize_multibyte(void)" (?initialize_multibyte@acrt@@YA_NXZ)
FUN_14000AF00.asm.obj : error LNK2019: unresolved external symbol "int __fma3_is_available" (?__fma3_is_available@@3HA) referenced in function "int __cdecl acrt::initialize_fma3(void)" (?initialize_fma3@acrt@@YAHXZ)
FUN_14000AF00.asm.obj : error LNK2019: unresolved external symbol "int __use_fma3_lib" (?__use_fma3_lib@@3HA) referenced in function "int __cdecl acrt::initialize_fma3(void)" (?initialize_fma3@@YAHXZ)
FUN_140008F40.asm.obj : error LNK2019: unresolved external symbol "int scrt::debugger_hook_flag" (?debugger_hook_flag@scrt@@3HA) referenced in function "void __cdecl crt::debugger_hook(int)" (?debugger_hook@crt@@YAXH@Z)
FUN_140009320.asm.obj : error LNK2019: unresolved external symbol "struct _Mbstatet_ internal_pst" (?internal_pst@@3U_Mbstatet_@@A) referenced in function "unsigned __int64 __cdecl crt::mbstring::__mbrtoc32_utf8(unsigned int *,signed char *,unsigned __int64,struct _Mbstatet *,struct crt::cached_ptd_host_ *)" (?__mbrtoc32_utf8@mbstring@crt@@YA_KPEAIPEAC_KPEAU_Mbstatet@@PEAUcached_ptd_host_@2@@Z)
<fresh-migration-root>\recode\build\bin\ReCodeMaterializedSources.exe : fatal error LNK1120: 29 unresolved externals
```

## Iteration 2 Full Compile Diagnostics

Pass 2 used a fresh bundled-GZF migration at `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EQaKsL`. Its `.asm`-only manifest selected 395 inputs: 356 function companions, 29 globals, nine mapped sections, and the one link-only entry fallback. CMake explicitly confirmed it would compile no `.h` or `.cpp` files. `kernel32.def` and `user32.def` were included and generated their import libraries before assembly began.

The Ninja build stopped at the first MASM error before invoking the linker. The full retained output is `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EQaKsL\recode\build\iteration-2-build.log`; the configure log is beside it as `iteration-2-configure.log`. The only compiler diagnostic was:

```text
C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EQaKsL\recode\functions\_global\FUN_140001150\FUN_140001150.asm(43) : error A2076:jump destination must specify a label
```

The relevant generated lines are:

```asm
L_ram_140001168:
DEC ECX

L_ram_14000116a:
CALL 140001150h
```

ML64 rejected the numeric call destination because it requires a label. No linker was run, so iteration 2 produced no LNK diagnostics. The expected artifact `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EQaKsL\recode\build\bin\ReCodeMaterializedSources.exe` does not exist. The exact standard Ninja build command was used without force-link or unresolved-symbol suppression flags; the assembly-source failure was not retried under the validator-only scope.

## Iteration 3 Full Compile Diagnostics

Pass 3 reused the existing fully migrated `EQaKsL` project. The tracked migration-profile rebuild succeeded (`RelWithDebInfo`) and reopened the project in ready mode. Backend startup telemetry reported the global and component TRACE configuration from `dotenv`. The generated-source refresh was admitted through `taskQueue/enqueueFunctions` with `functionIds=["FUN_140001150"]` and `republishGeneratedSource=true`; its RPC operation is `op_b74c490ab2184eeabc05c22c4cd52527` and trace is `e3a610e6be1440f71ea459ef4e4a7053`. It returned `acceptedCount=1`, `skippedExternalCount=0`, and `unknownFunctionCount=0`. Function task 680, regenerated `.cpp`/`.h` tasks 1107/1108, and MASM companion task 1777 completed. The regenerated companion contains `CALL L_ram_140001150` at line 43; the direct-call fix compiles past that function.

Iteration-3 CMake configure selected all 395 `.asm` inputs and confirmed no `.h` or `.cpp` compilation. The generated Ninja link target includes both `generated_import_libraries/kernel32.lib` and `generated_import_libraries/user32.lib`, produced from `kernel32.def` and `user32.def`; no force-link or unresolved-symbol suppression flag was used. The generated target uses the Ninja `Debug` configuration. Configure log: `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EQaKsL\recode\build\iteration-3-configure.log` (1,352 bytes; command-reported elapsed time 2.599 seconds).

The iteration-3 build stopped at `[186/342]` during MASM compilation, before invoking the linker. Full log: `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EQaKsL\recode\build\iteration-3-build.log` (163,834 bytes; file timestamp span 2.535 seconds). The only compiler diagnostic was:

```text
C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EQaKsL\recode\functions\acrt\FUN_140003CB0\FUN_140003CB0.asm(33) : error A2070:invalid instruction operands
```

The rejected generated instruction is:

```asm
L_ram_140003cc4:
MOV R10, qword ptr [14001A090h]
```

No linker diagnostics or executable were produced. The expected executable is `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EQaKsL\recode\build\bin\ReCodeMaterializedSources.exe`; it is absent. Since linking failed, the four focused source-materialization, project-queue, RPC MASM, and native end-to-end suites were not run. This pass changed no implementation or generated function source and used no force flags.

## Iteration 4 Full Link and Focused Validation

Iteration 4 used the required fresh bundled-GZF migration at `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-zjynkp` with no `--project-dir`. The full decompilation coordinator completed 355/355 (`all_internal_functions_and_sources_complete`); final SQLite counts were 1,724 completed decompilation tasks and 366 completed MASM tasks (one section inventory refresh, 356 function companions, nine section regenerations), with no pending/running/retry/failed tasks. `source/tree/status` was idle without errors.

Fresh generated-source checks passed:

- `asm/fptable.asm` exports `recode_section_14001a000_72616d`.
- `FUN_140003C30` uses `[recode_section_14001a000_72616d + 0D0h]` for `0x14001a0d0`.
- `FUN_140003C94` uses `[recode_section_14001a000_72616d + 018h]` for `0x14001a018`.
- `FUN_140003CB0` uses `[recode_section_14001a000_72616d + 090h]` for `0x14001a090`.
- `FUN_140003DA4` uses `[recode_section_14001a000_72616d + 0A0h]` for `0x14001a0a0`.
- The recursive `FUN_140001150` call remains `CALL L_ram_140001150`.

The generated project used an `.asm`-only manifest for `asm`, `functions`, `classes`, `globals`, and `types`, with headers disabled, and a separate MASM fallback entry. CMake selected all 395 inputs and explicitly confirmed no `.h`/`.cpp` compilation. The two DEF-derived import libraries were generated and linked: `kernel32.lib` (12,978 bytes) and `user32.lib` (1,706 bytes). No force-link or unresolved-symbol suppression flags were used.

The exact Visual Studio 2026 x64 Ninja configure command was `cmake -S "<fresh-root>\recode\build" -B "<fresh-root>\recode\build\.ninja-masm-only" -G Ninja -DRECODE_BUILD_READONLY_SOURCES_ONLY=ON`; CMake configure took 4.86 seconds. The exact build command was `cmake --build "<fresh-root>\recode\build\.ninja-masm-only" --target ReCodeMaterializedSources --parallel 4`; all 395 source inputs were selected and Ninja completed the 398/399-step graph successfully in 6.125 seconds. Configure/build logs are `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-zjynkp\recode\build\iteration-4-configure.log` (2,424 bytes) and `iteration-4-build.log` (344,310 bytes).

The linked, link-only validation artifact is `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-zjynkp\recode\build\bin\ReCodeMaterializedSources.exe` (172,544 bytes). Ninja target configuration is Debug x64. Compile flags are `/DWIN32 /D_WINDOWS /EHsc /Ob0 /Od /RTC1 -MDd -Zi`; link flags are `/machine:x64 /debug /INCREMENTAL /subsystem:console /DEFAULTLIB:MSVCRTD`. The executable was not run; the generated fallback entry is only for link validation.

### Focused Test Results

- `build.bat source_materialization --test --gtest_filter=MasmDataSectionMaterialization.*:MasmMaterialization.*:MsvcNameMangler.*` initially ran 64 tests: 62 passed and two `MasmDataSectionMaterialization` output-order assertions failed. The two failed cases were rerun individually and reproduced. The implementation owner then moved the section alias before the existing `_start` label without changing address/object semantics. After that update, the same focused command passed all 64 tests (30 data-section cases, 23 materialization cases, and 11 mangler cases; 15.172-second build/test invocation, 0.10-second CTest runtime). No implementation or test source was edited by the validator.
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.QueuesDataLikeSectionsOnTheBoundedMasmLane` passed twice: the first build/test took about 175 seconds with a 1.01-second CTest case; the post-fix incremental run took 3.212 seconds with a 1.01-second CTest case.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.MaterializesStandaloneMasmDataSections:BackendServiceIntegrationTest.MasmCallUsesPublishedConstructorDefinitionIdentity` passed. Both requested cases ran and passed (10.361 and 11.871 seconds); CTest reported 7/7 entries passed in 18.53 seconds, including zero-match shard processes. Build/test invocation took 270.421 seconds. Its log also contains three nonfatal CMake module-location disagreements for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; Ninja continued and all tests passed.
- `build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` ran for 105.120 seconds and failed in snapshot VERIFY: 356 generated function reports differ from their reviewed snapshots. A representative generated include is `functions/__FrameHandler3/FUN_14000724C/FUN_14000724C.h`, while the baseline expects `functions/FUN_14000724C/FUN_14000724C.h`; companion references use the same added namespace directory. Failure assertions are at `tests/integration/end_to_end_tests.cppm:1584`. Generated outputs are under `build/test-reports/native-function-report-generation`; snapshots under `tests/integration/reports/native-function-report-generation` were not rewritten. Full E2E log: `C:\RE\re\build\iteration4-native-e2e-test.log`.

The successful Ninja link used the freshly generated assembly before the implementation owner's later label-order-only adjustment that moved the new address alias before the existing `_start` label. The owner stated that this change preserves the same address/object semantics. The focused source-materialization suite was rerun against the adjusted renderer and passed, but no provider republication or Ninja relink was performed afterward; the artifact above is the pass-4 pre-order-adjustment link.

Iteration 4 introduced no source edits, manual generated-function edits, snapshot rewrites, staging, or commits. The only unresolved validation result is the 356-report E2E snapshot/path drift; link and the requested focused source-materialization, project-queue, and RPC MASM checks pass.
