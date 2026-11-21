# Migration Profile Full Compilation

## Task Statement

Launch the `dev:extension:migration` development profile, decompile every eligible function through the runtime RPC task queue, and compile the generated source artifacts selected by the migration project's materialized-source configuration. Record the compilation outcome in this English report, grouping any compiler diagnostics and identifying affected functions and source locations. Do not treat warnings as compile errors; if compilation fails, preserve the diagnostics needed to explain the failures.

## Execution Timeline

- 2026-11-21 12:28:44 UTC. Started the task and created this report before running the profile or examining compiler results. C: had about 53.4 GiB free.
- 2026-11-21 12:29 UTC. Checked repository state and scripts. Existing backend instances belonged to two other worktrees; neither was touched. Confirmed `dev:extension:migration` launches a real migration host using the bundled `test_analyzers_integration.exe.gzf` fixture by default.
- 2026-11-21 12:29 UTC. Ran `pnpm run dev:extension:migration` from `C:\RE\re-vscode`. The frontend build passed, the unchanged backend build was reused from `C:\RE\re`, extension packaging passed, and VS Code started a new migration host with an isolated temporary destination.
- 2026-11-21 12:30 UTC. RPC discovery found backend instance `op_d105aa9c92d640ca4e58f95a0b984d42`. `project/status` showed the fixture project open and analysis ready at `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-mQzXvX` (project ID `migration-project-660295308649900`).
- 2026-11-21 12:30 UTC. Called `taskQueue/startDecompileAll`. The stable task ID was 602. Final `taskQueue/status` reported 356 eligible functions, 0 pending functions, `ready=true`, the project decompilation task completed, and no pending, running, retry-wait, or failed queue tasks.
- 2026-11-21 12:34–12:38 UTC (approx.). Ran the generated `recode/build/build_materialized_sources.bat`. CMake selected 1,309 read-only source/header artifacts in `all` mode with `includeAllHeaders=true`; MSVC compiled them and linked both configured executables. The command returned exit code 0.
- 2026-11-21 12:39–12:49 UTC. Grouped the captured compiler/linker/build-system warnings, checked representative generated source locations, confirmed both executable files exist, and completed this report. No compile errors were found.

## Implementation Details

- No product source changes were made for this diagnostic task. The current working tree already contained changes from the paused courier-shift task; those changes were left untouched.
- The launched profile used the bundled migration fixture, not the separate persisted courier-shift project. It created a temporary workspace at `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-mQzXvX`.
- The migration project's generated `recode/build/materialized_sources.json` had settings `{"mode":"all","includeAllHeaders":true,"pathRules":[]}`. The generated [materialized-source CMake logic](../sdk/patch/recode_materialized_sources.cmake) selected 1,309 files: 356 function `.cpp` files and 953 `.h` files (356 function headers, 596 type headers, and one global header). Each selected header was compiled through a generated standalone header translation unit; the executable target also compiled the generated entry and its precompiled-header source.
- The build produced `ReCodeMaterializedSources.exe` (57,856 bytes) and `ReCodeImportedApiFixture.exe` (122,880 bytes) under the temporary project's `recode/build/bin` directory. The first is a compile-validation image; the linker explicitly warns that the `/FORCE:MULTIPLE` image may not run.
- There were **zero compiler errors**. There were warning groups detailed below. These warnings are not failures of this compile, but several point to source-quality or behavior-recovery concerns that merit separate fixes if warning-free or runtime-safe output is required.

### Diagnostic groups

Counts below distinguish unique affected function artifacts from compiler emissions. Shared-header diagnostics are repeated when a header is compiled into many standalone translation units. MSVC's C4312 diagnostic also emits explanatory continuation lines, so its 20 warning-labelled log lines represent four actual pointer-conversion warnings.

#### 1. Packed type declarations request alignment below their natural alignment — MSVC C4359

- 699 warning emissions from four declaration sites in three headers:
  - `types/ghidra/IMAGE/RESOURCE/RESOURCE.h:47` — `DIRECTORY_ENTRY_DirectoryUnion`, repeated 233 times.
  - `types/ghidra/PE/IMAGE/RESOURCE/RESOURCE.h:86,110` — `DIRECTORY_ENTRY_NameUnion` and `DIRECTORY_ENTRY`, repeated 232 times each.
  - `types/ghidra/tag/tag.h:497` — `tag::ARRAYDESC`, emitted twice.
