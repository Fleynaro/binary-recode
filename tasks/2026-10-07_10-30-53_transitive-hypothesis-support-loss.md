# Transitive Hypothesis Support-Loss Lifecycle

## Task Statement

Continue the active objective of completing the full hypothesis-system integration plan in `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`, using `HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`, implementing the intent in `IDEA.md`, and adding and running the required regression tests in `HYPOTHESIS_SYSTEM_TEST_PLAN.md`. Reinspect the current worktree and plans, then advance the next open lifecycle requirement: propagate support withdrawal through required-owner and producer dependency paths so stale complete layouts and dependent knowledge are invalidated consistently. Keep the overall goal active until the complete planned system is implemented and validated.

## Execution Timeline

- **2026-10-07 10:30:53 UTC** - Began this checkpoint and created the execution report before repository inspection.
- **2026-10-07 10:35 UTC (approx.)** - Confirmed the lifecycle gap was in `ProjectSession`: reconciliation only seeded candidates from direct StructField or SameType withdrawal, so an upstream owner or producer loss could remove a field through registry grounding without durably withdrawing the dependent complete-layout activation.
- **2026-10-07 10:36 UTC (approx.)** - Replaced kind-specific candidate discovery with a bounded traversal through both required-owner and proof-premise dependency indexes. The existing private projection preview remains the final membership authority, preserving candidates when alternate support still produces the same enumeration.
- **2026-10-07 10:36 UTC** - Ran `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss` (37.7 s). Compilation passed; the new test correctly exposed a fixture omission: its derived field recipe had not been activated, so the field could not become eligible before testing owner withdrawal.
- **2026-10-07 10:37 UTC (approx.)** - Added the missing field support activation to the fixture. Rerun the same focused test before documenting this checkpoint as covered.
- **2026-10-07 10:38 UTC (approx.)** - The corrected focused case passed. Ran the same case with direct field-loss, SameType route-loss, membership-addition, new-reachability, and native DFG-owner coverage; all six selected tests passed.
- **2026-10-07 10:40 UTC (approx.)** - Extended the traversal through complete-aggregate descendants, strengthened the regression to verify one alternate producer recipe preserves the full chain before final support loss, and rechecked formatting/build/tests/static analysis.
- **2026-10-07 10:49:15 UTC** - Strengthened the regression to verify alternate producer support preserves the complete chain, reran its focused test successfully, and completed final runtime tidy and diff checks. Total checkpoint duration: approximately 18 minutes 22 seconds.

## Implementation Details

`ProjectSession::publish_hypothesis_events` now starts support-loss reconciliation at every staged withdrawal's conclusion and walks the registry's `ownership` and `dependents` indexes. Complete TypeAggregate propositions are recorded as candidates, and traversal continues through their descendants. A staged projection preview decides whether each candidate's membership fingerprint changed; aggregate activation withdrawals are added only when it did. The walk fails before append if its 8,192 unique-proposition or dependency-reference budget is exceeded, and it validates each paginated index response. Bounded OTel attributes record closure size, examined dependency references, and candidate count. `ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss` models a required-owner edge followed by premise edges into a StructField and complete aggregate. Two independent producer root recipes prove that alternate support preserves every descendant; final support loss withdraws the aggregate in the same commit. The test also checks immutable history, a previously pinned view, stale currentness, and durable replay.

## Problems and Resolutions

Three early patch applications used stale trailing anchors and were rejected without modifying files; the source was reread and the changes were applied against exact current text. The first focused test run compiled the runtime and test binary but failed because the new fixture omitted an activation for its derived field recipe, leaving no supported field for the aggregate builder. The missing activation was added, and the corrected test passed. No production compile or focused regression failures remain.

## Validation

Validation completed:

- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss` passed after fixture correction (1/1 CTest entry; 0.35 s GoogleTest, 0.64 s CTest).
- A final six-case filtered project run passed: the new transitive owner-loss case, direct final-field support loss, SameType route loss, new-field invalidation, type-reachability invalidation, and the real native independent-field/DFG-owner test (1/1 CTest entry; 11.63 s GoogleTest, 11.76 s CTest).
- After strengthening the new test with alternate producer support, its standalone rerun passed (1/1 CTest entry; 0.36 s GoogleTest, 0.53 s CTest).
- `.\format.bat runtime` passed three times and formatted 206 runtime files each invocation. The repeated runs followed late source/test edits; no formatter-only files appeared in the relevant status list.
- `.\tidy.bat runtime --check` passed three times. The wrapper analyzed two compatible translation units and skipped 204 module consumers that clang-tidy cannot parse with MSVC `.ifc` files.
- `git diff --check` passed; Git emitted only existing LF-to-CRLF normalization warnings. No full-project build, full backend suite, extension/manual UI run, live RPC, Grafana, or dependency-budget exhaustion test was run in this checkpoint.

The first focused build/test command returned failure as described above. It compiled the production runtime and test executable successfully; the failure was isolated to fixture setup.

## Performance and Process Reflection

The task ran from 10:30:53 through 10:50:09 UTC (19m16s). Estimated active investigation and code/document editing took about 15m54s; build/test, formatter, tidy, and diff-check processes consumed about 3m22s in total. The project build/test wrapper ran five times: 37.7 s (fixture failure), 25.3 s (corrected single-test pass), 21.7 s (six-case pass before the final traversal-through-aggregate adjustment), 39.5 s (six-case pass after that production adjustment), and 21.5 s (standalone pass after strengthening alternate-support assertions). GoogleTest execution times were 0.21 s, 0.35 s, 12.28 s, 11.63 s, and 0.36 s; matching CTest entry times were 0.35 s, 0.64 s, 12.44 s, 11.76 s, and 0.53 s. The runtime formatter ran three times (about 10.8 s, 10.8 s, and 10.2 s) because the source/test changed after earlier passes. Runtime tidy ran three times (about 7.9 s each), and diff check ran six times in under a second each. The build runner yielded once after its 30 s window and was completed with one 9.5 s result read; another run needed one 7.7 s completion read. The repeated vcpkg/CMake setup messages did not show dependency installation or environment failures. No parallel agents, worktree conflicts, or duplicated ownership occurred. A more efficient pass would have completed the mixed dependency traversal and the alternate-support test design before the first build, which would have avoided two focused build reruns and one formatter rerun.

## Final Outcome

This checkpoint implements and tests one missing LAYOUT-03 lifecycle path: complete-layout support loss through transitive owner and premise dependencies. The required plan and progress documents now record the new coverage and remaining work. The full hypothesis-system integration goal remains active. Producer replacement/read-set deltas, scheduled refresh, graph content replacement, branch/history variants, dependency-budget exhaustion, selected-layout materialization/capability checks, vector spans, LAYOUT-05 through LAYOUT-08, remaining F01-F28 scenarios, and broad full-project validation remain follow-up work.
