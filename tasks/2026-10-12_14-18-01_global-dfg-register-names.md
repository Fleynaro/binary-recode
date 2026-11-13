# Global DFG Register Name Labels in Reports

## Task Statement

Update the reports under `services/global_dfg/tests/reports` so register locations are displayed with readable names rather than opaque indexed forms such as `register:0x10:8`. Update the report-generation path so regenerated reports retain readable labels. Preserve the intended meaning of synthetic registers and subregister slices.

## Execution Timeline

- 2026-10-12 14:18:01 UTC: Started the task and checked the current checkout; the Global DFG service exists in the dedicated `global-isolated-dfg` worktree, so moved this report into that worktree.
- 14:18–14:19 UTC: Inspected the report generator, three integration fixtures, checked-in Markdown reports, and all distinct register identities in those reports.
- 14:19 UTC: Added per-function fixture alias maps, updated rendering of storage and guard expressions, and replaced opaque identities in all checked-in report goldens.
- 14:19 UTC: First focused build failed because an existing unit test directly called `storage_text` with one argument. Added a default empty alias map to preserve that helper call.
- 14:19–14:20 UTC: Rebuilt and ran the focused Global DFG test target successfully; checked all three reports for remaining opaque register identities and reviewed whitespace/status.

## Implementation Details

- Added exact, fixture-specific register aliases to report records and threaded them through Low P-code operands, operation/value storage, register composition, local input tables, partial-register rules, and guard expressions in [global_dfg_report_generator.cppm](../services/global_dfg/tests/global_dfg_report_generator.cppm).
- Added meaningful synthetic names in [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm), including `state`, `count`, `RCX`, and `accumulator[1..3]`. The report now explains that these labels are fixture annotations, not inferred ABI register names.
- Updated all three checked-in goldens: [IrreducibleThreeEntryStateMachine.md](../services/global_dfg/tests/reports/IrreducibleThreeEntryStateMachine.md), [OverlappingSubregisterWritesThroughLoopJoins.md](../services/global_dfg/tests/reports/OverlappingSubregisterWritesThroughLoopJoins.md), and [TransitRegisterAcrossThreeFunctions.md](../services/global_dfg/tests/reports/TransitRegisterAcrossThreeFunctions.md).

## Problems and Resolutions

- The report helper is also called directly by an existing unit test. The first build identified this source-compatibility issue (one-argument call no longer matched); the helper now defaults to an empty alias map, and the subsequent build passed.
- Initial file discovery was run from the main checkout, where the service does not exist. The stray report was removed and the required task report was created in the service's isolated worktree before implementation continued.

## Validation

- `git diff --check` — passed; Git emitted only line-ending normalization notices for changed files.
- Focused build/test, run 1: ` .\build.bat global_dfg --test` — failed after 26.4 seconds at compile time because `global_dfg_tests.cppm:1411` uses the old one-argument `storage_text` signature. This was a code compatibility failure, not an environment failure.
- Focused build/test, run 2: ` .\build.bat global_dfg --test` — passed after 13.6 seconds; CTest reported `global_dfg_tests` passed (1/1 registered test executable, 0.07 seconds test time).
- A final scan found zero `register:<hex-or-decimal-offset>:<width>` identities in each of the three checked-in reports. The focused suite's full golden comparison passed, confirming generated output matches the checked-in reports.

## Performance and Process Reflection

- Total wall-clock duration: about 2 minutes 31 seconds (14:18:01–14:20:32 UTC).
- Investigation and editing took about 1 minute; builds and test execution consumed about 40 seconds, including one failed 26.4-second compile and one successful 13.6-second focused run. No long waits, setup retries, parallel-agent work, or worktree conflicts occurred.
- Reusing the existing configured build kept feedback focused. The first compilation immediately surfaced the helper compatibility issue; the empty-map default fixed it without broader changes. A future report renderer API change should include a search for direct helper callers before its first build.

## Final Outcome

All three reports now show readable per-fixture register names and named subregister ranges, and the generator preserves these labels in subsequent output. The focused Global DFG build and golden-report tests pass. No runtime or other service behavior was changed.
