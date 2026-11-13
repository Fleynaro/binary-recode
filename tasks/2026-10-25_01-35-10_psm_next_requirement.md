# Program Semantic Model Continuation

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service specified by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` and `todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve the full scope: required Global DFG extensions and contracts; an independently usable class-recovery service; mandatory structured logs and OpenTelemetry spans; automatic whole-program analysis; compact durable fact/index storage with provenance and bounded memory; and all planned unit, integration, and stress tests. Inspect the current worktree and plan evidence, select the next unfinished requirement, implement it with focused tests and documentation, run the narrowest relevant build and validation, and keep the overall goal active until every requirement is implemented and verified.

## Execution Timeline

- 2026-10-25 01:35:10 UTC: Began this continuation and created this report before inspecting implementation state.
- 2026-10-25 01:35-01:39 UTC: Confirmed the worktree and audited open acceptance gates. P5 still lacks call-contextual polymorphic field propagation and a complete recursive solver; the current lower/upper type-use worklist has a depth bound but no independent cap on relation-index construction or unique transfer states. Selected the missing explicit work budget as the next bounded P5 increment, preserving a scoped frontier when it is exhausted.
- 2026-10-25 01:39-01:42 UTC: Added independent caps for relation rows scanned, eligible relation postings, unique states and transition attempts. Added synthetic subcases that force each cap and assert deterministic partial frontiers and retained prefix evidence. Focused compilation is next.
- 2026-10-25 01:42-01:46 UTC: First focused build compiled the service module but failed in the new test because the internal budget type needed its `detail` namespace. Corrected the qualification; rerunning the same focused validation.
- 2026-10-25 01:46-01:48 UTC: The corrected four-budget focused test passed. Expanded the work bound after auditing initialization: scanning many duplicate seed rows can exceed the state limit without increasing unique states, so seed rows now have an independent cap and test. Added service/test/plan documentation; a focused rebuild is required.
- 2026-10-25 01:48-01:54 UTC: The next build compiled the service but found the fifth test declaration still lacked the internal namespace qualifier. Corrected it; this was a test-only name-lookup failure.
- 2026-10-25 01:54-01:57 UTC: The final focused budget regression, all type-capability constraint tests, full Class Recovery VERIFY, and scoped diff check passed. Updated plan and execution evidence.

## Implementation Details

- [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md): audited open P4/P5/P10 gates and the latest P5 progress. The active type-use transfer used a certainty-aware lower/upper worklist and recorded depth frontiers, but its temporary relation adjacency and state maps had no explicit cardinality ceilings.
- [semantic_type_constraints.cppm](../services/class-recovery/src/semantic_type_constraints.cppm): now bounds relation-row scans (2,000,000), eligible adjacency relations (500,000), seed-row scans (2,000,000), unique type-use states (250,000), and adjacency visits (1,000,000). Each exhausted dimension records a specific first-omitted frontier, preserves the completed prefix, and marks the model incomplete. The copied adjacency holds at most one million 32-bit relation handles (4 MiB payload); STL container and allocator overhead is not included in that payload cap.
- [class_recovery_type_capability_tests.cppm](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm): adds a synthetic regression that independently exhausts all five limits and checks retained evidence, incomplete status, precise frontiers, identity-negative invariants, and aggregate span/log attributes.
- [service README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [design progress](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) document the limits and the still-open P5/P10 scope.

## Problems and Resolutions

Two focused builds failed because test declarations used the internal budget type without its `class_recovery::detail` namespace; the service module compiled both times. Qualifying the four initial declarations made the four-budget focused case pass, then the fifth seed-budget declaration exposed the same lookup issue. Qualifying that final declaration fixed the test compile. These were test-only name-lookup errors, not semantic or environment failures. The full plan remains much larger than this increment: guarded interprocedural polymorphic field closure, full P4 epochs/aliasing, whole-model residency, the complete fixture matrix, and baseline-scale measurements are still open.

## Validation

Validation completed:

- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.BoundsTypeUseTransferWorkAndReportsFrontiers` — run three times. The first compile failed on missing namespace qualification. The second, with four limits, passed the test (0.18 sec); after adding the seed-row cap the next compile exposed one missed fifth qualification. The final run passed 1/1 CTest target (0.18 sec); its incremental build/test command took about 26 sec.
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.*` — passed 1/1 CTest target; CTest time 0.11 sec, command about 2.3 sec.
- `.\services\class-recovery\build.bat --test` — passed 2/2 CTest targets: `class_recovery_tests` 61.65 sec and `class_recovery_mermaid_validation` 56.29 sec, 117.99 sec total CTest time. The build wrapper completed in about 115 sec.
- `git diff --check -- services/class-recovery/src/semantic_type_constraints.cppm services/class-recovery/tests/class_recovery_type_capability_tests.cppm services/class-recovery/src/README.md services/class-recovery/tests/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` — passed with no whitespace errors; Git emitted only LF-to-CRLF working-copy notices.

## Performance and Process Reflection

Total wall-clock duration was about 22 minutes (01:35:10-01:57:28 UTC). Investigation and plan/source audit took about 4 minutes; implementation, focused regression design, and documentation took about 7 minutes; build/test waiting took about 10 minutes; report and final diff review took about 1 minute. These phase splits are estimates from milestones. Two source-module builds each took about 3 minutes 50 seconds and failed only while compiling the test module; a third focused run after the namespace corrections completed in about 26 seconds. The whole type-capability filter took about 2.3 seconds, and the final feature suite took about 115 seconds wall time (117.99 seconds reported CTest time). The focused regression command ran three times, the whole type-capability filter once, and the complete feature suite once. No environment or dependency setup retries occurred. Running the narrow filter first exposed the test integration issue; changing one parameter type invalidated many dependent C++ module builds, so batching source/test edits before the final focused rebuild would have saved several minutes. The service's temporary adjacency handle payload is bounded, but allocator overhead and whole-model RSS are not measured by this increment; the separate P10 gate remains open.

## Final Outcome

This increment is complete: type-use propagation now has independent row, relation, seed, state, and transition bounds with precise incompleteness frontiers, OTel counters/logs, tests, and synchronized documentation. Focused constraint tests and the complete Class Recovery VERIFY suite pass. P5 as a whole and the overall Program Semantic Model objective remain active; guarded polymorphic field instantiation, broader recursive solving, P4 state semantics, P10 whole-build residency, the full attachment matrix, and baseline-scale measurements still require work.
