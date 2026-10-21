# Extend Resumable Semantic Dependencies

## Task Statement

Continue the Program Semantic Model implementation described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, after checkpoint `7245fac0`. Investigate the remaining P3 requirement to resume safe dependency families beyond pointer inclusion. Identify work that can be deterministically reconstructed from value-owned snapshot facts without graph-body leases, preserve bounded processing and model-generation/epoch validation, and implement the highest-value safe extension with focused tests, telemetry, and synchronized documentation. Do not claim resumability for work whose source facts or query context are not durably available. After successful validation, create a checkpoint commit and continue the broader Program Semantic Model objective.

## Execution Timeline

- 2026-10-21 03:13:30 UTC - Started after commit `7245fac0` and created this execution report first.
- 2026-10-21 03:17 UTC - Confirmed the remaining P3 checklist item and traced candidate queues. Interprocedural field projection relies on transient affine-receiver staging, so it is not safe to resume from the current snapshot without first making those proofs durable. Relation-derived use roles are reconstructible from immutable relation, occurrence, context, and function-profile facts; this is the selected bounded extension.
- 2026-10-21 03:18 UTC - Confirmed the current snapshot is schema v43, and the resume API currently returns early when the pointer queue is empty. The implementation will add one relation-table cursor, bind it to the existing model identity and memory epoch, and extend the same resume API without retaining graph leases.
- 2026-10-21 03:19 UTC - Added the schema-v44 relation cursor contract/codec, bounded relation-use resumption, telemetry, and a direct caller/callee regression fixture. The first focused build reached the service compile and exposed a stale fixed-size telemetry array count after adding one build-log field; updated the count from 62 to 63.
- 2026-10-21 03:24 UTC - The focused dependency-resume suite passed, including snapshot round-trip, schema-v43 migration, one-row cursor progress, immutable prior generations, complete draining, and span assertions.
- 2026-10-21 03:28 UTC - A full Class Recovery run found 18 failures among 163 tests. The failures clustered around legacy snapshot-migration helpers; the new schema itself decoded normally.
- 2026-10-21 03:34 UTC - Traced malformed snapshots to a test migration helper that erased two lexicographically earlier JSON properties but reused the schema marker's old byte offset. Recomputed the marker after erasure and confirmed the migration, empty-model, lifetime, packed, and resume tests pass.
- 2026-10-21 03:46 UTC - The complete focused Class Recovery build and test command passed: 163 GoogleTests and Mermaid report validation. `git diff --check` also passed.
- 2026-10-21 03:48 UTC - Final migration-fixture review found the old helper scans forward only; reordered removal of the two v44 fields to match serialized key order and added assertions that neither field survives legacy downgrade.
- 2026-10-21 03:50 UTC - The focused migration cases passed after that final helper change, followed by a no-rebuild full Class Recovery run: 163/163 GoogleTests and Mermaid validation passed.

## Implementation Details

- The existing projection worklist cannot be serialized faithfully yet: its route proof uses transient affine receiver summaries and recursive-component state. It remains out of scope for this increment rather than being represented with an unsafe cursor.
- The relation-use family has a stable source table (`relations`) and generation-local occurrence/context references, so it can use an O(1) next-row cursor. Resumed relation observations will retain relation provenance, exact relation bit range, context, and strength; unavailable full storage width or ABI slot refinements remain unknown rather than being guessed.
- The schema will advance to v44. Schema-v2 through v43 decoding remains supported, with old snapshots loading an empty cursor.
- `ProgramSemanticModel` now stores one optional relation-row cursor and a completeness-restoration flag. The cursor contributes to immutable model identity and is checked against both the relation table and its resumable frontier during snapshot validation.
- The existing `resume_pending_dependencies` entry point drains relation-role rows after pointer-inclusion work is absent or has drained. Each relation row consumes one work item, unsupported relation categories are skipped conservatively, and resumed observations are sorted and deduplicated before publishing a new immutable generation.
- Build and resume telemetry report cursor state, processed relation counts, added role observations, and whether resumable relation work remains. Pointer-drain telemetry reports `partial` when a relation cursor is still pending.
- Snapshot schema v44 persists the cursor and restoration flag; legacy schemas v2-v43 default them to empty. Test-only schema downgrade helpers remove v44 fields in serialized key order and recalculate the shifted schema marker before relabeling the JSON document. The empty-program migration test asserts neither field survives in legacy schemas.
- Updated service/test navigation docs and the semantic-model implementation plan. See [`class_recovery.cppm`](../core/contracts/class_recovery.cppm), [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm), [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm), and [`class_recovery_dependency_resume_tests.cppm`](../services/class-recovery/tests/class_recovery_dependency_resume_tests.cppm).

## Problems and Resolutions

