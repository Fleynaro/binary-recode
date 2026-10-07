# Hypothesis Support-Loss Lifecycle Follow-up

## Task Statement

Continue the active objective of completing `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`, using `HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md` to identify unfinished work, preserving the intent in `IDEA.md`, and implementing the required regression coverage in `HYPOTHESIS_SYSTEM_TEST_PLAN.md`. Reinspect the current worktree and plans, choose the next concrete lifecycle gap, implement it with focused tests, and keep the overall goal active until the full planned system is complete.

## Execution Timeline

- **2026-10-07 10:14:24 UTC** - Started this checkpoint and created the execution report before inspecting the repository state.
- **10:14–10:17 UTC** - Rechecked the active goal, both worktree statuses, checkpoint 39, the LAYOUT-03/test-plan gaps, and the existing project event path. Chose direct StructField support loss as the next bounded lifecycle case.
- **10:17–10:18 UTC** - Added a pinned query operation that resolves an activation tag to its immutable recipe, added a copy-on-write projection preview, and wired project publication to compare affected complete-layout membership before append.
- **10:18 UTC** - Added `ProjectRuntimeTest.CompleteAggregateWithdrawsOnlyAfterFieldLosesLastSupport`, covering independent support preservation, final support loss, same-commit aggregate withdrawal, and close/reopen replay.
- **10:18–10:19 UTC** - Formatted core/runtime and ran the first focused project build/test. The affected graph rebuilt because the shared C++ module query contract changed; the new regression passed.
- **10:19–10:23 UTC** - Ran the three-case lifecycle filter, clang-tidy checks, reviewed validation output, and updated the integration plan, test plan, ledger, progress report, module READMEs, and this execution report.
- **10:24–10:27 UTC** - Extended invalidation to exact SameType route loss using the existing premise-to-dependent index; added a cross-subject route-loss/replay regression; reran formatting, the four-case lifecycle filter, runtime clang-tidy, and whitespace checks; updated the plan and checkpoint documentation.
- **10:28–10:30 UTC** - Reviewed and added comments for the new lifecycle decisions, ran the final runtime formatter and backend whitespace check, and completed the execution report.

## Implementation Details

The pinned [`IHypothesisQuery`](../core/contracts/project_query.cppm) contract now resolves a durable `SupportActivationId` to its registered immutable recipe. The registry's direct lookup uses its existing activation-to-derivation index, and the copy-on-write snapshot forwards the result without scanning unrelated recipes.

[`SoftwareModelProjection`](../runtime/projections/software_model_projection.cppm) can now build an isolated query from a clone of the current hypothesis registry plus an ordered typed event batch. The preview runs the same registry validation and grounded-support rules as replay but never changes the project projection or event log. It has a bounded OTel span with the batch count and a staged/rejected result.

Before a direct StructField or SameType support withdrawal is committed, [`ProjectSession`](../runtime/project/project_session.cppm) resolves the activation tag to its recipe and identifies complete aggregate candidates affected by the exact field ID or relation premise. For route loss it uses the existing premise-to-dependent index rather than scanning unrelated propositions. The project previews the event batch and compares the resulting enumeration fingerprint. If alternate evidence leaves the field set unchanged, aggregate support stays active. If the final field or exact route support disappears, the membership token changes and the project appends withdrawals for every active support recipe of the affected complete aggregate in that same event commit. If the bounded preview cannot verify membership, publication fails before append. The regressions in [`project_tests.cppm`](../runtime/project/tests/project_tests.cppm) check alternate field support, final field and route support loss, and replay after reopen.

