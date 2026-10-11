# Generate All Function Comparison Reports

## Task Statement

Generate complete per-function Markdown report sets in both the PyGhidra oracle output and the native RPC output. The Ghidra script should process every function in the integration executable, and the RPC integration test should request all project functions rather than the previous ten-function sample. Refresh each output directory's summary so it describes the complete generated set.

## Execution Timeline

- 2026-10-10 01:26:57 UTC - Started by inspecting the RPC report-generation integration test and its documentation.
- 2026-10-10 - Changed the RPC report integration test to omit the generation limit, assert every local function is covered, write every returned report, and update RPC documentation.
- 2026-10-10 - Ran the PyGhidra wrapper with `--max-functions 0`; it exported 356 local functions and refreshed the Ghidra summary in 23.84 seconds.

## Implementation Details

- Updated [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) so `FunctionReportGenerationWritesAllOracleStyleFiles` requests `function/reports/generate` without a limit, asserts generated count equals total local function count, validates entry-address order, and writes every returned Markdown document plus a full summary.
- Updated [`runtime/rpc/README.md`](../runtime/rpc/README.md) to describe the all-functions output.
- Regenerated the PyGhidra oracle set in [`analyzers_integration`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration): 356 `FUN_<address>.md` files and a refreshed `SUMMARY.md`.
- Regenerated the native RPC set in [`native-function-report-generation`](../runtime/rpc/tests/reports/native-function-report-generation): 340 `FUN_<address>.md` files and a refreshed `SUMMARY.md`.
- The count difference is explained by the shared native test fixture intentionally excluding `pdb-msdia`, which depends on machine-registered DIA COM; the summary records this analyzer policy. The PyGhidra project has 356 local functions.

## Problems and Resolutions

- The RPC target's Ninja/CMake module scan printed existing `Disagreement of the location` diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`. Compilation and linking continued and the focused test passed, so these were build-graph diagnostics rather than test failures.
- The generated sets contain different function counts (356 Ghidra, 340 native) because the RPC integration fixture excludes `pdb-msdia`; no report generation failed.

## Validation

- `scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --max-functions 0` - exit 0 in 23.84 seconds; output confirmed all 356 local functions were analyzed/exported and the summary was written. Ghidra emitted Java reflective-mutation/deprecation warnings but completed normally.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationWritesAllOracleStyleFiles` - exit 0; focused test passed in 133.52 seconds and CTest reported 3/3 registered RPC-mode tests passed in 133.56 seconds. The command was run once.
- Counted report files after generation: 356 Ghidra reports and 340 native RPC reports; native `SUMMARY.md` reports 340 local functions and 340 generated reports.
- Reviewed the generated summaries and final working-tree diff summary; both output directories contain the complete current report set for their respective analysis configurations.

## Performance and Process Reflection

- Total task wall-clock duration was about 4 minutes 5 seconds (01:26:57-01:31:02 UTC).
- PyGhidra execution took 23.84 seconds. The focused RPC build/test command took about 132 seconds wall-clock, including a 133.56-second CTest phase as reported by CTest. Investigation, edits, and output review accounted for the remaining roughly 89 seconds.
- One focused RPC validation was used instead of the full project suite. The native integration fixture is the narrowest owning test that produces the reports. No formatting or static-analysis command was run.
- Time spent waiting was primarily the RPC integration case decompiling and rendering all 340 functions; it was run once. No retries, setup failures, or parallel-worktree conflicts occurred.
- Future runs can be faster by running the Ghidra and native generators independently when their outputs are needed simultaneously; keeping the native integration test focused avoids unrelated suites.

## Final Outcome

Both requested report sets and their summaries have been regenerated for every function available under each tool's analysis configuration. The RPC integration test now preserves the all-functions generation path for future refreshes. The native set excludes functions that would require the machine-specific DIA analyzer; this is stated in its summary. No other requested work remains.
