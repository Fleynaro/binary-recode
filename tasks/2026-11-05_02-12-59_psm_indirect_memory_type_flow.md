# PSM Indirect Interprocedural Memory Type Flow

## Task Statement

Continue the important unfinished milestones of the Program Semantic Model plan in the `global-isolated-dfg` worktree. After validating the completed guarded sibling-memory-route milestone, address the next high-value gap if the design and existing evidence support a sound implementation: propagate range-qualified type-use evidence through known indirect-call memory routes while preserving uncertainty from residual targets. Keep Global DFG and semantic-model reports stable and verify generated output. Do not commit unless requested.

## Execution Timeline

- 2026-11-05 02:12 UTC: Started by checking the active worktree, recent PSM plan entries, and the existing indirect-call and memory type-transfer implementation.
- 2026-11-05 02:20 UTC: Chose a conservative target-proof rule: transfer is allowed only when the query-local indirect target fact is closed and names the exact callee owning the STORE. A residual unknown target must keep the route open.
- 2026-11-05 02:30 UTC: Implemented compact target-fact lookup and route-hop validation; added positive and negative interprocedural integration fixtures and paired reports.
- 2026-11-05 02:36 UTC: Fixed an initial compile error caused by treating a compact target-entry view as an `Address`; used the view's address accessor instead.
- 2026-11-05 02:40 UTC: The 26-test memory-state/type-capability regression filter caught an over-restrictive target-marker check that rejected existing direct-CALL routes. Restored ordered marker validation for all route hops while retaining closed-target proof for CALLIND.
- 2026-11-05 02:47 UTC: Strengthened the positive fixture so the CALLIND operand is an unresolved entry register and only the closed query-local target overlay proves the writer. Regenerated both report pairs.
- 2026-11-05 02:53–02:55 UTC: Re-ran focused VERIFY, validated the report corpus, checked volatile report text, and updated this report and the PSM design checkpoint.

## Implementation Details

- Updated [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) to build a temporary compact posting index for indirect-call target facts. Index construction observes cancellation and the existing build-work limit, records row/capacity telemetry, and reports a frontier if the bounded index cannot include all facts.
- For a CALLIND memory route, the projection now requires the exact CALLIND occurrence, an indirect call kind, a closed target fact, the exact expected candidate function index and entry address, and a matching ordered `target(...)` route marker. The target expression itself may remain unresolved: an exhaustive query-local overlay is sufficient proof. A residual unknown candidate blocks the derived memory/type relation.
- Direct CALL routes retain their previous behavior. The initial implementation accidentally applied the CALLIND-only marker rule to direct calls too; the regression suite exposed this, and the final matcher validates route markers on every hop while requiring target-fact closure only for indirect hops.
- Added `ProjectsTypeUseAcrossClosedIndirectMemoryRoute` and `RejectsTypeUseAcrossResidualIndirectMemoryRoute` in [`class_recovery_memory_state_route_tests.cppm`](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm). The positive fixture transfers MAY f32 type-use evidence from a caller LOAD through a closed CALLIND route to the exact callee STORE value. The negative fixture retains the same known candidate beside a residual target and verifies that no exact STORE-to-LOAD relation or type transfer is invented.
- Added paired Global DFG and semantic-model reports under [`global_dfg/memory`](../services/class-recovery/tests/reports/global_dfg/memory/) and [`semantic_model`](../services/class-recovery/tests/reports/semantic_model/), and documented the tests in [`tests/README.md`](../services/class-recovery/tests/README.md).
- Updated the PSM design plan with the bounded result and remaining gaps. No snapshot schema or rule-set version was changed.

## Problems and Resolutions