- Representative source:

  ```cpp
  #pragma pack(push, 1)
  union alignas(1) DIRECTORY_ENTRY_DirectoryUnion {
      uint4 OffsetToData;
      ::IMAGE::RESOURCE::DIRECTORY_ENTRY_DirectoryStruct IMAGE_RESOURCE_DIRECTORY_ENTRY_DirectoryStruct;
  };
  ```

- MSVC says `alignas(1)` is below the natural alignment required by the members (4 bytes here), so it ignores the requested alignment. A general follow-up should reconcile recovered packing/alignment metadata with member alignment and verify the resulting `sizeof`/`alignof`/field offsets; blindly changing the alignment could break the binary layout.
- No function artifacts are responsible; these are generated type headers.

#### 2. Generated C runtime declarations disagree with DLL import linkage — MSVC C4273

- 129 warning emissions across these 21 function artifacts:
  `FUN_14000297C`, `FUN_140002AD8`, `FUN_140002AFC`, `FUN_140002B38`, `FUN_14000327C`, `FUN_140003560`, `FUN_1400035E0`, `FUN_140004CB0`, `FUN_1400052B0`, `FUN_1400053F0`, `FUN_1400059D0`, `FUN_140005A70`, `FUN_140005B80`, `FUN_140005BC0`, `FUN_140005BD0`, `FUN_1400090C0`, `FUN_1400090D0`, `FUN_1400090E0`, `FUN_1400098B8`, `FUN_140009CAC`, and `FUN_14000B1DC`.
- The conflicting declarations include CRT names such as `abort`, `_errno`, `_free_base`, `_invalid_parameter_noinfo`, `_malloc_base`, and `_exit`. Example from `functions/FUN_140002B38/FUN_140002B38.h:7`:

  ```cpp
  extern "C" [[noreturn]] void_t __cdecl abort(void);
  ```

- Likely cause: a generated declaration for an imported CRT function lacks or disagrees with the toolchain's `dllimport`/linkage attributes. General remedy: carry import/linkage metadata into the generated declaration and ensure a symbol has one consistent declaration contract across translation units.

#### 3. Results of instruction helpers are discarded despite `[[nodiscard]]` — MSVC C4834

- 72 warning emissions across 16 functions:
  `FUN_140002B90`, `FUN_140002FD0`, `FUN_140003044`, `FUN_140003638`, `FUN_14000383C`, `FUN_14000389C`, `FUN_1400038C4`, `FUN_140003A7C`, `FUN_140003E08`, `FUN_140004384`, `FUN_1400045F4`, `FUN_1400053C0`, `FUN_1400088CC`, `FUN_140009B4C`, `FUN_140009CB4`, and `FUN_14000B1C0`.
- All 72 locations are 36 `LOCK();` and 36 `UNLOCK();` statements. Example from `functions/FUN_140002B90/FUN_140002B90.cpp:21-26`:

  ```cpp
  acrt::lock(param_1->lock_id);
  pcVar1 = (*param_2->ptd)->_multibyte_info;
  LOCK();
  pcVar1->refcount = pcVar1->refcount + 1;
  UNLOCK();
  acrt::unlock(param_3->lock_id);
  ```

- The generated `types/builtins.h` defines both helpers as `[[nodiscard]] inline auto` forwarding to a generic fallback. Because the decompiled instruction is a side-effect statement, its fallback result is ignored. General remedy: model the SLEIGH operation's actual result/side-effect contract and avoid `[[nodiscard]]` for operations whose result is not semantically consumed; do not suppress the warning at each call site.

#### 4. Recovered register/stack values are declared but never initialized — MSVC C4700

- 36 warnings across 21 functions:
  `FUN_1400012B0`, `FUN_140004ED4`, `FUN_140005240`, `FUN_140005C60`, `FUN_140005C80`, `FUN_140006550`, `FUN_140006920`, `FUN_140006A50`, `FUN_140006A70`, `FUN_140007214`, `FUN_140007F20`, `FUN_14000828C`, `FUN_140008AD0`, `FUN_140008B20`, `FUN_140008B80`, `FUN_140008F60`, `FUN_14000AF00`, `FUN_14000B3E0`, `FUN_14000B400`, `FUN_14000B440`, and `FUN_14000B470`.
