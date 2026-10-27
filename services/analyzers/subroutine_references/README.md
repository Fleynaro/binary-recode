# Subroutine References

Ports `CreateThunkAnalyzer.added()` and `FunctionAnalyzer.added()` / `fallthroughCall()` from Ghidra's default-on
early-thunk and ordinary call-target passes.

## Contract

- Required state: existing decoded instructions and materialized call references.
- Consumes: `code_added`, `reference_added`, and `flow_changed` events. Late reference events revisit a resolved
  `CALLIND`; flow-change events revisit a JMP whose reference is upgraded to CALL by `CALL_RETURN`.
- Produces: missing functions, thunk relationships, body changes, and
  `function_added` events.
- Early thunk-only callback: priority `202`, controlled by the default-on `create_thunks_early` setting; it reenters for
  code added or effective flow changed after priority 202. This includes jump references converted to call references
  by `CALL_RETURN`, matching Ghidra's effective `InstructionDB.getFlowType()` behavior.
- Ordinary call-target callback: priority `399`.
- The scheduler allows priority-`399` work to reenter for `code_added` facts emitted by later-priority analyzers;
  this matches Ghidra's repeated `FunctionAnalyzer.added()` calls when late Function Start Search work decodes code.
- Function construction is synchronous in [`AnalysisContext::create_function`](../shared/src/analyzer_context.cppm),
  which is the native equivalent of `CreateFunctionCmd.applyTo()` and its
  `FollowFlow`/overlap-repair calls.

The analyzer never scans raw PE bytes. It accepts unconditional, conditional,
and resolved computed call references, including jump references whose
`CALL_RETURN` override makes their effective flow call-like. It rejects calls
whose destination is the actual fall-through, preserves real existing
functions, repairs only precise one-address placeholders, and creates targets
only after the decoder has materialized the call flow. Ghidra's Function Analyzer does not apply a second execute-permission check to an existing
instruction: under the default Disassembler setting, this includes direct-call targets decoded from initialized
non-executable memory.

The early callback filters the same indexed call edges to targets already recognizable as thunks in the current
Listing. It materializes those wrappers before Shared Return Calls, reenters for newly decoded code and effective flow
changes from later priorities, and leaves ordinary direct-call targets to the later callback. Event batches query
outgoing references only for changed source instructions through the per-source reference index; the one-time
empty-event re-analysis fallback visits the full reference list once.

A clean register-indirect terminal jump with no resolvable outgoing reference still qualifies for early function
creation, matching Ghidra's `Address.NO_ADDRESS` thunk sentinel. The resulting function remains ordinary because its
thunk destination is unknown. Focused coverage for this rule is in
[`tests/subroutine_references_tests.cppm`](tests/subroutine_references_tests.cppm).

Thunk resolution follows Ghidra's Listing boundary too. A direct jump can be
recognized as a thunk candidate, but an undecoded local destination is not
decoded just to create the thunk. Ghidra falls back to an ordinary wrapper;
finding the target later does not retroactively change a materialized
non-placeholder function. The
[`KeepsUndecodedThunkTargetAsOrdinaryWrapper`](tests/subroutine_references_tests.cppm)
fixture test covers that order.

## FunctionBodyAnalyzer investigation

Original Ghidra has no `FunctionBodyAnalyzer` class. Body construction happens
inside `CreateFunctionCmd.getFunctionBody()` and `fixupFunctionBody()`, which
delegate traversal to `FollowFlow`; block views are derived by
`BasicBlockModel` and `SimpleBlockModel`. The native `function_body` directory
now contains focused context tests only; no body analyzer target is registered
by the built-in pipeline. This removes the incorrect dependency where
`Subroutine References` waited for a separate body analyzer.

Porting evidence: [`GHIDRA_PORT.md`](GHIDRA_PORT.md). Golden evidence:
[`tests/data/`](tests/data/).

## CALL_RETURN Flow-Override Fixture

[`tests/data/call_return_override.asm`](tests/data/call_return_override.asm)
contains an exported `JMP` source and an otherwise-unowned target. The Ghidra
runner confirms the target is absent before analysis, applies `CALL_RETURN`,
enables only Subroutine References, and confirms that Ghidra creates the target
function. This isolates the event-ordering case where an earlier pass decodes
a JMP and a later pass upgrades its flow to a call. Reproduce it with
[`tests/data/build_call_return_override.bat`](tests/data/build_call_return_override.bat)
and `scripts\\run_ghidra_python.bat
services\\analyzers\\subroutine_references\\tests\\data\\run_ghidra_call_return_override.py`.
The native counterpart is
`SubroutineReferencesIntegrationTest.CreatesFunctionForCallReturnOverriddenJump`.
