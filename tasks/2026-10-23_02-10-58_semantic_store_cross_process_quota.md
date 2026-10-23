# Task Execution Report: Cross-Process Semantic Snapshot Quotas

## Task Statement

Continue the Program Semantic Model implementation defined in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. The immediate milestone is to make `FileSemanticSnapshotStore` enforce one aggregate storage-byte quota across concurrent service instances in separate processes, rather than only serializing writers within one process. Preserve content-addressed snapshot identity, atomic publication, and existing behavior for publish, reload, erase, and limits. Add focused tests that exercise independent store instances and deterministic process-level contention. Instrument lock wait and acquisition outcomes with bounded OpenTelemetry attributes and structured diagnostics, update module and design documentation, run focused validation, commit this checkpoint, and continue the larger PSM objective. The cross-process lock must not add per-function working memory; document the existing artifact-directory scan's O(retained-artifact-count) quota-check cost and leave indexed accounting as explicit follow-up. Do not claim completion of the overall PSM goal while other design items remain open.

## Execution Timeline

- 2026-10-23 02:10:58 UTC - Started this milestone after committing cancellation-aware snapshot codec work.
- 2026-10-23 02:11 UTC - Confirmed the file store used only a process-local mutex, so concurrent processes could both measure the same remaining quota before either published. Reviewed existing atomic rename, cancellation callbacks, and report-backed store tests.
- 2026-10-23 02:15 UTC (approximate) - Added a Windows kernel-managed byte-range lock covering the complete repository operation and a separate-process regression that pauses one writer after lock acquisition.
- 2026-10-23 02:18 UTC (approximate) - The first compile attempt showed this MSVC standard library does not provide `std::scope_exit`; replaced it with a documented test-only cleanup guard. The next run exposed that the cancellation callback was invoked before the process lock, so the deterministic race correctly failed. Moved that checkpoint after native lock acquisition.
- 2026-10-23 02:24 UTC (approximate) - Changed load operations to shared locks and publish/erase to exclusive locks, exposed wait/mode telemetry, and added assertions for the new span attributes.
- 2026-10-23 02:29 UTC - The focused snapshot-store suite and the full Class Recovery suite passed; Mermaid validation parsed all 4,835 diagrams across 674 reports.

## Implementation Details