- Warning names include `in_RCX`, `in_RDX`, `in_R8`, `in_RAX`, `unaff_GS_OFFSET`, `extraout_RAX`, `UNRECOVERED_JUMPTABLE`, and synthetic stack/register inputs. Example from `functions/FUN_1400012B0/FUN_1400012B0.cpp:12-17`:

  ```cpp
  undefined4 in_RDX;
  iVar1 = /* recovered indirect call */
      (param_1, CONCAT44(in_RDX, param_2));
  ```

- General remedy: improve input/register/stack value recovery or represent genuinely unknown machine state explicitly. Initializing these to arbitrary constants would silence a warning while changing behavior and is not recommended.

#### 5. Pointer-width conversions narrow or widen values — MSVC C4311 and C4312

- C4311: 7 pointer-truncation warnings across `FUN_14000A1BC`, `FUN_14000A650`, `FUN_14000A874`, and `FUN_14000B470`. Example at `FUN_14000A1BC.cpp:238`:

  ```cpp
  uVar2 = (__return_storage_ptr__->lf_count - (int4)puStack_98) + (int4)param_2;
  ```

  The explicit `int4` casts reduce pointer-width values to 32 bits. A general fix should preserve address-width arithmetic (for example, pointer-sized integer types) where the expression is address arithmetic, while retaining genuine 32-bit arithmetic when evidence supports it.
- C4312: four actual invalid-size cast warnings (20 warning-labelled lines including MSVC type-detail continuations) across `FUN_14000299C`, `FUN_140002B38`, `FUN_140007214`, and `FUN_14000AF00`. Three arise when a generic `swi(...)` fallback value is converted to a function pointer; one converts a fallback result to `int4*`. Example from `FUN_140007214.cpp:16-17`:

  ```cpp
  pcVar1 = (code *)swi(0x29);
  (*::re::unverified_call_target(reinterpret_cast<void (*)(undefined8)>(pcVar1)))(0xd);
  ```

- General remedy: retain pointer-sized result types for unknown instruction/helper results and recover the proper target type before converting. Do not add blanket casts that hide a width mismatch.

#### 6. A recovered switch has no return for unmatched values — MSVC C4715

- One warning in `FUN_1400011E0`, function `switch_mode`, at line 30. Cases 0 through 7 return values, but the function has no default path:

  ```cpp
  switch (param_1) {
    case 0: return 10;
    // cases 1 through 7 also return
  }
  ```

- General remedy: recover the missing default/unreachable behavior from control flow or the oracle before adding a return. An arbitrary fallback could alter behavior.

#### 7. Duplicate or inconsistent symbols are forced through link — linker warnings

- `LNK4006` reports duplicate definitions of `__security_cookie` (recovered `FUN_1400028C4`) and `__doserrno` (recovered `FUN_140002AD8`).
- `LNK4217` and `LNK4286` report `_msize_base` defined by `FUN_140005B80` but imported by `FUN_1400059D0` and `FUN_140005BC0`.
- `LNK4088` warns that the image may not run because it was generated using `/FORCE`. The materialized-source CMake target intentionally enables `/FORCE:MULTIPLE` so duplicate native CRT implementations do not prevent compile-validation output. The executable exists; runtime correctness is not established by this build.
- General remedy: distinguish recovered definitions from imported CRT symbols and resolve their ownership/linkage consistently. Keep `/FORCE` limited to the non-executed compile-validation target.

#### 8. Build outputs live under the Windows temporary directory — MSBuild MSB8029

- Four MSB8029 warnings say the intermediate/output directories are under `%TEMP%`, which can impair incremental builds. This came from the migration launcher creating its default temporary workspace. It did not stop compilation. For repeat incremental builds, use a persistent migration project directory rather than the launcher's default temporary destination.

## Problems and Resolutions

