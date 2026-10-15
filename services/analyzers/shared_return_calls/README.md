# Shared Return Calls

Ports the destination-function and jump-reference phases of
[`SharedReturnAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java),
[`SharedReturnJumpAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnJumpAnalyzer.java),
and [`SharedReturnAnalysisCmd.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java).

The analyzer accepts only direct unconditional jump references to existing
functions, rejects function-entry and internal jumps, requires a single flow,
and applies the shared model's `CALL_RETURN` override plus synchronous caller
body repair. Its contiguous-target pass follows Ghidra's scan boundaries and
skips sources inside single-range function bodies, ambiguous multi-flow sites,
targets with conditional incoming flow, and targets that may be reachable by
fallthrough. These guards avoid expensive body discovery for candidates the
original command would reject. Per-instruction outgoing-reference indexes avoid
global relation scans, and a bounded body-range overlay keeps jump ownership
current while amortizing full index rebuilds across batches of function
mutations. The shared context also retains a bounded cache of stable decoded
instruction iterators during this analyzer's contiguous-target pass; progress
checkpoints show cache hits and uncached target lookups.
The invocation-local body-owner index uses hashed page lookup while keeping
each page's owner entries sorted and checking exact ranges, so overlapping-body
ownership still selects the lowest entry.

Implementation: [`src/shared_return_calls.cppm`](src/shared_return_calls.cppm)
Build/tests: [`CMakeLists.txt`](CMakeLists.txt)
Build wrapper: [`build.bat`](build.bat)
Focused tests: [`tests/shared_return_calls_tests.cppm`](tests/shared_return_calls_tests.cppm)
Fixture evidence: [`tests/data/`](tests/data/)
Shared parent APIs: [`../shared/`](../shared/)
Port evidence: [`GHIDRA_PORT.md`](GHIDRA_PORT.md)
