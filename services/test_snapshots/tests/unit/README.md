# Snapshot Recorder Unit Tests

These tests exercise `ITestSnapshotRecorder` with a scripted implementation of the optional debugger execution facet.
They compile native fixture functions into `test_snapshot_fixture.exe`, locate targets by exported name, provide full
schemas and call-site identities, and compare canonical JSON output with the checked-in unit goldens.

## Test modules and fixtures

- [`fixture_functions.cppm`](fixture_functions.cppm) defines native functions used to verify capture behavior.
- [`fixture_main.cpp`](fixture_main.cpp) links and smoke-runs the compiled functions so their symbols and code are
  available to the tests.
- [`snapshot_test_support.cppm`](snapshot_test_support.cppm) implements the scripted debugger/provider and shared test
  helpers.
- [`snapshot_recorder_tests.cppm`](snapshot_recorder_tests.cppm) covers recorder behavior with caller-prepared schemas.
- [`high_pcode_schema_tests.cppm`](high_pcode_schema_tests.cppm) sends hand-authored Low-Pcode through the production
  decompiler and compares the derived High-Pcode schema request.
- [`snapshots/`](snapshots/) contains complete JSON baselines for the provider-independent recorder and schema adapter.

Coverage includes register and XMM values, module globals, write-only cells, nested pointer routes, bounded strings,
count-bound arrays, strided fields, pointer aliases, mock effects, recursive stack arguments, qsort arrays, imported
function identities, mapped globals, local/imported callees, and explicit rejection of unrooted memory. Snapshot checks
compare full serialized output; generated artifacts are written under the build tree.

## Build configuration and dependencies

[`CMakeLists.txt`](CMakeLists.txt) defines `test_snapshot_fixtures`, `test_snapshot_fixture`, and
`schema_snapshot_tests`. The test executable links `ReCode::TestSnapshots`, `ReCode::DecompilerService`,
`ReCode::DecompilerFrontend`, `ReCode::SleighRuntime`, GoogleTest, nlohmann-json, and the compiled fixture library.
It also consumes [`services/decompiler/tests/decompiler_test_support.cppm`](../../../decompiler/tests/decompiler_test_support.cppm).
The golden source and output directories are configured through compile definitions; schemas are read from the parent
service's [`schemas/`](../../schemas/README.md).

The parent test index is [`../README.md`](../README.md); the owning service is documented in
[`../../README.md`](../../README.md). The service wrapper is [`../../build.bat`](../../build.bat), and the repository
build entry point is [`../../../../build.bat`](../../../../build.bat).

From the repository root, `build.bat test_snapshots` compiles the suite without running it. Add `--test` to execute the
registered CTest entries. To refresh and review baselines, use the documented `--snapshot-mode=rewrite` workflow, then
return to `verify` mode.
