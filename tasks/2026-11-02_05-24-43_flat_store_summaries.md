# Compact Local Store-Address Summaries

## Task Statement

Continue the Program Semantic Model implementation in the `global-isolated-dfg` worktree by replacing the per-function nested `set`/`unordered_map` structures used to summarize local STORE addresses with compact, deterministic flat tables. Preserve the current conservative memory-query behavior for exact same-base disjoint ranges, overlapping ranges, unknown addresses, unscoped stores, multiple symbolic bases, and address-space mismatches. Add focused regression coverage and aggregate OpenTelemetry/log metrics that account for the new representation. Update the implementation plan and this report with measured validation and limitations. Do not claim completion of P2/P10 or the overall Program Semantic Model objective from this bounded change.

## Execution Timeline

- 2026-11-02 05:22-05:24 UTC (approximate): Confirmed the active `re/global-isolated-dfg` branch and inspected the current local-store summary builder, its consumers, and existing telemetry tests.
- 2026-11-02 05:24:43 UTC: Created this execution report before source edits.
- 2026-11-02 05:25-05:29 UTC (approximate): Replaced nested summary containers with flat function/space/range directories and one-function borrowed-reference sort scratch. Code review found that rollback by `resize()` could keep unused vector capacity for multi-base spaces, so summary construction now proves eligibility before materializing ranges.
- 2026-11-02 05:30-05:34 UTC (approximate): Added a regression for two exact symbolic bases in one memory space and extended span/log lifecycle assertions. The first focused run exposed an overstrict assertion requiring a complete model despite the intentionally conservative memory frontier; removed that assertion while retaining the LOAD-candidate and empty-range checks.
- 2026-11-02 05:34 UTC: Focused VERIFY passed the new multi-base test, the ordinary computed-store test, the interprocedural summary lifecycle test, and loader identity (2/2 CTest entries; 0.16 seconds CTest time).
- 2026-11-02 05:35-05:39 UTC (approximate): The 10,000-function representative-density VERIFY passed in 222.82 seconds CTest time. It reported 995,188 bytes of flat STORE-summary staging capacity and an 8-byte sort-scratch peak.
- 2026-11-02 05:39 UTC: Six additional packed, overlap, volatile/atomic, interprocedural, and nested-route cases passed in 0.40 seconds CTest time.
- 2026-11-02 05:42 UTC: Final diff check passed, the expected `re/global-isolated-dfg` branch and worktree were reconfirmed, and execution-report/plan/README edits were reviewed.

## Implementation Details

- Implemented in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm): contiguous per-function summaries, per-function sorted address-space slices, and one shared sorted exact byte-range table. The sort scratch borrows immutable STORE-access rows and is reused for one function at a time; its peak capacity is reported separately.
- The builder first determines whether a space has exactly one exact symbolic base and no unknown-address write. Only then does it materialize distinct `(offset, maximum width)` range rows. This avoids copied keys/tree nodes and unused range-vector capacity for unknown or multi-base spaces.
- LOAD pruning remains conservative: exact range checks are available only for one exact base with fully known coordinates. Unscoped writes, unknown addresses, multiple bases, base mismatches, and address-space mismatches retain their existing conservative behavior.
- The release span and structured lifecycle log report function, space, and range vector-capacity bytes, interprocedural writer flag bytes, sort-scratch high-water, strategy, scoped estimate, and zero remaining rows. The 10k density artifact includes directory and scratch measurements.
- [class_recovery_memory_epoch_tests.cppm](../services/class-recovery/tests/class_recovery_memory_epoch_tests.cppm) adds `MultipleLocalStoreBasesKeepLoadCandidateConservative`, which verifies two distinct normalized bases, a retained ordinary LOAD candidate, and zero unusable exact-range rows.
- [class_recovery_memory_state_route_tests.cppm](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) checks release span/log parity and zero remainder. [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) requires the metrics in the 10k density workload and records them in its performance artifact.
- [The service README](../services/class-recovery/src/README.md) and [test README](../services/class-recovery/tests/README.md) document the representation, conservative eligibility rule, and measured telemetry.
- The 10k artifact reports 995,188 bytes across 120,000 function-directory bytes, 679,728 address-space-directory bytes, and 194,208 byte-range-directory bytes. Compared with the prior artifact's 9,313,756-byte staging estimate, this is an 89.3% decrease in reported staging bytes on the same synthetic workload. This compares capacity/payload estimates, not measured process RSS; allocator metadata remains excluded.

## Problems and Resolutions

