# PSM Field and Relation Text Paging

## Task Statement

Continue the active implementation of the Program Semantic Model and class-recovery plan. Inspect the current P10 compact-persistence and graph-eviction requirements, then advance the largest relevant uncovered authoritative index family. This continuation targets the guard/hypothesis text attached to field observations and the guard/hypothesis/environment text attached to relation facts. Store selected text under the existing bounded page-working-set policy while preserving safe view lifetimes, exact snapshot behavior, provenance, cancellation, opt-out storage, and structured observability. Add or update focused tests, update the module documentation and design-plan history, and do not mark P10 or the overall objective complete unless its full gates are proven.

## Execution Timeline

- 2026-10-26 03:04:43 UTC - Created this continuation report after re-reading the unchecked P10 gate and identifying field/relation text arenas as an authoritative fact/proof family still kept in the primary mapping.
- Current continuation - Confirmed the active PSM worktree is `C:\RE\wt\global-isolated-dfg\re`; the main checkout is a separate repository worktree with unrelated user changes. Audited field/relation storage contracts, the shared spill writer, and the existing one-page spill regression.
- Current continuation - Implemented page-backed field guard/hypothesis strings and relation guard/hypothesis/environment strings. Updated aggregate backing state, copy-out view ownership, spill offsets/copy/view binding, telemetry summary, tests, and service storage docs. Added a post-eviction lifetime check to the existing focused regression.
- 2026-10-26 03:15 UTC - The focused `build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` build completed successfully in 213.8 seconds and both registered CTest executables returned success. Direct execution showed the new bounded-page case passed, while the opt-out regression failed because the initial patch omitted the text-segment `bind_table` call in contiguous-mapping mode. Restored those two binds and added explicit mapped-text round-trip assertions before rerunning validation.
- 2026-10-26 03:20 UTC - Snapshot independence and relation proof-premise round-trip checks passed 2/2; final `git diff --check` exited 0. The continuation is complete; this does not complete the PSM plan.

## Implementation Details

The field/relation fact tables now page their text arenas with their existing fixed and numeric segments. Paged views copy only the selected strings into shared view owners; mapped and resident views remain zero-copy. The spill code includes text bytes in the same chunked file write and page cache and includes those segments in aggregate page-backed telemetry. The focused one-page eviction test, opt-out mapping test, and snapshot/codec spot-check all pass.

## Problems and Resolutions

The first direct run exposed an attach-path regression: text tables were no longer bound in the opt-out contiguous-mapping branch, so aggregate `is_backed()` correctly remained false. Restored field/relation text binding for that branch and strengthened the regression to check all three relation strings plus field guard/hypothesis values. The second build and both direct cases pass.

## Validation

Validation:

- `git diff --check -- core/contracts/class_recovery.cppm services/class-recovery/src/semantic_query_index_spill.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/src/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md tasks/2026-10-26_03-04-43_psm_field_relation_text_paging.md` passed after all changes with exit code 0. Git emitted only its LF-to-CRLF working-copy notices.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` was run twice. The first run completed successfully in 213.8 seconds and the second in 197.0 seconds; both runs built the changed modules and passed the two registered Class Recovery CTest executables.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` was run twice. First run: 1/2 passed in 0.3 seconds; the mapping opt-out case exposed the missing text bind. Second run: 2/2 passed in 1.6 seconds after the fix.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent:ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively` passed 2/2 in 0.4 seconds wall time (89 ms test-reported time).
- The complete repository test suite and 200,000-function resource benchmark were not run; this change is a focused storage/view contract continuation and does not close those broader PSM gates.

## Performance and Process Reflection

Task start: 2026-10-26 03:04:43 UTC. At 03:20 UTC, elapsed wall time is about 15 minutes 40 seconds. Investigation and edits took roughly 8 minutes 45 seconds; two focused module builds consumed 410.8 seconds total because changes to the exported Core contract triggered downstream C++ module rebuilds. Direct tests took about 2.3 seconds total; 0.3 seconds were spent on the failed first run and its diagnosis. No agent, worktree, rebase, blocked file, or duplicated implementation work was involved. A future continuation should separate exported row-contract edits from independent service work where possible, but still retain the exact eviction test because it caught a real missing mapping bind.

## Final Outcome

This continuation is complete: field/relation guard and hypothesis text, plus relation environment-contract text, use the existing bounded page-file/LRU path when their family option is enabled. Selected page-backed strings remain valid through eviction; opt-out contiguous mapping preserves the same values. Aggregate backing checks, bounded telemetry, docs, plan history, and focused regressions were updated. Snapshot format is unchanged. Whole-model P10 residency, complete snapshot/failure validation, graph-body eviction equivalence, and 200,000-function measurements remain required for the overall PSM goal.
