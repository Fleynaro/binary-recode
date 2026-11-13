# P10 Spillable Fact-Table Continuation

## Task Statement

Continue the active implementation of the Program Semantic Model and class-recovery service described in [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), including the required Global DFG contracts, whole-program analysis, compact persistent facts, observability, and stress-fixture tests. Preserve interprocedural, contextual, packed-bitfield, virtual-dispatch, recursion, type-evidence, and semantic-tag behavior. Continue P10 from checkpoint `de4d2caa`; implement and validate the next bounded fact-table family while keeping the overall PSM goal open until all planned requirements are complete.

## Execution Timeline

- 2026-10-23 12:29:29 UTC — Started from a clean `re/global-isolated-dfg` worktree at checkpoint `de4d2caa`; the preceding exact-value-group compaction had passed its focused and full Class Recovery checks.
- 2026-10-23 12:29–12:35 UTC (estimated) — Inspected P10, `SemanticDomain`, snapshot batching, model identity, tag propagation, spill mapping, builder telemetry, and existing storage/spill tests. Chose semantic quantity domains as the next bounded family because each previously owned nested member and rule vectors, with only three stable built-in rules.
- 2026-10-23 12:35–12:44 UTC (estimated) — Added compact rows/arenas, typed rules, snapshot and batch-range support, spill integration, query/build migration, and construction/snapshot/spill assertions.
- 2026-10-23 12:44–12:47:33 UTC — First `build.bat class_recovery --test` attempt failed during test compilation after 213.5 seconds. The new round-trip assertions passed a decoded `shared_ptr` instead of dereferencing it to the model.
- 2026-10-23 12:47–12:48 UTC (estimated) — Corrected the test's model argument; production modules had already compiled successfully during the first attempt.
- 2026-10-23 12:48–12:54:17 UTC — Second `build.bat class_recovery --test` run completed in 389.0 seconds. The build and both registered CTest entries passed: 205 GoogleTests passed, one process-quota worker was intentionally skipped, and Mermaid validation parsed 4,835 diagrams across 674 Markdown reports.
- 2026-10-23 12:54–12:55 UTC — Expanded the compact-storage test to exercise all three rule-code mappings.
- 2026-10-23 12:56–12:59:55 UTC — Filtered `build.bat class_recovery --test` passed in 228.1 seconds: the semantic-domain storage case passed and Mermaid validation parsed successfully.
- 2026-10-23 13:00–13:06:57 UTC — Final review removed one avoidable decoded-member copy by moving the snapshot batch's member buffer into the compact appender. Rebuilt the affected Core/service/test modules and ran the semantic-domain storage plus arithmetic snapshot-round-trip cases; the focused wrapper passed in 417.3 seconds, including Mermaid validation.

## Implementation Details

The model now stores semantic quantity domains as fixed `(id, member_offset, member_count, rule_offset, rule_count)` rows, with flat occurrence-member and typed-rule arenas. The owning `SemanticDomain` remains available at value-oriented boundaries. Rule codes map to the same canonical snapshot strings: `copy.same-width.bits.v1`, `float.constant.quantity_update.v1`, and `integer.constant.quantity_update.v1`.

The builder counts final domains, members, and rules before reserving the three destination tables. It moves each sorted staging member vector through the flat appender and keeps the small rule-code slice on the stack. Snapshot decode likewise moves its bounded row-batch member vector into the flat appender rather than duplicating that payload. Model identity reads the same canonical rule spellings as before. Tag traversal now follows the compact member ranges. Snapshot JSON remains `{id, members, rules}`; decode validates canonical ranges and rule codes, and streamed batches rebase both arenas while retaining generation-global IDs.

The shared model spill mapping now includes the domain rows, member arena, and rule arena. Spill telemetry reports backing state and row counts, and the empty-table path releases all three resident buffers. Construction tests cover geometric growth, typed-code/name round-trip, materialization, batch rebasing, and generation-ID rejection. The integration fixture checks exact versus computed value membership and snapshot round-trip. The spill test covers budget/cancellation preservation, backing, row reads, and copy-on-write.

