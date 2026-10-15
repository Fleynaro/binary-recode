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
  `checkIfCouldHaveFallThruTo()`, and the conditional-target checks in
  `applyTo()`.
- [`SetFlowOverrideCmd.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/cmd/disassemble/SetFlowOverrideCmd.java)
  is represented by `AnalysisContext::set_flow_override()`.

## Transferred Behavior

- Only jumps to an exact existing function entry are converted in the ordinary
  pass; function-entry jumps, same-function internal jumps, conditional jumps,
  and multi-flow instructions are rejected.
- The native shared model converts the jump reference to an unconditional call,
  sets `FlowOverride::call_return`, emits a flow event, and synchronously
  rebuilds the containing caller body.
- The default contiguous-function behavior considers only unconditional jumps
  that cross a known neighboring function boundary before creating a missing
  target function. It ignores jump sources inside single-range function bodies,
  requires exactly one flow relation at the source, rejects destinations with
  conditional incoming flow, and preserves the Java undecoded/terminal/fallthrough
  guard before creating a function.
- Analysis is idempotent and scans references discovered through memory, code,
  reference, and function events.

## Differences and Risks

- The native `AnalysisOptions` currently exposes the analyzer enablement but not
  separate fields for `Assume Contiguous Functions Only` and `Allow Conditional
  Jumps`; this port preserves the Java defaults (contiguous enabled,
  conditional disabled).
- Cold-entry maps, overlays, symbol-table namespaces, and background-command
  transactions are not present in the shared model. The implementation rejects
  cross-mapped targets and uses synchronous event mutations instead.
- Function body repair is delegated to [`AnalysisContext`](../shared/src/analyzer_context.cppm),
  whose existing `CALL_RETURN` handling mirrors the listing CFG effects.

## Native Performance Support

- Outgoing flow relations are resolved through each `InstructionRecord`'s stable reference indices instead of a full relation-vector scan. The single-flow check counts every flow kind, matching `getSingleFlowReferenceFrom()` rather than counting only jump references.
- Function body ownership uses a sorted base interval snapshot plus a small mutation overlay. `FunctionBodyMutationObserver` reports committed additions and body changes synchronously; batches are periodically rebuilt from the live function map. The index resolves entries against current bodies and preserves the lowest-entry owner rule for overlapping ranges.
- The invocation-local page index uses a hash lookup only for the queried page key. Owner entry vectors remain sorted, and every candidate is checked against exact live body ranges, preserving deterministic lowest-entry ownership for overlap.
- The contiguous-target phase reports candidate counts and rejection reasons through analyzer progress callbacks. Before body discovery, it mirrors the source-scan boundary rule, rejects multiple source flows, memoizes conditional destinations, and checks for undecoded, terminal, or fallthrough-reachable targets. These checks are correctness gates as well as performance controls: the expensive body traversal runs only for candidates eligible under the Java defaults.
- Candidate function-body traversal uses a contiguous work vector and an address hash set marked at enqueue time. This preserves sorted output while preventing duplicate work items from inflating memory and traversal cost on large control-flow graphs. During the contiguous-target pass, the shared context additionally caches positive stable instruction-map iterators up to a fixed entry cap. It does not cache misses, bypass current function-entry guards, or change reference kinds; cache hit and uncached lookup counts are included in progress snapshots.

## Verification

[`tests/shared_return_calls_tests.cppm`](tests/shared_return_calls_tests.cppm)
hardcodes the fixture addresses and the expected one-row `CALL_RETURN` delta
from [`tests/data/test_shared_return_calls.md`](tests/data/test_shared_return_calls.md).
The repeated-candidate lookup-cache case also checks the exact normalized body
and verifies the live progress cache-hit count. Tests never read Markdown at
runtime and use the real PE fixture for provider memory validation. PyGhidra scripts must use
[`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat).
