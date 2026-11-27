# Ghidra Port Evidence

This document records the port of Ghidra's early thunk and ordinary Function
Analyzer callbacks, presented together under **Subroutine References** in
Ghidra. It complements [`README.md`](README.md), the early callback in
[`src/create_thunks_early.cppm`](src/create_thunks_early.cppm), and the ordinary
callback in [`src/subroutine_references.cppm`](src/subroutine_references.cppm).

## Original Sources

- [`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java)
  supplies `added()`, `fallthroughCall()`, placeholder filtering, priority, and
  call-reference target collection.
- [`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/CreateThunkAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/CreateThunkAnalyzer.java)
  supplies the default-on `Create Thunks Early` callback at priority 202 and its thunk-only target filter.
- [`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java)
  supplies the preceding disassembly/event boundary.
- [`Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java)
  supplies function-code-unit validation, body creation, placeholder repair,
  overlap subtraction, and `fixupFunctionBody()` behavior.
- [`Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java)
  supplies simple thunk creation and thunk destination semantics.
- [`Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/InstructionDB.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/InstructionDB.java)
  supplies the effective-flow behavior: `getFlowType()` applies the active `FlowOverride` to the prototype flow, so a
  JMP with `CALL_RETURN` is observed as call flow by `FunctionAnalyzer`.
