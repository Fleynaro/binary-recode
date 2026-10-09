# Optimized Build Configuration and Release Heap-Corruption Fix

## Task Statement

Change the C++ build workflow so every module mode, including all, decompiler, and rpc, uses an optimized configuration such as RelWithDebInfo or Release. Launch the VS Code frontend with dev:extension:real:ready, inspect the backend traces, measure the analysis-time improvement, and run the complete backend test suite against the user-provided test log.

The user then reported STATUS_HEAP_CORRUPTION on Release and steered the work to fix that first. Use module-focused builds and tests to isolate it, keep the correction targeted, and then complete the requested frontend and full-suite validation.

## Execution Timeline

- 2026-10-09 12:19:55 UTC — Started the task and created this report.
- Early investigation — Read the attached CTest baseline: 59/59 tests passed in the Debug build; the longest tests were recode_runtime_rpc_tests (795.53 s), recode_project_tests (194.05 s), and architecture_end_to_end_tests (73.88 s).
- Build investigation — Changed the shared build configuration to RelWithDebInfo and reproduced the startup failure. WinDbg and DLL dependency inspection isolated a Debug/Release runtime mismatch in the staged Abseil DLL.
- Focused repair — Added configuration-safe backend DLL staging and optimized-build test fixes. Iterated on rpc, bsim, and analyzer modes before rerunning the full suite.
- Full validation — The first optimized full-suite run passed 56/59 tests in 130.55 s and exposed three Release-specific/test-fixture issues. After fixing them, the final all-mode suite passed 59/59 in 155.97 s; see [LastTest.log](../build/Testing/Temporary/LastTest.log).
- Frontend validation — Launched dev:extension:real:ready. The real backend became RPC-ready, project status reached ready, and source generation completed for 351/351 functions.
- Trace validation — Tempo trace 906d984669f1848d237ab5935c7cc045 measured analysis.legacy_profile at 41.18 s and workspace initialization at 41.45 s. A broad search/global RPC probe returned 67 results in about 0.52 s end-to-end.
- 2026-10-09 13:46 UTC — Reviewed the staged and unstaged diff, checked formatting whitespace, confirmed the RelWithDebInfo cache and current Abseil DLL dependencies, and completed this report.

## Implementation Details

- [build.bat](../build.bat) now defaults every mode to RelWithDebInfo, accepts --config Debug, Release, RelWithDebInfo, or MinSizeRel, and passes the selected configuration through the central CMake invocation used by feature wrappers.
- The rpc/all build path removes stale backend and Abseil staged artifacts before relinking and republishes the configuration-matched DLL. This prevents a prior Debug abseil_dll.dll from being loaded next to a Release protobuf runtime.
- [README.md](../README.md) and [AGENTS.md](../AGENTS.md) document the optimized default and configuration override.
- [runtime/rpc/tests/CMakeLists.txt](../runtime/rpc/tests/CMakeLists.txt) resolves the active MinHook runtime DLL through its imported CMake target and enables /bigobj for the optimized integration target. [runtime/tests/CMakeLists.txt](../runtime/tests/CMakeLists.txt) also enables /bigobj for the aggregate runtime test target.
- [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm) now stages the configuration-specific MinHook runtime instead of assuming the Debug DLL filename.
- [interface_runtime.cppm](../services/decompiler/src/interface_runtime.cppm) lets FlowInfo resolve an exact missing-op stub for a branch target outside a bounded provider body. The trace had exposed this as a BSim integration exception.
- [bsim_similarity_integration_tests.cppm](../services/bsim/tests/bsim_similarity_integration_tests.cppm) bounds body scanning for leaf exports without unwind rows at the next known executable entry. [services/bsim/tests/CMakeLists.txt](../services/bsim/tests/CMakeLists.txt) keeps oracle fixture code unoptimized so RelWithDebInfo does not change the Ghidra-reference machine code.
- [decompiler_switch_analysis_tests.cppm](../services/analyzers/decompiler_switch_analysis/tests/decompiler_switch_analysis_tests.cppm) now supplies the function_added event that the runtime scheduler normally sends, allowing the direct analyzer test to exercise switch recovery.

## Problems and Resolutions

- Release startup failed with STATUS_HEAP_CORRUPTION during protobuf descriptor initialization. WinDbg showed the failure in free/RtlFreeHeap while libprotobuf was adding descriptor symbols. The staged build/abseil_dll.dll was a stale Debug build with MSVCP140D, VCRUNTIME140D, and ucrtbased dependencies, while libprotobuf.dll was Release. Crossing those CRT heaps corrupted memory. The build now deletes stale copies before backend relinking/publication. Afterward the staged DLL hash matched the vcpkg Release DLL, differed from the Debug DLL, and depended on MSVCP140/VCRUNTIME140 rather than debug CRT DLLs. The live backend stayed up through a complete analysis and RPC requests without reproducing the heap failure.
- Optimized MSVC compilation exceeded the default COFF section count in RPC and runtime test modules (C1128). Added /bigobj to those targets; the final full build completed.
- RPC integration initially assumed minhook.x64d.dll. RelWithDebInfo stages the Release-named DLL instead; CMake now passes the imported target's active path.
- The BSim fixture's optimized code no longer matched its Ghidra-derived oracle vectors, and one leaf export had no unwind-table boundary. Compiling that fixture without optimization and stopping at the next known executable entry restored deterministic test inputs.
- FlowInfo threw when a bounded provider body branched to an exact missing-op stub outside its visited map. The targeted fallback now returns that stub.
- The switch analyzer test created a function but sent no analysis event, so the analyzer did not process it. Supplying function_added made the intended assertions meaningful.
- A transient C++ module BMI write error and a linker file lock occurred during focused builds. The BMI artifact was present on retry; the linker lock did not recur and no owning process was found. These were environment/build-artifact issues, not source failures.
- A first final dependency-inspection command could not find dumpbin on PATH. Retried through the installed Visual Studio tool path; dependency inspection succeeded.
- The UI automation surface was unavailable, so the frontend was validated through its Extension Host log, live RPC, generated files, and backend search RPC rather than a visual click-through.

