# Execution Report: P10 Occurrence Row Compaction

## Task Statement

Continue the ongoing implementation of the Program Semantic Model and class-recovery service described in [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). This P10 continuation addresses the corpus-sized dense occurrence directory: inspect all consumers, remove redundant occurrence storage while preserving stable function/kind/local-node identity, dense occurrence handles, query behavior, provenance, and snapshot compatibility. Include bounded backing/spill support, telemetry, focused tests, synchronized module documentation, and a design-plan checkpoint. Run focused Class Recovery validation. Keep the wider Program Semantic Model goal active while plan items and scale gates remain open.

## Execution Timeline

- **2026-10-23 17:24:52 UTC:** Created this execution report before the implementation audit.
- **Investigation:** Traced occurrence identity consumers, table backing, spill accounting, and snapshot codec/migration paths. The identity directory and occurrence table duplicated the same function, node kind, and local ID for each graph node.
- **Implementation:** Unified occurrence facts and durable identity rows, added a compact occurrence-order reverse permutation, wired all segments into spill accounting, and migrated the snapshot representation to schema v49.
- **Debugging:** Fixed consumer renames, telemetry field accounting, const-backed access, and legacy snapshot decoding discovered during incremental builds and tests. The initial full suite exposed both a storage-equivalence expectation mistake and a schema migration compatibility bug; both were corrected before the final full run.
- **2026-10-23 18:11:06 UTC:** Completed the documentation audit, report validation, and final report update. Elapsed wall-clock time: **46 minutes 14 seconds**.

## Implementation Details

- [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm) now stores dense occurrence facts directly in `SemanticNodeIndexTable` rows. Each fixed row includes function index, node kind, local ID, dense occurrence ordinal, exact-value and semantic-domain memberships, and ranges into the shared identity-text arena. A 32-bit occurrence-to-row permutation restores dense-handle order after the identity rows are sorted. The table validates/rebuilds this permutation, exposes occurrence-order compatibility accessors, reports per-segment bytes, and rejects stale direct-handle access after a structural change.
- [`services/class-recovery/src/class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) builds the unified rows, rebuilds the reverse directory after sorting, and reports row, text, and permutation storage in telemetry. Fixed duplicate spill arguments and stale telemetry references/counts found during compilation.
- [`services/class-recovery/src/semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm) maps the unified rows, identity text, and 32-bit reverse permutation as separate bounded spill segments with byte/count attributes.
- [`services/class-recovery/src/semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm) writes schema v49 without a duplicate top-level occurrences array. Schema v49 stores memberships on node identity rows. Schemas v20-v48 still join their legacy occurrence rows to identity rows; schemas before v20 ignore the node-index field because it did not exist in those versions. Streaming decode stages memberships and joins them by dense ordinal before rebuilding the reverse permutation. Duplicate v49 occurrence properties and malformed legacy/current layouts are validated.
- [`services/class-recovery/tests/class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm) adds `ClassRecoveryNodeIndexTest.RebuildsOccurrenceOrderThroughCompactReverseDirectory`, covering sorted identity order versus dense handle order, stale-handle rejection, membership edits, and iteration. Spill tests verify the mapped reverse-map segment and exact backing-byte accounting. Snapshot tests reconstruct a true v48 representation and verify v49 round trips and migration.
- [`services/class-recovery/tests/README.md`](../services/class-recovery/tests/README.md), [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md), [`services/class-recovery/README.md`](../services/class-recovery/README.md), and [`core/contracts/README.md`](../core/contracts/README.md) now describe schema v49 and the unified occurrence/identity storage. The core README was corrected during final review because it still described source-node occurrences as a separate `SemanticRowTable` use case.
- The P10 status checkpoint in [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) records the storage change and remaining scale/storage gates.

## Problems and Resolutions

1. **Consumer rename broke compilation.** A broad table migration changed `pending_view.node_index` to `pending_view.occurrences` in `semantic_regular_type_graph.cppm`, although this consumer still accesses the separate regular-type graph node index. Restored the correct field name.
2. **Stale telemetry code broke compilation.** The unified table no longer had the old `semantic_model_node_index_capacity_bytes` variable, and splitting the storage metrics expanded the field list beyond its declared `std::array` size. Replaced the obsolete metric with row/text/reverse-map metrics and corrected the field count.
3. **Backing-byte test compared unlike quantities.** The test compared mapped bytes with resident vector capacity, which is zero for an externally backed segment. Changed it to assert the mapped segment's own backed-byte count while retaining a separate storage-equivalence check.
4. **Const-backed lookup did not compile.** New const model reads called only mutable segment accessors. Added const overloads so query/storage diagnostics can inspect mapped immutable segments without detaching them.
5. **Legacy snapshot migration rejected newer identity rows in old-schema fixtures.** Eight tests reported `Semantic node index is not strictly sorted` because schema versions below 20 were consuming a node index that those versions never defined; their migration fixtures retained the field while downgrading the schema. Gated node-index decoding at schema v20 and kept optional membership parsing for older supported layouts. The dedicated migration checks and final full suite then passed.
6. **Documentation lagged the table change.** Final review found one stale Core README description; updated it to state that the node index owns occurrence facts and that the 32-bit permutation preserves dense-handle order.

