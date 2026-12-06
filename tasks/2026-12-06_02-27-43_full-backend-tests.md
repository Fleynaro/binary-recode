# Full Backend Test Suite

## Task Statement

Start this work in a separate worktree. Run the complete backend test suite, fix the failing tests, and finish with every backend test passing. The user also clarified that compilation must succeed cleanly without build errors. Preserve the main checkout and its existing changes.

## Execution Timeline

- 2026-12-06 02:27:43 UTC: Began the task; checked repository instructions, Git state, build entry points, and available disk space.
- 02:28 UTC: Created worktree `C:\RE\wt\backend-full-tests-20261206\re` on branch `re/backend-full-tests-20261206`, based on `f2ebbcb579b4950eab3a17b45ae60ac80a117a40`. The main checkout's staged changes were left untouched.
- 02:29 UTC: Copied the ignored `.env` using the repository worktree convention without displaying its contents; 49.9 GiB was free.
- 02:30-02:56 UTC: The first clean compile exposed a missing PE-loader BMI dependency in `runtime/rpc/service/analysis.cppm`. A trial direct PeLoader link compiled but introduced module-location disagreement diagnostics. The final fix adds an explicit `import pe_loader;` and keeps the direct Analyzer dependency without duplicating PeLoader.
- 03:00-05:55 UTC (approx.): Fixed failures found in analyzer expectations, partial event history, project ownership lookup, RPC task readiness and publication locking, generated-source dependencies, endpoint metadata, and native-report snapshots. Ran focused regressions as each issue was isolated.
- 05:55-06:00 UTC: Added the missing generated MASM reverse dependency for untyped globals without a known size. Focused global-rename and GZF-migration tests passed.
- 06:02-07:03 UTC: A clean `build.bat all --clean --test` completed 2,563 compile/link steps. CTest passed 74/75 entries; the remaining failure was shared project state leaking into `GenericSourceFileSharesTypeFunctionAndGlobalMembers`.
- 07:04 UTC: Isolated that test in a fresh project root; its focused RPC test passed.
- 07:05-07:12 UTC: A direct CTest retry lacked the Visual Studio developer include environment and failed compiling the generated ABI fixture (`<cstddef>` not found). The same fixture passed through `build.bat`, which initializes `VsDevCmd`.
- 07:13-07:15 UTC: The next full sequential suite passed 73/75 entries. The remaining failures were an RPC listing/model revision race and scheduler-dependent Fls report snapshots; one report page also took 3.454 seconds.
- 07:16-07:18 UTC: Updated the cached-ready RPC test helper to drain queued decompilation commits, expanded the Fls pointer/integer report normalizers, and preserved the distinct `FlsGetValue` return local. Focused normalizer tests and the RPC native-facts test passed.
- 07:19-08:19 UTC: The full native report test passed at the established 16-function page size: function pages averaged 710 ms/max 2,846 ms; type pages averaged 262 ms/max 590 ms.
- 08:20-08:24 UTC: Experimented with an 8-function report page. Latency improved, but changed scheduler order caused many unrelated golden-report differences, so the experiment was reverted.
- 08:26-09:16 UTC: Ran the final `build.bat all --test` sequentially. All 75 CTest entries passed in 2,942.23 seconds. Function report pages averaged 554 ms/max 1,099 ms; type pages averaged 288 ms/max 736 ms.

## Implementation Details

- Added the explicit PE-loader module import and corrected RPC CMake dependencies. See [runtime/rpc/service/analysis.cppm](../runtime/rpc/service/analysis.cppm), [runtime/rpc/CMakeLists.txt](../runtime/rpc/CMakeLists.txt), [CMakeLists.txt](../CMakeLists.txt), and [runtime/rpc/README.md](../runtime/rpc/README.md).
- Fixed the test fixture's cached-ready path so queued background publications drain before comparing project and SQLite listing revisions in [runtime/rpc/tests/integration/backend_service_integration_tests.cppm](../runtime/rpc/tests/integration/backend_service_integration_tests.cppm).
- Reused report artifact handles and fixed task/artifact retry, generated-source publication locking, and MASM section dependencies in [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm), [runtime/rpc/service/functions.cppm](../runtime/rpc/service/functions.cppm), [runtime/rpc/backend_source_rpc_publication.cppm](../runtime/rpc/backend_source_rpc_publication.cppm), and [runtime/rpc/backend_source_rpc_masm_data_sections.cppm](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm).
- Batched generated-source owner lookup for large GZF imports in [runtime/project/project_session.cppm](../runtime/project/project_session.cppm).
- Updated stale analyzer, storage, metadata, and isolation expectations in the related RPC, project, and analyzer tests.
- Stabilized only scheduler-equivalent report formatting while preserving separate FlsGetValue locals, and added per-page workload context for latency failures in [tests/integration/end_to_end_tests.cppm](../tests/integration/end_to_end_tests.cppm).
- Worktree: `C:\RE\wt\backend-full-tests-20261206\re`; branch: `re/backend-full-tests-20261206`.