- **Compile failure:** The first build treated a compact target-entry view as an `Address`. The type exposes an accessor instead; using it fixed compilation. The failed build took about 19 seconds.
- **Regression caught by the broader filter:** Six of 26 tests initially failed because the new target-marker matcher rejected markers on direct CALL routes. Marker matching was restored for every ordered route hop; the closed target-fact check remains specific to CALLIND. The same 26-test filter passed after the fix.
- **Build-session loss:** One final build session became unavailable before yielding its result. The exact focused VERIFY command was rerun; the no-op incremental build and test completed successfully in 3.05 seconds.
- **Remaining technical limit:** This adds only the single-source, exact memory-route projection already supported by the surrounding transfer code. Scattered source intervals, ambiguous STORE routes, general aliasing, and residual indirect targets remain unresolved by design.

## Validation

- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsTypeUseAcrossClosedIndirectMemoryRoute:ClassRecoveryMemoryStateIntegration.RejectsTypeUseAcrossResidualIndirectMemoryRoute` — passed both cases and regenerated four reports. The CTest portion took 0.72 seconds; the first module rebuild took an estimated 4–5 minutes including CMake/vcpkg reconfiguration and MSVC module compilation.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.*:ClassRecoveryTypeCapabilityIntegration.*` — first run exposed six failing regression cases; after the matcher fix, rerun passed all 26 GoogleTests. Test runtime was 4.18 seconds and CTest completed in 4.24 seconds; the rebuild took about 2–3 minutes.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsTypeUseAcrossClosedIndirectMemoryRoute:ClassRecoveryMemoryStateIntegration.RejectsTypeUseAcrossResidualIndirectMemoryRoute` — passed both test entries (integration test and loader identity test); CTest took 0.10 seconds and the full command took 3.05 seconds with no work to rebuild.
- `node services/class-recovery/tests/mermaid_validation/validate_mermaid_reports.mjs build/test-reports/class_recovery services/class-recovery/tests/reports services/global_dfg/tests/reports services/global_dfg/tests/simple_class_recovery/reports` — final run passed: 6,596 diagrams parsed across 905 Markdown reports. It took about 78 seconds. A prior run before the final report regeneration also passed.
- `git diff --check` — exit code 0. Git printed existing LF-to-CRLF working-copy notices; no whitespace errors were reported.
- `rg -n -i "Model identity|Rule set|program-semantic-model\.rules\.v[0-9]+|psm-model-sha256" <the four new reports>` — no matches (expected exit code 1), confirming the new reports omit volatile model/rule identifiers.
- The full Class Recovery suite and broader PSM plan were not run as part of this checkpoint.

## Performance and Process Reflection

- Wall-clock duration: approximately 42 minutes 35 seconds, from 02:12:59 to 02:55:34 UTC.
- Investigation and implementation were interleaved with several C++ module rebuilds. Build/test waiting consumed an estimated 12–15 minutes; the large Mermaid validation took about 78 seconds. Initial compilation and broad regression failures required one corrective iteration each.
- The narrow two-case filters provided fast final feedback after the fixtures were built. The 26-test memory-state/type-capability filter was run twice because its first run revealed a real compatibility regression; the second run confirmed the fix. The complete suite was intentionally not rerun because this checkpoint changes one bounded transfer rule and the focused regression filter covers both affected suites.
- `git diff --check` inspected the shared dirty tree and emitted many line-ending notices; it still completed cleanly. The worktree contained other pre-existing modifications, which were left untouched and uncommitted.
- A similar iteration can be faster by keeping the class-recovery test binary warm and running the regression filter immediately after route-matcher edits, before final report regeneration. The report validator is broad by design and was reserved for final validation.

## Final Outcome

- Implemented and verified type-use transfer through one closed, exact CALLIND memory route, while ensuring residual targets keep the transfer uncertain.
- Added positive and negative tests, stable paired reports, OTel assertions, and a plan checkpoint.
- Did not commit, as requested by the task scope. The PSM plan remains incomplete: multiple indirect targets, guarded/interleaved indirect routes, scattered memory fragments, general alias analysis, and remaining P5/P10/P12/L11 milestones still need work.
