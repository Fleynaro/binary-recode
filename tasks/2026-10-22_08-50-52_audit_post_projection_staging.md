# Task Execution Report: Audit Post-Projection Staging Residency

## Task Statement

Continue the Class Recovery PSM memory-residency cleanup from clean checkpoint `eb118d55`. Audit temporary indexes and
staging buffers whose final consumers occur after interprocedural field projection. Identify a concrete safe release
boundary, preserve all durable model and query behavior, add bounded lifecycle telemetry and regression coverage, keep
service and test documentation synchronized, run focused and complete Class Recovery validation, commit a checkpoint,
and continue to the next safe residency candidate.

## Execution Timeline

- 2026-10-22 08:50:52 UTC - Started from clean checkpoint `eb118d55` after reclaiming call-component membership and sizes after field projection.
- 2026-10-22 08:51 UTC - Audited the post-projection lifetime of `FunctionWork`. After graph-body release, the service reads only the per-function unique-space alpha maps during guard normalization; the full per-function work records otherwise remain allocated until normalization completes.
- 2026-10-22 08:52 UTC - Selected move-only compaction into an index-preserving per-function alpha-slot directory, followed by release of that directory after the last guard rewrite. This preserves the existing positional validity check and avoids duplicating nested slot buffers.
- 2026-10-22 08:55 UTC - Implemented the two-stage compaction/release lifecycle, added lifecycle telemetry and residency regression assertions, and updated the service/source/test documentation.
- 2026-10-22 08:58 UTC - Focused Class Recovery build and CTest mode passed after recompiling the dependent C++ module test units.
- 2026-10-22 08:59 UTC - Direct one-case GoogleTest run and the complete Class Recovery build/test mode passed. Final whitespace/diff checks passed; ready to commit the checkpoint.

## Implementation Details

After graph-backed passes, `FunctionWork` was still allocated through guard normalization, although the only remaining consumer was each row's sorted `unique_storage_slots`. The builder now moves those nested vectors into a compact per-function directory that preserves and checks the frozen function index, releases the larger `FunctionWork` allocation before guard normalization, and releases the directory plus nested buffers after the last guard rewrite. New spans/logs report moved rows, index parity, retained/reclaimed capacity estimates, and zero remainders. No semantic model rows depend on these private maps.

## Problems and Resolutions

Two implementation patch attempts were rejected before applying changes: one stale context hunk and one mistyped target path. Both returned immediately, changed no files, and were corrected after rereading the source. CMake's normal reconfigure/vcpkg status output was verbose but successful. `rg` returned exit code 1 when checking for removed lifecycle names because there were no remaining matches; this was the expected search result. `git diff --check` passed both before and after validation; Git emitted only its configured LF-to-CRLF working-copy advisory.

## Validation

Validation commands and outcomes:

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` - run once; exited 0 in 193.9 seconds. Ninja reconfigured and rebuilt the affected C++ module dependency graph. CTest passed the filtered test executable and Mermaid validation (21.45 seconds total test time).
- `build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` - run once; exactly one GoogleTest case passed in 7 ms (command elapsed under one second).
- `.\build.bat class_recovery --test` - run once; exited 0 in 36.7 seconds without rebuilding. Both registered checks passed: the full Class Recovery test executable (13.58 seconds) and Mermaid validation (21.26 seconds), 100% pass.
- `git diff --check` - run twice; passed both times.
- `rg -n "release_consumed_function_work|function_work_release|checked_sorted_work_position" services/class-recovery` - returned no matches, confirming lifecycle docs/tests no longer refer to the removed staging boundary.

No tests failed. No full-project build or unrelated tests were run because this change is confined to Class Recovery build staging and its residency regression test.

## Performance and Process Reflection

Total wall-clock duration through validation was about 8 minutes 34 seconds (08:50:52–08:59:26 UTC). Investigation and editing took approximately 4 minutes 42 seconds; validation command execution took approximately 3 minutes 51 seconds, including the 193.9-second C++ module rebuild and the 36.7-second full Class Recovery run. The direct focused test took less than one second. The broad focused rebuild was required because the service module is imported by the complete test-unit graph; the full rerun was incremental and quick. Two patch-context/path retries cost under one second combined. There were no test retries, worktree conflicts, or duplicated changes. Avoiding dependency-triggered test-unit rebuilds would require a narrower target architecture, not a different test invocation. No formatter or static-analysis tool was run, as repository instructions prohibit them unless requested.

## Final Outcome

The builder now reclaims the large `FunctionWork` row allocation before guard normalization while preserving exactly the same unique-space alpha slots and positional validity check. Those nested buffers are released immediately after their last guard consumer. Lifecycle telemetry and the residency test verify both transitions, and service/test documentation describes the new order. Focused and full Class Recovery validation passed. The checkpoint commit will include the execution report; the next safe memory-residency candidate will be audited afterward.
