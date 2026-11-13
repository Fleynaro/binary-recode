# PSM Continuation: Audit Relation-Propagation Staging

## Task Statement

Continue the Class Recovery Program Semantic Model memory-residency audit after checkpoint `aa96e883`. Inspect relation, pointer-adjustment, and interprocedural-propagation staging structures, trace their producers and all consumers, and implement the next safe memory reduction at a proven last-use boundary. Preserve semantic facts, identities, certainty, deterministic ordering, cancellation, and work-budget behavior. Add focused semantic and OpenTelemetry lifecycle coverage, update Class Recovery documentation and the PSM ledger, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and continue toward the broader PSM objective.

## Execution Timeline

- 2026-10-22 06:41:55 UTC - Began the next staging audit from a clean worktree after checkpoint `aa96e883`.
- 2026-10-22 06:43 UTC - Traced every read of the pointer-adjustment discovery/fixpoint containers with `rg`; confirmed the candidate key set ends at candidate scan and the state/vector/dedup/context containers end at the fixpoint loop.
- 2026-10-22 06:44 UTC - Added explicit release spans and structured lifecycle logs at both last-use boundaries, plus focused assertions in the interprocedural adjustor regression.
- 2026-10-22 06:45 UTC - The first focused build invocation failed before execution because PowerShell did not resolve `build.bat` without `./`; reran through `build.bat` as `./build.bat`.
- 2026-10-22 06:46–06:49 UTC - The focused command rebuilt the Class Recovery module/test executable and ran the selected adjustor test and Mermaid validation successfully.
- 2026-10-22 06:50 UTC - Updated service/test documentation and the PSM ledger; preparing the full Class Recovery VERIFY run and final diff review.
- 2026-10-22 06:51–06:54 UTC - The full Class Recovery VERIFY rebuilt the final telemetry/test edits and passed both registered checks.
- 2026-10-22 06:55 UTC - Reviewing the final diff and recording exact validation outcomes before committing.

## Implementation Details

- In [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), the pointer-adjustment candidate identity set is swapped out as soon as scanning has populated the compact candidate vector. Its span/log report nonempty input, estimate scope, last consumer, and zero remaining keys.
- At the fixpoint boundary, the service releases the occurrence-to-pointer-state map, compact adjustment vector, emitted-relation dedup set, local and combined context caches, and reverse-seed set. These structures have no reads after the loop; durable relation rows, pointer type evidence, contexts, and frontiers are materialized before release. The release occurs before the second pointer/type propagation passes.
- Extended [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) in `ClassRecoveryAddressExpressionIntegration.ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute` to require populated fixpoint inputs, positive scoped estimates, zero residual rows, matching lifecycle logs, correct ordering, and the unchanged +0x10 projected field route.
- Updated [service README](../services/class-recovery/README.md), [test inventory](../services/class-recovery/tests/README.md), and the [PSM ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The initial command `build.bat class_recovery --test --gtest_filter=...` exited with code 1 in PowerShell because the current directory is not searched for bare script names. Reran the same build/test via `./build.bat ...`; this was a shell invocation issue, not a code or build failure.
- The existing test module rebuild is broad even with a GTest filter because the module-based test executable depends on many changed imports. It completed without compile errors; no workaround or clean build was needed.

## Validation

- Focused: `./build.bat class_recovery --test --gtest_filter=ClassRecoveryAddressExpressionIntegration.ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute` — passed; CTest reported `class_recovery_tests` and `class_recovery_mermaid_validation` 2/2. The command ran twice while implementing this checkpoint; each invocation took about 2 minutes (first to compile source and dependent test modules, second after test assertions were added).
- First invocation attempt without `./`: `build.bat class_recovery --test --gtest_filter=...` — failed immediately in PowerShell before any build work, as described above.
- Full: `./build.bat class_recovery --test` — passed on the final source/test changes; `class_recovery_tests` and `class_recovery_mermaid_validation` passed 2/2, total CTest time 41.14 seconds (wall command time about 96 seconds including incremental module rebuild).
- `git diff --check` passed after the final edits. No formatter or static analyzer was run because repository instructions prohibit them unless explicitly requested.

## Performance and Process Reflection

Task start time is 2026-10-22 06:41:55 UTC. At 06:55 UTC, elapsed wall-clock is about 13.5 minutes. Investigation and code/doc editing took about 5 minutes; the focused workflow ran twice, at about 2:17 and 1:45 wall time, and the final full workflow took about 1:36 including incremental module rebuild. There was one immediate PowerShell invocation failure and no build/test failures. Remaining time was mostly build/test waiting and output review. No agents, worktree conflicts, or duplicated edits were involved. The wrapper rebuilds dependent C++ module units after service/test interface edits, so grouping source and test changes before a single verification run would reduce repeat compilation in future checkpoints.

## Final Outcome

The pointer-adjustment staging boundaries are implemented and full-verified. Final diff review is complete; the checkpoint commit is the remaining action.
