# PSM Continuation: Authoritative Fact Storage

## Task Statement

Continue the user-authorized implementation of the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. The full objective includes the required Global DFG extensions, public contracts, standalone service, observability, automatic whole-program analysis, durable compact semantic indexing, and all required unit, integration, and stress tests, including the supplied `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve this full scope and keep working until the implementation and focused validation gates are complete.

This continuation follows the clarification that function manifests are not semantic evidence facts. Inspect the current worktree and plan, choose an incomplete storage requirement, implement a concrete aligned increment, add or update focused tests and documentation, and record exact validation evidence. Do not claim the overall PSM objective complete while required gates remain.

## Execution Timeline

- 2026-10-25 23:03:04 UTC — Began continuation; inspected the active worktree, design status, manifest storage, and prior P10 validation report.
- 2026-10-25 23:06 UTC — Identified that final semantic manifests retained pointer-to-ordinal maps used only while interning ABI/effect profiles.
- 2026-10-25 23:08–23:12 UTC — Added explicit release/rebuild semantics for those maps, spill finalization and telemetry, focused tests, and README documentation.
- 2026-10-25 23:12 UTC — First focused Core run exposed an incorrect empty-map footprint estimate; fixed it to report zero when the index has no entries.
- 2026-10-25 23:14 UTC — Focused Core manifest tests passed.
- 2026-10-25 23:17 UTC — Class Recovery spill regression and the 200,000-function stress fixture passed.
- 2026-10-25 23:21 UTC — Full Core CTest and all non-stress Class Recovery tests passed; final elapsed wall time was about 18 minutes 35 seconds.

## Implementation Details

- [semantic_function_manifest_table.cppm](../core/contracts/semantic_function_manifest_table.cppm) now exposes the estimated memory used by profile-interning maps and can release those builder-only maps while preserving stable profile ordinals and payloads. An append after finalization lazily reconstructs both maps, retaining deduplication behavior. Empty hash maps are measured as zero resident bytes; arithmetic in the profile-capacity estimate is saturating.
- [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm) releases the transient profile maps at the spill/finalization boundary and records the estimated released bytes in span and structured-log telemetry. Profile payloads remain resident and are still counted.
- [semantic_page_access_tests.cppm](../core/tests/semantic_page_access_tests.cppm) covers profile preservation, map release, and correct deduplication after a post-finalization append.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) verifies the spill boundary releases the map while preserving the ABI profile and emits the expected telemetry attribute.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) asserts the 200k manifest rows/text use bounded backing and writes manifest-storage measurements to the generated report.
- [Class Recovery README](../services/class-recovery/README.md) explains the distinction between function identity manifests and semantic evidence, and documents the lifecycle of profile dictionaries and temporary indexes.
- The generated [200k performance report](../build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md) records 200,000 functions, 999,999 occurrences, 399,999 relations, 199,999 contexts and implicit entry ports, and 195,155,564 bytes of paged manifest row/text payload. The profile table retained one unique ABI profile and estimated 1,742 resident bytes after finalization. The run measured a semantic-build peak of 6,195,044,352 private bytes and 5,843,283,968 working-set bytes. This is not evidence of an RSS improvement: the fixture has one unique ABI profile, the released pointer-map estimate is only 128 bytes in that case, and the observed peak is machine-dependent.

## Problems and Resolutions

- The first focused Core test failed because the estimate counted an empty default-constructed `unordered_map` as one bucket (128 bytes across two maps), though the implementation had not allocated bucket storage. The estimate now returns zero for empty maps, and the full Core suite passes.
- A broad initial inspection produced truncated output because many task reports and generated files matched the search. Later reads were narrowed to the relevant plan gates and source ranges.
- P10 remains a larger open gate: many context/proof payload families, build-time duplication, complete process-level working-set limits, graph-body eviction equivalence, transaction rollback and representative-density throughput/RAM evidence remain outstanding.

## Validation

- `.\build.bat core --test --gtest_filter=SemanticFunctionManifestTableTests.*` — first run failed on the empty-map accounting issue; after the fix, passed (3 tests in the filtered suite; CTest target completed in 0.11 seconds).
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` — passed (CTest 0.08 seconds; build and module recompilation took about 172 seconds).
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages:ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` — passed (CTest 0.08 seconds).
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` — passed; CTest duration 358.93 seconds. The regenerated report is linked above.
- `.\build.bat core --test` — passed; CTest duration 0.14 seconds.
- `.\services\class-recovery\build.bat --test --gtest_filter=-ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` — passed; CTest duration 61.18 seconds, including non-stress cases and report validation.
- `git diff --check -- core/contracts/semantic_function_manifest_table.cppm core/tests/semantic_page_access_tests.cppm services/class-recovery/README.md services/class-recovery/src/semantic_query_index_spill.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/tests/class_recovery_stress_tests.cppm` — passed; Git emitted only expected LF/CRLF working-copy notices.

## Performance and Process Reflection

- Total wall-clock duration: approximately 18 minutes 35 seconds.
- Estimated investigation time: 4–5 minutes; editing and report updates: about 2–3 minutes; build/test execution and waiting: about 11 minutes 33 seconds. The largest costs were the 200k stress case (358.93 seconds) and the initial class-recovery dependency rebuild (about 172 seconds).
- Each test/build command was run once per listed result, except the focused Core manifest suite, which was run twice because the first run found the accounting defect. The full Class Recovery run excluded the 200k test because that exact stress case had just passed separately; this avoided duplicating its six-minute runtime.
- No parallel agents, worktree conflicts, rebases, or blocked files occurred.
- The main wasted effort was broad inspection output truncation and a complete module rebuild triggered by the shared contract edit. Narrow searches improved the second inspection. A future iteration can reduce rebuild time by batching contract, focused-test, and report changes before the first compile.

## Final Outcome

This increment is implemented and validated. It removes only the temporary profile-interning pointer maps at model finalization; it does not spill the unique ABI/effect profile payloads, and the low-diversity stress fixture shows only a 128-byte estimated map release. The 200k stress run still peaks near 5.84 GiB working set, with no controlled before/after RSS attribution.

The complete PSM objective remains active and incomplete. Outstanding plan gates include whole-build residency and bounded authoritative fact/context/proof storage, remaining Global DFG query/eviction paths, the full S1/S2/S3/M0-M21 fixture matrix and compiler-lowering lanes, and the final broad resource/release audit.
