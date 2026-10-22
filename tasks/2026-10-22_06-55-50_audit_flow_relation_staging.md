# Class Recovery Flow-Relation Staging Audit

## Task Statement

Continue the Class Recovery Program Semantic Model memory-residency work in the current isolated worktree. The user asked to commit a completed checkpoint and proceed to the next item. Identify the next safe staging-memory reduction, trace all producers and consumers before changing lifetimes, preserve semantic outputs and bounded-analysis behavior, add focused tests and telemetry, update the service documentation and PSM ledger, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and continue the broader PSM work.

## Execution Timeline

- 2026-10-22 06:55:50 UTC - Began after verifying checkpoint `efce6a65` and a clean worktree.
- 2026-10-22 06:56 UTC - Confirmed by complete symbol search that `flow_relation_keys` has exactly two insertion sites: packed value-flow projection and cross-function absolute-memory transfer indexing.
- 2026-10-22 06:57 UTC - Released the deduplication set after the second pass and added span/log lifecycle metrics plus coverage in the two-writer/one-reader global-slot regression.
- 2026-10-22 06:58–07:00 UTC - The focused wrapper rebuilt the affected Class Recovery service and test executable; the selected global-slot case and Mermaid validation passed.
- 2026-10-22 07:00 UTC - Updated service documentation, test inventory, and PSM ledger; full Class Recovery VERIFY and final review remain.
- 2026-10-22 07:00–07:01 UTC - Full Class Recovery VERIFY passed both registered checks on the final code; final diff review found only the intended service, test, documentation, ledger, and task-report changes.

## Implementation Details

`flow_relation_keys` now releases after cross-function absolute-memory transfer indexing. Full symbol search confirmed that packed projection and the global-memory pass are its only consumers; local operation relations append independently and do not consult the set. The release span and structured log expose populated keys, key plus guard-string payload estimate, last consumer, and a zero remainder, explicitly excluding tree-node and allocator overhead. The corresponding durable semantic relations remain in `model->relations`.

The stress regression `ClassRecoveryStress.GlobalSlotWriterAlternativesRemainMayAndSeparate` verifies the release boundary and keeps both distinct writer-to-reader `memory_load` routes at MAY certainty. See [service implementation](../services/class-recovery/src/class_recovery_service.cppm), [stress test](../services/class-recovery/tests/class_recovery_stress_tests.cppm), [service README](../services/class-recovery/README.md), [test inventory](../services/class-recovery/tests/README.md), and [PSM ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

No issue has been encountered yet.

## Validation

- Focused: `./build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.GlobalSlotWriterAlternativesRemainMayAndSeparate` — passed; CTest reported `class_recovery_tests` and `class_recovery_mermaid_validation` 2/2. Wall command time was about 2 minutes 21 seconds, dominated by dependent module/test compilation; the filtered test took 0.08 seconds and Mermaid validation 20.79 seconds.
- Full: `./build.bat class_recovery --test` — passed; `class_recovery_tests` and `class_recovery_mermaid_validation` 2/2, total CTest time 34.28 seconds (the focused build had already compiled current source/test units, so this run had no compile work).
- `git diff --check` passed. The report itself will be included in the staged-diff whitespace check before the checkpoint commit.

## Performance and Process Reflection

Task start time is 2026-10-22 06:55:50 UTC. At 07:01 UTC elapsed wall time is about 5 minutes 40 seconds. Investigation and code/document edits took about 2 minutes; the focused build/test took about 2 minutes 21 seconds, mostly waiting for dependent C++ module compilation; full VERIFY took about 34 seconds. There were no build/test failures, worktree conflicts, agents, or duplicate edits. The early focused build surfaced the substantial module rebuild; the final full test reused that build and completed quickly.

## Final Outcome

The flow-relation dedup key release and focused regression are implemented. Focused and full Class Recovery VERIFY passed, the final diff contains only intended files, and the completed checkpoint is ready to commit.
