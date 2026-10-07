# Hypothesis Producer Replacement Lifecycle

## Task Statement

Continue the active objective of completing the full hypothesis-system integration plan in `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`. Use `HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md` to identify unfinished work, implement the original intent documented in `IDEA.md`, and add and run the required regression tests from `HYPOTHESIS_SYSTEM_TEST_PLAN.md`. This checkpoint advances the producer publication and support-loss lifecycle without narrowing the overall objective; the goal must remain active until the planned system and required validation are complete.

## Execution Timeline

- **2026-10-07 10:50:49 UTC** — Began this checkpoint and created the report before inspection.
- Reviewed integration-plan §14, progress checkpoints 41–42, test-plan INC-05/07, producer event/reducer code, and the complete-aggregate support-loss path. Found that the producer reducer retired omitted activations internally, while the aggregate invalidator only discovered ordinary withdrawal events.
- Added a pinned-query method for active output pairs from the latest producer/scope publication, implemented it in the registry read view and projection adapter, and bridged omitted tags into the existing support-loss path from `ProjectSession`.
- Extended the transitive owner-loss project fixture to use real producer-set events and verify alternate-support preservation, final-support loss, same-commit aggregate withdrawal, query-index state, and replay.
- Updated integration-plan §14, test-plan INC-05/07, progress report checkpoint 43, the hypothesis test ledger, and runtime module/test documentation.
- Inspected the next §14 gap. The current analyzer result contract contains generic mutation commands but no completed producer-set result; the coordinator separately combines scheduler commands with legacy adapter event drafts. This scheduler/completion integration remains follow-up work.

## Implementation Details

