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
| Ordinary calls | **Partial, Windows x64 default model** | Direct and indirect calls on Windows x64 clear only register facts overlapping RAX and XMM0, matching the default `killedbycall` set in Ghidra's `x86-64-win.cspec`; other register and known-memory facts survive. Other architectures retain the prior conservative clear-all-registers fallback. Recovered per-function custom calling conventions and upon-return injection effects are not modeled here. |
| CALL return stack balance | **Transferred for Windows x64 caller-cleanup calls** | Before following a returning call's fall-through, restores the caller-side RSP value and symbolic offset after the p-code return-address push. The return-address STORE remains in its below-RSP slot. This matches Ghidra's `SymbolicPropogator.handleFunctionSideEffects()` default x64 stack purge and prevents that transient address from aliasing later positive-offset stack loads. Custom stack purge and other architectures remain pending. |
| Pointer parameter references | **Partial, Windows x64 only** | Before applying default call effects, the native analyzer checks the ABI argument registers RCX, RDX, R8, and R9. Partial writes contained in one of those 64-bit register storages update the tracked parent bits and last-write address; 32-bit writes zero-extend as on x64. A mapped image value adds a `PARAM` reference attributed to its latest writing instruction; the operand index is selected from the source instruction's matching operand when available and falls back to ABI position. At branch joins, a bounded path-tagged set is created only when predecessor values or source instructions differ, preserving separate callback candidates: the preferred fallthrough is processed first and alternate-path replay stops at the next call, as in Ghidra's `SavedFlowState` handling. Candidate storage is capped at 32 entries per varnode and exposes a truncation counter. A 20-way interior-pointer fixture proves that this bound retains all 20 Ghidra PARAM edges; larger fan-ins remain a bounded approximation and are reported when truncated. It skips a value equal to the call target and the call-to-fallthrough idiom. It does not use recovered parameter storage or reproduce non-default per-function calling conventions, stack arguments, pointer-type filtering, or Ghidra's complete `createVariableStorageReference()` policy. |
| `CALLOTHER` without an injected payload | **Transferred for the fallback case** | When Ghidra has no applicable call-other injection, it invalidates only an output varnode, if one exists. A no-output user-op leaves register and stack facts intact. This preserves the RBP value around x86 `XCHG` lock/unlock user-ops. |
| Stack-relative memory | **Partial, bounded model** | The exact stack register is obtained from the active Sleigh specification. Per-function offsets track copies and simple add/subtract operations; known values stored at a stack offset can be loaded later through an equivalent offset. No concrete stack VA is invented. |
| Direct RAM varnode reads | **Transferred for initialized PE memory** | COPY and related operations can read 1, 2, 4, or 8 bytes from a statically addressed RAM varnode after checking path-local STORE facts. Unmapped locations, unsupported widths, and zero values remain unknown, matching `VarnodeContext.getValue()`'s bounded memory behavior. |
| Stored pointer references | **Transferred for directly mapped image targets** | A known pointer consumed by STORE creates an analysis DATA reference at the storing instruction, even when the destination address is unknown. Register-space stores are excluded. The stored value is resolved as an address-space offset and must already map into PE image memory; raw scalar values are not rebased from RVA to preferred VA. |
| Returned pointer references | **Transferred for x86/x64 integer return registers** | RETURN checks EAX/RAX and places an analysis DATA reference at the last instruction that wrote the propagated value, falling back to the RETURN instruction when the source was lost at a control-flow join. Compound return storage, stack return storage, and other architectures remain pending. |
| `BRANCHIND` and `CALLIND` target recovery | **Partial** | A target is materialized only if its p-code value is constant and already maps to executable code in the active program address space. The analyzer adds a computed jump/call reference and requests flow disassembly at that target. Raw PE RVAs are not rebased to preferred-base VAs: Ghidra constructs the constant target in the instruction's address space using the p-code offset. Unknown values are left unresolved. |
| Existing computed jump references | **Partial** | The shared flow walker can consume committed flow references. This module does not reproduce Ghidra's full `SavedFlowState` replay or all reference evaluator callbacks. |
| Constant/reference filtering | **Partial** | Native address validation is based on the loaded PE image and executable regions. The complete `ConstantPropagationContextEvaluator` policy, including all address-space exceptions and suspect-constant decisions, is not transferred. |