- The first focused build failed after about 54 seconds because the build telemetry initializer grew to 63 fields while its declared `std::array` size remained 62. Corrected the declaration; the rerun passed.
- The first full suite run passed 145/163 tests. The 18 failures were caused by a test-only legacy snapshot downgrade helper: removing new v44 fields shifted the schema key in lexicographically ordered JSON, but the helper then rewrote the schema using its old byte offset and corrupted an array. The helper now searches for the marker again after deletion; all affected migration tests pass.
- A diagnostic filtered run reproduced the malformed JSON and exposed the exact array corruption. The temporary excerpt instrumentation was removed after fixing the helper. Production decoder errors retain their original sanitized message.
- Final review found the helper's forward-only search left the earlier-sorted boolean field behind when the later relation index was erased first. Reversed the erasure order and added explicit absence assertions; affected legacy migration cases and the full suite passed afterward.

## Validation

- `services\class-recovery\build.bat --test --gtest_filter=ProgramSemanticModelDependencyResume.*` - run 1 failed at compile time after about 54 seconds due to the telemetry array-size mismatch; run 2 passed all 3 filtered tests and Mermaid validation (about 2 minutes total; Mermaid validation took 47.06 seconds).
- `services\class-recovery\build.bat --test` - first full run took about 150 seconds and failed 18/163 GoogleTests; Mermaid validation passed. Failures were migration-fixture JSON corruption, later confirmed by a parse offset and malformed array excerpt.
- `services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryPackedIntegration.ProjectsBigEndianRangesAndKeepsUnknownEndianUnresolved` - diagnostic rerun reproduced the parse failure and printed the malformed JSON excerpt; command failed as expected during diagnosis, while Mermaid validation passed in 24.69 seconds.
- `services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryPackedIntegration.ProjectsBigEndianRangesAndKeepsUnknownEndianUnresolved:ClassRecoveryServiceTest.BuildsAndRoundTripsAnEmptyProgram:ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct:ProgramSemanticModelDependencyResume.*` - after fixing the schema-marker offset, all selected tests passed; Mermaid validation passed in 22.19 seconds. The incremental build took about 2 minutes.
- `services\class-recovery\build.bat --test` - final full run passed all 163 GoogleTests and Mermaid report validation. The build-and-test command took about 198 seconds; CTest reported 36.18 seconds total, including 15.12 seconds for the GoogleTest executable and 21.00 seconds for Mermaid validation.
- `services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryServiceTest.BuildsAndRoundTripsAnEmptyProgram:ClassRecoveryPackedIntegration.ProjectsBigEndianRangesAndKeepsUnknownEndianUnresolved:ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct` - after the final erasure-order change, all selected migration cases and Mermaid validation passed; the incremental compile took about 2 minutes and the CTest phase 20.29 seconds.
- `services\class-recovery\build.bat --test` - final no-rebuild verification passed all 163 GoogleTests and Mermaid report validation. CTest took 34.14 seconds (13.76 seconds for GoogleTests, 20.30 seconds for Mermaid validation).
- `git diff --check` - passed. No formatter, static analyzer, or unrelated project-wide suite was run.

## Performance and Process Reflection

- Total wall-clock duration was approximately 37 minutes 29 seconds (from the report's 03:13:30 UTC start through final validation at 03:50:59 UTC). Estimated time split: about 9 minutes investigating worklist and snapshot contracts, 12 minutes editing service/contracts/tests/docs, and 16 minutes compiling, running tests, and diagnosing the migration-helper failure.
- The dependency-resume filter ran twice (one compile failure, one pass); the full Class Recovery suite ran three times (one 18-test failure, two passes); four filtered migration/resume commands were used (two diagnostic failures before the helper fixes and two passing runs after them). The final full CTest phases took 36.18 and 34.14 seconds. Focused Mermaid validations took 47.06, 24.69, 22.19, and 20.29 seconds in the cited runs.
- Compile-only failures and test failures were code/test-fixture issues, not dependency or infrastructure failures. The full build recompiled many C++ module importers after service/contract interface changes; that was the main wait cost. One targeted diagnostic session finished Mermaid validation after the next command had started, but it only read generated reports and did not mutate source or build outputs.
- No subagents or extra worktrees were used. The implementation stayed within the current task worktree. `git diff --check` was used instead of formatting or static analysis because those tools were not requested.
- A similar change would be faster if schema downgrade fixtures used structured JSON mutations rather than byte-offset edits; this failure directly showed why marker offsets must be recomputed after deleting sorted JSON keys.

## Final Outcome

- This resumability increment is complete and its final focused Class Recovery suite passes (163/163 GoogleTests plus Mermaid report validation). P3 now covers a value-owned relation-use cursor in addition to pointer inclusion; field-projection continuation remains intentionally deferred until its affine/recursive route proof can be serialized safely. The requested checkpoint is being committed, and the broader Program Semantic Model objective remains active.
