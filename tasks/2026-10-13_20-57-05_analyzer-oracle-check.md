# Analyzer CLI Oracle Verification Task Report

## Task Statement

Check the analyzer CLI against the Ghidra function oracle at `tests/ghidra_analysis_oracle/data/report/analyzers_integration/functions.json` using `services/analyzers/tests/data/test_analyzers_integration.exe`. The user expected no substantive errors and asked that any discrepancies be investigated and fixed where appropriate.

## Execution Timeline

- 2026-10-13 20:57:05 UTC: Created this report before investigation.
- 2026-10-13 20:57–21:08 UTC: Ran strict and diagnostic `all` profile passes, first without a PDB and then with the matching sidecar PDB. Confirmed that the no-PDB run cannot satisfy this oracle, and that MS DIA is unavailable on this host.
- 2026-10-13 21:08–21:15 UTC: Inspected oracle function events, PE unwind ranges, the matching PDB with `llvm-pdbutil`, and Ghidra's PDB application sources. Found transient body overruns that later analyzer passes repaired, plus two final guard-dispatch body-range differences already documented in the repository.
- 2026-10-13 21:15–21:20 UTC: Added live body-mismatch candidate tracking and final confirmation to the CLI oracle; retained resolved candidates in the progress event history. Kept the PDB analyzer at its existing late priority and added rebuilding for decoded PE-provider placeholders.
- 2026-10-13 21:20–21:26 UTC: Rebuilt and reran strict and two-error-tolerance oracle passes, ran the focused PDB analyzer test target, updated this report, and reviewed the final diff.

## Implementation Details

- Updated [`analyzer_cli_oracle.cppm`](../services/analyzers/tests/cli/analyzer_cli_oracle.cppm) to track live function-body disagreements as candidates. Later function events clear candidates that were repaired; only body disagreements remaining at final reconciliation consume the configured error budget. Unexpected function entries still fail during the live callback. A merged oracle-body coverage index supports provisional classification and fast membership checks.
- Updated [`analyzer_cli_progress.cppm`](../services/analyzers/tests/cli/analyzer_cli_progress.cppm) and [`analyzer_cli_runner.cppm`](../services/analyzers/tests/cli/analyzer_cli_runner.cppm) so progress and summary JSON distinguish exact, provisional, body-mismatch, and missing functions. The live event history records candidate ranges and later resolution events.
- Updated the CLI workflow description in [`README.md`](../services/analyzers/tests/cli/README.md).
- Updated [`pdb_universal.cppm`](../services/analyzers/pdb_universal/src/pdb_universal.cppm) to rebuild an existing PE unwind-provider body after its matching PDB procedure has made code available. Added a telemetry count for rebuilt provider bodies and coverage in [`pdb_universal_tests.cppm`](../services/analyzers/pdb_universal/tests/pdb_universal_tests.cppm). Updated the PDB module README and port notes.
- Kept the PDB Universal analyzer at priority `898`. Ghidra's `PdbUniversalAnalyzer` applies PDB data and symbols in its format-analysis phase, and `ApplyFunctions.java` disassembles procedure entries before creating or locating their functions.
- Did not modify the Ghidra oracle or discard decoded native instructions. The two final differences at `0x14000B400` and `0x14000B420` are documented as valid indirect jumps and intentional native coverage differences in [`analyzer-oracle-discrepancies.md`](2026-10-10_02-04-47_analyzer-oracle-discrepancies.md).

## Problems and Resolutions

- **Transient body mismatches were counted as permanent errors.** Five functions briefly exceeded their oracle ranges and later returned to exact ranges. The oracle now exposes these in real time as pending candidates, records their expected/actual ranges in progress JSON, and marks later resolution events. Only candidates still present at end-of-pass are confirmed errors.
- **PE unwind placeholders stayed one byte long.** The no-PDB diagnostic run had 341 functions and 63 provisional provider bodies. After the PDB path was enabled, the analyzer now rebuilds existing provider bodies once code is available. The final run found all 356 oracle entries with no provisional or missing functions.
- **MS DIA could not initialize.** The host returned `CoCreateInstance(DiaSource)` HRESULT `0x80040154`; the validation profile disables `pdb_msdia` and uses the identity-matched PDB Universal provider. It imported 509 symbols and 6,444 types.
- **Two body-range differences remain.** The native analyzer decodes valid indirect jumps at `0x14000B400` (`0x14000B400–0x14000B401`) and `0x14000B420` (`0x14000B420–0x14000B425`), while the oracle records one-byte bodies with zero instructions. The prior discrepancy report concludes these are not lost code or different behavior and recommends retaining the decoded native instructions; therefore they remain visible as oracle mismatches.
- **Failed investigation/validation attempts:** direct invocation of `analyzer_cli.exe --start` failed in about 0.27 seconds because `--start` is a `build.bat` switch; corrected by using the wrapper. An initial `rg` invocation parsed `--oracle` as an option and failed in under 0.4 seconds; corrected with `-e`. Two temporary PowerShell address-owner scripts failed in under a second each (pipeline precedence, then use of reserved `$error`); corrected with explicit loops and a different variable name. The first PDB regression test failed in 19.04 seconds because its fixed address was not a provider seed in that fixture; the test now selects a matching non-chained exception entry dynamically. A diagnostic PowerShell command treated repeated OpenTelemetry warning text on stderr as a terminating native-command error after analysis had completed; later runs redirected output and checked the native exit code directly.

