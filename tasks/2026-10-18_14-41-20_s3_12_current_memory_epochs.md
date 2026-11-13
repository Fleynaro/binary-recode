# S3.12 Branch History and Current Memory Epochs

## Task Statement

Continue the Program Semantic Model roadmap after S3.11. Audit and complete S3.12 from `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`: keep branch-history evidence from an earlier memory value separate from the value proven current at a later access, allow a later guard on the new value, and reject impossible conjunctions or valid paths. Review the existing class-recovery and Global DFG coverage, add any missing regression test or implementation fix, ensure paired reports are accurate, update roadmap and test documentation, run focused and appropriate full Class Recovery validation, and commit this slice before moving to the next roadmap item.

## Execution Timeline

- 2026-10-18 14:41:20 UTC: Started the S3.12 audit immediately after committing S3.11 as the prior savepoint.
- 2026-10-18: Confirmed the current-state implementation and end-to-end test are already present. The class-recovery fixture verifies separate pre-STORE and post-STORE LOAD identities, exact current-state facts before two field accesses, historical/current predicates, group query projection, snapshot round-trip, telemetry, and paired report generation.
- 2026-10-18: Confirmed direct Global DFG positive and negative coverage was added later than the older task-history note that listed it as outstanding. Ran the three focused discriminator tests; all passed.
- 2026-10-18: Updated the roadmap and Class Recovery test README to record S3.12 closure and its evidence. No production-code change was necessary.

## Implementation Details

S3.12 already has end-to-end support in the [memory-epoch stress test](../services/class-recovery/tests/class_recovery_stress_tests.cppm): the historical `kind == 1` comparison stays attached to the first LOAD, an exact STORE provides current `kind = 2` at later field access points, and a distinct post-STORE LOAD guards the nested access. The report shows the STORE provenance and keeps route-level MAY certainty separate from whole-state MUST consensus. The service test also checks memory-state query and group APIs, telemetry, and snapshot round-trip. Direct Global DFG tests cover an exact known STORE, an unknown-value STORE, and a reassigned-object-base counterexample. Only roadmap/test documentation needed updating.

## Problems and Resolutions

An earlier historical task-log entry described direct Global DFG current-state tests as remaining work. Reviewing the later continuation showed those tests were subsequently added. This was stale task-history wording, not a code or coverage gap; current tests were rerun directly.

## Validation

Validation completed:

- `.\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgDiscriminator.ExactStoreReplacementEstablishesCurrentTagAtLocalAccess:GlobalDfgDiscriminator.UnknownStoreValueKeepsCurrentTagFrontierOpen:GlobalDfgDiscriminator.ReassignedObjectRegisterDoesNotProveSameObject` passed. The Global DFG CTest entry passed (test executable 0.08 s; CTest 0.26 s); wrapper wall time was approximately 79 s because changing feature mode reconfigured and rebuilt module targets.
- `.\build.bat class_recovery --test --snapshot-mode=verify` passed immediately before this S3.12 audit as part of S3.11 completion. That full run includes `ClassRecoveryStress.KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate`, passed both CTest entries, and Mermaid-validated the current S3.12 semantic/raw reports (test executable 9.10 s; Mermaid validator 15.13 s; wrapper approximately 118 s).
- `git diff --check` passed after the documentation update.
- No source code changed in this audit, so no new Class Recovery build was required. No unrelated full-project suite or formatting/static-analysis tool was run.

## Performance and Process Reflection

Total wall time was about 2 minutes from report creation to documentation update. Investigation and history reconciliation took roughly 35 seconds, documentation edits about 10 seconds, and the focused Global DFG build/test plus wait about 79 seconds. The focused command ran once and passed. No retries, environment failures, parallel agents, worktree conflicts, or duplicated work occurred. The broad Class Recovery VERIFY had just passed in the preceding S3.11 slice and was reused as coverage evidence because this audit made documentation-only edits. A current task log that links earlier follow-up notes to their later closure would reduce repeated archaeology in future roadmap audits.

## Final Outcome

S3.12 is covered end-to-end: historical guards, current STORE-established state, subsequent guards, conservative negative cases, APIs, snapshot persistence, telemetry, and paired reports all have tests. The focused direct Global DFG cases passed, and the current full Class Recovery VERIFY/Mermaid run passed with the same source. Roadmap and test documentation now identify the completed evidence. No production changes were required. Commit this audit/closure as the S3.12 savepoint, then continue with S3.13.
