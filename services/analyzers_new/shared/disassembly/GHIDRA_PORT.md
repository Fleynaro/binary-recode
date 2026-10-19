# Ghidra Port Evidence: Disassembly Primitives

## Scope and Source References

This group provides structural p-code, data-creation, disassembly and typed insertion-error dependencies required by the new analyzer ports. Original Ghidra paths below are relative to `GHIDRA_SOURCE_DIR`: `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java`; `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/SequenceNumber.java`; `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataUtilities.java`; `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Listing.java`; `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java`; and `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java`. Related command wrappers are documented in [`../commands/GHIDRA_PORT.md`](../commands/GHIDRA_PORT.md).

## Status by Module

- `PcodeOp`: structurally complete for raw operation identity, standard source opcode values, ordered inputs, nullable output, address, and sequence ordinal in [`PcodeOp.cppm`](PcodeOp.cppm). XML/p-code stream encoders, mutable AST operations, and decompiler-specific graph links are intentionally outside this raw instruction module.
- `DataUtilities`: partial for direct analyzer use in [`DataUtilities.cppm`](DataUtilities.cppm). It checks one-block bounds, refuses instruction overlap, applies the directly used clear modes, returns equivalent data, and delegates insertion to Listing. It does not yet port source datatype cloning/manager resolution, external pointer-reference restoration, factory/dynamic datatype sizing, typedef-default pointer classification, or full successor-data space calculation.
- `CodeUnitInsertionException`: source-named typed error provided in [`CodeUnitInsertionException.cppm`](CodeUnitInsertionException.cppm); concrete Listing implementations must throw this type for insertion failures.
- `Disassembler`: partial, but performs actual decode rather than synthesizing instructions. [`Disassembler.cppm`](Disassembler.cppm) uses the runtime PE/Sleigh bridge with a temporary `PseudoDisassemblerContext`, enforces initialized/executable memory, alignment, complete decoded-unit overlap and optional range restrictions, adds decoded instructions, records flow references, and advances only along actual fallthrough. Invalid parse bytes are source `UnknownInstructionException` block conflicts recorded as `Bad Instruction` bookmarks, not a whole-run failure. Language-specific reflection, repeat-byte automata beyond identical instruction vectors, complete conflict-block metadata and cancellation rollback remain pending.
- `PseudoDisassembler`: partial in [`PseudoDisassembler.cppm`](PseudoDisassembler.cppm). It reuses the nonmutating runtime decode seam with the caller's temporary context and tests return p-code, basic flow closure, code/data conflicts, execute memory, and offcut references. Source `pseudoDisassembleBlock` caching, all data-reference entrypoint policies, delay-slot conflict tracking and recursive nonreturning-call resolution are not yet transferred.
- `PseudoDisassemblerContext`: partial in [`PseudoDisassemblerContext.cppm`](PseudoDisassemblerContext.cppm), with ordered address-scoped overrides layered over ProgramContext. `build(Language,Address)` converts effective context-register values into the real Sleigh `ProcessorContext` passed to `InMemoryProgram::decodeInstruction`; the temporary overlay does not persist changes to ProgramContext.

## Invariants and Differences

Raw p-code opcode values match Ghidra's stable integer constants, including the unused floating-point slot and `PCODE_MAX`. Input order and absent output are preserved. Data mutation never clears instructions; only clear policies that permit Undefined/default/any data can remove conflicting code units. Listing owns the resulting data records and downstream references/events.

The implementation does not call legacy `services/analyzers` algorithms. The completed all-ten PE fixture exercises real Sleigh conversion, disassembly flow, data mutation and scheduling; a matched source oracle is still required to establish equivalence. See the [execution report](../../../../tasks/2026-10-19_16-50-20_compile-run-analyzers.md).

## Configuration and Follow-Up

The module set is registered by [`CMakeLists.txt`](CMakeLists.txt), which root integration must include from the shared target. Follow-up work is to add datatype cloning/default-type classification APIs when their model contracts are ported and verify equivalent-data, clearing, and instruction-overlap cases in owning analyzer tests.
