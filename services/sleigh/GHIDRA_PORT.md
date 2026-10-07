# Ghidra Port Evidence

The service maps the native `Sleigh::oneInstruction`, `instructionLength`, `printAssembly`, `PcodeEmit`, and `AssemblyEmit` behavior from `Ghidra/Features/Decompiler/src/decompile/cpp/sleigh.hh`, `translate.hh`, and `loadimage.hh`. Java operand/mask compatibility follows `SleighInstructionPrototype.java`.

`core/domain/decoded_instruction.cppm` is the single transient value boundary for these facts. `sleigh_runtime.cppm` and `sleigh_runtime_adapter.cppm` use aliases and populate that domain value; `core::materialize_decoded_instruction()` promotes it to the space-aware `core::Instruction` before runtime listing events. This keeps native runtime ownership private while preserving selector, source-operand, mask, flow, and p-code ordering metadata.

The implementation source remains in [`src`](src) with focused tests under [`tests`](tests). This layer owns the core contract conversion and runtime scheduling boundary; `.slaspec` compilation remains outside the current compiled-SLA scope.

The port's native parser internals live in `sleigh_runtime::ghidra`, while the separately ported decompiler engine retains its original `ghidra` namespace. This namespace boundary preserves the source model within each subsystem and prevents duplicate linker symbols (including `AddrSpace` virtual methods) when applications combine both static libraries. The public runtime API exposes owning `recode::core` values, not these internal legacy classes.