Relevant files: [`class_recovery.cppm`](../core/contracts/class_recovery.cppm), [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm), [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm), [`semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm), and [`class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm). The Core and service READMEs were updated for the compact representation.

## Problems and Resolutions

- The first focused build failed because three new snapshot-test comparisons passed the decoded shared pointer rather than the decoded model. Changed those calls to use `**decoded`; the complete Class Recovery build/test wrapper then passed.
- The first compact-storage test version covered COPY and integer updates but not the float rule mapping. Expanded it to cover all three stable rule codes, then rebuilt and ran that focused case successfully.
- Final review found that the value-oriented decode helper copied each bounded snapshot-row member vector into the arena. Changed it to move the temporary member buffer through the same appender, avoiding one transient duplicate of the current domain's member list; focused storage and snapshot-round-trip tests passed afterward.
- No production behavior or snapshot schema mismatch appeared in the successful full feature check. Snapshot shape and canonical rule strings remain unchanged.

## Validation

- `git diff --check` passed three times, each in under two seconds; no whitespace errors were reported.
- `CMAKE_BUILD_PARALLEL_LEVEL=1 .\build.bat class_recovery --test` — run four times. First failed at test compilation after 213.5 s due to the test argument error above. Second passed in 389.0 s: CTest 2/2, 205 passed and one intentional skip out of 206 GoogleTests; Mermaid validation passed with 4,835 diagrams / 674 reports. Third run filtered to the storage test and passed in 228.1 s; its case took 0.07 s and Mermaid validation took 21.29 s. Fourth run filtered to both `ProgramSemanticModelSemanticDomainStorage.FlatMemberAndRuleRangesRetainOrderWithGeometricGrowth` and `ClassRecoveryValueIntegration.DiscoversExactAndComputedRelationsWithoutASelectedRoot`; it passed in 417.3 s, with the filtered GoogleTest executable taking 0.09 s and Mermaid validation 16.36 s.
- No full-project build or test suite was run; the feature-specific wrapper is the narrowest relevant check for this contract change.
- No full-project build or test suite was run; the feature-specific wrapper is the narrowest relevant check for this contract change.

## Performance and Process Reflection

Total active wall-clock time through the last focused run was about 37 minutes, measured from the report's 12:29:29 UTC start to approximately 13:06:57 UTC. Investigation and implementation took approximately 15 minutes before the first build; the exact split was not instrumented. The four wrapper runs took 213.5 s (failed test compile), 389.0 s (full feature tests), 228.1 s (one filtered case), and 417.3 s (two filtered cases after the final move-only fix). The full run's two CTest entries took 89.92 s total (48.33 s for Class Recovery and 40.84 s for Mermaid); the third run's case took 0.07 s and Mermaid took 21.29 s; the final filtered run took 0.09 s for the test executable and 16.36 s for Mermaid. One build job kept peak compiler memory bounded. Changing the public Core model contract forced dependent test modules to rebuild; the final helper adjustment also caused a 417-second dependency rebuild, so future compact-row families should finish design, fixtures, and migration coverage before triggering that broad compile. No parallel agents, worktree conflicts, rebases, or blocked files occurred. No runtime/memory benchmark was performed; structurally, each domain row replaces nested vector/string ownership with a 40-byte fixed row plus 4-byte member handles and 1-byte rule codes, while avoiding per-domain member/rule arena allocations and string objects. Actual savings depend on member/rule counts and allocator overhead.

## Final Outcome

The semantic-domain storage family and its service, identity, snapshot, tag-propagation, spill, documentation, and test paths are implemented and validated. The full Class Recovery suite passed before the final move-only refinement; afterward, the storage and arithmetic snapshot-round-trip cases passed under the focused wrapper. P10 and the complete Program Semantic Model objective remain active: other high-volume provenance/context/fact tables, bounded durable-generation storage, source-body-eviction/query equivalence, and the 200,000-function resource gate still require implementation or verification.