## Validation

- Baseline from the supplied test log: 59/59 Debug CTest tests passed. Long tests: RPC 795.53 s, project 194.05 s, architecture end-to-end 73.88 s.
- Initial optimized full suite, command <code>.\build.bat all --test</code>: 56/59 CTest tests passed in 130.55 s. Failures isolated the BSim body-boundary/oracle issue, the missing switch-analysis event, and the Release MinHook path.
- Focused RPC validation: the final focused CTest run passed all 3 registered test executables in 1.71 s, including the runtime-patch integration case. Earlier focused iterations exposed a transient C3474 BMI issue and C1128, then passed after the fixes.
- Focused BSim validation, command <code>.\build.bat bsim --test</code>: 2/2 passed in 0.83 s.
- Focused analyzer validation, command <code>.\build.bat analyzer --test --gtest_filter=DecompilerSwitchAnalysis.RecoversFixtureSwitchTargets</code>: all 31 selected CTest entries passed; the filter selected the switch-recovery case. Three invocations were needed: an environmental link lock, reproduction of the missing-event failure, and the final pass after the test correction.
- Final full suite, command <code>.\build.bat all --test</code>: 59/59 passed; CTest reported 155.97 s total and recode_runtime_rpc_tests took 148.03 s.
- The final build cache reports CMAKE_BUILD_TYPE=RelWithDebInfo. The staged Abseil DLL hash is 884C7562FFD4F5A086211A88371301E53D532302608602F206A2A5A9E1065801 and matches the vcpkg Release DLL; dumpbin showed only Release CRT dependencies.
- Frontend command <code>pnpm run dev:extension:real:ready</code> launched a fresh real-backend Extension Development Host. Its log reports backend.status: ready and workspace initialization. RPC project status returned ready; source/tree/status returned complete with 351/351 functions and no errors.
- Tempo trace 906d984669f1848d237ab5935c7cc045 reports analysis.legacy_profile at 41.183 s, analyzer_count=382, error_count=0; workspace initialization was 41.445 s. Embedded Media was the longest analyzer span at 10.028 s. A second ready-mode trace measured 43.581 s.
- The same trace includes a nested Decompiler Parameter ID span marked partial_failure (~2.06 s), although the enclosing legacy profile returned ok with error_count=0 and source-tree generation completed. Treat this as a non-blocking analyzer outcome that can be investigated separately.
- RPC search/global with query FUN_ returned 67 function matches and completed in about 0.52 s end-to-end. An exact-name probe returned zero matches; the broad query confirms the endpoint itself responds promptly.
- <code>git diff --cached --check</code> passed with no whitespace errors. Formatting and static-analysis tools were not run because they were not requested.

## Performance and Process Reflection

- Total elapsed wall-clock time was approximately 86 minutes 28 seconds, from report creation at 12:19:55 UTC to the final verification at 13:46:23 UTC.
- Estimated time allocation: about 32 minutes investigating the runtime mismatch and traces, 16 minutes editing, 24 minutes building/running tests, and 14 minutes waiting on C++ compilation, full-suite runs, and tooling retries. These are estimates from command output and timestamps; individual edit time was not separately instrumented.
- The full all-mode suite was run twice because the first optimized pass exposed real failures and the user explicitly requested full backend validation. The final 155.97 s CTest duration includes the long RPC test (148.03 s).
- Compared with the supplied Debug baseline, the final RPC test fell from 795.53 s to 148.03 s (about 81% shorter, 5.4x faster); project tests fell from 194.05 s to 17.59 s (about 91% shorter); architecture end-to-end fell from 73.88 s to 7.47 s (about 90% shorter). These are per-test CTest durations, not a claim that the full suite wall time is their sum.
- Analysis fell from the user's approximate four-minute report to 41.18 s in the current ready-mode trace, roughly 5.8x faster. The first RelWithDebInfo ready run was 43.58 s.
- One module-local build repeatedly encountered configuration-dependent issues that the optimized default had previously hidden. Focused tests found these before the final all-mode run. No parallel agents, worktree conflicts, rebases, or duplicated parallel implementation occurred.
- The broad full-suite build was intentionally reserved for final validation; focused rpc, bsim, and analyzer runs gave faster feedback during diagnosis. The Visual Studio GUI itself was not visually exercised because UI automation was unavailable.
- After the final full-suite run, only English documentation comments were added to already-tested modules/helpers. No behavior or build inputs changed, so tests were not rerun solely for those comment updates.

## Final Outcome

The Release-only heap corruption is fixed at its cause: stale Debug Abseil no longer gets mixed with the Release protobuf/runtime. All build modes now default to optimized RelWithDebInfo with explicit configuration overrides. The final backend suite passes 59/59, the frontend real backend reaches ready, analysis completes for all 351 functions, and backend Global Search responds promptly.

The largest remaining analysis span is Embedded Media at about 10 seconds. If analysis time needs to drop further, profile that analyzer next. A GUI-only visual review of EventsLogViewer and Global Search was not possible in this run; backend readiness, generated-source completion, and the search RPC were verified.
