# Execution Report: Compact Relation Provenance Bundles

## Task Statement

Continue implementing the Program Semantic Model (PSM) and class-recovery design in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. The service must build a whole-program semantic index from Global DFG without preselected roots; preserve stable process-independent identity and provenance; aggregate value, type, object-field, pointer, guard/discriminator, memory, virtual-dispatch, packed-bit, and semantic-tag evidence across functions; propagate facts incrementally and conservatively; use bounded compact storage suitable for large binaries; expose useful query contracts; retain observability; and validate the design against its unit, integration, stress, and supplied-fixture cases.

This increment addresses one remaining P10 storage gap: preserve the groups of source occurrences emitted together for each original relation derivation, while retaining the legacy flat support union for compatibility. Store bundles in compact flat arenas; preserve them through relation coalescing, query-index spill, snapshot encode/decode, and stable identity; and mark legacy snapshots whose bundle grouping was not recorded as unknown. Add focused tests, documentation, telemetry, report regeneration, and a checkpoint commit. These bundles are grouped provenance only: they must not be presented as a complete proof DAG or as defining logical AND/OR proof semantics. The overall PSM objective remains active until the other plan items and validation gates are complete.

## Execution Timeline

- **2026-10-23 15:19:49 UTC:** Started this P10 increment after checkpoint `2a7921b6`.
- **Approx. 15:20–15:28 UTC:** Inspected remaining P10 payloads and relation canonicalization. Selected producer-grouped occurrence provenance as a minimal lossless step before defining rule-aware proof recipes.
- **Approx. 15:28–15:38 UTC:** Added compact relation bundle descriptors and occurrence arenas, value/view access, append rebasing, spill accounting, canonical grouping, stable identity hashing, schema-v46 persistence, legacy migration behavior, documentation, and tests.
- **Approx. 15:38–15:47 UTC:** Focused compilation exposed a dangling-range-view use and then a value/view API mismatch; both were corrected. A report rewrite run updated generated report fixtures, but its terminal result was not recoverable after the execution session disappeared.
- **Approx. 15:47–15:49 UTC:** Full verification found two migration assertions that assumed a new-schema identity could survive loss of grouped provenance. Updated the tests to check identity recomputation for the older information set.
- **2026-10-23 15:50 UTC:** Focused migration tests, full Class Recovery verify, Mermaid report validation, and `git diff --check` passed. Added this milestone to the design plan and completed this execution report.

## Implementation Details

- Added `SemanticRelationSupportBundle`, grouped bundle fields, and compact relation row/view accessors in [`class_recovery.cppm`](../core/contracts/class_recovery.cppm). Existing consumers can still materialize the flat, sorted support union.
- Extended relation storage with fixed-size bundle descriptors and flat occurrence handles. The arenas participate in byte accounting, bulk append rebasing, backing/release, view materialization, and copy-on-write.
- Relation canonicalization now retains and deduplicates each original producer's bundle while coalescing equivalent relation rows. It deliberately does not infer rule premise logic from those groups.
- Updated stable model identity to include bundle grouping for models that carry grouped rows. New snapshots use schema v46. Snapshots before v46 preserve their flat support handles and mark bundle coverage unknown; decoding refreshes the model ID and its memory-state epoch for the migrated contents.
- Added snapshot validation for bundle bounds, ordering, duplicates, and consistency with the flat support union. Added two spill segments and bounded telemetry for bundle rows and support handles.
- Added storage, spill, snapshot round-trip, malformed-v46, legacy-v45, and migration expectations. Refreshed generated reports for the new model identity; the representative report diffs show identity changes, while Mermaid validation checks report graph syntax.
- Updated [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), contract/service/test READMEs, and this report.

## Problems and Resolutions

