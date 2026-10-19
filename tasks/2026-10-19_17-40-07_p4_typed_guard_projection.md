# P4 Context-to-Binding Query

## Task Statement

Continue the active Program Semantic Model implementation after checkpoint commit `51fdb2bf`. Make typed caller contexts and their exact interprocedural argument/return substitutions directly queryable without scanning the full relation table. Keep invocation contexts and their predicate facts intact, and return the precise actual/formal occurrences recorded by the matching boundary relations. Reject invalid handles and pages rather than silently returning unrelated or empty results. Preserve the canonical model representation and rebuild any derived query structure after snapshot loading. Add focused positive, negative, snapshot-round-trip, and OpenTelemetry coverage; update the service documentation and the P4 progress log; validate the mega whole-program integration and its generated reports. This is a bounded P4/G07 progress slice, not completion of general memory epochs, lifetime, alias-driven strong/weak updates, or opaque-call clobber behavior.

## Execution Timeline

- 2026-10-19 17:40:07 UTC - Created this report before investigation.
- 2026-10-19 17:43 UTC (approx.) - Confirmed that typed caller predicates and argument-boundary relations already coexist in the semantic model, but clients had no context-keyed query and would need to scan relation facts.
- 2026-10-19 17:45 UTC (approx.) - Chose a derived sorted posting from context ID to canonical primary `call_argument`/`call_return` relation indices. This preserves relation provenance and avoids copying predicate data into binding rows.
- 2026-10-19 17:48 UTC (approx.) - Added the contract, rebuilt the posting alongside other semantic query indexes, and implemented a bounded paged service query with aggregate span attributes.
- 2026-10-19 17:51 UTC (approx.) - Extended the mega fixture with exact guarded RCX-to-formal checks, snapshot reconstruction checks, telemetry assertions, and invalid-context rejection.
- 2026-10-19 17:54 UTC (approx.) - Refreshed and reviewed both affected report snapshots. The semantic report now shows the complete fifth Win64 stack-argument route as must; the raw DFG report change is limited to the content-addressed model identity.
- 2026-10-19 17:56 UTC (approx.) - Focused VERIFY passed for the mega integration and Mermaid validation; reviewed the final source and whitespace diff.
- 2026-10-19 17:58 UTC - Added rejection coverage for a zero-sized page. Final code review found that the new posting helper used the absolute upper-bound index as the range length; corrected it to use `distance(lower_bound, upper_bound)` and added a last-key query regression assertion.
- 2026-10-19 18:01 UTC - Rebuilt the service and dependent Class Recovery test modules; final focused VERIFY and Mermaid validation passed.

## Implementation Details

