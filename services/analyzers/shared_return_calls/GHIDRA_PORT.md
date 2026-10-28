# Ghidra Port Evidence

This document records the native port of **Shared Return Calls** and its
relationship to the shared analyzer model.

The native source is [`src/shared_return_calls.cppm`](src/shared_return_calls.cppm),
the target is [`CMakeLists.txt`](CMakeLists.txt), the wrapper is [`build.bat`](build.bat),
and the focused tests are [`tests/shared_return_calls_tests.cppm`](tests/shared_return_calls_tests.cppm).
Shared dependencies are documented in [`../shared/README.md`](../shared/README.md).

## Original Sources

- [`SharedReturnAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java)
  supplies the analyzer name, priority, default option behavior, destination
  function pass, and command invocation.
- [`SharedReturnJumpAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnJumpAnalyzer.java)
  supplies jump-source discovery and destination-function filtering.
- [`SharedReturnAnalysisCmd.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java)
  supplies `processFunctionJumpReferences()`, single-flow validation,
  `CALL_RETURN` application, caller repair, and contiguous-function scans.
  The contiguous pass specifically follows `checkAboveFunction()`,
  `checkBelowFunction()`, `getSingleFlowReferenceFrom()`,
  and `checkIfCouldHaveFallThruTo()`. Conditional-reference filtering for
  existing function entries is in `getJumpRefsToFunction()`.
- [`AnalyzerType.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalyzerType.java)
  documents the analyzer categories and their usual triggers. The actual
  `FUNCTION_BODY_CHANGED` routing is in
  [`AutoAnalysisManager.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java):
  `handleFunctionAddedOrBodyChanged()` sends both records through
  `functionDefined(entry)`, while `CODE_ADDED` goes through `codeDefined()`.
- [`SetFlowOverrideCmd.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/SetFlowOverrideCmd.java)
  is represented by `AnalysisContext::set_flow_override()`.

## Transferred Behavior

- Only jumps to an exact existing function entry are converted in the ordinary
  pass; both direct and computed unconditional jump references are eligible.
  Function-entry jumps, same-function internal jumps, conditional jumps by
  default, and multi-flow instructions are rejected.
- The native shared model converts the jump reference to an unconditional call,
  sets `FlowOverride::call_return`, emits a flow event, and synchronously
  rebuilds the containing caller body. Computed jumps become computed calls and
  retain their original reference kind and fallthrough value for exact reset.
- The default contiguous-function behavior considers unconditional jumps in
  `SharedReturnAnalysisCmd`'s event-scoped scan set and creates targets that
  cross a known neighboring function boundary. `checkAboveFunction()` adds the
  previous entry through the selected entry; `checkBelowFunction()` adds the
  selected entry to the next boundary and deletes only that selected function's
  single-range body. A later above interval can therefore reintroduce a
  preceding single-range body. The native port no longer applies a universal
  owner-body rejection. The candidate's own flow must be one unconditional
  direct or computed jump. When `considerConditionalBranches` is false, Java
  filters conditional jump sources and caches destination eligibility: a
  conditional jump or conditional call reaching a destination suppresses every
  candidate to that address, including an unconditional contiguous jump, when
  that conditional flow is visible in the current command's ReferenceManager.
  A queued function callback queries the live ReferenceManager when its task
  executes; Ghidra does not preserve a reference snapshot from when
  `functionDefined()` queued the function entry. The native function scope
  therefore keeps the selected function entries but does not filter current
  references by the event's earlier mutation sequence. Instruction callback
  scopes remain tied to their code-added address sets and the event boundary
  represented by the native manager. The edge timestamp remains separate from
  the source instruction's code timestamp because Reference can add a new
  relation from an already-decoded instruction.
  Java also rejects an undecoded target, a Ghidra `RefType.TERMINATOR` target (for example,
  a return), or a target whose predecessor falls through to it, matching
  `checkIfCouldHaveFallThruTo()`. The Sleigh `FlowInfo::terminal` bit also marks
  unconditional jumps because they stop sequential decoding; it is not the same
  classification as Ghidra's `RefType.TERMINATOR`, so the native guard checks
  `FlowKind::return_op` instead of that broader bit.
