# Immutable Object Packs

This module hierarchy stores large domain objects independently from the append-only event log. Content identity is
the SHA-256 digest of canonical uncompressed bytes; a caller keeps its logical `ArtifactId`, producer, or scope in a
separate manifest. The object namespace and schema version identify the payload format, and the codec describes only
how bounded plaintext segments are represented on disk.

## Module navigation

- [`object_identity.cppm`](object_identity.cppm) defines `ObjectId` as a strongly typed content digest, distinct from
  `core::ArtifactId` and every project/entity scope identifier.
- [`object_store.cppm`](object_store.cppm) owns the versioned pack format, stream writer, atomic content-addressed
  publication, checked range reads, existence inspection, full verification, telemetry, and raw/LZ4/Zstandard block
  codecs. Header and index checksums protect structure, each plaintext segment has a CRC-32, and full verification
  recomputes SHA-256 across the streamed canonical bytes. The format serializes explicit little-endian fields rather
  than C++ object layouts.
- [`../README.md`](../README.md) documents the parent storage modules and the boundary between these packs and the
  retained event-payload store. [`../../event_store/event_codec.cppm`](../../event_store/event_codec.cppm) uses the
  active `EVT2` descriptor for event payloads kept outside their frame.

The current on-disk format is `REOBJPK1`, format version 1.0, with codec revision 1. Current project namespaces use
`instruction-chunk` payload schema 1 and `binary-input` payload schema 1. Unsupported pack versions fail; they are not
decoded or converted. A pack carries a validated namespace, positive payload schema version, codec ID/version, bounded segment size, uncompressed length, segment index, canonical SHA-256, header
CRC-32, index CRC-32, and per-segment plaintext CRC-32. Object paths are namespace/version scoped and digest-sharded.
Raw storage is the default; LZ4 and Zstandard are optional benchmarked codecs. `read_range` decodes only intersecting
segments and validates their CRCs; a full-range read also computes the whole-object digest during that same segment
pass, while `verify` scans every segment and checks the same identity without returning the payload. Callers that need
the complete bytes therefore avoid a redundant verification pass. After a successful full-range read, each store may
retain the verified plaintext in a 32 MiB local LRU. Admission is also charged to the shared process listing-chunk
cache budget (with sequential scans leaving its interactive reserve available); a hit checks the immutable pack's
length and write time, and a changed stamp falls back to disk validation. The local cap is independent of project size,
and process-wide leases bound aggregate retained bytes across multiple stores. Both object length and range allocations
have explicit limits. Atomic rename publishes only a completely written and verified pack. Stream flush and rename
are not a device power-loss guarantee.

The general object-store API does not discover reachability or run autonomous garbage collection. Runtime analysis
has a deliberately narrower catalog-coordinated path for retired Global DFG function-body and graph-page packs; it
deletes only objects whose generation, staging writer, shared references, active reader pins and grace period have
been checked by the analysis catalog. A crash after a pack is published but before its catalog reference commits can
still leave an unreferenced immutable orphan: bounded orphan discovery and reconciliation are not implemented. The
`event-blobs/` directory stores raw retained event payload bytes; event replay still uses
[`../retained_blob_store.cppm`](../retained_blob_store.cppm) and keeps that payload role separate from domain packs.

The opt-in benchmark in [`../../../tests/storage_scaling/README.md`](../../../tests/storage_scaling/README.md) compares
SQLite BLOB table pages with the filesystem-allocated bytes of equivalent raw object packs. A 64-sample sweep through
64 KiB and a 4-sample sweep at 1 MiB and 4 MiB recommended keeping domain payloads through 1 MiB inline when both
layouts are available; at 4 MiB the raw packs used fewer allocated bytes. This measured crossover depends on filesystem
allocation units and SQLite page size. It is guidance for a caller's layout choice, not an enforcement inside
`ObjectStore`; event payloads continue to use their active retained-byte references. The store exposes
`erase_reclaimed_analysis_object` as a deliberately narrow physical-GC primitive for the two Global DFG namespaces.
It deletes one complete content-addressed `.objpack` and invalidates that store's bounded read caches. It does not
discover reachability or protect readers by itself: the analysis catalog first commits a durable retirement fence and
proves that no active/staged/pinned generation references the object while holding its exclusion barrier through
deletion. PSM snapshots have their own snapshot-store deletion journal. This catalog-managed cleanup does not collect
generic binary-input packs or retained event blobs and does not reconcile unreferenced objects left by interrupted
publication.

## Build, dependencies, and tests

The parent runtime module source list is [`../../CMakeLists.txt`](../../CMakeLists.txt). It links vetted vcpkg
dependencies for [`lz4`](../../../vcpkg.json), `zstd`, zlib, and OpenSSL Crypto; the latter is already part of the
shared core dependency set. The project uses [`../../../build.bat`](../../../build.bat) with CMake, Ninja, and MSVC.
The adjacent runtime tests in [`../../tests/object_store_runtime_tests.cppm`](../../tests/object_store_runtime_tests.cppm)
cover deduplication, codecs, missing/corrupt/schema-mismatched objects, bounded decompression, partial writes,
cross-segment reads, analysis-pack reclamation/cache invalidation, concurrent publication, and retained event-payload
readability. Their target is declared in
[`../../tests/CMakeLists.txt`](../../tests/CMakeLists.txt) and runs with `build.bat runtime --test`.

The separate benchmark is documented in
[`../../../tests/storage_scaling/README.md`](../../../tests/storage_scaling/README.md) and uses the existing
`recode_storage_scale_benchmark` target. The benchmark is opt-in and is not registered with CTest.
