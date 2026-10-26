# P10 Context Payload Page Backing

## Task Statement

Continue implementing the complete Program Semantic Model/Class Recovery service described by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` and `todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve the full objective: required Global DFG extensions and Core contracts, standalone whole-program analysis, context-aware semantic facts and durable indexing, telemetry, and all planned unit/integration/stress coverage. Work from the current isolated worktree, prioritize the unchecked P10 requirement to bound authoritative fact/context/proof working-set residency, implement the next complete storage family rather than merely documenting a gap, add focused tests and documentation, and run the narrowest relevant build/test checks. Keep the goal open while any plan gate remains incomplete.

## Execution Timeline

- 2026-10-24 17:54:07 UTC: Created this report after confirming the current worktree and rereading the P10 checklist. Its first requirement remains unchecked: authoritative fact/context/proof tables must use a bounded application-controlled page working set.
- 2026-10-24 17:57 UTC (approx.): Confirmed that context descriptors were page-backed but all five flat payload arenas still used the primary mapping. Inspected the existing field/relation copy-out-view pattern and the context DNF route layout.
- 2026-10-24 18:03 UTC (approx.): Added owner-backed selected-range views for page-backed contexts, including route offsets rebased to a bounded per-context guard range and owner retention by standalone route views.
- 2026-10-24 18:06 UTC (approx.): Added the independent default-on `page_back_context_payloads` policy; included all five context payload segments in the shared fact-page file, shared process cache policy, spill telemetry, and eviction regression coverage.
- 2026-10-24 18:07:51 to 18:10:48 UTC: Ran the focused Class Recovery build/test command. Build and link succeeded; the selected GoogleTest case passed. `git diff --check` also passed.

## Implementation Details

`SemanticContextFactTable::view` now keeps the existing zero-copy spans when all arenas are contiguous. If any arena is page-backed, it copies the selected row's UTF-8 predicate, caller alternatives, typed predicates, route descriptors, and the contiguous range of route atoms into one immutable `SemanticContextFactViewPayload`. Route offsets are rebased into that selected atom range. `SemanticGuardAlternativeView` also retains the payload owner, so a route returned from a temporary context view remains valid after that parent view is destroyed.

`SemanticQueryIndexSpillOptions::page_back_context_payloads` defaults to true independently of the existing row policy. The five payload segments now share the service's existing page file and bounded cross-provider cache, with checked copy, view creation, and attachment paths. Spill spans/logs report whether the complete nonempty payload family is paged and its exact backed bytes. Context read/route view and page-eviction assertions were added to [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm). The module documentation and P10 design progress record were updated in [README.md](../services/class-recovery/README.md) and [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- A first combined patch for telemetry did not apply because earlier edits had already changed the cache-policy condition context. No source was changed by that failed patch. The changes were split into smaller patches against the current file state and then inspected with targeted reads.
- Page-backed descriptors cannot safely expose direct spans into the shared page cache: a later read can evict the source frames. The view now owns only the selected payload ranges, and its nested route view copies the same owner. The focused eviction test validates that lifetime contract under a one-page cache.
- The page store uses 16-byte pages in the regression fixture, so rows and selected ranges cross page boundaries. The checked `read_range` path handles these copies without retaining page leases; the returned vectors remain independent of cache replacement.

## Validation

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` — run once. Build and link succeeded; CTest selected `class_recovery_tests` (1/1); the filtered GoogleTest case passed in 0.08 s, total CTest time 0.13 s. The complete command took approximately 2 min 57 s, measured from the command and six continuation waits.
- `git diff --check -- core/contracts/class_recovery.cppm services/class-recovery/src/semantic_query_index_spill.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md tasks/2026-10-24_17-54-07_p10_context_payload_pages.md` — passed. Git reported only its configured LF-to-CRLF working-copy notices.
- The filtered test checks page backing for all five nonempty payload segments, exact context-value reconstruction, route-view ownership after its parent expires, one-page cache bounds and observed eviction, plus payload backing telemetry. The full Class Recovery suite and project-wide checks were intentionally not run because this change is confined to context spill and view lifetimes.

## Performance and Process Reflection

Total wall-clock duration was 16 min 41 s (17:54:07 to 18:10:48 UTC). Estimated investigation/design time was about 9 min, editing and documentation about 4 min 44 s, and build/test execution plus waiting about 2 min 57 s. The single build command performed 46 Ninja steps, rebuilt the shared core and Class Recovery targets, and ran one filtered GoogleTest case; there were no test retries, environment failures, worktree conflicts, or parallel-agent work. One patch-context mismatch cost under a minute and was resolved by applying smaller edits. A future focused helper for spill table families could reduce the time spent threading a new segment through the same metrics/copy/view/attachment stages; the current implementation keeps that flow explicit and directly auditable.

## Final Outcome

The context fact family now page-backs its descriptors and all five payload arenas by default, and its views remain valid across bounded-cache eviction. Focused build, regression test, and whitespace checks pass. The complete Program Semantic Model/Class Recovery goal remains active: shared recursive proof recipes, durable compact publication refinements, source-body-eviction equivalence, strict whole-process residency evidence, and 200,000-function scale measurements remain unverified or open.
