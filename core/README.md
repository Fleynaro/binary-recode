# Core

`core` is the stable vocabulary and contract layer for the autonomous C++23 implementation.

- [`core.cppm`](core.cppm) exports [`domain`](domain/README.md), [`contracts`](contracts/README.md), and [`events`](events/README.md).
- [`domain`](domain/README.md) contains immutable address-aware values, decoded instructions, p-code, functions, symbols, references, types, artifacts, structured results, runtime-library load values, and the logical [`OperationId`](domain/identifiers.cppm).
- [`contracts`](contracts/README.md) contains passive providers, active services, operation/task values, commands, persistence, projections, bus interfaces, and the portable live-session runtime-library loader; [`OperationContext`](contracts/operation.cppm) carries logical operation identity independently of distributed trace IDs.
- [`events`](events/README.md) contains persistent event envelopes and typed draft helpers.
- Debugger concepts are defined by [`domain/debugger.cppm`](domain/debugger.cppm) and [`contracts/debugger.cppm`](contracts/debugger.cppm); concrete implementations remain under [`../services/debugger`](../services/debugger/README.md).

Core has no SQLite, project lifecycle, worker pool, native Ghidra engine, analyzer implementation, GUI, or language binding dependency. Original behavior references remain next to the values that replace the corresponding Java/native contracts.

## Data Types

[`domain/data_type.cppm`](domain/data_type.cppm) is the canonical immutable
descriptor graph for structures, unions, enums, typedefs, arrays, pointers,
primitives, and function-signature types. Child IDs remain stable when rows
are renamed or reordered. [`events/type_events.cppm`](events/type_events.cppm)
serializes complete snapshots and generated-file bindings for replay, while
[`contracts/project_query.cppm`](contracts/project_query.cppm) exposes the
projected type/file queries consumed by the native RPC source generator.

Focused codec coverage is in
[`tests/data_type_tests.cppm`](tests/data_type_tests.cppm), registered by
[`tests/CMakeLists.txt`](tests/CMakeLists.txt). The Ghidra behavior mapping is
documented in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
