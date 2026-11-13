# Clarify Global DFG Read Reports

## Task Statement

Improve the generated Markdown integration-test reports for Global DFG so that register reads are understandable. Explain what raw storage labels such as `register:0x20:8` mean, why one-byte slices appear, what is read, and how certainty labels should be interpreted. Show human-readable register names when the available test data can identify them, while preserving the exact storage range and avoiding unsupported architecture-specific guesses. Update the relevant integration-report tests and golden reports, then validate the owning tests.

The user attached a screenshot of the “Actual local input reads” and “Input storage | Local read certainty” tables. It shows rows such as `register:0x20:8`, many `register:0x..:1` slices marked `proven no` or `must read`, and occasional aliases such as `XMM1` and `R8`; the task is to explain these coordinates, widths, reads, and proof labels.

## Execution Timeline

- 2026-10-12 20:23:11 UTC — Confirmed the active worktree is `C:\RE\wt\global-isolated-dfg\re`; created this report before investigation. The worktree started clean.
- 20:24–20:25 UTC — Traced report output to [global_dfg_report_generator.cppm](../services/global_dfg/tests/global_dfg_report_generator.cppm) and summary generation to [global_dfg_builder.cppm](../services/global_dfg/src/global_dfg_builder.cppm). The builder deliberately expands tracked ranges into byte summaries to preserve partial-register precision; the report only recognized exact fixture aliases and omitted the SSA/raw operand linkage.
- 20:25–20:27 UTC — Implemented range-aware storage descriptions, alias-relative byte slices, actual operand-use rows, and a certainty-table renderer that merges adjacent byte facts with equal states while preserving disagreeing exact-range evidence.
- 20:27–20:30 UTC — Built and ran the service suite, inspected representative golden diffs, then corrected byte grouping so it stops at declared alias boundaries such as R8/R9.
- 20:30–20:32 UTC — Confirmed the Microsoft x64 fixture explicitly uses `register:0x20:8` as its stack pointer and added the fixture alias `RSP`; generated the focused report and compared all report regions outside the read tables.
- 20:32–20:33 UTC — Deliberately updated the eight owning report goldens after confirming the changes were limited to read explanations/tables plus the explicit RSP alias in the x64 fixture. The Global DFG suite passed.
- 20:34 UTC — Updated test documentation, reviewed the final diff, and completed `git diff --check`.

## Implementation Details

Updated [global_dfg_report_generator.cppm](../services/global_dfg/tests/global_dfg_report_generator.cppm) to render register names with exact provider offsets and byte widths, including byte offsets relative to a fixture alias when only a containing alias exists. Unknown register ranges are labeled as unnamed instead of being presented as universal ABI register identifiers. The renderer does not invent subregister names such as AL/AH from raw coordinates.

The actual-read table now shows the original entry-origin storage, consuming operation and zero-based input ordinal, SSA operand value, and raw Low P-code operand storage. The certainty table sorts ranges numerically and groups adjacent one-byte facts only when they share a state and do not cross a declared alias boundary. Wider exact-range facts remain visible and are joined with byte evidence only when both agree.

Added report-contract assertions for the explanatory headings, read-to-operand links, and alias widths. The x64 report fixture maps the explicitly configured stack-pointer storage to RSP. Updated the eight generated Markdown baselines and documented the format in [tests/README.md](../services/global_dfg/tests/README.md).

## Problems and Resolutions

The report fixture aliases are intentionally incomplete and provider-specific. A byte offset alone cannot safely identify an architecture register, so ranges without a declared alias remain explicitly unnamed; the renderer does not invent ABI names. The x64 RSP label is supported by the fixture's explicit `stack_pointer` profile field.

The module-local build wrapper `services/global_dfg/build.bat` resolves the root `build.bat` one directory too high in this worktree; using it failed before build startup. The root `build.bat` was used instead. A compile-only `build.bat global_dfg` invocation also failed because that mode requested the test target while test targets were not enabled; subsequent builds used `--test`.

## Validation

Validation completed in the active worktree:

- `.\services\global_dfg\build.bat --test` — failed in 0.13 s because the module wrapper pointed outside the repository.
- `.\build.bat global_dfg --test` — first run took 88.6 s including initial CMake reconfiguration/build; the Global DFG executable ran 92 tests. 84 passed and all 8 report tests failed only on the expected old-golden text after renderer changes. The generated-versus-golden diffs were inspected before updating baselines.
- `.\build.bat global_dfg` — failed in 7.25 s with `ninja: error: unknown target 'global_dfg_tests'` because tests were not enabled for that mode.
- `.\build.bat global_dfg --test "--gtest_filter=GlobalDfgLowPcodeReports.MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument"` — took 39.8 s including rebuild; the single report case reached the golden comparison and failed on the expected RSP alias update. Its report-specific structure and operand-link assertions passed.
- `.\build.bat global_dfg --test` — final run took 8.70 s; CTest passed `global_dfg_tests` (92 GoogleTest cases) in 6.25 s, including byte-for-byte comparison of all updated goldens.
- A PowerShell comparison checked all 8 generated reports against their old baselines with the read section removed. The remaining text was identical; for the x64 report, the previous raw `register:0x20:8`/`register:32:8` spelling was normalized to the now-declared RSP alias before comparison.
- `git diff --check` completed successfully four times; Git emitted only its configured LF-to-CRLF notices for modified text files.

Formatting and static-analysis tools were not run because they were not requested and the repository rules prohibit running them otherwise. No full-project build or unrelated test suite was run.

## Performance and Process Reflection

Total wall-clock duration was about 11 minutes, from 20:23:11 to 20:34 UTC. Estimated active effort: about 2 minutes investigating source/fixture semantics, 4 minutes editing and reviewing code/reports, and 2.5 minutes in build/test command execution; the balance was diff inspection, report updates, and brief command/tool overhead. Long-command waiting accounted for roughly 2 minutes.

The expensive first build reconfigured CMake and built dependencies once; rerunning a broad command after each edit would have been wasteful. A focused x64 report run was used after adding the explicit RSP alias, then the full owning 92-case Global DFG suite was run once against the updated baselines. Two failed setup/build commands and the initial expected golden mismatch were retained in this report rather than hidden. No parallel agents, worktree conflicts, rebases, or duplicated implementation occurred. On a similar report-only task, inspecting alias metadata before the first build and using a generated-versus-golden section comparison early would avoid one expected full-suite golden failure and shorten iteration.

## Final Outcome

The integration reports now identify known register ranges, explain provider-relative byte offsets and byte widths, connect each actual read to its Low P-code operand and SSA value, and summarize byte-level certainty without obscuring partial-range differences. Eight checked-in goldens and the report README match the generator. The Global DFG service suite passes.

Remaining limitation: storage without a fixture alias remains an explicit unnamed range because this report-only layer has no architecture register map. The observed local build-wrapper path issue was recorded but left unchanged as unrelated to report rendering; root `build.bat` provides the validated build path.