## Decisions, invariants, and deviations

- Stack tracking is scoped to one function traversal. Entry RSP/ESP is a
  symbolic zero base, not a runtime address. Stack memory identities include
  the p-code memory space and signed offset, so a store through `[RSP]` can be
  matched by a later load through `[RSP + 8 - 8]` without treating a temporary
  varnode offset as an image address.
- On Windows x64, calls retain the caller-side stack-pointer state after the
  p-code return-address push has been applied. Before continuing at the caller's
  fall-through, the analyzer restores the call instruction's entry RSP value,
  stack offset, and last-write location, matching the caller-cleanup behavior
  in `SymbolicPropogator.handleFunctionSideEffects()`. The return-address
  STORE remains below the restored RSP at the address it occupied during the
  call. Other register facts follow the bounded compiler-spec approximation
  above; non-Windows-x64 stack purge and custom conventions remain pending.
- A `CALLOTHER` payload is not available from the native p-code injection
  library in this analyzer. The fallback therefore follows Ghidra's
  no-injection behavior: preserve state if there is no output, and invalidate
  only the output when present. Injected user-op p-code remains pending.
- Computed indirect flow is committed only for an image-mapped executable
  address. Ghidra can represent external and address-space-specific targets;
  the native PE context currently leaves those cases to the external-reference
  path or unresolved-flow handling. An indirect-flow value is interpreted as
  an address-space offset, not as a PE RVA; adding the image base would invent
  a destination that Ghidra does not resolve.
- Return storage currently maps Windows x86/x64 PE conventions to EAX/RAX
  from the active Sleigh specification. Ghidra also supports compound and
  stack return locations; those cases are not claimed as equivalent.
- Parameter-reference storage currently maps only Windows x64's four integer
  argument registers. Partial register writes within those four storages merge
  into a known parent value, and PARAM operand indices use the source
  instruction's matching operand, falling back to RCX/RDX/R8/R9 argument
  position. A path-tagged candidate set lets branch-joined values produce
  separate callback references without making them definite constants. Ghidra
  12.1.3 fixture evidence confirms that both alternatives are visited when a
  partial write occurs before the first call, while a later partial write after
  the joined call follows only the preferred fallthrough path. The implementation
  does not infer prototype
  argument count or types and may therefore emit a PARAM relation for a mapped
  value that Ghidra would reject under a richer signature or memory-space
  policy. Windows x86 stack arguments, other register families, and non-Windows
  calling conventions remain pending.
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
  arbitrary registers, partial-register aliasing outside the four x64 argument
  registers, complex pointer arithmetic, or every merge shape used by Ghidra.
- LOAD/STORE facts cover values already known to this analyzer; memory aliasing,
  volatile memory, and writable-memory trust policies are not equivalent to
  Ghidra's evaluator and listing state.
- Direct reads from initialized RAM do not reproduce every Ghidra trust rule
  for writable segments, external references, overlays, or non-PE address
  spaces. Stored and returned references are limited to values that resolve
  inside the loaded PE image.
- Stored-value references are independent of destination address recovery,
  matching `SymbolicPropogator.addStoredReferences()`. The focused
  `ReferencesKnownPointerStoredThroughUnknownDestination` fixture covers a
  pointer loaded from a relocated image cell and written through a caller
  argument. Arbitrary non-PE spaces and Ghidra's full reference evaluator
  policy remain outside the supported mapping.
- `ConstantPropagationAnalyzer.DoesNotRebaseStoredScalarAsPeRva` verifies that
  an unrelocated stored scalar equal to a PE RVA does not create a reference to
  the preferred-base address; Ghidra keeps the raw program-space offset.
- `test_call_return_stack_alias.asm` reproduces a false computed call caused by
  retaining CALL's temporary p-code RSP decrement after fall-through. Ghidra's
  matched Reference/Subroutine References/x86 Constant Reference run leaves
  `[RSP+8]` unresolved and keeps the caller body intact. The native regression
  failed before restoring the x64 caller stack state, then passed alongside a
  positive fixture that confirms a real LEA/RAX computed call still creates its
  target function.
