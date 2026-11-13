# Global Memory DFG Nodes

## Task Statement

Add explicit shared DFG nodes for absolute-address global memory locations used by `LOAD` and `STORE` operations. Represent stores and loads through the shared global-variable node in the integration-test Mermaid visualizations and in DFG traversal results, so traversal can enter the global node and continue into other functions' DFGs. Preserve correct memory-range and uncertainty semantics, update the focused integration report, and validate the behavior with tests.

## Screenshot Context

The user attached a screenshot of a local DFG where constants feed an `O2 STORE` operation. A red arrow points from that STORE to the intended missing node at the right edge. The request is to show that node as the shared global variable and use it as the bridge to matching LOAD/STORE operations in other function graphs, including traversal diagrams.

## Execution Timeline

- 00:20 UTC: Confirmed that the service currently emits direct STORE-to-LOAD May edges and the report generator has no global-memory node type.
- 00:24 UTC: Selected a tagged, address-range traversal node so different-width overlapping accesses share one connected memory-region vertex; added a direct global-memory traversal origin to the public slice contract.
- 00:27 UTC: Implemented service-side node expansion and Mermaid node rendering for local DFGs and traversal diagrams.
- 00:28 UTC: `build.bat global_dfg` failed in 6.8 seconds because the test target is omitted when `BUILD_TESTING=OFF`; this wrapper mode includes the test target, so validation must pass `--test`.
- 00:29 UTC: `build.bat global_dfg --test --snapshot-mode=verify` compiled contracts and report modules but failed after 27.5 seconds in the service source: the shared direct-call helper was scoped inside a sibling lambda. Moved it to the enclosing traversal scope.
- 00:31 UTC: Focused rebuild and one-test run completed in about 39.7 seconds including compilation; all global-node traversal assertions passed and only the expected Markdown snapshot differed.
- 00:32 UTC: The first full suite ran 129 cases in 5.41 seconds; 89 passed and 40 failed only on snapshots because the initial renderer emitted a global-memory class definition in diagrams without global nodes. Made class definitions conditional.
- 00:34 UTC: Full `VERIFY` ran 129 cases in 5.20 seconds; 116 passed and 13 snapshots showed the intended absolute-memory nodes in existing reports. Reviewed representative SIMD, out-parameter, and new global-variable report diffs before refreshing baselines.
- 00:36 UTC: `build.bat global_dfg --test --snapshot-mode=rewrite` completed in about 53.9 seconds including target reconfiguration and module rebuild; all 129 tests passed in 8.72 seconds and the expected report baselines were refreshed. A final `VERIFY` and diff audit are next.
- 00:37 UTC: Restored snapshot mode to `VERIFY`; all 129 tests passed. Refined `GlobalDfgNodeRef` equality so global identity ignores its unused local owner fields.
- 00:38 UTC: Rebuilt after the contract refinement; final VERIFY passed all 129 tests. Audited changed files and the new Mermaid report.
- 00:40 UTC: Corrected execution-report command escaping and completed the final whitespace/diff audit.

## Implementation Details

- Added `GlobalDfgGlobalMemoryLocation` and optional global-memory identity on `GlobalDfgNodeRef` and `GlobalDfgSliceOrigin`.
- Changed global memory traversal into STORE-to-region and region-to-LOAD edges; region identity is the transitive connected range of overlapping accesses, while edge metadata retains each exact intersecting byte interval.
- Added global-memory vertices beside absolute-address LOAD/STORE nodes in local Mermaid DFGs and made the traversal report render the shared node as a distinct hexagon.
- Extended the integration fixture to assert traversal through and directly from the global-memory vertex.
- Added a `global_memory_node_count` span attribute and structured log field for both slice directions; updated the service and test guides.
- Refreshed 13 reviewed Markdown snapshots with the new absolute-memory vertices and traversal paths.

## Problems and Resolutions

