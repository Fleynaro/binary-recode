# PSM Continuation: Audit Projection Staging Lifetimes

## Task Statement

Continue the Class Recovery Program Semantic Model memory-residency audit after checkpoint `3662ffc4`. Inspect remaining projection and model-build staging structures, identify exact producer and final-consumer boundaries, and implement the next safe memory reduction without changing semantic facts, identities, certainty, ordering, cancellation, or work budgets. Add focused semantic and OpenTelemetry lifecycle coverage, update relevant Class Recovery documentation and the PSM ledger, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and continue toward the broader PSM objective.

## Execution Timeline

- 2026-10-22 06:32:51 UTC - Began the next projection-staging audit from a clean worktree after checkpoint `3662ffc4`.
- 2026-10-22 06:33 UTC - Confirmed `callsite_contexts` is built only from retained memory invocation routes and read only by `bind_memory_state_invocation_routes`; the binder writes each selected handle into durable route rows.
- 2026-10-22 06:35 UTC - Added a release span/log after route binding and assertions to the two-hop nested STORE-fragment test. The first focused VERIFY exposed a span-lifetime/order issue in the new instrumentation.
- 2026-10-22 06:38 UTC - Scoped the release span to close immediately after the log, removed an assertion that incorrectly treated the custom span result as a built-in outcome, and reran focused VERIFY successfully.
- 2026-10-22 06:40 UTC - Full Class Recovery VERIFY and final consumer/diff checks passed.

## Implementation Details

[`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now releases the temporary `callsite_contexts` map immediately after `bind_memory_state_invocation_routes` finishes. The binder stores context handles in durable invocation-route rows, while the interned context rows remain in `model->contexts`; the lookup map has no later consumer. Release occurs before `derive_use_observations`. The lifecycle span/log report map entries, a scoped map-value-record estimate, last consumer, strategy, and zero remaining entries.

[`ComposesNestedCalleeStoreFragmentsAcrossRoute`](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) verifies its two-hop route has two distinct callsite context entries, both route rows retain their caller contexts and complete bindings, the exact span/log counts match, the map is empty, and the release span precedes use-observation indexing. Updated the [service README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

The first focused run found two errors in the new telemetry assertions: a stack-scoped span remained open until model-build return, so span capture placed it after `derive_use_observations`; and the custom `result("released")` value maps to the generic captured outcome `other`, not a built-in outcome named `released`. Switched the span to an optional that is explicitly reset after the lifecycle log, then removed the invalid outcome assertion. The corrected span ordering and all route/context checks pass.

## Validation

- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.ComposesNestedCalleeStoreFragmentsAcrossRoute` - first run failed after about 140 seconds. The semantic route and map-count checks passed, but the release span was captured after the next stage and its custom `released` result did not equal the telemetry SDK's generic `other` outcome. Mermaid validation passed on that run.
- The same focused command passed after fixing span closure and the incorrect outcome assertion. Wrapper/build/test duration was about 128 seconds; CTest passed 2/2 entries, with the Class Recovery executable at 0.08 seconds and Mermaid validation at 20.88 seconds (20.99 seconds total CTest time).
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed with no rebuild work. CTest passed 2/2 entries, with the Class Recovery executable at 13.31 seconds and Mermaid validation at 20.83 seconds (34.17 seconds total CTest time).
- `git diff --check` - passed. Final `rg` consumer audit confirms the map is only read during route construction and binding, then swapped out before role indexing. No formatter, static analysis, or full-project suite was run; validation stayed focused on Class Recovery and its full registered suite.

## Performance and Process Reflection

Wall-clock duration to final verification was about 8 minutes 10 seconds (06:32:51–06:41:01 UTC). Consumer investigation and selection took about 1 minute; implementation, coverage, and documentation took about 2 minutes; build/test execution and waiting took about 4 minutes 55 seconds; the span-order diagnosis, report, and final review took about 15 seconds. Three feature-wrapper invocations were made: one focused run exposing the instrumentation issue, one corrected focused pass, and one full VERIFY pass. The first two invocations rebuilt the Class Recovery C++ module graph (54 then 27 Ninja targets); the final full run reused the executable. There were no parallel agents, worktree conflicts, or blocked files. Grouping instrumentation changes and lifecycle assertions before the first wrapper run would avoid a second module rebuild; the full suite remained a quick final confirmation once the focused fix was built.

## Final Outcome

The callsite-to-context lookup map now ends immediately after its last consumer, while durable context rows and route references remain unchanged. The nested two-hop fixture proves both route contexts and complete bindings survive, verifies exact span/log parity and zero remainder, and checks release ordering. Focused and full Class Recovery VERIFY pass on the final version. Remaining build staging, whole-build P2 residency limits, and P10 spill/persistence remain open; this is one more preservation checkpoint in the broader PSM objective.
