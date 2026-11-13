# Program Semantic Model Cross-Call Memory Traversal

## Task Statement

Continue the Program Semantic Model implementation after checkpoint `d35893d0`. Investigate and close the known gap where a backward Global DFG slice from a caller-side memory LOAD does not expose the callee STORE fragments that the memory-state resolver uses to construct the value. Determine how to represent memory-resolved call/return provenance in traversal without misreporting computed dependencies as exact copies. Preserve branch guards, exact source and destination byte/bit ranges, invocation routes, and unresolved alternatives. Add focused tests and report coverage, including a fixture with mutually exclusive partial writes when appropriate; add bounded telemetry and documentation for any new runtime behavior. Validate the affected feature while keeping the larger Program Semantic Model goal active.

## Execution Timeline

- 2026-10-20 14:16:49 UTC — Started immediately after committing the prior G07 memory-state increment as `d35893d0`.
- 2026-10-20 14:18–14:25 UTC (approx.) — Inspected the value-flow resolver and added a focused assertion for caller LOAD traversal. The first run showed `unknown_memory_effect` from the coarse slice preventing exact range-resolved source fragments from being emitted.
- 2026-10-20 14:25–14:31 UTC (approx.) — Added a resolver-backed route path. The first compile exposed a policy-type mismatch at `target_keys_locked`; corrected the call to pass the query policy. The next focused run passed and emitted both callee STORE fragments.
- 2026-10-20 14:31–14:36 UTC (approx.) — Probed forward traversal from each callee STORE's constant source. The query returned only the local source-to-STORE relation, revealing that the service has no reverse interprocedural memory-use index. Removed the incorrect expectation that this traversal already reached arbitrary callers and recorded it as follow-up work.
- 2026-10-20 14:36–14:42 UTC (approx.) — Extended the fixture to check forward flow from the caller seed instead. Replaced an unavailable test helper after a compile failure, preserved the two branch-specific untouched byte ranges, and asserted aggregate span counts for both traversal directions.
- 2026-10-20 14:42–14:45 UTC — Re-ran the focused test in snapshot rewrite mode, the complete registered Class Recovery checks in verify mode, and a focused Global DFG partial-memory-fragment regression. All final checks passed.

## Implementation Details

- Updated [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) so a range-aware memory query can defer a coarse `unknown_memory_effect` frontier when it is the only raw-slice frontier. Exact resolver alternatives are then checked at each reached LOAD; unresolved memory alternatives still become explicit incomplete results.
- Added resolver-proven call-prefix reconstruction for exact STORE provenance. The route is accepted only when each call boundary exists, the invocation order matches the destination-to-source function chain, and each target is present in the pinned query target set. Generated transitions retain the STORE/CALL/LOAD witnesses, the branch guard, exact source/destination bit ranges, and resolver certainty.
- Extended [class_recovery_memory_state_route_tests.cppm](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) to assert backward flow from a caller LOAD reaches both mutually exclusive callee STORE sources, and forward flow from the caller seed preserves exactly the branch-specific bytes that each STORE leaves untouched. It also checks that both public query spans report transitions and complete status.
- Rewrote the paired [Global DFG traversal report](../services/class-recovery/tests/reports/global_dfg/control_flow/InterproceduralBranchingPartialWritesRetainAlternatives.md). The backward graph shows both callee sources and their call-site witnesses. The forward graph shows the two guarded caller-seed ranges. Mermaid validation passed.
- Updated [services/global_dfg/README.md](../services/global_dfg/README.md) to explain range-aware route reconstruction and state the current arbitrary-callee-STORE forward-start limitation.
- The ordinary `backward_slice` remains coarse and reports its unknown-memory frontier. This change is specific to the transparent bit-range value-flow API, whose resolver has range-specific evidence.

## Problems and Resolutions

