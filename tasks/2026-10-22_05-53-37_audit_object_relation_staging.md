# PSM Continuation: Audit Object-Relation Staging

## Task Statement

Continue the Class Recovery Program Semantic Model work after checkpoint `ffe5d15d`. Audit temporary object, address, and subobject relation staging; identify all producers, deduplication consumers, and durable handoff points; then implement the next safe peak-memory reduction without changing relation facts, certainty, ordering, model identities, cancellation, or work budgets. Add focused semantic and OpenTelemetry lifecycle coverage, update service/test documentation and the PSM design ledger, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and continue toward the broader PSM objective.

## Execution Timeline

- 2026-10-22 05:53:37 UTC - Started the object/relation staging audit from a clean worktree after committing lifetime-analysis releases.
- 2026-10-22 05:54-05:55 UTC - Traced each relation staging container to its last producer and consumer. Confirmed the pending subobject facts move into the durable relation table before the next type-evidence pass and that the deduplication keys have no later reads.
- 2026-10-22 05:55-05:56 UTC - Added a release boundary immediately after the relation-to-object-group join, with per-container counts, scoped payload estimates, zero-remainder checks, a span, and a structured lifecycle log. Extended the constructor-phase vbtable regression and service/design documentation.
- 2026-10-22 05:56-05:58 UTC - Focused VERIFY rebuilt the changed service and dispatch test executable (54 Ninja targets), then passed the selected GoogleTest case and Mermaid report validation.
- 2026-10-22 05:58-05:59 UTC - Full Class Recovery VERIFY passed incrementally without rebuilding targets.
- 2026-10-22 06:00 UTC - Reviewed the source/test diff and confirmed the existing fixture still checks the exact MUST `SubobjectAt(+0x40)` relation after `build` returns.
- 2026-10-22 06:02 UTC - Committed the verified slice as a checkpoint (`perf(class-recovery): release object relation staging`).

## Implementation Details

The build-local `emitted_static_object_relations`, `emitted_resolved_address_relations`, and `pending_resolved_subobject_keys` sets now end after the final object/relation materialization pass. The pending relation vector is also swapped out after its facts have been moved into `model->relations` and its symmetric object-group links have been formed. The insertion boundary is documented in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm); durable model facts, relation order, certainty, and group IDs are unchanged.

The new `class_recovery.release_consumed_object_relation_staging` span and structured log report all four input row counts, an estimated payload size, the last consumer and release strategy, and the zero-row remainder. The estimate covers set key values and the pending vector buffer; it explicitly excludes tree-node allocator metadata and nested relation payloads transferred to the model.

The existing [constructor-phase dispatch integration test](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) now checks the pending key/fact counts, nonzero estimated storage, zero remainder, and lifecycle-log parity. Its existing post-build semantic assertions continue to require the base phase's exact MUST `SubobjectAt(+0x40)` relation and reject certainty for the later route after the unknown call effect. Root [service documentation](../services/class-recovery/README.md), [source documentation](../services/class-recovery/src/README.md), [test documentation](../services/class-recovery/tests/README.md), and the [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) describe the boundary and estimate scope.

## Problems and Resolutions

One documentation patch initially missed because its context sentence differed from the current test README. The exact paragraph was reread and the update was applied at the matching fixture description. No source or test failure occurred. Git reported the repository's normal LF-to-CRLF working-copy notices; `git diff --check` found no whitespace errors.

## Validation

- `git diff --check` - passed before tests and again after all source/documentation edits.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryDispatchIntegration.TracksVbptrTableSelectionAcrossConstructionPhases` - passed. One focused test executable and Mermaid validation passed (CTest 2/2; GoogleTest executable 0.10 s, Mermaid validation 21.02 s, CTest 21.24 s). The first invocation reconfigured CMake and rebuilt 54 Ninja targets; total command wall time was about 138 s, most of which was compile/setup time.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed incrementally (CTest 2/2; full Class Recovery executable 13.49 s, Mermaid validation 20.13 s, CTest 33.65 s; command wall time about 33.5 s).
- Full-project build/tests, formatting, and static analysis were intentionally skipped: this slice changes only Class Recovery, and the module's full VERIFY covers its registered executable and generated Mermaid reports.

## Performance and Process Reflection

Task start time was 2026-10-22 05:53:37 UTC; elapsed wall time through the checkpoint commit was 8 minutes 24 seconds. The main investigation-and-edit phase took about 3 minutes; the focused configure/rebuild/VERIFY took about 138 seconds, and the incremental full VERIFY took about 34 seconds. Test commands were each run once; the focused build required one uninterrupted command with four bounded output continuations because the command runner yields at 30 seconds. No validation retries were needed. The broad rebuild was caused by CMake regeneration and dependent test-module compilation, not by repeated work. A narrower existing target-only build could shorten future compile feedback, but the wrapper's focused test mode is required for the registered VERIFY and Mermaid checks.

## Final Outcome

This object/relation staging slice is implemented, verified, and committed. The broader PSM memory-residency audit and the overall PSM completion objective remain open; the next audit continues under a separate execution report.
