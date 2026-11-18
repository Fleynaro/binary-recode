# Runtime RPC Integration Tests

This directory contains RPC scenarios that exercise the real `BackendService` with a loaded project, production transport, or native debugger and runtime-patch processes. The shared fixture and its lifecycle helpers live beside endpoint-focused test modules so setup and behavior coverage remain easy to navigate.

## Shared fixture and support modules

- [`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm) defines `BackendServiceIntegrationTest`, which owns the fixture project lifecycle, analyzer selection, cached fixture lookups, and common cleanup.
- [`integration_test_helpers.cppm`](integration_test_helpers.cppm) provides RPC error assertions, JSON fixture helpers, framed-output parsing, and bounded polling.
- [`integration_debug_session_cleanup.cppm`](integration_debug_session_cleanup.cppm) owns debugger-session cleanup after successful opens or early test failures.
- [`integration_runtime_patch_handle.cppm`](integration_runtime_patch_handle.cppm), [`integration_runtime_patch_process.cppm`](integration_runtime_patch_process.cppm), and [`integration_runtime_patch_directory.cppm`](integration_runtime_patch_directory.cppm) own native handles, attach-process handles, and temporary runtime-patch output directories.
- [`integration_project_directory.cppm`](integration_project_directory.cppm) and [`integration_listing_breakpoint_cleanup.cppm`](integration_listing_breakpoint_cleanup.cppm) prevent temporary project and persisted listing state from leaking between scenarios.
- [`integration_attach_target.cppm`](integration_attach_target.cppm) owns the independent process used for debugger attach coverage.
- [`integration_http_rpc_client.cppm`](integration_http_rpc_client.cppm) sends debugger requests through production HTTP dispatch and waits for breakpoint events.
- [`pdb_symbol_resolver.cppm`](pdb_symbol_resolver.cppm) resolves names from the checked-in PDB fixture for integration assertions.

## Backend service scenarios

Each scenario module imports the shared fixture and keeps its GoogleTest cases grouped by the runtime contract they cover.

In-process backend fixtures resolve SQLite settings from the test process and pass them to `BackendService`, because these cases bypass the production executable's startup configuration. Set `RECODE_SQLITE_RAM_MODE=1` on the `build.bat rpc --test` process to run project-backed RPC cases with the same full in-memory projection mode used by the backend executable.

- [`backend_service_project_tests.cppm`](backend_service_project_tests.cppm) covers readiness, project creation/close, lifecycle errors, GZF migration and global declaration deduplication, event history, closed-project snapshots, and migrated native cast aliases resolved from direct callee signatures.
- [`backend_service_analysis_tests.cppm`](backend_service_analysis_tests.cppm) covers analyzer catalog execution and PDB-backed function/global symbol resolution.
- [`backend_service_report_tests.cppm`](backend_service_report_tests.cppm) covers generated reports for imported wrappers, PDB method namespaces, and named exports.
- [`backend_service_query_tests.cppm`](backend_service_query_tests.cppm) covers function/decompiler facts, CFG, High P-Code, opcode names, and listing queries.
- [`backend_service_source_map_tests.cppm`](backend_service_source_map_tests.cppm) covers generated source maps, source breakpoints, markers, and settings.
- [`backend_service_source_mutation_tests.cppm`](backend_service_source_mutation_tests.cppm) covers generated parameter/local edits, source identity, call mappings, and global rename propagation.
- [`backend_service_type_model_tests.cppm`](backend_service_type_model_tests.cppm) covers type CRUD, layout validation, bit fields, and generated ABI compilation.
- [`backend_service_source_file_tests.cppm`](backend_service_source_file_tests.cppm) covers generic file ownership and lookup, mixed type/global headers, path safety, and compiler-ABI sizing for imported wchar arrays.
- [`backend_service_source_artifact_tests.cppm`](backend_service_source_artifact_tests.cppm) covers generated headers, runtime-patch artifacts, type dependencies, and primitive aliases.
- [`backend_service_type_edit_tests.cppm`](backend_service_type_edit_tests.cppm) covers prototype repair, imported pointer types, bit-field access, and analyzer fixture structures.
- [`backend_service_search_tests.cppm`](backend_service_search_tests.cppm) covers stable global-search categories, cursors, ordering, and validation.
- [`backend_service_transport_tests.cppm`](backend_service_transport_tests.cppm) covers framed notification dispatch and the production backend process wire contract.
- [`backend_service_runtime_patch_tests.cppm`](backend_service_runtime_patch_tests.cppm) covers process launch, runtime-patch loading, analyzer hooks, and attach injection.
- [`backend_service_debugger_tests.cppm`](backend_service_debugger_tests.cppm) covers concurrent debugger launch/attach, breakpoints, and line stepping.
- [`backend_service_trace_tests.cppm`](backend_service_trace_tests.cppm) covers recorded-trace replay inspection, continuation, and caller-boundary stepping.
- [`backend_service_pcode_snapshot_tests.cppm`](backend_service_pcode_snapshot_tests.cppm) creates trace-backed snapshots through RPC, verifies `filler_engine_a` execution and debugger adoption, preserves the analyzed PE decode for zero-filled `filler_engine_b` listing rows, and exercises both the call-bearing mutual-recursion path and the scaled-index `LEA` path in `scale`.
- [`backend_service_snapshot_tests.cppm`](../../../../services/test_snapshots/tests/integration/backend_service_snapshot_tests.cppm)
  covers fixture-backed snapshot capture and complete snapshot/schema output. Its source and goldens are owned by the
  test snapshot service; the parent RPC CMake target compiles it with these shared integration modules.

## Build configuration and fixtures

The parent [`../CMakeLists.txt`](../CMakeLists.txt) registers this source group in the single `recode_runtime_rpc_tests` executable. That target depends on the backend and debugger worker and links the RPC library, patch-test runtime, report-snapshot support, analyzer libraries, and GoogleTest. CMake stages PE/PDB, debugger, and optional TTD assets under the build tree; the source fixtures and their target wiring are documented in [`../fixtures/README.md`](../fixtures/README.md).

- Parent test package: [`../README.md`](../README.md).
- Parent RPC package and API: [`../../README.md`](../../README.md) and [`../../API.md`](../../API.md).
- Build entry point: [`../../../../build.bat`](../../../../build.bat).

Build the RPC test executable without running it from the repository root with `build.bat rpc`. Run its registered suite and patch SDK companion tests with `build.bat rpc --test`.
