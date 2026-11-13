# Core

`core` is ReCode's portable C++23 vocabulary and contract layer. It provides immutable binary-analysis values, project interfaces, event envelopes, and typed payloads without depending on SQLite, worker pools, GUI frameworks, or native analysis services.

- [`core.cppm`](core.cppm) exports the public domain, contract, and event modules.
- [`domain/README.md`](domain/README.md) describes addresses, functions, references, decompilation results, and types.
- [`contracts/README.md`](contracts/README.md) describes providers, services, project queries, commands, and projections.
- [`events/README.md`](events/README.md) describes the durable event envelope and typed state-change factories.
- [`domain/debugger.cppm`](domain/debugger.cppm) and [`contracts/debugger.cppm`](contracts/debugger.cppm) define the portable debugger model; implementations live under [`../services/debugger`](../services/debugger/README.md).

Core uses vcpkg-managed OpenSSL Crypto for stable SHA-256 identities and nlohmann-json for bounded canonical payloads. Dependencies and targets are declared in [`CMakeLists.txt`](CMakeLists.txt) and [`../vcpkg.json`](../vcpkg.json).

Canonical data-type descriptors are defined by [`domain/data_type.cppm`](domain/data_type.cppm). Native decompilation output stays in [`domain/decompilation.cppm`](domain/decompilation.cppm), separate from persisted function, reference, and type state.

Structure fields are canonicalized before persistence by [`resolve_data_type_field_names`](domain/data_type.cppm): the first ordinal occurrence keeps its name and later duplicates receive `_`, `_2`, `_3`, and later suffixes, skipping spellings already in use. [`events/type_events.cppm`](events/type_events.cppm) applies this rule at the `TypeStateChanged` event boundary so direct type-event producers persist the same invariant as project upserts and GZF migration. Source materialization consumes those persisted names.

Focused tests are registered by [`tests/CMakeLists.txt`](tests/CMakeLists.txt) and described in [`tests/README.md`](tests/README.md). The C++ modules use the project build workflow in [`../build.bat`](../build.bat).
