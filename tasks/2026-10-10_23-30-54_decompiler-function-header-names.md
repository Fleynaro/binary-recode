# Propagate Function Names into Generated Declarations

## Task Statement

Create a new backend/frontend worktree from the main checkout and continue the decompiler fixes. For this task, ensure known function names are passed through to generated C function declarations. Some generated functions already have the correct name, while others fall back to an address-based `FUN_...` name despite having a project name. Use the attached screenshot as the concrete example, and run only focused tests; do not run the full test suite.

The user attached a screenshot of `FUN_140002AB4.cpp`. Its declaration is `void __cdecl FUN_140002AB4(uint8 param_1, __crt_cached_ptd_host* param_2)`, with an arrow pointing at the generated `FUN_140002AB4` name. The function body contains an `__acrt_errno_from_os_error` call, indicating that a meaningful symbol may be available to use in the declaration.

## Execution Timeline

- 2026-10-10 23:30:54 UTC - Began the task and inspected the main checkout state and required worktree creation script.
- 2026-10-10 23:31 UTC - Created the backend and frontend worktree pair with `scripts/create_agent_worktree.bat decompiler-function-names`; the backend branch is `re/decompiler-function-names`.
- 2026-10-10 23:32 UTC - Compared the generated report for `0x140002AB4` with its canonical report identity and traced source generation through `GeneratedFunctionArtifactBuilder` and `GeneratedSourceTextBuilder`.
- 2026-10-10 23:35 UTC - Implemented canonical-name rendering for declarations with and without a recovered signature, updated generated-source package documentation, and added focused RPC unit regressions.
- 2026-10-10 23:38 UTC - The first focused RPC build and tests completed successfully after compiling the new worktree's dependency graph.
- 2026-10-10 23:41 UTC - Added an integration assertion that calls `function/reports/generate` for `0x140002AB4` and checks the generated C block.
- 2026-10-10 23:42 UTC - Added a fallback-name guard and regression so an address-only snapshot label cannot replace a semantic name already present in native C output.
- 2026-10-10 23:45 UTC - Rebuilt and ran the final unit and report-generation filters; all four exact GoogleTest cases passed.

## Implementation Details

The report identity and signature already use `__acrt_errno_map_os_error_ptd`, while its C declaration retained `FUN_140002AB4`. The root cause was `GeneratedSourceTextBuilder::render_function_declaration`: when the native spelling differed from `FunctionSnapshot::name`, it deliberately kept the native token. The artifact builder also skipped declaration rendering when no project signature was available.

[`runtime/rpc/service/source/text_builder.cppm`](../runtime/rpc/service/source/text_builder.cppm) now uses a semantic project name in the rendered declaration, including the native-text fallback path when a signature or type resolver is absent. If the project snapshot itself only has the generated `FUN_<address>` label, a semantic native spelling is preserved. [`runtime/rpc/service/source/function_artifact_builder.cppm`](../runtime/rpc/service/source/function_artifact_builder.cppm) now invokes the declaration callback even when no signature is recovered, so known names are corrected in both cases. [`runtime/rpc/tests/rpc_tests.cppm`](../runtime/rpc/tests/rpc_tests.cppm) covers the screenshot's named function, the no-signature path, and preservation of a better native name. [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) regenerates the selected `0x140002AB4` report through `function/reports/generate` and asserts the canonical name appears in its C block. [`runtime/rpc/service/source/README.md`](../runtime/rpc/service/source/README.md) documents the behavior.

## Problems and Resolutions

- A search command used PowerShell's unavailable `tail` utility and failed with `tail is not recognized`; replaced it with `Select-Object -Skip/-First` (under one second, estimated).
- The first source patch attempt failed because its context did not match the exact source block; no files were changed by that attempt, and the patch was reapplied against the inspected lines (under one second, estimated).
- Each filtered `build.bat rpc --test` invocation printed CMake module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`. Ninja continued, linked the test binary, and exited successfully; the focused tests passed. This remains a non-blocking build-generator diagnostic in this worktree.
- The direct RPC integration run emitted repeated OpenTelemetry SDK warning counters (up to 86,700) while exercising the sample analysis. The test completed successfully in about 17.4 seconds; no test assertion or build failure accompanied the warning output.

## Validation

- `git diff --check` passed in four runs across implementation and final diff review.
- `.\build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.*` ran twice. The first run started from a clean worktree build and took about 2 minutes 42 seconds; the second incremental build took about 64 seconds. Each wrapper run completed its three CTest entries successfully.
- `.\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.*` ran once before the third regression was added; 2 tests passed in about 0.07 seconds.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationPreservesImportedTailWrapperCalls` ran once. The selected integration test regenerated the `0x140002AB4` Markdown through `function/reports/generate` and passed; its CTest entry reported 18.63 seconds, with the filtered RPC wrapper build taking about one minute overall.
- `.\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe "--gtest_filter=RuntimeRpcGeneratedFunctionArtifact.*:BackendServiceIntegrationTest.FunctionReportGenerationPreservesImportedTailWrapperCalls"` ran once after the final edits. All 4 selected cases passed in 18.53 seconds; the report-generation integration case took 17.41 seconds.
- Full-project tests were not run, as requested. The fresh worktree required building the RPC dependency graph, but test execution remained filtered to the affected unit and report-generation cases.

## Performance and Process Reflection

Elapsed wall time was about 15 minutes 18 seconds at the final review checkpoint. Investigation took roughly 5 minutes, implementation and regression coverage roughly 3 minutes, build/test work roughly 5 minutes 40 seconds, and documentation/review about 1 minute 40 seconds; these are estimates based on timestamp checkpoints and command wait intervals. The cold RPC dependency build took about 2 minutes 42 seconds, the later focused build/test invocation about 1 minute, and the final incremental build about 64 seconds. The exact final filtered executable run took 18.53 seconds. The repeated CMake diagnostics and OpenTelemetry test output added noise but did not require retries. The custom worktree bootstrap took about 4 seconds, vcpkg restored its cached packages in about 3.4 seconds, and no parallel agents, worktree conflicts, or blocked files occurred. A shared build cache for new worktrees would remove most of the cold-build delay; no broader tests were run because the user explicitly limited validation to focused tests.

## Final Outcome

Implemented canonical function-name rendering in generated C declarations, including the no-signature path, while preserving semantic native names when the snapshot has only an address fallback. Added unit and integration coverage, confirmed the target report through `function/reports/generate`, updated package documentation, and completed the focused checks. No full test suite was run. The only remaining limitation is the non-blocking CMake module-location diagnostic observed during filtered builds.
