# Test Groups

This directory separates provider-independent recorder unit tests from snapshot RPC integration coverage. The service's
parent [`README.md`](../README.md) describes the production recorder and High-Pcode adapter.

## Test layout

- [`unit/`](unit/README.md) contains the fake-provider recorder and High-Pcode schema tests, their compiled native
  fixtures, and the unit-test JSON goldens in [`unit/snapshots/`](unit/snapshots/).
- [`integration/`](integration/README.md) contains the real-backend RPC snapshot test and its JSON/schema goldens in
  [`integration/snapshots/`](integration/snapshots/). The test is compiled as part of the RPC integration executable
  because it uses that executable's backend fixture, PDB resolver, and shared RPC test modules.
- [`CMakeLists.txt`](CMakeLists.txt) adds the unit target. The RPC integration source is registered by
  [`runtime/rpc/tests/CMakeLists.txt`](../../../runtime/rpc/tests/CMakeLists.txt).

The two `snapshots` folders hold independent golden sets and must stay beside the tests that consume them. The unit suite
uses `RECODE_TEST_SNAPSHOT_SOURCE_DIR`; the RPC suite receives its integration golden directory through
`RECODE_RUNTIME_RPC_SNAPSHOT_GOLDEN_DIR`.

## Dependencies and build

The unit target links `ReCode::TestSnapshots`, the production decompiler and Sleigh targets, GoogleTest, nlohmann-json,
and a compiled fixture library. The RPC integration target links the runtime RPC service, report-snapshot support,
analyzer libraries, and GoogleTest, and uses the backend/debugger fixture configured by the RPC test package.

Use [`unit/`](unit/README.md)'s focused target instructions or the service wrapper [`../build.bat`](../build.bat). The
root [`build.bat`](../../../build.bat) exposes the `test_snapshots` and `rpc` build modes. A compile-only validation can
build `schema_snapshot_tests` and `recode_runtime_rpc_tests` without starting either test executable.
