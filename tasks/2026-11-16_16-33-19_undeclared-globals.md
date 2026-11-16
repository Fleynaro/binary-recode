# Undeclared Globals in Materialized Decompiler Output

## Task Statement

Continue the original goal of making all 356 decompiled functions and their headers compile in the migration project. Investigate the unresolved undeclared-global problem, identify concrete affected function or functions and show their source code, then propose a solution in this chat. This turn is investigation and proposal; no implementation has been requested yet.

## Execution Timeline

- 2026-11-16 16:33 UTC: Began investigation of undeclared globals in the migration output.
- 2026-11-16: Confirmed the frontend project path and launched `pnpm run dev:extension:migration`. Frontend and backend builds succeeded; the launcher migrated the bundled integration GZF into a fresh temporary ReCode project and opened the migration Extension Development Host.
- 2026-11-16: Inspected the existing full materialization project at `C:\RE\projects\materialized-sources-full-20261116\recode`. It contains 356 function `.cpp` files. Temporarily set only `build/materialized_sources.json` to `mode: all`, ran `build_materialized_sources.bat`, then restored the prior selected-mode JSON byte content. CMake selected 1,211 source/header files; the executable target failed on compiler errors.
- 2026-11-16: Compared all global-related compiler errors against generated `globals/default.h` and the matching Ghidra oracle function reports. Confirmed address-to-symbol/array-element mismatches for two existing global arrays, and a separate phantom global use where the oracle emits a string literal.

## Implementation Details

- No source implementation changes were made. The user's requested outcome for this turn is a diagnosis and proposed fix in chat.
- The full-build compiler log is [compile_global_rerun.log](<../../projects/materialized-sources-full-20261116/recode/build/compile_global_rerun.log>) (the project is outside this source worktree). It reports 15 missing-identifier compiler errors for global-like names across five function bodies. The generated header already declares `_mb_locale_names[4]` and `function_pointers_2[32]` in [globals/default.h](<../../projects/materialized-sources-full-20261116/recode/globals/default.h>).
- Matching Ghidra oracle reports are [FUN_140003C30.md](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C30.md), [FUN_140003C94.md](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C94.md), [FUN_140003CB0.md](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CB0.md), [FUN_140003DA4.md](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003DA4.md), [FUN_140004728.md](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140004728.md), and [FUN_140001C30.md](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001C30.md).
- Proposed fix: resolve each function's data references by `(address space, address)` against the selected global symbol inventory before publishing the function source. Use the canonical emitted symbol name and compute array element offsets from the global base and element size. For example, addresses under `function_pointers` should become the matching element of the emitted 32-element function-pointer array; addresses under `_mb_locale_names` should become the matching element of that four-element array. Do not add duplicate `DAT_*` globals when a containing array is already declared.
- Treat `engine_banner` separately: the Ghidra oracle emits the literal `"GTA-like native analysis integration fixture"`; the source input/rendering path should preserve or recover that string literal instead of outputting the undeclared identifier.

## Problems and Resolutions

- The latest compile failed, so no new executable was linked. CMake selected all sources as requested; the error log contains many unrelated compile failures, but this investigation isolated the undeclared-global class.
- The apparent missing global declarations are mostly a naming/reference mismatch. The canonical declarations already exist, but decompiled function bodies use raw `DAT_<address>` labels rather than the declared array name and index. This explains why simply including `globals/default.h` does not fix those functions.
- `engine_banner` is not an address-backed global in the oracle output at all; the oracle shows a literal string. Declaring a dummy global would compile but would preserve the wrong source representation.
- The new migration profile workspace was created by the migration launch and is separate from the already materialized 356-function project used for this repeat compile. The newly launched migration has metadata marked `analysisComplete`, but it has not yet had all 356 functions explicitly materialized into `.cpp` files in this turn.

## Validation

- `pnpm run dev:extension:migration` in `C:\RE\re-vscode` — successful; built frontend, rebuilt real backend, prepared packaged extension, and launched the real migration Extension Development Host. It migrated the bundled `test_analyzers_integration.exe.gzf` into a fresh temporary project.
- `cmd /c build_materialized_sources.bat` from `C:\RE\projects\materialized-sources-full-20261116\recode\build`, with temporary JSON selection `mode: all` — failed with exit code 1 after selecting 1,211 source/header files. Full output: [compile_global_rerun.log](<../../projects/materialized-sources-full-20261116/recode/build/compile_global_rerun.log>). No executable was produced by this run.
- Direct file inspection confirmed 356 generated function `.cpp` files in the full materialization. `globals/default.h` contains `_mb_locale_names[4]` and `function_pointers_2[32]`, but the failing function bodies reference `DAT_14000d350`, `DAT_14000d358`, `DAT_14000d360`, and `DAT_14001a018/090/0a0/0d0`.
- Oracle comparison: `FUN_140003C94` uses `function_pointers[3]`; `FUN_140003C30`, `FUN_140003CB0`, and `FUN_140003DA4` use `function_pointers[0x1a]`, `[0x12]`, and `[0x14]`; `FUN_140004728` uses `_mb_locale_names[0..3]`. `FUN_140001C30` passes a string literal in both calls where current output uses undeclared `engine_banner`.
- The build config `build/materialized_sources.json` was restored after the all-mode compile; the SDK template and generated `.cpp/.h` files were not edited in this turn.

## Performance and Process Reflection

- Investigation duration was about 15 minutes from 16:33 UTC to the final report update. The migration-profile build took roughly 90 seconds across frontend/backend compilation; the all-source materialized build completed in roughly 30 seconds after CMake reconfiguration.
- The full migration profile was run once. The all-source compiler target was run once. Focused inspection used exact failing filenames and matching oracle reports rather than repeatedly rebuilding.
- No tests were added or run because this turn makes no code change; the C++ compile was the requested validation. The migration launch itself used the default bundled GZF and created a separate temporary project, while source compilation reused the already materialized 356-function project to preserve the task's full-source coverage.
- A future fix should be validated with unit tests for address-to-array-element canonicalization and a focused migration integration test, then by rerunning the full materialized source target.

## Final Outcome

- Repeated the all-source compilation under the `dev:extension:migration` development profile and isolated the undeclared-global failure mechanism. The key global problem is stale/raw address labels in function bodies that fail to resolve to canonical global arrays already declared in the generated global header. The Ghidra oracle confirms the correct names and array indices.
- A second source issue is `engine_banner`: the decompiler output should contain the known literal string shown by the oracle, not a declaration for a fictitious global.
- No source fix has been applied yet. The proposed address-based global reference resolution and literal-string correction are ready for implementation in a follow-up authorized by the user's direction.
