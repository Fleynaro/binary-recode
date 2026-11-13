# Task Execution Report: Audit Identity Manifest Residency

## Task Statement

Continue the Class Recovery PSM memory-residency cleanup from clean checkpoint `461ca7b9`. Audit shared source-image
and identity staging retained during the build, determine whether any sizable input is unused after its last identity,
guard, or snapshot consumer, and release only data that is not needed by the durable model. Add lifecycle telemetry and
focused regression coverage for any safe release, synchronize service/source/test documentation, validate the focused
and complete Class Recovery suites, commit a checkpoint, and continue to the next safe candidate.

## Execution Timeline

- 2026-10-22 09:00:24 UTC - Started from clean checkpoint `461ca7b9` after compacting guard-normalization staging.
- 2026-10-22 09:01 UTC - Verified that `canonical_source_manifest` was copied into `model->source_manifest` while the canonical local remained live and was then reused by graph identity, callback resolution, and interprocedural build stages.
- 2026-10-22 09:03 UTC - Identified the safe ownership handoff after pre-model callback validation and before durable model scans. The predeclared `find_work` closure survives this point, so it will resolve through a retargetable manifest pointer.
- 2026-10-22 09:05 UTC - Moved the canonical module mapping into the model, retargeted the long-lived lookup closure, added row/capacity lifecycle telemetry, and extended the module-relative identity regression test.
- 2026-10-22 09:06 UTC - The first focused build exposed that the handoff precedes method-local telemetry helpers; replaced those premature references with a documented, locally bounded adapter and checked capacity multiplication.
- 2026-10-22 17:23 UTC - Focused build and full Class Recovery CTest suite passed; inspected the ownership retargeting, regression assertions, and final diff before checkpointing.

## Implementation Details

The build previously copied the validated canonical `SemanticProgramSourceManifest` into the durable model at the beginning of model construction and retained the build-local copy through later identity, guard, call-resolution, and data-flow stages. The build now retains the canonical staging copy only until graph anchors and callback-contract references have been validated, then moves it into `model->source_manifest`. The long-lived `find_work` closure uses a retargetable source-manifest pointer switched at the ownership boundary; direct later consumers use a reference to the model-owned manifest. Moved-from staging fields are reset and the module vector is swapped empty. The transfer span/log report row parity, module-vector capacity, and zero remaining staged module rows. The module-relative relocation test checks the two-module sorted manifest, transfer span, and log.

Implementation references: [class recovery service](../services/class-recovery/src/class_recovery_service.cppm), [identity regression tests](../services/class-recovery/tests/class_recovery_tests.cppm), [source module notes](../services/class-recovery/src/README.md), [test guide](../services/class-recovery/tests/README.md), and [service guide](../services/class-recovery/README.md).

## Problems and Resolutions

One investigation command used Unix `head`, which PowerShell does not provide; it failed immediately and was rerun with `Select-Object`. One documentation patch had a stale context hunk and made no changes; the relevant lines were reread and the source/test documentation updates were applied separately. The first focused build then failed after 86.6 seconds because the handoff referred to `add_capacity_bytes` and `bounded_telemetry_count` before their declarations. The handoff now computes its vector-capacity estimate with checked multiplication and uses a local signed-telemetry clamp, so it does not depend on helpers declared later. The next focused build compiled and passed; no code changes were lost.

## Validation

Validation completed:

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation` — first run failed during C++ module compilation after 86.6 seconds for the helper-order issue above; second run passed in 157.6 seconds, including the focused GoogleTest selection and registered Mermaid report validation (2/2 CTest tests passed).
- `.\build.bat class_recovery --test` — passed in approximately 39.2 seconds; both registered CTest tests passed (the Class Recovery executable in 13.42 seconds and Mermaid validation in 17.90 seconds; CTest total 31.58 seconds).
- `git diff --check` — passed; Git emitted only its configured LF-to-CRLF working-copy notices.
- Manual diff review confirmed the closure is retargeted only after the canonical manifest moves, later consumers use the model-owned reference, and the regression checks durable metadata plus span and log metrics.

## Performance and Process Reflection

Elapsed wall-clock time from report creation at 09:00:24 UTC to validation completion at approximately 17:23 UTC was about 8 hours 23 minutes; most of that interval was suspended between task continuations rather than active editing. Active investigation and editing time is estimated at 10–15 minutes from the recorded milestones. Build/test command time was about 4 minutes 43 seconds in total: one failed 86.6-second focused build, one successful 157.6-second focused build, and one successful 39.2-second full feature run. There was one compile-fix retry. The PowerShell `head` mismatch and stale documentation patch context cost under a minute combined. No worktree conflicts, rebases, blocked files, or parallel-agent work occurred. For a similar pass, inspect helper declaration order before placing lifecycle telemetry and use PowerShell-native inspection commands from the outset.

## Final Outcome

The canonical source manifest now transfers into the durable model after graph-identity and callback validation, removing the build-local duplicate while keeping later identity lookups valid. Transfer lifecycle telemetry, focused regression assertions, and documentation are in place. Focused and complete Class Recovery validation passed after one compile-order correction. This checkpoint is ready to commit; the broader PSM goal remains active, and the next step is to audit the next safe build-staging lifetime candidate.
