# Runtime RPC Tests

[`CMakeLists.txt`](CMakeLists.txt) registers the RPC protocol and backend-service integration tests. The complete backend run is available through the root [`../../../build.bat`](../../../build.bat) wrapper with `all --test`.

- [`rpc_tests.cppm`](rpc_tests.cppm) covers method metadata, JSON encoding, request dispatch, bounded event/history paging, and generated function artifacts.
- [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm) exercises the real service adapter against reproducible PE fixtures, including native CFG/High-P-Code queries, decompilation, source generation, process framing, and debugger RPC.
- [`trace_recording_tests.cppm`](trace_recording_tests.cppm) verifies recorder startup, stop, cancellation, timeout, and shutdown behavior with a controlled asynchronous provider.
- [`project_endpoint_tests.cppm`](project_endpoint_tests.cppm) checks project status mapping and lifecycle callback validation independently of PE loading.
- [`debugger_pcode_tests.cppm`](debugger_pcode_tests.cppm) covers debugger wire contracts and the native High-P-Code simplifier.

The integration executable uses fixtures under [`../../../services/analyzers/tests/data`](../../../services/analyzers/tests/data) and the recorded debugger trace under [`../../../services/debugger/win_ttd/tests/data`](../../../services/debugger/win_ttd/tests/data). Fixture-specific replay cases stage their required executable, PDB, or trace inputs in the test build tree.
