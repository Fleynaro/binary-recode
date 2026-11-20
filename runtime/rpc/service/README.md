# RPC Service Internals

This package contains the endpoint collaborators and service-owned values
composed by [`../backend_service.cppm`](../backend_service.cppm). Function, listing,
type, project, search, analyzer, project event-history, snapshot-target,
trace-recorder, trace-test snapshot, and durable task-queue endpoints receive narrow snapshots and callbacks; the composition
root retains project/session ownership and the request lock. Generated-source
algorithms live in the `source/` child package.

## Navigation

- [`events.cppm`](events.cppm) validates full-history search, exact event-kind/source/target/time and explicit
  operation filters, snapshot-bound keyset pages, complete-history facets, and selected-event inspector reads.
  Opaque IDs and canonical payload bytes stay in the selected detail response; list rows carry readable titles.
  Unknown payload formats use an explicit opaque/Base64 inspector representation instead of being mislabeled as text.
- [`backend_state.cppm`](backend_state.cppm) defines the project, query, listing,
  and source-state values still owned by `BackendService`; focused services borrow
  these explicit state bundles while the composition root retains lifecycle locks.
- [`backend_source_rpc.cppm`](backend_source_rpc.cppm) adapts those state bundles to
  generated tree publication, explicit task-queue admission, source maps/resolution,
  mutation callbacks, and type endpoints. The persistent adapter owns no project
  resources and keeps its worker callbacks valid for the backend lifetime.
- [`analysis.cppm`](analysis.cppm) owns the built-in analyzer catalog, option
  validation, and analysis response mapping; it invokes project work through a
  narrow callback supplied by the backend composition root.
- [`functions.cppm`](functions.cppm) owns function metadata and prototype
  endpoints, prototype search and assignment, address resolution, CFG and
  instruction queries, decompiler and High P-Code responses. Project mutation,
  generated-artifact retrieval, and source refresh cross narrow callbacks; the
  project facade and source overlays remain owned by `BackendService`. Its
  function and CFG reads use one retained project snapshot.
- [`search.cppm`](search.cppm) owns deterministic global search and paging, marker
  and live-watchpoint deletion, direct function dependencies, and generated-source
  symbol references. It borrows canonical query snapshots and uses narrow callbacks
  for source maps, generated artifacts, marker synchronization, and debugger
  watchpoints. Type text search uses the SQLite trigram index for longer terms and
  the persisted name/namespace prefix indexes for one- and two-character queries.
  The native picker calls the same `search/global` endpoint with `typePicker: true`
  and receives a single page capped at 30 type rows, so opening or filtering the
  picker never loads the complete type catalog.
- [`task_queue.cppm`](task_queue.cppm) exposes compact task-lane counts and keyset task-history pages without importing
  decompilation-index types or coverage state.
- [`decompilation_index.cppm`](decompilation_index.cppm) owns `function/dependents` and `source/dependents`, including stable-ID and exact current-name resolution for namespaces, functions, types, and globals, include-path parsing,
  bounded reverse-index paging, and the explicit coverage evidence needed to distinguish an incomplete empty page.
- [`listing.cppm`](listing.cppm) owns listing row projection and range/edge
  queries, bookmarks, breakpoint presentation, and settings. Its listing-info
  response also exposes the complete compact PE section catalog so callers can
  identify section ownership without paging through the instruction stream. It
  borrows the canonical snapshots and marker/settings state; live debugger
  breakpoint synchronization is a callback into the backend composition root.
- [`project.cppm`](project.cppm) owns project status/workspace DTO mapping and
  create, close, and initialization endpoint orchestration. It accepts current
  snapshots and narrow lifecycle callbacks; project resource ownership remains
  with `BackendService`.
- [`runtime_patch.cppm`](runtime_patch.cppm) owns editable runtime-patch source
  and snapshot-test adapter creation. It receives analyzed function identity
  and exact source-map references from `BackendService`, installs SDK assets from the backend's own source
  checkout into the active project, prepares the shared Patch SDK CMake project
  and read-only materialized-source `.exe` build, preserves existing user-owned
  files, and applies SDK aliases only to the mapped source ranges for in-image
  callees and globals. The composition root extracts one marked function member
  from grouped `.cpp`/`.h` files before it calls this service. It reports bounded
  failure-stage labels to the RPC handler for correlated diagnostics without
  adding paths or source payloads to telemetry.
