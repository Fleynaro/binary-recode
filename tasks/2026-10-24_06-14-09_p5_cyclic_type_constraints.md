# Program Semantic Model P5 Continuation: Cyclic Type-Constraint Worklist

## Task Statement

Continue the active implementation of the Program Semantic Model described in the [design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). This increment validates the bounded lower/upper type-use solver on cyclic assignability components: seeded alternatives and requirements must reach only the directionally allowed members, a rootless cycle must not invent type evidence, repeated states must converge without unbounded work, and any propagation frontier or cycle telemetry must be explicit. Add focused regressions and update the plan, module documentation, and this execution report. The overall PSM implementation remains active and must not be described as complete.

## Execution Timeline

- 2026-10-24 06:14:09 UTC: Created this report before edits; selected recursive type-constraint convergence as the next open P5 gate.
- 2026-10-24 06:16 UTC (approx.): Added a directed three-node SCC regression, a disconnected rootless SCC, depth-frontier coverage, and aggregate worklist counters.
- 2026-10-24 06:18 UTC (approx.): The first test run found 8 facts where the test expected 6. A MAY edge returning to a MUST-seeded state created a weaker duplicate because certainty was part of the visited-state key.
- 2026-10-24 06:20 UTC (approx.): Changed worklist deduplication to key states without certainty, retain the strongest known strength, discard stale weaker queue items, and reprocess an identity only when a stronger route arrives.
- 2026-10-24 06:22 UTC (approx.): Both focused recursive-constraint tests passed; updated the P5 plan and service/test README documentation.
- 2026-10-24 06:26 UTC: Complete Class Recovery VERIFY passed, including all Mermaid report parsing.
- 2026-10-24 06:27 UTC: Final README wrapping and execution-report edits were checked; `git diff --check` returned exit code 0.

## Implementation Details

- Updated [semantic_type_constraints.cppm](../services/class-recovery/src/semantic_type_constraints.cppm) so the worklist identity is the occurrence, interpretation, machine/evidence widths, context, lower/upper polarity, and pointee capability. Certainty is tracked as an ordered value, with the strongest route retained for that otherwise-identical state. A weaker cycle return cannot add a redundant copy of an existing stronger fact; stronger routes can replace weaker state and are reprocessed. Aggregate OTel spans/logs now report processed states, candidate transitions, deduplicated transitions, stale queue entries, seed states, and depth frontiers.
- Added `ConvergesDirectionalBoundsAcrossRecursiveAssignabilityCycle` and `ReportsFrontierWhenRecursiveConstraintPathExceedsBound` in [class_recovery_type_capability_tests.cppm](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm). The first checks forward lower alternatives, backward upper requirements, no evidence in an unseeded SCC, certainty-aware cycle termination, no fabricated SameType/ExactBits, and span/log counters. The second checks the configured depth cap produces an incomplete model and points the frontier at the first omitted value.
- Updated [the service README](../services/class-recovery/src/README.md), [the tests README](../services/class-recovery/tests/README.md), and the [Program Semantic Model plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The plan explicitly leaves pointer-target covariance/contravariance, recursive type constructors, nested polymorphic field closure, and the full P5 gate open.

## Problems and Resolutions

- The first cycle regression observed 8 facts instead of its expected 6: two extra MAY facts returned to nodes already seeded with the same MUST fact. The root cause was including certainty in state identity, so the solver treated a strictly weaker route as new semantic information. The worklist now deduplicates by semantic identity and separately retains the strongest certainty. The focused and full suites passed afterward.
- The first build invocation used `build.bat` without the PowerShell current-directory prefix and failed immediately because PowerShell did not resolve it. Re-running as ` .\build.bat` succeeded; no files were changed by the failed invocation.
- Builds recompiled the Class Recovery module dependency graph after C++ module changes; this made each focused wrapper slower than the actual selected tests. A subsequent full VERIFY completed without another code failure.

## Validation

- Failed wrapper command: `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.* --snapshot-mode=VERIFY` - PowerShell command-resolution failure; under one second.
- First focused command: ` .\build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.* --snapshot-mode=VERIFY` - build succeeded, then 7 tests ran: 6 passed and the new SCC test failed on the 8-versus-6 redundant-fact assertion. CTest execution was 0.07 s; wrapper wall time was about 115 s including module rebuild.
- Corrected focused command: ` .\build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.ConvergesDirectionalBoundsAcrossRecursiveAssignabilityCycle:ClassRecoveryTypeCapabilityConstraints.ReportsFrontierWhenRecursiveConstraintPathExceedsBound --snapshot-mode=VERIFY` - passed, 2/2 selected tests; CTest total 0.08 s, wrapper wall time about 121 s including module rebuild.
- Full command: ` .\build.bat class_recovery --test --snapshot-mode=VERIFY` - passed both CTest entries. The GoogleTest executable ran 229 cases from 51 suites: 228 passed and one environment-filtered child-process worker was skipped. Runtime was 50.02 s. Mermaid validation parsed 4,889 diagrams across 686 Markdown reports in 21.94 s. Total CTest time was 71.99 s; wrapper wall time about 3 minutes including module rebuild.
- `cmd /c git diff --check` - run twice; both returned exit code 0. Git emitted only its working-copy LF-to-CRLF notices. No report snapshot changes or temporary files were produced by VERIFY.

## Performance and Process Reflection

- Wall-clock duration from report creation to final verification and report closeout: approximately 13 minutes.
- Estimated editing/investigation/documentation time: approximately 5 minutes; build/test waiting: approximately 7 minutes. Focused wrapper waits were about 115 s and 121 s; the full wrapper took about 3 minutes. Individual CTest timings are recorded above.
- Validation counts: the initial PowerShell invocation typo was run once; the focused type-capability wrapper was run twice (first exposed the cycle-strength duplication, second passed the two corrected tests); the full VERIFY wrapper was run once; `git diff --check` was run twice (before and after the final documentation wrap). No repository-wide build, formatter, or static-analysis command was run.
- Full verification was appropriate because the worklist's deduplication change affects every scalar, pointer, callback, and field-slot type-use path. No parallel-agent or worktree conflicts occurred. An initial precise assertion made the redundant certainty behavior visible immediately; adding the worklist-state dominance map was a contained fix.

## Final Outcome

This increment is complete: cyclic lower/upper type constraints converge with certainty-aware state dominance; unsupported rootless cycles add no facts; depth exhaustion remains explicit; OTel exposes aggregate traversal counts; the new focused tests pass; and full Class Recovery plus Mermaid validation passes. The overall Program Semantic Model goal remains active. Pointer-target covariance/contravariance, general recursive algebraic constraints/type constructors, interprocedural polymorphic nested-field closure, the remaining P5 gates, and the open P0-P12 implementation and 200,000-function resource gates remain follow-up work.