- At control-flow joins, the native constant lattice still intersects facts so
  a value from one branch is never reported as definite. A separate may-set
  preserves mapped values from `LOAD`, `COPY`, `CAST`, `INT_ZEXT`, and
  `MULTIEQUAL` paths only for `STORE` DATA-reference callbacks. This matches
  `SymbolicPropogator.flowConstants()` revisiting a shared instruction with
  saved path state, while preventing one branch's pointer from becoming a
  global constant fact. The
  `PreservesStoredPointerReferencesAcrossBranchJoin` fixture verifies four
  relocated pointer alternatives at one common STORE; more complex
  path-dependent arithmetic is not yet modeled by the side channel.
- `CALLIND` and `BRANCHIND` support requires a concrete propagated value. The
  implementation does not evaluate arbitrary indirect-target expressions or
  replay every previously defined computed flow reference through a saved
  register context. The small
  [`test_indirect_rva_call.asm`](tests/data/test_indirect_rva_call.asm) fixture
  confirms that three constant values stored as raw RVAs remain unresolved in
  Ghidra and must not be rebased by the native path; the existing relocated
  absolute-pointer fixture continues to cover a valid mapped `CALLIND` target.
- Full parity should be established through focused Ghidra-generated fixtures
  and profile-matched GTA5 oracle runs. A passing synthetic p-code regression
  proves only the documented stack-slot path; a passing binary fixture adds
  evidence for that exact instruction sequence without explaining whether a
  large analysis reaches and schedules the same block.

## Validation evidence

- Focused command: `build.bat constant_propagation --test`.
- `ConstantPropagationAnalyzer.AddsParameterReferenceForInteriorPointerArgument`
  checks both a Windows x64 RCX pointer and an RDX value modified through DL
  against the Ghidra-generated fixture and confirms each PARAM source, target,
  and operand index. It also checks a conditional join before and after a call:
  both branch candidates survive before the first call, while later partial
  writes follow only Ghidra's preferred continuing path.
- `ReferenceAnalyzerTest.ParameterInteriorReferenceProducesAlignedString`
  exercises the selected analyzer pipeline and verifies that both PARAM edges
  let the reference/string stages recover Ghidra-matching 48-byte strings.
- The new regression,
  `ConstantPropagationAnalyzer.ResolvesIndirectTailJumpThroughCallOtherAndStackSlot`,
  constructs the LEA/XCHG-style p-code sequence, verifies the target constant
  reaches `BRANCHIND`, and checks for a `computed_jump` reference.
- `tests/data/test_indirect_stack_xchg_jump.asm` reproduces the GTA5 sequence
  through the same real x64 instructions and stack offsets (`MOV [RSP],RBP`,
  `LEA RBP,target`, `XCHG [RSP],RBP`, `LEA RSP,[RSP+8]`,
  `JMP [RSP-8]`).
  Ghidra 12.1.3 reports a `COMPUTED_JUMP` before Shared Return and a
  `COMPUTED_CALL` with `CALL_RETURN` afterward; the paired native regression
  agrees. This rejects the generic stack/XCHG propagation hypothesis for the
  fixture, but does not prove the GTA5 analysis decoded or scheduled its source
  block. The PyGhidra comparison is
  [`run_ghidra_indirect_stack_jump.py`](tests/data/run_ghidra_indirect_stack_jump.py).
- The stored-pointer fixture in `tests/data/test_stored_pointer_reference.cpp`
  checks RAM COPY plus STORE and return-register reference placement. Its
  expected sources and operand indices were verified against Ghidra 12.1.3
  Listing references for the same executable.
- The branch-join fixture contains four switch arms that load distinct UTF-16
  pointers and converge at one STORE. Ghidra 12.1.3 records all four DATA
  targets at the common STORE; the regression first failed natively for three
  targets, then passed after adding the reference-only path-value may-set.
- Analyzer telemetry records bounded totals for `CALLOTHER` operations,
  symbolic stack values, stack loads/stores, resolved computed targets, and
  newly disassembled target instructions. It also reports restored caller
  stack states and stored-pointer
  candidate values considered, values added at control-flow joins, and
  reference candidates dropped by the per-varnode bound. These aggregate
  counters avoid logging each p-code operation in hot loops.
