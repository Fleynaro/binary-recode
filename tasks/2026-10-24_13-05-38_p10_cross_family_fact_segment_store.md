# P10 Cross-Family Fact Segment Storage

## Task Statement

Continue the complete Program Semantic Model implementation. Advance the P10 whole-program bounded-fact-store milestone identified in the preceding audit: inspect every canonical fact/context/proof segment and the checked view contracts, then implement a cross-family storage improvement that applies the shared bounded page cache beyond another isolated row family. Preserve certainty, context, provenance, public query results, snapshot shape, and error behavior. Add focused cross-family tests, update documentation and the P10 evidence, run the narrowest relevant validation, and keep the full objective active until all plan gates are proven complete.

## Execution Timeline

- 2026-10-24 13:05:38 UTC: Created this report before inspecting the cross-family storage/access surface.
- Inspected the fixed-row and nested-segment contracts, the spill layout, and existing eviction/snapshot tests. Chose to page two related evidence families together: packed field coordinates, and relation/proof payloads.
- Added view-owned selected-range copies in Core contracts, then wired the field and relation numeric segments into the shared fact-page file, page cache, cancellation-aware copy path, and telemetry.
- Extended the spill regressions to check resident/page-backed value parity, one-frame-cache view lifetime, opt-out behavior, and byte metrics. Updated Core/service documentation and the P10 evidence while keeping the completion gate open.
- 2026-10-24 16:28:57 UTC: Focused `ClassRecoveryQueryIndexSpillTest.*` build and CTest run passed; final scoped `git diff --check` returned exit code 0.

## Implementation Details

- [`../core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm) adds payload owners for field and relation views. When numeric segments are page-backed, each view copies just its row-selected bit mappings, affine terms, support handles, bundle descriptors, and bundle premise/provenance handles. Relation bundle descriptors retain absolute compact coordinates and the view tracks the origin of its selected arena slice, so the existing bundle accessors work after slicing. Text still borrows from the stable model generation.
- [`../services/class-recovery/src/semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm) places field rows + bit mappings + affine terms and relation rows + support/bundle/proof occurrence arenas into the same bounded secondary page file. The per-model and process page limits remain shared. Field/relation strings remain in the primary mapping. Family telemetry reports page-backed status and nested numeric payload bytes; their existing opt-out switches keep all family segments in the primary mapping.
- [`../services/class-recovery/tests/class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm) extends the authoritative spill test to exercise packed coordinates and rule-aware proof bundles through a one-page cache, then reads another family to force cache reuse while retaining the views. The opt-out test now contains nonempty field/proof payloads and checks value parity plus zero page-payload metrics.
- Updated [`../core/contracts/README.md`](../core/contracts/README.md), [`../services/class-recovery/src/README.md`](../services/class-recovery/src/README.md), and [`../services/class-recovery/README.md`](../services/class-recovery/README.md). The design plan now records this step and explicitly lists what remains outside bounded page backing.

The change bounds retained page frames for these selected numeric segments. It does not cap OS residency for the primary mapping or bound the peak build-stage vectors, so it does not satisfy P10 as a whole.

## Problems and Resolutions

- The first new lifetime assertion assumed the first relation's selected proof arena began at a nonzero occurrence ordinal. The fixture's first relation correctly starts at ordinal zero. Removed that invalid assumption; the existing callback relation has a later proof range and its support-bundle access exercises nonzero slice coordinates.
- A new opt-out fixture initially used a C++ designated initializer out of member order. Reordered it to match `SemanticRelationFact`.
- A test compared `SemanticAddressIndexTerm` values with `EXPECT_EQ`, but that contract has no equality operator. Changed the assertion to compare the defined `index_occurrence` and `stride_bytes` coordinates separately.
- Builds warned that several existing edited files normalize LF to CRLF in the Windows worktree. This is a Git working-copy warning; scoped `git diff --check` returned 0 with no whitespace errors. No formatter was run because repository instructions prohibit invoking it unless requested.

## Validation

- `services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` — run 1: compiled successfully; 1 of 2 selected GoogleTests failed only on the invalid nonzero-base assertion. Wall time about 3m06s, mostly a 45-step module/test rebuild.
- Same focused command — run 2 after removing that assumption: passed, 2 selected GoogleTests in the one registered CTest target. Wall time about 2m15s; the Core interface change caused a 22-step dependent module/test rebuild.
- `services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — initial suite run passed (1/1 CTest target, 0.71s test time; 6.8s command wall time).
- The same suite command — two later compile attempts failed in newly added test code: first on designated initializer order (17.2s), then on missing `SemanticAddressIndexTerm` equality (17.4s). Both were corrected.
- The same suite command after those fixes — passed (1/1 CTest target, 0.39s test time; about 68s total including dependent module compilation and test execution).
- `git diff --check -- core/contracts/class_recovery.cppm core/contracts/README.md services/class-recovery/src/semantic_query_index_spill.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/src/README.md services/class-recovery/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md tasks/2026-10-24_13-05-38_p10_cross_family_fact_segment_store.md` — passed with exit code 0 at 2026-10-24 16:28:57 UTC. Git printed only line-ending normalization warnings.
- A full Class Recovery suite and the wider repository suite were not run; the changed spill family and storage-independent snapshot path are covered by the focused query-index spill suite.

## Performance and Process Reflection

- Elapsed task clock span: 3h22m13s from report creation to final validation timestamp. Time was not separately metered for editing versus investigation; measured build/test commands consumed about 7m11s, and the remainder includes source inspection, implementation, documentation, and user-interruption/tool gaps.
- The Core module interface change forced two expensive dependent rebuilds (about 3m06s and 2m15s); the later test-only corrections rebuilt 22 modules in roughly 68s. The earlier broad rebuild was justified by validating the public view-contract changes; subsequent retries were narrow but still paid module dependency costs.
- Six focused validation invocations were used: one focused pair failed on an invalid test assumption; its retry passed; the full query-index suite passed once; two subsequent compile-only retries caught fixture mistakes; the final full query-index suite passed. One scoped diff check also passed.
- No parallel agents, concurrent worktrees, rebases, or blocked files were involved. No unrelated cleanup or format/tidy command was run.
- A similar change would be faster if the initial Core design included a reusable selected-range owning-view adapter and a local test fixture for absolute arena offsets; that would avoid hand-building per-table owners and the two test-source retries.

## Final Outcome

This cross-family increment is implemented and its focused tests pass. Field packed-bit/affine numeric segments and relation support/proof numeric segments now share the bounded page cache while preserving owning values, view span lifetime, text lifetime, telemetry, and opt-out semantics. P10 and the complete Program Semantic Model goal remain active: primary-mapping families, peak build memory, full query-family parity after graph eviction, cancellation/disk rollback at scale, and the 200,000-function resource gate are still unproven.

