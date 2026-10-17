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
jump sources are excluded; a separate unconditional contiguous candidate is not
vetoed just because a conditional edge also reaches its destination. Missing
targets are queued until the candidate scan ends so one new function cannot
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
The native scan intervals are built after known-target jumps have been repaired,
matching `SharedReturnAnalysisCmd`'s operation order because those repairs can
change the current function bodies.
Function-added and function-body-changed work uses the exact entries carried
by that callback; it does not reopen unrelated existing functions. Mapped
memory events do not trigger Shared Return analysis.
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
The native descriptor combines Ghidra's two same-name analyzer registrations:
`SharedReturnAnalyzer` handles function additions and body changes, while
`SharedReturnJumpAnalyzer` handles newly disassembled code. The event kinds
remain distinct in the native event batch. If both scopes arrive together, the
analyzer resolves their target functions separately, builds independent scan
sets, and starts a fresh boundary cache for each scope. Mapped memory is not a
Shared Return trigger.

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
