# Core

`core` is the portable C++23 vocabulary and contract layer for ReCode. It provides immutable analysis values, project
interfaces, event envelopes, and typed payloads without depending on SQLite, worker pools, GUI frameworks, or native
analysis services.

- [`core.cppm`](core.cppm) exports the public domain, contract, and event modules.
- [`domain/README.md`](domain/README.md) describes addresses, functions, native decompilation results, hypotheses,
  and types.
- [`contracts/README.md`](contracts/README.md) describes providers, services, project queries, commands, and event
  projections.
- [`events/README.md`](events/README.md) describes the durable event envelope and typed event factories.
- [`domain/debugger.cppm`](domain/debugger.cppm) and [`contracts/debugger.cppm`](contracts/debugger.cppm) define the
  portable debugger model; implementations live under [`../services/debugger`](../services/debugger/README.md).

Core uses vcpkg-managed OpenSSL Crypto for stable SHA-256 identities and nlohmann-json for bounded canonical payloads.
Dependencies and targets are declared in [`CMakeLists.txt`](CMakeLists.txt) and [`../vcpkg.json`](../vcpkg.json).

Canonical data-type descriptors are defined by [`domain/data_type.cppm`](domain/data_type.cppm). Typed hypothesis
records that remain available include function candidates, call-target interpretations, structure-member proposals,
and aggregate layouts. Native decompilation output stays in [`domain/decompilation.cppm`](domain/decompilation.cppm),
separate from durable hypothesis records.

Focused tests are registered by [`tests/CMakeLists.txt`](tests/CMakeLists.txt) and described in
[`tests/README.md`](tests/README.md). The C++ modules use the project build workflow in [`../build.bat`](../build.bat).