- The first focused run failed only because the new regression asserted `model.complete`. A valid conservative memory frontier can make the model incomplete when several symbolic bases may alias. The test now checks the contract directly: the LOAD remains an ordinary memory candidate and the multi-base summary retains no exact-range slice.
- The initial builder appended ranges optimistically and rolled back vector size after discovering an unknown write or a second base. Query semantics were correct, but `std::vector::resize` retained unusable capacity. Eligibility-first materialization resolves the capacity issue without changing the conservative lookup rules.
- No production assertion, snapshot, or build failure remains in the focused validations. The full Class Recovery suite was not rerun for this bounded refactor; focused memory-state cases and representative-density validation were used instead.

## Validation

- `git diff --check` passed. `rg` confirmed that the old `ExactStoreRanges`, nested per-function map/set, and string-key builder symbols are gone from the service implementation.
- First command, `build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.MultipleLocalStoreBasesKeepLoadCandidateConservative:ClassRecoveryStress.OrdinaryFieldReadRetainsExactComputedStoreSource:ClassRecoveryMemoryStateIntegration.ComposesNestedCalleeStoreFragmentsAcrossRoute --snapshot-mode=VERIFY`: compiled successfully but CTest failed because the new test required `model.complete`; two of its three GoogleTests passed and the third reached that overstrict assertion. CTest time was 0.73 seconds; command wall time was approximately 184 seconds, mostly due to rebuilding the large test module.
- The same focused command passed after removing the invalid completeness assertion: 2/2 CTest entries passed, with all three requested GoogleTests passing; CTest time was 0.16 seconds and command wall time 20.8 seconds.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: passed 2/2 CTest entries in 222.82 seconds. The artifact reports 10,000 functions and 500,000 Low P-code operations; all memory-state candidate/query/fact/frontier counts are zero for its deliberately disjoint STORE/LOAD fixture. The generated artifact is `build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md`.
- A second focused VERIFY command covering `PackedCurrentMemoryAlternativesRetainBitRanges`, `PartialTagOverlapWidthsKeepCurrentDiscriminatorOpen`, `VolatileAndAtomicTagStoresKeepCurrentStateOpen`, `KeepsInterproceduralVolatileAndAtomicWritesOpen`, `ProjectsPackedFieldFromWiderCalleeStore`, and `ComposesCallerRelayAndLeafFragmentsAcrossNestedRoute` passed 2/2 CTest entries in 0.40 seconds.
- Density validation used existing report snapshots in VERIFY mode and did not rewrite checked-in reports. Available C: disk before the density run was 55.45 GiB and after it was 54.99 GiB.

## Performance and Process Reflection

- From the 05:24:43 UTC start to final review at 05:42:44 UTC, this continuation took about 18 minutes wall-clock. Roughly 3 minutes went to source/test inspection and design review, 4-5 minutes to implementation and documentation edits, and about 7 minutes to builds/tests and waiting for the 10k density check; the remainder went to follow-up reviews and report/plan updates. These are estimates from command timestamps and elapsed tool durations.
- The initial focused build/test command ran once and failed on the test's completeness expectation after about 184 seconds wall time. The corrected focused command ran once and passed in 20.8 seconds. The 10k VERIFY ran once and passed in 222.82 seconds of CTest time. The additional six-case memory-state filter ran once and passed in 0.40 seconds. `git diff --check` ran three times, including the final check.
- The density workload sorts local STORE references in `O(S log S)` for `S` writes in a function, then performs at most a linear eligibility pass plus a linear range-materialization pass. This trades deterministic comparison/sort work for removal of nested map/set/hash buckets and copied keys. The observed 10k fixture had only an 8-byte scratch peak; this does not bound scratch for a function with a very large STORE count.
- The 10k reported staging estimate fell from the prior 9,313,756 bytes to 995,188 bytes (89.3% by those estimates). No before/after peak-RSS benchmark was run, and the accounting excludes allocator metadata, so no process-memory reduction is claimed. The 200k representative-density tier was not rerun; its previous resource preflight and L11 status are unchanged.
- One correction cycle was needed because model completeness was the wrong oracle for a conservative-alias fixture. There were no parallel-agent conflicts, worktree changes, or duplicated implementation work. Focused selection avoided rerunning the 14-minute full suite; the prior full-suite baseline predates this change.

## Final Outcome

- The nested local STORE summary representation is replaced with compact flat directories, eligibility-first range materialization, lifecycle telemetry, conservative-alias coverage, and density-artifact instrumentation/documentation.
- Focused ordinary, packed, overlap, volatile/atomic, interprocedural, route, and 10k representative-density validations pass. The only observed failure was a corrected test expectation; no remaining focused failure is known.
- Remaining limitations: no full Class Recovery suite was run after this refactor, no 200k density run or before/after RSS benchmark was performed, and allocator metadata is excluded from byte estimates. Broader P2/P10 residency and L11 gates remain open.
