# Ghidra Port Evidence: Discovered No-Return Functions

## Original sources studied

Source paths below are relative to `GHIDRA_SOURCE_DIR`.

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java` supplies analyzer registration, threshold and repair options, `detectNoReturn()`, `checkNonReturningIndicators()`, flow-target selection, marking, and caller-body repair.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/NoReturnFunctionAnalyzer.java` supplies authoritative known-name state that must not be reclassified as heuristic evidence.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/clear/ClearFlowAndRepairCmd.java` supplies the optional damaged-flow clearing/reanalysis operation.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java` and `FlowType.java` distinguish pure fall-through references from flows that merely allow a fall-through edge.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/SimpleBlockModel.java` and the block/flow APIs define reachable target-only behavior.

The native implementation is [`src/non_returning_functions_discovered.cppm`](src/non_returning_functions_discovered.cppm), with shared indexes and lookup helpers in [`../shared/src/non_returning_support.cppm`](../shared/src/non_returning_support.cppm). Focused tests and the generated fixture are linked from [`tests/README.md`](tests/README.md); CMake and the root build wrapper are [`CMakeLists.txt`](CMakeLists.txt) and [`build.bat`](build.bat).

## Transferred behavior

- **Complete within the current listing model:** priority `302`, code/reference/function/PDB/flow event inputs, an independent-caller threshold defaulting to `3`, x86 `INT3` evidence, incoming call and qualifying read/write reference indicators, pure fall-through traversal, and call-flow/body updates for accepted targets.
- **Evidence boundaries:** the implementation excludes unresolved external IAT operand references as heuristic flow targets, honors explicit returning call-fixup metadata, stops fall-through checks at the next function entry or data, and scopes target-only proof to functions that first presented suspicious call evidence.
- **Incremental scheduling adaptation:** it defers executable decode gaps and retains its own evidence witnesses so later events can invalidate stale inferences and restore callers. This is necessary because the native scheduler runs against a progressively changing listing.
- **Telemetry and benchmark visibility:** bounded counters report references and instruction work, candidate/evidence totals, retractions, cancellation, and caller repairs. The CLI observer sees committed function changes synchronously for live oracle verification.

## Partial, different, and pending behavior

- **Repair Flow Damage option — partial parity:** Native exposes `AnalysisOptions::non_returning_repair_flow_damage` with Ghidra's default `true`. After terminalizing known no-return call sites, it walks affected decoded flow and removes unreferenced default-source PE provider entries that lie inside that damaged path. This matches the GTA5 removal case covered by the overlapping `.pdata` fixture. It does not reproduce all of `findRepairLocations()` or `ClearFlowAndRepairCmd`: instruction/data clearing, bad-bookmark cleanup, protected-location unions, disassembly repair, and every processor-specific block-model case remain pending.
- **Partial `SimpleBlockModel` parity:** native target-only proof traverses its reachable `Function.simple_blocks` and the supported call/jump edges. It does not reproduce every processor-specific `CodeBlock` flow type or every destination-iterator edge case.
- **Partial listing behavior:** executable addresses with no decoded instruction are deferred to later callbacks instead of becoming durable evidence. This avoids false positives during staged decoding but may leave an undecodable target unclassified.
- **Partial processor coverage:** native recognizes `INT3` for x86/AMD64 PE machine values; Ghidra uses language processor identity. Other processor aliases and processor-specific indicators remain pending.
- **Native-only adaptations:** parallel read-only evidence scanning is opt-in and merges results back in source order. Ghidra's analyzer is serial. PDB no-return flags are consumed when supplied by the native raw CodeView parser; the DIA projection does not currently expose that flag.
- **Not transferred:** Ghidra's reason-list UI model and its location-specific analyzer table are not surfaced in native output. The benchmark CLI records aggregate progress and detailed oracle mismatches, not the entire Java `NoReturnLocations` table.

The port remains partial and is not described as equivalent to the original Java implementation. Existing tests cover many decision boundaries but do not replace matched full-profile validation.

## Parameters and defaults

Ghidra registers `Function Non-return Threshold` (`3`), `Create Analysis Bookmarks` (`true`), and `Repair Flow Damage` (`true`). Native exposes `non_return_threshold`, `create_analysis_bookmarks`, and `non_returning_repair_flow_damage` with the same defaults. The repair option currently controls the implemented provider-entry cleanup subset described above.

## Focused validation and follow-up

- Focused native target: `.\build.bat non_returning_functions_discovered --test`.
- Fixture source and Ghidra report: [`tests/data/test_non_returning_functions_discovered.cpp`](tests/data/test_non_returning_functions_discovered.cpp) and [`tests/data/test_non_returning_functions_discovered.md`](tests/data/test_non_returning_functions_discovered.md).
- Ghidra fixture runner: [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py), invoked through `scripts/run_ghidra_python.bat`.
- Shared support source and build registration: [`../shared/src/non_returning_support.cppm`](../shared/src/non_returning_support.cppm) and [`../shared/CMakeLists.txt`](../shared/CMakeLists.txt). 
- Flow-repair regression: [`tests/data/test_non_returning_repair_flow.asm`](tests/data/test_non_returning_repair_flow.asm), [`tests/data/build_repair_flow.bat`](tests/data/build_repair_flow.bat), and [`tests/non_returning_functions_discovered_tests.cppm`](tests/non_returning_functions_discovered_tests.cppm).

Next parity work should cover fall-through damage that requires instruction clearing, protected locations, and re-disassembly; keep these gaps explicit while using fixture-first checks against an exact analyzer selection.
