# Shared Return Calls

Ports the destination-function and jump-reference phases of
[`SharedReturnAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java),
[`SharedReturnJumpAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnJumpAnalyzer.java),
and [`SharedReturnAnalysisCmd.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java).

The analyzer accepts unconditional jump references to existing functions,
including a `COMPUTED_JUMP` when its reference has a known destination. It
rejects function-entry and internal jumps, requires a single flow, and applies
the shared model's `CALL_RETURN` override plus synchronous caller body repair.
The contiguous-target pass mirrors Ghidra's event-scoped `checkAboveFunction()`
and `checkBelowFunction()` address intervals, including their order-sensitive
single-range body deletion. A preceding function body can remain in the scan
set when a selected successor adds its above interval, so source ownership is
not used as a universal rejection rule. Ambiguous multi-flow sites, undecoded
targets, Ghidra `TERMINATOR` targets such as returns, and targets with a decoded
predecessor that falls through remain guarded. Unconditional JMP destinations
are not Ghidra `TERMINATOR` targets even though the decoder marks them as
stopping sequential flow. With `Allow Conditional Jumps` disabled, conditional
jump sources are excluded from candidate scans and conditional jump sources to
known functions are not converted to `CALL_RETURN`. A conditional incoming flow
also disqualifies an unconditional contiguous candidate. Java checks and caches
this destination eligibility before updating its previous/next function-boundary
state; the cache-history fixture verifies that a rejected candidate cannot
change a later candidate's boundary decision.
Missing targets are queued until the scan
ends so one new function cannot
change later candidates' neighbor lookups.
The scan also preserves Ghidra's stateful previous/next function-boundary
caches: a forward jump may advance the cached next entry while a later backward
jump still uses the earlier previous entry until the scan passes that next
entry.
The target-existence and fallthrough checks run after this boundary decision,
matching Java's later `createFunction()` call; an undecoded or fallthrough
candidate can still advance the cache even though no function is created.
For accepted targets, CLI progress also records the cached previous/next
entries and the jump source that last refreshed each cache, so a live oracle
mismatch exposes the boundary decision that produced it.
When the CLI's `trace_addresses` option selects an address, Shared Return also
emits callback-state, scan-scope, candidate-filter, and deferred-creation
checkpoints for it. These identify scan-set membership, decoded flow visibility,
exact function/body ownership, the candidate decision, and the final materialize
result. Replayed callback states are deduplicated; candidate decisions are
persisted immediately, while scope and callback snapshots use the regular
bounded progress-write interval. Candidate membership is looked up in the
address-sorted candidate list so tracing a selected address does not rescan all
jump candidates. Matching structured debug records are sent to
OpenTelemetry only when callback state changes. The checkpoints are
diagnostic-only and do not change candidate acceptance.
The native scan intervals are built after known-target jumps have been repaired,
matching `SharedReturnAnalysisCmd`'s operation order because those repairs can
change the current function bodies.
Function scope uses the exact entries carried by Java's
`FUNCTION_ANALYZER` callback. Ghidra routes both `FUNCTION_ADDED` and
`FUNCTION_BODY_CHANGED` records through `functionDefined(entry)`, so a changed
body schedules another function-discovery pass. Newly added instructions are
handled by the separate `INSTRUCTION_ANALYZER` callback, which only revisits
jumps to existing functions. Reference-only and mapped-memory events do not
trigger Shared Return analysis.
Known PE IAT slots are excluded as local jump targets even when they fall inside
an executable section; the shared context also avoids materializing local
computed-flow references for those external slots.
Per-instruction outgoing-reference indexes avoid
global relation scans, and a bounded body-range overlay keeps jump ownership
current while amortizing full index rebuilds across batches of function
mutations. The shared context also retains a bounded cache of stable decoded
instruction iterators during this analyzer's contiguous-target pass; progress
checkpoints show scanned interval instructions, cache hits, and uncached target
lookups.
The built-in registry preserves Ghidra's two same-name registrations as two
scheduler instances behind the single `Shared Return Calls` option:
`SharedReturnAnalyzer` receives function-added and function-body-changed
callbacks because `AutoAnalysisManager` routes both through `functionDefined()`;
`SharedReturnJumpAnalyzer` receives newly disassembled code. The function
instance also receives the initial full-address-set reanalysis callback that
Ghidra schedules after program import. The standalone combined descriptor
remains available to direct analyzer tests. Reference-only and mapped-memory
events do not widen either scope. Mapped memory is not a Shared Return trigger.
The callback sequence boundary applies both when the instruction callback
selects known functions and when it processes incoming jump edges: a reference
published later cannot select a neighboring scan range or gain `CALL_RETURN`
from the earlier callback. A statically decoded flow edge remains visible with
its code-added instruction even though the native event sequence records the
edge insertion immediately afterward. The two built-in priority-398 instances
re-enter independently for later function and code events, matching the Java
analyzer categories when later priorities create a function or decode a jump
source.
Explicit full-context calls without scheduler events inspect all current
references. The Ghidra fixture separately calls
`SharedReturnJumpAnalyzer.added()` with a code-added jump to an existing
function. The Java command then discovers another unseeded jump in that
function's adjacent range. The native counterpart is
[`ScansContiguousRangesForNewJumpDestinations`](tests/shared_return_calls_tests.cppm).
Function-added and function-body-changed callbacks also inspect the live
listing when they execute; their scan is not capped at the event's original
mutation sequence. [`FunctionBoundaryCallbackSeesCurrentListingState`](tests/shared_return_calls_tests.cppm)
locks this down by adding the jump after recording the selected boundary event.
The staged late-reference fixture verifies that a computed edge published
after the callback remains unmodified; its native counterpart is
[`IgnoresIncomingReferenceAddedAfterSelectedTargetCallback`](tests/shared_return_calls_tests.cppm).
The selection regression stages a late computed edge on an older code callback
and checks that the edge cannot select a function whose neighboring scan would
discover another target. Its Java fixture and native counterpart are
[`verify_late_reference_does_not_select_old_code_callback()`](tests/data/run_ghidra.py)
and [`LateJumpReferenceDoesNotSelectAnOldInstructionCallbackTarget`](tests/shared_return_calls_tests.cppm).

The invocation-local body-owner index uses hashed page lookup while keeping
each page's owner entries sorted and checking exact ranges, so overlapping-body
ownership still selects the lowest entry.

Computed jumps become `computed_call` relations while retaining their original
kind and fallthrough metadata, so resetting the override restores the exact
reference identity. The common context owns this mapping and its round-trip test.

Implementation: [`src/shared_return_calls.cppm`](src/shared_return_calls.cppm)
Build/tests: [`CMakeLists.txt`](CMakeLists.txt)
Build wrapper: [`build.bat`](build.bat)
Focused tests: [`tests/shared_return_calls_tests.cppm`](tests/shared_return_calls_tests.cppm)
Fixture evidence: [`tests/data/`](tests/data/)
Shared parent APIs: [`../shared/`](../shared/)
Port evidence: [`GHIDRA_PORT.md`](GHIDRA_PORT.md)

The orphan-gap fixture in [`tests/data/shared_return_orphan_gap.asm`](tests/data/shared_return_orphan_gap.asm) and [`tests/data/run_ghidra_orphan_gap.py`](tests/data/run_ghidra_orphan_gap.py) covers a decoded JMP whose source is not inside a function. It seeds only the adjacent function boundary, observes the target creation in the first Shared Return pass, then verifies `CALL_RETURN` after the target's function-added callback. The native case is [`CreatesTargetFromOrphanJumpInGapBeforeSelectedFunction`](tests/shared_return_calls_tests.cppm). This reproduces the Java callback contract, but does not establish that the GTA5 mismatch had the same selected-address event.