- [`snapshot_targets.cppm`](snapshot_targets.cppm) owns RPC-local bounded ABI
  facts, identity-matched PDB recovery, allowlisted Kernel32 import signatures,
  and trace module-entry resolution used by snapshot schema preparation. These
  facts remain outside core contracts because they only support the runtime RPC
  snapshot flow.
- [`trace_recording_rpc.cppm`](trace_recording_rpc.cppm) maps the portable trace
  recording coordinator into request validation and the stable provider, target,
  process, and session lifecycle DTOs. The backend keeps recorder and project
  ownership and supplies a request-scoped copy of the project identity.
- [pcode_snapshot_rpc.cppm](pcode_snapshot_rpc.cppm) validates snapshot and linked schema files, reconstructs guest state and ordered child-call hooks, maps original instruction bytes for the selected function into VM memory, runs the oracle comparison, and supplies an already-created VM debug session to the shared registry.
- [`trace_test_snapshot_rpc.cppm`](trace_test_snapshot_rpc.cppm) owns generated-test
  snapshot request orchestration, ABI-backed High-Pcode schema preparation, custom
  schema validation, and TTD replay outcomes. It borrows the project facade,
  canonical function/instruction indexes, and trace-path validator only while the
  backend holds the serialized request and state locks.
- [`types.cppm`](types.cppm) owns type and generated-file DTOs, descriptor
  validation, CRUD, impact queries, member rebinding, and source-mutation
  responses. It commits canonical changes through `ProjectFacade` and asks the
  backend for type display names, durable timestamps, and the refreshed source
  tree through narrow callbacks. Recovered type names are accepted as source
  spellings, normalized before persistence, and returned only in their
  C++-identifier-safe form; the original remains internal event provenance.
- [`listing_row.cppm`](listing_row.cppm) defines the complete `ListingRow`
  value and its shared address projection over borrowed function, instruction,
  symbol, and bounded PE memory-region snapshots. Rows keep narrow indexes, so
  adding a small set of segment headers does not embed region strings in every
  listing record. Listing pages reconcile data and padding row categories with
  the pinned SQLite memory-region query before resolving analyzer data objects,
  so stale in-memory permissions cannot turn executable fill bytes into typed
  data rows.
- [`source/`](source/README.md) contains stateless generated-source support;
  its type renderer depends on core descriptors and a borrowed resolver, while
  its repository owns the process-local generated artifact cache.
- Parent package: [`runtime/rpc`](../README.md).
- Parent module list: [`runtime/rpc/CMakeLists.txt`](../CMakeLists.txt).
- Owning tests: [`runtime/rpc/tests`](../tests/README.md), including listing
  behavior in [`backend_service_integration_tests.cppm`](../tests/integration/backend_service_integration_tests.cppm).

## Ownership and dependencies

`ListingRow` is a non-owning index value. Its indexes are valid only while the
snapshot vectors owned by the composing `BackendService` remain unchanged; the
existing request lock protects the row and those vectors together. Endpoint
contexts borrow those vectors and process-local overlays only for the current
serialized request. PE region headers share the same address-sorted logical
stream as function, instruction, and data rows; TTD trace ranges are not part of
that image-region catalog. The function, listing, type, and search services do not own the project facade,
debugger registry, or generated-source repository. Source
algorithms live under `source/`; the backend adapts those resources to narrow
callbacks.

## Build and tests

The module is registered in the RPC CMake module file set. Use
`build.bat rpc --test` from the repository root to compile the RPC target and
run its contract and integration tests. The real-backend integration fixture
covers function, listing, type, and search endpoint behavior; isolated project endpoint
contracts live in [`tests/project_endpoint_tests.cppm`](../tests/unit/project_endpoint_tests.cppm).