- Added `SemanticContextRelationPosting` and `SemanticModelQueryIndex::call_bindings_by_context` in [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm). The posting is sorted by context and relation index and references canonical `ProgramSemanticModel::relations` rows.
- Updated `rebuild_semantic_query_index()` to derive primary call argument and return postings after relation canonicalization. The posting is not serialized and does not alter snapshot schema or model identity; snapshot decode rebuilds it from canonical facts.
- Added `IProgramSemanticModelService::query_context_call_bindings` and its implementation in [`services/class-recovery/src/class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm). The query validates the context, page, and model-index generation, then visits only the matching context posting and emits bounded match/page counts in `class_recovery.query_context_call_bindings`.
- Extended [`services/class-recovery/tests/class_recovery_mega_integration_tests.cppm`](../services/class-recovery/tests/class_recovery_mega_integration_tests.cppm) to verify the typed caller's exact RCX actual-to-formal binding, that results contain only primary argument/return boundary rows for the requested context, invalid context and page rejection, the final posting-key range, snapshot-round-trip reconstruction, and the query span's bounded result attribute.
- Updated [`services/class-recovery/README.md`](../services/class-recovery/README.md), paired mega-fixture report snapshots under [`services/class-recovery/tests/reports/`](../services/class-recovery/tests/reports/), and the P4 progress log in [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first focused build failed after approximately 88 seconds because the new telemetry assertion used `telemetry::Field` without qualifying the namespace. The test now names `recode::runtime::telemetry::Field`; the subsequent build compiled and linked successfully.
- The first VERIFY run executed the mega test logic but failed snapshot comparison. Inspection showed the semantic baseline had stale certainty for the already-complete fifth stack argument route (`may` instead of `must`); the raw DFG difference was only the content-addressed model identity. The semantic and raw reports were reviewed and regenerated in REWRITE mode, then checked again in VERIFY mode.
- The derived posting could become stale if persisted independently of relation order. It is therefore rebuilt from the canonical relation table during normal model-index construction and snapshot decode; no durable schema change was introduced.
- The first implementation of the context range helper computed the subspan length from `postings.begin()` instead of from `lower_bound`. Filtering kept returned facts correct in exercised mid-table cases, but the range could include unrelated postings and the terminal key could violate `span::subspan` bounds. Final review caught this; the helper now measures `distance(first, last)`, and the mega regression queries the final indexed context.
- The query intentionally returns every primary binding row carrying the selected context. A context can qualify multiple call-boundary rows; the exact boundary occurrence and source/destination occurrences on each row preserve which substitution is represented. The API does not clone predicates or claim to inject them into callee-local facts.

## Validation

- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\services\class-recovery\build.bat --test --gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes` - failed at compile time after approximately 88 seconds due to the telemetry type namespace typo; fixed as described above.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\services\class-recovery\build.bat --test --snapshot-mode=rewrite --gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes` - passed both CTest entries (mega integration and Mermaid validation) and rewrote the two reviewed baselines; approximately 126 seconds including wrapper/build work.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\services\class-recovery\build.bat --test --snapshot-mode=verify --gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes` - passed both CTest entries after invalid-context and zero-sized-page assertions; an earlier run took 39.3 seconds including compilation/link and Mermaid validation (24.30 seconds).
- The same VERIFY command after correcting the subspan boundary and adding the final-key regression rebuilt the service and dependent Class Recovery modules, then passed both CTest entries; approximately 124.3 seconds total, including 14.61 seconds for Mermaid validation.
- `git diff --check` - passed; Git only reported the repository's configured LF-to-CRLF working-copy notices.
- The full Class Recovery and Global DFG suites were not rerun in this slice; validation was focused on the changed query API, its snapshot rebuild path, the existing mega scenario, and generated Mermaid reports.

## Performance and Process Reflection

The report began at 17:40:07 UTC and final verification completed at 18:01 UTC, for about 21 minutes of wall-clock time. Investigation/design took roughly 3 minutes, implementation and focused assertions roughly 6 minutes, builds/tests and report inspection roughly 9 minutes, and final review/documentation roughly 3 minutes. Validation ran once with a compile failure (about 88 seconds), once with a snapshot mismatch, once in REWRITE mode (about 126 seconds), and four successful VERIFY runs (about 17.6, 39.3, 46.2, and 124.3 seconds). The last full dependent rebuild was triggered by changing the service module and caught the final posting-range boundary issue before checkpointing. The first VERIFY snapshot mismatch required a controlled REWRITE followed by VERIFY; it was reviewed rather than treated as a code failure. No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. For a similar slice, negative handle/page checks and a final-key posting test should be added before the first build; inspect model identity and report snapshots before selecting REWRITE mode.

## Final Outcome

The semantic model now offers a bounded, context-indexed query for primary interprocedural argument and return substitutions. The query preserves canonical relation provenance, rejects invalid context handles, is rebuilt after snapshot loading, and has focused mega-fixture and OpenTelemetry coverage. The reviewed semantic/raw report snapshots pass VERIFY. This does not complete P4/G07: automatic caller-predicate propagation into callee body facts, general byte/bit memory epochs, lifetime state, alias-driven strong/weak updates, and opaque-call clobbers remain follow-up work.
