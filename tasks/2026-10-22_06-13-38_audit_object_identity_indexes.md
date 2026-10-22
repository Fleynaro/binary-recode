# PSM Continuation: Audit Object-Identity Indexes

## Task Statement

Continue the Class Recovery Program Semantic Model memory-residency audit after checkpoint `b35944b4`. Inspect temporary address-to-object-group indexes, determine their producers and final consumers, and implement the next safe memory reduction without changing object identities, relations, certainty, iteration order, cancellation, or budgets. Add focused semantic and OpenTelemetry lifecycle coverage, update service and PSM design documentation, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and continue toward the broader PSM objective.

## Execution Timeline

- 2026-10-22 06:13:38 UTC - Began the object-identity index audit from a clean worktree after checkpoint `b35944b4`.
- 2026-10-22 06:14 UTC - Traced all candidate maps to the normalized memory-access projection. Confirmed `object_groups_by_root` has later consumers and must stay alive; the three address-to-object-group maps have no later semantic consumers.
- 2026-10-22 06:18 UTC - Added release telemetry and coverage. The first candidate fixture had no lifetime boundary; replaced that assertion with a focused unknown-call/absolute-LOAD fixture.
- 2026-10-22 06:21 UTC - Focused semantic and lifecycle tests passed for static, epoch-qualified, and runtime-resolved address maps. Updated source/service/test documentation and the PSM ledger.
- 2026-10-22 06:26 UTC - Final focused VERIFY and full Class Recovery VERIFY passed; reviewed the diff and completed the release-boundary audit.

## Implementation Details

[`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now releases `absolute_storage_groups_by_root`, `absolute_storage_groups_by_lifetime`, and `resolved_runtime_address_groups` immediately after normalized memory-access projection has materialized object-group roots/origins and relation facts. Search and consumer review confirmed these maps are only read in that projection. The later `object_groups_by_root` index remains live because subsequent relation and dispatch passes still use it. No semantic row or traversal ordering changed.

The existing `class_recovery.release_consumed_object_view_staging` span/log now reports each address map's entry count and includes its map-value records plus address-space-name text in the scoped payload estimate. Its swap boundary contributes to the zero-residual-row count. [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm) covers real RAM/TLS keys and an absolute-storage key after an unknown-call lifetime boundary; [`class_recovery_dispatch_integration_tests.cppm`](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) covers runtime-resolved address keys and retains the MUST SameObject proof. Tests compare exact span/log counts and verify durable origins, field observations, and relations remain available.

Updated the [service README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- A PowerShell `rg` command used nested double quotes incorrectly and failed to parse (under one second); reran it with single-quoted expressions.
- The first focused runtime test showed the existing TLS-call fixture does not produce a lifetime-qualified absolute-storage key: the known callee has no possible lifetime-ending effect. Kept that fixture focused on static RAM/TLS sharing and added `ReleasesAbsoluteStorageLifetimeIndexAfterProjection` with an unknown direct call followed by an absolute RAM LOAD. The new assertion then observed a populated epoch map and preserved origin.
- A first compile of the new fixture failed because an `EXPECT_EQ` macro argument contained a braced `Address` with a comma; moved the expected value into a named local. The next focused build passed.
- Two patch attempts missed their exact surrounding text and changed no files; reread the local source context and applied narrower patches.
- The initial focused run exposed the fixture-selection issue above; the corrected final focused and full VERIFY runs passed.

## Validation

- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins:ClassRecoveryDispatchIntegration.ResolvesCanonicalPositiveVbtableRoutesInReverseOrder` - failed after about 120 seconds of build/test work. The RAM/TLS and runtime-address scenarios ran, but the TLS fixture correctly reported zero lifetime-index entries. CTest had started Mermaid validation when the semantic failure was returned; this first run was superseded by a better fixture.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins:ClassRecoveryStress.ReleasesAbsoluteStorageLifetimeIndexAfterProjection:ClassRecoveryDispatchIntegration.ResolvesCanonicalPositiveVbtableRoutesInReverseOrder` - one compile attempt failed in 8.5 seconds on the `EXPECT_EQ` macro comma described above.
- The same focused command passed after correction in approximately 48 seconds; CTest passed 2/2 entries (Class Recovery executable and Mermaid validation, 21.16 seconds total test time).
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed 2/2 CTest entries; Class Recovery executable 13.54 seconds, Mermaid validation 21.69 seconds, total CTest time 35.26 seconds. This run preceded the final exact span/log parity assertions.
- The focused command passed again on the final test code in approximately 59 seconds; CTest passed 2/2 entries (21.26 seconds total test time), including exact span/log counter parity.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - final full Class Recovery VERIFY passed 2/2 entries; Class Recovery executable 13.41 seconds, Mermaid validation 21.42 seconds, total CTest time 34.86 seconds. Ninja reported no work to do because the final focused run had already built the test changes.
- `git diff --check` - passed on the final diff. A final `rg` consumer audit confirms the three released maps have no later semantic reads, while `object_groups_by_root` remains used by later passes. No formatter or static-analysis tool was run, per repository instructions. The full-project suite was not run; validation is limited to the affected Class Recovery feature as planned.

## Performance and Process Reflection

Wall-clock duration to the final validation was about 13 minutes (06:13:38–06:26:38 UTC). Investigation and consumer tracing took roughly 3 minutes; implementation, tests, and documentation took roughly 3 minutes; build/test execution and waiting took about 6 minutes; shell/tooling retries and final review took about 1 minute. Six feature-wrapper invocations were made: one focused semantic failure, one compile failure, two successful focused checks, and two full VERIFY checks. The first rebuild reconfigured CMake and rebuilt 55 Ninja targets, which accounted for most waiting; subsequent runs were incremental. No parallel agents, worktree conflicts, or blocked files occurred. Focused tests caught the lifetime-fixture mismatch early, and the final full VERIFY covered the entire Class Recovery test executable plus Mermaid validation. A similar slice would be faster if the likely lifetime-boundary trigger were traced before writing the initial telemetry assertion and if the first broad module rebuild were not required by the changed module graph.

## Final Outcome

The three address-to-object-group maps are released at their verified last-use boundary with aggregate span/log telemetry. Focused coverage proves each map is populated in a corresponding fixture and that model origins, fields, exact object relations, and zero-residual release metrics survive. Focused and complete Class Recovery VERIFY pass on the final version. `object_groups_by_root`, durable model storage, broader whole-build memory-residency limits, and P10 spill/persistence remain open; this checkpoint does not complete the overall PSM objective.
