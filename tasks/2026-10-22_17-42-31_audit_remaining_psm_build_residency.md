# Task Execution Report: Audit Remaining PSM Build Residency

## Task Statement

Continue the Program Semantic Model implementation after checkpoint `eca93d7d`. Audit remaining high-residency
build-local data in Class Recovery, identify a structure that remains live after its last semantic consumer, and reduce
its retained lifetime or representation without weakening provenance, consistency, or query behavior. Add lifecycle
telemetry and focused regression coverage for any safe change, synchronize module and test documentation, run the
affected Class Recovery validation, commit a checkpoint, and continue the broader PSM goal.

## Execution Timeline

- 2026-10-22 17:42:31 UTC - Started from checkpoint `eca93d7d`; began the next residency audit.
- 2026-10-22 17:42:55 UTC - Located the remaining high-residency candidate: the compact ordered revision guard itself stayed alive after its only consumer, the final function/revision comparison.
- 2026-10-22 17:43 UTC - Added an explicit release immediately after exact source validation, with span/log parity and a regression assertion for zero remaining guard rows. Focused validation is pending.
- 2026-10-22 17:46 UTC - Focused identity regression and complete Class Recovery CTest suite both passed; final source diff and whitespace checks are clean.

## Implementation Details

The final source check consumes the compact `{FunctionKey, graph_version}` guard once, comparing every row against the
revision-pinned reread. The guard has no later consumer, but its function-identity strings and row buffer previously
remained live through model canonicalization/publication. The implementation now releases that guard immediately
after the ordered comparison succeeds, alongside the reread descriptor vector. It records the guard count, capacity,
release boundary, and zero remaining rows; the existing relocation regression checks both span and structured log.

Implementation references: [Class Recovery service](../services/class-recovery/src/class_recovery_service.cppm),
[identity regression](../services/class-recovery/tests/class_recovery_tests.cppm),
[source module guide](../services/class-recovery/src/README.md), [test guide](../services/class-recovery/tests/README.md),
and [service guide](../services/class-recovery/README.md).

## Problems and Resolutions

The first patch invocation used an incorrect path (omitted the `src` subdirectory) and made no change; the corrected
patch applied successfully. No implementation or validation failure has occurred.

## Validation

Validation completed:

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation` — passed in 174.3 seconds; both CTest tests passed, including the selected GoogleTest case and Mermaid validation.
- `.\build.bat class_recovery --test` — passed in about 33.0 seconds; both registered CTest tests passed (CTest total 32.84 seconds).
- `git diff --check` — passed; only configured LF-to-CRLF working-copy notices were emitted.
- Manual review confirmed the guard is cleared only after all exact ordered function/revision comparisons succeed, and no subsequent build logic reads it.

## Performance and Process Reflection

Elapsed wall time from report creation at 17:42:31 UTC to review at 17:47:56 UTC was about 5 minutes 25 seconds.
Active investigation/editing is estimated at about 1 minute 45 seconds; build/test command time was about 3 minutes
27 seconds. The focused validation ran once and took 174.3 seconds because the module dependency graph and affected
test modules were rebuilt; the complete feature suite ran once and took about 33 seconds incrementally. `git diff
--check` ran once. The only tool mistake was one patch attempt with an incorrect path, corrected immediately before any
file changed. No build/test retries, worktree conflicts, rebases, parallel work, or blocked files occurred. Inspecting
the compact guard's post-validation lifetime was a useful follow-through after reducing the larger inventory rows;
future memory audits should check the lifetime of both a compact replacement and its validation input.

## Final Outcome

The compact revision guard now lives only until the exact ordered source-stability comparison. Its capacity and zero
remaining-row state are covered by lifecycle telemetry and a regression, and the separate reread descriptor vector is
also released at that boundary. Focused and complete Class Recovery validation passed. This checkpoint is ready to
commit; the broader PSM goal remains active.
