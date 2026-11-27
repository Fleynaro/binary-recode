# Analyzer Name
Disassemble Entry Points

## Purpose
Exercise symbol-driven disassembly at newly added executable entry points while rejecting a data symbol.

## Original Ghidra Implementation
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java`, using `CreateFunctionCmd.java`.

## Test Scenario
Four exported code symbols, including loop/branch/switch and call-flow entries, and one C++-linkage exported data marker are imported without pre-disassembly; the script resolves undecorated and decorated names and compares instruction and function presence before and after analysis.

## Why This C++ Code Was Chosen
PE export symbols are the analyzer's genuine input and no-inline functions retain deterministic code without script-created symbols or instructions.

## Required Compiler Options
MSVC x64 and the linker as invoked by `build.bat`; `/OPT:NOREF` retains the exported entry points.

## Required Auxiliary Files
The PE loader, base disassembler, and `scripts/run_ghidra_python.bat` are required.

## Ghidra Analysis Options
Enable only `Disassemble Entry Points` with its execute-set behavior configured by `run_ghidra.py`.

## Expected Results
Code export locations may gain instructions/functions, while the C++-linkage data marker must remain non-instructional and functionless in both snapshots.

## Generated Markdown
`test_disassemble_entry_points.md` is generated from before/after selected-symbol snapshots and an explicit target delta by `run_ghidra.py`.

## Notes / Limitations
PE import behavior can seed an initial entry function and affect before/after state. The existing sections below retain reproduction details.

## Navigation

- [`test_disassemble_entry_points.cpp`](test_disassemble_entry_points.cpp) defines four exported code entry points with distinct flow shapes and one exported data marker.
- [`build.bat`](build.bat) builds the deterministic CRT-free MSVC x64 PE.
- [`test_external_entry_boundary.asm`](test_external_entry_boundary.asm) and the same build script produce a small CRT-free PE with adjacent exported entries plus a branch-queue case. It exercises batch selection/body carving and verifies that two pending branch destinations are processed in address order before deferred call work.
- [`test_call_fallthrough_commit_order.asm`](test_call_fallthrough_commit_order.asm) and the same build script produce a small CRT-free PE where Ghidra decodes a high call target first but commits the lower call reference first through `InstructionSet.BlockIterator`.
- [`test_call_commit_instruction_set_boundary.asm`](test_call_commit_instruction_set_boundary.asm) and the same build script produce a CRT-free PE whose varied-byte fall-through path crosses Ghidra's 2048-instruction `InstructionSet` limit while a higher-address call is already decoded. Varied instruction encodings avoid Ghidra's separate repeated-byte guard; the fixture guards reference insertion order across the set boundary.
- [`test_fallthrough_revisits_instruction_after_set_boundary.asm`](test_fallthrough_revisits_instruction_after_set_boundary.asm) and the same build script produce a CRT-free PE where a back-edge block falls through into previously committed code after the 2048-instruction set boundary. Ghidra reparses that existing instruction as a continuation in a non-empty block. The paired analyzer-only configuration is [`ghidra_fallthrough_revisits_instruction_after_set_boundary_config.json`](ghidra_fallthrough_revisits_instruction_after_set_boundary_config.json).
- [`test_forward_branch_revisits_fallthrough.asm`](test_forward_branch_revisits_fallthrough.asm) and the same build script produce a CRT-free PE negative control: when fall-through already decodes a forward branch target, both native and Ghidra emit that target once. This ruled out the simple duplicate-parse hypothesis on this control-flow shape.
- [`test_placeholder_seed_batch_order.asm`](test_placeholder_seed_batch_order.asm) and the same build script produce two exported code seeds that can be initialized as one-byte placeholder functions before analysis. It checks whether Ghidra's single placeholder `doDisassembly` batch and native per-seed flow walks produce the same sequence when both paths reach a shared instruction.
- [`test_default_operand_references.asm`](test_default_operand_references.asm) and the same build script produce a CRT-free PE with absolute reads/writes to unmapped addresses, direct scalar `PREFETCHW` operands, a `GS:[0x58]` thread-local operand, and a conditional branch whose target is its fall-through. It checks Ghidra `CodeManager` default references during entry-point disassembly, including references for operands without `LOAD`/`STORE` p-code and the distinction between a direct address and a segment-relative offset.
- [`run_ghidra.py`](run_ghidra.py) deliberately avoids pre-disassembly, resolves the decorated C++ data symbol, enables Disassemble Entry Points, and compares selected symbol state.
- `test_disassemble_entry_points.exe` and `test_disassemble_entry_points.md` are generated artifacts when the required tools exist.
- [`../README.md`](../README.md) is the analyzer fixture collection guide.

## Fixture Design

PE exports provide genuine code and data symbols. The four noinline functions are retained and called by the entry function; the loop/switch and nested call cases make flow traversal non-trivial, while the C++-linkage data marker is a negative case. Unlike the other fixtures, the script does not disassemble the executable section before analysis because instruction presence is the behavior under test.

## Ghidra Java Contract

The exact implementation is [`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java`](../../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java). It intersects newly added memory with the execute set when configured to respect it, consumes code/external-entry symbols, and performs immediate or delayed disassembly. The script reports only instruction/function presence at the selected symbols, with before/after evidence for the data negative.

## Dependencies

The build requires MSVC x64. The analysis requires the repository PyGhidra wrapper, PE loader, and base disassembler. No other analysis boolean is enabled and no script-created symbols or instructions are used.

## Limitations

PE import behavior may create an initial entry function, and future loader changes may alter the before/after state. The report records the observed state rather than claiming a discovery when no code symbol is exposed. Decorated C++ data symbols are matched by their demangled name or MSVC prefix, and data symbols are not treated as code merely because their bytes are executable-looking.

## Reproduction

Run `build.bat`, then from the repository root run `TEST\run_ghidra_python.bat \features\\analyzers\disassemble_entry_points\\tests\\data\\\\run_ghidra.py`. Optional executable/report arguments are accepted.

## Generated Artifacts

The expected generated files are `test_disassemble_entry_points.exe` and `test_disassemble_entry_points.md`. They are created only by MSVC and PyGhidra, respectively.

## Validation

Validation completed with MSVC 2022 x64 compilation/linking, project save/reopen through `project.openProgram(...)`, before/after target-only analysis, decorated-symbol lookup, and report inspection. The generated report contains four exported code symbols and the C++-linkage data marker; the data marker is not treated as an entry point.
