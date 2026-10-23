# Task Execution Report: Next Scalable PSM Storage Milestone

## Task Statement

Continue the active Program Semantic Model implementation in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` after the indexed snapshot quota checkpoint. Identify the next highest-priority incomplete P10 storage/scalability requirement from the plan, prioritizing bounded peak RAM for large semantic snapshots through spillable or columnar encoding/reload where the plan permits. Implement a concrete milestone with focused tests, required OTel spans/logs, accurate module/service documentation, and measured or defensible memory/disk cost analysis against the repository baseline of approximately 200,000 functions, 10 million instructions, and 500,000 references. Run the narrowest relevant validation plus the full Class Recovery service suite at the checkpoint boundary, commit the verified work, and continue the larger goal. Do not include runtime integration unless the plan requires it for this storage milestone.

## Execution Timeline

- 2026-10-23 03:00:33 UTC - Started after committing indexed quota ledger checkpoint `27e5a216`.
- 2026-10-23 03:03 UTC - Reviewed P10 sections 14.2-14.5 and the current snapshot codec; confirmed encode retained every top-level JSON table DOM beside the model and final 256 MiB output string, while decode retained a full DOM.
- 2026-10-23 03:06-03:10 UTC - Implemented a streaming JSON object writer and converted all top-level semantic table arrays to immediate row emission. Added bounded table/row/largest-table telemetry and codec assertions.
- 2026-10-23 03:10-03:14 UTC - Reconfigured and rebuilt the focused Class Recovery target, including its dependent C++ module test harness. Focused codec and Mermaid tests passed.
- 2026-10-23 03:14 UTC - First full Class Recovery run found one timeout in the existing cross-process quota test; 194 tests passed and the worker-only child test was skipped. The failing concurrency test then passed alone in 0.66 seconds.
- 2026-10-23 03:15-03:17 UTC - Repeated the full Class Recovery suite once to establish the timeout was not reproducible; all 195 active tests passed, the worker-only test remained intentionally skipped, and Mermaid validation passed.

## Implementation Details

- Updated [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) so `encode_model_value` emits header properties, then serializes each top-level table row into the existing bounded output stream. A row's temporary JSON value is discarded at the end of the loop iteration; no complete top-level fact-array DOM is retained. The encoded schema remains JSON v45 and decoding of v2-v45 snapshots is unchanged.
- The writer records aggregate streamed table count, streamed row count, and largest serialized top-level table payload in the codec span and a bounded DEBUG lifecycle log. These are counts/sizes only; no function IDs, row contents, or dynamic table names become attributes.
- Extended [class_recovery_snapshot_codec_tests.cppm](../services/class-recovery/tests/class_recovery_snapshot_codec_tests.cppm) to assert the streamed counters on a 640-operation fixture while retaining repeated-byte equality, normal decode, cancellation, and callback-failure checks.
- Updated [source README](../services/class-recovery/src/README.md), [service README](../services/class-recovery/README.md), and the P10 continuation in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- Scale/resource assessment: at the stated 200,000-function / 10-million-instruction / 500,000-reference baseline, top-level arrays no longer create one additional JSON object per retained fact in the encoder. Peak additional encoder state is now the current row (including any nested vectors copied into that row), small model header/data-manifest staging, and the bounded final output string (still at most 256 MiB). Disk use and stored JSON bytes are unchanged. RSS was not measured, so no numeric RAM reduction is claimed. The immutable model itself remains resident; a very large single nested row, data-manifest arrays, and the full decode DOM remain unbounded by this change. Binary/columnar persistence, spillable fact tables, and end-to-end scale certification are still open.

## Problems and Resolutions

- The first complete test run failed `ClassRecoverySnapshotStore.ConcurrentProcessesRespectAggregateQuota`: the first worker process did not exit within the test's 10-second wait. This is outside the changed codec path. The exact test passed when rerun alone (0.663 seconds), and a repeated complete suite passed, so no store/test code was changed. Record the first failure as a non-reproduced timing flake rather than hiding it.
- The writer deliberately keeps the JSON schema to avoid combining memory reduction with a storage-format migration. That preserves existing schema readers, but means this milestone does not remove decode DOM amplification or the existing per-snapshot byte cap.

## Validation

- `git diff --check` - passed; Git printed only its normal LF-to-CRLF working-copy notices.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotCodec.*` - passed, 2/2 CTest entries. The filtered C++ test entry completed in 0.59 seconds and Mermaid validation in 44.44 seconds; command wall time was about 3m14s because it reconfigured CMake and rebuilt the affected module dependency graph.
- First `.\build.bat class_recovery --test` - C++ test entry failed after 86.12 seconds: 194 passed, 1 worker-only case skipped, and `ConcurrentProcessesRespectAggregateQuota` timed out; Mermaid validation still passed in 32.09 seconds. CTest total was 118.27 seconds.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoverySnapshotStore.ConcurrentProcessesRespectAggregateQuota --gtest_color=no` - passed, 1/1 in 0.663 seconds (0.955-second command wall time).
- Repeated `.\build.bat class_recovery --test` - passed, 2/2 CTest entries. The C++ executable ran 196 cases across 41 suites: 195 passed and `ClassRecoverySnapshotStore.ProcessQuotaWorker` was skipped because it is activated only by its parent process test. C++ test duration was 25.726 seconds; Mermaid validation took 50.55 seconds; CTest total was 77.75 seconds.
- The filtered codec test exercises round-trip parsing of the newly emitted JSON and deterministic equality across two encodes. Full Class Recovery tests cover the existing schema migration and store integration paths.
- No formatter or static analyzer was run; neither was requested. No whole-repository build was run because this change is isolated to Class Recovery and its focused CTest target.

## Performance and Process Reflection

- Wall-clock time was 16m56s from the task report's UTC start timestamp through final validation (03:00:33-03:17:29 UTC).
- Estimated effort: about 4 minutes plan/code investigation, 6 minutes source/test edits and review, 6m16s waiting for the focused first rebuild/test, and about 3m17s for the two full suite attempts plus focused flaky-test reproduction. Remaining time covered documentation, report updates, and diff inspection. These are estimates reconstructed from command intervals and the visible timeline.
- Validation counts: one filtered focused build/test (passed); one first full suite (failed one unrelated timing-sensitive test); one focused reproduction of that test (passed); one full suite repeat (passed). The full suite was repeated only because the first result was inconsistent with the change scope and immediate targeted reproduction.
- The first focused wrapper spent about 3m14s in CMake reconfiguration and compilation because the codec module dependency invalidated much of the large test module graph. Subsequent builds were incremental. The first full test run was materially slower (86.12-second C++ portion) than the repeat (25.726 seconds); exact attribution for this variance is not available, so it is reported rather than explained speculatively.
- No parallel agents/worktrees or merge conflicts were involved. There was no dependency installation beyond an already-populated vcpkg tree and no disk-format migration. A future similar step would be faster with a smaller codec-only C++ test executable instead of recompiling the aggregate module test harness.

## Final Outcome

- Completed the encoder peak-memory reduction, telemetry, test coverage, documentation, and Class Recovery validation. No source or runtime interfaces changed; existing JSON snapshot payloads remain readable.
- Committed as the next checkpoint after validation; the overall Program Semantic Model goal remains active.
- Remaining P10 work includes a columnar/binary snapshot representation, streaming or bounded decode, nested-row/data-manifest bounds, spillable build/query fact tables, portable cross-process store locking, and representative end-to-end memory measurements at the 200,000-function scale. Runtime integration remains intentionally outside this storage milestone.
