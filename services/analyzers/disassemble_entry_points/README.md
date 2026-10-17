# Disassemble Entry Points

Ports the entry-seeding and disassembly work of Ghidra's `EntryPointAnalyzer` from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java`.

## Role and contract

- Required state: PE executable regions and entry metadata.
- Consumes: `memory_added` and `external_entry_added` events. `external_added` remains declared for scheduler compatibility, but imported IAT symbols do not seed code.
- Produces: decoded instructions, direct flow references, `code_added` events, and functions at decoded external entries.
- Priority: `200`.
- Consumers: function discovery, reference, scalar, propagation, and no-return analyzers.

`AutoAnalysisManager` converts image entry metadata, exports, TLS callbacks, and provider-function entries into the
initial memory events. Full image analysis also carries inclusive initialized-memory ranges with those events. This
analyzer sorts and deduplicates point seeds, then finds one-byte function placeholders inside bulk ranges before
following concrete flow targets and fall-through. This includes concrete call destinations as Ghidra's
`Disassembler.disassemble(..., true)` does; branch and fall-through work is exhausted before sorted direct call targets
are visited, following Ghidra's deferred ordered-seed phase, and the call instruction still emits a call reference.
After the seed batch,
the analyzer promotes exported external entries into functions when an instruction exists at the exact address and no
existing function body owns it, matching `EntryPointAnalyzer.doDisassembly()`. It also repairs existing one-byte
PE-provider and PDB-created function bodies whose entry flow completed, publishing a `function_changed` event for the
synchronous oracle observer and dependent analyzers. Later function-body construction applies its own call-boundary
rules. Non-executable data targets are not decoded; arbitrary non-export labels are not promoted.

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
