# Migration Import-Wrapper Compilation Regression Fix

## Task Statement

Identify and fix the migration-profile C++ compilation errors in `FUN_140003C8C`, `FUN_140003CA0`, and `FUN_140003CA8`. The project compiled before, so inspect recent commits for regressions and use that history to guide the investigation. Make a general, localized correction rather than hard-coding these APIs. Add focused regression tests and validate the fix against a full migration artifact build.

## Execution Timeline

- **2026-11-22 22:55:23 UTC** - Started the regression investigation and created this report.
- Reviewed the prior full migration compile, which had 9 MSVC diagnostics across the three named functions, and inspected the latest call-recovery changes and the Ghidra reports for those functions.
- Added a regression test first. It reproduced both failure modes: an imported-call rewrite could rename a wrapper definition, and a global-qualified bare import call was not rewritten to the generated imported namespace.
- Fixed the function-body boundary and import-call matching. The focused test and the full `source_materialization_tests` suite passed.
- **2026-11-22 23:14 UTC (approx.)** - `pnpm run dev:extension:migration` finished building and launched the migration workspace. Full RPC decompilation completed for all 355 eligible functions.
- **2026-11-22 23:15:55 UTC** - Started the full generated artifact build. CMake selected all 1,309 materialized source/header inputs.
- **2026-11-22 23:20:35 UTC** - The complete materialized-source and imported-API fixture builds succeeded and emitted their executables; no compiler errors were reported.
- **2026-11-22 23:23:46 UTC** - Re-ran the focused CTest target after final review; it passed. Completed the report update.

## Implementation Details

The issue was in imported-call rewriting. `source.find('{')` treated the opening brace of an enclosing namespace as the function body. That made a wrapper's own definition eligible for imported-call rewriting when the wrapper and imported API shared a name. Separately, a call such as `::FlsGetValue(...)` was not matched as a bare imported symbol because the leading global-scope qualifier was not accounted for. The call therefore missed namespace qualification and call-argument adaptation.

Recent commit `56e5e98f2` (`fix(generated-source): preserve ABI across direct calls and tail wrappers`) changed direct-call/import binding. The first-brace assumption predates that commit, so the evidence points to an interaction between the newer binding path and an older boundary bug, rather than claiming that the latest commit alone introduced the entire defect.

The fix is source-shape and binding based, not API-name based:

