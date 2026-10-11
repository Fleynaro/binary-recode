# Ghidra Port Evidence

The port follows `Ghidra/Features/Decompiler/src/main/java/ghidra/app/plugin/core/analysis/DecompilerSwitchAnalyzer.java`
and `Ghidra/Features/Decompiler/src/main/java/ghidra/app/cmd/function/DecompilerSwitchAnalysisCmd.java`.
The implementation is [`src/decompiler_switch_analysis.cppm`](src/decompiler_switch_analysis.cppm),
with fixture verification in [`tests/decompiler_switch_analysis_tests.cppm`](tests/decompiler_switch_analysis_tests.cppm).

## Status

- **Runtime optimization, behavior preserved:** before native decompilation, the analyzer checks whether the candidate's
  bounded entry-to-end interval contains an instruction already listed as an indirect branch. The recovery path later
  requires that same listing evidence before it can add switch references, so candidates without it are skipped.
  TRACE spans report the number excluded by this gate.
- **Complete:** Runs a separate bounded native decompilation for every listed indirect branch in the exact owning body. It accepts structured table destinations only when `RecoveredJumpTableDescription.branch_address` matches that branch, so C switch labels from another dispatch cannot be attributed to it.
- **Complete:** Persists every accepted table destination as an analysis-source computed-jump reference and the observable `switchD` label, rebuilding the owner body after each table so later probes use current ranges. The function's one-time recovery flag is set only after all known branches finish without cancellation or exception.
- **Intentional difference:** Does not use printed C labels or whole-function control-flow text as fallback evidence for an individual branch. Those artifacts can describe another dispatch in the same function; a missing structured table is skipped until branch-specific target evidence exists. This can omit tables the native decompiler cannot structure.
- **Runtime optimization, behavior preserved:** each analyzer invocation now decompiles only distinct function entries
  named by that invocation's function-added or function-changed events. The previous implementation revisited every
  eligible function for every event, even when the event concerned one other function. Each eligible function still
  receives switch analysis when its own add/change event is delivered.
- **Partial:** The adapter currently supplies the x86-64 PE register/space description because `AnalysisContext` does not expose its architecture object.
- **Partial:** The public result exposes recovered branch and destination addresses, allowing the analyzer to repair owner bodies without relying on rendered-text parsing. Native case labels and switch-variable normalization metadata remain private and are not exported.
- **Pending:** The analyzer can only recover tables recognized by the native decompiler. Multi-stage tables that the native engine rejects, including branches that produce Ghidra's `Too many branches` warning, still need a dedicated target recovery path.
