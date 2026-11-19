# Migration Profile Full Source Compilation

## Task Statement

Launch the `dev:extension:migration` profile, decompile every eligible function, and compile every materialized `.cpp` and `.h` artifact selected by `sdk/patch/materialized_sources.json.in` into the project executable. Resolve all compilation failures with general, targeted fixes, prioritizing materialized-source post-processing and changing the decompiler/input layer only when evidence shows that is the correct cause. Compare problematic output with the Ghidra oracle reports, add focused regression tests for meaningful fixes, regenerate affected functions and headers, and report the exact final compilation result. Preserve the current worktree's existing changes. Check available disk space before large operations. Do not run full backend tests; run focused tests for fixes.

## Execution Timeline

- 2026-11-19 20:46:57 UTC - Began the migration-profile compilation verification. Checked existing worktree changes and free disk space before starting.
- 2026-11-19 20:49 UTC - Ran `pnpm run dev:extension:migration`; the profile built frontend/backend and opened a fresh migration destination for `test_analyzers_integration.exe`.
- 2026-11-19 20:50 UTC - Started `taskQueue/startDecompileAll`; its durable coordinator completed all 355 functions that still needed decompilation and source refresh. The migration profile had already materialized the initial function when it loaded the project.
- 2026-11-19 20:52 UTC - First full materialized-source build selected 1,211 files and found two repeated `C2365` diagnostics for one global/function name collision.
- 2026-11-19 20:55 UTC - Added exact-address function-label filtering and a focused regression. The first focused build exposed a C++ designated-initializer ordering error; reordered the new request member and reran the focused suite successfully.
- 2026-11-19 21:03 UTC - Rebuilt and launched the migration profile with the fix, then decompiled all 355 eligible functions again.
- 2026-11-19 21:09-21:14 UTC - Recompiled the 1,211 selected materialized artifacts. The final build exited successfully, produced `ReCodeMaterializedSources.exe`, and reported zero compile/link errors.
- 2026-11-19 21:15 UTC - Updated this report with the implementation, diagnostic counts, and validation result.

## Implementation Details

- Added a bounded callback for resolving selected label addresses against indexed function entries in [`source_materialization_input.cppm`](../core/domain/source_materialization_input.cppm). The runtime adapter supplies those exact entries through `IProjectQuery::function_prototypes_at` in [`backend_source_rpc_globals.cppm`](../runtime/rpc/backend_source_rpc_globals.cppm).
- [`global_symbol_resolver.cppm`](../services/source_materialization/src/global_symbol_resolver.cppm) now removes only label rows whose exact address matches a function entry. The lookup is capped at 64 addresses per query batch; data symbols and labels at non-function addresses are preserved. The rule uses kind/address facts rather than names.
- Added [`OmitsCodeLabelsThatAliasExactFunctionEntries`](../services/source_materialization/tests/global_symbol_resolver_tests.cppm), checking that a label at a function entry is omitted while a label at a data address remains available.
- Updated the source-materialization and core-domain READMEs to document the new lookup contract and behavior.
- The failing label in the generated project was `Symbols:2209`, named `_guard_check_icall`, at address `0x140005040`. That address is the entry of `FUN_140005040` (`_guard_check_icall_nop`); emitting the label as a global object created a same-scope declaration conflict with the `_guard_check_icall` function at `0x140002B20`. The Ghidra oracle confirms the two function identities and entries in [`FUN_140002B20.md`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002B20.md) and [`FUN_140005040.md`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005040.md). The collision came from an imported label/function alias, not a decompiler expression error, so the source identity-resolution layer was the appropriate fix.

## Problems and Resolutions

- The first artifact build failed with two `C2365` diagnostics for `_guard_check_icall` in `globals/default.h`. Both were repeats of one collision between a global label and a function identifier. Resolved by excluding exact function-entry labels during global identity recovery, without name-based special cases or edits to unrelated headers.
- The first focused build failed with `C7560` because the test's designated initializer did not follow the request struct member order. Moved the new field after `lookup_type_sizes`, fixed the runtime initializer order, and reran the focused target successfully.
- The first profile rebuild consequently hit the same designated-initializer compile error in the RPC adapter. After correcting the order, the next profile build completed successfully.
- Two initial artifact-build invocations did not compile anything: one used PowerShell's `%TEMP%` syntax for redirection, and the next used the `recode` directory instead of `recode/build`. The corrected command ran `build_materialized_sources.bat` from the build directory.

