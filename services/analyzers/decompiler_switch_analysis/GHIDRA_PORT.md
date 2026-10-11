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
- **Complete:** Uses the existing native decompiler flow and C/control-flow artifacts.
- **Complete:** Persists recovered switch destinations as analysis-source computed-jump references and the observable `switchD` label, then rebuilds the owning body so its exact ranges include those case blocks.
- **Runtime optimization, behavior preserved:** each analyzer invocation now decompiles only distinct function entries
  named by that invocation's function-added or function-changed events. The previous implementation revisited every
  eligible function for every event, even when the event concerned one other function. Each eligible function still
  receives switch analysis when its own add/change event is delivered.
- **Partial:** The adapter currently supplies the x86-64 PE register/space description because `AnalysisContext` does not expose its architecture object.
- **Partial:** The public result exposes recovered branch and destination addresses, allowing the analyzer to repair owner bodies without relying on rendered-text parsing. Native case labels and switch-variable normalization metadata remain private and are not exported.
- **Pending:** A first-class public jump-table result would remove the text-artifact boundary and is required for exact parity on exotic multi-stage tables.
