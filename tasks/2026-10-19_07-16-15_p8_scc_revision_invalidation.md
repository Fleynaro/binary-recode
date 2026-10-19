# Program Semantic Model P8 Recursive Value Work

## Task Statement

Continue the user-authorized implementation of the Program Semantic Model in the current isolated worktree after the shared recursive identity-return checkpoint. Use the open P8/G06 requirements in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) to select a bounded capability, implement it with the required integration coverage and Markdown reports, preserve conservative behavior outside the proved subset, update telemetry/documentation as needed, and run focused validation. The overall Program Semantic Model goal remains active until its full plan and acceptance gates are complete. The next selected increment is source-revision invalidation for a grounded multi-function return component: replace one member body in the same service, then verify the fixed-point result and traversal use the new producer and never reuse stale alternatives.

## Execution Timeline

- 2026-10-19 07:16 UTC: Started after checkpoint `0061e24f`; the worktree was clean. Reviewed the P8/G06 gap table, fixed-point/widening plan, existing component summary solver, and relay-body graph-revision replacement fixture. Selected a same-entry component-member replacement test because it directly exercises source-revision invalidation after a completed recursive summary.
- 2026-10-19 07:19 UTC: Added a three-function Low P-code integration fixture that resolves a grounded A/B SCC, replaces B without replacing A or the caller, and verifies current producer identities, telemetry, recursive-reference behavior, and both traversal directions. The first run compiled but failed because the test read a bounded result category from the span status instead of its documented outcome attribute; corrected it and the test passed.
- 2026-10-19 07:23 UTC: Added the generated report, README and design-plan progress note. A combined regression run caught a misplaced traversal-completeness assertion in the preceding shared-return fixture; moved the assertions to the new revision-replacement fixture and reran the full focused selection successfully. Mermaid validation completed at 07:27 UTC.

## Implementation Details

[`global_dfg_integration_tests.cppm`](../services/global_dfg/tests/global_dfg_integration_tests.cppm) adds `ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer`. One service instance first installs `caller -> A <-> B`, resolves the two grounded terminal producers, then replaces B at the same function identity and entry with a different literal return. Assertions verify that B's graph version changes while A's does not; both pre- and post-replacement fixed points are complete; the post-replacement result contains A's prior producer and B's new producer but no old B revision; the component span reports a complete two-edge SCC; and `recursive_reference` retains Unknown while naming the current A/B terminal values only. Caller-rooted backward traversal reaches both current producers, omits the old B revision and is complete; forward traversal reaches the unchanged local observer. Its generated snapshot is [`ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer.md`](../services/global_dfg/tests/reports/interprocedural/ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer.md). The Global DFG README, test README, and design-plan P8 progress section now describe this bounded graph-revision regression and explicitly leave general epoch/certification invalidation open.

## Problems and Resolutions

The first test version treated `TelemetrySpan.outcome` as the solver's result category. The service records the stable category under `recode.global_dfg.recursive_return.outcome`, so the test now checks that attribute on the captured component span. A later six-case VERIFY run failed because a patch had accidentally inserted the new fixture's complete-traversal assertion into the preceding shared-return test, whose direct traversal correctly exposes two cycle frontiers. Removed that misplaced assertion and retained the completeness checks only in the new fixture; the corrected six-case run passed. No production-code defect was found.

## Validation

The new report was generated and then passed snapshot VERIFY as part of this focused Global DFG selection:

```powershell
.\build.bat global_dfg --test "--gtest_filter=GlobalDfgLowPcodeReports.GroundedMutualRecursiveReturnComponentUsesAllTerminalValues:GlobalDfgLowPcodeReports.GroundedBranchingMutualRecursiveReturnComponentUsesEveryBaseValue:GlobalDfgLowPcodeReports.GroundedBranchingMutualRecursiveReturnComponentMergesAtSharedReturn:GlobalDfgLowPcodeReports.ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer:GlobalDfgLowPcodeReports.UngroundedMutualRecursiveReturnComponentRemainsUnknown:GlobalDfgReturnRelaySummaries.ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition" --snapshot-mode=verify
```

Final VERIFY completed in 25.0 seconds; CTest passed 1/1 executable in 0.11 seconds, with all 6 selected GoogleTests passing. Focused REWRITE of the new report passed in 23.7 seconds (CTest 1/1 in 0.11 seconds). An earlier REWRITE passed after correcting the telemetry assertion in 25.0 seconds; the first cold REWRITE took 95.2 seconds and failed only that incorrect test assertion. An intermediate combined VERIFY took 52.5 seconds and found the misplaced assertion described above; no snapshots were rewritten to mask it.

The dependent Class Recovery test and all checked-in Global DFG report diagrams passed:

```powershell
.\build.bat class_recovery --test "--gtest_filter=ClassRecoveryRegularTypeGraph.ProjectsFieldsTransitivelyAndStopsInsideRecursiveCallComponent" --snapshot-mode=verify
```

The wrapper completed in approximately 123.8 seconds after dependent module/test rebuild. CTest passed 2/2: the selected Class Recovery test in 0.08 seconds and `class_recovery_mermaid_validation` in 19.00 seconds. `git diff --check` passed; Git only warned that CRLF conversion may occur on Markdown writes. No full Global DFG/Class Recovery/project suite, formatter, or static analysis was run.

## Performance and Process Reflection

Wall-clock duration was approximately 11 minutes (07:16-07:27 UTC). Investigation and scope selection took about 2 minutes; fixture, assertions, report and documentation edits took about 4 minutes; build/test waits took about 5 minutes. The first cold Global DFG wrapper took 95.2 seconds, mostly full reconfiguration/build; later test-module recompilation wrappers took 23.7-25.0 seconds. The dependent Class Recovery build took 123.8 seconds, while its selected test plus report parser took 19.08 seconds. One 52.5-second VERIFY retry exposed a test-edit placement error, which was corrected before the final passing VERIFY. There were no parallel agents, worktree conflicts, rebases, or duplicated implementations. Focused Global DFG cases and the dependent class consumer were chosen because this increment changes only integration tests/report expectations and validates an existing service revision-refresh contract; full suites and format/static-analysis checks were intentionally skipped.

## Final Outcome

The bounded grounded multi-function return solver now has integration evidence that replacing one component member invalidates old producer identities without rebuilding the caller or sibling member. The new report displays the current component and traversal, OTel outcome/edge-count assertions and recursive-reference differential checks pass, and the Mermaid parser accepts the generated diagram. No production fix was needed. General recursive value/memory lattices, computed recurrence solving, alias/target epoch invalidation, deterministic widening, and broader differential coverage remain open; P8/G06 and the overall Program Semantic Model goal are still incomplete.
