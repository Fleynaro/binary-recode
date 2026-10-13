# Export and Compare the Complete Ghidra MCP Report Set

## Task Statement

Use the Ghidra MCP Java report exporter to generate reports for every function in the already analyzed `test_analyzers_integration.exe` program under `tests/ghidra_analysis_oracle/data/report/ghidra_mcp`. Do not run Ghidra analysis. Use a temporary comparison script to compare every generated function report with `tests/ghidra_analysis_oracle/data/report/analyzers_integration`; the reports are expected to match exactly.

## Execution Timeline

- 2026-10-13 13:18:36 UTC: Created this report before inspecting the current Ghidra instance or running the full export.
- 13:18 UTC: Confirmed the current program was `test_analyzers_integration.exe`, already analyzed, with 408 total functions reported by MCP.
- 13:18:53 UTC: Ran the Java exporter with `max-functions=0`; it wrote reports for 356 local functions and stated that automatic analysis was not started. MCP reported 3.78 seconds.
- 13:19 UTC: A temporary byte-by-byte comparison found 356 reports on each side, with no missing or extra files, 202 exact matches, and 154 differences.
- 13:20–13:22 UTC: Classified the differences by report section. Fixed signed hexadecimal formatting for negative p-code constants and reran the full Java export; MCP reported 4.22 seconds.
- 13:23 UTC: Repeated the exact comparison. It found 243 byte-identical reports, 113 differing reports, no missing or extra files; caller/callee and p-code sections matched in all reports.
- 13:24:04 UTC: Confirmed the program remains analyzed (`analyzing=false`, `analyzed=true`) and completed this report. Total wall-clock duration was approximately 5 minutes 28 seconds.

## Implementation Details

- Re-exported all local functions into `tests/ghidra_analysis_oracle/data/report/ghidra_mcp` using [RunGhidraMcpReportExport.java](../tests/ghidra_analysis_oracle/data/RunGhidraMcpReportExport.java) with `max-functions=0`.
- Corrected the Java p-code constant renderer to preserve the Python oracle's signed hexadecimal representation for negative constants. This removed all low-p-code section differences.
- Created and ran a temporary PowerShell byte comparator at `tasks/compare_ghidra_mcp_reports.ps1`, then removed it after collecting the results.

## Problems and Resolutions

- The first comparison showed 72 reports with low-p-code differences. Inspection identified negative constant formatting (`0x-1` in the baseline versus `0xFFFFFFFFFFFFFFFF` in Java output). Updated the renderer to match the Python oracle; the repeat comparison showed zero low-p-code differences.
- An initial attempt to create and delete the temporary comparator in one PowerShell command was rejected by the command runner. Created it as a workspace temporary file, executed it, and removed it with a focused patch.
- Exact equality still does not hold: 26 reports differ in Function information and 91 differ in decompiled C. Call relationships match in every report. These remaining differences are in analyzed signatures/thunk flags and decompiler-provided local names, stack variables, or symbols from the currently open program. No analysis was run, consistent with the established report-only MCP workflow.

## Validation

- Ghidra MCP export, first run: success, 356 reports from 356 local functions, 3.78 seconds; MCP output explicitly confirmed no automatic analysis.
- Ghidra MCP export after p-code correction: success, 356 reports from 356 local functions, 4.22 seconds; no automatic analysis.
- Temporary byte-level comparison against `data/report/analyzers_integration`: 356 baseline reports, 356 generated reports, 243 exact byte matches, 113 content differences, zero missing and zero extra reports.
- Section comparison: 26 Function information differences, zero Call relationships differences, zero Low p-code differences, and 91 Decompiled C differences. Sections can overlap within one report.
- Read-only MCP analysis status confirmed `analyzing=false` and `analyzed=true`. No build or test suite was run; the requested check was the export and byte comparison.

## Performance and Process Reflection

- Total wall-clock duration: approximately 5 minutes 28 seconds (13:18:36–13:24:04 UTC). Estimated effort was about 1.5 minutes inspecting and classifying output, 0.5 minutes correcting the formatter, 1.5 minutes exporting and comparing, and 2 minutes documenting and reviewing results.
- Measured Ghidra export durations were 3.78 and 4.22 seconds. Exact comparison runs took roughly 4–6 seconds; a classifier pass was also repeated after one command returned without its session identifier. No long analysis or build was started.
- No agents or worktrees were used. The temporary comparator was removed. The generated report directory remains Git-ignored as intended.
- A future exact comparison needs the same analyzed database state as the baseline; the report-only exporter cannot recreate analysis-derived prototypes, stack locals, or symbols without running analysis or opening the matching saved project.

## Final Outcome

- Generated the complete 356-report set in the requested output directory and corrected the Java p-code formatting so all low-p-code sections and all call-relationship sections match the baseline exactly.
- The requested byte-for-byte equality was not achieved: 113 function reports still differ in Function information and/or decompiled C because the open analyzed program's stored analysis metadata differs from the baseline's. This remains unresolved without using a matching analyzed database or rerunning analysis; analysis was not started here.
