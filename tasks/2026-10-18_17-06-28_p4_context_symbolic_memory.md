# P4 Context and Symbolic Memory

## Task Statement

Implement and validate P4 of todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md: represent object paths, affine expressions, abstract memory regions, points-to and escape constraints; project typed guards onto the object/value they constrain; track epoch and lifetime state; handle strong and weak updates and call clobbers under Global DFG gap G07; and cover nested versus inline objects, arrays, globals/TLS/stack storage, and unknown calls. The P4 gate requires the planned S1.3-S1.12/S1.15 and S3.4/S3.9/S3.12 machine contracts to preserve explicit uncertainty where evidence is incomplete. Continue in the existing isolated worktree, retain the larger Program Semantic Model objective, include focused tests and necessary report/documentation/telemetry changes, and validate the affected Class Recovery and Global DFG behavior.

## Execution Timeline

- 2026-10-18 17:06:28 UTC: Started a P4 coverage audit after saving the prior P3 CAST correction as commit 532969cd.
- 2026-10-18 17:08 UTC (approx.): Audited the P4 contracts and named S1/S3 fixtures. Affine field terms, typed guard alternatives, field epochs, memory-state alternatives, stack/global/TLS origins, and the named lifetime/overlap tests already existed. The design gap was explicit region flow: points_to relations existed but the production builder emitted no PointsTo rows, and the public model had no escape-fact contract despite the S1.15 fixture.
- 2026-10-18 17:24 UTC (approx.): The first focused S1.15 run failed because the value stored into the global pointer slot had no target row for the publisher's stack region. The model anchored the stack region at entry-RSP while the published address was an adjusted SSA value.
- 2026-10-18 17:29 UTC (approx.): Added directed PointsTo propagation over normalized address-expression relations and signed region-relative coordinates. The next run passed the -0x20 target/escape assertions but snapshot encoding found open unknown_external facts carrying must; capped that shared-region evidence at unknown.
- 2026-10-18 17:36 UTC (approx.): Added schema-v29 coordinate persistence, schema-v28 compatibility coverage, coordinate-count telemetry, and report assertions. The compatibility test exposed an overbroad migration helper that removed historical relation offsets too; changed the PointsTo/Escape JSON property name to region_displacement.
- 2026-10-18 17:39 UTC (approx.): Focused schema and lifetime assertions passed, but the 10,000-function relay exposed quadratic provenance growth and excessive memory use. Replaced copied ancestry lists with compact parent/support links, added a PointsTo deduplication index, and stopped re-enqueuing a value when only its provenance support set grows.
- 2026-10-18 17:44 UTC (approx.): The 10,000-function relay passed in 9.35 seconds. Full snapshot REWRITE and VERIFY runs each passed all 127 Class Recovery tests and Mermaid validation. A full REWRITE found stale schema/rule expectations in three tests; updated those compatibility assertions and reran both full modes successfully.
- 2026-10-18 17:56:12 UTC: Final diff review and git diff --check completed. Preparing a verified checkpoint commit; remaining G07 alias/update/clobber rules and broader P4 gate coverage remain subsequent work.

## Implementation Details

The existing model carries object-view groups, field-relative offsets and affine terms, typed contexts, current-memory facts, and origin/lifetime evidence. P4 now adds a separate abstract-region table plus queryable PointsTo/Escape rows. PointsTo includes an optional signed coordinate within a known region; normalized address calculations propagate the coordinate from an entry-SP, absolute, or TLS region root. Unknown external origins remain shared/open and do not acquire fabricated offsets. Escape facts retain the target coordinate when a pointer crosses global/TLS storage, returns, reaches an unknown call, or is explicitly captured. The S1.15 regression verifies the global slot and stack pointee remain separate and that entry-RSP-0x20 survives both query and snapshot reload. PointsTo propagation stores compact local support links instead of materializing full ancestor paths.

