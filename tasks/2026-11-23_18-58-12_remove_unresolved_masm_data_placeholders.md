# Remove Unresolved MASM Data Placeholders

## Task Statement

Remove synthetic MASM data placeholders emitted for unresolved references. Rebuild the backend and frontend, restart the migration profile, and compile and link every source selected by `materialized_sources.json.in`. The requested outcome is zero compilation and linker errors. During execution, the user clarified that absolute-address `LEA` cases require a broader address-symbol strategy and must not receive one-off fixes now; continue fixing independent, smaller compileability problems.

## Execution Timeline

- 2026-11-23 18:58:12 UTC — Started the task and created this report in the paired worktree.
- 2026-11-23 19:24 UTC (approx.) — Removed the broad unresolved-data placeholder path and added a focused regression test for an unresolved reference beside an RSP-relative stack operand.
- 2026-11-23 19:29 UTC (approx.) — The first source-materialization test build hit a transient MSVC `LNK1104` for a test object while Ninja was still compiling it. Immediate retry linked and passed.
- 2026-11-23 19:31 UTC (approx.) — Rebuilt `rpc_compile`; backend compilation succeeded.
- 2026-11-23 19:35 UTC (approx.) — Built frontend/backend and relaunched the migration command on the existing v2 project. A full manifest build identified absolute-address `LEA` as the first MASM blocker.
- 2026-11-23 19:40 UTC (approx.) — Per user direction, removed a short-lived local rewrite that converted absolute `LEA` to `MOV`; kept this case for the broader address-symbol work.
- 2026-11-23 19:48 UTC (approx.) — A diagnostic build of the old v2 generated source exposed invalid casts from const arrays in `globals/default.cpp`. Fixed the common array-pointer initializer path in the C++ global initializer planner and updated its tests.
- 2026-11-23 19:54 UTC (approx.) — Rebuilt the source-materialization target and relaunched frontend/backend.
- 2026-11-23 19:57 UTC (approx.) — Started a fresh migration profile/project (v3), waited for migration and header generation to settle, and ran project decompilation to completion (355/355 functions).
- 2026-11-23 20:00 UTC (approx.) — Configured v3 `materialized_sources.json.in` and `materialized_sources.json` to compile every header and non-function C++ source while selecting function `.asm` files instead of function `.cpp` files.
- 2026-11-23 20:07 UTC — The requested full-source build stopped on `FUN_1400011E0.asm:22` (`LEA RDX, [140000000h]`). A diagnostic build excluding the 20 affected MASM files compiled the other 1,289 selected sources and reached the linker; its 23 unresolved references are diagnostic artifacts from excluding object files and are not a valid full-set linker result.

## Implementation Details

- Removed the generic fallback that fabricated 16 zero bytes and a local `.data` definition for every unresolved non-function reference. Stack and register references are not treated as image data. Real absolute memory references may still receive a local literal backing only when the instruction contains that address, its operand width is explicit, and the requested bytes are read from the image (or the range is genuinely uninitialized). See [backend_source_rpc_masm.cppm](../runtime/rpc/backend_source_rpc_masm.cppm).
- Kept synthetic function stubs local to their assembly unit. Added a unit regression test ensuring unresolved references next to `[RSP + offset]` do not create `.data` or `__recode_local_data` records in [masm_materialization_tests.cppm](../services/source_materialization/tests/masm/masm_materialization_tests.cppm).
- Fixed C++ array pointer initializers to pass through `const std::uint8_t*` and remove constness explicitly before casting to the recovered target pointer type. This fixes generated MSVC errors for pointers to const string and wide-string arrays while preserving the target address. Updated [global_initializer_planner_tests.cppm](../services/source_materialization/tests/global_initializer_planner_tests.cppm); implementation is in [global_initializer_planner.cppm](../services/source_materialization/src/cpp/global_initializer_planner.cppm).
- The final test project is `C:\RE\projects\masm-no-placeholder-20261124-v3`. Its source manifest has mode `all`, includes all headers, excludes `functions/*.cpp`, and includes `functions/*.asm`. It selected 1,309 read-only sources. The profile has 356 generated MASM companions; no `__recode_local_data` or `DB 16 DUP (0)` placeholders were found.
- The v3 materialization target links all configured headers, globals, non-function C++, and MASM files into `ReCodeMaterializedSources.exe`. Runtime equivalence was not validated.

## Problems and Resolutions

