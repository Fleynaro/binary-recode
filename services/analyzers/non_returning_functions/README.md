# Non-Returning Functions

Ports `FindNoReturnFunctionsAnalyzer.added()`, `detectNoReturn()`,
`targetOnlyCallsNoReturn()`, `setNoFallThru()`, and caller repair behavior from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java`.

## Contract

- Required state: call references, fall-through instructions, and functions.
- Consumes: code, function, flow, and PDB-symbol events.
- Produces: no-return functions, CALL_RETURN overrides, bookmarks, and flow events.
- Priority: `302`.
- Consumers: Function Body and control-flow clients.

Known PE/runtime and imported names are normalized before matching by the early
`Known Non-Returning Functions` phase. Discovered
no-return functions require the configurable default threshold of three
independent post-call indicators. The listing walk follows decoded fall-through
instructions until a real function, data, non-executable missing-code, or
control-flow boundary; a missing instruction inside executable memory is deferred
because another analysis event may still decode it. The walk has no arbitrary
instruction-count cutoff and guards repeated addresses. A
resolved function call-fixup that explicitly falls through suppresses heuristic
no-return classification for that target. Call references to confirmed
no-return functions receive a `CALL_RETURN` override and caller-body repair.
Explicit `no_return` metadata from raw CodeView procedure records is also
authoritative even when name matching is disabled. The analyzer subscribes to
PDB-symbol events so it can apply the call override and rebuild callers after
the later PDB phase publishes that metadata. The DIA-backed provider currently
does not expose this CodeView flag.
The discovered phase also checks incoming call references and applies Ghidra's
same-function guard to post-call data references classified from P-code `LOAD`
and `STORE` operations; unknown access direction does not count as read/write evidence.
Its target-only propagation walks reachable native simple blocks, so unreachable
return instructions do not mask a path that ends at a known no-return target.

Golden evidence: [`../non_returning_functions_known/tests/data/`](../non_returning_functions_known/tests/data/)
and [`../non_returning_functions_discovered/tests/data/`](../non_returning_functions_discovered/tests/data/).
Focused regressions also synthesize an indicator after 300 instructions, compare
same-function versus unrelated-function data references, test reachable versus
unreachable returns in target-only traversal, and combine real fixture evidence
with a fall-through call-fixup rule; see
[`tests/non_returning_functions_tests.cppm`](tests/non_returning_functions_tests.cppm).
The executable-gap regression verifies that a call remains returning while its
mapped fall-through address has not yet been decoded. The analyzer retains the post-call paths that support its heuristic marks. When later decoding makes an intermediate call terminal, it invalidates only the witness paths crossing that call; if the remaining independent evidence no longer meets the threshold, it removes the stale inferred flag, restores returning call flow, and rebuilds affected caller bodies. A multi-call unit regression and the fixture check for `__vcrt_getptd` protect this behavior. A separate unit regression verifies explicit PDB procedure metadata repairs callers even when known-name processing is disabled; the PDB-backed fixture also checks six oracle no-return functions while retaining the returning `__vcrt_getptd` path.
See [`GHIDRA_PORT.md`](GHIDRA_PORT.md) for original-source references and the
remaining parity limits.
