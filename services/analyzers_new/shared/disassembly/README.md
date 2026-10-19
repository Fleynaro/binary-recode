# Analyzer Disassembly Primitives

This directory supplies small source-model primitives used by disassembly and data-reference analyzers. It is not the Sleigh implementation: decoded bytes and instruction records are expected to come from the `services/sleigh`-backed concrete analyzer runtime, while these modules preserve the source command/data contracts.

## Contents

- [`PcodeOp.cppm`](PcodeOp.cppm) defines raw instruction p-code operations and exact Ghidra opcode integers, separate from decompiler AST p-code.
- [`DataUtilities.cppm`](DataUtilities.cppm) performs guarded data creation and Undefined-range checks used by the string and address-table analyzers.
- [`Disassembler.cppm`](Disassembler.cppm) walks seeds and actual Sleigh-decoded flow through the concrete NEW Program runtime.
- [`PseudoDisassembler.cppm`](PseudoDisassembler.cppm) validates flow and return behavior without mutating the Program.
- [`PseudoDisassemblerContext.cppm`](PseudoDisassemblerContext.cppm) stores address-scoped temporary context overrides without persisting them to ProgramContext.
- [`CodeUnitInsertionException.cppm`](CodeUnitInsertionException.cppm) carries typed listing insertion failures.
- [`CMakeLists.txt`](CMakeLists.txt) registers these modules in `analyzers_new_shared`.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the source mapping, covered behavior, and pending cases.

The parent is [`../`](../README.md); neighboring command wrappers are under [`../commands/`](../commands/README.md), abstract model contracts are under [`../model/`](../model/README.md), and source analyzer tests are under [`../../tests/`](../../tests/README.md). Original source paths, relative to `GHIDRA_SOURCE_DIR`, include `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/PcodeOp.java`, `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/disassemble/Disassembler.java`, `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoDisassembler.java`, and `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataUtilities.java`.

## Dependencies and Build

These are C++23 modules over the analyzer-new model contract. The local CMake file adds them to `analyzers_new_shared`; root integration must add `shared/disassembly` as a subdirectory. They use no additional packages, generated inputs, or standalone test target. Analyzer-level focused tests are registered beneath [`../../tests/`](../../tests/README.md).
