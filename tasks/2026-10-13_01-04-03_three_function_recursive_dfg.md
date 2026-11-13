# Recursive Three-Function DFG Integration Test

## Task Statement

Add a dedicated integration test for implicit recursion across three functions with the call cycle A → B → C → A. Pass one parameter through the cycle, include a termination condition, exercise the returned value, and verify DFG traversal. Generate and inspect the Markdown integration report so its graphs accurately explain the recursive argument and return flows.

## Execution Timeline

- 2026-10-13 01:04:03 UTC — Started the task and created this report in the active isolated worktree.
- 2026-10-13 01:04–01:05 UTC — Inspected the integration fixture helper, existing three-function parameter/return tests, report golden workflow, call input/output resolver, and bounded traversal behavior.
- 2026-10-13 01:05–01:09 UTC — Added the A → B → C → A low-P-code fixture, stop branch, RCX decrement, RAX base return, explicit parameter/return resolution checks, and an initial RCX traversal. The first focused test exposed incorrect expectations about how transit-only call inputs are represented; adjusted the assertions to the actual typed call-input edges.
- 2026-10-13 01:09 UTC — Fixed one test-only compile error caused by dereferencing a graph pointer as though it were a smart pointer.
- 2026-10-13 01:09–01:11 UTC — Added a second RAX traversal origin, regenerated the report golden, returned the test to strict comparison mode, and reran the focused test successfully.
- 2026-10-13 01:11–01:12 UTC — Reviewed both traversal diagrams and partial reasons, audited new comments and the final diff, then reran the strict focused test after the final source review.

## Implementation Details

- Added GlobalDfgLowPcodeReports.ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn to [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm). Function A compares its sole eight-byte RCX parameter to zero. The base arm writes 0x42 to RAX; the recursive arm decrements RCX, calls B, observes the returned RAX, and exits. B and C each contain only CALL and RETURN, forwarding RCX and the RAX return without synthetic local copies.
- Built all three function graphs before issuing interprocedural queries, then checked exact A → B parameter provenance, the implicit B → C and C → A entry bindings, the base-case RAX alternative, and an Unknown alternative at the recursion boundary.
- Added two data traversal origins: A's post-decrement RCX definition and A's recursive-call RAX effect. Both backward and forward graphs are rendered; traversal results and partial reasons are asserted in the test.
- Added the generated golden [ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn.md](../services/global_dfg/tests/reports/ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn.md). It shows all three local CFG/DFG views, call boundaries, the exact base return, the RCX cycle, and both directions from both selected values.
- Updated [tests/README.md](../services/global_dfg/tests/README.md) to describe the new recursion and report coverage.

## Problems and Resolutions

- The first focused run failed traversal assertions because transit-only argument flow does not materialize A's CALL operation as a local traversal node. The actual slice represents the first A → B input as a typed call-input edge into B's first concrete relay call, followed by B → C and C → A edges. The test now checks those returned edge endpoints, and the report describes the representation instead of expecting a nonexistent node.
- The first run also reported the new golden as missing. That was expected for a new report; the report helper was temporarily switched to explicit golden-update mode, then restored to strict comparison mode.
- A later compile attempt failed because a loop already held GlobalDfgLocalGraph pointers but accessed values through an extra dereference. Changing the access to graph->values fixed the test-only error.
- The recursive traversal remains explicitly partial: RCX directions stop at call_depth_budget; RAX backward traversal reports unmodeled_dependency_relation, and RAX forward traversal reports unresolved_input_summary_fact after showing the known local consumer. The direct return resolver still preserves the exact 0x42 base-case producer alongside recursive Unknown. No service implementation change was needed for this test task.

## Validation

- Focused command run seven times: .\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn.
  - Run 1: build completed, CTest failed because the initial traversal assertions expected an A CALL node and a direct edge that the transit-only slice does not return; the golden was also not created yet. Total command duration was about 43.7 seconds; CTest reported 0.17 seconds total.
  - Run 2: passed in golden-update mode, 8.7 seconds total; CTest reported 0.08 seconds.
  - Run 3: compile failed on the graph pointer dereference described above, 4.1 seconds; CTest did not run.
  - Run 4: passed with strict golden comparison, 8.8 seconds total; CTest reported 0.08 seconds.
  - Run 5: passed while regenerating the expanded two-origin report, 8.7 seconds total; CTest reported 0.08 seconds.
  - Run 6: passed with strict golden comparison after the final source and golden updates, 8.6 seconds total; CTest reported 0.08 seconds.
  - Run 7: passed with strict golden comparison after the final comment and diff review, 9.3 seconds total; CTest reported 0.08 seconds.
- The report test's generated-text equality check passed on the final run. Its Mermaid link-label safety guard also passed, including traversal-only graphs with encoded branch predicates.
- git diff --check passed. Git only printed its normal LF-to-CRLF working-copy notices.
- Mermaid CLI (mmdc) was not available, so no external Mermaid renderer was run. Full-project tests, formatting, and static analysis were not run; they were outside this focused test change and formatting/static-analysis tools were not requested.

## Performance and Process Reflection

- Wall-clock duration from the recorded start through final checks was approximately 8 minutes 38 seconds (started at 01:04:03 UTC; final status and diff checks completed around 01:12 UTC).
- Estimated effort: roughly 2 minutes inspecting fixtures and resolver semantics, 3 minutes editing the fixture/assertions/docs and reviewing the graphs, about 92 seconds inside build/test commands, and roughly 2 minutes inspecting outputs and recording the report; these categories are approximate.
- The focused build/test command ran seven times: five passed, one reached CTest and failed on incorrect initial traversal assertions/missing new baseline, and one stopped at compile time due to the test-only pointer error. The first command exceeded the command runner's 30-second Windows wait window; one continuation of 13.7 seconds collected its final result. Other runs completed synchronously in under 10 seconds.
- The first reconfiguration rebuilt several dependent module targets, which accounts for most of the first command's duration. Subsequent runs were incremental. No full suite or unrelated build was repeated.
- No agent delegation, parallel worktree activity, rebase, or file conflict occurred. The default shell initially opened the main checkout; explicitly selecting the identified isolated worktree avoided modifying it.
- For similar graph tests, inspecting the first generated traversal before writing edge assertions would avoid one failed CTest run. The follow-up compile issue was caught by using the concrete pointer type when adding assertions.

## Final Outcome

The dedicated recursive integration test, strict Markdown golden report, two bidirectional traversal visualizations, and test README update are complete in the isolated worktree. The final focused build and test pass. Recursive query uncertainty is preserved and visualized with explicit partial reasons rather than being presented as a complete finite expansion. No runtime or production service behavior was changed.
