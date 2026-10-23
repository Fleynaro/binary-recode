# Task Execution Report: Snapshot Decode Budget Boundaries

## Task Statement

Continue the Program Semantic Model P10 implementation by adding focused boundary validation for the streaming snapshot decoder's resource limits. Verify that a single schema row larger than the 4 MiB batch target is handled as a one-row batch while remaining below the 64 MiB row estimate limit, and that rows exceeding the limit and documents exceeding the supported JSON nesting depth are rejected with typed diagnostics. Preserve deterministic round trips, schema compatibility, cancellation behavior, and sanitized errors. Update the relevant tests, documentation, and PSM plan, then run the focused Class Recovery tests and the complete Class Recovery suite. Do not claim measured process-RSS guarantees from estimated payload counters; the overall PSM goal remains active.

## Execution Timeline

- 2026-10-23 04:44:54 UTC - Started after committing snapshot streaming as `db163325`; worktree was clean.
- 2026-10-23 04:45-04:49 UTC - Inspected the parser depth/row-budget callbacks and current test fixture. Reused the shallow one-operation Low P-code fixture and injected unknown fields into a recognized function row so payloads exercise the row callback without changing typed semantic content.
- 2026-10-23 04:49-04:54 UTC - Added the medium-row acceptance, over-limit row rejection, and excessive nesting tests. The focused build unexpectedly reran CMake/vcpkg configuration and rebuilt telemetry, Global DFG, Class Recovery, and many test modules serially; vcpkg reported all dependencies already installed.
- 2026-10-23 04:54-04:57 UTC - Focused boundary test and complete Class Recovery suite passed. Updated the service/test documentation and P10 continuation; `git diff --check` passed before the final report update.

## Implementation Details

Added [EnforcesSingleRowAndNestingBudgetsWithoutBreakingRoundTrips](../services/class-recovery/tests/class_recovery_snapshot_codec_tests.cppm), using a one-function Low P-code model. The test inserts an unknown 3 MiB JSON extension into one function row; the conservative estimate exceeds the 4 MiB batch target, yet decoding succeeds as an allowed single-row batch, reports row/batch estimates above the target, and re-encoding drops the nonsemantic extension back to the original canonical bytes. A 33 MiB extension estimates above the 64 MiB row cap and returns `resource_unavailable`. A 600-level nested extension also returns the typed nesting-budget diagnostic before a model is published. Updated the [Class Recovery service README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), and [P10 progress](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first focused build triggered an unexpected CMake/vcpkg reconfigure and a serial rebuild of dependencies and most Class Recovery test modules. No source failure occurred; all packages were already present. The build completed and subsequent runs were incremental.
- The 33 MiB test string is intentionally large enough for the documented 2x conservative payload multiplier to exceed 64 MiB, while keeping the encoded input below the existing 256 MiB snapshot limit. This validates estimated payload policy, not an exact RSS ceiling.
- No implementation failures remain in this tranche. Total-model RSS and scale certification remain unmeasured P10/P12 work.

## Validation

- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotCodec.EnforcesSingleRowAndNestingBudgetsWithoutBreakingRoundTrips`: passed CTest 2/2. Focused GoogleTest took 0.40 seconds; Mermaid validation took 48.96 seconds; total CTest time was 49.87 seconds. Initial serial configure/build also completed successfully after rebuilding 57 selected dependency/target steps.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\build.bat class_recovery --test`: passed CTest 2/2. The executable ran 198 tests across 41 suites: 197 passed and `ClassRecoverySnapshotStore.ProcessQuotaWorker` was intentionally skipped. GoogleTest took 40.63 seconds; Mermaid validation parsed 4,835 diagrams across 674 reports in 20.54 seconds; total CTest time was 61.26 seconds.
- `git diff --check`: passed after code and documentation updates; rerun after this execution report is finalized.
- Full repository CTest, Unix-native locking, and a measured RSS/throughput benchmark were not run. This tranche is limited to decoder resource-boundary behavior; those broader platform and scale gates remain open.

## Performance and Process Reflection

At the latest checkpoint (2026-10-23 04:57:40 UTC), elapsed wall time was 12 minutes 46 seconds. Estimated time was 3 minutes for investigation/editing/documentation, 8 minutes for the unexpected serial CMake/module rebuild, and about 2 minutes for focused and full test execution plus command startup. One focused CTest invocation and one full Class Recovery CTest invocation were made; both passed with no code retries. The module rebuild was long because CMake regenerated the target graph and recompiled dependencies; running the focused filter after the compile reused the built executable, and the full suite then required no rebuild. No worktree/agent conflicts occurred. All-repository tests and resource profiling were intentionally skipped because they are outside this narrow limit-coverage slice.

## Final Outcome

The decoder now has regression coverage for a single row above the 4 MiB batch target, row rejection above the 64 MiB estimate, excessive JSON nesting, typed diagnostics, and canonical handling of ignored row extensions. Both the focused test and full Class Recovery suite pass. This completes the row/depth boundary test increment, not P10 or the overall Program Semantic Model objective; binary/columnar persistence, spillable tables, end-to-end RSS/throughput measurements, and the remaining PSM gates stay open.
