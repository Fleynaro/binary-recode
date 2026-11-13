# P10 Snapshot Disk-Failure Rollback

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. For this increment, add deterministic storage-failure coverage proving that a failed attempt to publish a new semantic-model generation leaves the previously published generation intact and recoverable. Cover failure before and after staging begins where supported, verify cleanup, quota rollback, retry, and telemetry, and run focused Class Recovery validation. Keep the overall PSM objective active until all plan gates pass.

## Execution Timeline

- 2026-10-26 01:22:36 UTC - Created this report before implementation and began auditing existing snapshot-store failure and recovery coverage.
- Around 01:23 UTC - Confirmed existing tests covered quota rejection, producer failure, cancellation, and crash-journal recovery, but did not inject filesystem I/O failures into publication.
- Around 01:24 UTC - Added a default-disabled ENOSPC fault seam and a three-boundary rollback regression. The first focused test build passed before the seam was hidden from production builds.
- Around 01:26-01:29 UTC - Restricted the seam to test-enabled builds. Its first filtered run exposed that zero-initializing the enum selected the first failure point; added an explicit `none` value and reran the focused filter successfully.
- Around 01:33-01:35 UTC - Built the production configuration with `BUILD_TESTING=0`, verified that the test-only seam was omitted, updated documentation and the plan log, and completed a final whitespace check.

## Implementation Details

- Added nested `FileSemanticSnapshotStore::TestFaultPoint` values for staging-directory creation, streamed scratch promotion, and final generation publication. The enum, overload, state, and injected branches compile only when `BUILD_TESTING` is enabled; the ordinary production constructor and filesystem path are unchanged.
- Injected `std::errc::no_space_on_device` at the selected storage boundary so the existing production error, cleanup, reservation rollback, and telemetry branches execute.
- Added `ClassRecoverySnapshotStore.DiskIoFailuresRollbackStagingAndPreservePriorGeneration`. For each injected point it verifies the previous generation still reloads, the failed locator is unavailable, reserved quota is refunded, temporary/staging artifacts are removed, the span records the expected error stage, and a subsequent retry publishes and reloads the exact bytes.
- Updated [the service module README](../services/class-recovery/src/README.md), [the test README](../services/class-recovery/tests/README.md), and the P10 progress log in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- Existing disk-budget and cancellation cases did not exercise filesystem-operation error branches. Added deterministic ENOSPC injection at the storage boundary rather than relying on platform-specific permissions or filling a real device.
- Hiding the seam behind the CMake test definition initially left the first enumerator as the default. The ordinary test store then injected an unintended staging failure. Added an explicit `none` enumerator and member initializer; the final focused test passed.
- The injection validates the same rollback branches as native ENOSPC, but it does not reproduce an actual full filesystem. Flush/close errors and a SQLite commit failure after atomic rename remain separate failure stages for future coverage.

## Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotStore.DiskIoFailuresRollbackStagingAndPreservePriorGeneration` - run three times. The first passed in about 17.1 seconds; the second failed after about 201 seconds due to the test-seam default bug; the corrected run passed in about 38.6 seconds. The final CTest result was 2/2 registered entries, 0.42 seconds total. The `class_recovery_tests` executable used the requested GoogleTest filter.
- `build.bat class_recovery` - passed for the production configuration in about 112 seconds. `build/CMakeCache.txt` reports `BUILD_TESTING:BOOL=0`, confirming that test-only fault injection is absent from the production module.
- `git diff --check` - run repeatedly after source and documentation edits, including after the final report update; passed with no whitespace errors. Earlier invocations printed only Git LF/CRLF normalization notices.
- The complete Class Recovery suite and full project suite were not run for this focused failure-path increment.

## Performance and Process Reflection

- Total wall-clock duration: approximately 14 minutes, from report creation at 01:22:36 UTC to final review around 01:36 UTC.
- The three focused test-enabled build invocations consumed approximately 257 seconds total (about 17.1, 201.3, and 38.6 seconds); one failed because of a test-seam initialization error and two passed. The production build took approximately 112 seconds. The test-enabled CMake definition change caused a broad dependent-module rebuild; the follow-up enum fix rebuilt only eleven targets.
- Investigation, editing, documentation, and review consumed approximately 7 minutes 50 seconds beyond measured build/test waits, estimated from the total wall time. Git reported CRLF normalization notices on the broad diff check.
- No environment setup, agent work, worktree conflicts, rebases, or blocked files occurred. One correction/rebuild was required after the test exposed the enum default error.
- Similar iterations are faster when the test-only compile definition and explicit neutral fault state are designed together before the first filtered run; once the module interface was stable, subsequent feedback became fast.

## Final Outcome

The three tested pre-commit ENOSPC paths now have deterministic regression coverage for rollback, prior-generation preservation, quota refund, cleanup, telemetry, and retry. The test seam exists only in test-enabled builds; the production configuration compiled successfully without it. This does not certify every possible disk failure or actual device exhaustion. The broader P10 gates remain open, including bounded whole-build residency, source-body eviction equivalence, the complete snapshot matrix, flush/close and post-rename transaction-failure evidence, and measured 200,000-function resource/throughput validation. The full PSM goal remains active.