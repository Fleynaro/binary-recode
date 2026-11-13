# P10 Semantic-Tag Text Paging

## Task Statement

Continue P10 by evaluating and, if compatible with current contracts, moving semantic-tag label text into the existing bounded semantic fact-page cache under the existing semantic-tag family policy. Preserve interned-name deduplication, checked lookup, page-backed view lifetime, mapped-storage opt-out behavior, copy-on-write, and snapshot compatibility. Add focused eviction and opt-out coverage, update module documentation and the design log, and run targeted VERIFY tests. This is one storage increment and does not complete P10 or the overall Program Semantic Model goal.

## Execution Timeline

- 2026-10-27 01:00:55 UTC: Created this report and inspected semantic-tag contract, spill path, tests, and documentation.
- 2026-10-27 01:03 UTC (approx.): Added page-backed owning label views and checked page-based interning to `SemanticTagAssignmentTable`.
- 2026-10-27 01:05 UTC (approx.): Extended spill offsets, file-copy staging, view creation/attachment, family accounting, structured logging, and the eviction/COW/opt-out test.
- 2026-10-27 01:07 UTC (approx.): Updated the compact-spill test and Core, service, test, and design-log documentation.
- 2026-10-27 01:11–01:17 UTC (approx.): Ran VERIFY and the full spill-test group. Corrected an OpenTelemetry span-capture capacity regression found by the first full-group run, then repeated the focused build and entire spill group.
- 2026-10-27 01:17 UTC: Final verification passed: focused CTest 2/2, direct spill suite 15/15, and `git diff --check` passed.
- 2026-10-27 01:18 UTC: Committed the validated paging increment as a checkpoint before continuing the larger plan.

## Implementation Details

- Updated [class_recovery.cppm](../core/contracts/class_recovery.cppm): `SemanticTagAssignmentView` can own the selected label copied from evictable text pages. `view()` uses checked page reads when the text segment is paged; intern deduplication also compares page-backed labels through checked reads and rejects mismatched byte lengths before reading text. Contiguous/mapped views remain zero-copy.
- Updated [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm): the existing `page_back_semantic_tag_assignments` policy now covers the tag UTF-8 arena in addition to assignment and dictionary rows. The text segment receives its own page-file offset, copy stage, page view, attachment, byte accounting, and structured-log fields. The span's bounded additional-family summary reports `semantic_tags` only when every populated segment is page-backed.
- Updated [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm): the existing compact-spill test now expects paged tag text and an owning view. `SemanticTagTextPagesSurviveEvictionAndCanBeDisabled` checks 16-byte labels/pages with a one-page cache, eviction-safe views, label deduplication across contexts, exact backed bytes, copy-on-write, independent mapped opt-out, and the span family summary.
- Updated [Core contracts README](../core/contracts/README.md), [Class Recovery source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [Program Semantic Model design log](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first complete spill-test run passed 14/15 cases. Adding two detailed tag-text attributes to the span displaced existing authoritative points-to counts from the fixed-size test capture. Moving only one count earlier exposed the adjacent points-to fact-count attribute on the next run. The final implementation keeps exact tag-text backing/byte details in the structured spill log and uses the already reserved `semantic_tags` family summary in the span; the existing points-to attributes retain their original behavior and position. The focused rerun and complete spill group then passed.
- One of the failing-run outputs included an OpenTelemetry SDK `otlp_http_client` warning. The final focused and full spill runs passed; no code failure was attributed to that warning.
- A documentation patch did not match an existing wrapped paragraph on its first attempt. The README changes were applied with narrower contexts; no implementation changes were lost.
- `git diff --check` passed. Git emitted only its normal LF-to-CRLF working-copy notices.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.SemanticTagTextPagesSurviveEvictionAndCanBeDisabled:ClassRecoveryQueryIndexSpillTest.CfgEdgesTagsAndObservedLayoutsUseCompactRowsAndSharedSpill:ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent --snapshot-mode=VERIFY` — build completed and CTest passed 2/2 registered entries.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — first run passed 14/15; the remaining failure was the span-capture displacement described above.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.SemanticTagTextPagesSurviveEvictionAndCanBeDisabled --snapshot-mode=VERIFY` — first retry failed CTest 1/2 because the points-to fact count was still displaced; after moving detailed tag text from span keys to structured logging, the same filtered VERIFY command passed CTest 2/2.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — final run passed all 15/15 cases in 0.404 seconds, including the existing snapshot-reload test.
- `git diff --check` — passed.
- The full Class Recovery suite was not run; validation focused on the changed table contract, shared spill family, existing cross-family telemetry test, and snapshot-reload regression.

## Performance and Process Reflection

- Wall-clock duration from report creation through checkpointing: approximately 17 minutes 28 seconds (01:00:55–01:18:23 UTC).
- Time allocation estimate: about 6 minutes for inspection, implementation, documentation, and review; about 10 minutes 40 seconds waiting for three `build.bat` invocations and dependent module recompilation. Exact per-build start/end durations were not separately recorded. Each direct spill test took under 1.3 seconds.
- Validation command counts: three `build.bat` VERIFY runs (two passed, one telemetry-capture assertion failed); two direct spill-suite runs (first 14/15, final 15/15); one final `git diff --check`.
- The Core contract change triggered broad C++ module dependency rebuilds even though the focused tests were fast. The failed telemetry checks cost roughly two rebuild cycles; preserving the existing bounded span key set and putting high-cardinality detail in the structured log avoided another iteration. There were no agent/worktree conflicts, rebases, dependency downloads, or duplicated implementation work.
- A similar change can be faster by checking span-capture headroom before adding keys and by running the focused test first, then the full shared-spill family once telemetry key choices are settled.

## Final Outcome

Semantic-tag label text now uses the bounded page cache under the existing family policy. Page-backed views retain only their selected label; interning, opt-out, copy-on-write, exact payload accounting, and snapshot compatibility are covered by passing focused tests. Detailed text bytes remain in structured logs, while the span reports the family summary without displacing existing bounded-capture attributes. This increment is committed as a checkpoint. Object-group and virtual-table residual text, whole-build residency, the full P10/P12 gates, and the overall Program Semantic Model objective remain open.
