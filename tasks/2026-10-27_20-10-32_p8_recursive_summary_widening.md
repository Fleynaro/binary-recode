# P8 Recursive Summary Widening Execution Report

## Task Statement

Extend the Global DFG G06 recursive-return SCC integration coverage so it first proves a grounded closed component and then widens one indirect-call target set with a residual unknown alternative. The next query must not reuse the prior complete certification: it must preserve uncertainty, advance to the new target snapshot, and agree with the raw recursive-reference resolver on concrete producer identities. Keep the generated report truthful about the closed SCC state it visualizes. If the test exposes stale certification in the resolver, fix the production code and add focused regression coverage. Run the focused test, validate its Markdown/Mermaid report, and record all results.

## Execution Timeline

- 2026-10-27 20:10 UTC: Inspected the P8/G06 plan and the existing `ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent` integration fixture. Began extending that fixture to check post-certification target widening.
- 2026-10-27 20:12 UTC: Extended the fixture to widen C's target overlay after the closed-SCC report snapshot, then assert that the next query advances its target epoch, restores an Unknown alternative, preserves all three finite producers, and matches the recursive-reference producer set. Added a separate report for the widened snapshot.
- 2026-10-27 20:14 UTC: Ran the focused Global DFG test in REWRITE mode; the test and report generation passed.
- 2026-10-27 20:15 UTC: Re-ran the focused test in VERIFY mode and parsed all Mermaid diagrams in the interprocedural report category; both checks passed.

## Implementation Details

Extended [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm) in `ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent`. After preserving its original closed A -> B -> C -> A report, the fixture widens C -> A with `residual_unknown=true`. It checks target revision/snapshot advancement, an explicit Unknown result, retention of all three grounded finite producers, agreement with `recursive_reference`, and the target-snapshot OpenTelemetry attribute.

Added [WidenedTargetOverlayInvalidatesGroundedRecursiveReturnComponent.md](../services/global_dfg/tests/reports/interprocedural/WidenedTargetOverlayInvalidatesGroundedRecursiveReturnComponent.md). Its call graph displays both the retained C -> A candidate and the dotted residual-unknown edge for the widened snapshot. Updated the P8 notes in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). No production resolver change was needed: the new epoch returned an incomplete result and retained the finite producers as required.

## Problems and Resolutions

No code or test failures occurred. The report validator uses the pinned Mermaid parser from the Class Recovery test tooling to validate Global DFG report diagrams as well. The repository-wide vcpkg listing emitted `sqlite3`; this is an existing project dependency listing, and this focused test did not add or use SQLite.

## Validation

- `build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent --snapshot-mode=REWRITE` — passed; CTest reported `global_dfg_tests` 1/1 passed, test time 0.29 s. Full command/build elapsed about 70.5 s.
- `build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent --snapshot-mode=VERIFY` — passed; CTest reported `global_dfg_tests` 1/1 passed, test time 0.20 s. Full command/build elapsed about 68.0 s.
- `node services/class-recovery/tests/mermaid_validation/validate_mermaid_reports.mjs services/global_dfg/tests/reports/interprocedural` — passed in 2.31 s; parsed 440 diagrams across 46 reports, including the new report.
- `git -c core.safecrlf=false diff --check` — passed with no whitespace errors.

## Performance and Process Reflection

Elapsed wall time was about 5 minutes 26 seconds (20:10:32–20:15:58 UTC). Investigation, editing, report inspection, and documentation took about 3 minutes; the two focused build/test invocations took about 2 minutes 19 seconds combined, including CMake/vcpkg setup and C++ module compilation. The actual CTest runs took 0.29 and 0.20 seconds. Each build/test command ran once in its respective snapshot mode; Mermaid validation ran once. No full workspace suite was run because this change is isolated to one integration case and its report. The build wrapper reconfigured and rebuilt dependent C++ modules on both invocations, so focused CTest runtime is negligible compared with module-build latency. There were no retries, worktree conflicts, or parallel-agent delays. Reusing a build invocation that can execute both snapshot passes without repeating module compilation would shorten similar report-generation work.

## Final Outcome

The target-widening regression, its separate report, focused REWRITE/VERIFY checks, and Mermaid validation are complete. The resolver passed without a production fix. G06/P8 and the larger Program Semantic Model goal remain incomplete; this test closes only one target-snapshot certification-invalidation case.