- Added a private RAII `CrossProcessRepositoryLock` to [semantic_snapshot_store.cppm](../services/class-recovery/src/semantic_snapshot_store.cppm). On Windows it uses a one-byte `LockFileEx` range on a persistent zero-byte lock file, which the OS releases when a process exits. Publish and erase acquire exclusive access; loads acquire shared access. Wait polling is spaced at 5 ms, supports the existing cancellation probe during contention, and fails after 30 seconds instead of waiting forever.
- Lock acquisition now wraps quota measurement, staging, and the atomic directory rename, eliminating the cross-process time-of-check/time-of-use quota race. Loads hold a shared process and OS lock until the payload has been read and verified, so erase cannot remove the generation mid-read. Erase keeps its exclusive lock until removal completes.
- Lifecycle spans expose lock wait milliseconds, attempt count, acquisition status, and shared/exclusive mode. Errors are sanitized; no repository paths or artifact contents are placed in telemetry.
- Added a deterministic parent/child-process scenario in [class_recovery_snapshot_store_tests.cppm](../services/class-recovery/tests/class_recovery_snapshot_store_tests.cppm). The first child pauses after acquiring its lock; the second child confirms lock contention, then exactly one 64 KiB payload fits the shared 64 KiB quota. The parent verifies one committed generation and that the other writer observes `resource_unavailable`.
- Updated the [service README](../services/class-recovery/README.md), [implementation README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), snapshot-store contract comments, and [design plan progress](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- Resource impact is constant per repository: one empty lock file and one open native handle while an operation is active; there is no per-function cache or added retained working set. The existing exact quota measurement still scans repository entries on each new publication, so its cost scales with retained artifact count, not function count. A persistent indexed quota ledger remains separate open work.

## Problems and Resolutions

- Initial test compilation failed because the current MSVC STL does not define `std::scope_exit`. The test suite now uses a documented `ScopedWorkerCleanup` guard that reliably releases child-process gates and handles even when a GoogleTest assertion returns early.
- The first process contention run failed and observed the second child publish while the first was paused. The cause was the existing post-process-mutex cancellation callback running before acquisition of the new OS lock. Moving that callback after `LockFileEx` made the test demonstrate the intended critical section; the targeted process test then passed.
- Public contract changes caused a broad C++ module dependency rebuild. This was done once for the changed contract; later focused runs were incremental.
- The first pre-fix full Class Recovery run and the first post-fix snapshot-store run both reported the expected test failure described above. No remaining failures were observed after correcting lock order.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotStore.*` - first attempt failed to compile the test cleanup guard; completed after about 68 seconds including build-wrapper setup and dependency work.
- Repeated the same focused command after replacing `std::scope_exit`; the class-recovery CTest executable then failed `ConcurrentProcessesRespectAggregateQuota` because the interprocess lock was acquired after the test callback. CTest reported the test failure after a roughly 215-second rebuild; the Mermaid validator still passed in 76.17 seconds.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotStore.ConcurrentProcessesRespectAggregateQuota:ClassRecoverySnapshotStore.ProcessQuotaWorker` - passed the deterministic child-process contention case; CTest passed 2/2 entries, Mermaid validation took 35.75 seconds, and total test time was 36.54 seconds.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotStore.*` - final focused store suite passed 2/2 CTest entries; the class-recovery executable took 0.76 seconds and Mermaid validation 17.00 seconds (17.79 seconds total). The store suite ran 10 cases: the parent process scenario passed and the child-only worker was skipped in ordinary discovery because it is explicitly launched by that parent.
- `.\build.bat class_recovery --test` - final full suite passed 2/2 CTest entries. GoogleTest ran 191 tests from 41 suites: 190 passed and the filtered child-only worker was skipped in this ordinary run; the parent integration had already launched and passed that worker in its separate process. Class Recovery took 17.60 seconds, Mermaid validation took 18.75 seconds, and total test time was 36.39 seconds. The validator parsed 4,835 diagrams across 674 Markdown reports.
- `git diff --check` - passed with no whitespace errors. Git emitted only the repository's configured LF-to-CRLF normalization notices.
- No format or clang-tidy command was run; neither was requested.

## Performance and Process Reflection

- Total elapsed wall time from 02:10:58 UTC to final verification at 02:29 UTC was approximately 18 minutes. Approximate active investigation was 3 minutes, implementation and tests/docs editing 6 minutes, and builds/tests 7 minutes 35 seconds; the remaining time covered diff inspection, progress updates, and command startup. Editing/investigation splits are estimates from the tool timeline; individual command durations above are measured from runner output or repeated handle timing.
- Build/test command count: seven class-recovery wrapper invocations for this milestone (two failed before the fixes, one targeted process check passed, two focused store checks passed, and two full-suite checks passed). The first contract/module rebuild and the failing process test were the expensive commands; the final focused and full runs were incremental and each completed in under 40 seconds.
- The first failing process test was useful feedback, not wasted rerun: it proved the lock had been placed after a callback-controlled gap. The only tooling incompatibility was missing `std::scope_exit`; no package installation or target-graph change was needed.
- No parallel-agent or worktree conflicts occurred. Host load was stable during the final focused and full validations. The Mermaid validator took 17–19 seconds in the final runs, compared with 76 seconds during the earlier failed run under transient load.
- The new lock imposes one open/lock/unlock/close sequence per operation and serializes writers for a repository; shared file locks allow independent processes to read concurrently. The 30-second bound prevents indefinite waits but can reject a peer if a large publish on slow storage lasts beyond that time. The current quota scan remains O(retained repository entries); at the planning baseline of 200,000 functions it does not grow with the number of functions inside one snapshot, but it will grow with the number of retained snapshot generations and needs a future indexed ledger if repositories retain many generations.

## Final Outcome

- Completed cross-process repository locking for publish/load/erase, safe timeout/cancellation behavior while waiting, shared reader/exclusive writer semantics, bounded lock telemetry, and a deterministic two-process quota regression. Changes were committed as a dedicated checkpoint after validation.
- Focused snapshot-store validation and the full Class Recovery test suite pass; all report Mermaid diagrams validate.
- The file-store quota still performs an O(retained-artifact-count) enumeration for new generations, and locking currently uses Windows `LockFileEx`. Persistent indexed accounting and a portable non-Windows lock backend remain open. JSON snapshot scalability, spillable tables, eviction/provenance reload gates, and the remaining PSM design work also remain open; the overall PSM goal is active.
