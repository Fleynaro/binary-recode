# Constant Propagation Dependency Port

## Scope and status

The modules here transfer the direct p-code value/flow path needed to execute `ConstantPropagationAnalyzer.analyzeLocation` and the x86 evaluator callback. This is a **partial source-backed implementation**, not an equivalence claim for all Ghidra propagation behavior. Sources studied under `GHIDRA_SOURCE_DIR` are `Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java`, `.../VarnodeContext.java`, `.../ContextEvaluator.java`, `.../ContextEvaluatorAdapter.java`, and `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationContextEvaluator.java`. The parent [port ledger](../GHIDRA_PORT.md) also links the original analyzer sources through its source inventory.

## Transferred behavior

- [VarnodeValue.cppm](src/VarnodeValue.cppm) stores exact width-bounded constant bits and explicit unknown values. Width truncation is performed at writes, so p-code arithmetic does not inherit host signed-overflow behavior.
- [VarnodeContext.cppm](src/VarnodeContext.cppm) resolves constants and tracked register/unique/memory facts, applies register-width and subregister byte-offset extraction, consults initialized Program memory for supported scalar reads, and snapshots/restores facts at control-flow forks.
- [ContextEvaluator.cppm](src/ContextEvaluator.cppm) preserves the original callback roles for before/after instruction, computed reference, unknown destination, return, unknown value, false-branch following, symbolic references and memory access. [ContextEvaluatorAdapter.cppm](src/ContextEvaluatorAdapter.cppm) supplies the original conservative defaults.
- [ConstantPropagationContextEvaluator.cppm](src/ConstantPropagationContextEvaluator.cppm) retains low-address, near-space-end and sign-extension sentinel filters, decides computed-reference eligibility, and exposes writable-memory trust policy; the engine performs reference insertion through the Instruction/ReferenceManager model boundary.
- [SymbolicPropogator.cppm](src/SymbolicPropogator.cppm) evaluates p-code in instruction order, tracks visited predecessor/destination pairs, runs callbacks around instruction effects, follows explicit/computed flow and fallthrough, snapshots register facts for conditional paths, and returns only visited instruction ranges.

## Omitted and divergent source behavior

- **Pending:** call-fixup, call-other and upon-return p-code injection; inline function traversal; calling-convention purge/stack effects; parameter/return pointer-reference inference; symbolic offset spaces; cross-build unique state; tracked external/hash spaces; exact source memory byte assembly edge cases; branch conflict joins and future-state merging; delay-slot replay; executable-target disassembly scheduling; pointed-to data/function creation; destination switch-analysis follow-up; and complete source iteration/visit limits.
- The native context currently models concrete constant bits, not all `VarnodeContext` symbolic/suspect-address categories. Unknown values remain unknown rather than being guessed.
- The source files do not define an identifier named `find_function_end`; the original flow path uses function bodies, instruction flow metadata and RETURN p-code instead. No unrelated guessed function-end heuristic is substituted.
- `find_function_end` was not found in the inspected original Java sources or repository. If a later integration API explicitly requires it, add that evidenced helper without replacing the flow semantics above.
- Reference decisions are made at the point where a p-code operation resolves an address. Runtime-dependent disassembly/function scheduling and pointed-to data creation are not claimed by this evaluator.

## Build and execution

The module registration is in [CMakeLists.txt](CMakeLists.txt), included from the owning [constant propagation target](../CMakeLists.txt). The native modules consume `analyzers_new.PcodeOp` from the shared structural dependency, `analyzers_new.model` and `analyzers_new.task`. The root agent owns target activation, builds and end-to-end execution; no overlapping long build is started by this subtask. The concrete runtime module is separately owned and is required for a real PE-backed run.
