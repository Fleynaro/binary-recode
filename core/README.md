# Core

Portable native graph payloads are defined by [high_pcode_graph.cppm](domain/high_pcode_graph.cppm). It uses the already vcpkg-managed nlohmann-json package alongside OpenSSL, and its High CFG/SSA DFG codecs and owner-bound graph records are covered by [high_pcode_graph_tests.cppm](tests/high_pcode_graph_tests.cppm).

The DFG adds versioned ABI evidence overlays: convention-slot observations can map to exact same-instruction High input uses, and raw CALL/CALLIND targets can map to matching High target operand zero by exact storage overlap. These are candidate associations only; they retain ambiguity, do not resolve target values to function identities, and represent unmatched or budget-limited results as inconclusive. The payload codecs validate each overlay against its raw source rows and High operation/value identities.

`core` is the stable vocabulary and contract layer for the autonomous C++23 implementation.

- [`core.cppm`](core.cppm) exports [`domain`](domain/README.md), [`contracts`](contracts/README.md), and [`events`](events/README.md).
- [`domain`](domain/README.md) contains immutable address-aware values, decoded instructions, p-code, functions, hypotheses, symbols, references, types, artifacts, structured results, runtime-library load values, and the logical [`OperationId`](domain/identifiers.cppm).
- [`contracts`](contracts/README.md) contains passive providers, active services, operation/task values, commands, persistence, projections, bus interfaces, and the portable live-session runtime-library loader; [`OperationContext`](contracts/operation.cppm) carries logical operation identity independently of distributed trace IDs.
- [`events`](events/README.md) contains persistent event envelopes and typed draft helpers.
- Debugger concepts are defined by [`domain/debugger.cppm`](domain/debugger.cppm) and [`contracts/debugger.cppm`](contracts/debugger.cppm); concrete implementations remain under [`../services/debugger`](../services/debugger/README.md).

Core has no SQLite, project lifecycle, worker pool, native Ghidra engine, analyzer implementation, GUI, or language binding dependency. It uses the vcpkg-managed OpenSSL Crypto library only for the standard SHA-256 digest used by stable hypothesis identities; CMake declares and links that dependency in [`CMakeLists.txt`](CMakeLists.txt), and the package is listed in [`vcpkg.json`](../vcpkg.json). Original behavior references remain next to the values that replace the corresponding Java/native contracts.

## Data Types

[`domain/data_type.cppm`](domain/data_type.cppm) is the canonical immutable
descriptor graph for structures, unions, enums, typedefs, arrays, pointers,
primitives, and function-signature types. Child IDs remain stable when rows
are renamed or reordered. [`events/type_events.cppm`](events/type_events.cppm)
serializes complete snapshots and generated-file bindings for replay, while
[`contracts/project_query.cppm`](contracts/project_query.cppm) exposes the
projected type/file queries consumed by the native RPC source generator. It
also names the independently migrated semantic kinds and their current legacy
or hypothesis authority so compatibility consumers can observe explicit cuts.

Focused codec coverage is in
[`tests/data_type_tests.cppm`](tests/data_type_tests.cppm), registered by
[`tests/CMakeLists.txt`](tests/CMakeLists.txt). The Ghidra behavior mapping is
documented in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).

The portable memory layer is documented in [`domain/README.md`](domain/README.md). It derives graph-scoped affine addresses and byte-width access-site rows from exact High P-Code DFGs, plus bounded same-block reaching-write evidence. It does not yet infer cross-block memory state, general aliasing, field types, or memory-derived semantic tags.
