# Listing and Analysis Latency Investigation

## Task Statement

Investigate why the user still experiences long delays when the Listing view first opens, when loading XREFs and function variables, and when editing a data type. Correlate the slow type-edit operation `op_de0c7065-ec4e-430a-84f6-4ee89288aaf2` and timed-out operation `op_f87eff7d-277f-4df0-bd2b-5cfbd9203fe3` with backend telemetry, and determine whether concurrent background work was responsible. The user is keeping the current VS Code window open and authorizes testing its backend through `runtime/rpc/rpc-agent.bat`. Keep resource usage modest and do not close the user's window.

The user attached three screenshots: (1) Global Search displays 3,180 results and the Listing view shows 11,877 entries, with a function Variables panel open; (2) an XREF popover for address `0x140001840` shows one unconditional call from `0x140001DF5` while displaying “Loading references ...”; and (3) the Variables panel for `__DestructExceptionObject` displays “Loading function variables...” and then “No parameters or local variables were reported for this function.”

## Execution Timeline

- 2026-10-19 10:23:02 UTC — Started the investigation in the existing `re/storage-scaling` worktree; confirmed the RPC helper, API documentation, observability guide, and local `.env` are present.
- 2026-10-19 10:25–10:31 UTC (approx.) — Read the RPC API and observability workflow, verified TRACE logging in the selected backend worktree, and confirmed startup telemetry reported `dotenv` as the logging configuration source.
- 2026-10-19 10:31–10:35 UTC (approx.) — Correlated `op_de0c7065-ec4e-430a-84f6-4ee89288aaf2` and `op_f87eff7d-277f-4df0-bd2b-5cfbd9203fe3` with Tempo/Loki. The type edit committed in about 8 ms and its SQLite work took about 5 ms; an automatic post-commit delta analysis ran for about 29 ms before failing on a shared cache-budget limit. The timed-out frontend `function/get` waited about 47.3 s, while the native handler took about 46 ms only after the request reached it.
- 2026-10-19 10:35–10:39 UTC (approx.) — Probed the live RPC backend. A 512-row `listing/range` took about 4.03 s and its Trace contained 1,494 SQLite query-snapshot openings; the bounded XREF query itself took about 1.35 ms. One `function/get` for an uncached function took about 2.64 s, including roughly 282 ms of decompilation. A 47-second timeout was not explained by native handler duration, so its remaining cause is outside this focused change.
- 2026-10-19 10:39–10:43 UTC (approx.) — Implemented revision-aware reuse of the already-pinned `IProjectQuery` for source type rendering, added a Listing-request-local return-type name cache, and added a regression test for bounded Listing pages. The revision guard preserves fresh reads if a type mutation has advanced the live project beyond the Listing snapshot.
- 2026-10-19 10:36–10:47 UTC — Focused test execution was blocked by the active backend holding `build\abseil_dll.dll` open, and by the existing `BUILD_TESTING=OFF` cache. Compiled and linked `recode_runtime_rpc` serially in the existing `build` directory without replacing the live executable; an incremental rerun returned exit code 0 with `ninja: no work to do`.

## Implementation Details

- In [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm), added `type_lookup_query()` and routed type spelling, declarations, and display names through its revision-matched pinned query. The old live-query path opened a new SQLite snapshot for each individual type lookup.
- In [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), added a Listing-request-local cache for function return-type display names. It retains only type names encountered by that bounded page, avoiding repeated SQL type reads for common return types without keeping a project-wide cache in RAM.
- Added [`ListingRangeReusesPinnedQueryForFunctionTypeNames`](../runtime/rpc/tests/integration/backend_service_query_tests.cppm), which captures spans around a 512-row Listing request, confirms the page contains function headers, and guards against repeated SQLite snapshot openings. The test source is added but was not compiled or run because the active backend prevents the repository's RPC test build path.
- Kept the existing storage-scaling worktree and its single `build` directory. The user's live window and backend were not closed or replaced.

## Problems and Resolutions

