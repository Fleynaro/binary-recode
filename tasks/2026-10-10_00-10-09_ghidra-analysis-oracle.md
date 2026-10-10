# Ghidra Analysis Oracle Snapshot

## Task Statement

Create a repository-wide Ghidra-backed analysis snapshot under a descriptive replacement for `tests/diff`. Add a Python script in its `data` directory that loads the already-built `services/analyzers/tests/data/test_analyzers_integration.exe`, enables the same full analyzer set as the existing integration Ghidra script, waits for analysis to finish, and exports every analyzed function to a Markdown file named `FUN_{address}.md` under `data/report/analyzers_integration/`, regardless of the function's symbol name. Each function report must include general information (address, name, memory region/range, and related details), readable low p-code, and decompiled C. Also create a detailed summary with function count, Ghidra version, processor architecture, analyzers and their parameters, executable identity, and other useful run metadata. For this initial delivery, run the script through `scripts/run_ghidra_python.bat` and generate reports for 10 functions as a sample.

## Execution Timeline

- 2026-10-10 00:10:09 UTC: Began the task and created this execution report before implementation.
- Inspected the existing aggregate analyzer oracle at [`services/analyzers/tests/run_ghidra.py`](../services/analyzers/tests/run_ghidra.py), the integration binary, and the required PyGhidra wrapper.
- Created the new `tests/ghidra_analysis_oracle` area and implemented the script, documentation, and report generation.
- Ran the wrapper four times: the first run exposed an unsupported Ghidra API call; three subsequent runs completed successfully as the report and metadata presentation were refined.
- 2026-10-10 00:17:23 UTC: Final generated-output checks and this report update completed. Total wall-clock duration from task start: approximately 7 minutes 14 seconds.

## Implementation Details

- Added [`tests/ghidra_analysis_oracle/data/run_ghidra.py`](../tests/ghidra_analysis_oracle/data/run_ghidra.py). Its analyzer name registry mirrors the existing all-analyzers script. It disables unrelated Boolean analyzers, enables the matching requested analyzers, records their Ghidra option values, waits for `project.analyze(program)`, and uses Ghidra's decompiler after analysis.
- The script defaults to the first 10 local functions in entry-address order. `--max-functions 0` exports all local functions. Function reports use `FUN_<uppercase-hex-entry>.md` names regardless of symbol names. Stale files matching only this generated naming contract are removed from the selected output directory before refresh.
- Each function report contains the entry, symbol, signature, body ranges, body byte count, memory blocks and permissions, instruction disassembly, formatted low p-code, and decompiled C.
- `SUMMARY.md` records binary size/hash/format, Ghidra version/build/revision, processor/language/compiler/pointer size/byte order/image base, pre/post analysis function counts, analyzer parameters and unavailable requested analyzers. It indexes the sample reports and lists all 356 local functions with their names and body ranges.
- Added [`tests/ghidra_analysis_oracle/README.md`](../tests/ghidra_analysis_oracle/README.md) with usage and output documentation, and added navigation to [`tests/README.md`](../tests/README.md).
- Generated sample artifacts are in [`tests/ghidra_analysis_oracle/data/report/analyzers_integration`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/).

## Problems and Resolutions

- The first PyGhidra run failed after analysis because Ghidra 12.1.3's `FunctionDB` does not expose `getFunctionType()`. Replaced that call with the supported thunk classification (`isThunk()` versus ordinary local function); subsequent runs succeeded.
- A bounded `Start-Process` wrapper attempt was rejected by the command runner's policy before launch (under one second). Ran the required wrapper directly through `cmd.exe`; each actual run completed synchronously within the command runner's 30-second window.
- Output review found that the summary path calculation used the `tests` directory as its relative root and p-code register values were numeric. Corrected the repository-root depth and resolved registers through `Program.getRegister(Varnode)`. The final summary now shows a repository-relative executable path and named registers such as `EAX`, `RIP`, and `RSP`.
- Ghidra emitted Java reflective-final-field and `Unsafe` deprecation warnings on each launch. They did not affect analysis or output generation.
- One early inventory check counted both the ten sample rows and the 356-row complete inventory; the section-scoped recount confirmed exactly 356 complete-inventory rows. A patch attempt for that inventory was also rejected due to a malformed hunk and was reapplied correctly without partial file changes.
- Exploratory `rg` commands used a Windows-invalid wildcard path and a guessed Ghidra source path that was absent from the configured source checkout. Both were abandoned in favor of explicit repository files and the official Ghidra API documentation; these searches took less than a second each.

## Validation

- Required execution command: `cmd.exe /d /c scripts\\run_ghidra_python.bat tests\\ghidra_analysis_oracle\\data\\run_ghidra.py --max-functions 10`.
  - Invocation 1: exit code 1 after 25.6 seconds due to the unsupported `getFunctionType()` call.
  - Invocation 2: exit code 0 after 21.0 seconds; exposed output presentation issues during review.
  - Invocation 3: exit code 0 after 20.5 seconds; confirmed corrected paths and register formatting.
  - Invocation 4 (final): exit code 0 after 21.2 seconds; regenerated the final 10 reports and complete 356-function inventory.
- Final Ghidra summary reports 356 local functions after analysis, 10 exported reports, 29 enabled analyzers, and 5 requested analyzers unavailable in this Ghidra installation. It contains no unavailable parameter values.
- Manually checked all 10 function reports for the information, low-p-code, and decompiled-C sections; no p-code or decompilation error markers were present. All ten summary links resolve, and the complete inventory contains 356 function rows.
- Ran `git diff --check` twice; both runs completed without whitespace errors.
- No C++ build or native test suite was run because this change adds the Python Ghidra report harness and documentation only. The requested PyGhidra workflow itself was executed.

## Performance and Process Reflection

- Total wall-clock task duration through the final report update: approximately 7m 14s.
- Ghidra wrapper execution and waiting: 88.3s total across four runs (25.6s + 21.0s + 20.5s + 21.2s). The Ghidra run reported 16.57s for import, analysis, and export in the final summary.
- Investigation and implementation were interleaved and not separately timed; estimated allocation is about 2m 35s each. Final output and diff checks took under 2s. Native build time was 0s.
- The full analyzer pass was repeated three times after the initial failed run because the API incompatibility and report path/p-code presentation were found only during execution and output inspection. A direct one-time bounded runner would have avoided the rejected `Start-Process` attempt; generating and reviewing one representative function early would also have caught the unsupported API call before the full export loop.
- No parallel agents, worktrees, rebases, or duplicated edits were used.

## Final Outcome

- Completed the descriptive `tests/ghidra_analysis_oracle` test area, reusable script, usage docs, detailed summary, and initial ten per-function reports.
- The sample covers the first ten functions by entry address; the summary inventories all 356 local functions. Use `--max-functions 0` for individual reports for the full set.
- Five requested analyzer names were unavailable in the installed Ghidra build and are explicitly listed in the generated summary. The script otherwise used the same analyzer selection as the existing aggregate analyzer oracle.
- No follow-up work is required for this initial sample. Additional DFG/CFG sections remain outside the requested scope.

