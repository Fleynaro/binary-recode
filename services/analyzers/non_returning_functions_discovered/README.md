# Non-Returning Functions - Discovered

This analyzer infers no-return behavior from repeated call-site indicators and repairs affected caller flow as the listing grows. It is the heuristic sibling of [Non-Returning Functions - Known](../non_returning_functions_known/README.md), which applies authoritative catalog names at an earlier priority.

## Navigation

- [`CMakeLists.txt`](CMakeLists.txt) defines `analyzer_non_returning_functions_discovered` and its focused GoogleTest executable.
- [`build.bat`](build.bat) selects only this analyzer and its tests through the root wrapper.
- [`src/`](src/README.md) contains the discovered analyzer module.
- [`tests/`](tests/README.md) covers thresholds, evidence boundaries, call-fixup precedence, cancellation, reconciliation, PE provider removal, reentry after call-flow changes, and per-target flow-repair reentry.
- [`tests/data/`](tests/data/README.md) contains the CRT-free x64 PE fixture and its Ghidra report.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records Java behavior, compatibility mappings, partial areas, and risks.
- The parent [analyzers architecture](../ANALYZER_ARCHITECTURE.md) documents scheduler ordering and related analyzers. Shared models and indexes are in [`../shared/`](../shared/README.md).

## Inputs and behavior

The analyzer is Ghidra's priority-302 instruction analyzer. It consumes newly defined code and native flow-change reentry, then reads accumulated references, functions, and external-symbol state while evaluating post-call indicators. It counts distinct caller evidence against `AnalysisOptions::non_return_threshold` (default `3`), marks accepted targets, updates call flow, and optionally adds bookmarks. External-symbol, reference, function, and PDB changes do not independently schedule this analyzer in Ghidra. Ghidra maps flow-override and fallthrough changes back to code-analysis callbacks; the native manager keeps `flow_changed` as that reentry signal. With `non_returning_repair_flow_damage` enabled, it also clears bounded decoded jump, ordinary-call, and fallthrough paths made unreachable by terminal calls, removes functions whose entries are cleared, and retains enough state to restore removed Listing code if the inferred no-return result is retracted.

After each no-return target's call fallthroughs are repaired, the analyzer yields to already queued callbacks with a numerically earlier priority before moving to the next target. This mirrors Ghidra's per-target `ClearFlowAndRepairCmd` calling `AutoAnalysisManager.startAnalysis()` from inside the active task. The intermediate Listing state is observable to nested callbacks, as tested by a two-target fixture. Nested JSONL invocation records preserve start/finish nesting. The native yield currently runs analyzer callbacks only; deferred manager commands remain with the outer scheduler.

Caller-body rebuilds preserve the insertion order of incoming call references. Ghidra's `FindNoReturnFunctionsAnalyzer.fixCallingFunctionBody()` walks `ReferenceManager.getReferencesTo(target)` and skips callers already covered by an earlier body repair; native keeps the first reference occurrence for each caller entry. [`RebuildsCallersInReferenceManagerOrder`](tests/non_returning_functions_discovered_tests.cppm) protects this order with callers whose addresses are intentionally out of sequence.

The analyzer also yields once after publishing inferred `CALL_RETURN` flow changes and before clearing newly unreachable Listing code. This preserves the state visible to higher-priority function callbacks between flow override and flow-damage repair. The focused integration regression verifies that the candidate instruction and call reference are still visible at that callback boundary, then are removed by repair afterward.

The production target depends on `ReCode::AnalyzerShared`. It uses the shared call-fixup properties and reference/body indexes; its tests also link the call-fixup, entry-point disassembly, and subroutine-reference modules. It adds no third-party package.

## Focused validation

Run `.\build.bat non_returning_functions_discovered --test` from the repository root or this directory. The Ghidra-generated PE fixture is in [`tests/data/`](tests/data/); the native test cases construct additional small listings to isolate each evidence rule.
