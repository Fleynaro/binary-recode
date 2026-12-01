# Runtime RPC Unit Tests

This directory contains isolated RPC contract and helper tests that do not require the shared real-backend project fixture. Keeping these cases separate from endpoint integration scenarios makes parser, DTO, rendering, and policy behavior easier to find and review.

## Modules

### Protocol and value contracts

- [`debugger_json_tests.cppm`](debugger_json_tests.cppm) checks portable debugger DTO conversion and JSON Unicode, duplicate-key, numeric-boundary, and mutable-alias behavior.
- [`debugger_pcode_tests.cppm`](debugger_pcode_tests.cppm) checks debugger wire contracts and the native High P-Code simplifier.
- [`http_protocol_tests.cppm`](http_protocol_tests.cppm) checks HTTP framing headers, bearer-token comparison, method metadata, and common parameter validation.
- The method inventory assertion in http_protocol_tests.cppm includes both P-Code snapshot RPC methods so every direct dispatcher route remains represented in centralized metadata.
- [`json_tests.cppm`](json_tests.cppm) checks JSON conversion and error cases.
- [`project_endpoint_tests.cppm`](project_endpoint_tests.cppm) checks project status mapping and lifecycle callback validation without loading a PE fixture.
- [`transport_server_tests.cppm`](transport_server_tests.cppm) checks framed transport, request dispatch, write classifications, and correlated telemetry metadata.

### Rendering and generated artifacts

- [`function_listing_tests.cppm`](function_listing_tests.cppm) checks listing presentation and High P-Code CFG/phi identity through RPC projection.
- [`generated_function_artifact_tests.cppm`](generated_function_artifact_tests.cppm) checks declaration rendering, source mappings, native-name fallback, and function-report relationships.
- [`generated_source_repository_tests.cppm`](generated_source_repository_tests.cppm) checks source-mutation fields, artifact caching, stable paths, stale-file reconciliation, and filesystem diagnostics.
- [`runtime_patch_artifact_tests.cppm`](runtime_patch_artifact_tests.cppm) checks generated runtime-patch rewriting and read-only executable build metadata publication.
- The migrated [Source Materialization type rendering suite](../../../../services/source_materialization/tests/type_rendering_tests.cppm) checks recursive, namespaced, aggregate, and nested type rendering without loading the RPC test fixture.

### Policies and asynchronous behavior

- [`backend_source_rpc_architecture_tests.cppm`](backend_source_rpc_architecture_tests.cppm) guards the source endpoint partitions against direct SQLite/dependency-index access, generated-file writers, filesystem publication, and project-query calls that belong behind runtime providers.
- [`trace_recording_tests.cppm`](trace_recording_tests.cppm) checks recorder startup, stop, cancellation, timeout, and shutdown with a controlled asynchronous provider.

### Shared test support

- [`rpc_tests.cppm`](rpc_tests.cppm) is the shared test-only import boundary for production RPC interfaces used by the scenario modules.
- [`scoped_rpc_project.cppm`](scoped_rpc_project.cppm) provides an isolated temporary project lifecycle for source-artifact tests.
- [`runtime_patch_test_directory.cppm`](runtime_patch_test_directory.cppm) provides an isolated temporary runtime-patch directory for artifact tests.

## Integration with the parent target

The parent [`CMakeLists.txt`](../CMakeLists.txt) adds these modules to `recode_runtime_rpc_tests`. The tests use the production RPC library and GoogleTest through that target; the complete target also links the patch-test runtime, report-snapshot support, and analyzer libraries. The integration test group and native fixtures are documented in [`../integration/README.md`](../integration/README.md) and [`../fixtures/README.md`](../fixtures/README.md).

- Parent test package: [`../README.md`](../README.md).
- Parent RPC package: [`../../README.md`](../../README.md).
- Build entry point: [`../../../../build.bat`](../../../../build.bat).

Build without running tests from the repository root with `build.bat rpc`. To run the focused RPC test suite, use `build.bat rpc --test`.
