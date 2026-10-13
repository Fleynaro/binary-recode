# Ghidra Analysis Oracle Update

## Task Statement

Update the Ghidra analysis oracle so generated reports under `tests/ghidra_analysis_oracle/data/report` are ignored by Git and can be regenerated on demand. Allow callers to select any `.exe` and an optional report directory name (`data/report/{name}`), document these options in `tests/ghidra_analysis_oracle/README.md`, and add randomized function selection alongside `--max-functions X`. Remove the `Memory blocks` section from per-function reports and regenerate the existing reports using the same executable. Add a parameter enabled by default that writes one concise JSON file in the report directory with metadata for every function, including the existing Function information fields and original/p-code instruction counts, excluding low p-code and decompiled code. Refresh the README to document the workflow.

## Execution Timeline

- 2026-10-13: Created this execution report at task start, before repository investigation. UTC start time: 2026-10-13 11:16:21.
- 2026-10-13: Inspected the exporter, README, root ignore rules, and existing output. The output tree contained 357 Git-tracked Markdown artifacts; the current snapshot identifies the default analyzer integration executable and reports 356 analyzed functions.
- 2026-10-13: Added input/output selection, randomized sampling, default-on function inventory JSON, and removed memory-block rendering. Rewrote the usage guide and added the report-tree ignore rule.
- 2026-10-13 11:20:13 UTC: Regenerated the complete default snapshot from the same integration executable. Ghidra reported 356 functions and 26.23 seconds for import, analysis, and export.
- 2026-10-13: Verified the JSON counts and report contents, removed 357 report artifacts from the Git index while retaining them locally, and confirmed that the ignore rule applies.

## Implementation Details

- Updated [`tests/ghidra_analysis_oracle/data/run_ghidra.py`](../tests/ghidra_analysis_oracle/data/run_ghidra.py) to validate `.exe` inputs, support `--report-name` under `data/report`, preserve `--output-dir`, randomize limited samples with `--shuffle`, and default to generating `functions.json` for every local function.
- The JSON records the Function information fields and original/p-code operation counts; it omits low p-code text and decompiled C. P-code extraction errors are counted explicitly.
- Removed the per-function `Memory blocks` section, documented the workflow in [`tests/ghidra_analysis_oracle/README.md`](../tests/ghidra_analysis_oracle/README.md), and added a root `.gitignore` rule for the report directory.
- Removed the 357 previously tracked reports from the index. The regenerated 356 function reports, `SUMMARY.md`, and `functions.json` remain in the working directory and are ignored by Git.

## Problems and Resolutions

- The first full Ghidra invocation exceeded the command runner's 30-second wait window and returned a session ID. A single session retrieval returned exit code 0 and the completed export; no retry was needed.
- Ghidra/JDK printed reflective-access and deprecated-API warnings at startup. They did not stop analysis or report generation.
- Git emitted LF-to-CRLF conversion warnings for edited text files during diff checks. Both unstaged and staged diff checks passed without whitespace errors.

## Validation

- `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --help` — passed once; it displayed `--input`, `--report-name`, `--output-dir`, `--max-functions`, `--shuffle`, and the default-on `--functions-json` toggle.
- `scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --max-functions 0` — passed once against the unchanged default executable. The regenerated summary reports the same SHA-256 as the previous snapshot, 356 local functions, and 26.23 seconds of import/analysis/export time.
- PowerShell inspection parsed `functions.json` and confirmed 356 entries, 0 p-code extraction errors, no p-code/decompiled source fields, 356 Markdown reports, 0 `Memory blocks` sections, and 358 generated files total.
- `git check-ignore -v --no-index .../functions.json` — confirmed the root ignore rule; `git ls-files tests/ghidra_analysis_oracle/data/report` returned 0 files. The 357 tracked report removals are staged while the regenerated files remain present locally.
- `git diff --check` and `git diff --cached --check` — passed. Git printed only expected LF-to-CRLF conversion warnings for edited text files.
- No C++ build or test suite was run; this change is a Python Ghidra exporter and documentation update, and the requested full export was executed directly.

## Performance and Process Reflection

- Total elapsed time was 5 minutes 56 seconds at the final validation snapshot, 2026-10-13 11:22:17 UTC, measured from the 11:16:21 UTC start. Approximate phase allocation: investigation 1 minute, implementation and documentation 2.5 minutes, export and waiting 35–45 seconds, and final inspection/index cleanup/reporting about 1 minute 20 seconds.
- The CLI help and Git checks each completed in under a second when run; the final combined JSON/report inspection took about 4.4 seconds. Ghidra's own elapsed timer reported 26.23 seconds. The runner yielded after 30 seconds, then one session retrieval returned the already completed process; this was a runner yield, not a failed run or retry.
- The exporter printed a few hundred per-file progress lines, so PowerShell retained only the final 15. Future bulk runs would be quicker to review if the exporter offered a concise progress mode or a log destination.
- No builds or tests were run, and no agents, worktrees, or parallel-work conflicts occurred. The directly requested Ghidra export was run once. Non-blocking Java/Ghidra reflective-access warnings appeared at startup; generation completed successfully.

## Final Outcome

- Completed all requested changes and regenerated the existing snapshot from `services/analyzers/tests/data/test_analyzers_integration.exe`. Generated files remain local and ignored; the prior 357 tracked artifacts are removed from the index. No code or validation failures remain. A separate randomized-sample generation was not run; the CLI exposes and documents `--shuffle`.