- Added `IHypothesisQuery::producer_publication_activations` in [`project_query.cppm`](../core/contracts/project_query.cppm). A pinned caller can now retrieve active derivation/tag pairs from one exact producer and scope.
- Implemented the query from the registry's latest completed set in [`hypothesis_store.cppm`](../runtime/hypotheses/hypothesis_store.cppm), then exposed it through the immutable projection query in [`software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm).
- In [`project_session.cppm`](../runtime/project/project_session.cppm), each replacement event is applied before synthetic ordinary withdrawal records are added for omitted active tags. This ordering preserves the reducer's retained-tag/churn validation. The existing bounded owner/premise closure and staged projection preview then recognize support loss and withdraw stale complete-aggregate activations in the same commit. A bounded span attribute and structured info log record omitted-output counts.
- Updated [`project_tests.cppm`](../runtime/project/tests/project_tests.cppm): the transitive root → required-owner observation → field premise → complete aggregate regression now removes support through actual publication-set replacements. It checks that one remaining producer keeps the aggregate current and that removing the last output withdraws the aggregate in the same commit and after reopen.
- Updated [`HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [`HYPOTHESIS_SYSTEM_TEST_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md), [`HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), [`HYPOTHESIS_TEST_LEDGER.md`](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and runtime README files to record the behavior, evidence, and remaining gaps.

## Problems and Resolutions

- The first project build after adding the event variant failed in an older test visitor that treated every unknown variant as a support withdrawal. Added an explicit producer-publication branch; the focused test then passed.
- The first support-loss bridge placed synthetic withdrawals before the publication-set event. The store consequently saw the old tag as already withdrawn and accepted a changed tag for a still-retained derivation. The same test run also showed the lifecycle fixture still seeded its primary output with a raw activation, so it did not exercise producer ownership. Moved the synthetic withdrawal records after the set reducer and changed both root proofs in the fixture to producer-set events. The regression group then passed.
- `tidy.bat core --check` exits unsuccessfully because clang-tidy cannot resolve existing MSVC `.ifc` imports, including `recode.core.struct_field` and `recode.core.type_aggregate`. The focused MSVC project build compiles the modified core query contract successfully; the tidy limitation is tooling-related and does not identify a source diagnostic.
- One exploratory PowerShell command piped to Unix `tail`, which is unavailable in this shell. Repeated the lookup with `Select-Object -Last`; no source change was involved.

## Validation

- `build.bat core --test --gtest_filter=CoreEventTest.ProducerPublicationSetRoundTripsCanonicalOutputAndRejectsDuplicates` — passed (1 CTest entry; 21.77 seconds).
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.ProducerPublicationSetReplacementIsScopedAndReplayable` — first run failed to compile because of the old test visitor (about 40.8 seconds); after the visitor update, passed (1 CTest entry; 23.16 seconds).
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.ProducerPublicationSetReplacementIsScopedAndReplayable:ProjectRuntimeTest.HypothesisPublicationPinsAndReplaysAcrossReopen:ProjectRuntimeTest.CandidatePublisherPreservesOverlappingBodiesAndIndependentSupport:ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss` — passed (1 CTest entry; about 45.2 seconds).
- The first lifecycle-bridge run of the focused three-test group failed tag-churn and final aggregate-loss assertions (about 47.3 seconds). After the ordering and fixture fixes, the group passed (3 GoogleTest cases; 0.78 seconds test time; about 30.6 seconds total build command). A final rerun after adding direct pinned-query assertions also passed (3 cases; 0.75 seconds test time, 0.87 seconds CTest time; about 30.2 seconds total command).
- Formatting passed: `format.bat runtime` ran 3 times (206 files; 9.80, 11.26, and 10.96 seconds); `format.bat core` ran twice (197 files; 7.12 and 7.05 seconds).
- `tidy.bat runtime --check` ran twice and passed (7.17 and 7.81 seconds); each run analyzed two compatible translation units and skipped 204 MSVC module consumers. `tidy.bat core --check` ran twice and failed for the MSVC module-import tooling limitation (6.78 and 7.28 seconds).
- `git diff --check` passed twice; the final run took 0.10 seconds. Git emitted only the repository's LF-to-CRLF normalization warnings.
- No full-project build was run. Focused project coverage was chosen because the changes are confined to the core query contract, runtime registry/projection/session, and project lifecycle tests; broad validation remains required at the end of the full integration goal.

## Performance and Process Reflection

- Elapsed wall-clock time from the report's UTC start to the final review was approximately **36 minutes**. Based on command timings and the work timeline, investigation took approximately **14 minutes**, editing and documentation approximately **11 minutes**, builds/tests/format/tidy approximately **6 minutes**, and command startup, output review, and report work approximately **5 minutes**. These phase estimates are approximate; command durations above are measured from tool results.
- Seven focused build/test commands were run: one core test command and six project commands. Two failed: one compile failure from the stale visitor and one behavioral failure from withdrawal ordering/fixture setup. The failures directly exposed missing variant handling and the replacement lifecycle ordering constraint; both were fixed and the affected checks were rerun.
- Runtime formatting ran three times and core formatting twice. The third formatting pass followed the last code/test edits; later changes were documentation/report text and one test-comment correction. Runtime tidy ran twice and passed; core tidy ran twice but remains blocked by clang-tidy's MSVC module support. The focused builds provide compiler validation for the modified C++ modules.
- `build.bat project` repeatedly reconfigured vcpkg/CMake and regenerated many dyndep files because the core query contract changed. This overhead was accepted to validate dependent module consumers; no full-project build was repeated.
- No parallel agents, worktrees, rebases, or file conflicts occurred. A faster follow-up would add targeted build targets for the core query contract and project session, and improve clang-tidy support for MSVC module interfaces.

## Final Outcome

This checkpoint completes the durable producer-set → support-loss → complete-aggregate invalidation bridge and its focused regression coverage. It does **not** complete the full hypothesis-system integration goal. Analyzer completion/failure/cancellation gates, scheduler output contracts and WorkKey/coalescing/backpressure, relevant partition read-set validation and retries, producer-set emission from completed analysis runs, durable lookup indexes, broader lifecycle replacement coverage, remaining LAYOUT/F01–F28 cases, and final full-plan validation remain open. The overall goal remains active.
