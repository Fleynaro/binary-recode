# Program Semantic Model: Interprocedural Memory Routes

## Task Statement

Continue the full Program Semantic Model implementation described in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The overall objective is a compact, deterministic semantic index over Global DFG that supports type and class recovery, packed fields, contexts and guards, semantic tags, call effects, and the required stress fixture, reports, telemetry, and tests. This continuation follows checkpoint `f874fdb4` and addresses the next open P4/G07 memory-flow capability: expose exact ordinary field stores from installed direct/transitive callees through Global DFG memory resolution, retain call routes and uncertainty, and add tests, categorized reports, telemetry, and documentation. The broader plan must continue after this slice; this task is not the overall completion gate.

## Execution Timeline

- 2026-10-20 10:10 UTC — Began the continuation after checkpoint `f874fdb4`.
- 2026-10-20 10:12 UTC — Confirmed Global DFG already returns cross-function memory fragments with nested invocation guards, while Class Recovery only projected same-function STORE sources for ordinary field reads.
- 2026-10-20 10:12–10:30 UTC (approx.) — Implemented bounded call-effect summaries and cross-function source projection; added exact and residual-target fixtures, reports, telemetry assertions, snapshot compatibility updates, documentation, and v24 rule identity.
- 2026-10-20 10:30–10:33 UTC (approx.) — Fixed focused-test issues: missing fixture endianness, raw-source provenance shape, unresolved-remainder certainty, and separation of fact-path completeness from durable route-binding completeness.
- 2026-10-20 10:33–10:34 UTC — Full Class Recovery snapshot REWRITE succeeded; all 153 GoogleTests and Mermaid report validation passed.
- 2026-10-20 10:34–10:36 UTC — Full snapshot VERIFY succeeded after the REWRITE; final output shows CTest 2/2 passed, 153 GoogleTests passed, and 4,561 Mermaid diagrams parsed across 632 Markdown reports.
- 2026-10-20 10:36 UTC — Reviewed change scope and `git diff --check`; prepared the checkpoint commit.

## Implementation Details

- Extended current-memory projection in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) with a bounded may-write call summary. Installed target snapshots are queried once per call; unresolved/residual targets, unavailable summaries, targets outside the staged body inventory, and query-budget exhaustion conservatively keep the caller open to memory effects. A reverse caller worklist propagates local or possible writes through the known call graph.
- Ordinary and packed LOAD candidate discovery now includes callers whose callees may write. Exact ordinary sources are accepted only when the staged function body and graph revision match the referenced Global DFG node, the STORE covers the complete container, and both byte orders are known and equal. The source STORE is reconstructed from provenance when Global DFG exposes the source SSA value without an explicit memory component.
- Retained call-context guards become durable invocation routes ordered from the memory read toward the source STORE. If a call has a residual target or the resolver returns an unresolved remainder, known alternatives are represented as MAY and the memory fact stays incomplete. Route binding remains independent from whether the memory query itself found a complete set of source paths.
- Bumped the default semantic rule identity from v23 to v24 and retained durable identity compatibility for prior versions in [class_recovery.cppm](../core/contracts/class_recovery.cppm) and the service. Updated snapshot migration/compatibility tests, telemetry expectations, and the stress-test current-version assertion.
- Added [class_recovery_memory_state_route_tests.cppm](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) cases for an exact ordinary field STORE across a direct call and for a known STORE beside a residual target. They check source operation, full-width bit mapping, callsite and typed caller-context binding, MAY certainty under residual targets, incomplete frontiers, snapshot round-trip, and projection span attributes.
- Generated paired raw Global DFG and semantic-model reports in `services/class-recovery/tests/reports/global_dfg/control_flow/` and `services/class-recovery/tests/reports/semantic_model/`. The two new scenarios have their own report pairs; all existing report baselines were regenerated for rule v24. The CTest Mermaid validator parses the complete report corpus.
- Updated [service README](../services/class-recovery/README.md), [tests README](../services/class-recovery/tests/README.md), and the design plan’s continuation notes to describe the capability and its current boundary. This remains a focused P4/G07 increment, not a complete general memory-state solver.

## Problems and Resolutions

