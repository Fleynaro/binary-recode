# Compile Materialized Source Headers

## Task Statement

Compile every generated materialized header selected by [`sdk/patch/materialized_sources.json.in`](../sdk/patch/materialized_sources.json.in) as a C++ syntax and dependency check. Fix generator defects found by the compiler and repeat the complete header compilation. The user said the `dev:extension:migration` profile was already running; leave it running and do not disrupt its backend.

## Execution Timeline

- 2026-11-16 13:39:54 UTC — Started the goal and created this report before implementation.
- Confirmed the template uses `mode: selected`, `includeAllHeaders: true`, and six fixture-specific function paths. The current migration output's copied `build/materialized_sources.json` matched the template byte-for-byte.
- Configured the SDK's read-only source build against the migration output. CMake selected 641 headers: 636 type headers, 4 function headers, and 1 global header. No fixture implementation path matched the current migration output.
- The first compilation exposed relative namespace lookup failures in `PE/IMAGE/RESOURCE/RESOURCE.h`. Rooted the emitted C++ type paths in the source renderer and added a regression.
- Further full and incremental builds exposed the same capture issue in repeated module typedefs (`TP::CALLBACK`, `LARGE`, `EXCEPTION`) and four global policy enums whose names also occur as namespace components. Extended the renderer to root named global types while preserving C++ keywords and the established primitive aliases.
- Updated renderer expectations, ran the focused renderer suite successfully, then completed a final `ReCodeMaterializedHeaders` build for all 641 selected headers with exit code 0.
- Confirmed the migration backend process was still running. The automatic command review rejected the recursive cleanup of the task-created scratch copies, so those temporary validation outputs remain outside the worktree.

## Implementation Details

- [`type_rendering.cppm`](../services/source_materialization/src/type_rendering.cppm): `TypeRendering::qualified_name` now emits a global `::` before namespaced types, preventing relative lookup from capturing a nested namespace with the same prefix. It also roots non-builtin named types in the global namespace, which fixes global enums such as `begin_thread_init_policy` when referenced inside a namespace of the same name. Fundamental C++ keywords and ReCode's established primitive aliases keep their short spellings.
- [`type_rendering_tests.cppm`](../services/source_materialization/tests/type_rendering_tests.cppm): added regressions for a global namespace-prefix collision and a global type collision, and updated expected output for rooted namespace paths.
- The active migration output was left untouched. To verify the new renderer behavior without modifying that running project, the generated tree was copied to an isolated temporary directory and its affected type spellings were rooted there to represent the corrected renderer output. The CMake manifest and compiler configuration were the same as the template-driven project.

## Problems and Resolutions

- **Nested namespace capture:** Relative `IMAGE::RESOURCE::T` inside `PE::IMAGE::RESOURCE` resolved through the enclosing `PE::IMAGE` scope. The compiler reported `DIRECTORY_ENTRY_DirectoryUnion` missing from the wrong namespace. Root qualification fixes this generally rather than special-casing `PE` or `IMAGE`.
- **Module typedef capture:** References such as `TP::CALLBACK::ENVIRON_V3_2` and `LARGE::INTEGER_2` were captured by the current module's nested namespace. The same rooted-name rule resolves them from global scope.
- **Global type capture:** Global enum names `begin_thread_init_policy`, `developer_information_policy`, `process_end_policy`, and `windowing_model_policy` collided with namespace components in generated function-type aliases. Rooting user-defined global type references fixes all four; built-in spellings remain unchanged.
- **Regression fixture compile error:** The first new test used a nonexistent `DataTypeKind::union_type`; this project represents imported unions as `structure`. Corrected the fixture to use the supported kind.
- **Expected-output changes:** The first renderer run after rooting global types failed 20 old string assertions; after preserving primitive aliases, four assertions remained for custom global types. Updated those expectations. The final focused suite passed all 61 cases.
- **Validation-script hiccups:** One initial copy-rewrite script split the file using a literal delimiter and made no changes; the corrected line-based script reported its edits. A diagnostic command also tried Unix `head` in PowerShell and failed before inspection; it was rerun using PowerShell tools. Neither affected source or project data.

## Validation

- `cmake -S <migration-project>/build -B <initial-validation-build> -G "Visual Studio 18 2026" -A x64 -DRECODE_BUILD_READONLY_SOURCES_ONLY=ON` — configured the template selection; CMake reported 641 selected files.
- Initial `cmake --build <initial-validation-build> --config Release --target ReCodeMaterializedHeaders --parallel 4 -- /verbosity:quiet` — failed in the PE resource header on a relative namespace lookup. This was the defect that triggered the renderer change.
- After successive renderer fixes, focused command `.\build.bat source_materialization --test --gtest_filter=SourceMaterializationTypeRendering.*` — passed; 61 renderer tests ran, 1 CTest target passed. Earlier iterations surfaced expected-string changes and were recorded above.
- Final isolated full-header command `cmake --build <isolated-validation-build> --config Release --target ReCodeMaterializedHeaders --parallel 4 -- /verbosity:quiet` — passed with exit code 0. The generated target contained 641 standalone header translation units: 636 types, 4 function headers, and 1 global header. The template/config SHA-256 values matched. MSVC emitted non-fatal C4359 alignment warnings for several recovered packed structures; there were no compiler errors.
- `git diff --check` — passed.
- Confirmed the active migration backend process remained alive after validation. No profile restart or full backend test suite was requested or run.

## Performance and Process Reflection

- Total wall-clock duration was approximately 37 minutes, from 13:39:54 UTC to about 14:17 UTC.
- The materialized-header target was invoked 7 times: 6 failed iterations took about 12, 25, 10, 2, 32, and 2 seconds; the final 641-header pass took about 68 seconds. Two CMake configurations took about 4 seconds each. Most time went to investigating compiler diagnostics and waiting for the broad final rebuild.
- `.\build.bat source_materialization --test --gtest_filter=SourceMaterializationTypeRendering.*` was invoked 6 times: one test-fixture compile failure, one 60-case run with 2 stale expectations, one 60-case pass, two 61-case runs with 20 then 4 stale expectations, and one final 61-case pass (about 18 seconds). The executable was also run directly twice to capture concise diagnostics (about 0.4 seconds each). This was focused validation; full backend tests were intentionally not run because the user requested header compilation, not the backend suite.
- Repeated header builds were necessary because MSVC reported one first-failing header per attempt while the broad target compiled its independent translation units. A future compiler-log capture could expose all independent failures at once and reduce rebuild cycles.
- No subagents, worktree conflicts, rebase work, or duplicate source edits occurred. The active migration process was preserved. Temporary validation data stayed isolated; cleanup was attempted twice with exact literal paths but the automatic review rejected both commands with the message `blocked by policy`. No files were removed by those attempts, and the scratch outputs remain outside the worktree.

## Final Outcome

The renderer now emits unambiguous rooted names for namespaced and custom global types. The template-selected 641 materialized headers compiled successfully in the isolated validation copy, and all 61 focused type-rendering tests passed. The running migration profile and its files were left untouched. Remaining compiler output consists only of non-fatal alignment warnings for recovered layouts. The automatic command review blocked cleanup of the task-created temporary validation copies; those outputs remain outside the worktree.