- **Coarse slice blocked precise memory traversal.** The initial focused test was incomplete with `unknown_memory_effect` and exposed no callee STORE transition, despite the memory resolver having exact branch-local fragments. The implementation now defers only the coarse memory-only frontier and lets the selected LOAD's range-aware resolution decide completeness.
- **Call-target validation used the wrong policy type.** Compilation rejected passing `GlobalDfgValueFlowPolicy` to `target_keys_locked`, which requires `GlobalDfgQueryPolicy`. The route validator now passes `&policy.query`; the focused build passed.
- **Forward traversal from a callee STORE origin does not yet reach arbitrary caller LOADs.** A direct probe returned only the local constant-to-STORE transition. The current public forward worklist lacks a reverse interprocedural memory-use index. The fixture now accurately checks forward propagation from the caller seed and records the callee-origin case as the next implementation step.
- **Unavailable test lookup helper.** A test compile failed because `find_value` was not accessible in this test module. Replaced it with a range-based search over graph values.
- Intermediate failing attempts were retained in this report: the initial assertion failure, the policy mismatch compile failure, the unsupported callee-STORE forward expectation, and the unavailable-helper compile failure. Approximate durations and final command timings are listed below; the initial assertion run duration was not retained by the session summary.

## Validation

- `.\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryMemoryStateIntegration.KeepsInterproceduralBranchWriteAlternativesSeparate` — **passed**, 2/2 CTest entries (test binary and Mermaid validation), 36.2 seconds wall clock including incremental build; CTest itself took 24.53 seconds.
- `.\build.bat class_recovery --test --snapshot-mode=verify` — **passed**, 2/2 CTest entries; test binary took 16.12 seconds, Mermaid validation took 25.51 seconds, CTest total was 42.08 seconds, and the command took about 137 seconds including reconfiguration and compilation.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.CallsiteNestedStackAddressTranslationComposesPartialByteFragments` — **passed**, 1/1 CTest entry, 66.3 seconds wall clock including compilation; selected test took 0.08 seconds.
- `git diff --check` — **passed**. Git reported expected LF-to-CRLF working-copy notices for repository files; no whitespace errors were reported.
- Validation was focused on Global DFG and Class Recovery because they contain the changed service and its consumers. The full project test suite was intentionally not run.
- Earlier failed validation attempts in this increment: the initial backward-flow test did not find callee STORE edges; a compile attempt had the `target_keys_locked` policy-type error (9.6 seconds); the direct callee-STORE forward-start probe failed after about 40 seconds; and the test-helper compile attempt failed after about 5.8 seconds. Each issue is explained above; the final narrower contracts pass.

## Performance and Process Reflection

- Start time: 2026-10-20 14:16:49 UTC; final validation ended at approximately 14:45 UTC, for about 28 minutes wall clock. The timing includes investigation of the resolver, iteration on the traversal contract, implementation, snapshot review, and repeated module builds.
- Estimated time split: about 9 minutes investigating existing memory routes and test contracts, 7 minutes editing implementation/tests/docs, 9 minutes waiting for builds and Mermaid checks, and 3 minutes reviewing the generated report and writing this execution record. These category estimates are reconstructed from milestone times, not process-profiler measurements.
- Validation counts: one final focused Class Recovery REWRITE command (36.2 seconds); one full registered Class Recovery VERIFY command (about 137 seconds); one focused Global DFG regression command (66.3 seconds); and one final diff check. Several earlier focused attempts failed during contract discovery or compilation; all are disclosed above. The successful full Class Recovery command rebuilt many dependent test translation units because the shared service source changed.
- The first failing forward-origin assumption cost about 40 seconds but identified a real traversal-index gap and prevented the report from implying unsupported behavior. Replacing it with an observed caller-seed forward route gave a useful, valid test without hiding the gap.
- No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. The main time cost was rebuilding large C++ module test executables after source changes. A faster next iteration would separate source/API changes from report-only changes and reuse focused targets until the final verification milestone.

## Final Outcome

- Completed this increment: transparent backward value flow from a caller LOAD now reconstructs exact, guarded callee partial-STORE fragments through validated call routes; caller-seed forward flow preserves branch-local surviving ranges; spans and report snapshots are checked; all final focused validations pass.
- Intentionally deferred: starting a forward query at an arbitrary callee STORE and discovering caller-side LOAD consumers. That requires a reverse interprocedural memory-use relation, which is the next planned increment.
- Remaining risk: the new query behavior relies on exact resolver provenance, explicit byte order for scalar projection, and bounded target-aware call routes. General pointer alias analysis and arbitrary MemorySSA remain outside this change.
- The broader Program Semantic Model goal remains active.
