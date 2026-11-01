# Execution Report: Restore Readable Generated Symbol Names

## Task Statement

Remove technical prefixes, hashes, and encoded IDs from generated C++ global-variable and type names when the imported name is already a valid identifier. A variable named `internal_state` should appear as `internal_state`, and a named type should keep its source spelling. Preserve stable symbol identity and editor navigation, keep migration and normal analysis behavior based on the same canonical data, and retain generated-source refresh so existing presentations adopt the new spelling.

The user attached a screenshot of Global Search for globals including `internal_state` at `0x140018588`, a Listing row for `internal_state`, and `recode/globals/default.h` declarations containing names such as `recode_global_internal_state_recode_encoded_<id>` and `_Mstatet_recode_type_<hash>`. The request is to remove that generated-name noise for variables and types. The user had previously asked not to use computer-use automation; no UI automation was used.

## Execution Timeline

- **2026-11-01 18:06:44 UTC** — Started the task and created this report before investigation or edits.
- Inspected generated-name rendering, generated-header publication, source maps, metadata reuse, and related tests. Confirmed type/global names are rendered centrally and stable IDs are already carried independently in markers and mappings.
- Applied natural source spellings for named types, globals, and imported namespaces; kept reversible encoding for invalid/keyword names and ID-derived aliases for anonymous GZF function descriptors.
- Bumped generated function-presentation and global-header manifest schemas so stale generated text is rebuilt from canonical records.
- A direct CMake build failed because the shell lacked the Visual Studio include/library environment. Switched to the repository `build.bat` entry point, which initializes the compiler environment.
- The first focused test run exposed an incorrect expected value for the C++ keyword `module`; corrected the expectation to its reversible encoded spelling.
- The focused unit suite then passed. The global-rename integration case also passed.
- Added a check that a named GZF function type keeps its imported namespace. The first rebuild caught a designated-initializer ordering error in the new test; corrected the field order and reran the build successfully.
- **2026-11-01 18:25:55 UTC** — Final checks completed; report updated with results and limitations.

## Implementation Details

- [`runtime/rpc/service/source/type_rendering.cppm`](../runtime/rpc/service/source/type_rendering.cppm) now keeps valid imported type and global names instead of appending `recode_type_<hash>` or `recode_global_<name>_recode_encoded_<id>`. Imported namespace components are rendered directly after sanitization. Meaningful GZF function-type names retain their namespace; only generic or absent function-type names retain an identity-derived alias.
- [`runtime/rpc/service/source/text_builder.cppm`](../runtime/rpc/service/source/text_builder.cppm) applies the identity-derived global-scope rule only to anonymous GZF function aliases.
- [`runtime/rpc/service/generated_function_artifact.cppm`](../runtime/rpc/service/generated_function_artifact.cppm) increments the presentation schema to 5, and [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm) increments the global-header manifest schema to 3. Existing generated `.cpp`, `.h`, and `default.h` output is therefore regenerated from unchanged canonical IDs and types.
- Updated source-rendering documentation and unit/integration expectations in [`runtime/rpc/service/source/README.md`](../runtime/rpc/service/source/README.md), [`runtime/rpc/tests/unit/type_rendering_tests.cppm`](../runtime/rpc/tests/unit/type_rendering_tests.cppm), [`runtime/rpc/tests/unit/generated_function_artifact_tests.cppm`](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm), [`runtime/rpc/tests/integration/backend_service_report_tests.cppm`](../runtime/rpc/tests/integration/backend_service_report_tests.cppm), and [`runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm`](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm).
- No new cache, index, RPC query, or retained data structure was introduced. Stable IDs remain in generated markers and source-map records, so navigation identity does not depend on the emitted C++ spelling.

## Problems and Resolutions

