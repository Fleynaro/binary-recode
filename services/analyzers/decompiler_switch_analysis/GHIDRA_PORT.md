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
- **Intentional difference:** Does not use printed C labels or whole-function control-flow text as fallback evidence for an individual branch. Those artifacts can describe another dispatch in the same function; a missing structured table is skipped until branch-specific target evidence exists. This can omit tables the native decompiler cannot structure.
- **Runtime optimization, behavior preserved:** each analyzer invocation now decompiles only distinct function entries
  named by that invocation's function-added or function-changed events. The previous implementation revisited every
  eligible function for every event, even when the event concerned one other function. Each eligible function still
  receives switch analysis when its own add/change event is delivered.
- **Partial:** The adapter currently supplies the x86-64 PE register/space description because `AnalysisContext` does not expose its architecture object.
- **Partial:** The public result exposes recovered branch and destination addresses, allowing the analyzer to repair owner bodies without relying on rendered-text parsing. Native case labels and switch-variable normalization metadata remain private and are not exported.
- **Pending:** The analyzer can only recover tables recognized by the native decompiler. Multi-stage tables that the native engine rejects, including branches that produce Ghidra's `Too many branches` warning, still need a dedicated target recovery path.
