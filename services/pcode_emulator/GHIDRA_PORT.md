# Ghidra Emulator Port Evidence

## Status

This is a partial, ReCode-owned implementation informed by and selectively reusing Ghidra emulator behavior. It is not equivalent to Ghidra's emulator. The implementation targets ReCode's binary reimplementation workflow and executes already-decoded Low P-Code inside bounded, snapshot-backed VM sessions.

The reviewed source tree is selected by the GHIDRA_SOURCE_DIR environment variable. Paths in the next section are relative to that source root and match the Ghidra 12.1.3 source installed for this task.

## Original Ghidra Sources Reviewed

- Ghidra/Framework/Emulation/src/main/java/ghidra/pcode/emulate/Emulate.java — the deprecated instruction-oriented interface. It caches an instruction's P-Code and exposes execution one P-Code operation at a time, including the current machine address and operation index.
- Ghidra/Framework/Emulation/src/main/java/ghidra/pcode/emulate/EmulateMemoryStateBuffer.java — wraps memory-state reads for instruction parsing and handles address-space wrapping at the buffer boundary.
- Ghidra/Framework/Emulation/src/main/java/ghidra/pcode/emu/PcodeEmulator.java — the current concrete byte emulator and its architectural composition of a language, arithmetic, shared state, thread-local state, decoder, executor, user operations, and callbacks.
- Ghidra/Framework/Emulation/src/main/java/ghidra/pcode/emu/AbstractPcodeMachine.java — shared machine construction and composition for process-wide state and per-thread execution.
- Ghidra/Framework/Emulation/src/main/java/ghidra/pcode/emu/PcodeMachine.java and PcodeThread.java — machine/thread lifecycle and stepping boundaries.
- Ghidra/Framework/Emulation/src/main/java/ghidra/pcode/exec/PcodeExecutor.java, PcodeProgram.java, PcodeExecutorState.java, BytesPcodeExecutorState.java, and PcodeArithmetic.java — the execution loop, operation representation, storage state, byte semantics, and scalar arithmetic contracts.
- Ghidra/Features/Decompiler/src/decompile/cpp/emulate.hh and emulate.cc — native decompiler P-Code operation dispatch and the instruction-versus-operation cursor model.
- Ghidra/Features/Decompiler/src/decompile/cpp/opbehavior.hh and opbehavior.cc — native scalar opcode behavior definitions reused by the Ghidra C++ decompiler port.

The primary ReCode C++ declarations corresponding to the native decompiler sources are [interface_analysis.cppm](../decompiler/src/interface_analysis.cppm), [interface_memory.cppm](../decompiler/src/interface_memory.cppm), and [interface_pcode.cppm](../decompiler/src/interface_pcode.cppm). These files are the imported Ghidra native implementation boundary; the new service does not copy Ghidra class layouts into public VM contracts.

## Behavior Studied and Functionality Transferred

Ghidra's modern emulator separates machine-wide memory and user operations from thread-local registers, temporaries, decoder, executor, and call state. Its execution model advances through P-Code operations while retaining the containing instruction identity. The deprecated Emulate API makes the operation index visible as a user-facing stepping boundary. The ReCode implementation preserves these invariants in its own value types:

- [../../core/contracts/virtual_machine.cppm](../../core/contracts/virtual_machine.cppm) defines generic programs, operation positions, process/thread state, and operation/instruction/source-line stepping. It contains no P-Code or Ghidra types.
- [pcode_machine.cppm](pcode_machine.cppm) maps the repository's [decoded instruction](../../core/domain/decoded_instruction.cppm) and [P-Code values](../../core/domain/pcode.cppm) to that generic contract while retaining the original instruction address and ordered operations.
- [pcode_session.cppm](pcode_session.cppm) owns concrete execution, shared process memory, per-thread registers and temporary state, stacks and call frames, breakpoints, watchpoints, memory access checks, operation budgets, observation boundaries, and scalar operation evaluation.
- [pcode_debug_session.cppm](pcode_debug_session.cppm) maps generic VM execution state to the existing live-debugger contract without putting P-Code types in that contract.
- [../../runtime/rpc/debugger_sessions.cppm](../../runtime/rpc/debugger_sessions.cppm) adopts the adapter into the existing RPC-managed debugger lifecycle. Snapshot loading and call-hook construction live in [../../runtime/rpc/service/pcode_snapshot_rpc.cppm](../../runtime/rpc/service/pcode_snapshot_rpc.cppm).
- [tests/pcode_emulator_tests.cppm](tests/pcode_emulator_tests.cppm) verifies the supported behavior through the public machine/VM boundary. Telemetry uses [../../observability/cpp/telemetry.cppm](../../observability/cpp/telemetry.cppm).

Scalar behavior delegates to imported Ghidra OpBehavior implementations when the opcode and operand widths fit the service's concrete evaluator. In particular, the Ghidra `SUBPIECE` behavior accepts a byte-offset input that is narrower than the source value; `pcode_session.cppm` preserves that contract instead of applying the equal-width rule used for ordinary binary arithmetic. The reference semantics are in `Ghidra/Framework/Emulation/src/main/java/ghidra/pcode/opbehavior/OpBehaviorSubpiece.java` and `Ghidra/Features/Decompiler/src/decompile/cpp/opbehavior.cc`. ReCode also implements explicit memory and control-flow transitions needed by its generic program representation and snapshot hooks.

## Port Status and Deviations