- **Direct CMake invocation lacked the MSVC developer environment.** The command failed while standard headers such as `cstdint` and `stddef.h` could not be found. Running through `build.bat` initialized Visual Studio and completed the build.
- **Initial keyword test expectation was wrong.** `module` is a C++ keyword and must be encoded; corrected the test to expect `recode_encoded_6d6f64756c65`.
- **New test initially violated aggregate member order.** MSVC reported C7560 for `DataTypeDescriptor`; reordered the designated initializer and the next build succeeded.
- **CMake printed non-fatal module IFC location disagreement messages** for two analyzer modules during test dependency scanning. Ninja continued, linked the test executable, and CTest passed.
- **Collision limitation:** the former type suffix intentionally distinguished same-named types from independent archives without building a project-wide collision index. This change removes that suffix for all valid named types; it does not yet introduce a collision-only fallback for duplicate types or globals in the same C++ namespace. The reported `internal_state` case and rename integration path are validated, but a project containing true same-scope duplicate declarations may need a later bounded collision policy to keep generated source compilable.

## Validation

- `cmake --build build/backend-tests --target recode_runtime_rpc_tests --parallel 8` — **failed in about 7.7 s** because the shell lacked the MSVC developer environment; this was an environment failure, not a source error.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='8'; & .\build.bat rpc --test --gtest_filter=RuntimeRpcTypeRendering.*` — the first build/test attempt took about 150 s across command waits and failed one test assertion about `module`; after correction the focused suite passed (19 tests at that point) and the patch SDK suites passed.
- `ctest --test-dir build --output-on-failure -R "^recode_runtime_rpc_tests$"` — inadvertently started the unfiltered RPC suite because `GTEST_FILTER` had not been set; interrupted after **30.2 s** before completion. This provided no test result and was not counted as validation.
- `$env:GTEST_FILTER='BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions'; ctest --test-dir build --output-on-failure -R '^recode_runtime_rpc_tests$'` — passed in **6.16 s** before the final GZF namespace edge-case test was added.
- The next focused build caught the new test's initializer-order error and failed in about **50.3 s**; after correction, `$env:CMAKE_BUILD_PARALLEL_LEVEL='8'; & .\build.bat rpc --test --gtest_filter=RuntimeRpcTypeRendering.*` completed successfully in about **52.7 s**. The 20 matching type-rendering tests passed, along with both patch SDK test suites (3/3 CTest entries passed).
- Reran the global rename integration case after the final build: **passed in 7.61 s**.
- `git diff --check` — passed; Git printed only line-ending conversion notices for touched files.
- No generated-source compilation against the full migrated binary was run. The repository integration test verifies global rename propagation and source mapping, but does not compile every generated header for a project with potentially colliding imported names.

## Performance and Process Reflection

- Total elapsed wall time from task start through final checks was about **19 minutes 11 seconds** (18:06:44–18:25:55 UTC). This included approximately **5 minutes 24 seconds** spent waiting on build/test commands; the remaining roughly **13 minutes 47 seconds** was investigation, edits, and review (estimate by subtracting recorded command durations from wall time).
- Validation command counts: direct CMake build **1** (failed for environment setup); focused `build.bat` **4** (one initial assertion failure, one 19-test pass, one initializer compile failure, one successful 20-test final run); targeted global-rename integration CTest **2** (both passed); unfiltered CTest **1** (interrupted after 30.2 s); `git diff --check` **1** (passed).
- The first `build.bat` invocation rebuilt many backend RPC modules after refreshing the local build graph, so it took about 150 seconds. Reusing the repository build script was necessary because direct CMake bypassed MSVC environment setup. The focused CTest filter kept test execution narrow, though compilation still rebuilt dependent module interfaces after signature/rendering changes.
- No parallel agents or worktrees were used; no conflicts or duplicated edits occurred. The accidental unfiltered CTest was the main avoidable delay. Setting `GTEST_FILTER` before invoking CTest avoided repeating the full suite.
- Naming changes add no persistent or retained memory cost. Existing presentation schemas cause one-time regeneration work for generated source files; canonical binary/project data is not re-imported or reanalyzed by this change.

## Final Outcome

Valid imported type, namespace, and global-variable names now remain readable in generated source. Stable IDs and editor mappings stay unchanged, and schema bumps refresh prior presentations. Focused rendering tests and the global-rename integration test pass.

Remaining risk: this implementation does not yet disambiguate true same-scope duplicate imported type/global names. Invalid identifiers and C++ keywords continue to use reversible encoded names; anonymous GZF function-type aliases keep identity-derived names. Full generated-project compilation for the migrated binary remains unverified.