- **Synthetic data for unresolved references:** Removed the indiscriminate storage fabrication. Regression coverage confirms a stack-relative store remains a register-plus-offset operand without creating global storage.
- **Transient test-link race:** The first `source_materialization --test` invocation failed with `LNK1104` for `source_text_rewriter_tests.cppm.obj` while that object was still being built. A clean immediate retry succeeded; it was an environment/build scheduling failure, not a source error.
- **Const-array pointer casts:** Old v2 output directly cast const array expressions to mutable `int1*`/`wchar_t*`. The planner now performs an explicit const-removing conversion. Fresh v3 generation shows the new form, and the source-materialization tests pass.
- **Absolute `LEA` operands:** Full manifest compilation stops at `LEA RDX, [140000000h]` with MASM `A2070: invalid instruction operands`. The address is valid in the disassembly but is not encodable as a 64-bit absolute memory operand by `ml64`. Fresh generation contains 28 such instructions across 20 assembly files. Per user direction no one-off rewrite was retained; these require the broader symbol/address approach.
- **Linker diagnostic after excluding blockers:** Excluding those 20 files allowed the other sources to compile, but removed definitions referenced by the remaining objects and produced `LNK1120` with 23 unresolved external references. This does not establish the linker result for the complete source set; the full set cannot currently reach link until the MASM blockers are handled.
- **Temporary-log cleanup:** A command that also attempted to remove the first small temporary build log was rejected by the command safety review. The test-project build logs were retained for inspection; no source or project data was deleted.

## Validation

- `.\build.bat source_materialization --test` — Passed after the placeholder changes (one transient failed attempt followed by a successful retry), passed after removing the temporary `LEA` rewrite, and passed after the const-array initializer fix. The final run built the changed planner and test target; CTest reported `1/1` test executable passed.
- `.\build.bat rpc_compile` — Passed.
- `pnpm run dev:extension:migration -- --project-dir "C:\RE\projects\masm-no-placeholder-20261124-v3"` — Frontend and backend builds passed; isolated migration profile started with `blindtiger.masm` installed. Migration completed, then `taskQueue/startDecompileAll` completed 355/355 functions with zero failed queue tasks.
- `cmd.exe /d /c build_materialized_sources.bat` in the v3 project — **Failed**, with all 1,309 configured sources selected. First reported error: `FUN_1400011E0.asm(22): error A2070: invalid instruction operands`.
- Diagnostic-only build temporarily excluding the 20 `.asm` files containing absolute-address `LEA` — The remaining 1,289 selected files compiled; link failed with 23 unresolved references because excluded files also supplied definitions. The original manifest was restored automatically in `finally`.
- `git diff --check` — Passed.
- Fresh generated `.asm` scan — 356 files; no matches for `__recode_local_data` or `DB 16 DUP (0)`.

## Performance and Process Reflection

- Total wall-clock duration at the final report update: approximately 70 minutes, from 18:58:12 UTC to 20:07 UTC on 2026-11-23.
- Investigation and orchestration took roughly 20 minutes; source edits and test adjustments roughly 10 minutes; backend/frontend builds and profile setup roughly 15 minutes; migration/decompilation and broad materialized-source diagnostics roughly 25 minutes. These are estimates from command start/end times and waits.
- `source_materialization --test` ran four times: one failed attempt (~44 seconds) due to the transient object-file link race, then successful retries (~3 seconds, ~13 seconds, and ~39 seconds including build work). Focused CTest was used because it exercises the changed generator modules without rebuilding the full application.
- `rpc_compile` ran once for the initial backend change (~80 seconds). The migration profile build later rebuilt the backend as part of the integrated workflow. Frontend build ran as part of each profile launch; the final fresh-project launch reused the unchanged backend build and completed startup in about 10 seconds.
- The full manifest build on v3 failed in about 4 seconds at its first MASM error. The diagnostic build with 20 temporary per-file exclusions took about 3 minutes and reached link; it was intentionally used only to separate independent source compilation from blockers, not as acceptance evidence.
- A first v3 build used the default `all` manifest and exposed a decompiled C++ function compile error; this was a configuration mismatch with the task. The manifest was corrected to the requested `.asm` function fallback configuration before the acceptance build.
- Disk free space was about 16.5 GiB before the work and remained about 17 GiB during project builds. No agents or worktree conflicts were involved.
- A faster next iteration would preserve the acceptance manifest in the migration fixture before its first build, and use a resolver-level address-symbol design before asking MASM to compile absolute `LEA` operands.

## Final Outcome

The synthetic unresolved-reference data fallback is removed, the independent const-array C++ generation error is fixed, source-materialization tests pass, frontend/backend builds succeed, and a fresh migration profile completed with 355/355 functions decompiled. The v3 manifest correctly selects MASM for functions. The requested zero-error full compile/link result is **not achieved**: 28 absolute-address `LEA` instructions across 20 function assemblies stop the full build at MASM assembly. Per user direction, those cases were not patched individually. The complete-set linker status remains unknown until the broader address/symbol strategy resolves them. Three small diagnostic build logs remain under the v3 project's `recode/build` directory because cleanup was rejected by the command safety review.
