# Ghidra Port Evidence

The port follows `Ghidra/Features/Decompiler/src/main/java/ghidra/app/plugin/core/analysis/DecompilerSwitchAnalyzer.java`
and `Ghidra/Features/Decompiler/src/main/java/ghidra/app/cmd/function/DecompilerSwitchAnalysisCmd.java`.
The implementation is [`src/decompiler_switch_analysis.cppm`](src/decompiler_switch_analysis.cppm),
with fixture verification in [`tests/decompiler_switch_analysis_tests.cppm`](tests/decompiler_switch_analysis_tests.cppm).

## Status

- **Complete:** Uses Ghidra's `AnalysisPriority.CODE_ANALYSIS` priority (`400`). The previous native value (`902`)
  placed switch recovery behind late byte analysis and let repeated speculative events postpone it until cancellation.
  The priority contract is covered by `DecompilerSwitchAnalysis.UsesGhidraCodeAnalysisPriority`.
- **Runtime optimization, behavior preserved:** each invocation scans the instruction listing once to build a sorted
  index of indirect-branch starts. Candidate functions use lower-bound lookups over their exact body intervals, so
  instruction membership in gaps is not widened and functions with no listed branch avoid decompilation. When a
  recovered switch decodes new case instructions, the index is refreshed once before the analyzer checks the same
  function's remaining branches. Bounded progress reports candidate functions examined and instruction records read.
  This replaces a repeated full-listing scan for every candidate while preserving the original branch selection rule.
- **Measured issue and resolution:** the 20-minute GTA5 correctness run exposed that the previous implementation
  traversed all 6,185,189 instruction records for each of 146,358 candidate functions. Grafana showed 17.7 minutes in
  the DSA callback, only five native decompilation attempts, no recovered tables, and no output changes before timeout.
  The indexed lookup and regression coverage address this multiplicative scan; the full oracle pass must be rerun to
  confirm behavior and completion.
- **Complete:** Runs a separate bounded native decompilation for every listed indirect branch in the exact owning body. It accepts structured table destinations only when `RecoveredJumpTableDescription.branch_address` matches that branch, so C switch labels from another dispatch cannot be attributed to it.
- **Complete:** Persists every accepted table destination as an analysis-source computed-jump reference and the observable `switchD` label, rebuilding the owner body after each table so later probes use current ranges. The function's one-time recovery flag is set only after all known branches finish without cancellation or exception.
- **Complete:** `DecompilerSwitchAnalysis.MatchesGhidraBodyRangesForIntegrationSwitchFunctions` compares the recovered ranges for two integration-image switch functions with `functions.json` oracle ranges. Its focused context seeds the neighboring `memcpy_repmovs` function first, matching the manager's PE exception-table boundary setup so `memcpy` cannot claim the adjacent function's bytes.
- **Complete for the targeted GTA5 case:** When a fragmented owner has an indirect dispatch whose short body interval yields no matching table, native retries once to the owner's full body end and still selects only the table whose branch address equals the current dispatch. A direct native probe of GTA5 function `0x1415026D0` confirmed the short bound produced 47 raw instructions and no table; the full-body bound produced 1,078 raw instructions and one table with 126 targets. After the retry, native repaired the body through `0x1415035B8`, added all 126 references, and decoded the nested call at `0x141502B9C` to `0x14150117C`.
- **Complete fixture coverage:** `DecompilerSwitchAnalysis.RecoversSwitchCaseCallOutsideDispatchBodyRange` and `DecompilerSwitchAnalysis.Recovers127EntrySwitchCaseCallOutsideDispatchBodyRange` compare native recovery against Ghidra for an eight-case fragmented switch and a 127-entry table with 126 unique targets. The latter includes local conditional control flow, a shared return block, a direct call in one case, and an executable-memory table. This fixture exercises the output contract; the exact GTA5 graph was needed to trigger the full-body retry path.
- **Partial, conservative completion gate:** Ghidra's `DecompilerSwitchAnalysisCmd.analyzeFunction` in `Ghidra/Features/Decompiler/src/main/java/ghidra/app/cmd/function/DecompilerSwitchAnalysisCmd.java` (under `GHIDRA_SOURCE_DIR`) returns without processing any recovered jump tables when `decompileCompleted()` is false. Native currently does not expose the same decompiler completion state in `DecompilationResult`. To avoid consuming a speculative partial table, the C++ analyzer rejects a recovered table if any executable target lies outside the owner's existing body envelope. The GTA5-shaped [`test_switch_map_fixture.asm`](tests/data/test_switch_map_fixture.asm) reproduces the result: Ghidra reports `Flow exceeded maximum allowable instructions` and leaves the gapped body unchanged; native previously kept only three local targets from a table that also contained executable out-of-envelope addresses and merged the body. The guard now preserves Ghidra's body for this case. It is a target-consistency heuristic, not a port of `decompileCompleted()`, and may conservatively skip valid dispatches that intentionally target another function.
- **Intentional difference:** Does not use printed C labels or whole-function control-flow text as fallback evidence for an individual branch. Those artifacts can describe another dispatch in the same function; a missing structured table is skipped until branch-specific target evidence exists. This can omit tables the native decompiler cannot structure.
- **Runtime optimization, behavior preserved:** each analyzer invocation now decompiles only distinct function entries
  named by that invocation's function-added or function-changed events. The previous implementation revisited every
  eligible function for every event, even when the event concerned one other function. Each eligible function still
  receives switch analysis when its own add/change event is delivered.
- **Partial:** The adapter currently supplies the x86-64 PE register/space description because `AnalysisContext` does not expose its architecture object.
- **Partial:** The public result exposes recovered branch and destination addresses, allowing the analyzer to repair owner bodies without relying on rendered-text parsing. Native case labels and switch-variable normalization metadata remain private and are not exported.
- **Pending:** Expose structured native decompile completion diagnostics and map the Java `decompileCompleted()` contract directly. This would distinguish genuine partial decompilation from valid cross-function switch destinations and replace the current conservative target-envelope guard.
- **Pending:** The analyzer can only recover tables recognized by the native decompiler. Multi-stage tables that the native engine rejects, including branches that produce Ghidra's `Too many branches` warning, still need a dedicated target recovery path.
