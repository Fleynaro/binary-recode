# Runtime RPC Tests

This directory contains the native JSON-RPC unit and integration tests. The test executable drives the production `BackendService`, `Server`, framing transport, source collaborators, patch SDK, analyzers, and debugger adapters. The parent module is [`../README.md`](../README.md); all C++ modules are registered by [`CMakeLists.txt`](CMakeLists.txt). The only child directory is [`review/`](review/), which stores dated historical reviews.

## Shared integration fixture

- [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm) defines the suite-scoped `BackendServiceIntegrationTest` fixture. It owns the real PE project lifecycle, analyzer selection, cached fixture lookups, and cleanup, and re-exports the test-only collaborators below.
- [`integration_test_helpers.cppm`](integration_test_helpers.cppm) provides shared RPC error assertions, JSON fixture helpers, framed-output parsing, and bounded polling.
- [`integration_debug_session_cleanup.cppm`](integration_debug_session_cleanup.cppm) owns debugger-session cleanup after successful opens or early test failures.
- [`integration_runtime_patch_handle.cppm`](integration_runtime_patch_handle.cppm), [`integration_runtime_patch_process.cppm`](integration_runtime_patch_process.cppm), and [`integration_runtime_patch_directory.cppm`](integration_runtime_patch_directory.cppm) own Windows handles, attach-process handles, and temporary runtime-patch output directories.
- [`integration_project_directory.cppm`](integration_project_directory.cppm) and [`integration_listing_breakpoint_cleanup.cppm`](integration_listing_breakpoint_cleanup.cppm) prevent temporary project and persisted listing state from leaking between scenarios.
- [`integration_attach_target.cppm`](integration_attach_target.cppm) owns an independent process used to exercise debugger attach behavior.
- [`integration_http_rpc_client.cppm`](integration_http_rpc_client.cppm) sends debugger requests through the production HTTP dispatch path and waits for breakpoint events.

## Backend service integration scenarios

Each module below imports the shared fixture and retains the original GoogleTest cases and assertions, grouped by the runtime contract they exercise.

- [`backend_service_project_tests.cppm`](backend_service_project_tests.cppm) covers readiness, project creation/close, lifecycle errors, event history, and closed-project snapshots.
- [`backend_service_analysis_tests.cppm`](backend_service_analysis_tests.cppm) covers analyzer catalog execution and PDB-backed function/global symbol resolution.
- [`backend_service_report_tests.cppm`](backend_service_report_tests.cppm) covers generated function reports for imported wrappers, PDB method namespaces, and named exports.
- [`backend_service_query_tests.cppm`](backend_service_query_tests.cppm) covers function and decompiler facts, CFG, High P-Code, opcode names, and listing queries.
- [`backend_service_source_map_tests.cppm`](backend_service_source_map_tests.cppm) covers generated source maps, source breakpoints, markers, and settings.
- [`backend_service_source_mutation_tests.cppm`](backend_service_source_mutation_tests.cppm) covers generated parameter/local edits, source identity, call mappings, and global rename propagation.
- [`backend_service_type_model_tests.cppm`](backend_service_type_model_tests.cppm) covers type CRUD, layout validation, bit fields, and generated ABI compilation.
- [`backend_service_type_file_tests.cppm`](backend_service_type_file_tests.cppm) covers type-file ordering, ownership, path safety, and canonical type mutations.
- [`backend_service_source_artifact_tests.cppm`](backend_service_source_artifact_tests.cppm) covers generated headers, runtime-patch artifacts, type dependencies, and primitive aliases.
- [`backend_service_type_edit_tests.cppm`](backend_service_type_edit_tests.cppm) covers prototype repair, imported pointer types, bit-field access, and analyzer fixture structures.
- [`backend_service_search_tests.cppm`](backend_service_search_tests.cppm) covers stable global-search categories, cursors, ordering, and validation.
- [`backend_service_transport_tests.cppm`](backend_service_transport_tests.cppm) covers framed notification dispatch and the production backend process wire contract.
- [`backend_service_runtime_patch_tests.cppm`](backend_service_runtime_patch_tests.cppm) covers process launch, runtime-patch loading, analyzer hooks, and attach injection.
- [`backend_service_debugger_tests.cppm`](backend_service_debugger_tests.cppm) covers concurrent debugger launch/attach, breakpoints, and line stepping.
- [`backend_service_trace_tests.cppm`](backend_service_trace_tests.cppm) covers recorded-trace replay inspection, continuation, and caller-boundary stepping.

