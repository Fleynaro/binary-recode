# Ghidra MCP Report Export

## Task Statement

Support report generation from an already-open, already-analyzed Ghidra program through Ghidra MCP, in addition to the existing headless PyGhidra route. Do not launch analysis in the MCP route. Use the open `test_analyzers_integration.exe` program to generate reports in a separate output directory and compare a couple of reports with `tests/ghidra_analysis_oracle/data/report/analyzers_integration`.

## Execution Timeline

- 2026-10-13 12:54:29 UTC: Created this report before inspecting the Ghidra MCP interface and workspace state.
- Approximately 12:55–12:59 UTC: Inspected available MCP tools and open-program state. Confirmed that `test_analyzers_integration.exe` was open and already analyzed. A direct attempt to run `run_ghidra.py` through the regular GUI MCP provider failed because the GUI was not started with PyGhidra.
- 13:00:21 UTC: First Java adapter compilation through MCP exposed three compile errors (ambiguous method references and `FunctionSignature` conversion); corrected them.
- 13:00:31 UTC: First execution after compilation failed because MCP preserved quotes in script arguments. Changed the adapter to handle quoted and space-separated output paths.
- 13:00:35 UTC: MCP successfully generated the initial sample and full JSON inventory without running automatic analysis.
- 13:01–13:03 UTC: Confirmed that the selected program exposes its executable path, updated the adapter to read it directly, documented the MCP route, and compared reports and JSON against the baseline.
- 13:04:05 UTC: Re-ran the final adapter version through Ghidra MCP successfully; it wrote 10 reports and metadata for 356 local functions.
- 13:04 UTC: Completed final artifact, comparison, ignore-rule, and whitespace checks.
- 13:11:11 UTC: Completed the final report and source-reference review. Total wall-clock duration from report creation was approximately 16 minutes 42 seconds.

## Implementation Details

- Added [RunGhidraMcpReportExport.java](../tests/ghidra_analysis_oracle/data/RunGhidraMcpReportExport.java), a native GhidraScript adapter for a selected open program. It reads the executable path from `currentProgram`, inventories all local functions, writes a bounded Markdown sample, `functions.json`, and `SUMMARY.md`, and never calls Ghidra auto-analysis.
- Updated [run_ghidra.py](../tests/ghidra_analysis_oracle/data/run_ghidra.py) with a module note pointing GUI/MCP users to the native adapter; the Python script remains the headless PyGhidra route.
- Updated [README.md](../tests/ghidra_analysis_oracle/README.md) with the GUI/MCP workflow, its report-only behavior, arguments, and the reason the Python script itself cannot run in a normal GUI instance.
- Generated the ignored output directory `tests/ghidra_analysis_oracle/data/report/ghidra_mcp` with 10 Markdown reports, a 356-function JSON inventory, and a summary.

## Problems and Resolutions

- The normal Ghidra GUI MCP provider could not load `run_ghidra.py`: Ghidra reported that Python was unavailable because the instance was not started with PyGhidra. Resolved by implementing and running a native Java GhidraScript against the same open `Program`; documented the distinction between the two execution routes.
- The first adapter compile failed on two overloaded method references and a `FunctionSignature` value passed where a string was required. Replaced the method references with typed lambdas and serialized the signature explicitly; the next MCP execution compiled.
- MCP retained quote characters in one argument form, causing `InvalidPathException`. The adapter now strips enclosing quotes and joins split path tokens; the successful invocation used the output path without spaces.
- The open program and baseline have the same executable SHA-256 and the same 356 local functions, but 26 JSON entries contain different analyzed prototype metadata. Differences are limited to `signature` (25 entries), `calling_convention` (4), `function_kind` (5), and `is_thunk` (5); instruction and p-code counts, body ranges, and caller/callee counts matched. The MCP task explicitly forbade rerunning analysis, so the open program's existing metadata was preserved.

## Validation

- Ghidra MCP final run on `test_analyzers_integration.exe`: succeeded in 1.38 seconds as reported by MCP; output stated “Automatic analysis was not started.” Wrote 10 reports and reported 356 local functions.
- Parsed `functions.json`: valid JSON, `function_count` equals 356 entries, and the input SHA-256 matches the baseline (`0eb606fc5b1ffbeb8aae32a240ce764c8cf731deefb6a31afc3c7f23db9e5532`). The complete inventory output is ignored by Git.
- Compared `FUN_140001000.md` and `FUN_140001020.md` to baseline. After removing only the expected “report not included in this sample” suffix from links outside the 10-report sample, both reports matched exactly.
- Confirmed no generated report contains a `Memory blocks` heading. Summary timing reported 0.19 s metadata/call-graph collection, 0.24 s sample/decompiler preparation, 0.02 s Markdown, 0.03 s JSON, and 0.48 s total internal report generation. The MCP duration also includes script loading/compilation and bridge overhead.
- `git diff --check` passed for the modified tracked files; Git emitted only its existing LF-to-CRLF working-copy notices. No project build or test suite was run; the requested validation was the Ghidra export and artifact comparison.

## Performance and Process Reflection

- Total wall-clock duration: approximately 16 minutes 42 seconds (12:54:29–13:11:11 UTC). Estimated task time: about 5 minutes investigating MCP and Ghidra provider behavior, 5 minutes implementing and documenting the adapter, and 6 minutes running, checking, and recording the export. MCP script execution/wait time was under 5 seconds across measured calls; the initial Python-provider failure duration was not available in the recorded result.
- The compile and argument-parsing retries took 1.37 seconds and 0.89 seconds respectively. Later MCP exports took 0.56, 1.31, and 1.38 seconds; the final result came from the last run. JSON/report comparisons and `git diff --check` each completed in roughly 1 second.
- No agents, worktrees, builds, or tests were used. The worktree already contained unrelated modifications; only the task report, oracle README, Python module note, and new Java adapter were changed for this task. Generated reports remain ignored.
- A minimal MCP capability probe for the open program's executable path and a short compile-only Java script would reduce future API/argument retries before implementing the full exporter.

## Final Outcome

- Completed the requested MCP report-only export in `data/report/ghidra_mcp` and documented how to use it with any already-open program whose executable file remains accessible.
- The Python `run_ghidra.py` is not directly loadable in a normal GUI instance without PyGhidra; the Java companion is the working GUI/MCP path and produces the same artifact categories without re-analysis.
- Two sampled reports matched their baseline content after accounting for omitted-sample link annotations. The full inventory's call graph and instruction/p-code counts also matched; 26 analyzed prototype/thunk metadata records differ in the existing GUI program and were retained as-is.
- No further work is required for the requested export. If exact equality of those 26 metadata records is needed, it requires comparing or regenerating with a matching analyzed database; no analysis was started here.
