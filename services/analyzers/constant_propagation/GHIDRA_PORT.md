# Ghidra Port Evidence: Constant Propagation

## Scope and status

This module is a **partial behavioral port** of Ghidra's constant propagation
analyzer. It now covers the stack-preserving `CALLOTHER` fallback and a narrow
class of computed indirect flows that are resolved from constant values. It is
not equivalent to Ghidra's complete `VarnodeContext` or `SymbolicPropogator`.
The source references below are relative to the project root; the original
checkout is located through `GHIDRA_SOURCE_DIR`.

## Source map

- Original analyzer scheduling and options:
  [`ConstantPropagationAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java).
- Original p-code flow, `CALLOTHER`, `BRANCHIND`, calls, and references:
  [`SymbolicPropogator.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/program/util/SymbolicPropogator.java).
- Original register, memory, and symbolic stack state:
  [`VarnodeContext.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/program/util/VarnodeContext.java).
- Original constant/reference policy:
  [`ConstantPropagationContextEvaluator.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationContextEvaluator.java).
- x86 integration point:
  [`X86Analyzer.java`](../../../../Ghidra/Processors/x86/src/main/java/ghidra/app/plugin/core/analysis/X86Analyzer.java).
- Native analyzer and regression coverage:
  [`constant_propagation.cppm`](src/constant_propagation.cppm) and
  [`constant_propagation_tests.cppm`](tests/constant_propagation_tests.cppm).
- Shared register lookup and analysis state:
  [`analyzer_context.cppm`](../shared/src/analyzer_context.cppm),
  [`sleigh_runtime.cppm`](../../sleigh/sleigh_runtime.cppm), and
  [`sleigh_runtime_adapter.cppm`](../../sleigh/sleigh_runtime_adapter.cppm).
- Build and test registration:
  [`CMakeLists.txt`](CMakeLists.txt), [`../CMakeLists.txt`](../CMakeLists.txt),
  and [`build.bat`](build.bat).
- Module behavior summary:
  [`README.md`](README.md).

## Behavior transferred

| Area | Port status | Native behavior |
|---|---|---|
| Analyzer identity and scheduling | **Complete for the native event model** | Uses priority `596` and subscribes to `code_added` and `function_added`. The native scheduler is event-driven and is not Ghidra's complete analyzer lifecycle. |
| Concrete p-code evaluation | **Partial** | Evaluates the supported copy, extension, integer, comparison, shift, load, and store operations in `constant_propagation.cppm`; values are truncated to output width and unsupported writes invalidate stale facts. |
| CFG dataflow | **Partial** | Propagates state through function basic blocks with a bounded worklist and conservative joins. Facts that disagree at a join are discarded. The implementation does not reproduce all `SymbolicPropogator` saved-flow-state and evaluator behavior. |
| Ordinary calls | **Partial** | Direct and indirect calls clear known register facts while retaining the stack-pointer base and known memory facts. Full prototype, calling-convention, and upon-return injection effects are not modeled here. |
| `CALLOTHER` without an injected payload | **Transferred for the fallback case** | When Ghidra has no applicable call-other injection, it invalidates only an output varnode, if one exists. A no-output user-op leaves register and stack facts intact. This preserves the RBP value around x86 `XCHG` lock/unlock user-ops. |
| Stack-relative memory | **Partial, bounded model** | The exact stack register is obtained from the active Sleigh specification. Per-function offsets track copies and simple add/subtract operations; known values stored at a stack offset can be loaded later through an equivalent offset. No concrete stack VA is invented. |
| `BRANCHIND` and `CALLIND` target recovery | **Partial** | A target is materialized only if its p-code value is constant and maps to executable image code. The analyzer adds a computed jump/call reference and requests flow disassembly at that target. Unknown values are left unresolved. |
| Existing computed jump references | **Partial** | The shared flow walker can consume committed flow references. This module does not reproduce Ghidra's full `SavedFlowState` replay or all reference evaluator callbacks. |
| Constant/reference filtering | **Partial** | Native address validation is based on the loaded PE image and executable regions. The complete `ConstantPropagationContextEvaluator` policy, including all address-space exceptions and suspect-constant decisions, is not transferred. |

## Decisions, invariants, and deviations

- Stack tracking is scoped to one function traversal. Entry RSP/ESP is a
  symbolic zero base, not a runtime address. Stack memory identities include
  the p-code memory space and signed offset, so a store through `[RSP]` can be
  matched by a later load through `[RSP + 8 - 8]` without treating a temporary
  varnode offset as an image address.
- Calls retain the tracked stack-pointer base because a normal call changes
  the concrete stack temporarily but returns with the caller's stack pointer;
  other register values are conservatively discarded. This is a native
  approximation and does not model architecture-specific callee-saved sets.
- A `CALLOTHER` payload is not available from the native p-code injection
  library in this analyzer. The fallback therefore follows Ghidra's
  no-injection behavior: preserve state if there is no output, and invalidate
  only the output when present. Injected user-op p-code remains pending.
- Computed indirect flow is committed only for an image-mapped executable
  address. Ghidra can represent external and address-space-specific targets;
  the native PE context currently leaves those cases to the external-reference
  path or unresolved-flow handling.
- The computed target currently triggers shared flow disassembly from the
  analyzer callback. This may emit more `code_added` events and cause later
  native analyzers to run again. It does not persist an analyzer-specific
  result file; the context is the benchmark run's transient state.
- The x86 source is cited as integration context, not claimed as a complete
  port of all x86 propagation, symbolic switch handling, or speculative flow
  exploration.

## Known limitations and follow-up

- The current stack model recognizes exact stack-register storage and simple
  copy/add/subtract expressions. It does not model symbolic spaces rooted at
  arbitrary registers, partial-register aliasing beyond exact varnode identity,
  complex pointer arithmetic, or every merge shape used by Ghidra.
- LOAD/STORE facts cover values already known to this analyzer; memory aliasing,
  volatile memory, and writable-memory trust policies are not equivalent to
  Ghidra's evaluator and listing state.
- `CALLIND` and `BRANCHIND` support requires a concrete propagated value. The
  implementation does not evaluate arbitrary indirect-target expressions or
  replay every previously defined computed flow reference through a saved
  register context.
- Full parity should be established through focused Ghidra-generated fixtures
  and profile-matched GTA5 oracle runs. A passing synthetic p-code regression
  proves only the documented stack-slot path.

## Validation evidence

- Focused command: `build.bat constant_propagation --test`.
- The new regression,
  `ConstantPropagationAnalyzer.ResolvesIndirectTailJumpThroughCallOtherAndStackSlot`,
  constructs the LEA/XCHG-style p-code sequence, verifies the target constant
  reaches `BRANCHIND`, and checks for a `computed_jump` reference.
- Analyzer telemetry records bounded totals for `CALLOTHER` operations,
  symbolic stack values, stack loads/stores, resolved computed targets, and
  newly disassembled target instructions. These aggregate counters avoid
  logging each p-code operation in hot loops.
