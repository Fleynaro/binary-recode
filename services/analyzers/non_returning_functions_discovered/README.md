# Non-Returning Functions - Discovered

This analyzer infers no-return behavior from repeated call-site indicators and repairs affected caller flow as the listing grows. It is the heuristic sibling of [Non-Returning Functions - Known](../non_returning_functions_known/README.md), which applies authoritative catalog names at an earlier priority.

## Navigation

- [`CMakeLists.txt`](CMakeLists.txt) defines `analyzer_non_returning_functions_discovered` and its focused GoogleTest executable.
- [`build.bat`](build.bat) selects only this analyzer and its tests through the root wrapper.
- [`src/`](src/README.md) contains the discovered analyzer module.
- [`tests/`](tests/README.md) covers thresholds, evidence boundaries, call-fixup precedence, cancellation, reconciliation, and PE provider removal during the implemented `Repair Flow Damage` pass.
- [`tests/data/`](tests/data/README.md) contains the CRT-free x64 PE fixture and its Ghidra report.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records Java behavior, compatibility mappings, partial areas, and risks.
- The parent [analyzers architecture](../ANALYZER_ARCHITECTURE.md) documents scheduler ordering and related analyzers. Shared models and indexes are in [`../shared/`](../shared/README.md).

## Inputs and behavior

The analyzer consumes code, external-symbol, reference, function, PDB-symbol, and flow-change events. It evaluates post-call indicators, counts distinct caller evidence against `AnalysisOptions::non_return_threshold` (default `3`), marks accepted targets, updates call flow, optionally adds bookmarks, and revisits its own evidence when later listing changes invalidate an earlier heuristic result. The priority-302 pass requests re-entry for later `code_added` and `flow_changed` events. Ghidra maps flow-override and fallthrough changes back to code-analysis callbacks, so this keeps call evidence current after lower-priority analyses change control flow. With `non_returning_repair_flow_damage` enabled, it also clears bounded decoded jump/fallthrough paths made unreachable by terminal calls, retaining enough state to restore removed Listing code if the inferred no-return result is retracted.

The production target depends on `ReCode::AnalyzerShared`. It uses the shared call-fixup properties and reference/body indexes; its tests also link the call-fixup, entry-point disassembly, and subroutine-reference modules. It adds no third-party package.

## Focused validation

Run `.\build.bat non_returning_functions_discovered --test` from the repository root or this directory. The Ghidra-generated PE fixture is in [`tests/data/`](tests/data/); the native test cases construct additional small listings to isolate each evidence rule.