- The compile-only wrapper invocation selected a test executable that was absent from the preserved `BUILD_TESTING=OFF` graph. Enabling `--test` refreshed the target graph.
- The first enabled build found a helper-scope error in the new global-node expander; the helper has been moved to the shared enclosing scope.
- An initial Mermaid styling change altered unrelated snapshots. The report generator now emits the global-memory style only when a diagram contains such a node; the remaining 13 baseline changes contain the intended new memory vertices.

## Validation

- `.\build.bat global_dfg` — failed in 6.8 seconds because `global_dfg_tests` was absent while the preserved CMake graph had `BUILD_TESTING=OFF`.
- `.\build.bat global_dfg --test --snapshot-mode=verify` — first enabled compile failed in 27.5 seconds on the direct-call helper scope error.
- Same full VERIFY command after the scope fix — wrapper elapsed about 60 seconds; 129 cases ran in 5.41 seconds, with 89 passing and 40 failing only on the initial unconditional global-memory style snapshot diff. The style emission was made conditional.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.GlobalVariableReadConnectsToWritersAcrossFunctions --snapshot-mode=verify` — wrapper elapsed about 39.7 seconds; the focused test ran in 0.07 seconds, and all semantic and traversal assertions passed with only the expected golden mismatch.
- Full VERIFY after conditional styles — wrapper elapsed 7.4 seconds; 129 cases ran in 5.20 seconds, with 116 passing and 13 reports showing expected new memory vertices.
- `.\build.bat global_dfg --test --snapshot-mode=rewrite` — wrapper elapsed about 53.9 seconds including configuration and rebuild; all 129 tests passed, CTest duration 8.72 seconds.
- VERIFY after rewriting snapshots — wrapper elapsed about 102.7 seconds including module rebuild; all 129 tests passed, CTest duration 37.76 seconds.
- Final VERIFY after node-equality refinement — wrapper elapsed about 90 seconds including contract-dependent module rebuild; all 129 tests passed, CTest duration 5.34 seconds.
- `git diff --check` — passed. Representative generated-versus-baseline diffs were inspected for the SIMD, out-parameter, and global-variable reports.
- Formatting and static-analysis tools were skipped because repository instructions require an explicit request.

## Performance and Process Reflection

- Total wall-clock duration was about 19 minutes 37 seconds, from 00:20:32 to 00:40:09 UTC.
- Estimated time allocation: about 3.5 minutes investigating, 6.5 minutes editing and reviewing, 7 minutes in build/test/reconfiguration/waits, and about 2.5 minutes on the final audit and report.
- The test-enabled VERIFY wrapper ran five times: one compile failure (27.5 seconds), two pre-rewrite snapshot audits (CTest 5.41 and 5.20 seconds), one post-rewrite VERIFY (CTest 37.76 seconds), and one final VERIFY after contract equality changes (CTest 5.34 seconds). The focused filtered invocation ran once (CTest 0.07 seconds); REWRITE ran once (CTest 8.72 seconds). The compile-only wrapper ran once and failed after 6.8 seconds.
- Switching between REWRITE and VERIFY caused CMake to rebuild test module interfaces; the post-REWRITE VERIFY took about 103 seconds and the final contract rebuild took about 90 seconds end to end. Keeping one mode during iteration and running the focused case before a full audit would reduce repeat work.
- There were no parallel agents, worktree conflicts, rebases, or blocked files. No profiling was needed for this visualization/API change.

## Final Outcome

- Completed: the public slice contract represents shared global-memory nodes; both local Mermaid DFGs and interprocedural traversal diagrams show them; clients can start traversal directly from a global range; and the focused integration test verifies exact overlap, both traversal directions, telemetry, and snapshot reload.
- The Global DFG suite passes 129/129 in VERIFY mode, and the 13 affected report baselines are refreshed.
- Symbolic/dynamic pointer aliases remain outside this absolute-address node model. Matched direct caller/callee memory continues through the existing context-aware resolver. No commit was requested or created.