- Native IAT slots are not treated as Shared Return destinations. Ghidra's
  `getSingleFlowReferenceFrom()` filters out non-memory references, while a PE
  indirect import jump must resolve to an external symbol rather than a local
  computed-jump target. The native listing suppresses local flow references for
  known imported jump slots, and this analyzer also rejects an IAT slot if a
  provider or earlier analyzer supplied a stale computed-jump relation.
- Missing target entries are collected during the contiguous candidate scan and
  materialized only after that scan completes. This models
  `AutoAnalysisManager.createFunction()` queuing `CreateFunctionCmd` work, so a
  target accepted earlier in the same candidate snapshot cannot change later
  neighbor lookups; its `function_added` event revisits incoming jumps later.
- The contiguous scan preserves `SharedReturnAnalysisCmd`'s invocation-local
  `functionAfterSrc` and `functionBeforeSrc` caches. A forward jump can advance
  `functionAfterSrc` without refreshing `functionBeforeSrc`; subsequent
  backward candidates keep the older previous entry until the source passes
  the cached next entry. Recomputing both neighbors for every candidate changes
  which gap jumps create functions. The native
  [`JavaFunctionBoundaryCache`](src/shared_return_calls.cppm) models this state,
  including Java's `Address.NO_ADDRESS` sentinels, and
  [`PreservesCachedPreviousFunctionAcrossForwardJump`](tests/shared_return_calls_tests.cppm)
  protects the backward-candidate decision. Java checks whether a new target is
  decoded or can receive fallthrough only when `createFunction()` is called,
  after the boundary cache has already advanced. The native port therefore
  performs those rejection checks after the boundary decision; moving them
  earlier changes cache state even when that jump never creates a function.
  Deferred-target progress records
  the cached previous/next entries and the source jump that last refreshed each
  boundary, so real-time oracle failures can be traced to their candidate state.
- When one native batch contains both event families, function-entry targets
  and code-added jump targets build independent Java-compatible scan sets and
  receive fresh boundary caches. These scan sets are built after the selected
  known-target flow repairs, because those repairs can change function bodies.
- Analysis is idempotent and preserves the two Java callback contracts as two
  built-in native scheduler instances behind the same user option.
  `SharedReturnAnalyzer` is a `FUNCTION_ANALYZER`; Ghidra's
  `AutoAnalysisManager.handleFunctionAddedOrBodyChanged()` schedules it for
  both newly added functions and changed function bodies. This repeat pass is
  required because expanding a body can expose newly owned jump-source ranges
  to the contiguous scan. `SharedReturnJumpAnalyzer` is an
  `INSTRUCTION_ANALYZER`, receives newly added code, examines references whose
  sources are in that code set, and passes matching existing function entries
  to the command. Reference-only and mapped-memory events do not schedule
  either Java analyzer. Its initial imported-program reanalysis is represented
  by a full-address-set function callback, matching Ghidra's
  `AutoAnalysisPlugin.reAnalyzeAll(selection)` scheduling. The native function
  instance selects exact entries for ordinary function and body-change events,
  plus jump destinations in the separate instruction instance for code events, then scans
  instruction starts only within the reconstructed selected-function
  intervals rather than rescanning every reference in the program. The focused
  regression
  [`ProcessesFunctionBodyChangedCallbackForContiguousTargetDiscovery`](tests/shared_return_calls_tests.cppm)
  protects the body-change callback contract.
- Priority-398 native work opts into reentry for late `function_added` and
  `code_added` events. The latter mirrors the separate instruction analyzer
  when a later priority decodes a jump source; the focused
  [`ReentersAfterLaterCodeAddition`](tests/shared_return_calls_tests.cppm)
  regression verifies that a late jump to an existing function receives the
  `CALL_RETURN` override.
- [`QueuedSharedReturnFunctionCallbackSeesLaterJumpReference`](../reference/tests/reference_tests.cppm)
  and the Ghidra fixture [`run_ghidra_shared_return.py`](../reference/tests/data/run_ghidra_shared_return.py)
  verify the queued-task timing directly: after `functionDefined()` queues a function callback, the fixture republishes
  an incoming jump reference before draining Ghidra's task queue. The callback creates the jump target and applies
  `CALL_RETURN`, so native function-scope callbacks must query the current reference set rather than filter it by the
  older scheduling-event sequence. This behavior is fixture-verified; the latest full GTA5 run retained the same
  function differential address set, so this is not yet a demonstrated GTA5 mismatch fix.
