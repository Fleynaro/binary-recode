# P10 Abstract-Region Text Pages

## Task Statement

Continue the active Program Semantic Model implementation by moving abstract-region identity and address-space text into the existing bounded semantic fact-page cache. Preserve public owning facts, view lifetime across page eviction, dictionary lookup and interning, the explicit paging opt-out, snapshot compatibility, and existing memory/query semantics. Add focused regression coverage, update module and test documentation plus the P10 design log, and run the narrowest relevant VERIFY tests. This is an incremental P10 change; it does not complete the P10 gate or overall Program Semantic Model objective.

## Execution Timeline

- 2026-10-26 15:37:46 UTC: Created this report and began inspecting the abstract-region contract and spill path.
- 2026-10-26 15:38-15:45 UTC (estimated): Implemented page-backed text view ownership, dictionary reads, spill layout, page view attachment, telemetry log fields, and tests. Started the focused build.
- 2026-10-26 15:45 UTC (estimated): The user interrupted the active build while Ninja was compiling dependent Global DFG and Class Recovery modules. After continuation, the prior command handle was no longer available; inspected the worktree and confirmed the partial source changes remained.
- 2026-10-27 00:42 UTC (estimated): Reran the focused two-test command. The new opt-out test passed; the paged-text test exposed a missing chunk-copy step because the backing file segment had been planned and attached but not populated.
- 2026-10-27 00:43-00:48 UTC (estimated): Added the missing `copy_paged_fact()` call for abstract-region text. Added a zero-allocation label comparison for contiguous text so ordinary interning retains its prior behavior; then rebuilt the module dependency chain.
- 2026-10-27 00:49 UTC (estimated): All 13 spill tests passed through both the focused build/CTest command and a direct GoogleTest executable run.

## Implementation Details

- [core/contracts/class_recovery.cppm](../core/contracts/class_recovery.cppm): Added `SemanticAbstractRegionTextPayload`. When the shared arena is paged, `view()` copies only the selected stable identity and address-space label into view-owned storage; the view does not pin cache frames. Added checked page reads for text and dictionary descriptors. Address-space comparisons use direct views for contiguous text and checked ranges for paged text, avoiding transient string allocation on the ordinary path. Owning `get()` values and snapshot wire shape remain unchanged.
- [services/class-recovery/src/semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm): Extended the existing `page_back_abstract_regions` family policy to include the text segment. Added its fact-file range, chunked copy, typed page view, attachment error handling, family accounting, and structured log flag/byte fields. The existing option still selects mapped storage when disabled.
- [services/class-recovery/tests/class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm): Extended `CfgEdgesTagsAndObservedLayoutsUseCompactRowsAndSharedSpill` to check exact identity/label text, backed bytes, a one-page cache, eviction, held-view validity, and owning-value equality. Added `AbstractRegionTextPagingCanBeDisabled` to check the mapped opt-out and public values.
- Updated [services/class-recovery/src/README.md](../services/class-recovery/src/README.md), [services/class-recovery/tests/README.md](../services/class-recovery/tests/README.md), [core/contracts/README.md](../core/contracts/README.md), and [todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first build attempt was interrupted by the user before completion. The old session handle was unavailable after continuation, so I inspected the current checkout and reran the same focused command rather than assuming the build had completed.
- That rerun failed the new eviction-lifetime assertions: identity and address-space bytes were zeros. The spill planner, row writers, page-view creation, and attachment were present, but unlike the neighboring global-storage path the abstract-region branch had no chunked text copy. Added the missing copy at the assigned text offset; the opt-out case already passed.
- The existing vcpkg configure output listed `sqlite3` as an already-installed manifest package. This change adds no SQLite code, database behavior, or dependency.

## Validation

- `./build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.CfgEdgesTagsAndObservedLayoutsUseCompactRowsAndSharedSpill:ClassRecoveryQueryIndexSpillTest.AbstractRegionTextPagingCanBeDisabled --snapshot-mode=VERIFY` (before the missing-copy fix): failed in about 13 seconds; opt-out passed, while five expected text/value assertions failed because the spill file range was zero-filled.
- The same focused build command after the fix passed. Core and Class Recovery module dependencies rebuilt successfully; CTest passed both selected executable entries in 0.15 seconds.
- `./build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.* --snapshot-mode=VERIFY`: passed both CTest entries in 0.42 seconds. Ninja reported no work; the main test executable's selected suite took about 0.40 seconds.
- `./build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.*`: passed all 13 tests in the spill group in 0.455 seconds wall time (GoogleTest reported 0.335 seconds).
- `git diff --check`: passed with only the repository's LF-to-CRLF working-copy notices.
- The full Class Recovery and Global DFG suites were not rerun for this narrow storage-policy change. The previous checkpoint had passed full Class Recovery VERIFY and full Global DFG VERIFY; this increment's complete spill group covers the changed storage path, opt-out, page eviction, telemetry-family summary, copy-on-write and storage-independent query/snapshot regression paths. The overall scale and P10/P12 gates remain open.

## Performance and Process Reflection

Elapsed calendar span from report creation to final update is about 9 hours 13 minutes, including an overnight/user-interruption gap of approximately 8 hours 45 minutes. Active source inspection and editing took an estimated 25 minutes; focused build/test waits took about 6 minutes total, including the interrupted build attempt and the successful 133-second module rebuild. The failed focused rerun took about 13 seconds, and the final CTest group took 2.37 seconds at the wrapper level plus a 0.455-second direct executable confirmation. The first issue was detected by the narrow targeted test, so no broad suite was wasted. One more focused rebuild was necessary after fixing the omitted page copy. No agents, worktree conflicts, rebases, or duplicated work occurred. For analogous fact-family migrations, compare the entire implementation sequence—layout, write/copy, read-view creation, and attachment—against the closest complete family before rebuilding.

## Final Outcome

Abstract-region stable-identity and interned address-space text now use the same bounded page cache as their fixed rows and dictionary descriptors. Paged views own only selected strings and remain correct after eviction; the mapped opt-out and owning API/snapshot semantics remain intact. All 13 query-index spill tests pass. CFG-edge/tag/object-group/virtual-table and other remaining text arenas, whole-build residency, the representative 200,000-function density/resource gates, and remaining P10/P12 checks remain open. The overall Program Semantic Model objective remains active and incomplete.
