# P10 Indirect-Target Payload Paging

## Task Statement

Continue implementing the Program Semantic Model objective in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Audit the remaining indirect-call target facts and their provenance payload, determine which fixed and nested segments can use the existing bounded page cache without allowing references to evictable pages to escape, and implement the next safe storage increment. Add focused storage and semantic-parity tests, update documentation and the design-plan evidence, run the narrowest relevant validation, and keep the overall objective active until all planned gates are complete.

## Execution Timeline

- 2026-10-24 12:42:00 UTC: Created this report before auditing CALLIND target storage.
- Audited the indirect-call fact table and confirmed it contains fixed descriptors, five nested numeric payload segments, a numeric address-space dictionary, and stable text bytes; public views previously exposed spans over all those segments.
- Added page-backed range ownership to views and included the CALLIND descriptor/provenance segments in the shared spill cache. Kept address-space text in stable mapped storage.
- Added page-backing, copied-view lifetime, full value-parity, opt-out, and telemetry assertions; updated the Core/service docs and P10 continuation record.
- Ran the focused spill build/test twice while refining the checked dictionary-size conversion and assertions. Both runs passed; then ran the two selected GoogleTests directly to confirm exactly which cases executed.
- 2026-10-24 12:58:04 UTC: Completed the scoped diff check and this report update. Total elapsed wall time from report creation: 16m04s.

## Implementation Details

`SemanticIndirectCallTargetFactView` now carries shared ownership for numeric ranges copied out of page-backed segments. Its public spans remain safe when cache frames are reclaimed, and copying a view shares the owner rather than pinning cache frames. Resident segments still use generation-owned storage directly. Address-space text remains primary-mapped so returned name views keep their existing stable lifetime.

The spill path pages the CALLIND row, image-read indexes, operation-level target-flow edges, matched function indexes, candidate address rows, and address-space dictionary rows through the existing common cache. It leaves interned address-space text in the primary mapping. The page-cache policy can still be disabled for this family; in that mode the same rows are read from the ordinary mapping. Snapshot and owning public fact shapes are unchanged.

In this model, a “fact” is a canonical semantic observation or derived relation emitted from Global DFG analysis, such as a field access with byte/bit coordinates, a type-use constraint, a points-to or escape observation, a guard/context route, a memory-state alternative, a stable node identity, or CALLIND target provenance. “Authoritative” means these are the model’s canonical persisted/queryable evidence rows; it does not imply every row is certain. Strength (`must`/`may`/hypothesis), guards, provenance, and unresolved frontiers preserve uncertainty. Compact storage uses stable occurrence/group/relation handles and flat payload arenas instead of retaining DFG operation objects or duplicating nested vectors.

Relevant changes: [class_recovery.cppm](../core/contracts/class_recovery.cppm), [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm), [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm), [Core contract README](../core/contracts/README.md), [Class Recovery service README](../services/class-recovery/src/README.md), and [Program Semantic Model design](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- Page-backed row APIs deliberately do not allow references into evictable frames to escape. Returning direct spans for nested CALLIND payload ranges would therefore become unsafe after a cache eviction. The view now copies only the selected numeric ranges into shared view-owned vectors; view copies preserve the owner and no longer need cache leases.
- MSVC reported C4267 when the compact 32-bit address-space range count was passed as `size_t`. Reused the table’s checked compact-coordinate conversion, preserving overflow diagnostics and removing the warning on the successful rebuild.
- One PowerShell inspection command used the Unix `tail` utility (`rg ... | tail -8`) and failed because `tail` is unavailable in that shell. Re-ran the search without the pipe; this was a tooling-only failure (<1 second) and did not affect implementation or validation.

## Validation

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` — run twice. Both focused Class Recovery builds and CTest invocations passed (1/1 registered test target each run); elapsed command times were about 3m22s and 3m21s. The first build surfaced the C4267 warning, which was fixed before the second build. The second build completed without that warning.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` — 2/2 selected GoogleTests passed in 34 ms. This confirms page-backed CALLIND parity/lifetime/telemetry and the opt-out path.
- `git diff --check -- core/contracts/class_recovery.cppm core/contracts/README.md services/class-recovery/src/semantic_query_index_spill.cppm services/class-recovery/src/README.md services/class-recovery/tests/class_recovery_tests.cppm todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` — passed. Git printed its configured LF-to-CRLF notices for touched files; no whitespace errors were reported.
- No full Class Recovery or repository suite was run; validation was intentionally limited to the spill tests affected by this storage change.

## Performance and Process Reflection

Total wall-clock time was 16m04s, from the report timestamp through final validation. The two wrapper build/test runs consumed about 6m43s combined; their CTest portions took under one second each. The final direct two-case GoogleTest run took 34 ms, and the scoped diff check took under one second. Investigation, source editing, and documentation/report updates took approximately 9m20s combined; this split is estimated from the session timeline rather than separately instrumented.

The C++ module interface change invalidated many dependent module builds, so each focused wrapper run rebuilt roughly 43–45 Ninja steps even though only two tests were selected. The first run was useful for catching the compiler warning; the second was necessary after the checked cast and telemetry/lifetime assertions changed. No parallel agents, worktree conflicts, or rebases occurred. A future iteration could reduce repeated compile time by making the first edit batch include tests and telemetry before the initial wrapper build; the small final direct test run then provides fast behavioral confirmation.

## Final Outcome

The CALLIND target fact table and all numeric target-proof segments now use the shared bounded page cache by default, with stable text mapping and safe view-owned range copies. Focused tests and documentation are complete for this increment. Remaining P10 work includes other authoritative and proof payload families, strict whole-model working-set accounting, body-eviction equivalence, and the representative 200,000-function resource/throughput gate; the P10 and overall Program Semantic Model goals remain open.
