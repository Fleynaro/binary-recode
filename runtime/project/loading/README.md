# Project Loading

This package owns the primary binary load-to-seed algorithm used when a project
opens its configured artifact. It validates the PE through the service
interface, opens the immutable image, commits initial canonical facts, creates
the Sleigh decoder, deterministically seeds the entry point and exported
functions, commits decoded listing/function state, and returns the existing
`LoadSummary` shape.

## Navigation

- [`primary_binary_loader.cppm`](primary_binary_loader.cppm) implements the
  algorithm through borrowed project state, service handles, and commit/decode
  callbacks.
- Parent package: [`runtime/project`](../README.md).
- Project composition and serialized commit lane:
  [`project_session.cppm`](../project_session.cppm).
- Configuration and result values: [`project_config.cppm`](../project_config.cppm)
  and [`project_state.cppm`](../project_state.cppm).
- Parent CMake module file set: [`runtime/project/CMakeLists.txt`](../CMakeLists.txt).
- Focused lifecycle/load tests:
  [`runtime/project/tests/project_tests.cppm`](../tests/project_tests.cppm).
- Related services: [`services/pe_loader`](../../../services/pe_loader/README.md),
  [`services/sleigh`](../../../services/sleigh/README.md), and
  [`services/decompiler`](../../../services/decompiler/README.md).

## Ownership and invariants

`PrimaryBinaryLoader` is stateless. It borrows mutable lifecycle and service
handles for one call; `ProjectSession` retains their lifetime and holds its
existing mutation mutex across the complete load. Initial inputs and mapped
memory are committed before imported/exported symbols; decoder setup follows
that snapshot. Entry and executable export addresses are deduplicated before
bounded decode. Selected instruction snapshots are merged by address into one
scope-sized buffer and published as immutable objects followed by one durable
`ListingChunkPublished` event per populated scope. To keep decoded bodies out
of a binary-wide collection while preserving listing-before-function event
ordering, the loader decodes each bounded seed window once for listing chunks
and again for function snapshots. The loader compares the
published scope set with the prior Sleigh-owned set and records invalidations
for scopes omitted by the completed load. Function snapshots are committed in
batches of at most 128 events. The returned `LoadSummary` keeps the preferred
PE image base and optional entry-function identity unchanged.

When a Ghidra-imported project is reopened, the loader checks each PE region
through the projection's indexed `memory_region_at` query. An exact existing
mapping is reused when its mapping metadata and content digest match. When GZF represented one PE section as
adjacent imported fragments, the loader walks the bounded section range and
compares those object-backed bytes with the PE image in chunks of at most 64
KiB; it reuses a complete matching cover without publishing a broader
overlapping PE row. If an exact imported header region lacks only the loader's
header flag, the loader appends a content-versioned memory snapshot under its
existing entity ID and updates the same projection row. The payload-derived
idempotency key permits the changed fact while keeping retries stable. New PE
memory objects are written only when a new mapping event is needed. Reuse and
header-upgrade counts are recorded on the load span. Conflicting bytes,
permissions, incomplete coverage, and partial overlaps remain errors.
Focused regression coverage is in
[`runtime/tests/event_projection_runtime_tests.cppm`](../../tests/event_projection_runtime_tests.cppm)
and [`runtime/tests/project_model_runtime_tests.cppm`](../../tests/project_model_runtime_tests.cppm).

## Dependencies and validation

The module depends on core project values, the runtime worker/projection/telemetry
modules, and the existing PE, Sleigh, and decompiler service interfaces. It does
not import `ProjectSession`; callbacks keep commit and decode ownership with that
composition boundary. The module is in the existing project CMake target. Run
`build.bat project --test` from the repository root to compile it and exercise
project load, replay, and analysis behavior.
