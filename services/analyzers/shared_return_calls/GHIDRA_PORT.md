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
  filters conditional jump sources; a separate unconditional contiguous
  candidate is still processed even when a conditional reference also reaches
  its destination. The native port follows that source-level option. Java also
  rejects an undecoded target, a Ghidra `RefType.TERMINATOR` target (for example,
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
- Analysis is idempotent and preserves the two Java callback contracts in one
  native descriptor. `SharedReturnAnalyzer` receives function-added and
  function-body-changed address sets and passes those sets to
  `SharedReturnAnalysisCmd`; `SharedReturnJumpAnalyzer` receives newly added
  code, examines references whose sources are in that code set, and passes
  matching function entries to the command. Reference-only and mapped-memory
  events do not schedule either Java analyzer. The native port selects exact
  entries for function events and jump destinations for code events, then
  scans instruction starts only within the reconstructed selected-function
  intervals rather than rescanning every reference in the program.

## Differences and Risks

- Native analysis options expose `Assume Contiguous Functions Only` and `Allow
  Conditional Jumps` and preserve the Java defaults (contiguous enabled,
  conditional disabled).
- The native scheduler represents Ghidra's `FUNCTION_BODY_CHANGED` as a
  separate `function_body_changed` event, because its generic
  `function_changed` event also covers signatures and modifiers that do not
  wake Ghidra function analyzers. Function-added and body-changed callbacks
  currently select exact function entries. Ghidra passes the changed address
  set to `SharedReturnAnalyzer.added()`, which can contain a wider range; exact
  native entry selection is equivalent for current function lifecycle events
  but remains a compatibility risk for future bulk body updates.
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

## Native Performance Support

- Outgoing flow relations are resolved through each `InstructionRecord`'s stable reference indices instead of a full relation-vector scan. The single-flow check counts every flow kind, matching `getSingleFlowReferenceFrom()` rather than counting only jump references.
- Ghidra's `RefType.COMPUTED_JUMP` is an unconditional jump (`isJump()` and
  `isUnConditional()` both return true). The native known-target and contiguous
  passes therefore accept a `computed_jump` relation when the instruction has a
  single known flow target; `AnalysisContext::set_flow_override()` changes it
  to `computed_call` and restores the original kind when the override is reset.
- Function body ownership uses a sorted base interval snapshot plus a small mutation overlay. `FunctionBodyMutationObserver` reports committed additions and body changes synchronously; batches are periodically rebuilt from the live function map. The index resolves entries against current bodies and preserves the lowest-entry owner rule for overlapping ranges.
- The invocation-local page index uses a hash lookup only for the queried page key. Owner entry vectors remain sorted, and every candidate is checked against exact live body ranges, preserving deterministic lowest-entry ownership for overlap.
- The contiguous-target phase reports selected scan ranges, instruction counts, accepted targets, and rejection reasons through analyzer progress and OpenTelemetry stage spans. It reconstructs the ordered Java add/delete interval set and reads the ordered instruction map only within those ranges; conditional-flow policy is applied to each candidate source, matching `SharedReturnAnalysisCmd`.
- Candidate function-body traversal uses a contiguous work vector and an address hash set marked at enqueue time. This preserves sorted output while preventing duplicate work items from inflating memory and traversal cost on large control-flow graphs. During the contiguous-target pass, the shared context additionally caches positive stable instruction-map iterators up to a fixed entry cap. It does not cache misses, bypass current function-entry guards, or change reference kinds; cache hit and uncached lookup counts are included in progress snapshots.

## Verification

[`tests/shared_return_calls_tests.cppm`](tests/shared_return_calls_tests.cppm)
covers known targets, computed jumps, inter-function gaps, conditional-call
incoming-flow rejection (`RejectsContiguousTargetWithConditionalCallIncomingFlow`),
a forward jump followed by a backward candidate sharing Java's cached function
boundaries (`PreservesCachedPreviousFunctionAcrossForwardJump`),
a single-range source reintroduced by a selected successor's above interval,
selected multi-range owner discovery and rejection of unrelated function-added
events (`CreatesThunkTargetFromFunctionAddedCallbackAndMultiRangeBody`,
`DoesNotRescanUnselectedMultiRangeOwnersOnFunctionAddedEvent`), fallthrough
rejection and terminal-target rejection without a fallthrough predecessor,
overlap handling, CFG rebuild batching, and the distinction between
reference-only events and code-added source scope
(`IgnoresReferenceOnlyEventsAndUsesCodeChangeScope`,
`ScansContiguousRangesForNewJumpDestinations`). Its executable-section IAT case
(`SkipsContiguousTargetsThatAreImportedIatSlots`) protects the external-target
guard against stale computed-jump evidence. The Ghidra fixture report in
[`tests/data/test_shared_return_calls.md`](tests/data/test_shared_return_calls.md)
records one new target function and two `CALL_RETURN` changes from the Java
command. The shared-context test protects identity-key updates and exact
restoration of `computed_jump` references.
The repeated-candidate lookup-cache case also checks the exact normalized body
and verifies the live progress cache-hit count. Tests never read Markdown at
runtime and use the real PE fixture for provider memory validation. PyGhidra scripts must use
[`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat).
