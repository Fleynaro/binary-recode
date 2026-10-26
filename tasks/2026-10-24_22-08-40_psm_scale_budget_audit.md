# Program Semantic Model Scale-Budget Audit

## Task Statement

Assess the completed 100,000-callsite fan-in stress run against the repository's planning baseline of 200,000 functions, 10 million instructions, and 500,000 references. Identify which measured runtime and retained-memory costs can be attributed to current whole-program passes, distinguish exclusive stage time from inclusive span duration, and select or implement one bounded improvement with focused validation. Do not claim baseline readiness from a single stress result.

## Execution Timeline

- 2026-10-24 22:08:40 UTC: Started after the L2 fan-in test passed; recorded the measured runtime, report artifacts, and approximate resident memory from the preceding task.

## Implementation Details

Investigation not started.

## Problems and Resolutions

None recorded yet.

## Validation

No additional commands run yet.

## Performance and Process Reflection

Task start time is recorded above. Investigation, editing, build, and test durations will be recorded as they occur. Prefer focused measurements and avoid rerunning the full 100,000-callsite test unless an implementation change requires it.

## Final Outcome

In progress.
## Continuation Note (2026-10-24 UTC)

### Execution Timeline

- 22:30 UTC: Revalidated the worktree and inspected the prior full VERIFY and focused semantic-regression logs. The full suite still had 45 failures; the focused log narrowed the memory-state/telemetry/report issues to 10 tests.
- 22:31–22:34 UTC: Ran `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryRegularTypeGraph.*`. Build and CTest took about 174 seconds; 6/8 selected tests passed. The two failures were report identity drift and assertions whose telemetry expected caller-guarded projections under a metric that only counted callee-local discriminator comparisons.
- 22:35–22:38 UTC: Added a caller-context guard count at the actual field-projection boundary, reserved its span key before the 128-attribute capture cap, emitted a bounded lifecycle log, and updated the focused telemetry assertions.
- 22:39–22:42 UTC: Ran `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryRegularTypeGraph.ImportsDistinctCallerGuardsIntoOneSharedCalleeView`. The incremental module rebuild and CTest took about 179 seconds; the focused test passed.

### Implementation Details

- The packed `SemanticPointerOccurrenceIndex` in `services/class-recovery/src/class_recovery_service.cppm` replaces repeated scans over type evidence and object roots with a temporary one-bit-per-occurrence membership index. A prior enabled 100k-callsite L2 run passed in 21.0 seconds total, with 11.4 seconds in semantic build versus the previous recorded 148.0-second semantic stage; this remains one fixture measurement, not baseline-scale proof.
- `core/contracts/class_recovery.cppm` now handles context rows whose guard routes are all empty without incorrectly treating the global predicate arena as that row's local range. The rebuilt `ClassRecoveryRegularTypeGraph.*` suite no longer throws; the remaining two failures were separate report/telemetry assertions.
- Caller-guarded projected fields now have a dedicated `class_recovery.projected_caller_guarded_field_count` span attribute and lifecycle log. This measures guard-bearing invocation contexts actually attached to projected views, rather than conflating them with callee-local guarded-load comparisons.

### Problems and Resolutions

- The first full VERIFY remains red: 233 tests, 187 passed, one intentional skip, and 45 failed; Mermaid validation completed. Failures include stale legacy-schema fixture policies, report snapshots whose model IDs changed under the v52 build-policy manifest, late span attributes omitted by the bounded 128-attribute test capture, and genuine memory-state/target-overlay assertions that still require investigation.
- The selected regular-type-graph telemetry test initially failed because its assertion named caller invocation guards while the production counter only counted one different evidence category. Added a matching aggregate at the projection operation instead of weakening the assertion.
- The empty-predicate context-view defect was corrected and compiled as part of the focused rebuild.

### Validation

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryRegularTypeGraph.*` — build succeeded; 6 passed, 2 failed (one report identity mismatch and the telemetry mismatch subsequently fixed). Wall time: about 174 seconds.
- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryRegularTypeGraph.ImportsDistinctCallerGuardsIntoOneSharedCalleeView` — build and focused test passed. Wall time: about 179 seconds; CTest reported 1/1 target and 0.22 seconds test time.
- `tasks/2026-10-24_scale_budget_full_verify.log` — broad Class Recovery VERIFY evidence: 45 failures among 233 tests; not a pass.
- `tasks/2026-10-24_scale_budget_semantic_regressions.log` — selected failing memory-state, stress, and overlay regressions, used to split the remaining failures.

### Performance and Process Reflection

- This continuation consumed roughly 12 minutes of wall time from initial revalidation through the focused pass. Two C++ module rebuilds consumed about 5.9 minutes; the actual selected GoogleTest execution took under one second each. Most time was compiler/module dependency rebuild, not test execution.
- The full suite was run once and not repeated after the narrow telemetry change. One focused suite exposed independent issues; after changing the telemetry contract, only the single affected test was rerun.
- The large number of module consumers makes even a small exported-module service edit trigger a costly rebuild. Future edits should be batched before building; where possible, keep implementation-only changes out of widely imported contracts and use the narrowest CTest selection.

### Final Outcome

- The L2 scaling improvement remains measured and the focused caller-guard telemetry test now passes.
- The PSM objective remains active and incomplete. The 45-test full-suite failure set, stale snapshot/schema fixtures, broader whole-model bounded-storage gate, and planning-baseline scale validation remain open.
