# P10 Bounded Working-Set Follow-up

## Task Statement

Continue the full Program Semantic Model implementation by advancing the open P10 requirement for compact persistence and graph eviction. Audit the current spill architecture, identify one concrete remaining source of model-owned memory-mapped working-set growth, and implement a bounded improvement with focused regression coverage. Keep canonical facts and provenance exact, preserve snapshot compatibility, update module documentation and the design log, and validate the change with the narrowest relevant build and tests. This is an incremental step; P10 and the complete Program Semantic Model goal remain open until all plan gates pass.

## Execution Timeline

- 2026-10-27 02:05:52 UTC: Created this report before beginning the P10 follow-up audit.
- 2026-10-27 02:05-02:06 UTC: Confirmed the target worktree is clean and reviewed the open P10 gate, current spill options, and documentation of page-backed fact families.
- 2026-10-27 02:06-02:12 UTC: Found that the 17 derived occurrence/context/identity query-posting tables still spill to the OS-managed primary mapping, even though their canonical fact rows use the bounded page cache. Began moving the postings into that cache and changed range selection to indexed binary search plus lazy page-safe views.
- 2026-10-27 02:12-02:13 UTC: First focused build failed because two telemetry attributes were inserted before the variables they referenced. Moved the duplicate attributes to the final telemetry block; no test executable ran during the failed build.
- 2026-10-27 02:13-02:17 UTC: The service and first storage-equivalence filter compiled and passed. Added a direct regression covering every one of the 17 posting families, then rebuilt and passed the three-test filter plus a direct GoogleTest run.
- 2026-10-27 02:17-02:23 UTC: Updated service/test documentation and the P10 design log. Rechecked diff formatting and confirmed the diff contained only modifications to existing files plus this task report; no rename was present. Recorded that P10 remains open because opt-out primary mappings and whole-build residency are still unbounded by the page cache.
- 2026-10-27 02:23 UTC: Committed the validated increment as `9744f6ad` (`Bound derived semantic postings with page cache`); verified the worktree is clean.

## Implementation Details

- The current implementation already page-backs many canonical fixed-layout facts, text arenas, contexts, and proof-related rows through `SemanticRowTable` and a shared model/process page cache.
- Added `page_back_query_postings` (enabled by default) to move all 17 derived occurrence/context/owner/stable-identity posting tables into the existing fact-page store. Each table now retains a typed `SemanticPagedRowView`; the one-page provider and process-wide cache bounds apply without pinning frames in query results.
- Replaced forward-range lower/upper bound scans with indexed binary search over checked row reads. Query results use `SemanticRowRangeView`, which copies one row while iterating and does not expose an evictable page reference. The search remains logarithmic in posting count, while actual file-page faults are bounded by the existing cache policy.
- Added separate span/log fields for whether all nonempty postings are paged and how many posting bytes they cover. The explicit option can preserve the older primary-mapping behavior for callers measuring/using opt-out storage.
- Added `ClassRecoveryQueryIndexSpillTest.DerivedQueryPostingsUseBoundedSharedPages`, which forces all 17 posting tables through a one-frame cache, reads every row after intervening evictions, verifies values and cache limits, and checks temporary-file cleanup. Extended the existing public-query/storage-equivalence regression to check page evictions, public query parity, telemetry, and snapshot rebuild.
- Updated [service README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), and [P10 design log](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- Relevant implementations: [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm), [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), and [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm).
- Relevant design: [Program Semantic Model design](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The design log and README describe several successive spill migrations, so the first task was to verify current code paths before choosing a change. That audit also distinguished the unrelated SQLite quota ledger from this in-memory semantic index and its page-backed spill store.
- The first build caught a telemetry-ordering mistake: the new query-posting attributes were temporarily written before their derived status/byte variables were declared. The compiler reported three undeclared identifiers. The duplicate early writes were removed; the initialized placeholder remains near span start, and the final values are written after calculation.
- A full module-interface change rebuilt dependent test modules, taking about 3.4 minutes across the two successful build invocations. The wrapper correctly ran the filtered test executable and its companion loader-identity target; the direct executable run confirmed the three requested GoogleTests actually ran.

## Validation

- `git status --short` was clean at task start.
- `git diff --check` — passed on all three build attempts; Git emitted only its existing LF-to-CRLF working-copy notices.
- `services/class-recovery/build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.MovesSortedPostingsToTemporaryBackingAndPreservesReadSemantics:ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent --snapshot-mode=VERIFY` — first run failed in compilation with the telemetry declaration-order errors above, then passed after correction (CTest 2/2, 0.25 seconds).
- `services/class-recovery/build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.MovesSortedPostingsToTemporaryBackingAndPreservesReadSemantics:ClassRecoveryQueryIndexSpillTest.DerivedQueryPostingsUseBoundedSharedPages:ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent --snapshot-mode=VERIFY` — passed (CTest 2/2, 0.16 seconds).
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.MovesSortedPostingsToTemporaryBackingAndPreservesReadSemantics:ClassRecoveryQueryIndexSpillTest.DerivedQueryPostingsUseBoundedSharedPages:ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent` — passed 3/3 GoogleTests in 0.057 seconds.
- The successful CTest commands ran the focused Class Recovery executable plus the loader-identity executable; no full Class Recovery suite or scale workload was repeated because this is a narrow storage-path change.

## Performance and Process Reflection

- Total wall-clock time: about 17 minutes 43 seconds (02:05:52-02:23:35 UTC at the final report update).
- Editing/investigation/documentation took approximately 10 minutes 45 seconds. The three build-wrapper attempts consumed approximately 6 minutes 27 seconds in wall time; two successful CTest runs took 0.25 and 0.16 seconds. The direct GoogleTest run took 0.057 seconds.
- The focused `--snapshot-mode=VERIFY` build was chosen because the change is in spill backing and query-index rebuild; a full suite was not repeated. The first attempt was a code compilation failure, not an environment failure. No retries were needed after moving the telemetry attributes.
- CMake rebuilt 85 actions on the first attempt (which stopped at the compile failure), 42 actions on the first successful attempt, and 22 actions on the final test-only attempt. Most delay came from module dependency invalidation; no parallel-agent/worktree conflicts occurred.
- A future similar change would be faster if spill policy, query result view type, telemetry, and the all-family test were patched together before the first build. The 16-byte cache fixture gave fast focused feedback once its dependent modules were built.

## Final Outcome

- This increment moves default derived query postings off the primary mapping into the existing bounded page cache, with logarithmic indexed lookup, lazy result views, telemetry, and focused passing tests.
- P10 remains incomplete: opt-out families can still remain in the OS-managed mapping; graph-body residency, cross-stage/build staging, durable compact generation, source-body eviction equivalence, and representative 200,000-function RAM/disk/throughput checks remain open. The full Program Semantic Model objective is not complete.
- Commit: `9744f6ad`.
