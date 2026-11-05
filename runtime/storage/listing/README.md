# Compact Instruction Listing Scopes

This C++ module directory defines the deterministic object representation for analyzed instruction boundaries and
the current typed listing facts returned by bounded listing queries. A chunk pins the immutable source digest and
decoder fingerprint, records instruction boundaries and sparse facts, and retains each instruction's schema-2 typed
listing snapshot. Logical 16 KiB address scopes can be replaced independently, keeping dense scopes within bounded
cache admissions; the object store owns physical packing and 64 KiB independently decodable compression segments.
The active version-two chunk format does not convert version-one 256 KiB objects. Recreate a project from its primary
input to publish the current scope layout.

## Module navigation

- [`instruction_chunk.cppm`](instruction_chunk.cppm) defines the version-two wire format, canonical ordering,
  context intervals, sparse masks and typed listing snapshot extensions, checked parsing, deterministic
  serialization, and point, range, overlap, and same-scope replacement queries.
- [`instruction_chunk_directory.cppm`](instruction_chunk_directory.cppm) defines the immutable aligned
  scope-to-object map, overlap scope selection, atomic scope replacement, and partial scope repair. Durable manifest
  serialization and publication live in the project storage layer.
- [`instruction_chunk_publisher.cppm`](instruction_chunk_publisher.cppm) converts one bounded typed listing scope to
  the deterministic chunk format, publishes and verifies its immutable object before returning the event, and
  validates object/event/header identity during replay. Each record carries the exact schema-2 typed listing facts
  used by current instruction queries; decoder-derived p-code operations remain derived from pinned input and decoder
  identity.
- [`../objects/`](../objects/README.md) provides physical immutable object packs, checksums, bounded reads, and
  raw/LZ4/Zstandard codec implementations used by serialized chunks.
- [`../../tests/instruction_chunk_tests.cppm`](../../tests/instruction_chunk_tests.cppm) covers empty, singleton,
  maximum-capacity, 64-bit address, unique-address, context, mask, extension, cross-scope, deterministic wire,
  malformed input, replacement, partial repair, and real-PE decoder-oracle behavior.
- [`../../../tests/storage_scaling/instruction_chunk_benchmark.cpp`](../../../tests/storage_scaling/instruction_chunk_benchmark.cpp)
  compares delta/fixed-width and AoS/SoA record layouts and complete chunk object packs on synthetic and real PE data.

## Wire and behavior boundaries

Version two uses canonical little-endian fixed fields, minimal unsigned LEB128 deltas and lengths, a sorted string
dictionary, scope-owner context intervals, tagged optional/required extensions, and a SHA-256 trailer. The
record limit is 16,384 entries, matching the maximum number of one-byte instruction starts in one 16 KiB scope;
context values are bounded at 100,000 per chunk, dictionary and expanded owned text each have a 16 MiB limit, and
each instruction length is bounded at 1 MiB. A record belongs to the scope containing its start and may extend past
that scope's end. Directory overlap selection looks back by the maximum instruction length before selecting scopes.

The logical chunk retains full 64-bit offsets, exactly one instruction per start address, producer provenance,
non-default masks, processor context intervals, and tagged operand/flow/user-edit payloads. Creation and deserialization
reject duplicate starts and alternative-decode metadata. Its
required `listing_projection_snapshot` extension stores the current schema-2 instruction projection, including
architecture, typed operands, address/register/scalar details, masks, objects, and direct or indirect flow targets.
P-code operation records are decoder-derived and are not duplicated in the snapshot. Producer input digests and
versioned decoder fingerprints identify the exact decoder context for any derived facts. The real-PE parity fixture
combines the SLA content digest with versioned PE-mapping and ReCode decoder adapter tokens; producers must bump
those tokens when mapping or output semantics change. The object pack's segment index carries compressed and
uncompressed physical lengths and per-segment checks; the chunk carries canonical uncompressed length and a
whole-payload checksum. Unknown required extensions and unsupported major versions fail closed; unknown optional
extensions remain round-trippable.

The directory currently models the logical map in memory. Project persistence uses producer-scoped publication and
replay through the immutable object store; the directory itself does not persist a separate manifest envelope.
`ListingChunkPublished` replaces records owned by the event's producer, scope identity, and address scope.
`ListingStateChanged` updates the current address-level instruction projection and direct-flow references. Active
chunks are ordered by address; if two active publications claim the same start, the query fails with an integrity
error instead of selecting or resolving one. The listing cursor therefore needs only an address.

User edits live in the runtime projection's sparse `listing_instruction_overlays` table rather than rewriting chunk
objects. Reads apply ordered replacement, undefinition, mask, context, and history-toggle events to only the loaded
scope. Alternative instruction creation is unsupported. Each edit is fenced by the active base publication, and an
undo restores the instruction from the immutable chunk. See
[`../EVENTS_AND_SQLITE_PROJECTION.md`](../EVENTS_AND_SQLITE_PROJECTION.md#56-instructionoverridechanged) for the
durable event and conflict rules.

## Build, dependencies, and tests

The parent runtime module [`../CMakeLists.txt`](../CMakeLists.txt) registers these modules in `ReCode::Runtime`. The
chunk uses `ReCode::Core` for address/context values and SHA-256 plus `ReCode::Observability` for operation-level
telemetry. The directory and publisher compose the chunk contract with the [`../objects/`](../objects/README.md)
module and its vcpkg-managed object-store dependencies. The module has no child directories.

The runtime test target and its CTest entry are declared in [`../../tests/CMakeLists.txt`](../../tests/CMakeLists.txt).
Run a selected listing test with the repository wrapper and a GoogleTest filter, for example:

```powershell
..\..\..\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.SparseInstructionOverlaysComposeAndReplayWithoutRewritingChunks
```

The T07 standalone layout and physical codec benchmark target is declared in
[`../../../tests/storage_scaling/CMakeLists.txt`](../../../tests/storage_scaling/CMakeLists.txt) and selected by
[`../../../build.bat`](../../../build.bat) with `build.bat storage_scaling`. See the benchmark's
[`README.md`](../../../tests/storage_scaling/README.md) for commands and measurement limits.

Parent navigation: [`../README.md`](../README.md) documents the wider runtime storage hierarchy.
