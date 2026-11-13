# PSM Multi-Target Indirect Memory Type Flow

## Task Statement

Continue the unfinished P5 semantic-model work in the `global-isolated-dfg` worktree. Extend the recently added type-use transfer through a closed CALLIND memory route to multiple explicitly known target functions. Preserve target-specific route provenance and uncertainty; do not merge alternatives into an unconditional exact value claim. Add positive and negative integration coverage, stable paired reports, and relevant telemetry/log assertions. Do not commit unless requested.

## Execution Timeline

- 2026-11-05 02:58 UTC: Started by examining the exact single-target CALLIND implementation, current memory-route facts, and nearby multi-target fixtures.
- 2026-11-05 03:03 UTC: Added a two-candidate CALLIND integration fixture with independent writer function identities and checks for candidate coverage, per-STORE route/provenance, MAY certainty, and no `same_type` merge.
- 2026-11-05 03:06 UTC: First REWRITE build failed to compile because `FunctionKey` has equality but no total ordering for `ranges::sort`; replaced ordering assertions with membership/count assertions.
- 2026-11-05 03:08 UTC: Focused REWRITE passed and generated the paired reports.
- 2026-11-05 03:10 UTC: Focused VERIFY passed. Reviewed the target list, both memory alternatives, both exact range relations, distinct target guards, and the report traversals.
- 2026-11-05 03:12 UTC: Full categorized Mermaid validation passed; updated test documentation and recorded the result and raw traversal limitation below.

## Implementation Details

- No production algorithm change was needed: the existing interprocedural projection iterates concrete memory alternatives and validates each route target against a closed CALLIND target fact. The new coverage verifies this works for two exhaustive candidate functions.
- Added `indirect_field_store_writer_fixture` and `ProjectsTypeUseAcrossClosedIndirectMemoryRouteAlternatives` in [`class_recovery_memory_state_route_tests.cppm`](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm). The caller's unresolved target register is covered by a query-local overlay naming two candidate writers. Each writer stores through the same receiver-relative `+0x10` field. The test requires two distinct STORE values, two separate target-qualified exact `[0,32)` memory relations into the caller LOAD, MAY strength on both edges, f32 upper requirements on both source values with reader provenance, two validated indirect hops, and no `same_type` relation between the values.
- The paired reports are [`ClosedIndirectMemoryRouteAlternativesCarryTypeUse.md`](../services/class-recovery/tests/reports/semantic_model/ClosedIndirectMemoryRouteAlternativesCarryTypeUse.md) and [`ClosedIndirectMemoryRouteAlternativesCarryTypeUse.md`](../services/class-recovery/tests/reports/global_dfg/memory/ClosedIndirectMemoryRouteAlternativesCarryTypeUse.md). The call graph displays both listed candidates; the semantic relation diagram shows both STORE-to-LOAD edges with distinct target guards and MAY certainty. The test directory guide links both reports in [`tests/README.md`](../services/class-recovery/tests/README.md).
- Review found a report-scope limitation: the raw Global DFG backward slice from the caller LOAD reaches the CALLIND memory-effect node and remains partial at `no_caller_for_implicit_entry`; it does not expand the semantic memory-state routes into the two callee STOREs. The semantic-model relation view shows both routes correctly. The report therefore does not claim that raw Global DFG traversal itself crossed this memory effect.

## Problems and Resolutions

- **Compile failure:** `FunctionKey` supports equality but not ordering, so `std::ranges::sort` could not be used to compare the overlay's candidate keys. The test now checks that each expected key occurs exactly once without depending on candidate ordering.
- **Traversal visibility boundary:** Raw Global DFG traversal does not display these interprocedural memory routes even though the PSM has exact memory-state route facts and derives both relations. This is not a false edge in the report: the raw slice labels the memory effect and stops at its explicit frontier. Exposing memory-state source alternatives directly in Global DFG value-flow traversal remains a separate open capability.

## Validation

- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsTypeUseAcrossClosedIndirectMemoryRouteAlternatives` — first attempt failed during compilation at the key sort; after the membership assertion fix, rerun passed the filtered GoogleTest and loader-identity CTest entries (2/2), total command time 28.05 seconds and CTest time 0.51 seconds.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsTypeUseAcrossClosedIndirectMemoryRouteAlternatives` — passed both CTest entries (2/2), with the GoogleTest assertion covering both target routes and report snapshot equality. Total command time was about 127 seconds due to CMake/vcpkg reconfiguration and a 43-unit module rebuild; CTest took 0.27 seconds.
- `node services/class-recovery/tests/mermaid_validation/validate_mermaid_reports.mjs build/test-reports/class_recovery services/class-recovery/tests/reports services/global_dfg/tests/reports services/global_dfg/tests/simple_class_recovery/reports` — passed; parsed 6,624 diagrams across 909 Markdown reports in about 37.6 seconds.
- `rg -n -i "Model identity|Rule set|program-semantic-model\.rules\.v[0-9]+|psm-model-sha256" <the two new reports>` — no matches (expected exit code 1), confirming no volatile model/rule identifiers.
- The preceding indirect-route milestone's residual-target negative and single closed-target positive VERIFY tests remain passing from the prior checkpoint. No production source changed in this follow-up. The full Class Recovery suite was not run.

## Performance and Process Reflection

- Wall-clock duration: approximately 13 minutes 38 seconds, from 02:58:54 to 03:12:32 UTC.
- Investigation, fixture construction, and report review took about 5 minutes; compiler/build waiting took about 4 minutes for the failed initial REWRITE, 28-second passing REWRITE, and 127-second VERIFY rebuild; Mermaid validation took about 38 seconds. Remaining time was used for report/docs updates and inspection. Durations are rounded from command-runner elapsed times.
- The new test ran once in REWRITE and once in VERIFY. The first REWRITE failed for a test-code ordering assumption; a direct membership assertion fixed it. Focused validation was appropriate because this change adds test coverage for behavior already implemented in the service and does not modify production source. The earlier 26-test memory-state/type-capability regression filter passed in the previous checkpoint.
- The full Mermaid validator is comparatively expensive but was run after report generation because the test adds both semantic and raw Global DFG diagrams. A production-only regression filter was not repeated because this checkpoint made no production changes.

## Final Outcome

- Verified that two exhaustively listed indirect writer candidates retain separate MAY STORE-to-LOAD relations and independently receive caller f32 type-use evidence, without nominal type unification.
- Added and verified the integration test, paired categorized reports, and test README entry. Mermaid parsing passes across the complete categorized report corpus.
- The PSM relation diagram correctly visualizes both alternatives. The raw Global DFG value-flow traversal still stops at the CALLIND memory-effect boundary; making that API traverse memory-state routes remains a separate important plan item.
- No commit was made. The broader P5 type solver, scattered range maps, residual multi-target combinations, raw DFG memory-effect traversal, P2/P10/P12 and L11 gates remain open.
