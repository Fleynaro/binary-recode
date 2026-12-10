# Runtime RPC Tests

This package owns the native JSON-RPC unit and integration test executable. Its modules exercise production `BackendService`, request dispatch, framing transport, source collaborators, patch SDK, analyzers, and debugger adapters. Test code is grouped by test purpose under [`unit/`](unit/README.md), [`integration/`](integration/README.md), and [`fixtures/`](fixtures/README.md); the target and all source registration remain in [`CMakeLists.txt`](CMakeLists.txt).

## Directory map

- [`unit/`](unit/README.md) contains isolated RPC contracts and the unit-test import/support modules.
- [`integration/`](integration/README.md) contains the shared real-backend fixture, endpoint scenarios, and their test-only support modules.
- [`fixtures/`](fixtures/README.md) contains the native executables and patch DLL modules consumed by integration scenarios.
- [`services/test_snapshots/tests/integration/snapshots/`](../../../services/test_snapshots/tests/integration/snapshots/)
  stores the RPC snapshot test's checked-in JSON and schema goldens beside their owning scenario.
- [`reports/`](reports/) stores reviewed Markdown report output used by the snapshot tests.
- [`review/`](review/) stores dated historical reviews; these reports describe the test layout at the time of review.
- Parent RPC package: [`../README.md`](../README.md).
- Parent RPC build configuration: [`../CMakeLists.txt`](../CMakeLists.txt).

## Target composition and dependencies

`CMakeLists.txt` registers all modules from the three source groups in the single `recode_runtime_rpc_tests` executable. It links `ReCode::RuntimeRpc`, `ReCode::PatchTestRuntime`, `ReCode::TestReportSnapshots`, `analyzer_pdb_universal`, `analyzer_demangler_microsoft`, and GoogleTest. The executable normally depends on the backend and debugger worker; the `rpc_tests` build mode disables only the backend build dependency for safe focused validation while a backend process is active. On Windows, CMake builds the patch DLLs and debuggee programs and stages the analyzer PE/PDB, debugger trace, and debugger executable into the build tree.

`RECODE_RUNTIME_RPC_SNAPSHOT_GOLDEN_DIR` points to the integration snapshot goldens owned by
[`services/test_snapshots/tests/integration/`](../../../services/test_snapshots/tests/integration/). Generated
Markdown report snapshots remain in the configured build-tree report directory.

The RPC integration fixture uses checked-in PE/PDB data from [`../../../services/analyzers/tests/data/`](../../../services/analyzers/tests/data), a debugger trace from [`../../../services/debugger/win_ttd/tests/data/`](../../../services/debugger/win_ttd/tests/data), and a debugger executable from [`../../../services/debugger/win_dbg_eng/tests/data/`](../../../services/debugger/win_dbg_eng/tests/data). Windows builds also compile [`fixtures/program_analysis_call_flow_fixture.cpp`](fixtures/program_analysis_call_flow_fixture.cpp), a small exported caller/callee PE used by [`integration/backend_service_program_analysis_tests.cppm`](integration/backend_service_program_analysis_tests.cppm) to assert an exact interprocedural DFG route after project reopen. Cold body restoration with a zero-byte graph cache is covered separately in [`runtime/program_analysis/tests/object_body_store_tests.cppm`](../../program_analysis/tests/object_body_store_tests.cppm). The fixture and setup collaborators are described in [`integration/README.md`](integration/README.md) and [`fixtures/README.md`](fixtures/README.md).

## Build and tests

From the repository root, `build.bat rpc` compiles the RPC production targets and `recode_runtime_rpc_tests` without running tests. `build.bat rpc --test` additionally runs the registered RPC test executable and its patch SDK companion tests. `build.bat rpc_tests --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput` builds and runs only the selected RPC test without relinking or publishing the backend; process-launch tests still need an existing backend binary. Use the compile-only form when validating source organization or compilation without exercising test behavior.

The RPC suite is split into four CTest shards. [`run_gtest_test.cmake`](run_gtest_test.cmake) combines each shard's dedicated debugger-test exclusion with the caller's `GTEST_FILTER`, preserving both GoogleTest positive and negative patterns. The standalone debugger test uses the same launcher and runs only when the active filter selects it. A focused run such as `build.bat rpc --test --gtest_filter=RuntimeRpcJson.ParsesUnicodeAndRejectsDuplicateKeys` therefore reaches the requested cases without disabling sharding for unfiltered RPC runs.

The PSM build-and-query integration case checks host available memory before enqueueing its expensive product build. It reports a GoogleTest skip when available memory is at or below the production 4 GiB reserve plus a 1 GiB fixture-growth margin, because the runtime correctly defers that task as memory falls and would otherwise leave the test polling `retry_wait` for several minutes. On eligible hosts it still runs the complete DFG-to-PSM publication, persisted query, and RPC latency assertions; a skip is not performance evidence.