| Area | Status | ReCode behavior and compatibility decision |
| --- | --- | --- |
| Generic machine and thread ownership | Complete for the current contract | Process memory is shared by that process's threads; registers, temporaries, stack, call frames, and cursor are thread-owned. Multiple processes and threads are representable. This is ReCode's generic VM model, not Ghidra's PcodeMachine class hierarchy. |
| Instruction-to-operation grouping | Complete for decoded ReCode programs | Operations retain their parent instruction address and stable order. The VM cursor exposes the operation index because operations in one instruction share an address. |
| Scalar integer operations | Partial | Imported OpBehavior handles supported one- and two-input scalar operations up to 64 bits. `SUBPIECE` retains Ghidra's mixed-width source/byte-offset contract; other binary operations currently require equal-width inputs. Missing, special, wider, and unsupported-width behaviors fail with an explicit diagnostic. |
| Memory loads and stores | Partial | ReCode maps generic VM memory spaces into a bounded process-local overlay. An undefined data read returns zero and emits a runtime warning, as required for snapshot execution. This zero-fill policy differs from Ghidra's concrete state and callback policies. |
| Control flow, calls, returns, and stepping | Partial | ReCode supports branch, conditional branch, direct/indirect call paths, return, and operation/instruction/source-line stepping used by current programs. Instruction lengths, delay slots, context-register flow, and every processor-specific transfer rule are not reproduced. |
| Snapshot child-call hooks | Intentionally different | Ordered recorded child-call results are applied at the caller's call site and continue at the recorded return site. The child function body is not executed. This preserves the snapshot oracle boundary and is not Ghidra call emulation. |
| Debugger integration | Partial | The adapter implements the live debugger contract and common RPC session lifecycle. Native PDB variables, native process attach, host-library loading, and reverse execution are unsupported for VM sessions. |
| Source-line stepping | Partial | The generic contract carries optional source locations. Snapshot programs currently rely on decoded-instruction provenance; absent source-line data, the boundary advances by one original instruction. |
| Floating point, architecture user operations, SIMD, and system emulation | Pending | No floating-point compatibility claim is made. SIMD, language user operations, syscalls, loader behavior, operating-system APIs, devices, and external libraries require separate semantics or explicit hooks. |
| Host state and external side effects | Intentionally unsupported | Guest operations cannot access host memory or invoke host operating-system services. This avoids silently assigning host behavior to guest instructions. |

## Preserved Invariants

- The public VM contract remains processor-neutral and does not import P-Code, SLEIGH, or Ghidra types.
- Each VM operation has an unambiguous containing instruction and operation index; debugger state never identifies an operation by address alone.
- VM memory and registers are session-local. Process memory is shared across its threads; temporary/register/stack/call state is isolated by thread.
- Execution, recursion, memory growth, and retained diagnostics are bounded. Unsupported semantics stop with a diagnostic instead of silently fabricating a scalar result.
- Snapshot run mode returns an oracle comparison. Snapshot debug mode reports a mismatch through output and a warning event while leaving the DAP session running or stopped according to its normal controls.
- Telemetry reports aggregate operation counts and result categories without logging raw binary or captured memory contents.

## Known Risks and Follow-Up

1. Expand the evaluator beyond 64-bit integer values and add explicit float and vector arithmetic with width-focused tests.
2. Build a coverage matrix from the complete PcodeOpcode inventory and add focused cases for each supported operation family and control-flow edge.
3. Add snapshot parser/RPC tests for malformed schemas, path escape attempts, oracle mismatches, hook ordering, and debug-mode continuation.
4. Supply stable source-line metadata to snapshot-backed programs so source-line stepping can use decompiled source mappings instead of the current instruction fallback.
5. Define ABI-aware behavior for unrecorded direct and indirect calls rather than treating them as zero-returning external stubs.
6. Consider instruction-boundary decoding through SLEIGH only if a future runtime use case cannot consume ReCode's already-decoded grouped instructions.

## Build, Test, and Navigation References

- Service design and limits: [README.md](README.md).
- Generic VM interface: [../../core/contracts/virtual_machine.cppm](../../core/contracts/virtual_machine.cppm).
- Concrete machine, session, and debugger adapter: [pcode_machine.cppm](pcode_machine.cppm), [pcode_session.cppm](pcode_session.cppm), [pcode_debug_session.cppm](pcode_debug_session.cppm).
- Focused CTest cases: [tests/pcode_emulator_tests.cppm](tests/pcode_emulator_tests.cppm) and [tests/CMakeLists.txt](tests/CMakeLists.txt).
- Service CMake target: [CMakeLists.txt](CMakeLists.txt); root registration: [../../services/CMakeLists.txt](../CMakeLists.txt); focused wrapper: [../../build.bat](../../build.bat).
- Snapshot and debugger RPC integration: [../../runtime/rpc/service/pcode_snapshot_rpc.cppm](../../runtime/rpc/service/pcode_snapshot_rpc.cppm), [../../runtime/rpc/debugger_sessions.cppm](../../runtime/rpc/debugger_sessions.cppm), and [../../runtime/rpc/protocol/methods.cppm](../../runtime/rpc/protocol/methods.cppm).
- Existing native scalar behavior port: [../../services/decompiler/src/interface_analysis.cppm](../decompiler/src/interface_analysis.cppm), [../../services/decompiler/src/interface_memory.cppm](../decompiler/src/interface_memory.cppm), and [../../services/decompiler/src/interface_pcode.cppm](../decompiler/src/interface_pcode.cppm).
- Related observability workflow: [../../docs/OBSERVABILITY.md](../../docs/OBSERVABILITY.md).