## Problems and Resolutions

- The initial clean compile failed with MSVC C2230 because Ninja did not see the PE-loader BMI dependency. An explicit source import fixed the dependency graph. A trial direct PeLoader link was rejected after it produced duplicate module-location diagnostics.
- Full-suite runs found changed analyzer catalog/history expectations, inefficient repeated GZF source-owner lookups, a publication lock-order deadlock, missing generated-MASM reverse dependencies, repeated durable-artifact reads, stale endpoint metadata, and shared project state across tests. These were fixed in code or test setup and exercised with focused regressions.
- Cached analysis readiness did not guarantee that the last SQLite listing publication had drained. The RPC test helper now waits for background decompilation before reusing the cached state.
- Fls report snapshots varied between pointer and integer result spellings. The normalizer now handles both, while keeping the separate API return variable. The 8-function page experiment reduced latency but caused unrelated snapshot drift; it was reverted. The final 16-function run passed the strict 3-second limit with a 1.099-second maximum.
- Direct CTest outside `build.bat` failed because Visual Studio's developer environment was not initialized. Subsequent checks used `build.bat`.

## Validation

- `build.bat all --clean --test` initially failed during compilation after approximately 455 seconds; CTest did not run.
- Intermediate `build.bat rpc_compile` passed in 175.7 seconds but reported module-location disagreement after a temporary duplicate link. The final focused `rpc_compile` passed in 97.7 seconds without compiler or module-location errors.
- Final clean `build.bat all --clean --test` completed all 2,563 compile/link steps without compiler errors or module-location disagreement. Its sequential CTest run took 2,885.03 seconds and passed 74/75 entries. Log: [backend-full-tests-final-clean.log](backend-full-tests-final-clean.log).
- Direct `ctest --test-dir build -R '^recode_runtime_rpc_tests_shard_2$' --output-on-failure` failed after 379.5 seconds because `<cstddef>` was not on the direct process's include path. The generated-layout compiler test passed via `build.bat`.
- The post-isolation full run took 2,829.71 seconds and passed 73/75 entries. Log: [backend-full-backend-tests-after-isolation.log](backend-full-backend-tests-after-isolation.log).
- Focused Fls canonicalizer tests passed (20.2-second wrapper, then 16.4 seconds for the expanded FlsGetValue test). `BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts` passed after rebuild (66.4-second wrapper; seven CTest targets, 6.49 seconds total).
- Focused native report generation passed in 178.33 seconds at page size 16. The temporary page-size-8 experiment failed snapshot comparison after 212.06 seconds despite lower RPC latency; the change was reverted.
- Final `build.bat all --test` rebuilt the final changed modules and passed **75/75** CTest entries. CTest total: 2,942.23 seconds. Function report pages: 554 ms average, 1,099 ms maximum across 25 pages; type report pages: 288 ms average, 736 ms maximum across 16 pages. Full log: [backend-full-backend-tests-final.log](backend-full-backend-tests-final.log).
- `git diff --check` passed.

## Performance and Process Reflection

- Total wall-clock duration: approximately 6 hours 52 minutes 6 seconds (02:27:43-09:19:49 UTC, including final report updates).
- Four full `build.bat all` invocations were made: initial clean compile failure (455 seconds), clean compile plus CTest (3,700.5 seconds), post-isolation full suite (2,841 seconds), and final full suite (2,942.23 seconds of CTest plus an incremental build completed before CTest started).
- Three complete CTest runs covered all 75 registered entries. Their durations were 2,885.03, 2,829.71, and 2,942.23 seconds. The initial compile failure did not start CTest.
- The separate direct CTest attempt took 379.5 seconds before failing due to environment setup. Focused builds and tests consumed roughly 30-40 additional minutes, including the reverted 212-second page-size experiment. The named full commands and focused validations account for about 3 hours of measured execution; the remaining approximately 3 hours 45 minutes were investigation, code edits, diagnosis, and report maintenance (estimated by subtraction; phases were not separately timed).
- Focused checks were used between full-suite milestones for analyzer/project behavior, RPC readiness and locking, GZF migration, global rename dependencies, report canonicalization, and report generation. Full sequential reruns were necessary to validate cross-test state and the final all-backend acceptance criterion.
- The command runner returned long processes after 30 seconds; bounded output waits were used to monitor them and keep the user informed. No agents, worktree conflicts, or rebases were used.

## Final Outcome

Complete. The final build succeeded, all 75 backend test entries passed, and the report-generation RPC stayed under the three-second limit. Work remained isolated to the separate worktree; the main checkout and its pre-existing staged changes were not modified. No remaining work is required for the requested acceptance criteria.
