# Snapshot RPC Integration Test

This directory owns the runtime RPC snapshot scenario and the complete golden JSON artifacts it validates. The scenario
starts the real backend over the shared RPC integration fixture, analyzes fixture functions, invokes the production
snapshot RPC over a checked-in TTD recording, and compares each persisted snapshot and recording schema byte-for-byte.
Before the first capture in each shard, the fixture imports the PDB prototypes for the full snapshot callee set,
including `snapshot_compare_ints` and qsort's `memset` callee, so callback and memory effects do not depend on which
neighboring example ran first.

## Module and golden files

- [`backend_service_snapshot_tests.cppm`](backend_service_snapshot_tests.cppm) defines the real-backend schema snapshot
  integration fixture and its capture, schema-selection, and full-output cases.
- [`snapshots/`](snapshots/) contains the checked-in snapshot and schema goldens consumed by the module. Keep them here
  so a reviewed baseline remains adjacent to its owning scenario.
- The test imports [`BackendServiceIntegrationTest`](../../../../runtime/rpc/tests/integration/backend_service_integration_tests.cppm),
  [`pdb_symbol_resolver.cppm`](../../../../runtime/rpc/tests/integration/pdb_symbol_resolver.cppm), and the production
  runtime RPC, snapshot ABI, JSON, and report-snapshot modules.
- The checked-in PE/PDB and TTD recording are owned by
  [`services/analyzers/tests/data/`](../../../analyzers/tests/data/); the RPC test target stages the executable fixtures.

## Build ownership and dependencies

[`runtime/rpc/tests/CMakeLists.txt`](../../../../runtime/rpc/tests/CMakeLists.txt) registers this source in
`recode_runtime_rpc_tests`. It remains in that executable because the scenarios use the RPC package's shared backend
fixture and integration modules. The target links `ReCode::RuntimeRpc`, `ReCode::PatchTestRuntime`,
`ReCode::TestReportSnapshots`, analyzer libraries, and GoogleTest. CMake sets
`RECODE_RUNTIME_RPC_SNAPSHOT_GOLDEN_DIR` to this directory's `snapshots` child.

The parent test index is [`../README.md`](../README.md); the service module and test package are described in
[`../../README.md`](../../README.md) and [`../../tests/README.md`](../../README.md). The RPC test package overview is
[`../../../../runtime/rpc/tests/README.md`](../../../../runtime/rpc/tests/README.md), and the root build wrapper is
[`../../../../build.bat`](../../../../build.bat).

From the repository root, `build.bat rpc` compiles the containing executable without running it. `build.bat rpc --test`
executes the registered RPC suite.
