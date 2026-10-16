# Software Model Projection

This package separates immutable project queries from event reduction while
keeping the event-backed rows and synchronization owned by the parent
[`SoftwareModelProjection`](../software_model_projection.cppm).

## Modules and navigation

- [`query.cppm`](query.cppm) implements the read-only `IProjectQuery` copy and
  range operations over a borrowed `QueryContext`. It owns no canonical rows;
  every method takes the projection's shared lock before accessing its values.
- [`model_fingerprint.cppm`](model_fingerprint.cppm) creates bounded,
  versioned content tokens for exact function-entry and instruction-address
  rows, including absent rows, plus complete function, instruction, data-object,
  symbol, memory-region, data-type, and type-file collections. It consumes
  identity-ordered 64-row pages from the pinned query, verifies page identity,
  offsets, totals, row variant, exact page length, and cross-page identity order,
  then hashes every query-visible field. Duplicate/empty identities, more than
  4,096 rows, rows over 256 KiB, or collections over 16 MiB fail closed without
  first copying an entire collection.
- The same provider and fingerprint module support normalized inclusive
  instruction ranges and exact `references_from` source addresses. Reference
  reads use the parent [`../reference_index.cppm`](../reference_index.cppm),
  which indexes both source and target addresses and returns bounded pages in
  replay insertion order. `IProjectQuery` exposes full and paged reads in both
  directions so consumers can avoid copying high-fan-in destinations.
  Fingerprints use the source index instead of scanning unrelated rows. They use
  stable 64-row pages, cap each logical read at 4,096 rows and 16 MiB, validate
  every returned row's scope and ordering/identity, and include the exact query
  key in the token. Instruction-range membership/content and unrelated-address
  isolation have end-to-end projection tests. Listing events now materialize
  direct call/jump reference rows deterministically while leaving ordinary
  sequential flow implicit in instruction order. Edits change populated source
  fingerprints and replay reconstructs the same token; independently owned
  references at the same source remain intact.
  Complete promoted legacy profiles also commit one scoped replacement event
  for analyzer-discovered data/scalar/stack/external references. Its producer
  fingerprint binds the loaded PE/Sleigh inputs and effective complete profile;
  an empty complete output clears only that producer/resource scope, while
  selected partial profiles cannot retire prior rows. The query-visible access
  direction participates in fingerprints. Analyzer reference event schema v2
  also retains source class, target location subtype, offset, shift, and register
  or external location name; schema v1 rows continue to replay with inferred
  legacy defaults. Native scheduler-owned reference producers remain future
  work.
- Parent projection package: [`../README.md`](../README.md).
- Parent runtime build and C++ module file set:
  [`../../CMakeLists.txt`](../../CMakeLists.txt).
- Owning runtime tests:
  [`../../tests/runtime_tests.cppm`](../../tests/runtime_tests.cppm) and
  [`../../project/tests/software_model_reference_tests.cppm`](../../project/tests/software_model_reference_tests.cppm), with
  event replay coverage and populated reference-query assertions.
- Event definitions and serialized payload decoding:
  [`../../../core/events/`](../../../core/events/) and
  [`../../../runtime/event_store/event_codec.cppm`](../../event_store/event_codec.cppm).
- Build workflow: [`../../../build.bat`](../../../build.bat), using its
  `runtime` mode for this module and its tests.

## Ownership and dependencies

`QueryContext` borrows a shared mutex, the current revision, reducer-owned maps,
and the current `ReferenceIndex`. The caller must keep the projection alive for
the full query call. `SoftwareModelProjection` continues to own event ordering,
batch rollback, replay, and every mutation; the query module only returns
immutable copies. The parent projection's `pinned_snapshot()` copies all
query-visible rows and an independent analysis revision under one
shared lock. The returned interface therefore stays at one revision across
multiple reads even while the live projection accepts later commits. Both
source modules use the project's `ReCode::Core` API and the C++ standard
library; the package adds no external dependency.

## Validation

Run `build.bat runtime --test` from the repository root after query or reducer
changes. The runtime suite checks event replay, idempotency, and projection
queries through the same API used by `ProjectSession`.