- **Dangling range view during the first focused build:** `std::ranges::find_if` over a temporary transformed `views()` range yielded a dangling iterator type. Kept the owner alive for the search and used a stable view instead. The compile attempt failed before tests ran.
- **Owner/value API mismatch in the next compile attempt:** the owning relation type exposes `support_bundles`, whereas `support_bundle_rows` belongs to the compact view. Updated the code to use the correct representation. The compile attempt failed before tests ran.
- **Two first-pass full-suite migration failures:** `ExternalMemoryNoWriteContractPreservesAndExportsCurrentState` and `SnapshotPreservesAndDrainsPointerDeltaWorklist` expected schema-44/43 snapshots to keep the schema-v46 identity. Those schemas do not carry bundle grouping, so decoding correctly computes the identity of the less informative migrated model and updates its memory epoch. Corrected the test expectations to verify that behavior. The full verify then passed.
- **Report rewrite session result unavailable:** the `--snapshot-mode=rewrite` execution session was lost before its final status could be read. Git showed generated report files had been rewritten; a subsequent complete `--snapshot-mode=verify` passed, including Mermaid validation. No rewrite pass is claimed as independently verified.
- **One exploratory file-read command used a nonexistent spill-test filename.** The spill test is in `class_recovery_tests.cppm`; this was a command-selection mistake and did not alter files.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=ProgramSemanticModelRelationSupportStorage.*:ClassRecoverySnapshotTest.RoundTripsRelationSupportBundlesAndMarksLegacyGroupingUnknown:ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping --snapshot-mode=verify` — focused storage/snapshot/spill selection passed; CTest 2/2, including Mermaid validation. The final clean focused run took about 39 seconds in the test phase; compilation and wrapper setup added about 20 seconds.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.ExternalMemoryNoWriteContractPreservesAndExportsCurrentState:ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist --snapshot-mode=verify` — migration regressions passed; CTest 2/2. Total wrapper execution was about 42.5 seconds; CTest reported about 20.5 seconds.
- `.\build.bat class_recovery --test --snapshot-mode=verify` — full final verify passed; CTest 2/2. The Class Recovery executable ran 210 cases (209 passed, one process-quota worker intentionally skipped); Mermaid validation passed. CTest took 57.37 seconds and the wrapper took about 57.6 seconds with no rebuild.
- The same full verify command was run once before the migration-test fix. It failed after roughly 134 seconds including the first broad test-module rebuild: 207 cases passed, one was skipped, and the two migration assertions above failed. Mermaid validation itself passed in 18.29 seconds.
- The focused relation storage selection had two failed compile attempts followed by successful runs; a passing run was repeated after removing a `nodiscard` warning. The initial build attempt failed on the dangling view; the next failed on the value/view member mismatch.
- `git diff --check` — passed in about 1.2 seconds. Git emitted only line-ending normalization warnings for files using LF in this Windows worktree.
- The report rewrite command was attempted once; its terminal completion status was unavailable. The complete report verification above is the recorded validation result.

## Performance and Process Reflection

- **Elapsed time:** approximately 31 minutes from task start through final verification and documentation update.
- **Estimated work allocation:** about 8 minutes investigation/design, 11 minutes implementation/review, 10 minutes building and test execution, and 2 minutes report/plan updates. These are estimates from the task timeline and command durations, not profiler measurements.
- **Validation frequency:** the focused storage/snapshot tests were exercised through two compile failures and two successful runs (the final pass removed a compiler warning); the focused migration selection ran once; the full Class Recovery verify ran twice (first failed on two stale expectations, then passed); report rewrite was attempted once but its terminal status was unavailable; `git diff --check` ran once.
- The first full verification rebuilt 37 C++ module test objects after the schema change, accounting for most of its roughly 134-second wall time. The later targeted rebuild compiled two test modules, and the final full verify reused the build with no work.
- A few minutes were lost to two compile-level API issues and to recovering a command result after the execution session disappeared. No dependency setup or parallel-worktree conflicts occurred. One exploratory file-read command targeted a nonexistent file.
- A similar increment would be faster by first writing the ownership/view distinction into the compact-row implementation checklist, and by recording the report-rewrite process result before starting another validation stage. The focused build before the full suite provided useful feedback once the module ownership errors were resolved.

## Final Outcome

- Completed compact grouped relation provenance, schema-v46 snapshot support, legacy grouping uncertainty, stable identity migration, spill/query-index integration, focused tests, telemetry, documentation, and regenerated report artifacts.
- Focused tests and the full Class Recovery verify pass. The 298 modified report fixtures were regenerated for identity changes; Mermaid report validation passed.
- The implementation does **not** yet provide a rule-aware proof DAG, AND/OR premise semantics, shared proof-node deduplication, durable compact-generation publication, source-body-eviction query equivalence, strict mapped-page working-set limits, or measured 200,000-function resource bounds. These are documented as remaining P10 work.
- Checkpoint committed with message `Compact relation provenance bundles in PSM`; see repository history for its final hash. The overall Program Semantic Model objective is not complete.



