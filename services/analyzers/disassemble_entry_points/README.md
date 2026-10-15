# Disassemble Entry Points

Ports the entry-seeding and disassembly work of Ghidra's `EntryPointAnalyzer` from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java`.

## Role and contract

- Required state: PE executable regions and entry metadata.
- Consumes: `memory_added` events. `external_added` is declared as a trigger for scheduler compatibility, but the current implementation does not use it to seed work.
- Produces: decoded instructions, direct flow references, and `code_added` events.
- Priority: `200`.
- Consumers: function discovery, reference, scalar, propagation, and no-return analyzers.

`AutoAnalysisManager` converts image entry metadata, exports, TLS callbacks, and provider-function entries into the
initial memory events. This analyzer sorts and deduplicates the event addresses, filters out non-executable locations,
then follows concrete flow targets and fall-through. This includes concrete call destinations as Ghidra's
`Disassembler.disassemble(..., true)` does; the call instruction still emits a call reference. Later function-body
construction applies its own call-boundary rules. Non-executable data targets are not decoded, and this analyzer does
not create functions.

Completed instruction-flow expansion is cached on each `InstructionRecord`. Overlapping seeds therefore reuse outgoing
edges already explored by an earlier seed instead of walking the same call graph repeatedly. Incomplete walks roll
back their provisional expansion marks so a later pass can resume them. The benchmark CLI receives coarse seed and
worklist checkpoints, while cancellation is checked inside long worklist walks.

## Navigation and dependencies

- Implementation: [`src/disassemble_entry_points.cppm`](src/disassemble_entry_points.cppm).
- Tests: [`tests/disassemble_entry_points_tests.cppm`](tests/disassemble_entry_points_tests.cppm), registered through
  [`tests/CMakeLists.txt`](tests/CMakeLists.txt); fixture data and helpers are under [`tests/data/`](tests/data/) and
  [`../shared/test_support/`](../shared/test_support/).
- Build configuration: [`CMakeLists.txt`](CMakeLists.txt) contributes this module to the analyzer target.
- Module build wrapper: [`build.bat`](build.bat); repository build wrapper: [`../../../build.bat`](../../../build.bat).
- Runtime dependencies: [`../shared/`](../shared/), which owns `AnalysisContext`, `InstructionRecord`, cancellation,
  and scheduler event types; [`../../pe_loader/`](../../pe_loader/) supplies PE image metadata; and
  [`../../sleigh/`](../../sleigh/) supplies decoded flow information.
- Parent module: [`../README.md`](../README.md). Neighboring analyzer modules are listed from that page.
- Port evidence: [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
