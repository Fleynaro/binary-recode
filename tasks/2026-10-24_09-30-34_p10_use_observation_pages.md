# P10 Increment: Page-Backed Use Observations

## Task Statement

Extend the bounded Class Recovery page-store migration to the canonical `SemanticUseObservation` facts. Preserve exact value/role/context semantics, resident and contiguous-backed behavior, snapshot wire shape, query behavior, copy-on-write, spill cancellation and byte-budget atomicity. Use the same per-model and process-wide page-cache bounds as page-backed type evidence, instrument the spill policy, add focused paging and query/snapshot regressions, and update P10 documentation while leaving the full P10 gate open.

## Execution Timeline

- 2026-10-24 09:30:34 UTC: Created this report before inspecting use-observation consumers and spill staging.
- 2026-10-24 09:32–09:35 UTC: Confirmed `SemanticUseObservation` is a fixed-layout canonical fact row and mapped the spill sizing, shared-page binding, and service read sites. Chose one aligned fact-page file and one cache because separate caches would multiply the advertised per-model allowance.
- 2026-10-24 09:35–09:37 UTC: Added the use-observation paging option, shared file geometry, row attachment, aggregate telemetry, checked service reads, and resident-versus-paged query/snapshot assertions; updated the Class Recovery documentation.
- 2026-10-24 09:38 UTC: First focused build compiled but its new telemetry assertion failed. The paging/query/snapshot assertions had passed; only the late-added shared-file byte attribute was absent from the bounded span capture.
- 2026-10-24 09:39–09:41 UTC: Traced the failure to the 128-attribute capture cap, reserved the new byte-counter attributes at span start so final values overwrite them, updated the P10 design progress, reran the focused checks successfully, and ran `git diff --check`.

## Implementation Details

`SemanticUseObservation` now has the opt-in `page_back_use_observations` setting alongside `page_back_type_evidence`. When either selected table needs backing, the spill builder assigns aligned ranges in one temporary mapped file, copies each table in bounded cancellable chunks, seals the writer, and attaches both `SemanticPagedRowView`s to one `SemanticPagedRowStore`. Thus both tables consume the same per-model page-cache budget and existing process-wide cache limit. The option remains opt-in; existing resident and contiguous-mapping modes are unchanged.

The Class Recovery service's random-access reads of use observations now call the checked `SemanticRowTable::read()` API and return failures through their existing span/error paths. Internal iteration remains available for full-table scans. The public test compares resident and page-backed node-view indexes and `query_use_observations` rows, then checks snapshot bytes and decoded rows/views. The snapshot encoding is unchanged. The existing page-store regression continues to cover type evidence.

The spill span/log reports separate type/use page-backed flags and payload byte counts plus the combined page-file size. These telemetry keys are reserved near span creation so they remain in the test-only capture buffer even if later aggregate attributes reach its 128-field cap. Documentation now describes the shared file/cache and records that this increment does not close P10.

Relevant files: [spill implementation](../services/class-recovery/src/semantic_query_index_spill.cppm), [service queries](../services/class-recovery/src/class_recovery_service.cppm), [spill/query tests](../services/class-recovery/tests/class_recovery_tests.cppm), [service README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), and [semantic model design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

The first focused run compiled successfully and passed the row-backing/query/snapshot behavior checks, but failed a new assertion expecting the combined page-file byte count in a captured span. The service emits many aggregate spill attributes; the test capture intentionally retains at most 128 per span, and the new byte-count keys were appended after that limit. The final OTel span still uses last-write-wins semantics, so the fix reserves the three new byte counters with zero values at span start; final spill values then update those existing keys. The rerun passed. This was a telemetry capture visibility issue, not missing page backing or query divergence.

The implementation remains a partial P10 migration: only type-evidence and use-observation rows use the bounded page cache. Other canonical table families still rely on the current mapping/resident storage policy, and OS-managed mappings are not a strict process RSS bound.

One final read-only report/plan validation command initially failed because PowerShell treated a Markdown backtick embedded in a double-quoted search string as an unterminated escape. It changed no files; rerunning simpler single-quoted searches confirmed all required report sections and the new plan entry.

## Validation

Focused command run twice:

```text
.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent:ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping
```

- First run: code compiled and linked; CTest target `class_recovery_tests` failed because the new late-added `page_backed_fact_file_bytes` attribute was omitted from the bounded span capture. Two selected GoogleTests ran; the existing type-evidence page test passed and the query/snapshot test reached only its final telemetry assertion before failing. Wrapper elapsed time was approximately 122 seconds, including compilation; test execution was 0.17 seconds.
- Second run after reserving OTel keys at span start: passed, 1/1 CTest target; both selected GoogleTests passed. Wrapper elapsed time was approximately 157 seconds, including recompilation of affected module tests; GoogleTest execution was 0.14 seconds and CTest reported 0.16 seconds total.
- `git diff --check -- <changed source, test, documentation, plan, and task-report paths>`: passed. Git printed only its expected LF-to-CRLF working-copy notices.
- `rg` audit for direct `model.use_observations[...]`, `use_observations.data()`, and direct table indexing in `class_recovery_service.cppm`: no matches; exit code 1 means the intended empty search result.
- The first final report/plan search command failed with a PowerShell unterminated-quote parser error (under one second); a corrected single-quoted search confirmed all seven required execution-report sections and the appended plan milestone.
- No full Class Recovery suite or Mermaid report validation was run for this storage-only increment.

## Performance and Process Reflection

Total wall-clock duration was 12 minutes 14 seconds (09:30:34–09:42:48 UTC). Investigation and implementation review took an estimated 3–4 minutes; edits and documentation/report updates took an estimated 2–3 minutes. The two focused build/test invocations consumed approximately 4 minutes 39 seconds combined, mostly recompilation of C++ module dependents. The focused GoogleTest execution itself took 0.17 seconds on the failed attempt and 0.14 seconds on the successful attempt. `git diff --check` took under one second; the final report/plan check needed one sub-second retry after a PowerShell quoting error. One build/test retry was required because of the telemetry capture-cap issue. The command runner yielded the build session at 30-second boundaries, so several wait calls were needed; the build wrapper offered no separate hard-timeout option through this interface. No agents, worktrees, rebases, or file conflicts were involved. A future incremental test target for storage contract modules would reduce the repeated dependent-test compilation time; the focused runtime tests themselves are already fast. A full-suite run was intentionally skipped because this increment affects only spill storage, checked table reads, and a focused snapshot/query regression.

## Final Outcome

Completed this P10 increment: both canonical type evidence and use observations can share one opt-in bounded page store; checked reads, resident-versus-paged query behavior, snapshot reload, OTel accounting, documentation, and focused tests pass. The complete Program Semantic Model plan is still in progress. Remaining P10 work includes paging or compacting the other authoritative fact/context/proof families under a coherent total resource budget, validating source-body eviction equivalence, and measuring representative 200,000-function memory and throughput. No commit was made.