- [`Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/FollowFlow.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/FollowFlow.java)
  supplies flow traversal, call exclusion, function-entry boundaries, and
  cancellation points.

The C++ implementation reuses [`pe_loader`](../../pe_loader/README.md) for
mapped PE regions and [`sleigh_runtime`](../../sleigh_runtime/README.md)
for instruction flow and p-code. It does not parse PE bytes or decode x86
instructions itself.

## Transferred Behavior

- Call references are collected from added-code source addresses and deduplicated by target.
- `Create Thunks Early` runs at priority 202, before Shared Return Calls and ordinary call-target creation. It consumes
  only newly added code sources, checks already-decoded thunk flow, and creates the thunk target early; its
  setting defaults to `true` like Ghidra. The native callback is named `Create Thunks Early` in progress output so its
  timing and work can be measured separately even though Ghidra exposes it as a nested option under Subroutine References.
- The priority-202 callback opts into `code_added` and `flow_changed` reentry after its first turn. Ghidra requeues the
  same thunk analyzer for code discovered by later priorities; `AutoAnalysisManager.handleOverrides()` also calls
  `codeDefined()` for flow-override changes, allowing `FunctionAnalyzer` to see the effective call flow. The native
  pass reads the transformed call reference even though Sleigh's decoded instruction remains a jump. The
  `EarlyThunkPassReentersAfterLaterCodeAddition` and
  `EarlyThunkPassReentersAfterLaterFlowOverride` tests cover these two scheduling paths.
- The early callback queries `AnalysisContext::reference_indices_from()` for changed call sources rather than rescanning
  the full reference vector. This keeps repeated event batches proportional to their source set; an empty-event
  re-analysis enumerates call instructions once.
- Unconditional, conditional, computed, and external call-reference categories are considered, including jump
  instructions whose reference has become call-like under `CALL_RETURN`.
- A call whose target equals the actual fall-through is ignored.
- Existing functions are preserved; only exact one-address nonterminal or
  oversized-instruction placeholders are repaired.
- Function creation constructs the body synchronously, follows non-call flow,
  terminates on returns and unresolved flow, preserves decoded instruction
  bytes, and derives basic/simple block views.
- A target with an existing decoded instruction is eligible even when its PE region is not executable. This mirrors
  `FunctionAnalyzer.added()` and `CreateFunctionCmd`, which rely on the Listing code unit; whether direct flow can
  decode initialized non-executable memory is controlled by the separate Disassembler option, false by default.
- An unconditional simple jump can be recognized as a thunk. An exact existing
  target function is used directly; a missing target function is recursively
  created only when Listing already contains its instruction. Ghidra does not
  disassemble an undecoded destination for thunk resolution. If the early
  attempt fails, `CreateFunctionCmd` keeps the wrapper ordinary, and later
  target discovery does not reclassify a non-placeholder body. The native
  implementation preserves this fallback and covers it in
  [`KeepsUndecodedThunkTargetAsOrdinaryWrapper`](tests/subroutine_references_tests.cppm).
- Overlapping bodies are carved using the entry-order rule from
  `subtractBodyFromExisting()`, with original function snapshots restored when
  creation cannot retain a valid entry.
- `CALL_RETURN` flow overrides rebuild the caller body, matching
  `FindNoReturnFunctionsAnalyzer.fixCallingFunctionBody()`.
- Ghidra `FunctionAnalyzer.added()` scans references whose source lies in each
  newly added code range. The native scheduler also subscribes to
  `reference_added` so a computed call edge discovered after the source's first
  code-added batch is revisited. This is a scheduling adaptation for the native
  event graph: Ghidra's analysis priorities place Constant Propagation after
  Function Analyzer, while this native run can materialize the same late edge
  from an already-decoded `CALLIND`. The reference event is scoped to its source
  address, so the analyzer rechecks only that call source.
- The native scheduler opts `code_added` into priority reentry. GTA5's Ghidra trace shows `FunctionAnalyzer.added()`
  runs again after late Function Start Search decoding and creates additional call-target functions at that point.
  The native manager otherwise suppresses priority-399 callbacks for code emitted at priority 402; the explicit
  reentry trigger restores the same event boundary while keeping each pass limited to newly added source addresses.
  [`tests/subroutine_references_tests.cppm`](tests/subroutine_references_tests.cppm) contains a priority-402 code-producer
  fixture that verifies this scheduling path and callee creation.
- The native scheduler also subscribes to `flow_changed`. Ghidra's
  `InstructionDB.getFlowType()` applies `FlowOverride` dynamically, so after a
  `CALL_RETURN` override `FunctionAnalyzer` sees the original JMP as a call.
  Native Sleigh instruction flow remains the decoded branch kind; the override
  is carried by the reference. Therefore a flow-change event rechecks indexed
  outgoing references for that source and admits the reference when its override
  is `call_return`. This closes the event-ordering gap without rescanning the
  complete reference list for each mutation. Cancellation is checked while
  scanning and creating targets.
- `create_only_thunks` implements the original optional thunk-only target filter.
- Both early and optional thunk-only filters admit a clean register-indirect terminal flow when Ghidra's `getThunkedAddr()` returns the `Address.NO_ADDRESS` sentinel. This schedules function creation without inventing a destination; native `create_function()` therefore leaves the resulting wrapper ordinary. Focused regressions cover the priority-202 callback and `create_only_thunks` path in [`tests/subroutine_references_tests.cppm`](tests/subroutine_references_tests.cppm).
- `create_thunks_early` enables the default-on priority-202 pass separately from the priority-399 ordinary target pass.
  Focused staged profiles may set it to `false` when their Ghidra invocation uses `--no-create-thunks-early`; the full
  default profile sets it to `true`.
- Local thunk resolution follows `CreateThunkFunctionCmd.getReferencedFunction()`: an exact existing target function
  can be used directly, and an absent target function is recursively created only from an instruction already present
  in Listing. Ghidra does not disassemble an undecoded jump destination for this command. If the early thunk attempt
  cannot resolve that destination, `CreateFunctionCmd` retains an ordinary wrapper; later creation of the destination
  does not reclassify a materialized non-placeholder wrapper. Native `AnalysisContext::create_function()` preserves
  this fallback instead of decoding the jump target solely to promote the wrapper. The
  [`KeepsUndecodedThunkTargetAsOrdinaryWrapper`](tests/subroutine_references_tests.cppm) regression verifies that the
  wrapper remains ordinary when a later call discovers its target.

## Architecture Decision

Original Ghidra has no `FunctionBodyAnalyzer`. `CreateFunctionCmd` calls
`getFunctionBody()` and `FollowFlow` synchronously, and block models provide
views over the resulting body. The former native `function_body` analyzer was
therefore removed from the build and builtin registry. Its directory now holds
focused tests for the shared `AnalysisContext::create_function()` and
`rebuild_function_body()` implementation; see
[`../function_body/README.md`](../function_body/README.md).

## Known Differences and Risks

- The native `Instruction` model does not expose the complete p-code side-effect
  analysis used by `CreateThunkFunctionCmd.getThunkedAddr()`. The port accepts
  only bounded fall-through-to-resolved-unconditional-flow candidates and does
  not claim equivalence for register-side-effect-heavy or delayed-slot thunks.
- Native PE symbols do not yet provide the full Ghidra symbol-table namespace and
  external-address model. Local mapped call targets are fully tested; external
  function creation remains limited by the current `AnalysisContext` address
  model.
- Delay-slot-specific `FollowFlow` behavior is pending because Sleigh's current
  instruction model does not expose delay-slot depth.

## Verification

The integration fixture is [`tests/data/test_subroutine_references.cpp`](tests/data/test_subroutine_references.cpp),
and the focused flow-override fixture is [`tests/data/call_return_override.asm`](tests/data/call_return_override.asm)
with its Ghidra runner in [`tests/data/run_ghidra_call_return_override.py`](tests/data/run_ghidra_call_return_override.py).
Its Ghidra report is human-readable evidence only and records the nested `Create Thunks Early=true` option plus thunk
entries. The GTest module
[`tests/subroutine_references_tests.cppm`](tests/subroutine_references_tests.cppm)
hardcodes the function bodies and call rows from the report and never reads the
`.md` file. Focused fixture generation uses
[`tests/data/build.bat`](tests/data/build.bat), and original analysis uses the
repository-required [`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat)
wrapper around [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py).
