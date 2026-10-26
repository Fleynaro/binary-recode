# P10 Snapshot Stream Flush and Close Failures

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Extend snapshot durability validation to cover filesystem failures while flushing and closing the streamed scratch snapshot, before reservation or generation publication. Deterministically inject each failure in test-enabled builds, verify that scratch artifacts are removed, the previous generation remains readable, no failed locator is published, telemetry identifies the failure, and a later retry succeeds. Keep the full PSM objective active.

## Execution Timeline

- 2026-10-26 01:37:25 UTC - Created this report before implementation and inspected the existing streamed-output lifecycle and test-only failure seam.
- Around 01:40 UTC - Added test-only ENOSPC points for scratch flush and close, selected a distinct close telemetry stage, and added both to the prior-generation preservation matrix.
- Around 01:44 UTC - The five-scenario focused test passed both registered CTest entries (0.86 seconds total).
- Around 01:45 UTC - The production Class Recovery build passed with `BUILD_TESTING=0`; synchronized READMEs and the P10 design-plan progress log.

## Implementation Details

- Extended `FileSemanticSnapshotOutput::finish()` with deterministic test-only errors after flush and after native close. Native close errors and injected close errors both set the close-stage indicator; `publish_snapshot_stream` now reports `close_stream_scratch` separately from `flush_stream_scratch`.
- The new fault points exist only under `RECODE_CLASS_RECOVERY_TESTING`, which CMake defines on the Class Recovery library only when `BUILD_TESTING` is enabled. Production builds omit the test constructor/state and injection branches.
- Extended `ClassRecoverySnapshotStore.DiskIoFailuresRollbackStagingAndPreservePriorGeneration` to cover five pre-commit fault points. Every scenario checks previous-generation reload, failed-locator absence, unchanged committed quota, scratch/staging cleanup, expected span stage/code, and successful retry.
- Updated [the service module README](../services/class-recovery/src/README.md), [the test README](../services/class-recovery/tests/README.md), and appended the evidence to [the P10 design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- No source or test failures occurred in this increment. Existing error handling already removed scratch output on a `finish()` error; the missing work was deterministic coverage and accurate flush-versus-close telemetry.
- CMake toggling between `BUILD_TESTING=0` and test-enabled mode invalidated many module dependents. Both configurations were built to verify that the fault seam exists in tests and is absent from production.
- The injected errors exercise the same error-return and cleanup paths as ENOSPC, but do not exhaust an actual filesystem. Post-rename SQLite commit failure remains a separate durability case.

## Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotStore.DiskIoFailuresRollbackStagingAndPreservePriorGeneration` - passed once. The changed modules and test executable compiled; CTest passed 2/2 registered entries with 0.86 seconds total test time.
- `build.bat class_recovery` - passed once after reconfiguring with `BUILD_TESTING=0`. `build/CMakeCache.txt` reported `BUILD_TESTING:BOOL=0`, verifying the production configuration.
- `git diff --check` - passed after the final source, plan, README, and task-report updates.
- The full Class Recovery suite and full project suite were not run for this focused durability increment.

## Performance and Process Reflection

- Total wall-clock duration: approximately 8 minutes, from 01:37:25 UTC to final review around 01:45 UTC.
- The filtered test-enabled build took approximately 230 seconds; the production build took approximately 99 seconds. The two CMake configurations caused dependent-module rebuilds; CTest itself took 0.86 seconds.
- Investigation, editing, documentation, and review took approximately 2 minutes 31 seconds beyond the measured build waits. One filtered test command and one production build command were run; neither required retries.
- No environment setup, agent work, worktree conflicts, rebases, or blocked files occurred.
- Similar validation will be faster if test-enabled and production configuration checks are grouped at the end of an implementation batch, avoiding repeated CMake mode switches between small edits.

## Final Outcome

The streamed scratch flush and close failure paths now have regression coverage alongside the three previously tested publication boundaries. The tests verify cleanup, old-generation preservation, quota stability, telemetry, and retry, and a production build confirms the test seam is absent when tests are disabled. This is deterministic fault-path coverage rather than a physical disk-full test. P10 remains open for post-rename transaction failure, the full snapshot matrix, source-body eviction equivalence, whole-build residency, and measured 200,000-function resource/throughput validation. The full PSM objective remains active.