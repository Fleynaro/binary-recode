# Constant Propagation Fixture

The fixtures cover loop/switch arithmetic, conditional joins, global memory
stores, and stored pointers. [`test_constant_propagation.cpp`](test_constant_propagation.cpp)
and [`test_stored_pointer_reference.cpp`](test_stored_pointer_reference.cpp)
plus [`test_indirect_call_target.cpp`](test_indirect_call_target.cpp) are built
by [`build.bat`](build.bat). The stored-pointer image isolates Ghidra's
stored-value pointer reference behavior: it loads a relocated pointer from
initialized RAM, stores it to another global cell, and calls a function pointer
stored in a separate object so MSVC retains an indirect call. [`run_ghidra.py`](run_ghidra.py)
creates the human-readable [`test_constant_propagation.md`](test_constant_propagation.md)
report for the arithmetic fixture; the shared oracle runner can inspect the
stored-pointer image's Listing references. `store_pointer_through_argument`
adds the case where a known pointer is stored through an unknown caller-owned
destination; Ghidra still records a DATA reference to that pointer target.
`store_unicode_pointer_through_argument` applies the same propagation to a
short UTF-16 `ja-JP` target, which the complete selected analyzer profile
defines after the X86 and Reference phases run.
`store_selected_unicode_pointer_through_argument` adds four branch-selected
UTF-16 targets that converge on one STORE, checking whether path-dependent
known values each produce the DATA references recorded by Ghidra.

[`test_parameter_pointer_reference.asm`](test_parameter_pointer_reference.asm)
isolates Ghidra's x64 `PARAM` reference side effect in two cases: it adds one to
an RCX pointer, and separately places a 256-byte-aligned pointer into RDX before
overwriting only DL with `1`. Ghidra attributes each reference to the last
instruction that wrote its register, resolves the targets to `text + 1`, and
uses operand indices 0 and 1 for RCX and RDX. Both final strings span the
Ghidra-aligned 48 bytes. A third exported literal is passed by `LEA` in R8: x86
constant analysis adds a `DATA` relation, Reference creates a 35-byte string
through its terminator, and the later ASCII Strings pass leaves that defined
Listing extent unchanged. A fourth case first loads a different address into
RDX and then uses `LEA RDX,[target]`; both implementations must reference the
explicit LEA target rather than carrying the older register value. A branch
case separately labels a later absolute R8 LEA and verifies that the earlier
branch's stable R8 fact does not redirect it. Another branch case joins two
RDX pointer candidates at a call, then partially overwrites DL: Ghidra records
the pre-write PARAM for each branch's ADD, but records the later MOV DL PARAM
only for the text branch because Ghidra stops its replay of the other path at
that call. A paired variant moves MOV DL before the first joined call, where
Ghidra records both branch targets. This guards candidate loss, path-order
effects, and incorrect fan-out at CFG joins. The native constant-propagation
and Reference-pipeline tests verify these relations and final extents. Build it
with
[`build_parameter_pointer_reference.bat`](build_parameter_pointer_reference.bat)
and compare it with
[`run_ghidra_parameter_pointer_reference.py`](run_ghidra_parameter_pointer_reference.py).
The same executable also contains a 20-way branch function that passes an
interior pointer from each path. Ghidra records all 20 PARAM references; the
focused native regression verifies that the candidate set retains them.
[`probe_ghidra_parameter_candidate_budget.py`](probe_ghidra_parameter_candidate_budget.py)
captures the matched Ghidra inventory through `scripts/run_ghidra_python.bat`.

[`test_indirect_rva_call.asm`](test_indirect_rva_call.asm) builds
`test_indirect_rva_call.exe`, which contains three `CALLIND` sites whose
eight-byte memory slots hold a 32-bit PE RVA rather than a relocated VA. The
matching Ghidra inventory leaves those calls unresolved and does not define the
private target. This fixture protects the address-space rule that constant
propagation must not add the PE image base to an indirect control-flow value.

[`test_computed_call_within_parent.asm`](test_computed_call_within_parent.asm) builds
[`test_computed_call_within_parent.exe`](test_computed_call_within_parent.exe). Its `CALL RAX` target is a later
instruction already reached by the caller's fall-through path. The fixture checks that constant propagation records
the computed call while preserving the caller's body. Ghidra's `FunctionAnalyzer` is queued by `CODE_ADDED` source
addresses, not by `REFERENCE_ADDED`, and the constant-propagation evaluator does not create a function inside an
existing function body. Capture Ghidra's analyzer-stage result with
[`run_ghidra_computed_call_within_parent.py`](run_ghidra_computed_call_within_parent.py).

[`test_call_return_stack_alias.asm`](test_call_return_stack_alias.asm) builds
[`test_call_return_stack_alias.exe`](test_call_return_stack_alias.exe) with the same export names and can use the same
Ghidra harness. Two calls are followed by `CALL [RSP+8]`; that slot aliases a prior return address only if the analyzer
incorrectly carries a call's p-code stack push into the caller's fall-through state.

[`test_indirect_stack_jump.asm`](test_indirect_stack_jump.asm) adds an unowned code block that stores an exported
function pointer in `[RSP-8]` and transfers through it with `JMP [RSP-8]`. The focused native regression verifies that
Constant Propagation materializes the `COMPUTED_JUMP` before the Shared Return callback converts it to
`COMPUTED_CALL` with a `CALL_RETURN` override. Compare the same sequence with Ghidra using
[`run_ghidra_indirect_stack_jump.py`](run_ghidra_indirect_stack_jump.py); build it with the constant-propagation
[`build.bat`](build.bat).

[`test_indirect_stack_xchg_jump.asm`](test_indirect_stack_xchg_jump.asm) reproduces the GTA5 instruction sequence: it
saves `RBP` in `[RSP]`, places the target in `RBP`, exchanges the register with the stack slot, advances `RSP`, then
jumps through `[RSP-8]`. Its native regression checks both computed-jump propagation and Shared Return's
`CALL_RETURN` override; the same executable can be compared with Ghidra by passing it to
[`run_ghidra_indirect_stack_jump.py`](run_ghidra_indirect_stack_jump.py).

Run `build.bat` from this directory, then run
`scripts\\run_ghidra_python.bat \features\\analyzers\\constant_propagation\\tests\\data\\run_ghidra.py`
from the repository root.