- Each native instruction retains the mutation sequence of its `code_added`
  event, and each reference retains the sequence when the edge entered the
  context. Function callbacks run their command against current context state,
  matching Ghidra's queued `functionDefined()` behavior. Instruction callback
  selection retains the code-event sequence so code synchronously decoded by a later Reference table callback cannot
  leak into an earlier Shared Return invocation, even though both table
  callbacks finish inside one native Reference analyzer call. Conditional
  incoming-flow checks for instruction callbacks also compare the edge
  sequence, because Reference can add a new edge from an instruction that was
  decoded before the earlier callback. The instruction callback applies that
  visibility test before selecting a known function from an outgoing jump
  edge; otherwise a late computed reference can retroactively widen the old
  callback's contiguous scan interval and create an unrelated neighboring
  function. A function callback instead sees references already present when
  its queued task runs. An empty
  direct-call event list explicitly requests a full-context scan. The regression
  [`PreservesSeparateReferenceTableCallbackScopes`](tests/shared_return_calls_tests.cppm)
  verifies the temporal Listing boundary, and
  [`IgnoresConditionalReferenceAddedAfterCallbackScope`](tests/shared_return_calls_tests.cppm)
  verifies that a later conditional edge from an already-visible instruction
  does not suppress the earlier callback's candidate. Full-context tests still
  reject visible conditional destinations. Incoming jump processing uses the
  same callback cutoff: a reference-only edge added after a selected-target
  command ran cannot be converted by replaying that earlier command. Native
  instruction-derived flow edges remain visible with their code-added source,
  because the event model records their insertion immediately after the code
  mutation even though Ghidra exposes both during the callback. The regression
  [`IgnoresIncomingReferenceAddedAfterSelectedTargetCallback`](tests/shared_return_calls_tests.cppm)
  and the Ghidra `Late Incoming Reference Callback Visibility` fixture verify
  incoming-edge processing. The native
  [`LateJumpReferenceDoesNotSelectAnOldInstructionCallbackTarget`](tests/shared_return_calls_tests.cppm)
  and Ghidra `Late Reference Cannot Widen an Old Instruction Callback` fixture
  verify the target-selection boundary and adjacent candidate outcome.

## Instruction callback fixture evidence

The Ghidra fixture [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py) invokes
Ghidra 12.1.3's `SharedReturnJumpAnalyzer.added()` path in a separate temporary
project. An exported code-added trigger jumps to a seeded function; that
function's adjacent range contains another jump to an unseeded destination.
Ghidra leaves the destination absent immediately after the callback, then
creates it when queued `CreateFunctionCmd` work drains with all boolean
analyzers disabled. The native counterpart is
[`ScansContiguousRangesForNewJumpDestinations`](tests/shared_return_calls_tests.cppm).
Both focused fixtures pass for this callback shape.

The focused late-reference selection fixture shows that a queued native code
callback can otherwise observe a computed reference that Java's earlier
instruction callback did not have, select its existing target, and scan a
neighboring range. The fix restores the callback's saved reference boundary.
This establishes a concrete mechanism capable of creating an extra neighboring
candidate; GTA5's remaining oracle differences still require a post-fix native
run to confirm whether this mechanism accounts for any of them.
## Differences and Risks

- Native analysis options expose `Assume Contiguous Functions Only` and `Allow
  Conditional Jumps` and preserve the Java defaults (contiguous enabled,
  conditional disabled).
- The native scheduler emits `function_body_changed` separately because its
  generic `function_changed` event also covers signatures and modifiers.
  Shared Return Calls treats it as a function-scope trigger, matching the
  `AutoAnalysisManager` route from `FUNCTION_BODY_CHANGED` to
  `functionDefined(entry)`. Bulk function creation and the exact coalescing of
  Java address sets remain scheduler compatibility risks.
- Ghidra registers two analyzer instances under the same display name and
  priority: a one-time-capable function analyzer and a non-one-time instruction
  analyzer. The native port coalesces them into one descriptor while retaining
  distinct event scopes. Their task timing and callback coalescing are not yet
  identical to Ghidra's scheduler. Mapped-memory events must not be expanded
  into a global Shared Return scan; doing so created jump targets absent from
  the matched GTA5 Ghidra trace.
