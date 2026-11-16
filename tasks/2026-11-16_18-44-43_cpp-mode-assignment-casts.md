# Targeted C++ Assignment Casts in Decompiler Output

## Task Statement

Remove the blanket `recode_materialized_assignment_detail::convert` wrapper and its oversized helper. Implement targeted C++-mode pointer conversions inside the decompiler, using native `static_cast` only where the emitted C assignment is invalid C++. Add a boolean C++-features mode that defaults off; enable it only in relevant decompiler tests and for `{root}/runtime`. Add focused decompiler tests that enable the flag and verify necessary casts while preserving ordinary assignments. Then launch `dev:extension:migration`, decompile functions, and verify the generated source and headers are correct.

## Execution Timeline

- 2026-11-16 18:44 UTC: Started tracing C assignment emission, type information, compile-mode configuration, runtime wiring, and existing regression coverage.
- 2026-11-16 19:07 UTC: Confirmed the blanket wrapper was added by a source-text pass that had no type information. Added a request-scoped, default-off decompiler option and a native `PrintC` rule for the C++-invalid `void*` to object-pointer assignment. Enabled that option in the runtime decompiler service and added an opt-in decompiler integration test that checks the inverse (object pointer to `void*`) remains uncast.
- 2026-11-16 19:09 UTC: Removed the source rewriter, generated helper template, and tests that asserted the wrappers. Updated affected source-map and generated-artifact expectations; preparing focused builds and tests.
- 2026-11-16 20:33 UTC: Resolved the focused printer-test failures: a per-function printer reset had cleared the opt-in flag, and an unlocked test global let analysis erase its declared destination type. The mode now survives printer reset, fixed global destinations resolve through the symbol table when needed, and the fixture pins its named global types. The focused C++ mode test passes.
- 2026-11-16 20:33 UTC: Ran the full decompiler and source-materialization suites. Updated two stale decompiler service-provider fixtures to use a real one-byte function body rather than relying on provider checks from the intentional bodyless-function fallback. The full decompiler suite now passes.
- 2026-11-16 20:33 UTC: Built and ran the full RPC/backend test set. The unsharded RPC executable and two of three shards passed; one shard failed in `SourceBreakpointMappingSeparatesConditionAndBodyCommands`. Re-ran that test with C++ mode on and off; the same source-map assertions fail in both modes, so the failure is not caused by this printer change. Migration-profile validation remains pending.

## Implementation Details

The mode is represented by `AnalysisOptions::cpp_features_enabled`, whose default is `false`. The native C printer emits `static_cast<T>(value)` only when the destination pointer targets an object type and the source pointer targets `void`; reverse conversion is already legal in C++ and remains a plain assignment. It handles both COPY expressions and STORE statements. For a fixed global STORE whose address Varnode has lost its symbol link, the printer resolves the one destination address through the native global symbol index to recover the declared type. Runtime decompilation opts into the mode in `services/decompiler/decompiler_service.cppm`. The flag is initialized off and is not reset during each function's printer setup. The text-based all-assignment rewriter and its generated `recode_materialized_assignment_detail` namespace were removed.

## Problems and Resolutions

- The first opt-in test printed no cast because `PrintC::resetDefaultsPrintC` reset the mode after `apply_provider_analysis_options` set it. Moved the default-off initialization to the member initializer and kept the selected value across per-function resets.
- A global destination in the first fixture was not type-locked, so native type recovery changed it to `void*`; then the generated assignment was legal and correctly needed no cast. Updated the fixture to model a stable typed global identity. Added fixed-address symbol lookup so STORE printing can recover a named global's declared type even when its address Varnode has no symbol entry.
- The initial full decompiler suite exposed two stale provider tests: both used an empty function body even though one asserted project-query setup and the other asserted that a memory provider was required. Bodyless functions intentionally take the compile-only path before either provider check. Changed the query-pinning test to use a one-byte RET and the memory-provider test to declare a one-byte body; both focused regressions then passed.
- The RPC suite's `SourceBreakpointMappingSeparatesConditionAndBodyCommands` failed its condition/body address-to-line assertions in shard 1. The same focused test failed with `cpp_features_enabled` temporarily set to `false`, so the failure is independent of the new mode. It remains an unrelated validation limitation pending migration-profile results; no source-map behavior was changed in this task.
- An initial test build failed because the existing CMake cache had testing disabled and the bare CMake build lacked the MSVC developer environment. Reconfigured with `BUILD_TESTING=ON` and used `build.bat`, which initializes the supported MSVC environment.

## Validation

- `git diff --check`: passed before the final documentation/test edits; LF/CRLF normalization for one edited test file remains to be checked.
- `build.bat decompiler --test --gtest_filter=DecompilerLowPcode.EmitsStaticCastOnlyForRequiredVoidPointerAssignmentInCppMode`: passed after the mode-reset and symbol-type fixes. This build compiled 73 decompiler-related targets; six CTest executables passed.
- `build.bat decompiler --test`: passed after refreshing the stale provider fixtures. All 7 CTest targets passed, including 343 tests in `decompiler_tests` (30.75 seconds for that executable).
- `build.bat source_materialization --test`: passed; the single registered target completed successfully.
- `build.bat rpc --test`: the main `recode_runtime_rpc_tests` target passed (166.87 seconds), shard 2 passed (254.98 seconds), shard 3 passed (195.20 seconds), and both patch SDK targets passed. Shard 1 failed one source-map integration test (216.42 seconds).
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SourceBreakpointMappingSeparatesConditionAndBodyCommands`: failed the same source-map assertions (11.72 seconds in the test); three shard targets and patch targets passed. Repeated with runtime mode temporarily off; the identical source-map test still failed (9.38 seconds in the test), confirming it is not caused by C++ mode. The runtime flag was restored to `true` afterward.
- Exact build/test output is retained in task-generated logs under `build/cpp-mode-*.log`; these are build-tree outputs, not deliverables.
- Launching `pnpm run dev:extension:migration`, decompiling the project functions, compiling all `.h`/`.cpp` materialized artifacts into an executable, and final full-worktree whitespace/status checks are pending.

## Performance and Process Reflection

The focused decompiler regression initially required repeated native module rebuilds because changes to the exported options type or central C printer invalidate many C++ modules; the final mode/print changes were built together, then the focused test-only rerun was incremental. The full decompiler suite took 20.8 seconds at the command level after the focused rebuild and reported 30.75 seconds for the main test executable; source-materialization took about 40.4 seconds including its rebuild. The RPC build and suite were the expensive validation step: it rebuilt roughly 600 module units and ran one full target plus three shards, with CTest ending after approximately 255 seconds. These broad checks were run once at the milestone rather than after every edit. One short focused RPC retry exposed an existing source-map failure, and a second temporary off-mode run established that it is not caused by this change. Parallel agents and worktree conflicts were not used. Migration-profile work and the all-artifact compile have not yet run, so task duration and process reflection are incomplete.

## Final Outcome

Pending. The oversized assignment wrapper has been removed; the default-off C++ feature mode emits native targeted casts and the focused pointer regression passes. The fresh migration-profile run is active and reports 355/355 body-backed functions completed with no function failures, but the complete `.h`/`.cpp` compile has not yet been repeated against the latest changes or produced an executable. The unrelated source-map RPC failure remains reproducible with the feature mode on and off.