No known test or compile failure remains from this continuation. The broader PSM plan still has open work listed in the design checkpoint; this storage change does not establish a hard RSS/page-residency bound or complete the 200,000-function resource gate.

## Validation

Build and test commands were run from the current worktree. Intermediate failures are listed because they exposed real integration or fixture issues:

| Command | Runs and result |
|---|---|
| `.\build.bat class_recovery --test` | Run once; failed compilation in about **59 seconds** because of the incorrect `pending_view.occurrences` rename. Fixed as described above. |
| `.\build.bat class_recovery` | Run once; failed in about **7.2 seconds** because the tests-off target graph had no `class_recovery_tests` target. This was a wrapper/mode mismatch, not a source failure; subsequent work used the service-local wrapper. |
| `.\services\class-recovery\build.bat --test` | Run eight times across compile fixes, focused tests, migration diagnosis, and final verification. Early invocations found the stale telemetry variable/array count, the mapped-byte assertion issue, a missing const accessor, and then eight schema-migration failures. The focused invocations passed after fixes. Per-invocation durations for these intermediate runs were not retained. |
| `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent:ClassRecoveryNodeIndexTest.RebuildsOccurrenceOrderThroughCompactReverseDirectory` | Focused validation passed: CTest **2/2** targets, including the filtered GoogleTest executable and Mermaid report validation. |
| `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins:ClassRecoverySnapshotTest.*:ClassRecoveryGuardContextIntegration.KeepsTypedDiscriminatorAtomsFunctionScopedAndDurable:ClassRecoveryAddressExpressionIntegration.ReplacingThunkDeltaRebasesFieldsAndRetractsOldAddressFacts:ClassRecoveryAddressExpressionIntegration.ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute:ClassRecoveryStaticDispatchIntegration.DiscoversAndRetractsRelocationBackedVirtualTargets:ClassRecoveryNodeIndexTest.*` | Migration/storage-focused validation passed: CTest **2/2** targets. |
| `.\services\class-recovery\build.bat --test` | Final full Class Recovery suite passed: CTest **2/2** targets. `class_recovery_tests` took **64.79 seconds**, Mermaid report validation took **22.72 seconds**, and total CTest time was **87.55 seconds**. Build output reported `ninja: no work to do`. |
| `git diff --check` | Checked the working diff. Git emitted Windows LF-to-CRLF conversion warnings for files under the repository's line-ending policy; no whitespace-error diagnostics were reported. |

The final full-suite run occurred after all source and migration fixes. Only documentation and this report changed after that run; no tests were rerun for those prose-only edits. No full-project build/test was run, in keeping with the feature-focused validation guidance.

## Performance and Process Reflection

- **Total wall-clock duration:** 46 minutes 14 seconds, from 17:24:52 to 18:11:06 UTC.
- **Phase-time estimate:** The session did not record per-edit timers. Based on the timeline, investigation/design took approximately 12 minutes, implementation/debugging approximately 19 minutes, builds/tests and their waits approximately 9 minutes, and final documentation/reporting approximately 6 minutes 14 seconds. These phase values are estimates, not command telemetry.
- **Measured command time:** The two root-wrapper runs with retained timings took 59 seconds and 7.2 seconds. The final CTest run took 87.55 seconds (64.79 seconds for the Class Recovery executable and 22.72 seconds for Mermaid validation). Durations for the other six service-wrapper invocations were not retained, so the full build/test wall time cannot be reconstructed exactly.
- **Validation frequency:** The root wrapper was run twice. The service wrapper was run eight times: three full-suite attempts (one storage assertion failure, one migration failure, and the final pass), two focused test passes, and three compile/build attempts that exposed and then cleared integration issues. No full-project validation was repeated.
- **Retries and setup cost:** One initial root-wrapper mode mismatch was avoided by switching to the feature-local wrapper. Several compile/test iterations were necessary because the storage layout crossed contract, service, spill, telemetry, snapshot, and migration code. The broad full-suite rerun was reserved for after targeted migration validation.
- **Parallelism/worktree conflicts:** No subagents or parallel worktrees were used for this slice; no file conflicts or duplicated implementation work occurred. The work remained in the requested worktree and preserved pre-existing changes.
- **Workflow improvement:** For another schema/storage migration, start with a short consumer inventory and an explicit compatibility matrix by schema version before editing. Then run one contract-focused filtered test, one migration-focused filtered test, and only afterward a single full feature suite. This would have caught the pre-v20 decode issue before the first broad test run. Capture timings directly from each wrapper invocation so the execution report can provide exact phase and command totals.

## Final Outcome

The redundant standalone occurrence table has been removed from the semantic model representation. Dense handles, stable identity lookup, memberships, spill backing, telemetry, and schema migration are covered by focused tests; the final Class Recovery test suite passes. Schema v49 is the current snapshot format, with legacy v20-v48 occurrence arrays still migrated into the unified directory. The relevant module documentation and P10 checkpoint are updated.

This completes the occurrence-row compaction slice only. The overall Program Semantic Model goal remains active: hard mapped-page/RSS bounds, compact durable generation publication, source-body-eviction equivalence, remaining nested payload compaction, and the planning-baseline 200,000-function measurements are still open.