- **Call route binding initially changed semantic memory-fact completeness.** A full REWRITE run failed `TargetMutationEpochsRetractStaleSupportOnFixedGraphs` and two telemetry assertions. Root cause: route-binding failure had been folded into the completeness of the Global DFG memory result, though those describe different evidence. Reverted that coupling; the binder still records an incomplete model/frontier for binding failure, while the memory fact follows the resolver’s completeness. Updated the two log-string expectations. The focused suite and final full runs passed.
- **New fixtures initially produced `unknown_memory_endianness`.** The test inputs did not identify byte order, so exact byte-to-bit mapping could not be claimed. Added explicit little-endian metadata to both fixture graphs.
- **Global DFG sometimes reports the source SSA node without an explicit memory component.** The initial test expected the memory component form only. The projection now also inspects source provenance and admits a STORE only when its owning graph revision and full-width mapping are validated.
- **A residual-target fixture initially expected a listed source to be MUST.** A known alternative may remain individually exact while the whole query has an unresolved remainder. The semantic projection now downgrades listed alternatives to MAY when the query remainder is unresolved and preserves an open frontier.
- **The first new-test compilation had two API-shape errors.** Passed a shared pointer where a graph reference was required and used a nonexistent bit-mapping member name. Corrected the test to pass the graph and assert `source_value_bits`.
- **Snapshot churn:** upgrading the rule vocabulary intentionally changed existing golden reports. The full Class Recovery REWRITE regenerated the report corpus, then VERIFY confirmed the new baselines. Git emitted expected LF-to-CRLF working-copy warnings; `git diff --check` exited successfully.
- **A broad wrapper invocation was invalid.** `build.bat class_recovery` was rejected because it tried to target a nonexistent `class_recovery_tests` target. Subsequent validation used the module-local `services/class-recovery/build.bat` wrapper, which is the documented test entry point.

## Validation

- Focused rewrite command (run once):
  `services/class-recovery/build.bat --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryTargetOverlayIntegration.TargetMutationEpochsRetractStaleSupportOnFixedGraphs:ClassRecoveryStress.PackedCurrentMemoryAlternativesRetainBitRanges:ClassRecoveryStress.OrdinaryFieldReadRetainsExactComputedStoreSource:ClassRecoveryMemoryStateIntegration.ProjectsOrdinaryFieldStoreAcrossDirectCall:ClassRecoveryMemoryStateIntegration.KeepsOrdinaryCalleeStoreBesideResidualTarget`
  Result: CTest 2/2 passed (Class Recovery test executable and Mermaid validation). Exact wall duration was not retained in the handoff notes.
- Full Class Recovery rewrite (one successful run after fixes):
  `services/class-recovery/build.bat --test --snapshot-mode=rewrite`
  Result: 153 GoogleTests passed; Mermaid validation parsed the complete report corpus. CTest total was 37.87 seconds (GoogleTests 15.68 seconds; Mermaid validation 22.17 seconds). An earlier full REWRITE failed before the completeness fix; the three failing tests and root cause are documented above. Its exact duration was not retained.
- Full Class Recovery verification (one run after rewrite):
  `services/class-recovery/build.bat --test --snapshot-mode=verify`
  Result: CTest 2/2 passed; GoogleTests reported 153/153 in 10.80 seconds; Mermaid validation parsed 4,561 diagrams across 632 Markdown reports in 17.24 seconds; CTest total 28.16 seconds. Including cache reconfiguration/rebuild, observed wall time was approximately 86 seconds based on the command session waits.
- `git diff --check`: exit code 0. Git printed only the expected working-copy line-ending notices.
- Final diff scope before commit: 281 tracked files changed (272 report baselines and 9 source/documentation files), plus 5 new files (four report baselines and this task report). The large baseline count is caused by the v24 rule identity change; no unrelated implementation area was intentionally modified.

## Performance and Process Reflection

- Total wall-clock time was approximately 26 minutes, from 10:10 to 10:36 UTC.
- Estimated time allocation: investigation 6–8 minutes; implementation and fixture/report work 11–13 minutes; builds, tests, and waiting 5–7 minutes. These are approximate because the previous turn did not preserve per-edit timing.
- The focused five-case rewrite was run once and used to resolve the new projection behavior before the full suite. The full suite was run in REWRITE once after fixes and then in VERIFY once. Reconfiguring between snapshot modes caused a rebuild, so running both modes consecutively was necessary to validate both golden generation and reproducibility, but it cost roughly 86 seconds for VERIFY including the rebuild.
- One earlier full REWRITE failed due to a modeling mistake in route completeness, not an environment issue; one initial focused compile and two fixture assertions also failed and were corrected. The invalid broad wrapper command and missing `.` invocation were command/setup retries. No parallel agents, separate worktrees, rebases, blocked files, or duplicated implementation were involved.
- A similar continuation would be faster if the focused test duration and failed-run output were captured in the task log immediately, and if snapshot-mode regeneration were scheduled only after schema/rule identity changes were finalized.

## Final Outcome

- Implemented and validated exact direct/transitive-callee ordinary-memory source projection for the bounded current-memory slice, including uncertainty-preserving behavior for residual call targets.
- Added tests, telemetry coverage, paired categorized reports, compatibility updates, and synchronized documentation. Full Class Recovery REWRITE and VERIFY both passed; the verified corpus parsed 4,561 Mermaid diagrams across 632 reports.
- Committed as a continuation checkpoint after the prior `f874fdb4` checkpoint; the commit ID is recorded in the final response.
- Remaining work: P4/G07 still needs general byte/bit-aware memory epochs, alias-sensitive strong/weak updates, lifetime/activation identity, stack/TLS/global state coverage, opaque-call clobber modeling, and broader memory fixtures. P5 onward and scale/release gates also remain open in the design plan. Continue with the next highest-value open plan item; do not mark the overall Program Semantic Model objective complete.