- The first RPC discovery immediately after profile launch had not yet published the new backend instance; a follow-up discovery found it. No other worktree backend was stopped or modified.
- The first captured `taskQueue/startDecompileAll` invocation returned no text from the command runner. A repeat request coalesced onto the same stable task ID 602; the queue reported one completed project-decompilation task, not duplicate work.
- One PowerShell warning-extraction command failed immediately from nested quote syntax (0.4 seconds). A simpler extraction command succeeded; no project files were changed by the failed command.
- The first executable existence check looked under `recode/bin`, while the generated CMake target writes to `recode/build/bin`. That read-only check reported the wrong paths missing; the build log's final `Built` lines identified the actual output directory, where both executables were then verified.
- No compiler errors occurred, so no code fix was needed for this request. The diagnostic warnings are documented as follow-up candidates rather than silently suppressed.

## Validation

- `pnpm run dev:extension:migration` — exit code 0, 19.5 seconds. Frontend build and extension packaging passed; the backend build was reused because sources were unchanged. The launcher used the bundled `test_analyzers_integration.exe.gzf` and opened the temporary migration project.
- `runtime/rpc/rpc-agent.bat discover` — found the live backend for `C:\RE\re`.
- `runtime/rpc/rpc-agent.bat call <instance> project/status "{}"` — project `migration-project-660295308649900` open, analysis ready.
- `runtime/rpc/rpc-agent.bat call <instance> taskQueue/startDecompileAll "{}"` — returned task ID 602.
- `runtime/rpc/rpc-agent.bat call <instance> taskQueue/status "{}"` — 356 eligible functions, zero missing/pending functions, `ready=true`, project decompilation status `completed`, and zero failed or nonterminal queue work.
- From `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-mQzXvX\recode\build`, ran `cmd.exe /d /c "build_materialized_sources.bat > C:\Users\Fleynaro\AppData\Local\Temp\migration-materialized-compile-20261121.log 2>&1"` — exit code 0, approximately 196 seconds. The generated CMake configuration reported `mode: all`, `includeAllHeaders=true`, and selected 1,309 read-only `.cpp`/`.h` artifacts.
- Build outputs: `recode/build/bin/ReCodeMaterializedSources.exe` (57,856 bytes) and `recode/build/bin/ReCodeImportedApiFixture.exe` (122,880 bytes).
- Compiler errors: **0**. Warning totals: 964 MSVC `C*` warning-labelled output lines (16 are explanatory continuation lines for four C4312 casts), 5 linker warning lines, and 4 MSBuild warning lines. Thus there are 957 warning diagnostics after excluding those 16 continuations. Detailed groups, affected functions, and examples are above.
- Compiler log: `%TEMP%\migration-materialized-compile-20261121.log`.
- No backend test suite was run; the requested validation was full materialized-source compilation. The earlier backend suite results belong to the previous courier-shift task.

## Performance and Process Reflection

- Total task wall-clock time was about 20 minutes 25 seconds (12:28:44–12:49:09 UTC). The profile launch took 19.5 seconds; the materialized build took about 196 seconds. About 16 minutes 50 seconds beyond those measured commands went to the RPC task lifecycle, checking target selection and outputs, grouping warning locations, and writing the report; these activities were not separately timed. The generated compile target checked 1,309 selected artifact files and linked two small executables.
- The compile command was run once and succeeded. It took several bounded waits because the shell runner returned a session while MSVC compiled the generated source set; one active compiler process was confirmed, and the full log later showed completion and both executables. No rebuild retry was needed.
- One RPC command response was not captured on the first attempt; the repeated idempotent start request coalesced to the same stable task. One warning-analysis command failed due to PowerShell quoting and was corrected immediately; time lost was under one second. A separate existence-check typo used the wrong output folder and was resolved by reading the build log and checking the actual path; it did not cause a rebuild.
- No test suite was needed for this report-only validation, and no source fix was made. No subagents, extra worktrees, merges, or parallel code edits were used. The temporary workspace uses `%TEMP%`, which explains the MSB8029 incremental-build advisory.

## Final Outcome

- The migration profile launched successfully, all 356 eligible functions were decompiled, all 1,309 selected read-only source/header artifacts compiled, and both configured executables were produced.
- There are **no compilation errors** in this run. There are 957 actual warning diagnostics grouped and documented above. The generated source is compileable under this target configuration, but warnings about uninitialized synthetic inputs, pointer-width conversions, ignored instruction-helper results, recovered type alignment, and forced duplicate symbols remain relevant source-quality/runtime follow-up items.
- No implementation changes or warning suppressions were made. The `LNK4088` warning means the produced compile-validation executable is not asserted to be runtime-safe.
