# P10 Post-Rename Snapshot Commit Recovery

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. For this increment, validate a quota-ledger commit failure after a snapshot generation has crossed the atomic directory-rename visibility point. The published locator must remain valid, the durable pending journal must let a later operation finish quota accounting exactly once, and the previous generation must remain readable. Use deterministic failure injection at the SQLite commit boundary where possible, verify recovery telemetry and retry behavior, and run focused Class Recovery validation. Keep the overall PSM objective active.

## Execution Timeline

- 2026-10-26 01:45:43 UTC - Created this report before implementation and began inspecting the quota ledger schema, SQLite boundaries, and existing interrupted-publish recovery tests.
- 2026-10-26 01:47 UTC (approx.) - Confirmed `commit_publish` performs the reserved-to-committed SQLite update and journal deletion in one transaction; existing recovery already treats a renamed generation as authoritative when its size and digest match.
- 2026-10-26 01:48 UTC (approx.) - Added a trigger-based SQLite statement-failure test for deferred finalization and idempotent recovery.
- 2026-10-26 01:53 UTC (approx.) - Audited the failure boundary and replaced the statement trigger with a held SQLite read transaction, which makes the final write transaction fail with `SQLITE_BUSY` at `COMMIT` after rename.
- 2026-10-26 01:53:14–01:55:45 UTC (approx.) - Reused the test-enabled configuration, rebuilt the changed test module, reran the filtered CTest invocation and the named GoogleTest directly, and updated the plan/report evidence.
- 2026-10-26 01:56 UTC - Ran final tracked-diff and execution-report whitespace checks.

## Implementation Details

- Added `ScopedSnapshotQuotaReadTransaction` in the test module. It holds a read-only SQLite transaction after reading the quota row, retaining a shared lock while the publisher continues. No production API or SQLite schema changed. See [snapshot store tests](../services/class-recovery/tests/class_recovery_snapshot_store_tests.cppm).
- Added `RecoversAfterQuotaCommitFailureFollowingAtomicRename`. The test creates a previously committed generation, writes a new generation to staging, and starts the reader only after the staged payload exists. The quota reservation succeeds; the subsequent atomic directory rename succeeds; then SQLite's rollback-journal `COMMIT` waits for the exclusive lock and returns `SQLITE_BUSY` under the repository's configured busy timeout.
- The actual filesystem rename then succeeds while `commit_publish` fails inside its SQLite transaction. The test verifies that publication still returns the stable locator, the final payload exists, the generation stays reserved, the publish journal remains, and quota includes the reservation exactly once.
- After releasing the reader, a load recovers the journal, validates and returns the snapshot, commits the existing reservation, clears the journal, and records `complete_published_generation`. The test reloads both the new and prior generations and checks that repeated loads do not change total quota bytes.
- Appended the increment and its exact limitation to the [Program Semantic Model design log](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first trigger-based test failed during the row update, before SQLite executed `COMMIT`; it proved transaction rollback but did not reach the exact failure boundary. Replaced it with an independent held read transaction. In rollback-journal mode the reader retains a shared lock, so the publisher can reserve and stage data but receives `SQLITE_BUSY` when final commit needs an exclusive lock. The test's approximately five-second duration matches the configured busy timeout; after the reader is released, recovery succeeds.
- The preserved build had `BUILD_TESTING=0`. Enabling the focused test suite caused CMake to regenerate and rebuild 69 incremental actions, including dependent C++ modules. This was a configuration rebuild cost, not a code failure.

## Validation

- `Select-String -Path build/CMakeCache.txt -Pattern '^BUILD_TESTING:'` - confirmed the initial preserved configuration was `BUILD_TESTING:BOOL=0`.
- `build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotStore.RecoversAfterQuotaCommitFailureFollowingAtomicRename` - run twice. The first trigger-based version passed 2/2 registered CTest executables in 0.41 seconds after a roughly 190-second `BUILD_TESTING=0` to test-build reconfiguration/rebuild. The final actual-COMMIT version reused that configuration, rebuilt five Ninja actions, and passed 2/2 CTest entries in 5.63 seconds.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoverySnapshotStore.RecoversAfterQuotaCommitFailureFollowingAtomicRename` - run twice. The first trigger-based version passed in 0.116 seconds; the final version passed in 5.228 seconds (6.2 seconds command wall time), showing the expected SQLite busy-timeout wait.
- `git diff --check -- services/class-recovery/tests/class_recovery_snapshot_store_tests.cppm todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md tasks/2026-10-26_01-45-43_p10_post_rename_commit_recovery.md` - passed for tracked edits; Git printed only its expected LF-to-CRLF conversion advisories. The execution report is untracked, so it was also checked separately for trailing whitespace.
- No full Class Recovery suite or full-project build was run; the change is scoped to snapshot-store fault recovery and the focused test is the relevant validation.

## Performance and Process Reflection

- Total elapsed wall-clock time from report creation through final verification: approximately 11 minutes 14 seconds (01:45:43–01:56:57 UTC).
- Estimated phase allocation: approximately 2 minutes investigating transaction/recovery behavior, 2 minutes editing and reviewing the two test versions, 3 minutes 10 seconds rebuilding/waiting for the initial CMake test-mode reconfiguration, 40 seconds for the final incremental build and filtered tests, and about 3 minutes 25 seconds documenting and validating. Phase allocations are estimates; measured command durations are listed above.
- The focused build/test command ran twice: once for the initial statement-trigger test and once for the actual SQLite `COMMIT` busy test. The first configuration transition was the main delay; preserving `BUILD_TESTING=1` reduced the second build to five Ninja actions. The direct GoogleTest also ran twice, with the final 5.228-second test runtime dominated by SQLite's 5-second busy timeout.
- No build or test failures occurred; the initial trigger test passed but was intentionally superseded for weaker boundary fidelity. There were no agent, worktree, rebase, or blocked-file conflicts. A future test could shorten the busy timeout only if the production lock policy becomes configurable without weakening the exact COMMIT contention being tested.

## Final Outcome

- Completed the post-rename quota-finalization recovery test. It proves locator usability, pending-journal durability, old-generation preservation, telemetry, and exact-once quota accounting after deterministic `SQLITE_BUSY` at the final transaction `COMMIT`.
- The final test reaches the actual SQLite `COMMIT` call and forces its deterministic `SQLITE_BUSY` result after rename. It does not emulate a physical-device error such as `SQLITE_IOERR`; no production storage behavior changed.
- The broader PSM design remains active and incomplete; this increment does not claim completion of P10 or the overall goal.