- Cold-entry maps, overlays, symbol-table namespaces, and background-command
  transactions are not present in the shared model. The implementation rejects
  cross-mapped targets and materializes the queued function targets at the end
  of the analyzer callback instead of using Ghidra's background command queue.
  This preserves the candidate-scan state boundary while retaining synchronous
  native event mutations.
- Function body repair is delegated to [`AnalysisContext`](../shared/src/analyzer_context.cppm),
  whose existing `CALL_RETURN` handling mirrors the listing CFG effects.

## Entry-point thunk-placeholder repair fixture

Ghidra's [`EntryPointAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java)
collects one-byte dummy functions, disassembles them, then calls
[`CreateFunctionCmd.fixupFunctionBody()`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java).
That method computes a candidate body before resolving a simple local thunk.
The native prerequisite is
[`DisassembleEntryPointsAnalyzer`](../disassemble_entry_points/src/disassemble_entry_points.cppm);
its body repair delegates to
[`AnalysisContext::rebuild_function_body()`](../shared/src/analyzer_context.cppm).

The fixture [`shared_return_thunk_backward_body_repair.asm`](tests/data/shared_return_thunk_backward_body_repair.asm)
places a local target's conditional branch destination below its one-byte wrapper
placeholder. MASM `PROC FRAME` emits PE unwind metadata; Ghidra imports the
wrapper as a one-address `IMPORTED` function, so the Java probe now exercises
the same provider-placeholder path rather than manufacturing a placeholder.
Ghidra's `getFunctionBody(..., false, ...)` candidate contains the lower target
range, wrapper instruction, and forward target range. After
`fixupFunctionBody()`, Ghidra assigns only the wrapper instruction to the thunk
and retains the lower range on the newly created target. The native regression
[`RepairsThunkPlaceholderWithBackwardTargetBodyRange`](tests/shared_return_calls_tests.cppm)
asserts those same final ranges. This fixture passes on both runtimes, so a
single backward target range does not reproduce the remaining GTA5 mismatch.
The matched six-analyzer CLI profile with provider seeding enabled also produced
two functions on both runtimes and zero oracle errors; cold and warm cache traces
matched the uncached final function bodies. This is fixture evidence only.
The precise GTA5 body discrepancy is already present after native Disassemble
Entry Points has repaired the placeholder and is later edited by Shared Return
Calls; the event ordering and the target's multiple pre-existing body ranges
remain unresolved.

The standalone binary is built by [`tests/data/build.bat`](tests/data/build.bat),
the Java probe is in [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py), and
the recorded Java ranges are in
[`tests/data/test_shared_return_calls.md`](tests/data/test_shared_return_calls.md).

## Native Performance Support

- Outgoing flow relations are resolved through each `InstructionRecord`'s stable reference indices instead of a full relation-vector scan. The single-flow check counts every flow kind, matching `getSingleFlowReferenceFrom()` rather than counting only jump references.
- Ghidra's `RefType.COMPUTED_JUMP` is an unconditional jump (`isJump()` and
  `isUnConditional()` both return true). The native known-target and contiguous
  passes therefore accept a `computed_jump` relation when the instruction has a
  single known flow target; `AnalysisContext::set_flow_override()` changes it
  to `computed_call` and restores the original kind when the override is reset.
- Function body ownership uses a sorted base interval snapshot plus a small mutation overlay. `FunctionBodyMutationObserver` reports committed additions and body changes synchronously; batches are periodically rebuilt from the live function map. The index resolves entries against current bodies and preserves the lowest-entry owner rule for overlapping ranges.
- The invocation-local page index uses a hash lookup only for the queried page key. Owner entry vectors remain sorted, and every candidate is checked against exact live body ranges, preserving deterministic lowest-entry ownership for overlap.
- The contiguous-target phase reports selected scan ranges, instruction counts, accepted targets, and rejection reasons through analyzer progress and OpenTelemetry stage spans. It reconstructs the ordered Java add/delete interval set and reads the ordered instruction map only within those ranges. With conditional jumps disabled, the phase also caches target eligibility: any visible conditional flow reference to a destination suppresses unconditional candidates for that destination before boundary-cache updates. The known-target phase applies the same option while filtering conditional jump sources.
- Candidate function-body traversal uses a contiguous work vector and an address hash set marked at enqueue time. This preserves sorted output while preventing duplicate work items from inflating memory and traversal cost on large control-flow graphs. During the contiguous-target pass, the shared context additionally caches positive stable instruction-map iterators up to a fixed entry cap. It does not cache misses, bypass current function-entry guards, or change reference kinds; cache hit and uncached lookup counts are included in progress snapshots.

