# Complete Union Freshness Follow-up

## Task Statement

Continue the active goal of completing the hypothesis-system integration plan in `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`. Use the progress report and test plan to identify the next open requirement, preserve the original intent in `todo/hyp-system/IDEA.md`, implement the requirement with regression tests, and update the integration plan, progress report, test plan, and hypothesis test ledger. Keep the overall goal active until the planned system is complete.

## Execution Timeline

- **2026-10-07 09:49:37 UTC** - Started the checkpoint and created this report before inspecting the project.
- **Approximately T+4m** - Compared the progress report, integration/test plans, existing complete-aggregate implementation, and current working tree. Confirmed complete candidates rejected union groups even though partial candidates already supported them.
- **Approximately T+7m** - Extended the core payload/rule contract, project publisher/currentness path, RPC request parser, and Hypothesis List action so complete groups remain caller-declared and bind to full-query membership.
- **Approximately T+11m** - Added project freshness assertions and a Webview regression. The first project build found a narrowing conversion in the new test helper; changed its width parameter to the payload's 32-bit type.
- **Approximately T+14m** - Added a positive complete-union production RPC case. Initial runs showed the full query contained more fields than the two visible `+0x50` alternatives; expanded the fixture request to group all exact same-offset members in the pinned evidence scope.
- **Approximately T+19m** - Confirmed the native complete candidate contains four fields, updated the currentness assertion and inspected the generated golden report before replacing the old baseline.
- **2026-10-07 10:13:58 UTC** - Final diff checks and report updates completed; total wall-clock duration was **24 minutes 21 seconds** at this checkpoint.

## Implementation Details

