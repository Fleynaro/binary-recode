# PSM Next Scale Gate

## Task Statement

Continue implementing the complete Program Semantic Model / Class Recovery objective in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Inspect the current worktree and plan evidence, identify a concrete incomplete storage/scale gate with actionable implementation work, and complete the next bounded increment without narrowing the overall goal. Preserve the supplied stress-fixture requirements, Global DFG contracts, durable compact index behavior, observability, and test expectations. Add or update focused tests and documentation for any implementation change, run the narrowest relevant validation, and keep the overall goal active until every planned requirement is proven complete.

## Execution Timeline

- 2026-10-24 12:09:59 UTC: Created this report before the next plan audit and implementation.
- 2026-10-24 12:11 UTC (approx.): Audited open acceptance checkboxes. The P10 spill gate is still unchecked; context descriptors and proof arenas remain in the primary mapping after the preceding type, relation, node, and memory-state increments.
- 2026-10-24 12:13 UTC (approx.): Selected fixed `SemanticContextFactRow` descriptors as the next bounded family. Audited `view()`, its five flat arena dependencies, and the mutation/append paths before selecting descriptor-only paging.
- 2026-10-24 12:17 UTC (approx.): Implemented page-backed context descriptors, checked copy-out in `view()`, shared spill/telemetry integration, focused regression assertions, and synchronized docs/design notes.
- 2026-10-24 12:18 UTC: Focused Class Recovery spill/snapshot tests and Core page-access tests passed. A direct GoogleTest rerun also passed both selected Class Recovery cases.
- 2026-10-24 12:19 UTC: Rechecked the worktree diff and finalized this bounded increment's validation record. The larger PSM goal remains active.

## Implementation Details

- Audit evidence: the plan's P10 gate remains unchecked. `SemanticContextFactTable::view()` previously referenced `rows_[index]` directly, while its predicate, caller-alternative, typed-predicate, route, and route-predicate spans depend on contiguous primary arenas. Paging only its fixed descriptor rows is safe once `view()` uses `SemanticRowTable::read()`; paging those nested arenas would require a different lifetime contract for returned spans.
- Added the `page_back_context_rows` spill option, defaulting to enabled. Context descriptors now join the shared aligned fact-page file and the same per-model/process LRU; the five flat arenas remain in the ordinary primary mapping. Cancellation, re-homing, empty-row cleanup, cache-policy validation, span/log telemetry, and aggregate backing classification include the new family.
- Updated `SemanticContextFactTable::view()` in [class_recovery.cppm](../core/contracts/class_recovery.cppm) to copy its descriptor through the checked row API. This keeps its existing view result contract: returned strings and spans still reference stable non-paged generation-owned arenas. Mutation still detaches all segments through the existing copy-on-write path.
- Added assertions to [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) for paged descriptors, primary-mapped guard/text arenas, telemetry, and the existing owning-read/COW checks. Updated Core, Class Recovery, and service storage docs plus the P10 continuation in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The direct descriptor indexing in `view()` would throw for page-backed rows. The fix routes only that small fixed record through checked `read()` and leaves all currently returned spans on their stable contiguous arenas. No contract or snapshot shape change is required.
- The full P10 gate remains open after this increment: guard/context/proof arenas, additional authoritative tables, body-eviction equivalence, whole-model working-set bounds, and scale measurements are not covered by descriptor paging.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent` — passed (CTest target 19, exit 0; two selected GoogleTests; approximately 236 seconds including incremental compilation of 45 tasks; CTest execution 0.31 seconds).
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent` — passed 2/2 (82 ms total; 23 ms and 59 ms per case). This direct rerun separately confirmed the selected test binary after the build wrapper completed.
- `.\build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.*` — passed (CTest target 2; 5/5 GoogleTests; 47.4 seconds including build setup; test execution 0.08 seconds).
- `git diff --check` — passed for the current worktree. Git printed existing LF-to-CRLF working-copy notices; no whitespace errors were reported.
- The complete Class Recovery suite and the 200,000-function RSS/throughput gate were not run. This increment changes only one paging family, so focused spill/snapshot and Core page-contract checks were used; the full P10 and baseline-scale gates remain explicit follow-up work.

## Performance and Process Reflection

The task took about 9 minutes wall-clock from 12:09:59 to 12:19 UTC. Estimated active investigation took about 2 minutes, editing and documentation about 4 minutes, and validation/build waiting about 3 minutes. The Class Recovery build/test wrapper was run once; the two selected tests were then run once directly (82 ms) as a low-cost confirmation. The Core build/test wrapper was run once. No full suite was repeated, and no expensive benchmark was attempted because the change does not establish whole-model RSS or baseline throughput. There were no agent/worktree conflicts, setup failures, or retry time lost. For the next storage family, first identify every direct row access and returned-span lifetime before editing; that boundary check kept the context migration localized and avoided a public contract change.

## Final Outcome

The fixed `SemanticContextFactRow` descriptor segment now shares the existing page-backed fact file and bounded caches, while context payload arenas remain in stable primary-mapped storage. Focused Class Recovery and Core page tests pass, and the spill behavior is documented. This does not complete P10 or the overall objective: nested context/proof arenas, additional authoritative tables, source-body eviction equivalence, hard whole-model working-set accounting, and representative 200,000-function resource/throughput validation remain open.
