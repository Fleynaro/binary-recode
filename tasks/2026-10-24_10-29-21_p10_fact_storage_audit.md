# P10 Fact-Storage Audit and Next Increment

## Task Statement

Continue implementing the complete Program Semantic Model and Class Recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Inspect the current worktree and plan, identify the most consequential unfinished requirement in fact storage or its resource validation, and make concrete implementation progress. Preserve semantic identities, provenance, query behavior, and the overall 200,000-function scale objective. Add or update focused tests, telemetry, and English documentation as required. Keep the larger goal active until every planned requirement and validation gate is satisfied.

## Execution Timeline

- 2026-10-24 10:29:21 UTC: Created this report before inspecting the current plan and implementation state.
- 2026-10-24 10:31 UTC: Audited the five fixed-layout fact families and found that page backing was opt-in despite the P10 bounded-working-set objective; made all five page policies default-on while preserving explicit per-family opt-outs.
- 2026-10-24 10:34 UTC: Replaced the two remaining direct indexed reads in semantic posting rebuild with checked `read()` access; first focused run had exposed both through the page-backed-table contract.
- 2026-10-24 10:37 UTC: Updated spill telemetry to include escape rows in the aggregate classification and switched it to a bounded `class_recovery.*` span key. Migrated test-side indexed type-evidence reads to checked access.
- 2026-10-24 10:39 UTC: First build attempt failed on duplicate local names in a test function; renamed the second pair. Second build succeeded, but 3/4 selected tests passed and the escape-only backing assertion showed the final category was emitted only on a log event, not as the captured span attribute.
- 2026-10-24 10:44 UTC: The isolated telemetry test first caught that only the log event, not the span, had the final value. Added the span assignment; the next compile caught a `string_view`/`Field` variant mismatch, fixed by owning the event value.
- 2026-10-24 10:48 UTC: The isolated escape-only telemetry test passed; the final four-case focused run passed all selected tests. Updated the design-plan continuation notes and reviewed the affected checked-read call sites.
- 2026-10-24 10:50 UTC: Completed the execution report and clarified the public option comments; these final edits were documentation-only after the green build.

## Implementation Details

- Changed the defaults for page backing of `SemanticTypeEvidence`, `SemanticUseObservation`, `SemanticPendingDependency`, `SemanticPointsToFactRow`, and `SemanticEscapeFact` in [`services/class-recovery/src/semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm). Explicit false settings remain available for targeted tests or workloads.
- Updated `rebuild_semantic_query_index` in [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm) to read type-evidence and use-observation rows through the checked API. This prevents posting rebuilds from dereferencing evictable page-backed storage.
- Updated the relevant tests to use checked reads, exercise default page policy, and isolate the escape-only telemetry category. The lifetime integration fixture now documents that default paging is under test.
- Updated module documentation in [`core/contracts/README.md`](../core/contracts/README.md), [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md), and [`services/class-recovery/README.md`](../services/class-recovery/README.md) to describe default-on bounded pages and per-family opt-outs.
- The effective cache bounds remain 4 MiB per model and 64 MiB process-wide for page payloads, with 64 KiB default pages. These bound the selected row-page payload cache, not total process RSS, other model tables, or construction peak. No performance benchmark was run; random-access workloads may trade memory residency for more page reads.

## Problems and Resolutions

- The first build failed because two same-scope test locals used identical names. Renaming the locals resolved the compile error; no production compile error occurred.
- The second build passed compilation and three of four selected tests; the escape-only test exposed that the final category had been added to the structured log but not assigned to the span attribute inspected by the bounded capture. The span now records the same final category as the lifecycle log.
- The third build caught that the structured log's `Field` stores an owning string variant and cannot accept the `string_view` directly. Converting the event value to `std::string` resolved it.
- The next isolated telemetry test and final four-case filter both passed.

## Validation

- Final four-case command: `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages:ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct:ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist`.
- Five invocations of that command family were made: about 131 seconds (compile failure due to local-name collision), 175 seconds (compile succeeded; 3/4 tests passed, one telemetry assertion failed; CTest duration 0.65 seconds), about 30 seconds (compile failure due to `string_view` conversion), about 237 seconds (isolated escape-only case passed; CTest duration 0.13 seconds), and 2.44 seconds (incremental final run; all four selected cases passed; CTest duration 0.29 seconds).
- A checked-access audit using `rg -n 'model\\.(type_evidence|use_observations|points_to_facts|escape_facts|pending_dependencies)\\[' core services/class-recovery/src services/class-recovery/tests --glob '*.cppm'` found no direct indexed reads for these page-backed rows in core, service source, or tests.
- No full Class Recovery suite or whole-project suite was run. The focused selection directly covers default page backing, escape-only telemetry, lifetime queries, and snapshot/resume behavior; broad validation remains a later milestone.

## Performance and Process Reflection

Total wall-clock duration was 21 minutes 23 seconds (10:29:21-10:50:44 UTC). The five build commands consumed about 9 minutes 35 seconds; the focused GoogleTest executions themselves took under one second each. The remaining roughly 11 minutes 48 seconds covered source and test inspection, edits, telemetry diagnosis, and report/document updates. Three retries were useful and bounded: a test-local naming collision, a span-capture/log-channel mismatch, and an owning-string conversion error. The long build times came from C++ module dependency recompilation, not test execution. There were no parallel-agent, worktree, or blocked-file conflicts. A similar change would be faster if checked-row helper access were added to test support once and if the final telemetry span key/value were covered alongside the event log in one small test before broader module recompilation. Validation stayed focused; no full suite was repeated.

## Final Outcome

This increment is complete: page backing is now the default after spill for five fixed-layout row families, affected core and test consumers use checked reads, the escape-inclusive backing category is visible in span and lifecycle telemetry, and the four focused tests pass. The 4 MiB per-model and 64 MiB process-wide page-payload cache limits are not a whole-model RSS cap. Other authoritative/nested payload coverage, body-eviction equivalence, and the 200,000-function resource/throughput gate remain open. P10 and the larger Program Semantic Model goal are not complete.
