# PSM Continuation: Audit Remaining Model-Build Staging

## Task Statement

Continue the Class Recovery Program Semantic Model memory-residency audit after checkpoint `9452d947`. Inspect remaining build-local staging tables and indexes, trace their producers and all consumers, and implement the next safe memory reduction at a proven last-use boundary. Preserve semantic facts, object and relation identities, deterministic order, certainty, cancellation, and work-budget behavior. Add focused regression and OpenTelemetry lifecycle coverage, update the relevant Class Recovery documentation and PSM ledger, run focused and full Class Recovery VERIFY validation, commit the checkpoint, and continue toward the broader PSM objective.

## Execution Timeline

- 2026-10-22 06:27:37 UTC - Began the next staging audit from a clean worktree after checkpoint `9452d947`.
- 2026-10-22 06:28 UTC - Audited `first_root_lifetime_epoch`: the memory-access projection is its only reader; later passes consume already-materialized lifetime frontiers.
- 2026-10-22 06:29 UTC - Added the map to the object-view staging release, scoped byte estimate, residual count, and span/log attributes. Extended the CFG-joined lifetime regression with exact telemetry parity checks.
- 2026-10-22 06:30 UTC - Updated service, source, test, and PSM documentation. Focused and full Class Recovery VERIFY checks passed.

## Implementation Details

[`first_root_lifetime_epoch`](../services/class-recovery/src/class_recovery_service.cppm) now releases with the object-view staging maps. Its only lookup compares the first observed epoch for `(function, address root)` with later accesses during normalized memory projection; the resulting lifetime-change frontiers are durable before the release. The new release metric counts entries, includes map value-record bytes, and contributes to the zero-residual check. The `object_groups_by_root` and `lifetime_epoch_by_operation` indexes remain because they have consumers in later passes.

[`JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder`](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) now requires a nonzero first-root epoch entry count for its same-receiver reads around a CFG-joined unknown call and compares the span count to the structured lifecycle log. Existing assertions continue to verify durable lifetime-history ambiguity and release-before-field-index ordering. Updated the [service README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

No code, semantic, or tooling failure occurred in this slice. CMake reconfigured the preserved build and rebuilt 54 Ninja targets after the service module changed; the compilation completed without errors. The final full VERIFY reused that build and Ninja reported no work to do.

## Validation

- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryDispatchIntegration.JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder` - passed. The build/test wrapper took about 142 seconds including reconfiguration and dependency rebuild; CTest passed 2/2 entries, with the Class Recovery executable at 0.07 seconds and Mermaid validation at 19.90 seconds (20.10 seconds total CTest time).
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed with no rebuild work. CTest passed 2/2 entries, with the full Class Recovery executable at 13.25 seconds and Mermaid validation at 21.95 seconds (35.23 seconds total CTest time).
- `git diff --check` - passed. A final `rg` audit confirmed the map is read only in the memory projection and release instrumentation; the two later-lived indexes are left intact. No formatter, static analysis, or full-project suite was run; validation targeted the affected Class Recovery feature and then its full registered suite.

## Performance and Process Reflection

Wall-clock duration to final verification was about 4 minutes 43 seconds (06:27:37–06:32:20 UTC). Consumer investigation took about 1 minute; source/test/documentation edits about 1 minute; the focused wrapper build and test waiting about 2 minutes 22 seconds; full verification and final review about 20 seconds. Two feature-wrapper commands were run, one focused and one full; both passed. The focused wrapper's module rebuild dominated the elapsed time, while the full suite reused the built executable. There were no retries, parallel agents, worktree conflicts, or blocked files. The focused lifecycle regression gave fast semantic coverage after the expensive module rebuild; future service-module edits can be grouped before triggering CMake/Ninja to avoid repeated module-graph recompilation.

## Final Outcome

The first-root lifetime-epoch map is released immediately after its final memory-projection consumer. Its nonzero count, structured-log parity, durable lifetime frontier, and release order are covered; focused and full Class Recovery VERIFY pass. Other model staging, the later-lived root/operation indexes, whole-build P2 memory bounds, and P10 spill/persistence remain open. This is a verified preservation checkpoint, not completion of the broader PSM objective.