## Validation

- `.\build.bat analyzer_cli`: focused CLI target build passed in 20.805 seconds.
- `.\services\analyzers\pdb_universal\build.bat --test`: final focused build and CTest run passed; the analyzer PDB test target passed 1/1, with the test taking 1.77 seconds and the command taking 19.183 seconds. An earlier version of the new test failed as recorded above; the corrected dynamic-provider test passed in 10.15 seconds on its first rerun.
- Strict run command:
  `.\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config build\oracle_all_with_pdb_no_msdia.json --oracle tests\ghidra_analysis_oracle\data\report\analyzers_integration\functions.json --allowed-errors 0 --no-dashboard --progress-json build\oracle_verified_progress.json --summary-json build\oracle_verified_summary.json`
  It exited `1` on a confirmed mismatch. Summary reports 356 functions, 11,285 instructions, 354 exact functions, 2 body-mismatch functions, and 0 missing functions. The pass took 16.640 seconds. Five transient mismatch candidates were later resolved and did not enter the error list.
- Tolerance run command used the same arguments with `--allowed-errors 2` and output paths `build\oracle_allowed2_progress.json` and `build\oracle_allowed2_summary.json`. It exited `0`, status `completed_with_tolerated_errors`; 356 functions, 11,285 instructions, 354 exact functions, 2 confirmed body mismatches, and 0 missing functions; elapsed 15.624 seconds. The two diagnostics are the guard-dispatch differences listed above. Progress JSON records 5 resolution events and candidate history.
- `git diff --check HEAD`: passed with no whitespace errors. Git emitted only its existing LF-to-CRLF working-copy notices.
- The full analyzer suite was not run; the focused PDB target and standalone CLI runs cover the changes made here.

## Performance and Process Reflection

- Total wall-clock duration: 29 minutes 14 seconds, from the report start at 20:57:05 UTC to final review at 21:26:19 UTC.
- Estimated time allocation: approximately 11 minutes investigating oracle/PDB behavior, 8 minutes editing implementation and documentation, 6 minutes building/running focused checks and waiting for CLI passes, and 4 minutes reviewing results and recording the report. These are rounded estimates based on command durations and turn timestamps.
- Eight all-profile oracle passes were used across no-PDB, PDB-enabled, high-tolerance diagnostic, strict, and final tolerance configurations. Repeated whole analyzer runs were necessary to separate missing PDB inputs, host DIA availability, transient body changes, and final body differences. The final strict and tolerance runs took 46.0 and 40.9 seconds wall time including incremental build-wrapper work; analyzer times in their summary JSON were 16.640 and 15.624 seconds.
- The standalone `.\build.bat analyzer_cli` build ran once (20.805 seconds). The focused PDB wrapper/test ran three times as detailed above; `git diff --check HEAD` ran once and completed in under one second. The full analyzer suite was intentionally skipped because these changes are isolated to the PDB provider and CLI oracle path.
- The focused PDB test command ran three times total: one failed fixture-assumption attempt (19.04 seconds), one corrected pass (10.15 seconds), and the final pass (19.183 seconds, including CMake reconfiguration). No parallel agents or worktree conflicts occurred.
- Repeated OpenTelemetry warning output obscured one diagnostic command's shell result; redirecting output to a build log made later runs deterministic. Selecting a provider seed from fixture data instead of hard-coding an address avoided another test iteration. For similar checks, inspect prior oracle discrepancy reports first and capture long CLI output immediately to a file so analysis results are not obscured by SDK diagnostics.

## Final Outcome

- The CLI now distinguishes temporary body drift from confirmed oracle errors and reports both candidates and their resolutions in progress JSON.
- PDB Universal now expands decoded PE-provider placeholders; its focused regression test passes.
- The requested oracle run discovers all 356 functions. Five temporary range disagreements were repaired during analysis. Two persistent guard-dispatch range differences remain and are retained because they represent valid native indirect-jump instructions already documented as intentional differences.
- A strict zero-error run therefore returns failure on the first confirmed difference; allowing two errors completes with `completed_with_tolerated_errors`. No oracle data or complete analyzer result collections were written or modified.
- Follow-up is only needed if the project later decides to encode known native-vs-Ghidra body-range deviations as explicit oracle exceptions rather than preserving the raw Ghidra ranges.
