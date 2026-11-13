# Task Execution Report: Release Field Projection Worklist Staging

## Task Statement

Continue the PSM memory-residency optimization from commit `b82ae923`, which releases affine receiver-address staging after interprocedural field projection. Audit the field-projection worklist and its deduplication set for their final consumers. If neither is used after the worklist is drained, release their temporary storage without changing projected fields, work-budget behavior, or ordering. Add lifecycle telemetry and a regression that checks real queued work, zero remainder, and preserved semantic output. Update service/test documentation and the PSM progress ledger. Run focused and full Class Recovery verification, record failed commands and timings, commit the checkpoint, then continue with another safe optimization.

## Execution Timeline

- 2026-10-22 07:24:30 UTC - Started at clean commit `b82ae923`; searched references to the two candidate containers.
- 2026-10-22 07:25-07:27 UTC - Confirmed the only reads are inside the bounded projection loop. Added a release span/log, queue/set and budget attributes, regression assertions, and documentation.
- 2026-10-22 07:27-07:29 UTC - Focused Class Recovery VERIFY rebuilt affected C++ modules and passed the affine projection test plus Mermaid validation.
- 2026-10-22 07:29-07:30 UTC - Full Class Recovery VERIFY passed; checked the final diff and prepared the checkpoint commit.

## Implementation Details

- In [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), release `projection_worklist` and `scheduled_projection_work` immediately after the bounded interprocedural field-projection loop. Their only operational readers are the work loop and its scheduler; no later stage uses the queue or deduplication set.
- The lifecycle span/log report queued item count, scheduled-key count, their parity, whether the work budget was exhausted, scoped vector-capacity/set-key payload, the last consumer, and zero residual entries. The estimate excludes ordered-tree node and allocator overhead.
- Extended [class_recovery_regular_type_graph_tests.cppm](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm) to use a real affine receiver projection. It verifies nonempty equal queue/set counts, a non-exhausted budget, zero remaining entries, and matching span/log metrics. Earlier in the same case, the projected field coordinates are checked in the model and after snapshot round-trip.
- Updated the [service README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), and [PSM design/progress ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- One initial patch used the wrong `optional<Span>` reset spelling as context (`->reset()` instead of `.reset()`); the patch did not apply and changed no files. After checking the exact boundary, the release block was inserted successfully.
- The loop can exit with queued rows when the configured work budget is exhausted. The map and vector are still safe to release because the existing partial frontier is recorded in-loop and no later code resumes that queue; telemetry now preserves the exhaustion status so a truncated run is distinguishable from a fully processed run.

## Validation

- `rg -n "projection_worklist|scheduled_projection_work" services/class-recovery/src/class_recovery_service.cppm` - confirmed reads are confined to the scheduling and work loop; later matches are release accounting.
- `git diff --check` - passed.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.ProjectsFieldThroughAffineCallReceiverWithIndexProvenance` - passed after one invocation. It rebuilt 54 C++ build actions due to CMake regeneration; wrapper wall time was about 142 seconds. CTest passed `class_recovery_tests` and `class_recovery_mermaid_validation`: 2/2, 21.36 seconds total.
- `.\build.bat class_recovery --test` - passed with no rebuild. Full Class Recovery VERIFY passed both CTest entries, 2/2, 34.45 seconds total.

## Performance and Process Reflection

- Total wall-clock duration was about 5 minutes 40 seconds, from 07:24:30 to 07:30:10 UTC.
- Investigation took about 1 minute; implementation and regression edits about 1 minute 30 seconds; build/test waiting about 3 minutes; final diff review/reporting about 10 seconds. These activity subdivisions are estimates from the command timestamps.
- The focused verification ran once and required about 142 seconds because the configured project regenerated and rebuilt dependent C++ modules. Full Class Recovery VERIFY ran once and took 34.45 seconds. No validation was skipped and there were no compiler or test failures.
- The only retry was the no-op patch-context correction described above. No worktree conflicts, agent coordination, or duplicated work occurred. For a similar C++ module change, checking the exact existing lifetime boundary before composing a patch would avoid this small retry; the focused-then-full test sequence was appropriate for a staging-lifetime change.

## Final Outcome

The queue and deduplication set are reclaimed after their final consumer without changing the affine field projection or snapshot. Budget truncation remains represented by the existing partial frontier and a new lifecycle attribute. Focused and full Class Recovery verification pass. The checkpoint is ready to commit, after which the next safe staging lifetime can be audited.
