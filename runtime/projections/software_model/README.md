# Software Model Projection

This package separates immutable project queries from event reduction while
keeping the event-backed rows and synchronization owned by the parent
[`SoftwareModelProjection`](../software_model_projection.cppm).

Function, type, and symbol reducers restore legacy or current event spellings into a canonical C++-safe `name` and keep `source_name` only as internal provenance. Query DTOs and ordinary search results consume the canonical value.

## Modules and navigation

- [`query.cppm`](query.cppm) implements the read-only `IProjectQuery` copy and
  range operations over a borrowed `QueryContext` for in-memory providers and
  fallback reads. It owns no canonical rows; every fallback method takes the
  projection's shared lock before accessing its values. SQLite-backed snapshots
  route entity pages and name searches through
  [`../../storage/sqlite_entity_query.cppm`](../../storage/sqlite_entity_query.cppm).
  Function candidate lookups use the entry/body interval indexes and retain
  stable entity identities; fallback containment reads are capped at 4,096
  matches.
- [`model_fingerprint.cppm`](model_fingerprint.cppm) creates bounded,
  versioned content tokens for exact function-entry and instruction-address
  rows, including absent rows, plus complete function, instruction, data-object,
  symbol, memory-region, data-type, and generic generated-source file collections. It consumes
  identity-ordered 64-row pages from the pinned query, verifies page identity,
  offsets, totals, row variant, exact page length, and cross-page identity order,
  then hashes every query-visible field. Duplicate/empty identities, more than
  4,096 rows, rows over 256 KiB, or collections over 16 MiB fail closed without
  first copying an entire collection.
- The same provider and fingerprint module support normalized inclusive
  instruction ranges and exact `references_from` source addresses. The query
  context retains no reference rows. [`../../storage/sqlite_reference_query.cppm`](../../storage/sqlite_reference_query.cppm)
  uses composite SQLite indexes in both address directions and provides bounded
  pages; Listing ranges fetch up to 512 target pages with one windowed query.
  `IProjectQuery` exposes checked full and paged reads, plus a target batch
  operation, so storage errors do not silently become empty XREFs. Reference
  fingerprints use stable 64-row pages, cap each logical read at 4,096 rows and
  16 MiB, validate every returned row's scope and ordering/identity, and include
  the exact query key in the token. Listing events materialize direct call/jump
  references into the same table as analyzer data/scalar references, while
  ordinary sequential flow stays implicit unless a user explicitly records a
  fallthrough relation. Live reference reads use a short read-only transaction
  separate from the projection writer. Pinned project snapshots hold an SQLite
  read transaction whose checkpoint matches the captured software-model revision.
  The project query also exposes cancellation-aware lazy listing pages, reverse
  traversal, exact address-space range pages, and overlapping point lookup.
  [`../../storage/sqlite_listing_query.cppm`](../../storage/sqlite_listing_query.cppm)
  reads the active schema-versioned chunk manifest and retains at most one
  bounded scope group in its object cache. RPC consumers can use the matching
  candidate page/range/address methods without requesting a complete chunk
  expansion. Candidate identity and publication sequence remain visible so
  alternative decodes at one address are not collapsed.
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

`QueryContext` borrows a shared mutex, the current revision, and reducer-owned
non-reference maps for fallback providers. The caller must keep the projection
alive for the full query call. `SoftwareModelProjection` continues to own event
ordering, batch rollback, replay, and non-reference mutations; its reference
and indexed entity reads delegate to SQLite when that provider is available.
The parent projection's `pinned_snapshot()` captures the entity, reference, and
listing providers from one read transaction at the same checkpoint instead of
copying every entity map. Entity pages hydrate only selected event IDs through
the event store's batch-read API. Without a SQLite provider, the snapshot keeps
the existing value-owned fallback maps. Both source modules use the project's
`ReCode::Core` API and the C++ standard library; the package adds no external
dependency.

## Validation

Run `build.bat runtime --test` from the repository root after query or reducer
changes. The runtime suite checks event replay, idempotency, and projection
queries through the same API used by `ProjectSession`.