## Backward target already owned by a disjoint body range

The GTA5 differential includes a backward jump whose destination is initially
inside a disjoint range of another function's body. The targeted fixture in
[`tests/data/shared_return_backward_body.asm`](tests/data/shared_return_backward_body.asm)
recreates this state with a lower-address target and a later owner entry. The
native regression
[`CreatesBackwardTargetInsideExistingDisjointFunctionBody`](tests/shared_return_calls_tests.cppm)
and the Ghidra setup in
[`tests/data/run_ghidra.py`](tests/data/run_ghidra.py) both start with the
destination claimed by the owner's body and with no exact function at that
address. Both implementations end with the target function created and its
range carved from the owner after the focused work drains. The Ghidra script
captures the exact state immediately after `SharedReturnAnalysisCmd` as well,
because that command can defer function creation. This verifies the isolated
backward-jump/body-overlap result; it does not explain why the full GTA5
Ghidra scheduler leaves its analogous range on the owner. Callback state or
scheduling remains a hypothesis until the corresponding full-run trace is
captured.

## Verification

[`tests/shared_return_calls_tests.cppm`](tests/shared_return_calls_tests.cppm)
covers known targets, computed jumps, inter-function gaps, unconditional
discovery with a conditional sibling (`CreatesContiguousTargetWithConditionalJumpIncomingFlow`),
a conditional-sibling candidate that seeds the previous-function cache
(`ConditionalSiblingCandidateStillSeedsPreviousFunctionBoundary`), and a
forward jump followed by a backward candidate sharing Java's cached function
boundaries (`PreservesCachedPreviousFunctionAcrossForwardJump`),
a single-range source reintroduced by a selected successor's above interval,
selected multi-range owner discovery and rejection of unrelated function-added
events (`CreatesExactEntryInsideExistingFunctionBody`,
`DoesNotRescanUnselectedMultiRangeOwnersOnFunctionAddedEvent`,
`ProcessesFunctionBodyChangedCallbackForContiguousTargetDiscovery`), fallthrough
rejection and terminal-target rejection without a fallthrough predecessor,
overlap handling, CFG rebuild batching, and the distinction between
reference-only events and code-added source scope
(`IgnoresReferenceOnlyEventsAndUsesCodeChangeScope`,
`ScansContiguousRangesForNewJumpDestinations`). Its executable-section IAT case
(`SkipsContiguousTargetsThatAreImportedIatSlots`) protects the external-target
guard against stale computed-jump evidence. The Ghidra fixture report in
[`tests/data/test_shared_return_calls.md`](tests/data/test_shared_return_calls.md)
records one new target function and two `CALL_RETURN` changes from the Java
command. `CreatesBackwardTargetInsideExistingDisjointFunctionBody` protects
the backward-target case where a destination begins inside a disjoint range of
another function and must be carved from that owner's body after target
creation. The shared-context test protects identity-key updates and exact
restoration of `computed_jump` references.
The repeated-candidate lookup-cache case also checks the exact normalized body
and verifies the live progress cache-hit count. Tests never read Markdown at
runtime and use the real PE fixture for provider memory validation. PyGhidra scripts must use
[`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat).

### Orphan source in a function-boundary gap

The small PE in [`tests/data/shared_return_orphan_gap.asm`](tests/data/shared_return_orphan_gap.asm) verifies that the contiguous scan can discover a target from a JMP source that is decoded but not owned by a function. Ghidra's direct command queues the target creation; the follow-up function-added callback then assigns `CALL_RETURN` to the orphan source. The matched script is [`tests/data/run_ghidra_orphan_gap.py`](tests/data/run_ghidra_orphan_gap.py), and the native two-callback case is [`tests/shared_return_calls_tests.cppm`](tests/shared_return_calls_tests.cppm). Both pass. This isolates the Java contract but does not establish the callback scope that caused the GTA5 mismatch.
