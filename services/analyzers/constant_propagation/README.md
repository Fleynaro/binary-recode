# Constant Propagation

Ports the p-code data-flow contract of `ConstantPropagationAnalyzer` and the
misspelled original `SymbolicPropogator` from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/` and
`Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java`.

## Contract

- Required state: function bodies and materialized Sleigh p-code.
- Consumes: `code_added` and `function_added`.
- Produces: register/memory `ConstantFact` values and constant events.
- Priority: `596`.
- Consumers: reference and later analysis layers.

The evaluator handles COPY/CAST/extension, integer arithmetic and comparisons,
shifts, signed operations, LOAD/STORE memory facts, call clobbering, and a
bounded CFG worklist with conservative state joins. Values are width-truncated
at p-code destinations and division by zero remains unknown. Stack-relative
addresses are tracked from the architecture's stack register so local STORE
and LOAD operations can carry known values without inventing an absolute stack
address. A no-output `CALLOTHER` preserves the current state, matching Ghidra's
user-op fallback. A `BRANCHIND` or `CALLIND` produces a computed flow reference
and resumes local disassembly only when its target resolves to mapped
executable code; unknown or external targets remain unresolved.

This is a bounded symbolic model, not Ghidra's complete `VarnodeContext`:
it tracks constant stack slots and simple stack-pointer copies/additions, but
does not model arbitrary symbolic address spaces, all p-code injections, or
the full evaluator's function side effects. The port status and specific gaps
are recorded in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).

Golden constant evidence: [`tests/data/`](tests/data/), with the related x86 LEA
fixture retained at [`../x86_constant_reference/tests/data/`](../x86_constant_reference/tests/data/).
The targeted computed-tail-jump regression is in
[`tests/constant_propagation_tests.cppm`](tests/constant_propagation_tests.cppm)
and is registered by [`CMakeLists.txt`](CMakeLists.txt).
