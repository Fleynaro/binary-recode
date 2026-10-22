# PSM Continuation: Audit Prepass Directories

## Task Statement

Continue the Program Semantic Model / Class Recovery work after checkpoint `6040a5aa`. Audit the pointer-register-formal and interprocedural-address-root directories in the build-local prepass, map every reader and last-use boundary, and implement the next safe memory reduction without changing semantic facts, ordering, determinism, cancellation, or work budgets. Add focused regression and lifecycle telemetry coverage, update module documentation and the PSM design ledger, run focused and complete Class Recovery VERIFY checks, commit the result, and continue toward the full PSM objective.

## Execution Timeline

- 2026-10-22 05:20:06 UTC - Started the next cache/index residency audit after committing the pointer call-input cache release.
- 2026-10-22 05:21 UTC - Traced all reads: pointer formals are consulted only to populate the direct-call cache; interprocedural roots have one consumer in the per-function address seed pass. Root IDs are copied into that active worklist before their source map row can be erased without changing queue order.
- 2026-10-22 05:22 UTC - Added the formal-directory release after the direct-call prepass and per-function root-row erasure at seed transfer. Added aggregate spans/logs and extended the existing adjustor regression to compare discovered and transferred rows, zero remainders, and stage ordering.
- 2026-10-22 05:25 UTC - Focused Class Recovery VERIFY passed after the wrapper reconfigured and rebuilt 54 targets; the selected adjustor test and Mermaid validator both passed.
- 2026-10-22 05:27 UTC - Full Class Recovery VERIFY passed both registered CTest entries; diff review and documentation checks completed before checkpointing.

## Implementation Details

[`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now swaps out `pointer_register_formals` after its final direct-call prepass lookup. The later ABI binding uses the resulting call-input cache when available and independently resolves other ABI slots; it does not need this formal directory. `interprocedural_address_roots` has one consumer: each root vector is appended to that function's existing address seed worklist and erased immediately. A final aggregate span/log records the original map/value counts, transferred rows, any unclaimed roots, and a capacity estimate that excludes tree-node overhead. The adjustor integration regression in [`class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm) checks nonempty source rows, exact root transfer, zero remainders, and ordering before address-value directory release. Module docs and the PSM ledger describe the new ownership boundaries.

## Problems and Resolutions

The shared saturating/capacity telemetry helpers were originally declared later in the build method than these early release points. They were moved to the method's common build-local accounting section so all staged releases share the same overflow-safe estimates. This is a declaration-order adjustment only; the existing CFG-release implementation remains unchanged.

## Validation

Validation results:

- `git diff --check` - passed in 0.16 s.
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryAddressExpressionIntegration.ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute` - passed. Wrapper wall time was about 170 s because CMake reconfigured and Ninja rebuilt 54 targets; the selected GoogleTest took 0.08 s and Mermaid validation took 20.48 s (CTest total 20.69 s).
- `.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed incrementally in about 34.2 s. The complete Class Recovery GoogleTest executable took 13.13 s; Mermaid report validation took 20.61 s; both registered CTest entries passed.
- Final `git diff --check` - passed. No report snapshot mismatch or behavior regression was observed.

## Performance and Process Reflection

Total wall-clock time is about 7 minutes (05:20:06-05:27:00 UTC, before the final commit). Investigation took about 1 minute 30 seconds, implementation and docs about 2 minutes, and compilation/test execution plus waiting about 3 minutes 25 seconds; diff review and report updates used the remainder. The focused wrapper ran once and the complete wrapper ran once. The focused run's CMake/module rebuild dominated elapsed time; the full run was incremental, so no broader project suite was run. No command or patch failure occurred in this slice. Reusing the existing adjustor integration test covered both interprocedural roots and ABI pointer formals without creating redundant fixtures.

## Final Outcome

The pointer-register-formal map is released after prepass construction; interprocedural roots are freed per function after transferring into the original address worklist, with aggregate verification of complete transfer. The existing adjustor regression retains the same address arithmetic, argument relation, projected field, snapshots, and reports while checking both lifecycle spans and logs. READMEs and the PSM ledger are updated. Focused and complete Class Recovery VERIFY checks pass; this report and implementation are included in the checkpoint. Wider P2 memory residency and P10 spill/persistence remain open and subsequent audits should continue.