- Background work was active during the type edit, but its 29 ms delta-analysis task ended with a cache-budget error; telemetry does not support it as the source of tens-of-seconds delays.
- The initial `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingRangeReusesPinnedQueryForFunctionTypeNames` attempt stopped in about 0.4 s before compiling because its RPC setup deletes/replaces `build\abseil_dll.dll`, which the user's running backend holds open. The output was `Could not refresh ... Close any backend process using this build and retry` and `Access is denied`. The window was left open.
- A direct CMake attempt to build `recode_runtime_rpc_tests` stopped in about 6.2 s because the existing cache has `BUILD_TESTING=OFF`, so that target is absent. The direct target attempt also reconfigured the existing build graph.
- A first direct library build without initializing the Visual Studio compiler environment failed in about 2.9 s because MSVC could not find the standard header `cstdint`. Retried after invoking `VsDevCmd.bat`; the one-job build completed and linked `build/runtime/rpc/recode_runtime_rpc.lib` in 8 minutes 26 seconds, with an empty stderr log. A subsequent incremental build returned exit code 0 and `ninja: no work to do`.
- One shell-quoting attempt to invoke `VsDevCmd.bat` via `cmd.exe` failed immediately before running CMake; using PowerShell to pass the command to `cmd.exe` corrected it.
- One initial Tempo-result inspection emitted an oversized tool response (about 1.99 million tokens before truncation), and one live `workspace/load` response was also unnecessarily large (about 64,700 tokens). Subsequent telemetry/RPC output was summarized and bounded.

## Validation

- `git diff --check` — passed 5 times, including final review.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingRangeReusesPinnedQueryForFunctionTypeNames` — blocked before compilation by the active backend's file lock; see Problems and Resolutions.
- `cmake --build build --target recode_runtime_rpc_tests --parallel 1` — target unavailable because `BUILD_TESTING=OFF` in the existing cache.
- `cmake --build build --target recode_runtime_rpc --parallel 1` — first attempt failed because the Visual Studio environment was not initialized (`cstdint` not found).
- `VsDevCmd.bat -arch=x64 && cmake --build build --target recode_runtime_rpc --parallel 1` — completed the 358-step single-job dependency build and linked the RPC static library in 8 minutes 26 seconds; stderr was empty. A final incremental invocation exited 0 and reported `ninja: no work to do`.
- The focused GoogleTest regression was not run: `build.bat rpc --test` cannot refresh a DLL held by the live backend, and the configured test target is absent while `BUILD_TESTING=OFF`. No full suite or stress tests were run.

## Performance and Process Reflection

Total wall-clock duration was about 25 minutes 47 seconds (10:23:02–10:48:49 UTC). Investigation, setup, telemetry correlation, and live RPC probes took roughly 15 minutes. Source edits, regression-test authoring, diff review, and report updates took roughly 4 minutes, some of which overlapped the build. The serial RPC-library build took 8 minutes 26 seconds; the final no-op confirmation took 1.6 seconds. The focused test was attempted once through the wrapper and not run because the active process held a required DLL; the test-target check took 6.2 seconds and found `BUILD_TESTING=OFF`. Other failed setup commands took about 2.9 seconds (missing Visual Studio environment) and under 0.1 seconds (shell quoting). No parallel agents or worktree conflicts occurred. The build used one job and the existing `build` directory; this reduced concurrent compiler RAM but exposed that even the RPC library has a large dependency graph. Avoiding the oversized Tempo export at the start would have saved time and output; future telemetry queries should request bounded span summaries and attributes.

## Final Outcome

The primary Listing cost was traced to 1,494 SQLite snapshots opened while producing one 512-row page. The code now reuses the current pinned project query and a page-bounded cache for repeated function return types; the RPC static library compiled and linked successfully. The focused regression test was added but could not be built or run while the user's live process holds the build DLL and the current CMake cache has tests disabled. The live backend was not restarted, so runtime improvement is not yet measured on the changed binary. The 47-second timeout remains only partially attributed: native handler work was about 46 ms after dispatch, making queueing before handler entry the likely contributor, but telemetry does not prove its complete cause. No stress or full test suite was run; a focused regression run and live trace comparison remain follow-up work once the backend can be restarted safely.