## Other RPC test modules

### RPC unit-test scenarios

- [`source_generation_policy_tests.cppm`](source_generation_policy_tests.cppm) checks automatic generation limits, dotenv precedence, environment overrides, and invalid settings.
- [`generated_function_artifact_tests.cppm`](generated_function_artifact_tests.cppm) checks canonical declaration rendering, source mappings, native-name fallback, and function-report relationships.
- [`http_protocol_tests.cppm`](http_protocol_tests.cppm) checks HTTP framing headers, bearer-token comparison, method metadata, and common parameter validation.
- [`type_rendering_tests.cppm`](type_rendering_tests.cppm) checks recursive, namespaced, aggregate, and nested type rendering.
- [`runtime_patch_artifact_tests.cppm`](runtime_patch_artifact_tests.cppm) checks namespaced type preservation and generated call rewriting in runtime-patch sources.
- [`generated_source_repository_tests.cppm`](generated_source_repository_tests.cppm) checks source-mutation fields, artifact caching, stable paths, stale-file reconciliation, and filesystem diagnostics.
- [`debugger_json_tests.cppm`](debugger_json_tests.cppm) checks portable debugger DTOs and JSON Unicode, duplicate keys, numeric boundaries, and mutable aliases.
- [`transport_server_tests.cppm`](transport_server_tests.cppm) checks framed transport, request dispatch, write classifications, and correlated telemetry metadata.
- [`function_listing_tests.cppm`](function_listing_tests.cppm) checks listing presentation and High P-Code CFG/phi identity through RPC projection.
- [`rpc_tests.cppm`](rpc_tests.cppm) is the shared test-only import boundary for production RPC interfaces used by those scenario modules.
- [`scoped_rpc_project.cppm`](scoped_rpc_project.cppm) and [`runtime_patch_test_directory.cppm`](runtime_patch_test_directory.cppm) provide isolated project and runtime-patch directory lifecycles.

- [`backend_service_snapshot_tests.cppm`](backend_service_snapshot_tests.cppm) verifies fixture-backed snapshot and report behavior through the shared integration fixture.
- [`project_endpoint_tests.cppm`](project_endpoint_tests.cppm) checks project status mapping and lifecycle callback validation without PE loading.
- [`trace_recording_tests.cppm`](trace_recording_tests.cppm) checks recorder startup, stop, cancellation, timeout, and shutdown with a controlled asynchronous provider.
- [`debugger_pcode_tests.cppm`](debugger_pcode_tests.cppm) covers debugger wire contracts and the native High P-Code simplifier.
- [`json_tests.cppm`](json_tests.cppm) validates JSON conversion and error cases.
- [`pdb_symbol_resolver.cppm`](pdb_symbol_resolver.cppm) supplies fixture symbol resolution used by integration scenarios.
- [`runtime_patch_test_dll.cppm`](runtime_patch_test_dll.cppm), [`runtime_patch_analyzer_test_dll.cppm`](runtime_patch_analyzer_test_dll.cppm), [`runtime_patch_debuggee.cpp`](runtime_patch_debuggee.cpp), and [`debugger_attach_debuggee.cpp`](debugger_attach_debuggee.cpp) provide Windows-only native fixtures staged by CMake.

## Fixtures, dependencies, and validation

The integration executable consumes PE/PDB fixtures from [`../../../services/analyzers/tests/data/`](../../../services/analyzers/tests/data), a debugger trace from [`../../../services/debugger/win_ttd/tests/data/`](../../../services/debugger/win_ttd/tests/data), and a debugger executable from [`../../../services/debugger/win_dbg_eng/tests/data/`](../../../services/debugger/win_dbg_eng/tests/data). CMake stages copies under the build tree and adds the backend, debugger worker, and Windows debuggee targets as dependencies.

The test target links `ReCode::RuntimeRpc`, `ReCode::PatchTestRuntime`, `ReCode::TestReportSnapshots`, `analyzer_pdb_universal`, `analyzer_demangler_microsoft`, and GoogleTest. Snapshot artifacts are written beneath the configured build-tree test report directory.

Run the focused suite from the repository root with [`../../../build.bat`](../../../build.bat) `rpc --test`. The wrapper builds `recode_runtime_rpc_tests` and runs the registered `recode_runtime_rpc_tests` CTest entry plus its patch SDK companion tests. The complete backend suite is available through the same wrapper with `all --test`; it is broader than this RPC module's routine validation.
