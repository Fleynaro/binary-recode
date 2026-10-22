# PSM Continuation: Audit Lifetime-Analysis Staging

## Task Statement

Continue the Class Recovery Program Semantic Model implementation after checkpoint `f775059e`. Audit the lifetime and CFG analysis staging containers, follow each directory to its final read, and implement the next safe peak-residency reduction while preserving lifetime summaries, recursive-call behavior, deterministic ordering, model facts, cancellation, and work budgets. Add focused semantic and OpenTelemetry lifecycle coverage, update the Class Recovery documentation and PSM design ledger, run focused and complete Class Recovery VERIFY checks, commit this checkpoint, and continue toward the broader PSM objective.

## Execution Timeline

- 2026-10-22 05:46:04 UTC - Started a lifetime/CFG staging audit from a clean worktree after committing the static-dispatch read-index release.
- 2026-10-22 05:47 UTC - Confirmed the iterative SCC traversal's `visited_functions` and `function_finish_order` have no readers after recursive function flags are materialized. The forward and reverse direct-call adjacency vectors are needed through Kosaraju classification and the transitive may-end propagation queue, then no longer participate in local CFG lifetime epochs.
- 2026-10-22 05:48 UTC - Added two explicit release boundaries and lifecycle telemetry, and extended the recursive stack integration fixture to check row/edge counts, release order, zero remainders, and structured logs while preserving the existing alias assertions.
- 2026-10-22 05:49–05:52 UTC - Focused Class Recovery VERIFY passed after rebuilding the feature and dependent test modules. Full Class Recovery VERIFY then passed without rebuild work; final diff check was clean.
- 2026-10-22 05:53 UTC - Committed the validated lifetime-staging checkpoint and finalized this execution report.

## Implementation Details

[`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now releases `visited_functions` and `function_finish_order` once SCC membership has been written into the durable `recursive_activation_functions` flags. It releases `local_direct_callees`, `direct_callers`, and the drained `lifetime_effect_worklist` after the transitive may-end fixed point. The per-function `function_may_end_object_lifetime` summary remains for local boundary labeling, and recursion flags remain for later stack-object construction. [`class_recovery_lifetime_integration_tests.cppm`](../services/class-recovery/tests/class_recovery_lifetime_integration_tests.cppm) extends `RecursiveStackFramesKeepAliasCertaintyOpen` to assert four SCC rows, four function slots, three forward and reverse edges, release order before lifetime epoch completion, zero remainders, and log/trace coverage while retaining the existing recursive MAY and acyclic exact alias checks. Service, source, test, and PSM design documentation have been updated.

## Problems and Resolutions

One documentation patch was rejected because its context did not match the source README; it made no repository changes, and the corrected patch applied. No build or test failure occurred.

## Validation

Validation completed:

- `git diff --check` - passed before and after implementation review; each command completed in under 0.5 seconds.
- `services/class-recovery/build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryLifetimeIntegration.RecursiveStackFramesKeepAliasCertaintyOpen` - passed. The C++ module dependency graph rebuilt 54 Ninja targets after the service and lifetime test modules changed; Windows runner output required five 30-second waits, for about 150 seconds overall. The selected GoogleTest executable passed in 0.08 seconds and the Mermaid validator in 20.92 seconds; CTest reported 2/2 in 21.12 seconds.
- `services/class-recovery/build.bat --test --snapshot-mode=VERIFY` - passed incrementally with no build work; the full Class Recovery executable passed in 14.34 seconds and Mermaid validation in 21.19 seconds, with CTest reporting 2/2 in 35.56 seconds (about 35.8 seconds wrapper wall time).
- No whole-project build, formatting, or static-analysis command was run; the affected feature wrapper covers the changed module and all registered feature tests.

## Performance and Process Reflection

Task start time was 2026-10-22 05:46:04 UTC. At the 05:53:16 UTC final report update, elapsed wall time was 7 minutes 12 seconds. Investigation and consumer tracing took roughly 1.5 minutes; implementation, assertions, and documentation took about 2 minutes; focused rebuild/test took about 150 seconds; full VERIFY took about 36 seconds; final review, commit, and reporting took the remainder. Focused and full feature checks each ran once. The focused wrapper required five runner waits because Windows command calls yield at 30 seconds, not because the test was rerun. One documentation patch was rejected due to mismatched context, taking under 0.5 seconds and making no changes. No build/test failure, worktree conflict, rebase, agent coordination, or duplicated implementation occurred. A warm C++ module cache and a longer synchronous Windows command timeout would reduce elapsed time; validation scope was otherwise focused.

## Final Outcome

The iterative SCC visited/finish-order rows now end after recursive flags are materialized. Forward/reverse lifetime call adjacency and the drained propagation deque now end after the transitive effect fixed point, before local CFG epoch assignment. The recursive-stack integration test proves exact row/edge counts, zero remaining rows, span/log instrumentation, and release order while preserving recursive MAY-alias and acyclic exact-alias results. Documentation and the PSM ledger are updated. This slice is committed as a preservation checkpoint; broader staging residency and P10 spill/persistence remain open.
