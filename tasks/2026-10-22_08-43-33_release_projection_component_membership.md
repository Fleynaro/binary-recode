# Task Execution Report: Release Projection Component Membership

## Task Statement

Continue Class Recovery PSM staging cleanup from clean checkpoint `4fd8be86`. Audit the per-function call-component
membership and component-size vectors retained by field projection. Prove their last lookup and release them only after
the projected field routes, recursion frontiers, and durable facts are finalized. Add bounded lifecycle telemetry,
regression coverage, and synchronized service/source/test documentation. Run focused recursive-projection and full Class
Recovery validation, record durations and any failures, commit the checkpoint, and continue to the next safe candidate.

## Execution Timeline

- 2026-10-22 08:43:33 UTC - Started from clean checkpoint `4fd8be86` after releasing field-projection SCC traversal scratch.
- 2026-10-22 08:44 UTC - Audited every remaining use of the call-component label and size vectors. Their last reads are in the interprocedural field-projection loop; later stages use only durable projected field rows.
- 2026-10-22 08:45 UTC - Added post-worklist release, bounded span/log lifecycle metrics, recursive-cycle regression assertions, and synchronized service/test documentation.
- 2026-10-22 08:45 UTC - Reviewed the targeted diff and confirmed no call-component vector reads occur after release.
- 2026-10-22 08:48 UTC - Focused build/test command completed successfully. C++ module dependency changes caused a full dependent Class Recovery test-binary rebuild before the filtered test and Mermaid report validation ran.
- 2026-10-22 08:49 UTC - The complete Class Recovery test mode passed, followed by a direct run proving exactly one recursive-projection GoogleTest case executed and passed.
- 2026-10-22 08:50 UTC - Recorded final validation and process timing; prepared the checkpoint commit.

## Implementation Details

`call_component_by_function` and `call_component_sizes` are now reclaimed at the existing post-worklist field-bookkeeping boundary, after their final cycle-bound lookup. The release records both vector row counts, the combined capacity estimate, function-manifest parity, and zero residual rows. The recursive A -> B -> C -> A integration test checks that the three labels and one component remain available for the bounded walk and are then reported as reclaimed. Updated the service, source-module, and test documentation to match the lifecycle.

## Problems and Resolutions

Two report-only patch attempts were rejected because the expected reflection paragraph did not match the current report wording; the report was reread and the edits were split into exact hunks. No source edit was lost. CMake's normal reconfigure/vcpkg status output was verbose but successful. `git diff --check` passed; Git emitted only its configured LF-to-CRLF working-copy advisory.

## Validation

Validation commands and outcomes:

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.ProjectsFieldsTransitivelyAndStopsInsideRecursiveCallComponent` - run once; exited 0 in 186 seconds. Ninja reconfigured and rebuilt the affected C++ module dependency graph, then CTest passed both the filtered Class Recovery test executable and Mermaid validation (20.80 seconds total test time).
- `.\build.bat class_recovery --test` - run once; exited 0 in 35.8 seconds with no rebuild. Both registered Class Recovery checks passed: the test executable (13.66 seconds) and Mermaid validation (20.29 seconds), 100% pass.
- `build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryRegularTypeGraph.ProjectsFieldsTransitivelyAndStopsInsideRecursiveCallComponent` - run once; exactly one GoogleTest case passed in 21 ms (command elapsed 0.1 seconds).
- `git diff --check` - passed once after implementation review.

No tests failed. No full-project validation was run because this change is confined to Class Recovery staging and its lifecycle regression test.

## Performance and Process Reflection

Total wall time was about 6 minutes 25 seconds (08:43:33–08:49:58 UTC). Investigation and editing took approximately 2 minutes 43 seconds; build/test commands accounted for approximately 3 minutes 42 seconds. The focused build took 186 seconds because the C++ module dependency graph triggered a broad dependent test-unit rebuild; the subsequent full Class Recovery run took 35.8 seconds and needed no rebuild. The direct focused executable run took 0.1 seconds. There were no test retries, worktree conflicts, or duplicated edits; the two failed patch-context attempts cost under a second each. A narrower existing build target could not avoid dependency rebuilding because the edited module is imported across the test target. No formatting or static-analysis tools were run, in line with repository instructions.

## Final Outcome

The call-component labels and sizes now release immediately after the projection worklist's final lookup. Recursive bounds, durable fields, provenance, snapshots, and report output remain unchanged. Span/log telemetry and the A -> B -> C -> A integration test verify retained-before-release and zero-after-release behavior. Service and test documentation match the lifecycle. Focused and complete Class Recovery validation passed. The checkpoint commit is being created now; the next safe residency candidate will be audited afterward.
