# Class Recovery Report Code Formatting

## Task Statement

Make code in the class-recovery Markdown reports readable by rendering it with normal line breaks and indentation. The user attached two screenshots: the first shows the independent source-model oracle with multiple C structure declarations compressed onto single lines (including a long `Camera` declaration); the second shows the `entity_access_X` C source sketch compressed into one line, including its `switch` and both cases. Update the report generation so these code examples are formatted as readable multi-line code, and verify the resulting class-recovery report output.

## Execution Timeline

- 2026-10-13 09:27:24 UTC — Confirmed the isolated `re/global-isolated-dfg` worktree is clean and created this execution report before editing.
- 2026-10-13 09:28 UTC — Inspected the source-model report renderer and the class fixture's `source_sketch` helper. Both report paths emit their supplied code text verbatim, while the oracle declarations and explanatory function sketches were authored as one-line strings.
- 2026-10-13 09:29 UTC — Rewrote the oracle declarations and all class-fixture source sketches as indented multi-line C-like snippets, and added focused assertions for representative oracle and guarded-switch line breaks.
- 2026-10-13 09:30 UTC — Ran the owning focused integration test. Compilation succeeded; complete-text comparison failed as expected because the checked-in reports still contained the previous single-line snippets. Reviewed the generated-versus-fixed diffs and confirmed they changed only code blocks.
- 2026-10-13 09:31 UTC — Updated both reviewed golden reports from generated output and reran the same focused test; it passed. Confirmed generated and fixed report hashes match and `git diff --check` is clean.
- 2026-10-13 09:33 UTC — Completed the final worktree/diff review and recorded the task outcome.

## Implementation Details

- Reformatted the independent source-model oracle in [class_recovery_integration_tests.cppm](../services/global_dfg/tests/class_recovery_integration_tests.cppm): each structure declaration and each member now occupies its own indented line, including the longer `Camera` layout. The oracle remains explanatory test data and is not passed to the analyzer.
- Reformatted every explanatory C-like sketch used by the class-recovery fixture in the same module. Function bodies, switch cases, nested accesses, recursion branches, array accesses, and the fifth-argument signature now use normal line breaks and indentation. The existing report generator preserves this text inside its fenced code block.
- Added assertions that the ordinary report's `entity_access_X` sketch contains separate indented switch and nested-field lines, and that the class report contains multi-line `XXX` and `Camera` declarations.
- Regenerated [InterproceduralClassRecovery.md](../services/global_dfg/tests/reports/InterproceduralClassRecovery.md) and [InterproceduralClassRecoveryGlobalDfg.md](../services/global_dfg/tests/reports/InterproceduralClassRecoveryGlobalDfg.md). The report differences contain only the intended code-block formatting changes.

## Problems and Resolutions

- The first focused run failed its golden comparison after a successful build because the checked-in reports still contained the old compact code blocks. This was an expected baseline mismatch, not an analyzer or test-assertion failure. The generated diffs were reviewed, showed only the oracle and source-sketch code blocks, and both goldens were updated from the generated reports; the next run passed.

## Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode` — first run compiled successfully in approximately 55.9 s, then failed the old complete-text golden comparison; the single filtered test took 0.33 s (CTest 0.82 s including harness overhead).
- After reviewing and refreshing the two report goldens, the same command passed: 1/1 selected integration case, 0.06 s test time, 0.08 s total CTest time, and 1.84 s command wall time.
- SHA-256 checks confirmed each generated report is byte-identical to its checked-in golden. `git diff --check` passed. The full Global DFG suite was not rerun because this change only reformats explanatory code blocks; the owning integration case exercises both generated reports and their complete-text golden comparisons.

## Performance and Process Reflection

- Total wall-clock duration was about 5 minutes 36 seconds (09:27:24–09:33:00 UTC). Estimated time was about 1 minute 10 seconds investigating the two rendering paths, 1 minute 40 seconds editing and reviewing the code strings, 58 seconds in build/test commands, 1 minute comparing generated output, and 48 seconds in final checks and reporting.
- The initial focused command ran once and exposed the expected stale-golden difference; the refreshed focused command ran once and passed. No broader suite was repeated because no graph or analyzer behavior changed.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated work. The relevant renderers already preserve supplied code verbatim, so formatting the fixture strings directly kept this change smaller than introducing a general C formatter.

## Final Outcome

- Completed: both class-recovery reports now render the source-model declarations and explanatory function sketches as readable multi-line code. Representative formatting is asserted by the owning integration test, both generated reports match their updated goldens, and the worktree contains no whitespace errors.
- Remaining work: none for this formatting request. Changes are not committed.
