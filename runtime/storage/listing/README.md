# Compact Instruction Listing Scopes

This C++ module directory defines a deterministic, versioned logical representation for analyzed instruction
boundaries. A chunk pins the immutable source and decoder identity needed to regenerate ordinary decoder output,
then retains only the boundaries and sparse facts that cannot be reconstructed from that dependency pair. The
logical 256 KiB address scopes can be replaced independently; the separate object store owns physical packing and
64 KiB independently decodable compression segments.

## Module navigation

- [`instruction_chunk.cppm`](instruction_chunk.cppm) defines the version-one wire format, canonical ordering,
  context intervals, sparse masks and extension facts, checked parsing, deterministic serialization, and point,
  range, overlap, and same-scope replacement queries.
- [`instruction_chunk_directory.cppm`](instruction_chunk_directory.cppm) defines the immutable aligned
  scope-to-object map, overlap scope selection, atomic scope replacement, and partial scope repair. Durable manifest
  serialization and publication are intentionally left to the later project persistence task.
- [`../objects/`](../objects/README.md) provides the physical immutable object packs, checksums, bounded reads, and
  raw/LZ4/Zstandard codec implementations used by serialized chunks.
- [`../../tests/instruction_chunk_tests.cppm`](../../tests/instruction_chunk_tests.cppm) covers empty, singleton,
  100,001-record, 64-bit address, candidate overlap, context, mask, extension, cross-scope, deterministic wire,
  malformed input, replacement, partial repair, and real-PE decoder-oracle behavior.
- [`../../../tests/storage_scaling/instruction_chunk_benchmark.cpp`](../../../tests/storage_scaling/instruction_chunk_benchmark.cpp)
  compares delta/fixed-width and AoS/SoA record layouts and complete chunk object packs on synthetic and real PE data.

## Wire and behavior boundaries

Version one uses canonical little-endian fixed fields, minimal unsigned LEB128 deltas and lengths, a sorted string
dictionary, candidate-specific context intervals, tagged optional/required extensions, and a SHA-256 trailer. The
record limit is 200,000 entries, context values are bounded at 100,000 per chunk, dictionary and expanded owned text
each have a 16 MiB limit, and each instruction length is bounded at 1 MiB, so instruction lengths do not rely on an
8-bit field. A record is owned by the scope containing its start and may extend past that scope's end. Directory
overlap selection looks back by the maximum instruction length before selecting scopes.

The logical chunk retains full 64-bit offsets, instruction existence and length, producer provenance, alternative
decode identity, non-default masks, processor context intervals, and tagged operand/flow/user override payloads.
Normal text, bytes, operands, and p-code are regenerated only when the source digest and decoder fingerprint still
match. The real-PE parity fixture combines the SLA content digest with versioned PE-mapping and ReCode decoder
adapter tokens; producers must bump those tokens when mapping or output semantics change. The object pack's segment
index carries compressed and uncompressed physical lengths and per-segment checks;
the chunk carries canonical uncompressed length and a whole-payload checksum. Unknown required extensions and
unsupported major versions fail closed; unknown optional extensions remain round-trippable.

The directory currently models the logical map in memory. It validates object namespace/schema and performs
all-or-nothing value replacement but does not persist a directory envelope or connect it to project event history;
those durable publication and replay contracts are later roadmap work.

## Build, dependencies, and tests

The parent runtime module [`../CMakeLists.txt`](../CMakeLists.txt) registers both modules in `ReCode::Runtime`. The
chunk uses `ReCode::Core` for address/context values and SHA-256 plus `ReCode::Observability` for operation-level
telemetry. The directory composes the chunk contract with the [`../objects/`](../objects/README.md) module and its
vcpkg-managed SQLite-independent object-store dependencies. The module has no child directories.

The runtime test target and its CTest entry are declared in [`../../tests/CMakeLists.txt`](../../tests/CMakeLists.txt).
Build and run the focused runtime checks with the repository wrapper:

```powershell
..\..\..\build.bat runtime --test
```

The T07 standalone layout and physical codec benchmark target is declared in
[`../../../tests/storage_scaling/CMakeLists.txt`](../../../tests/storage_scaling/CMakeLists.txt) and selected by
[`../../../build.bat`](../../../build.bat) with `build.bat storage_scaling`. See the benchmark's
[`README.md`](../../../tests/storage_scaling/README.md) for commands and measurement limits.

Parent navigation: [`../README.md`](../README.md) documents the wider runtime storage hierarchy.
