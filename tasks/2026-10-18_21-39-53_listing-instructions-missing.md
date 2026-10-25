# Listing Instruction Rows Missing

## Task Statement

Fix the backend behavior that leaves the Listing without machine-instruction rows, add focused backend regression coverage, and run the focused backend tests. Use the user's screenshot as a reproduction clue. Avoid full and stress test suites; keep validation focused and reuse the existing build directory.

The user-attached screenshot shows a ReCode Listing with 638 entries, function headers and `external symbol` rows, but no machine-instruction rows. A generated function source file is open in the editor alongside the Listing. The user describes the Listing as broken and asks to restore its instructions.

## Execution Timeline

- 2026-10-18 21:39:53 UTC — Began by checking the paired backend worktree, current commit, existing build log, and RPC API documentation. The worktree was clean at commit `6444d0e4`.
- 2026-10-18 21:43–21:48 UTC — Reproduced the ready-workspace project through RPC, confirmed the backend loaded the 85 KiB real-ready analyzer fixture, and inspected its read-only SQLite projection. The projection had zero legacy instruction rows but 12,156 active chunk candidates; its 356 functions plus 282 symbols explain the screenshot's 638 rows.
- 2026-10-18 21:48–21:50 UTC — Verified the backend started with TRACE settings from `.env` using read-only Loki records. The correlated failure was a Listing scope admission request of 96,954,956 estimated resident bytes, rejected by the shared cache budget. A subsequent RPC transport failure coincided with the selected backend exiting, so further live calls were stopped.
- 2026-10-18 21:50 UTC — Ran the pre-existing compact-fixture regression `BackendServiceIntegrationTest.ListingQueriesPreserveRowsAndEdges` from `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe`; it passed (1/1, 8.5 seconds command wall time, 4.745 seconds reported by GoogleTest) and did not cover the dense full-fixture scope that reproduced the failure.
- 2026-10-18 21:52 UTC — Started implementation: make whole-model refresh scans sequential, reduce active logical listing scope to 16 KiB under chunk-format version two, and add a full-fixture backend regression with a 40 MiB competing cache reservation.
- 2026-10-18 21:59–22:09 UTC — Ran the focused RPC build/test wrapper with one build job in the preserved `build` directory. The C++ module graph required a cold rebuild after test support was re-enabled. A CMake module-map disagreement was printed for two analyzer modules but did not stop the build. The new full-fixture backend test passed (8.917 seconds GoogleTest, 9.89 seconds CTest); the two patch test executables had zero cases matching the requested filter.
- 2026-10-18 22:10–22:11 UTC — Updated the fixture-selector comment to describe the added dense Listing case and reran `git diff --check`; no whitespace errors were reported.

## Implementation Details

The Listing rows were assembled by [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) after [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm) materialized every instruction. That compatibility materialization queried chunk candidates with interactive priority. A dense 256 KiB scope contained active objects of 1,483,419 and 20,105,254 bytes; the shared cache estimated 96,954,956 resident bytes for that one scope group and returned `resource_unavailable`. The backend then retained function headers and symbols but no instruction rows.

The implementation passes `QueryAccessPattern::sequential_scan` for the one-off full refresh so it does not populate or promote the interactive listing LRU. It changes logical listing scopes from 256 KiB to 16 KiB to keep a dense group within bounded cache admission and advances both immutable object schema and chunk wire major/magic to version two. Version-one projects are not converted; the listing storage README directs developers to recreate them from primary inputs. Updated scope-size references in event/storage/project docs and adjusted the maximum-capacity chunk test and opt-in benchmark.

Added `BackendServiceIntegrationTest.ListingMaterializesDenseInstructionsWithCompetingCacheReservation` in [`runtime/rpc/tests/integration/backend_service_query_tests.cppm`](../runtime/rpc/tests/integration/backend_service_query_tests.cppm). Its fixture selector uses the expanded PDB-backed PE input, reserves 40 MiB from the listing cache before analysis, then checks the Listing count and bounded pages for an instruction row. The test passed with the new 16 KiB scopes under that reservation.

## Problems and Resolutions

The first live RPC attempts were malformed because PowerShell parsed `{}` as an empty script block; retrying with Base64 transported the workspace-load request successfully. Later RPC transport calls failed as the selected backend exited, so that live process was not restarted. The quoting failures returned immediately (estimated under one second from the tool interaction); the later RPC wrapper did not retain request start/end times, so their durations cannot be reconstructed from available logs. Existing Loki records and the project database were sufficient to establish the cache-admission failure and its exact size.

The existing compact-fixture backend test passed but could not reproduce the screenshot's dense 256 KiB scope. The new regression uses the expanded project fixture and explicit cache pressure. During the final build CMake reported duplicate BMI locations for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; compilation continued and the wrapper reported a successful build and test run, so no retry was needed. The implementation also changes a storage format; because old-storage compatibility is intentionally out of scope, old version-one workspaces require recreation from primary inputs.

## Validation

Pre-change baseline: `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ListingQueriesPreserveRowsAndEdges` — passed 1/1 in 8.5 seconds command wall time (4.745 seconds GoogleTest elapsed); this compact fixture did not exercise the cache-pressure case.

Final focused validation: `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingMaterializesDenseInstructionsWithCompetingCacheReservation` — build completed successfully in approximately 10 minutes 35 seconds; CTest completed 3 registered executables in 10.51 seconds. The filter matched one backend GTest, which passed in 8.917 seconds (CTest reported 9.89 seconds); both patch SDK executables ran zero matching cases. `git diff --check` passed. Full and stress suites were intentionally not run. The separate storage-scaling benchmark target and runtime unit-test executable were not built or run; the new backend regression exercises the changed chunk serialization/publication/query path directly.

## Performance and Process Reflection

Total wall time was about 31 minutes (21:39:53–22:11:04 UTC). Investigation took roughly 12 minutes, implementation and report updates about 6 minutes, and the serialized build about 10 minutes 35 seconds; the remaining time covered the focused test, diff review, and progress updates. The final CTest run took 10.51 seconds, with the selected GTest taking 8.917 seconds. Each focused command ran once after implementation; the compact baseline test ran once before implementation. One CMake module-map diagnostic and existing MSVC DLL-interface warnings did not require retries. The cold build was longer than expected because `BUILD_TESTING` was initially off and enabling the wrapper test target required rebuilding the shared C++ module graph; all subsequent work reused the same build directory. No extra worktree, build directory, frontend process, stress test, or full test suite was started. A similar task would be faster if the preserved build already had test targets enabled and the cache-pressure fixture were already available.

## Final Outcome

The backend now retains Listing instructions when dense chunk-backed scopes are read under competing cache pressure. The new focused backend regression passed. Old version-one project storage is deliberately not migrated and must be recreated from primary inputs; no frontend launch or commit was requested. Full/stress suites remain unrun by design.
