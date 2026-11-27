# Constant Propagation

Ports the p-code data-flow contract of `ConstantPropagationAnalyzer` and the
misspelled original `SymbolicPropogator` from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/` and
`Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java`.

## Contract

- Required state: function bodies and materialized Sleigh p-code.
- Consumes: `code_added` and `function_added`.
- Produces: register/memory `ConstantFact` values and constant events, plus
  analysis DATA references for mapped pointers stored to memory or returned
  through the Windows x86/x64 integer return register, and analysis PARAM
  references for mapped pointers passed in the Windows x64 integer argument
  registers.
- Priority: `596`.
- Consumers: reference and later analysis layers.

The evaluator handles COPY/CAST/extension, integer arithmetic and comparisons,
shifts, signed operations, LOAD/STORE memory facts, call clobbering, and a
bounded CFG worklist with conservative state joins. Values are width-truncated
at p-code destinations and division by zero remains unknown. Stack-relative
addresses are tracked from the architecture's stack register so local STORE
and LOAD operations can carry known values without inventing an absolute stack
address. A no-output `CALLOTHER` preserves the current state, matching Ghidra's
user-op fallback. On Windows x64, a returning `CALL` restores the caller-side
symbolic RSP before fall-through processing. Its temporary return-address push
stays in the actual below-RSP slot, so later positive-offset loads cannot
mistake it for a function pointer. A `BRANCHIND` or `CALLIND` produces a computed flow reference
and resumes local disassembly only when its value already resolves to mapped
executable code in the active program address space; unknown or external
targets remain unresolved. A raw PE RVA is never rebased to a preferred-base
VA for indirect control flow, matching Ghidra's target-address handling.
Direct RAM varnodes can read initialized PE bytes, matching Ghidra's Listing
memory lookup. Known pointers stored by `STORE` and pointers left in RAX/EAX
at `RETURN` add DATA references. Stored-pointer references do not require a
resolved STORE destination, matching Ghidra's `addStoredReferences()` hook;
return references use the last instruction
that wrote the return register when that source remains known.
Stored pointer values must already be mapped in the active program address
space; raw scalar PE RVAs are not rebased to preferred-base VAs.
At control-flow joins, mapped pointer alternatives are retained separately
from definite constants so a shared STORE can emit each path-specific DATA
reference without claiming any one pointer is certain. The bounded may-value
side channel currently follows loads, copies, casts, zero-extension, and
MULTIEQUAL merges; its join and store candidate totals are included in analyzer
telemetry.

For calls without recovered prototype storage, the current x64 path also checks
RCX, RDX, R8, and R9 before applying call effects. The Windows x64 default
compiler specification kills only RAX and XMM0, so the analyzer invalidates
facts overlapping those storages and preserves other register and known-memory
facts as `SymbolicPropogator` does. A mapped pointer value creates an analysis
PARAM reference at the instruction that last wrote its register. Its operand
index follows the source instruction's matching operand when available, with
the ABI argument position as fallback. Partial writes such as `MOV DL,1`
merge into a known 64-bit parent value, including x64 zero-extension for
32-bit writes; the call target and call-to-fallthrough idiom are excluded.
At conditional joins, a bounded path-tagged set preserves alternative pointers
for PARAM and STORE callbacks only when predecessor values or their source
instructions differ. A single known pointer remains in the ordinary constant
and source maps. The preferred fallthrough path is visited first; after its
call, a later partial write does not create a reference for an alternate
branch that Ghidra would no longer replay. Each varnode retains at most 32
candidates, and dropped values are visible in the
`stored_reference_candidates_truncated` telemetry counter. This keeps the
reference side channel path-sensitive without treating alternatives as definite
constants. A 20-way interior-pointer fixture records all 20 PARAM edges in
Ghidra and now passes natively; this guards the earlier 16-candidate limit,
which dropped three of those edges.
This is a bounded Windows x64 approximation of Ghidra's parameter-storage side
effect, not a general ABI or prototype implementation. The small
[`test_parameter_pointer_reference.asm`](tests/data/test_parameter_pointer_reference.asm)
fixture checks branch candidates both before and after a joined call against
Ghidra; the reference pipeline regression verifies the effect on adjacent
ASCII string extent.

This is a bounded symbolic model, not Ghidra's complete `VarnodeContext`:
it tracks constant stack slots and simple stack-pointer copies/additions, but
does not model arbitrary symbolic address spaces, all p-code injections, or
the full evaluator's function side effects. The port status and specific gaps
are recorded in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).

Every pass publishes a final work checkpoint with processed-function and
instruction totals, recovered flow targets, mapped pointer references, and
constants added. This preserves useful detail for short callbacks even when
intermediate progress updates are throttled.

Golden constant evidence: [`tests/data/`](tests/data/), with the related x86 LEA
fixture retained at [`../x86_constant_reference/tests/data/`](../x86_constant_reference/tests/data/).
The computed-tail-jump, stored/returned pointer, and x64 parameter-pointer regressions are in
[`tests/constant_propagation_tests.cppm`](tests/constant_propagation_tests.cppm)
and are registered by [`CMakeLists.txt`](CMakeLists.txt).
