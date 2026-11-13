# G06 Increment: Guarded Branch Alternatives in Recursive Returns

## Task Statement

Continue the user's active Program Semantic Model implementation goal by addressing the planned G06 gap around branch-specific recursive return summaries. Inspect the bounded Global DFG recursive-return resolver, then implement and test a conservative case where one self-recursive function has multiple mutually exclusive recursive call sites whose returned values pass through distinct arithmetic operations. Preserve exact producer identity, route guards, recursive-call and transform provenance, and bounded behavior. Add a Low P-code integration test with a categorized Markdown report, update the test and design documentation, and run focused plus feature-level validation. This increment does not complete G06, P8, or the overall Program Semantic Model goal.

## Execution Timeline

- 2026-10-24 07:55:29 UTC: Created this report before beginning the branch-specific recursive-return investigation.
- 2026-10-24 07:55-08:00 UTC (approx.): Inspected the recursive proof and fixtures. The new branch-sensitive test showed that singleton self-recursive functions were not entered in the body-free SCC index, while the older self-recursive shortcut accepted only one recursive call site.
- 2026-10-24 08:00-08:04 UTC (approx.): Extended the call-component index and component solver gate for real self-edge singleton SCCs; added the branch-specific Low P-code fixture and producer, guard, provenance, telemetry, differential, and traversal assertions.
- 2026-10-24 08:04-08:07 UTC (approx.): Kept the new report traversal separate from direct query assertions and bounded only report presentation after measuring an initial 2,093,028-byte traversal report.
- 2026-10-24 08:07-08:12 UTC (approx.): A recursive-suite regression revealed that a single self-call had been diverted from its established fixed-point path. Restricted the new singleton component path to two or more exact self-call sites, then passed the recursive VERIFY filter and full Global DFG VERIFY.
- 2026-10-24 08:12-08:15 UTC (approx.): Mermaid validation and scoped diff checks passed; reviewed the generated report and finalized this execution record.

## Implementation Details

The body-free call-component snapshot now retains a one-function SCC only when its pinned call-target facts prove a real self-edge. The recursive component solver recognizes such a singleton, but sends it through the new path only when at least two call sites target that same function. This preserves the existing one-call self-relay solver and its telemetry/result behavior.

The new fixture, GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard, has an independent literal RAX base and two exclusive recursive routes: one returns the recursive RAX plus three, the other subtracts two. The test verifies all three exact SSA producer IDs, pairwise distinct branch guards, each computed operation and recursive call in provenance, a one-member/two-edge summary span, and agreement with recursive-reference mode on producer identities and guards. It also checks backward traversal to every producer and forward traversal to the caller-side consumer.

The generated report is [GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard.md](../services/global_dfg/tests/reports/interprocedural/GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard.md). The report-only slice policy caps call depth at three and visited states at 512; direct resolver assertions use the default policy. The final report is 53,310 bytes with seven Mermaid fences. Its backward traversal is explicitly partial at call_depth_budget (78 states, 77 edges, one frontier); forward traversal is complete (3 states, 2 edges).

Updated [Global DFG test documentation](../services/global_dfg/tests/README.md) and the [Program Semantic Model design progress](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The remaining recursive summary limitations are documented; G06 and P8 remain open.

## Problems and Resolutions

- The first fixture run returned branch producers through the general resolver without recursive-call provenance and emitted no recursive-component summary span. The component index intentionally omitted every singleton SCC, and the legacy self-recursive solver required exactly one recursive call. Added self-edge singleton indexing and routed multi-call singleton SCCs through the existing bounded component equation solver.
- After that change, the recursive-reference evaluator returned a complete result for this finite fixture. An initial assertion incorrectly expected an unresolved depth frontier. Changed it to compare completeness, producer identities, and each route guard between optimized and reference modes; the comparison passes.
- The first recursive-suite VERIFY after indexing singleton SCCs failed one existing test because the component solver intercepted a one-call self relay and changed the expected summary span. The component solver now declines singleton cases with fewer than two exact self-call sites, preserving the specialized legacy solver. The final recursive suite passes all 17 cases.
- The first unbounded report traversal expanded to 2,805 edges and 2,806 visited states, producing a 2,093,028-byte Markdown file. Added a report-only three-call-frame/512-state policy; the direct resolver behavior remains checked without that presentation cap, and the regenerated report is 53,310 bytes.
- A broad PowerShell text replacement temporarily added the report policy argument to three unrelated test calls; compilation caught the undeclared identifiers. Restored those exact call sites, retained the policy only in the new fixture, and reran the tests.
- Several initial patch-authoring attempts failed before changing source: the exec JavaScript parser rejected PowerShell-style literals, then rejected an unavailable TextEncoder API; later exact multiline replacement anchors did not match CRLF input. Switched to ASCII-safe or line-based PowerShell edits. These were tooling failures, not code or test failures.

## Validation

- Focused REWRITE: .\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard --snapshot-mode=REWRITE. The first two attempts failed on the missing summary/provenance behavior; after the solver update, the test exposed the incorrect reference-mode frontier expectation. After correcting that expectation, the focused test passed and generated the categorized report.
- Focused VERIFY: .\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard --snapshot-mode=VERIFY passed after the test, report policy, and telemetry assertions were in place.
- Recursive VERIFY: .\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.*Recursive* --snapshot-mode=VERIFY initially ran 17 cases with 16 passing and one legacy single-call telemetry expectation failing. After preserving that path, the same command passed all 17 cases.
- Full focused-feature VERIFY: .\build.bat global_dfg --test --snapshot-mode=VERIFY passed the complete registered global_dfg_tests CTest target in 8.15 seconds of CTest time.
- Mermaid corpus validation: ctest --test-dir build -R ^class_recovery_mermaid_validation$ --output-on-failure passed in 23.22 seconds. The generated report has no embedded parser-error text.
- Scoped git diff --check over the Global DFG source, integration test, test README, and design plan passed with exit code 0 and no output.

## Performance and Process Reflection

Total wall time from report creation through final verification was about 18 minutes 56 seconds (07:55:29-08:14:25 UTC). Editing and investigation took roughly ten minutes, including diagnosis of the singleton-SCC exclusion, the legacy one-edge regression, and report expansion. Nine build-wrapper invocations consumed about 8 minutes 15 seconds in total: approximately 63.8, 30.2, 90.1, 9.0, 29.6, 90.3, 2.2, 85.9, and 94.3 seconds. The fourth invocation stopped at compile time after the accidental unrelated-call edits. The focused GoogleTest bodies took under one second each; the final recursive filter ran 17 cases in 0.35 seconds of CTest time, and the complete Global DFG target took 8.15 seconds. Mermaid validation ran once and took 23.22 seconds. Several fixture/test edits required extra rebuilds because C++ module changes rescan neighboring partitions; the report traversal cap was chosen only after measuring the initial 2 MB result. No full-project or Class Recovery suite was run because the changed behavior is in Global DFG and the complete Global DFG test target plus report validation passed. No agent or worktree conflicts occurred.

## Final Outcome

Implemented and validated a bounded singleton-SCC case with multiple guarded computed recursive return sites, while preserving the established single-call self-recursive path. The integration test and categorized report verify exact branch producers, guards, provenance, telemetry, reference-mode agreement, and traversal. The full Global DFG test target and Mermaid validation pass. General recursive context widening, branch-dependent post-call expressions, open/multi-target summaries, recursive memory equations, broader value/MemorySSA SCC solving, G06/P8 completion, and the overall Program Semantic Model goal remain open. No commit was made.