## Validation

- Ran `pnpm run dev:extension:migration` in `C:\RE\re-vscode`; final invocation exited 0, rebuilt the backend with the fix, and started the migration extension profile.
- Called RPC `project/status`; the active project was the analyzed `test_analyzers_integration.exe` migration fixture. Called `taskQueue/startDecompileAll` and verified `taskQueue/list` reported `status=completed`, `progressCompleted=355`, `progressTotal=355`, and `resultKey=all_internal_functions_and_sources_complete`. The profile had already materialized the initial function before the explicit queue was started; the finished project contains 356 function `.cpp` files and 356 function `.h` files. The workspace inventory contains 414 function records, including entries without independently materialized bodies.
- Ran `build.bat source_materialization --test`. Final focused CMake/CTest build and `source_materialization_tests` passed (`1/1` CTest target; the new regression is included). One earlier attempt failed on `C7560` and was corrected before this pass.
- Ran `cmd /c .\build_materialized_sources.bat` from the new project's `recode/build` directory. CMake reported `Materialized source selection mode: all` and `Selected 1211 read-only source/header files for all mode.` Final command exit code was 0. It created `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-BHU3XN\recode\build\bin\ReCodeMaterializedSources.exe` (37,376 bytes).
- Final build log: `%TEMP%/migration-all-artifact-build-fixed.log`. It contains **0** `error C...` compiler diagnostics and **0** linker error diagnostics. It contains 1,175 MSVC C/C++ warnings and 5 linker warnings. The linker specifically emitted `LNK4088` because the source-only target uses `/FORCE`; the executable was emitted, but this warning means runtime execution of the materialization harness is not validated by this compile check.
- The first pre-fix full build log `%TEMP%/migration-all-artifact-build.log` showed exactly two repeated `C2365` diagnostics; after the fix the full all-mode build was rerun from a freshly launched migration profile. No full backend test suite was run, per the task constraint.
- Free space on drive C: was checked before and after the large build; it remained above 25 GB. No generated project or user data was deleted.

## Performance and Process Reflection

- Wall-clock time was about 28 minutes 44 seconds (20:46:57-21:15:41 UTC). Approximate active time: 4 minutes reviewing setup/output and diagnosing the symbol collision; 6 minutes implementing, compiling, and running the focused test; 4 minutes rebuilding/relaunching the backend/profile; 2 minutes waiting for the 355-function decompilation; about 7 minutes waiting for the first full artifact compile and 6 minutes for the final full compile; the remainder covered environment setup, report writing, and validation. These stage estimates are approximate and can overlap with command execution.
- Ran the focused source-materialization target twice: first build failed on designated-initializer order, second build and test passed. Ran the profile command three times overall: initial successful launch, one rebuild attempt rejected by the same initializer-order compile error, then a successful incremental rebuild/launch.
- Ran the artifact build four times: two shell/path attempts failed before compilation; one actual pre-fix build exposed the name collision; one final build after the fix passed. The heavy final build spent several minutes compiling a large generated header unit, which dominates iteration time.
- Did not run the full backend suite because the task and earlier user direction restrict validation to focused tests. The source-materialization test was the narrow relevant coverage for the changed resolver.
- A similar task would be faster if the materialized build script surfaced selected source counts before launch and used a stable non-temporary migration workspace, avoiding reimport and making incremental compile output easier to inspect. One command attempt could also have been saved by checking the script's actual `recode/build` location before invoking it.

## Final Outcome

- Completed the migration-profile run, full eligible-function decompilation, focused regression test, and a successful C++ compilation/link of all 1,211 artifacts selected in all mode.
- The resulting `.exe` exists. There are no compiler or linker errors. MSVC emitted warnings and the source-only linker emitted `LNK4088` due to `/FORCE`; the acceptance here is syntactic compilation and executable generation, not execution of this reconstruction harness.
- Generalized fix filters code labels by exact function-entry address. Data labels remain included, and no unrelated headers or hard-coded symbol names were added.
- Full backend tests were intentionally skipped. Remaining follow-up, if desired, is to assess the existing warning volume and `/FORCE` linker behavior separately; neither prevented this source compilation from succeeding.
