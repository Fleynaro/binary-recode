# P5 Memory-Slot Assignability Increment

## Task Statement

Implement the complete Program Semantic Model/class-recovery service described by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`: build a compact, durable whole-program semantic index over isolated Global DFGs; support contextual object and type views, scalar/class evidence, semantic tags, packed fields, interprocedural and virtual-call discovery, provenance and telemetry; use the supplied stress fixture; and complete the required unit, integration, snapshot, report and scale-bound tests. The service must avoid unsound equality claims, retain uncertainty and provenance, and respect the repository's memory/work budgets.

This bounded continuation addresses one P5 gap: exact full-width observations of a shared memory slot previously produced symmetric type-compatibility relations. Add a distinct directed `type_assignability` relation for a write/read pair on the same owner-relative slot. A stored lower type alternative must propagate from the STORE value to a LOAD value, and an upper consumer requirement must propagate back from that LOAD value toward STORE values. Preserve MAY strength, provenance, context isolation and resource bounds; do not claim exact value identity or nominal type equality. Add focused polarity and integration tests, persist the new rule compatibly, and update generated reports/documentation.

## Execution Timeline

- 2026-10-24 05:09:45 UTC: Began by reviewing P5 type constraints, exact field-slot derivation, relation persistence, and the plan's variance requirements.
- 2026-10-24 05:12–05:17 UTC (approx.): Added the directed relation/rule contract, STORE-to-LOAD candidate orientation, type-bound propagation polarity, snapshot schema migration, and focused tests.
- 2026-10-24 05:17–05:20 UTC (approx.): Built and ran the focused type-capability suite; it passed after recompiling the public C++ module graph.
- 2026-10-24 05:21:27 UTC: Ran full `REWRITE`; 223 GoogleTests passed, one was skipped, and the legacy proof-premise migration test exposed a test-adapter defect. Mermaid validation passed.
- 2026-10-24 05:22–05:24 UTC (approx.): Isolated the migration failure to moving JSON bundle rows while the adapter was only inspecting them; changed the adapter to copy until removal is required.
- 2026-10-24 05:24–05:25 UTC (approx.): Rebuilt and reran the single migration test; focused CTest passed.
- 2026-10-24 05:25:23 UTC: Ran full `VERIFY`; both the GoogleTest executable and Mermaid report validation passed.
- 2026-10-24 05:26–05:29 UTC: Audited regenerated report output, confirmed the test documentation entry, reran `git diff --check`, and recorded the remaining P5 scope.

## Implementation Details

The model now represents a mixed read/write slot with a distinct `SemanticRelationKind::type_assignability`. Read/read and write/write comparisons remain symmetric `compatible_type` relations. The P5 type-use solver sends lower alternatives forward and upper requirements backward on the new kind; the shared-slot relation carries MAY strength and its explicit `field_slot_type_assignability` rule bundle. Exact bits and nominal type equality are not asserted.

The durable relation-rule vocabulary advances to v17 and the model rule set to v32. Snapshot schema v51 persists the new relation kind/rule and continues to decode schemas v2–v50. The migration test adapter can construct a v50 model by removing v51-only assignability rows. The bounded candidate/edge budgets are unchanged; adding `is_write` used existing candidate-row padding, and its 40-byte static assertion keeps the documented 10 MB candidate payload bound.

Implementation and evidence:

- [Type constraints and bounded slot derivation](../services/class-recovery/src/semantic_type_constraints.cppm)
- [Semantic relation and rule contracts](../core/contracts/class_recovery.cppm)
- [Snapshot schema codec](../services/class-recovery/src/semantic_snapshot_codec.cppm)
- [Focused polarity, integration, and migration tests](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm)
- [Class Recovery test guide, including the polarity regression](../services/class-recovery/tests/README.md)
- [Legacy migration fixture adapter](../services/class-recovery/tests/class_recovery_tests.cppm)
- [Updated cross-function type-use report](../services/class-recovery/tests/reports/semantic_model/SharedCrossFunctionFieldSlotCarriesTypeUse.md)
- [P5 design progress notes](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md)

## Problems and Resolutions

The first full `REWRITE` run failed one test after all 225 GoogleTests had run: `ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively` failed while decoding the generated schema-v48 fixture. The root cause was in the test-only v51-to-v50 adapter: it moved each JSON bundle into a temporary array even when no v51 relation was removed, leaving the source bundle rows empty. The adapter now copies inspected bundles and replaces the relation payload only when an authorized v51-only rule is actually removed. The isolated migration test and final full suite pass after this fix. No production snapshot migration failure remains.

## Validation

Validation commands and results:

- `cmd /c build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.* --snapshot-mode=REWRITE` — passed CTest 1/1; included the new bound-polarity test and shared cross-function slot integration. The initial module rebuild took approximately 150 seconds, based on the command session's five 30-second waits plus completion.
- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE` — first run took 70.92 seconds total (GoogleTest 48.84 seconds, Mermaid validation 22.05 seconds) and failed only the migration-adapter test described above; 223 tests passed and one worker test was skipped.
- `cmd /c build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively` — reproduced the migration test failure directly in 0.30 seconds; the assertion reported the malformed generated v48 relation row.
- `cmd /c build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively --snapshot-mode=VERIFY` — passed CTest 1/1 after the adapter fix; the wrapper rebuilt the test module graph in approximately 90 seconds, and CTest took 0.17 seconds.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY` — passed CTest 2/2 in 68.57 seconds (GoogleTest 46.88 seconds, Mermaid validation 21.67 seconds).
- `git diff --check -- <changed source, test, documentation and report paths>` — exit 0; Git emitted only configured LF-to-CRLF working-copy notices.
- Manually checked that the generated cross-function report declares rule set v32 and contains a `type assignability` edge; the full Mermaid-validation target passed.

## Performance and Process Reflection

Start: 2026-10-24 05:09:45 UTC. Total wall time: about 17 minutes 13 seconds through final audit. Editing and source investigation took approximately 10 minutes 50 seconds; builds, tests and command waits consumed about 6 minutes 20 seconds, with the remainder in review and report updates. The first public-contract change triggered a broad C++ module rescan/rebuild; subsequent focused and full checks reused that build. Full REWRITE and VERIFY were run once each, plus one isolated migration reproduction and one filtered migration verification. The first REWRITE failure was a test fixture-adapter bug, not a production implementation failure; its direct reproduction took 0.30 seconds, and the code fix added one extra test-target rebuild. No agents or parallel worktrees were used. A similar change would be faster if versioned snapshot migration adapters had one shared conversion helper with direct unit coverage, preventing a full 225-test run from being the first detector of a JSON fixture-conversion defect. No full-project build was run because this increment only changes Class Recovery contracts/service/tests.

## Final Outcome

This P5 increment is complete: directed shared-slot assignability, schema/rule versioning, focused lower/upper polarity coverage, integration coverage, regenerated reports and full focused Class Recovery validation all pass. The broader PSM goal remains active and is not complete. Important open P5 work includes pointer-target read/write variance, recursive constraint solving, interprocedural guarded polymorphic nested-field closure, and the remaining P5 corpus/gates. These limits are also recorded in the design plan's latest dated note.