Updated [`HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [`HYPOTHESIS_SYSTEM_TEST_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md), [`HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), [`HYPOTHESIS_TEST_LEDGER.md`](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the runtime projections/hypotheses READMEs. This checkpoint covers direct field and exact SameType route support loss; transitive graph-owner loss, producer replacement across all assertion kinds, scheduled refresh, and the remaining layout plan are still open.

## Problems and Resolutions

- The first formatter invocation used `C:\RE\re\NEW` because the repository instructions describe the C++ project under `NEW`, but that directory is absent in this checkout. Both commands failed before process creation with an invalid-directory error. Inspected the repository root and reran `format.bat core` and `format.bat runtime` from `C:\RE\re`; both passed.
- `tidy.bat core --check` exited 1 after 8.37 seconds. The wrapper skipped MSVC module consumers and clang-tidy failed on the two production core translation units because its configuration cannot resolve the MSVC `.ifc` imports. This is the known tool limitation recorded in earlier checkpoints; the C++ build succeeded. `tidy.bat runtime --check` passed after analyzing two compatible translation units and skipping 204 module consumers.
- Two long documentation patches initially failed to match exact paragraphs after the checkpoint text had changed. Re-read the current lines and applied smaller context-specific edits; no document content was lost.
- No implementation or test failures occurred. No parallel-agent/worktree conflicts or duplicated edits occurred; pre-existing uncommitted changes in both repositories were preserved.

## Validation

- `format.bat core` — passed once; 197 files processed, 7.88 seconds. `format.bat runtime` — passed three times; 206 files processed each time, in 11.34, 9.83, and 10.32 seconds. Two earlier invocations from the nonexistent `NEW` directory failed before process creation and were rerun from the actual repository root.
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateWithdrawsOnlyAfterFieldLosesLastSupport` — passed, 1/1 selected CTest entry, GoogleTest 0.43 seconds and CTest 0.61 seconds. The first build took about 50.8 seconds because it regenerated C++ module dependencies after the shared query contract changed.
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateWithdrawsOnlyAfterFieldLosesLastSupport:ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears:ProjectRuntimeTest.CompleteAggregateInvalidationTracksNewTypeReachability` — passed, 3 selected GoogleTests in 1/1 CTest entry, GoogleTest 0.96 seconds and CTest 1.07 seconds; command duration 9.34 seconds including configuration.
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateWithdrawsOnlyAfterFieldLosesLastSupport:ProjectRuntimeTest.CompleteAggregateWithdrawsWhenSameTypeRouteLosesSupport:ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears:ProjectRuntimeTest.CompleteAggregateInvalidationTracksNewTypeReachability` — passed, all four selected GoogleTests in 1/1 CTest entry, GoogleTest 1.10 seconds and CTest 1.26 seconds; command duration about 33.8 seconds including project-module rebuild. This is the final focused run.
- `tidy.bat runtime --check` — passed twice (8.65 and 9.50 seconds); each run analyzed two compatible translation units and skipped 204 module consumers. `tidy.bat core --check` — failed once in 8.37 seconds due to clang-tidy/MSVC `.ifc` incompatibility described above.
- `git diff --check` — passed on four runs, including the final post-documentation/report check; Git printed only existing LF-to-CRLF normalization warnings.
- No full `build.bat all`, full backend test suite, frontend test suite, live RPC-agent/Grafana session, or manual extension run was performed. The focused scope changed the core/runtime lifecycle only; broad validation remains a final-plan gate.

## Performance and Process Reflection

Elapsed wall-clock time was about 15 minutes 52 seconds from the report timestamp (10:14:24 UTC) to the final check (10:30:16 UTC). Approximate effort allocation: 3 minutes investigation; 4 minutes editing and documentation; about 2 minutes build/test waiting; 37 seconds formatting; about 27 seconds tidy checks; the remainder was focused inspection and command overhead. The first focused build took about 50.8 seconds; the three-case build/test command took 9.34 seconds; the final four-case command took about 33.8 seconds. The field-only test passed once, the four-case lifecycle filter passed once, and the intermediate three-case filter passed once. The core tidy check ran once and failed for the documented tooling limitation; runtime tidy ran twice and passed. Core formatting ran once and runtime formatting three times, all passing. No full-project command was repeated or skipped after an attempted run; full validation was intentionally deferred because this is an intermediate checkpoint in a still-open goal.

The path mistake cost less than a second because the runner rejected the invalid work directory before starting. For future tasks, verify whether the checkout has `NEW/` before applying that path from the generic repository instructions. The broad C++ rebuild was useful because the change modifies a shared virtual query contract; further lifecycle iterations should keep using focused project filters and avoid repeating all module builds unless their contracts change.

## Final Outcome

Direct field and exact SameType route support loss now invalidate affected complete layouts atomically and durably, while alternate field evidence keeps the layout current. The two new regressions verify same-commit withdrawals and replay. The task plan, test plan, progress report, test ledger, and affected runtime READMEs now reflect the implementation and validation.

Remaining high-priority work includes transitive invalidation from graph/body owner loss, producer-wide replacement across all assertion kinds, automatic scheduling and refresh, selected-layout materialization/capability checks, vector-span support, LAYOUT-05 through LAYOUT-08, the other incomplete F01-F28 scenarios, and broad final backend/frontend validation. The overall active goal remains in progress.
