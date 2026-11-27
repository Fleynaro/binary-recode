# Analyzer Name
Stack

## Purpose
Exercise stack reference, frame, and local-variable discovery, including stack-pointer changes caused by saving a non-frame register.

## Original Ghidra Implementation
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/StackVariableAnalyzer.java` and `NewFunctionStackAnalysisCmd.java`.

## Test Scenario
Volatile byte, dword, and qword locals, an address-taken local, and nested calls are disassembled and analyzed. A hand-written x64 function saves `rbx`, allocates RSP-relative locals, and calls another function so the fixture proves whether analysis carries the saved-register stack adjustment into later references. A second assembly routine writes a byte at stack offset `-8` and a dword at `-9`; the Ghidra oracle merges these overlapping accesses into one `Stack[-0x9]:4` variable. It also contains a `LEA` stack-address expression with no matching `LOAD`/`STORE`, for which Ghidra uses a one-byte undefined variable, plus a store through a register that holds a stack-derived address. The `stack_probe_candidate` routine materializes a dynamic frame size in `EAX/RAX`, adjusts `RSP`, and stores at `[RSP+8]`; Ghidra resolves that access to `Stack[-0xF8]:4`.

The `stack_probe_large_chkstk_candidate` mirrors an MSVC large-frame prologue with three saved nonvolatile registers, a `0x1450` allocation, and the `alloca_probe` fix-up; its byte local resolves to `Stack[-0x1427]:1`. The `stack_probe_dynamic_alias_join_candidate` then branches around an `INC RBX` between a stack-derived `LEA` and a common byte store. Ghidra observes both possible addresses at the join, recording `Stack[-0x1410]` for the `LEA` and `Stack[-0x140f]` for the store. Finally, `stack_probe_rcx_chkstk_candidate` gives `RCX=-16` on the fallthrough path, leaves it unknown on the taken path, aligns it with `AND RCX,-16`, and uses it across the `alloca_probe` call-fixup as a dynamic `RSP` adjustment. Ghidra records `Stack[-0x38]` at `0x14000117A`, then `Stack[-0x28]` at `0x14000119C` and `0x1400011A1`, including a `Stack[-0x28]:4` variable.

The standalone `test_stack_wrap32.exe` applies a 60-bit dynamic stack adjustment that makes the symbolic `RSP` offset too large for the native 16-bit storage range. Ghidra's `NewFunctionStackAnalysisCmd` truncates that symbolic offset to signed 32 bits before creating storage. Its exact results are `Stack[0x20]` at `0x140001016` and `0x14000101B`, plus `Stack[-0x8]` at `0x140001021`; `AnalyzerPipelineTest.NarrowsWrappedDynamicStackOffsetsLikeGhidra` asserts those references and the two resulting variables.

The `test_stack_branch_dynamic_offset.exe` fixture branches around the 60-bit `SUB RSP,RAX` and then joins at a shared `[RSP+0x28]` access. Ghidra follows the conditional fallthrough path to the join first, so its retained reference is `Stack[-0x8]` at `0x140001018`. The native regression fails with FIFO traversal and passes with a LIFO worklist that visits the conditional fallthrough path deeply before the saved branch.

The `test_stack_preserved_nonvolatile.exe` fixture creates aliases to stack storage in both `RDI` and `RSI`, calls a local worker, and then accesses those aliases. The Windows x64 Ghidra compiler specification declares both registers unaffected by calls. Ghidra records the post-call references at `0x140001013` and `0x140001017` as `Stack[-0x30]`, and at `0x140001019` and `0x14000101D` as `Stack[-0x18]`.

The `test_stack_subregister_constant.exe` fixture computes `R9D=0x80` with `LEA`, then adds the zero-extended `R9` value to a stack-derived `RCX` before a 16-byte store. Ghidra's Sleigh p-code performs `INT_ADD`, `SUBPIECE`, and `INT_ZEXT`; it records `Stack[-0x70]:16` at `0x140001018`. This fixture caught native constant propagation that did not implement p-code `SUBPIECE`.

## Why This C++ Code Was Chosen
Frame-pointer-friendly MSVC code creates real stack storage, mixed operand widths, and call boundaries without relying on debug metadata or a CRT.

## Required Compiler Options
MSVC x64 `/Oy-` and the deterministic options in `build.bat`.

## Required Auxiliary Files
The PE loader, disassembler, and `scripts/run_ghidra_python.bat` are required; no PDB is required.

## Ghidra Analysis Options
Enable `Stack` and `Stack.Create Local Variables`, disable parameter creation as configured by the script, and disable unrelated analyzers.

## Expected Results
The report records stack artifacts that the installed analyzer can prove; it does not substitute source-level local names. For `stack_rbx_worker`, Ghidra reports offsets `-0x18` at `0x140001097` and `0x14000109B`, then `-0x10` at `0x1400010A4` and `0x1400010AD`. These exact offsets distinguish a correct `PUSH RBX` adjustment from a tracker that only recognizes `PUSH RBP`. For `stack_overlap_worker` at `0x1400010B9`, Ghidra records offsets `-8`, `-9`, `-9`, `-0x18`, `-0x20`, and `-0x20`, while storing three variables: the merged range at `-9` with size four, the one-byte `LEA` reference at `-0x18`, and the four-byte range at `-0x20` accessed through a register alias. The large-frame case at `0x14000111A` records `Stack[-0x1427]:1` at `0x140001135`. The branch-join case at `0x140001147` records `Stack[-0x1410]` at the `LEA` (`0x140001154`) and `Stack[-0x140f]` at the common store (`0x140001160`), selecting the fallthrough path that increments `RBX` before the join. The dynamic `RCX` case at `0x14000116D` records `Stack[-0x38]` at `0x14000117A` and `Stack[-0x28]` at both `0x14000119C` and `0x1400011A1`; its local variable is `Stack[-0x28]:4`.

## Generated Markdown
`test_stack.md` is generated by `run_ghidra.py` from the resulting listing.

## Before target analysis
The report snapshots relevant functions, stack variables, and stack references after disassembly and before `project.analyze(program)`.

## After target analysis
The report snapshots the same function-model and listing artifacts after the Stack target.

## Delta
The report lists exact added, removed, and changed functions, variables, and stack references using stable keyed identities.

The dedicated `test_stack_path.exe` fixture reaches a separate code block with a direct jump after an earlier-address epilogue block. The jump path retains the `RBP` alias established before the branch; Ghidra reports `Stack[-0x1c]:4` at both the store and load in the later block. It also makes two four-byte accesses overlap by two bytes: Ghidra keeps the first `Stack[-0x18]:4` variable because `accumulateVariable()` returns when the first intersected slot already has the new access width, while retaining both stack references. This separates path-sensitive state handling from the main fixture, rejects the linear-scan fallback offset `Stack[-0x4]`, and verifies the equal-width variable conflict rule.

## Notes / Limitations
Recovered locals, frame formatting, and references vary with compiler and Ghidra analysis. The existing sections below retain reproduction details.

This MSVC x64 PE fixture exercises Ghidra's `Stack` analyzer with stack-resident
locals, address-taken locals, a call boundary, and an assembly routine that saves
`rbx` before creating RSP-relative local slots. It also checks overlapping stack
accesses, register-held stack addresses, and that the first stack-passed x64
argument remains a reference without becoming a variable when parameter creation
is disabled. A separate routine calls an exported `__chkstk` fixture target between
materializing and applying a dynamic frame size; the Ghidra `alloca_probe` call-fixup
preserves `RAX` and lets Stack recover the local. The report extracts the functions'
actual stack references, variables, and frame information after analysis.

## Navigation

- [`test_stack.cpp`](test_stack.cpp) defines the local-variable and nested-call cases.
- [`test_stack_asm.asm`](test_stack_asm.asm) provides the exact non-frame-register prologue, RSP-relative slot accesses, and exported `__chkstk` call-fixup case.
- [`build.bat`](build.bat) builds a deterministic CRT-free MSVC x64 executable with frame pointers retained and assembles the stack-accounting case.
- [`run_ghidra.py`](run_ghidra.py) reopens the executable with `project.openProgram(...)`, explicitly configures `Stack` and its local-variable option, and records actual stack artifacts.
- [`test_stack.exe`](test_stack.exe) and [`test_stack.md`](test_stack.md) are generated artifacts when prerequisites are available.
- [`test_stack_path_asm.asm`](test_stack_path_asm.asm), [`build_path.bat`](build_path.bat), [`test_stack_path.exe`](test_stack_path.exe), and [`test_stack_path.md`](test_stack_path.md) contain and document the minimal branch/epilogue state fixture.
- [`test_stack_loop_alias.asm`](test_stack_loop_alias.asm) and [`test_stack_loop_alias.exe`](test_stack_loop_alias.exe) isolate a loop-carried stack pointer. Ghidra records `Stack[-0x20]` at the initial `LEA` and `Stack[-0x1e]` at the later load. Pass `0x140001000` as the optional third argument to [`run_ghidra.py`](run_ghidra.py) to seed the entry function before the Stack analyzer runs; [`AnalyzerPipelineTest.TracksLoopCarriedStackAlias`](../stack_tests.cppm) asserts the native references and one-byte variables.
- [`test_stack_loop_repeated_reference.asm`](test_stack_loop_repeated_reference.asm) revisits one memory operand with a changed loop-carried pointer. Ghidra's final reference listing retains `Stack[-0x20]` for that static source; [`AnalyzerPipelineTest.RetainsFirstObservedOffsetForRepeatedLoopReference`](../stack_tests.cppm) checks this selected row and rejects the later `Stack[-0x1e]` callback observation.
- [`test_stack_call_residual.asm`](test_stack_call_residual.asm) calls an exported local `__security_check_cookie` target after reserving `0x40` bytes. Ghidra reports `Stack[-0x28]` for the following `[RSP+0x20]` load because its fix-up replaces the CALL p-code operation but keeps the architecture CALL's return-address push. [`AnalyzerPipelineTest.AppliesSecurityCookieCallFixupStackEffect`](../stack_tests.cppm) exercises the native manager with `Call-Fixup Installer` enabled.
- [`test_stack_wrap32.asm`](test_stack_wrap32.asm) exercises Java signed-32-bit stack-offset narrowing after a 64-bit dynamic adjustment. The Ghidra report is generated with `run_ghidra.py` using entry `0x140001000`; [`AnalyzerPipelineTest.NarrowsWrappedDynamicStackOffsetsLikeGhidra`](../stack_tests.cppm) checks the exact three stack references and two variables.
- [`test_stack_branch_dynamic_offset.asm`](test_stack_branch_dynamic_offset.asm) compares the first path retained at a conditional join. Ghidra's expected `Stack[-0x8]` row is recorded in [`the fixture report`](../../../../../build/stack_branch_dynamic_offset_oracle_20261026.md); [`AnalyzerPipelineTest.VisitsFallthroughStackStateBeforeConditionalJoin`](../stack_tests.cppm) guards the traversal order.
- [`test_stack_preserved_nonvolatile.asm`](test_stack_preserved_nonvolatile.asm) keeps stack aliases in Windows x64 nonvolatile `RDI` and `RSI` across a normal call. [`AnalyzerPipelineTest.PreservesNonvolatileRdiStackAliasAcrossCall`](../stack_tests.cppm) asserts four post-call references against the Ghidra report.
- [`test_stack_subregister_constant.asm`](test_stack_subregister_constant.asm) checks the `LEA R9D` → `SUBPIECE` → `INT_ZEXT` constant chain and the resulting `Stack[-0x70]` SIMD store. [`AnalyzerPipelineTest.ZeroExtendsSubregisterConstantIntoStackAddressAlias`](../stack_tests.cppm) asserts the Ghidra-confirmed reference and variable size.
- [`../../README.md`](../../README.md) describes the fixture collection boundary.

## Java contract

The exact analyzer is
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/StackVariableAnalyzer.java`,
which finds defined function entries and dispatches
`Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/NewFunctionStackAnalysisCmd.java`
for stack-variable/reference creation. `Stack` is a function analyzer scheduled after
data-type propagation. The harness enables the `Subroutine References` and
`Call-Fixup Installer` prerequisites so called functions and the x64 `alloca_probe`
mapping for `__chkstk` are available before `Stack`. It enables
`Stack.Create Local Variables`, disables parameter creation, and reports the resulting
stack references and local symbols without claiming source-level variables were
recovered if MSVC/Ghidra cannot prove them.

The `stack_probe_candidate` and `stack_probe_chkstk_candidate` functions are at
`0x1400010F5` and `0x140001105`. Both should recover `Stack[-0xF8]:4`; the latter
checks that the `alloca_probe` fix-up preserves `RAX` across `__chkstk`. The large
`__chkstk` function at `0x14000111A` should recover `Stack[-0x1427]:1`; the
branch-join function at `0x140001147` should keep the fallthrough stack alias and
recover both `Stack[-0x1410]` and `Stack[-0x140f]`.

## Reproduction

Run `build.bat`, then
`scripts\\run_ghidra_python.bat \features\\analyzer\\test_data\\stack\\run_ghidra.py`
from the repository root.
