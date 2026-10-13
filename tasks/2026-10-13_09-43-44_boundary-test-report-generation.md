# Boundary Integration Test Report Generation

## Task Statement

Generate Markdown reports for the five previously added Global DFG boundary integration tests, which currently have no corresponding checked-in reports under the owning test `reports/` directory. Use the existing report-generation workflow, add and review the five golden files, and validate the owning tests against the generated reports.

## Execution Timeline

- 2026-10-13 09:43:44 UTC — Confirmed the `re/global-isolated-dfg` worktree is clean and created this execution report before editing.
- 2026-10-13 09:45 UTC — Identified the five `GlobalDfgBoundaryIntegration` cases and inspected their graph snapshots, resolver/context results, and the report generator's traversal and golden-comparison requirements.
- 2026-10-13 09:49 UTC — Added report generation to all five cases with exact fixture graphs, explanatory C sketches, query observations, typed context/call-input rows where applicable, and selected traversal origins. The first filtered run compiled and generated the five Markdown files; it failed only because their checked-in goldens did not exist yet.
- 2026-10-13 09:51 UTC — Improved the first report to include the typed `resolve_call_input` alternatives and changed the stack-transit traversal origin to C's loaded pointer so its backward diagram displays the entire A-to-B-to-C route. Regenerated both affected report outputs and reviewed the generated sections.
- 2026-10-13 09:52 UTC — Added all five generated reports to `reports/` and documented the report-backed boundary cases in the test README.
- 2026-10-13 09:53 UTC — The final focused suite passed all five cases; checked every report for expected function/traversal sections and balanced Markdown fences.
- 2026-10-13 09:54 UTC — Reviewed the final file list and diff, reran `git diff --check` successfully, and completed this execution report.

## Implementation Details

- Extended [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm) to call the existing `verify_function_report` workflow for each boundary test. Each call passes the exact input/graph pairs built by the test, a fixture-specific C sketch, behavior observations, and an explicit `GlobalDfgSliceOrigin` selected to show the relevant path.
- Added a typed call-input table for the two guarded RCX definitions, two callee-entry stack-input rows for the A/B/C fifth-argument relay, and a typed partial context-search envelope for the known target plus residual indirect target. The other reports explain their bounded call-output or pointer-depth observations in the report's query observations.
- Added deterministic goldens: [OneCallsiteRetainsTwoGuardedInputAlternatives.md](../services/global_dfg/tests/reports/OneCallsiteRetainsTwoGuardedInputAlternatives.md), [PartialEaxCallOutputNeedsExplicitWriteRule.md](../services/global_dfg/tests/reports/PartialEaxCallOutputNeedsExplicitWriteRule.md), [PointerChaseReportsDereferenceBudgetExhaustion.md](../services/global_dfg/tests/reports/PointerChaseReportsDereferenceBudgetExhaustion.md), [FifthStackPointerTransitsAcrossThreeFunctions.md](../services/global_dfg/tests/reports/FifthStackPointerTransitsAcrossThreeFunctions.md), and [ContextSearchRetainsKnownAccessBesideResidualTarget.md](../services/global_dfg/tests/reports/ContextSearchRetainsKnownAccessBesideResidualTarget.md).
- Updated [README.md](../services/global_dfg/tests/README.md) to state that these five boundary cases produce checked-in, traversal-bearing reports.

## Problems and Resolutions

- The initial focused runs reached report generation but could not compare reports because all five golden files were missing. This was the task's starting condition; it was not a build, graph, or assertion failure. Inspected each generated output, including its function graphs, query observations, traversal status, and Mermaid fence structure, then added the outputs as new goldens. The final run compares all five complete reports byte-for-byte and passes.
- The first version of the stack-transit report began traversal at B's loaded pointer and showed an incomplete backward frontier before the full path was visible. The existing test already proved the A/B/C path from C's loaded pointer, so the report now starts at C's corresponding data value and visualizes both stack transitions together; its remaining `no_caller_for_implicit_entry` marker accurately identifies the external root boundary.

## Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgBoundaryIntegration.*` — initial command took about 49.2 s including C++ module rebuild; CTest took 0.31 s and all five cases reached report comparison, where they failed solely because their golden files were absent.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgBoundaryIntegration.OneCallsiteRetainsTwoGuardedInputAlternatives` — regeneration after adding its typed call-input table took 10.63 s; it reached only the expected missing-golden failure.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgBoundaryIntegration.FifthStackPointerTransitsAcrossThreeFunctions` — regeneration after choosing C's loaded pointer as the traversal origin took 10.66 s; it reached only the expected missing-golden failure.
- After copying the reviewed generated Markdown into `reports/`, `.\build.bat global_dfg --test --gtest_filter=GlobalDfgBoundaryIntegration.*` passed: 1/1 CTest executable, 0.08 s CTest duration, 1.85 s command wall time. Running `build\services\global_dfg\tests\global_dfg_tests.exe --gtest_filter=GlobalDfgBoundaryIntegration.*` directly confirmed **5/5 GoogleTest cases passed** in 0.103 s.
- The owning test performs complete-text comparisons for all five reports. Additional structural review found balanced fences and 4–8 Mermaid blocks per report, with all expected local-function sections and one backward plus one forward traversal section per fixture. `git diff --check` passed. The complete Global DFG suite was not run because the change adds report generation to five already passing boundary cases without changing service behavior.

## Performance and Process Reflection

- Total wall-clock duration was approximately 11 minutes 11 seconds (09:43:44–09:54:55 UTC). Estimates: 1 minute 30 seconds investigating the five cases and report API; 3 minutes 20 seconds adding report inputs, sketches, traversal selections, and README text; about 1 minute 13 seconds across build/test commands; about 2 minutes 20 seconds reviewing and refreshing the generated reports; and about 2 minutes 48 seconds for final review and reporting.
- The five-case filtered command ran twice: once to create reports and expose missing goldens, then once to verify all complete-text baselines. Two single-case filtered runs regenerated outputs after report-content refinements. One direct executable run explicitly confirmed the five GoogleTest cases. No broad suite was repeated because service behavior was unchanged.
- The first module rebuild consumed most validation time; subsequent focused builds completed in about 10.6 s and the final incremental test command in 1.85 s. No formatting or static-analysis command was run because repository rules require an explicit user request for those tools.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated work. The main useful refinement was to inspect the actual generated traversal before choosing its origin; the final report now exposes the tested three-function route directly.

## Final Outcome

- Completed: all five previously uncovered boundary integration tests now generate checked-in Markdown reports under `services/global_dfg/tests/reports/`. Reports include the participating function graphs, relevant query/context evidence, and two-way DFG traversals; the owning test verifies the complete generated text against each golden.
- Remaining work: none for this request. Changes are not committed.
