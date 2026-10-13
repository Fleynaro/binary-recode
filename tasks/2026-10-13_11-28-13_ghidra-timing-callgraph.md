# Ghidra Analysis Timing and Call Graph Counts

## Task Statement

Extend the Ghidra analysis oracle summary with detailed timing for executable import/setup, Ghidra's automatic analysis, and report generation so the analysis duration can be compared with ReCode. Add per-function counts of called and calling functions to the complete JSON inventory. In each Markdown function report, show those counts in the Call relationships section before its collapsible relationship lists, using the same concise style as the Low p-code instruction counts.

## Execution Timeline

- 2026-10-13 11:28:13 UTC: Created this execution report before inspecting the current implementation.
- 2026-10-13: Confirmed the existing summary had one combined elapsed-time figure and the function reports queried caller/callee lists only inside their collapsible section.
- 2026-10-13: Added separate timers for Ghidra project setup/import, analyzer configuration, `project.analyze()`, metadata/call-graph collection, Markdown generation, JSON generation, database save, report generation, and the Ghidra pipeline. Cached local caller/callee data is now shared by JSON and Markdown output.
- 2026-10-13: Updated the README and confirmed the updated CLI loads successfully with `--help`.
- 2026-10-13: Regenerated all 356 Markdown reports and `functions.json` from the default executable. Verified caller/callee reciprocity totals and inspected report count placement.

## Implementation Details

- Updated [`tests/ghidra_analysis_oracle/data/run_ghidra.py`](../tests/ghidra_analysis_oracle/data/run_ghidra.py) to time `project.analyze()` separately from setup and output generation, then include the stage breakdown in `SUMMARY.md`.
- Added unique local `called_function_count` and `calling_function_count` values to every function JSON entry and to each Markdown report before the collapsible relationship lists. Failed queries produce a null count and diagnostics rather than a misleading zero.
- Documented timing scope, local call-graph count semantics, and error representation in [`tests/ghidra_analysis_oracle/README.md`](../tests/ghidra_analysis_oracle/README.md).
- Regenerated the ignored local snapshot in `tests/ghidra_analysis_oracle/data/report/analyzers_integration`.

## Problems and Resolutions

- Ghidra/JDK emitted reflective-access and deprecated-API warnings at startup. They were non-blocking; the full export exited successfully.
- Git printed LF-to-CRLF conversion warnings for the edited README and Python file. Both diff checks passed without whitespace errors.

## Validation

- `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --help` — passed once; the modified source parsed and existing CLI options remain available.
- `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --max-functions 0` — passed once; runner wall time was 29.58 seconds. Exported 356 functions. `SUMMARY.md` reports: project setup/import 6.25 s; pre-analysis inventory/configuration 0.07 s; `project.analyze()` 11.47 s; metadata/call graph 0.53 s; Markdown 4.32 s; JSON 0.01 s; total report generation 4.85 s; program save 0.05 s; pipeline through artifacts 22.93 s.
- PowerShell parsed `functions.json`: 356 functions, 585 called edges summed across entries and 585 calling edges, 0 relationship query errors, and 0 unavailable counts. The equal totals provide a reciprocal local call-graph check for this executable.
- Inspected a generated Markdown function with non-zero relationships: its called/calling counts matched JSON and appeared before `<details>`. Confirmed all 356 Markdown reports were present and none contained `Memory blocks`.
- `git diff --check` — passed with only expected line-ending conversion warnings. No C++ build or test suite was run; the requested report regeneration was run directly.

## Performance and Process Reflection

- Total task duration was 3 minutes 54 seconds at the final clock snapshot, 2026-10-13 11:32:07 UTC, measured from the 11:28:13 UTC start. Approximate phase allocation: inspection 40 seconds, implementation/documentation 1 minute 30 seconds, full export 29.58 seconds, and final artifact review/reporting about 1 minute 15 seconds.
- The CLI check completed in under a second; the JSON/report inspection command group took about 3.5 seconds. The Ghidra export ran once with no retries. The exported timing stage measurements are recorded above.
- No C++ build/tests, agents, worktrees, or parallel-work conflicts occurred. The full export printed one progress line per function; a concise progress option would make future large exports easier to review.

## Final Outcome

- Completed the timing breakdown and caller/callee counts in `SUMMARY.md`, `functions.json`, and all generated function reports. The call graph has matching caller/callee edge totals for this run and no failed relationship queries. README documentation is current; generated artifacts remain local and ignored.
