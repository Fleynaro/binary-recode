# Ghidra Analyzer Selection

## Task Statement

Add analyzer selection to the Ghidra analysis oracle. Callers must be able to use the existing default analyzer list, enable all analyzers, provide a concrete analyzer list, or enable all analyzers except selected names. Document the selection syntax in the oracle README and add a table listing all analyzers available in the installed Ghidra distribution, including which analyzers belong to the default set.

## Execution Timeline

- 2026-10-13 11:42:32 UTC: Created this execution report before inspecting analyzer discovery and configuration.
- 2026-10-13 11:43 UTC: Inspected the existing curated analyzer registry and confirmed that it is not the complete set exposed by Ghidra.
- 2026-10-13 11:43 UTC: Tried to enumerate analyzer options with a temporary diagnostic launched through `scripts\\run_ghidra_python.bat`; the launcher failed with `RecursionError` before importing the program.
- 2026-10-13 11:44 UTC: Re-ran the diagnostic from the repository context through the required wrapper. It succeeded and listed top-level analyzer toggles for the default integration executable.
- 2026-10-13 11:45 UTC: Implemented preset/list/exclusion selection, recorded the choice in the generated summary, and documented the CLI and Ghidra 12.1.3 analyzer catalog.
- 2026-10-13 11:46 UTC: Reviewed the final diff and ran `git diff --check`; it passed. No tests or report regeneration were requested or run.

## Implementation Details

- Updated [`tests/ghidra_analysis_oracle/data/run_ghidra.py`](../tests/ghidra_analysis_oracle/data/run_ghidra.py) with `--analyzers default|all|NAME[,NAME...]` and `--exclude-analyzers NAME[,NAME...]`. Exact analyzer names are preserved, duplicate names are removed, and explicit names unavailable for a program appear in the summary.
- Analyzer discovery is limited to root Boolean toggles. Dotted Boolean options are analyzer settings, so `all` does not accidentally enable options such as bookmark creation. Existing analyzer parameter values remain as Ghidra supplied them.
- Added selection mode, exclusion list, enabled analyzer count, and unavailable requested names to the analyzer section of `SUMMARY.md`.
- Updated [`tests/ghidra_analysis_oracle/README.md`](../tests/ghidra_analysis_oracle/README.md) with syntax, examples, selection semantics, and a table of analyzers observed for the reference integration executable, including the curated-default membership and executable-specific availability.
- The catalog table includes all top-level Boolean analyzers observed in the installed Ghidra 12.1.3 runtime for the reference executable plus five default-list names not exposed for that executable/build. It explicitly describes the target and version scope because Ghidra's available analyzer set varies by executable and installation.

## Problems and Resolutions

- The first temporary catalog script was launched from the system temporary directory and PyGhidra failed during startup with `RecursionError` in its Ghidra module finder (about 1.4 seconds). The same diagnostic was placed temporarily under the repository and launched with the required wrapper from the repository root; catalog discovery then succeeded. The temporary script was removed.
- The flat options API exposes both analyzer switches and dotted analyzer parameters as Boolean values. Treating all Boolean values as analyzers would make `all` turn settings on unintentionally. Selection now filters to root names and leaves dotted parameter values unchanged.
- One final `rg` locator command exited with an option-parsing error because the search pattern began with `--`; it was immediately rerun with explicit `-e` patterns and succeeded (under one second). No source issue was involved.

## Validation

- Catalog discovery: a temporary Python diagnostic imported the default integration executable and enumerated `project.getAnalysisOptions(program)` Boolean root names using `scripts\\run_ghidra_python.bat`. The first attempt failed at PyGhidra startup as described above; the repository-context retry succeeded and produced the README catalog.
- `git diff --check`: passed.
- Final source/document locator search using `rg -n -e ...`: passed after the option-parsing correction above.
- Automated tests and full report regeneration were not run; neither was requested for this analyzer-selection and documentation change.

## Performance and Process Reflection

- Total elapsed time: about 3 minutes 47 seconds (from 11:42:32 to 11:46:19 UTC).
- Investigation and catalog collection: about 1 minute 20 seconds, including one failed 1.4-second PyGhidra startup and one successful wrapper run taking about 10–15 seconds.
- Editing and review: about 2 minutes. The README table was derived from the successful runtime catalog and cross-checked against the existing curated list.
- Builds/tests: none run. No build applies to this Python/doc-only change, and no test run was requested.
- The only workflow delay was moving the temporary diagnostic into the repository so PyGhidra could launch in the same context as the existing script. A reusable analyzer-list command could avoid this diagnostic setup in future catalog refreshes.

## Final Outcome

- Complete: the oracle now supports its `default` analyzer set, all available top-level analyzers, exact comma-separated analyzer lists, and exclusions. The README explains usage and contains the version- and executable-scoped analyzer table.
- Not performed: no report regeneration, because this change only adds selection controls and the user did not request a new report set.
- Remaining limitation: the catalog reflects Ghidra 12.1.3 for the repository's reference executable. Other inputs or Ghidra installations may expose different analyzers; each run's summary reports the effective selection and unavailable requested names.