- [type_aggregate.cppm](../core/domain/type_aggregate.cppm) and [type_aggregate_validation.cpp](../core/domain/type_aggregate_validation.cpp) now permit explicit union groups in complete structure hypotheses. Complete union support recipes have distinct versioned rules bound to the enumeration fingerprint. Overlap rejection reports the involved offsets and widths.
- [project_session.cppm](../runtime/project/project_session.cppm) and [project_facade.cppm](../runtime/api/project_facade.cppm) accept caller-declared groups for complete claims. The project validates members against the full pinned query, retains full enumeration semantics, checks group members during currentness evaluation, and emits bounded union-group telemetry.
- [functions.cppm](../runtime/rpc/service/functions.cppm) accepts `unionMemberGroups` in either completeness mode while continuing to reject `fieldHypothesisIds` for complete requests. RPC diagnostics now describe the partial-selection rule without incorrectly applying it to complete requests.
- [HypothesisListViewer.tsx](../../re-vscode/webview/src/components/HypothesisListViewer.tsx) sends opted-in groups with complete requests and keeps the field subset out. [hypothesisListViewer.test.tsx](../../re-vscode/webview/tests/hypothesisListViewer.test.tsx) checks partial and complete requests, group counts, currentness messaging, and the absence of complete `fieldHypothesisIds`.
- [project_tests.cppm](../runtime/project/tests/project_tests.cppm) checks that a newly discovered alternative stales and withdraws an earlier complete grouped claim, that an old support activation cannot revive it, and that a refreshed complete claim includes the expanded group.
- [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm) verifies complete and partial behavior through the production JSON-RPC service. The complete query retains four fields: the two same-offset native alternatives plus two ordinary fields. The reviewed golden output is [explicit-union-rpc.md](../runtime/rpc/tests/reports/explicit-union-rpc.md).
- Updated [HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [HYPOTHESIS_SYSTEM_TEST_PLAN.md](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md), [HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), [HYPOTHESIS_TEST_LEDGER.md](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), [API.md](../runtime/rpc/API.md), and module/test README files.

## Problems and Resolutions

- The first status/inspection command used `C:\RE` instead of the backend checkout `C:\RE\re` and exited 1 after about 0.3 seconds. Re-ran all reads from the correct checkout.
- Two initial PowerShell documentation-edit scripts failed to parse because apostrophes were escaped using backslashes rather than doubled single quotes. They made no changes. A later replacement script applied its first nine checked replacements and then stopped when one final expected phrase did not match; inspected the current row and applied the remaining correction. No unrelated content was discarded.
- The first project build failed after about 38 seconds because a test helper passed `uint64_t` storage width into a `uint32_t` payload field. Updated the helper parameter type; the focused project test then passed.
- The first complete RPC attempt showed the complete field query contains overlapping evidence beyond the two `+0x50` rows. The next attempt collected eligible same-offset members from the complete function evidence scope; publication then succeeded with four total fields. Its test failed only because currentness was still asserted to have two fields and the reviewed golden expected the earlier partial-only output. Updated the count to four, inspected the generated Markdown difference, and intentionally updated the golden baseline before the passing rerun.
- `tidy.bat core --check` failed twice because clang-tidy cannot resolve the MSVC module imports `recode.core.struct_field` in `struct_field_validation.cpp` and `recode.core.type_aggregate` in `type_aggregate_validation.cpp`. The captured output is [core-tidy-check.log](../build/core-tidy-check.log); it contains no source-level clang-tidy finding. `tidy.bat runtime --check` succeeded.
- `setup_multi_workspace.bat` found the sibling frontend checkout but received EOF at its optional workspace-replacement prompt. It preserved the existing workspace and completed setup; no workspace replacement was made.

## Validation

- `build.bat core --test --gtest_filter=TypeAggregate.ExplicitUnionMemberGroupRecordsOverlapWithoutAutomaticInference:TypeAggregate.RejectsMalformedOrIncompleteExplicitUnionGroups` - run **twice**, both passed. The first run took 21.66 seconds; the final run took 11.80 seconds. Each selected one CTest entry.
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears` - run **three times**: one compile failure described above, followed by two passing runs of 21.99 and 23.30 seconds. Each pass selected one CTest entry.
- `build.bat rpc --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` - run **three times**: the first failed on incomplete group coverage, the second reached successful publication but failed the stale two-field assertion/golden comparison, and the final run passed all **3/3** selected CTest entries. The final focused RPC integration case took 17.36 seconds; the full wrapper invocation took about 60.5 seconds.
- `pnpm --filter @recode/webview test -- hypothesisListViewer.test.tsx` - run **twice**, **9/9** tests passed both times (17.96 seconds and 4.60 seconds wall time).
- `pnpm --filter @recode/webview typecheck` - run **twice**, passed both times (9.53 and 7.27 seconds).
- `pnpm exec prettier --check webview/tests/hypothesisListViewer.test.tsx` - run twice; the first check found formatting differences, `pnpm exec prettier --write webview/tests/hypothesisListViewer.test.tsx` fixed them, and the second check passed.
- `format.bat core` and `format.bat runtime` - run **twice each**, successful; each core run processed 197 files and each runtime run processed 206 files.
- `tidy.bat runtime --check` - passed once in 9.77 seconds, analyzing two compatible translation units and skipping 204 MSVC module consumers. `tidy.bat core --check` - failed twice for the module-import limitation above (10.45 and 7.12 seconds); the second run captured the output log.
- `git diff --check` - passed in both backend and frontend checkouts. Git emitted only the repository's usual LF-to-CRLF working-copy warnings.
- No full-project `build.bat all`, full test suite, live RPC-agent session, or Grafana query was run for this focused checkpoint; those broader checks remain part of completing the active integration goal.

## Performance and Process Reflection

Total duration was **24 minutes 21 seconds** from 09:49:37 to 10:13:58 UTC. Estimated focused effort was about 5 minutes investigating the existing contract and fixture, 7 minutes editing implementation/tests/docs, 10 minutes building and validating, and 2 minutes updating reports and reviewing the outcome. These are rounded estimates based on command wall times and the start/end clock readings. The RPC build/test retries consumed about 2 minutes 44 seconds of wall time; one project compile failure consumed about 38 seconds. Core/runtime formatting took about 38 seconds across both runs. Tool/setup overhead was under one minute apart from build/test waits.

Validation was deliberately scoped to the changed core, project, RPC, and Webview contracts. The RPC wrapper rebuilt broad dependencies because runtime modules share the same incremental build graph, so it was not repeated for unrelated tests. Full-project integration checks are deferred until the active multi-checkpoint goal reaches its final implementation milestone. There were no parallel-agent or worktree conflicts. A faster repeat would be possible after the repository's module-aware clang-tidy path supports MSVC `.ifc` imports and after the RPC fixture exposes complete-query membership directly for test construction.

## Final Outcome

Complete-union freshness is now implemented and covered at core, project, production RPC, and Hypothesis List boundaries. The complete claim still covers the entire pinned known-field query; callers explicitly group every overlapping alternative, and new membership stales the old identity and withdraws its support. The updated plans, progress report, test ledger, API text, and golden report reflect that contract.

This checkpoint does not complete the full integration plan. Selected-layout materialization and consumer capability, vector-span consumers, support-loss deltas, producer-wide invalidation, scheduler refresh, LAYOUT-05 through LAYOUT-08, remaining F01-F28 acceptance cases, and broad final validation remain open. The active goal remains in progress.
