# P10 Continuation: Page-Back Another Canonical Fact Family

## Task Statement

Continue the active Program Semantic Model implementation in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Inspect the remaining compact fact families and choose the next family whose fixed rows can use the existing bounded page store without changing semantic identity, query results, context qualification, or provenance. Add opt-in shared-page backing, checked reads at consumers, focused spill/query/snapshot tests, telemetry, and synchronized English documentation. Keep P10 and the overall goal open while other fact families or resource gates remain incomplete.

## Execution Timeline

- 2026-10-24 10:15:53 UTC: Created this report before inspecting the current P10 checklist and fact-table consumers.
- 2026-10-24 10:16-10:19 UTC (approx.): Audited `SemanticEscapeFact` row ownership, spill slots, direct indexed consumers, existing page-backed fact tests, and the stack-escape integration fixture. Confirmed that an initial partial edit declared the option and accounting, but had not yet connected escape rows to page-file copying or checked service reads.
- 2026-10-24 10:19 UTC (approx.): Completed aligned shared-page-file copying, sealing, typed view creation, attachment, telemetry, and checked row reads in query-index rebuild, node views, group views, and escape queries. Added low-level and real Global DFG stack-escape coverage and synchronized docs.
- 2026-10-24 10:19 UTC: First build invocation failed immediately because `build.bat` was run from `services/class-recovery`, where no wrapper exists. Reran the same focused command from the repository root.
- 2026-10-24 10:24 UTC: The first focused build/test passed. An additional assertion experiment then showed that region-filtered and occurrence-filtered queries intentionally select different escape rows; a group-view assertion also selected a group without the target escape row. Replaced these assumptions with an exact predicate in the full-table query check.
- 2026-10-24 10:26 UTC: Rebuilt and reran the focused CTest target; it passed. A direct GoogleTest run confirmed both selected cases, and final scoped `git diff --check` passed.
- 2026-10-24 10:29 UTC: Finalized this report. Total wall-clock duration was about 13 minutes 7 seconds.

## Implementation Details

- Added `page_back_escape_facts` to [`semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm). `SemanticEscapeFact` rows now occupy an aligned interval in the same temporary fact-page file as the other opted-in canonical facts and share the existing per-model and process-wide page cache. Copies remain chunked and cancellable; the file is sealed before checked row views attach. Empty and nonpaged tables keep the existing behavior.
- Changed all direct indexed service reads of escape rows to `SemanticRowTable::read`, forwarding page-store failures through the operation span and result. Query-index reconstruction reports a diagnostic if an escape row cannot be read. Range iteration used by immutable codec/hash paths remains supported by the row-table contract.
- Added the option to the low-level spill regression, which checks exact row equality, same-cache statistics, and the bounded-page telemetry flag. The stack-escape integration test forces zero resident threshold and a 16-byte cache, verifies the global-storage escape query, reloads a snapshot with the same storage policy, and checks query equality.
- Updated [`core/contracts/README.md`](../core/contracts/README.md), [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md), [`services/class-recovery/README.md`](../services/class-recovery/README.md), and the P10 implementation log in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The interrupted initial edit had introduced option and metric declarations without connecting all physical spill stages or direct consumers. Auditing every `escape_facts[index]` use exposed the gap; the implementation now uses the page copy/view lifecycle and checked reads consistently.
- The first build command failed because it was launched from the feature directory, which has no local `build.bat`. No build work was lost. The root `build.bat class_recovery` wrapper was then used as required.
- A temporary test extension failed because it compared occurrence-filtered and region-filtered result sets as if they had identical scope and assumed an unrelated target object-group projection would include the escape evidence. Query behavior was correct: occurrence filtering includes facts touching either the pointer or boundary, while region filtering selects only that region; group projections collect facts attached to that group's occurrences and region. The test now checks the intended exact fact in the full-table scan and keeps the stable occurrence-filtered check.
- The page store remains opt-in and continues to rely on OS-backed file mapping; this increment does not create a hard RSS bound.

## Validation

- Failed invocation, about 0.5 seconds: from `services/class-recovery`, `build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct`; PowerShell could not find a module-local wrapper. This was an invocation-location error, not a code failure.
- Passed focused build and CTest, about 4 minutes 2 seconds: from repository root, `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct`. Build completed and CTest target `class_recovery_tests` passed 1/1.
- Passed direct filtered GoogleTest, 0.71 seconds wall time: `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct`. Both selected tests passed (24 ms and 173 ms).
- Passed scoped whitespace validation, 0.70 seconds: `git diff --check -- core/contracts/class_recovery.cppm core/contracts/README.md services/class-recovery/src/semantic_query_index_spill.cppm services/class-recovery/src/class_recovery_service.cppm services/class-recovery/src/README.md services/class-recovery/README.md services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/tests/class_recovery_lifetime_integration_tests.cppm todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md tasks/2026-10-24_10-15-53_p10_next_fact_family_pages.md`. Exit code 0; Git printed only standard LF-to-CRLF working-copy notices.
- Failed intermediate focused build/test, 27.6 seconds: the temporary assertions described in Problems and Resolutions encoded incorrect test expectations; compilation succeeded and the failure was isolated to those assertions.
- Passed final focused build and CTest, 19.1 seconds: the root-wrapper command used above passed target `class_recovery_tests` 1/1 after correcting the expectations.
- Passed final direct filtered GoogleTest, 0.73 seconds wall time: `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct`. Both selected tests passed (25 ms and 156 ms).
- Scoped whitespace validation passed twice; final run was 0.70 seconds. Exit code 0; Git printed only standard LF-to-CRLF working-copy notices.
- The broader Class Recovery suite was not run: this is a focused storage migration increment, and the filtered build covered changed contracts, service code, and both relevant regression layers.

## Performance and Process Reflection

- Total wall-clock duration: approximately 13 minutes 7 seconds (10:15:53-10:29:00 UTC).
- Time estimates: investigation about 2 minutes 30 seconds; editing and documentation about 4 minutes; build waiting about 4 minutes 49 seconds total; focused test execution and whitespace checks under 2 seconds combined. These are estimates from command outputs and timeline markers, not profiler measurements.
- The wrapper was invoked four times: one immediate wrong-directory failure, one successful focused build/test, one intermediate assertion failure, and one final passing focused build/test. Direct filtered GoogleTest and scoped `git diff --check` were each run twice. The first incremental build recompiled many module units and dominated task time; later edits rebuilt one integration module quickly. Both selected tests together took under 0.2 seconds in the final direct run.
- No parallel agents, worktree conflicts, rebase, or duplicated implementation work occurred. The avoidable delays were the initial wrapper path mistake and the extra test run needed to correct assumptions about query scopes. A root-first wrapper invocation and documenting the two distinct filter semantics before adding assertions would have reduced retries. A narrow compile and two focused regressions were appropriate because broader P10 limits remain open and this change is confined to one fixed-layout family.

## Final Outcome

Implemented opt-in shared-page backing for canonical escape facts, checked reads across direct consumers, telemetry, low-level spill coverage, and snapshot-backed stack-escape integration coverage. Focused build and both selected tests pass. The implementation remains one incremental P10 step: other fact/context/proof tables, a strict whole-model page/RSS budget, source-body-eviction equivalence, and measured 200,000-function resource gates remain unfinished. No commit was created.
