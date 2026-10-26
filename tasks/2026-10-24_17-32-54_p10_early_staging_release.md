# P10 Last-Consumer Directory Release

## Task Statement

Continue implementing the active Program Semantic Model/Class Recovery objective from `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` and the supplied stress fixture plan. Reinspect the current worktree and P10 build/spill lifecycle, then make a concrete improvement that reduces peak build-time residency by releasing or transferring data at its actual last consumer, without changing semantic identities or weakening completeness. Add focused regression coverage, telemetry, and documentation; run the narrowest relevant build and tests. Do not treat isolated table paging or the earlier graph-projection budget as closure of P10. Keep the overall goal active unless all plan requirements have evidence.

## Execution Timeline

- 2026-10-24 17:32:54 UTC: Created this report before inspecting the next build-residency boundary.
- 2026-10-24 17:33-17:38 UTC (approx.): Audited the P10 spill lifecycle and the builder's last-consumer stages. The first candidate was duplicate `FunctionWork.function_anchor` storage; a residency regression exposed that those strings were already moved into the canonical model manifest before the proposed release point.
- 2026-10-24 17:39-17:43 UTC: Ran `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization`. Compilation and linking succeeded, but the test failed because the anchor count and dynamic capacity were both zero. Removed this no-op candidate and selected the sorted function-work ordinal directory: its last semantic lookup occurs in `bind_memory_state_invocation_routes`, while final telemetry still needs its aggregate counts.
- 2026-10-24 17:43-17:44 UTC: Added a directory-release method that clears sorted ordinals and the non-owning work span while preserving indexed-function, lookup, and comparison counters. Extended the residency regression to check release ordering, freed capacity, empty directory, and final telemetry parity.
- 2026-10-24 17:44-17:47 UTC (approx.): The second focused build compiled and linked successfully but exposed two test/telemetry issues: the release span remained alive until function exit, so captured completion order was misleading; and the outer build summary attribute was not present in the bounded captured span set. Changed the release span to explicitly reset at the lifetime boundary and assert the preserved count directly on that span.
- 2026-10-24 17:48-17:51 UTC: The third focused build and residency test passed. Updated the service README and P10 progress record, corrected the capacity estimate to 1.53 MiB (1.6 MB) at 200,000 x64 functions, and ran the final scoped `git diff --check` successfully.

## Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now lets `FunctionWorkLookupIndex` release its sorted ordinal vector and non-owning work span after `bind_memory_state_invocation_routes`, its final semantic lookup. It preserves the indexed-function count and aggregate lookup/comparison counters so the build's completion span still describes actual resolver coverage.
- The `class_recovery.release_consumed_function_work_lookup_directory` span and lifecycle log report indexed count, released ordinal-vector capacity, zero remaining entries, and the last consumer. The capacity estimate covers `size_t` rows only and excludes allocator metadata. At the 200,000-function baseline, this directory is approximately 1.53 MiB (1.6 MB) on 64-bit builds.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) extends `GraphProjectionsAreReleasedBeforeGuardNormalization` to check that directory release precedes graph-projection teardown, frees a nonzero capacity, leaves no entries, and preserves the final indexed-function telemetry.
- [README.md](../services/class-recovery/README.md) now documents the final lookup boundary and capacity estimate, and [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) records the P10 increment and open gates.

## Problems and Resolutions

- The initial anchor-release hypothesis was false: `item.function_anchor` is moved into `model.functions` earlier in the build. The focused regression caught the false assumption with zero staged anchors and zero dynamic bytes. The candidate code was removed rather than retained as misleading instrumentation.
- The ordinal capacity estimate counts only allocated `size_t` vector capacity. Its baseline extrapolation is `200,000 * sizeof(size_t)`; it is not a measured RSS reduction.
- The first patch attempt used mismatched surrounding code and did not apply. Narrowing the patch context resolved that without changing source contents.

## Validation

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` — run once before correcting the candidate. Production and test modules compiled and linked; the single focused CTest target failed only on the incorrect zero-anchor assumption. Total wall time was approximately 3 minutes 20 seconds across the initial command and six continuation waits.
- The same focused command — run a second time after the ordinal-directory release edit. Production and test modules compiled and linked; the test failed because the span was recorded at scope exit rather than at explicit release, and because a separate root-span telemetry attribute was not available in the test capture. The code now closes the release span at the boundary and checks the retained count on that span.
- Third run of `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization`: passed 1/1 CTest target with the single selected GoogleTest case. Each build took about 3 minutes 20 seconds; final CTest execution took 0.10 seconds and total CTest time was 0.15 seconds.
- `git diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md tasks/2026-10-24_17-32-54_p10_early_staging_release.md`: passed. A previous check caught one extra blank line at the design-plan EOF; it was removed before this successful check. Git emitted only its existing LF-to-CRLF notices.
- No full Class Recovery suite was run; the focused regression directly covers release order, ordinal capacity, empty state, and preserved resolver counters.

## Performance and Process Reflection

Total wall-clock duration was approximately 20 minutes 20 seconds (17:32:54-17:53:15 UTC). Roughly 3.5 minutes went to repository/ownership investigation, about 6 minutes to implementation and documentation, and about 10 minutes to the three build/test invocations; the focused test execution itself was under 0.2 seconds. Each build recompiled many module test translation units because the shared Class Recovery test module changed. Two failed test runs were useful: one rejected a false ownership assumption, and one corrected span lifetime and test-capture scope. No agents, worktree conflicts, rebases, or duplicate parallel changes occurred. Future release work should audit ownership transfers and all uses past the boundary, explicitly close instrumentation spans at the physical release point, and keep lifecycle assertions on the span that owns the corresponding counters.

## Final Outcome

The sorted interprocedural ordinal vector is now released at its final semantic lookup; focused validation and diff checks pass, and documentation is updated. P10's whole-model spill/working-set gate and the broader Program Semantic Model/Class Recovery objective remain open.