Relevant changes are in [class_recovery.cppm](../core/contracts/class_recovery.cppm), [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm), and [class_recovery_lifetime_integration_tests.cppm](../services/class-recovery/tests/class_recovery_lifetime_integration_tests.cppm). Related service and contract documentation and the P4 checklist in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) were updated. Schema 29 persists region_displacement; schema 28 remains readable and migrates missing coordinates as unknown.

## Problems and Resolutions

The first implementation omitted address-expression inclusion edges, so an adjusted local address did not inherit its entry-SP region. Directed propagation now composes checked signed displacements and the regression verifies -0x20. Snapshot validation then exposed a certainty mismatch: the shared open Unknown region cannot claim must membership. Facts for that shared region are now unknown while known stack, absolute, and TLS regions retain their evidence strength. The schema-v28 migration test initially removed all byte_displacement properties, including historical relation offsets; region_displacement scopes migration to PointsTo/Escape rows. Finally, copying full provenance ancestry made long relay propagation quadratic; compact parent/support links plus indexed deduplication restored bounded resource use.

G07 alias queries, strong/weak memory updates, call-clobber rules, and the remaining named P4 fixture gate are still open.

## Validation

The preceding P3 follow-up passed the full Class Recovery VERIFY suite: 127 GoogleTests and Mermaid validation over 3,825 diagrams in 528 reports, about 34 seconds total.

P4 validation:

- .\build.bat class_recovery --test --gtest_filter=ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct: the first run failed the new PointsTo target assertion. CTest also passed Mermaid validation in 16.34 seconds; command wall time was 26.1 seconds.
- Focused S1.15 REWRITE runs exposed an open Unknown-region fact carrying must and a schema-v28 fixture migration that removed historical relation offsets. Both defects were fixed, and the final focused S1.15 run passed. The broad MSVC module rebuilds during this iteration each took about 1.5-2 minutes.
- .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryScale.TenThousandFunctionRelayUsesIterativePointerTransfer: passed; the relay case took 9.35 seconds, Mermaid validation took 14.78 seconds, and total wall time was 24.16 seconds.
- .\build.bat class_recovery --test --snapshot-mode=rewrite: passed all 127 tests (11.28 seconds in the test executable) and Mermaid validation (16.94 seconds); total wall time was 28.25 seconds.
- .\build.bat class_recovery --test --snapshot-mode=verify: passed all 127 tests (11.75 seconds in the test executable) and Mermaid validation (16.20 seconds); total wall time was 28.19 seconds.
- An earlier full REWRITE attempt was stopped after the 10,000-function relay consumed about 2 GB and 144 seconds. This exposed the provenance scalability defect, which was fixed before the successful focused stress run and full suite.
- git diff --check completed without whitespace errors. No formatter or static-analysis tool was run because neither was requested.

The generated report updates reflect the current schema/model identity and rule set. Full REWRITE regenerated the baselines and the subsequent full VERIFY confirmed them.

## Performance and Process Reflection

Elapsed wall time was about 50 minutes from the UTC task start at 17:06:28 to the final review at 17:56:12. Investigation and code review took about 10 minutes; implementation, comments, tests, docs, and report updates about 20 minutes; compiler/test runs and module rebuild waits about 20 minutes. The focused S1.15 regression and relay stress test provided fast feedback, followed by one full REWRITE and one full VERIFY after fixes stabilized. Focused iterations found two modeling/compatibility defects and one scalability defect; the latter temporarily consumed about 2 GB before correction. No parallel-agent or worktree conflicts occurred. Similar work can move faster by extracting a narrow test executable to reduce broad MSVC module rebuilds and by using compact provenance links from the first implementation.

## Final Outcome

Abstract regions, directed PointsTo propagation, region-relative address coordinates, Escape facts, bounded queries, schema-v29 persistence with schema-v28 compatibility, coordinate telemetry, the S1.15 lifetime regression, and updated generated reports are implemented and pass the focused and full validation listed above. This checkpoint is ready to commit. G07 symbolic alias queries, strong/weak update and call-clobber semantics, and the remaining P4 fixture gate are not complete; the overall Program Semantic Model goal remains active.
