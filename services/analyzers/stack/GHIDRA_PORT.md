# Stack Analyzer Ghidra Port Notes

## Scope and status

This module is a **partial port**, not a behaviorally complete replacement for Ghidra's stack analysis. It currently creates basic stack references, local-variable records, and frame metadata for decoded functions. The implementation is intentionally smaller than Ghidra's symbolic, control-flow-aware stack analysis. A fixture now covers an x64 function that saves a non-frame register with `PUSH RBX`; stack-pointer accounting must include that instruction so RSP-relative references retain Ghidra's signed offsets.

## Original Ghidra sources studied

Paths below are relative to the root named by `GHIDRA_SOURCE_DIR`:

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/StackVariableAnalyzer.java` — analyzer registration, the `Stack` option, function selection, and dispatch to stack analysis.
- `Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/NewFunctionStackAnalysisCmd.java` — function-specific variable creation and stack-reference recovery. `createStackPointerVariables()` seeds the stack register at the function entry and calls `SymbolicPropogator.flowConstants()` over the function body. Its evaluator recovers stack-space references from propagated values, which naturally includes stack adjustments made by PUSH/POP and arithmetic.
- `Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java` — p-code-based value propagation used by the command to follow stack-pointer values through instructions and reachable flows.

## Corresponding native sources and validation

- [`src/stack.cppm`](src/stack.cppm) contains the analyzer descriptor, stack operand parser, stack-delta tracking, variable/reference creation, and telemetry.
- [`tests/stack_tests.cppm`](tests/stack_tests.cppm) compares selected native artifacts with the Ghidra fixture's exact stack offsets.
- [`tests/data/test_stack.cpp`](tests/data/test_stack.cpp) and [`tests/data/test_stack_asm.asm`](tests/data/test_stack_asm.asm) build the fixture, including an explicit saved-register case.
- [`tests/data/build.bat`](tests/data/build.bat) builds the CRT-free x64 PE; [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py) captures actual before/after Ghidra function, local-variable, and stack-reference rows.
- [`tests/data/test_stack.md`](tests/data/test_stack.md) is the generated oracle snapshot for the fixture.
- [`CMakeLists.txt`](CMakeLists.txt) defines the native module and focused GoogleTest target; [`build.bat`](build.bat) delegates to the repository's module build workflow.
- [`README.md`](README.md) documents the module layout, options, dependencies, and validation commands.

## Behavior transferred

- The native analyzer is named `Stack`, has priority `903`, and responds to added or changed function events.
- It extracts stack/frame-pointer displacements from decoded operands, preserves signed stack offsets in `Reference`, infers access widths from operand qualifiers, creates local-variable records, and updates per-function frame metadata.
- It tracks stack allocation/deallocation via `SUB/ADD SP` and `PUSH/POP`, including saved general-purpose registers such as RBX. Push/pop width uses explicit memory/register width when visible and otherwise defaults to the PE machine's stack width.
- Stack parameter creation remains disabled unless `create_stack_parameters` is enabled, matching the selected default profile behavior.
- The analyzer records bounded aggregate telemetry for eligible functions, instructions considered, stack adjustments, parsed operands, references, variables, and frame updates. It does not persist full analyzer output independently of the shared analysis context.

## Differences, omissions, and risks

- **Partial control-flow modeling:** Ghidra propagates stack-register values along reachable control-flow paths with `SymbolicPropogator`. The native implementation currently walks the stored function instruction starts in address order and keeps one running stack delta. Different branch paths, stack realignment, shrink-wrapped prologues, unusual epilogues, and non-linear stack manipulation can therefore still produce incorrect offsets.
- **Partial instruction semantics:** Native PUSH/POP handling models common stack-transfer widths from the rendered operand and machine family. It does not execute general Sleigh p-code, model every processor/compiler-specific stack operation, or reproduce every x86 prefix and mode override. Ghidra's emulator-backed propagation remains the reference behavior.
- **Partial variable conflict policy:** Ghidra sorts candidate variables, checks protected/user-defined variables and storage conflicts, and conditionally creates parameters. Native context insertion deduplicates by its own offset/size identity and does not yet reproduce all Ghidra conflict, naming, data-type, or signature-source rules.
- **Naming/data types differ:** Ghidra produces source-derived names such as `local_10` and `local_res8`; native variable names and inferred types are simplified. Differential comparisons should prioritize function entry, signed storage offset, size, and source instruction before comparing display names.
- **No full Ghidra stack-frame analysis port:** The native implementation does not yet reproduce all `NewFunctionStackAnalysisCmd` paths, including all stack parameter replacement rules, thunk-specific handling, context evaluation, and conflict recovery.

These differences are known compatibility gaps. The saved-register fixture establishes one concrete transferred invariant: each PUSH/POP that changes the stack pointer must affect later RSP-relative offsets even when the saved register is not RBP. It does not establish general equivalence.

## Preserved invariants and follow-up

- Stack references remain typed stack references with signed offsets; they are not converted into virtual addresses.
- Stack analysis only consumes functions whose instruction bodies are already in the context; it does not create or disassemble functions.
- The saved-register fixture's Ghidra rows at `0x140001097`, `0x14000109B`, and `0x1400010A4` are expected at offsets `-0x18`, `-0x18`, and `-0x10`. The native focused test asserts these identities.
- Follow-up work should replace linear stack-delta accumulation with path-aware propagation over instruction semantics (preferably Sleigh p-code), then add fixtures for split prologues, multiple exits, stack realignment, nonvolatile-register saves, and x86 operand-size overrides.
