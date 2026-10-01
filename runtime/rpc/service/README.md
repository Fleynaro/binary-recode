# RPC Service Internals

This package contains cohesive service-owned values and, as extraction
continues, endpoint collaborators for the RPC composition root in
[`../backend_service.cppm`](../backend_service.cppm). Its extracted values are
`ListingRow`, which stores indexes into the canonical function, instruction,
and symbol snapshots held by `BackendService`. Project lifecycle and analyzer
endpoints use narrow snapshot/callback contexts; generated-source algorithms
live in the `source/` child package.

## Navigation

- [`analysis.cppm`](analysis.cppm) owns the built-in analyzer catalog, option
  validation, and analysis response mapping; it invokes project work through a
  narrow callback supplied by the backend composition root.
- [`project.cppm`](project.cppm) owns project status/workspace DTO mapping and
  create, close, and initialization endpoint orchestration. It accepts current
  snapshots and narrow lifecycle callbacks; project resource ownership remains
  with `BackendService`.
- [`listing_row.cppm`](listing_row.cppm) defines the complete `ListingRow` value.
- [`source/`](source/README.md) contains stateless generated-source support;
  its type renderer depends on core descriptors and a borrowed resolver, while
  its repository owns the process-local generated artifact cache.
- Parent package: [`runtime/rpc`](../README.md).
- Parent module list: [`runtime/rpc/CMakeLists.txt`](../CMakeLists.txt).
- Owning tests: [`runtime/rpc/tests`](../tests/README.md), including listing
  behavior in [`backend_service_integration_tests.cppm`](../tests/backend_service_integration_tests.cppm).

## Ownership and dependencies

`ListingRow` is a non-owning index value. Its indexes are valid only while the
snapshot vectors owned by the composing `BackendService` remain unchanged; the
existing request lock protects the row and those vectors together. The module
depends only on the C++ standard library and imports no RPC JSON or project
facade types. Source algorithms live under `source/`; the backend adapts its
current project state to narrow value/callback interfaces.

## Build and tests

The module is registered in the RPC CMake module file set. Use
`build.bat rpc --test` from the repository root to compile the RPC target and
run its contract and integration tests, including the isolated project endpoint
contracts in [`tests/project_endpoint_tests.cppm`](../tests/project_endpoint_tests.cppm).
