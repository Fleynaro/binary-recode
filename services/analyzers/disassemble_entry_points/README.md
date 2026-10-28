# Disassemble Entry Points

Ports the entry-seeding and disassembly work of Ghidra's `EntryPointAnalyzer` from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java`.

## Role and contract

- Required state: PE executable regions and entry metadata.
- Consumes: `memory_added` events. PE external-entry symbols are discovered from the symbol set inside the affected memory range, matching Ghidra's `EntryPointAnalyzer`; symbol-only changes do not independently schedule this byte analyzer. `external_added` remains declared for scheduler compatibility, but imported IAT symbols do not seed code.
- Produces: decoded instructions, direct flow references, `code_added` events, and functions at decoded external entries.
- Priority: `200`.
- Consumers: function discovery, reference, scalar, propagation, and no-return analyzers.

`AutoAnalysisManager` converts image entry metadata, exports, TLS callbacks, and provider-function entries into the
initial memory events. Full image analysis also carries inclusive initialized-memory ranges with those events. Following
Ghidra's `EntryPointAnalyzer.addedCore()` order, this analyzer first decodes the PE loader's `CodeMap` entry point, then
finds one-byte placeholder functions without a decoded entry instruction inside bulk ranges and decodes their
reachable flow before ordinary point seeds. It sorts and deduplicates the remaining seeds. Provider rows remain metadata rather than initial
body ownership, so an export inside a row can still be promoted. Like Ghidra's `FollowFlow`, traversal stops at exact
function entries; PE unwind-row interiors do not stop a reachable path. After complete placeholder walks, the shared
context applies Ghidra's directional owner carving to overlapping bodies, assigning shared code to one function.
External address-space range starts are boundaries rather than PE code seeds; the analyzer skips them unless PE entry
metadata names that exact address.
Flow following includes concrete call destinations as Ghidra's
`Disassembler.disassemble(..., true)` does; branch and fall-through work is exhausted before sorted direct call targets
are visited, following Ghidra's deferred ordered-seed phase, and the call instruction still emits a call reference.
After the seed batch,
the analyzer first snapshots all exported external entries that have exact instructions and no current function owner,
then creates those candidates in address order, matching Ghidra's one `CreateFunctionCmd(AddressSet)` call. This lets a
later selected entry carve its bytes back out of an earlier candidate's temporary body. Promoted functions receive the exact
non-forwarded PE export name at their address with imported-symbol priority; if provider metadata already created that
exact function, the analyzer applies the export name to the existing record. It repairs existing one-byte
PE-provider and PDB-created function bodies whose entry flow completed. The repair phase mirrors Ghidra's
`redoFunctionSet` and `recreateFunctionSet` candidate selection, including reverse-thunk checks and the selected
caller/fall-through re-creations, then uses the current Java `HashSet` bucket order so shared backward-flow blocks
receive the same owner. Each successful repair publishes a `function_changed` event for the synchronous oracle observer
and dependent analyzers. Later explicit function-body fixup applies its own flow and call-boundary rules.
Block-added entry seeds obey `Respect Execute Flag`, but direct flow uses the separate program-level Disassembler
restriction. Ghidra defaults that restriction to false, so a direct call or jump can decode initialized bytes in a
non-executable section; `Subroutine References` can then promote an existing instruction at a call target. Arbitrary
non-export labels are not promoted by this analyzer.

When `RECODE_ANALYZER_JSONL_TRACE_DIR` is set, the callback records successful decode order, Entry Point seed
discovery/validation, and phase-tagged candidate decisions for CodeMap, placeholder, do-now, and body-repair work.
These rows support fixture-level comparison with the matching Ghidra trace; they are diagnostics and do not persist
analysis entities.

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
