# Non-Returning Functions

Ports `FindNoReturnFunctionsAnalyzer.added()`, `detectNoReturn()`,
`targetOnlyCallsNoReturn()`, `setNoFallThru()`, and caller repair behavior from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java`.

## Contract

- Required state: call references, fall-through instructions, and functions.
- Consumes: code, function, and flow events.
- Produces: no-return functions, CALL_RETURN overrides, bookmarks, and flow events.
- Priority: `302`.
- Consumers: Function Body and control-flow clients.

Known PE/runtime and imported names are normalized before matching by the early
`Known Non-Returning Functions` phase. Discovered
no-return functions require the configurable default threshold of three
independent post-call indicators. The listing walk follows decoded fall-through
instructions until a real function, data, missing-code, or control-flow boundary;
it has no arbitrary instruction-count cutoff and guards repeated addresses. A
resolved function call-fixup that explicitly falls through suppresses heuristic
no-return classification for that target. Call references to confirmed
no-return functions receive a `CALL_RETURN` override and caller-body repair.

Golden evidence: [`../non_returning_functions_known/tests/data/`](../non_returning_functions_known/tests/data/)
and [`../non_returning_functions_discovered/tests/data/`](../non_returning_functions_discovered/tests/data/).
Focused regressions also synthesize a post-call indicator after 300 instructions
and combine real fixture evidence with a fall-through call-fixup rule; see
[`tests/non_returning_functions_tests.cppm`](tests/non_returning_functions_tests.cppm).
See [`GHIDRA_PORT.md`](GHIDRA_PORT.md) for original-source references and the
remaining parity limits.
