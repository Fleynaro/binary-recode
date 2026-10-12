# Add C Source Context to Global DFG Reports

## Task Statement

Make the Global DFG integration reports easier to understand by showing a hard-coded C-language version of each fixture function alongside its Low P-code. Keep the C functions in the tests, include explanatory comments in each function, and render them in the reports. For the multi-function integration scenario, show and explain every function.

## Execution Timeline

- 2026-10-12 14:40:27 UTC: Started in the isolated `global-isolated-dfg` worktree and inspected the report and fixture APIs.
- 14:40–14:41 UTC: Added commented C sketches to both single-function scenarios and all three functions in the transit scenario; extended the report generator to render each sketch immediately before its Low P-code.
- 14:41 UTC: Focused build compiled the changes. The test executable ran 42 tests; three integration tests failed only because their checked-in golden reports did not yet include the new expected C sections. Inspected the generated code sections and updated the three baselines from the generated reports.
- 14:41 UTC: Re-ran the focused suite successfully and updated the test-directory README to document explanatory C sketches.
- 2026-10-12 14:42:35 UTC: Final check confirmed each report includes one C sketch per function and a Low P-code section for each function.

## Implementation Details

- Added a C source field to each report-function record and rendered a clearly labeled `C source sketch (fixture explanation)` section immediately before `Input Low P-code` in [global_dfg_report_generator.cppm](../services/global_dfg/tests/global_dfg_report_generator.cppm). The report states that the sketch is explanatory context and is not used to construct the graph.
- Hard-coded commented C sketches beside the fixtures in [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm). They explain the irreducible state machine, overlapping partial-register writes and extraction, and each of transit_A, transit_B, and transit_C.
- Updated all checked-in Markdown goldens under [reports/](../services/global_dfg/tests/reports/) and documented this report contract in [README.md](../services/global_dfg/tests/README.md).

## Problems and Resolutions

- The first test run correctly detected that all three golden reports were stale after the report format gained C sections. Reviewed generated output for the C body, comments, and ordering, then updated the goldens and reran the suite successfully. No graph logic or other tests failed.

## Validation

- ` .\build.bat global_dfg --test` — first run compiled successfully, then reported three expected full-text golden mismatches in `GlobalDfgLowPcodeReports`; the other 39 of 42 tests passed. Total command duration was about 32 seconds.
- Updated each checked-in report from the corresponding generated report under `build/test-reports/global_dfg/` after inspecting the generated C sections.
- ` .\build.bat global_dfg --test` — second run passed: CTest 1/1 target, GoogleTest's 42 tests passed, test execution 0.05 seconds, command 1.9 seconds.
- A report scan confirmed sketch-section count equals Low P-code-section count in each report: 1/1, 1/1, and 3/3 respectively; all C snippets contain explanatory comment lines.
- `git diff --check` — passed; Git emitted only its line-ending normalization notices.

## Performance and Process Reflection

- Total wall-clock duration: about 2 minutes 8 seconds (14:40:27–14:42:35 UTC).
- Approximately 1 minute was spent inspecting and editing. The first configure/build/test run took about 32 seconds; copying reviewed generated baselines and the final incremental test run took about 2 seconds. There were two invocations of the focused build/test command and one intentional golden mismatch while preparing the new output contract.
- Reusing the preserved build made the final validation fast. The C sketches are fixture-owned strings, which keeps them close to the corresponding Low P-code and avoids introducing any dependency on a C parser or decompiler output.

## Final Outcome

Each function report now presents an explanatory commented C function immediately before that function's Low P-code. The multi-function report includes all three commented function sketches. Updated goldens match the generator, documentation is synchronized, and the focused Global DFG test suite passes. The C sketches remain documentation for the synthetic fixtures and are not graph inputs.
