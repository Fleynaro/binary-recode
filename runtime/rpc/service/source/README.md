# Generated Source Support

This package contains values and collaborators shared by generated-source
production and source-map consumers. `GeneratedSourceRepository` owns the
process-local function-artifact cache, its derived global-symbol snapshot,
stable function-path rules, temporary-file publication, permission restoration,
and generated-root cleanup. Artifact construction, source-tree reconciliation,
naming overlays, and source-map algorithms are being moved behind this seam in
follow-up extraction steps.

## Navigation

- [`type_rendering.cppm`](type_rendering.cppm) maps canonical type kinds to
  frontend spellings and renders pointer/array names and C++ declarators through
  a caller-provided type lookup.
- [`generated_global_symbol.cppm`](generated_global_symbol.cppm) and
  [`generated_function_artifact.cppm`](generated_function_artifact.cppm) hold
  stable source and mapping snapshots used by tree, map, and symbol-resolution
  views.
- [`generated_source_repository.cppm`](generated_source_repository.cppm) owns
  cached artifacts, derived global-symbol snapshots, stable function source
  paths, generated-file write and permission helpers, and generated-root
  cleanup. Calls are serialized by the composing RPC service, and borrowed
  artifact references expire on cache invalidation.
- [`artifact_change_set.cppm`](artifact_change_set.cppm) owns changed, removed,
  and invalidated path values plus source/canonical revisions returned to RPC
  callers.
- Parent package: [`runtime/rpc/service`](../README.md).
- RPC build file set: [`runtime/rpc/CMakeLists.txt`](../../CMakeLists.txt).
- Backend composition and query adapter:
  [`runtime/rpc/backend_service.cppm`](../../backend_service.cppm).
- Type layout and generated-source integration tests:
  [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../../tests/backend_service_integration_tests.cppm).
- Direct protocol and algorithm tests:
  [`runtime/rpc/tests/rpc_tests.cppm`](../../tests/rpc_tests.cppm).

## Ownership and dependencies

`TypeRendering` is stateless. Its recursive operations borrow a resolver callback
for the duration of a call, retain no descriptors, and break cycles by stable
type identity. `GeneratedSourceRepository` stores immutable artifact values and
the derived global-symbol map, defines address-stable function file paths, owns
temporary-file publication and permission transitions, and removes the project
generated root on close. It does not query project state or produce source
text. The caller supplies function snapshots, stable cache keys, and generated
values while holding the existing backend request lock. Full file-tree
reconciliation and source construction remain in the backend until their query
callbacks and failure behavior can move together.

## Build and tests

The source modules are registered in the RPC CMake module file set. Run
`build.bat rpc --test` from the repository root to compile the modules with the
backend and run generated-layout, source-map, and cache-ownership coverage.