- [`source_text_rewriter.cppm`](../services/source_materialization/src/source_text_rewriter.cppm#L4691) finds the function body after generated markers and namespace wrappers.
- [`source_text_rewriter.cppm`](../services/source_materialization/src/source_text_rewriter.cppm#L5710) restricts imported-call handling to expressions after that body boundary, recognizes a global-qualified bare import such as `::Api`, and rewrites it using the verified imported binding. Already-qualified names remain intact unless the global qualifier is the only mismatch.
- [`source_text_rewriter.cppm`](../services/source_materialization/src/source_text_rewriter.cppm#L6044) contains the bounded function-body locator.
- [`source_text_rewriter_tests.cppm`](../services/source_materialization/tests/source_text_rewriter_tests.cppm#L289) adds `PreservesWrapperDefinitionAndQualifiesGlobalImportCall`, which checks that a wrapper declarator remains unchanged while its global-qualified imported call becomes namespaced.
- [`README.md`](../services/source_materialization/README.md#L98) and the [test README](../services/source_materialization/tests/README.md) document the behavior and coverage.

On regenerated migration output, `FUN_140003C8C` and `FUN_140003CA0` keep their definitions inside `namespace acrt` and call `KERNEL32_DLL::FlsGetValue` / `KERNEL32_DLL::FlsSetValue`. `FUN_140003CA8` likewise retains its `acrt` wrapper signature and calls `KERNEL32_DLL::InitializeCriticalSectionEx` with a localized pointer conversion at the import call.

## Problems and Resolutions

- **Imported rewrite changed a function definition.** The first `{` in a namespaced translation unit belongs to the namespace wrapper, so it was not a valid function-body boundary. Replaced it with a boundary found after the generated function marker and namespace preamble, and gated imported-call rewrites on that boundary.
- **Global-qualified imported calls were not bound.** Matching compared `::Api` as if it were already a fully-qualified library name. Matching now distinguishes a global-qualified bare symbol from a call already qualified with a namespace, allowing the former to use the verified import binding while preserving the latter.
- **The initial new regression test failed as intended.** After the implementation change, the focused regression and the complete materializer suite passed.
- **Test build setup needed correction.** The first test build had no test target because the local CMake cache had `BUILD_TESTING=OFF`; reconfigured with `-DBUILD_TESTING=ON`. A first compiler environment could not find `cstddef`, and mixing the VS 18 compiler with VS 2022 headers caused STL redefinition errors. Re-running with the VS 18 `vcvars64.bat` environment built and ran the tests successfully. These were setup/toolchain failures, not source regressions.
- **The complete artifact build emitted warnings.** MSVC reported existing alignment and DLL-linkage warnings; the linker also reported `/FORCE`-related duplicate/unresolved-symbol warnings. The build nevertheless completed with exit code 0 and generated both target executables. These warnings do not indicate failures in the three repaired wrappers, but the `/FORCE` warning means runtime behavior of the aggregate executable was not validated here.

## Validation

- `cmake -S . -B build -DBUILD_TESTING=ON` - succeeded (about 5.4 seconds); enabled the focused test target in the local test build.
- Focused regression, `SourceMaterializationTextRewrite.PreservesWrapperDefinitionAndQualifiesGlobalImportCall` - failed before the fix as expected, then passed after the fix.
- `ctest --test-dir build -R '^source_materialization_tests$' --output-on-failure` - passed, **390/390 tests**; the test executable reported 0.15 seconds of test time.
- `pnpm run dev:extension:migration` from the VS Code checkout - frontend and backend build succeeded and the migration workspace opened.
- `rpc-agent.bat` `taskQueue/startDecompileAll` and `taskQueue/status` - **355/355 eligible functions completed**, 0 failed, 0 pending, 0 running, and 0 retry-wait tasks. The project catalog contained 356 functions; 355 were eligible for internal-function decompilation.
- Inspected regenerated `.cpp` and `.h` artifacts for all three named functions and confirmed their wrapper names, namespaces, and imported call targets.
- `build_materialized_sources.bat` in the migration project's `recode/build` directory - **passed**. CMake reported `mode: all`, `includeAllHeaders: true`, and 1,309 selected source/header inputs. Both `ReCodeMaterializedSources.exe` and `ReCodeImportedApiFixture.exe` were produced. The full build took approximately **4 minutes 40 seconds**, based on the MSBuild process start and output executable timestamps. No compiler errors were emitted.
- `git diff --check` - passed; Git printed only line-ending normalization notices for the modified source/documentation files.
- No full backend test suite was run: the requested validation was the focused regression suite plus a full migration artifact build.

## Performance and Process Reflection

- Total wall-clock time from report creation through final update was about **28 minutes 23 seconds**. The full artifact build took about **4 minutes 40 seconds** and accounted for most of the observed waiting. The migration launch and backend build completed successfully, but their exact elapsed duration was not captured by the command output.
- Investigation and editing took approximately 10-15 minutes, estimated from the task timeline; no separate time tracker was used. The focused test build took a few seconds after configuration, and the complete materializer test run took under a second of reported test time.
- One full migration artifact build was run after the fix. It compiled all 1,309 selected inputs and linked the two expected executables. It was run once because it directly validates the acceptance criterion; an incremental rerun would not add meaningful evidence.
- The long build command exceeded the command runner's 30-second synchronous window and required several bounded waits. Its compiler output was very large because common warnings repeated across generated header checks; redirecting build output to a task log and summarizing diagnostics would reduce tool overhead in a future run.
- Test setup incurred retries due to the disabled CMake test option and mismatched MSVC environment. Reusing the correct VS 18 environment and enabling `BUILD_TESTING` resolved them. No parallel-agent conflicts or duplicated source edits occurred.

## Final Outcome

- Fixed the imported-call rewriting regression with a general function-body boundary and explicit handling for globally qualified bare imports.
- Added a focused regression test and passed all 390 source-materialization tests.
- Relaunched the migration profile, decompiled all eligible functions, and compiled all 1,309 selected generated source/header inputs successfully. The three previously failing functions now compile as part of the full target.
- The aggregate executables were generated, but runtime behavior was not tested; the linker reported an existing `/FORCE` warning. No full backend suite or commit was requested or performed.
