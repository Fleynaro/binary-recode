# P10 Continuation: Extend Bounded Pages to the Next Canonical Fact Family

## Task Statement

Continue implementing the Program Semantic Model plan in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Inspect the remaining P10 storage requirements and the current Class Recovery spill implementation, select the next high-value authoritative fact family that can be migrated without weakening semantics, then implement its bounded page-backed storage, checked reads, telemetry, focused tests, and documentation. Preserve the single shared per-model/process page-cache limits and existing snapshot/query behavior. Keep the overall P10 gate open until every required storage family and resource validation is complete.

## Execution Timeline

- 2026-10-24 09:43:32 UTC: Created this report before inspecting the remaining P10 requirements and current spill implementation.
- 2026-10-24 09:44–09:46 UTC: Confirmed P10 explicitly requires application-controlled pages for canonical facts and selected `SemanticPendingDependency`, a flat durable resume-cursor table already serialized and consumed by the snapshot resume integration test.
- 2026-10-24 09:46–09:49 UTC: Added a pending-cursor page option, aligned range accounting in the existing shared fact-page file, cancellation-aware copy, typed view attachment, checked telemetry, and option propagation to the dependency-resume fixture. Expanded the low-level test so type evidence, use observations, and pending cursors are all page-backed in one transaction and their cache statistics agree.
- 2026-10-24 09:49 UTC: An initial multi-hunk patch failed because its span-comment context did not match the current file; no source changes were applied by that attempt. Reapplied the changes as smaller patches against inspected code.
- 2026-10-24 09:50–09:54 UTC: Updated Core and service documentation and the P10 design log. Ran the three-case focused filter; the first run passed. Added an explicit shared-cache activity assertion, reran the same filter, and it passed again. `git diff --check` passed. A final PowerShell search command had a quoting error around an embedded Markdown backtick; a corrected single-quoted search succeeded.

## Implementation Details

Added `page_back_pending_dependencies` to `SemanticQueryIndexSpillOptions`. When pending cursor rows need backing and the option is enabled, spill sizing reserves an aligned range in the same temporary fact-page file used for type evidence and use observations. The common page store and LRU enforce the existing per-model and process-wide limits across all three row families. The writer copy remains chunked and cancellation-aware; after sealing, a `SemanticPagedRowView<SemanticPendingDependency>` is attached, and the primary posting map skips those rows. Telemetry reports the cursor backing flag and byte count, and includes this option in cache validation, cross-provider policy reporting, and the backing result.

The low-level spill regression now enables all three page options with 16-byte pages and a one-page cache. It reads each row back by value, checks exact cursor and role/type values, confirms the tables observe identical page-load/residency statistics from the shared provider, and asserts the combined fact-file bytes cover all selected rows. The dependency-resume integration test builds a partial model with paged cursors, serializes/decodes it, verifies decoded cursors remain paged, and drains the immutable cursor queue through repeated resume passes until completeness is restored.

Updated the Core contracts README, Class Recovery source/service READMEs, and the design plan to describe the three paged families and the remaining P10 gates. The spill module purpose comment now covers both ordinary mapping and bounded page-backed canonical facts.

Relevant files: [spill implementation](../services/class-recovery/src/semantic_query_index_spill.cppm), [spill contract tests](../services/class-recovery/tests/class_recovery_tests.cppm), [snapshot/resume integration tests](../services/class-recovery/tests/class_recovery_dependency_resume_tests.cppm), [Core contracts README](../core/contracts/README.md), [Class Recovery documentation](../services/class-recovery/README.md), [source documentation](../services/class-recovery/src/README.md), and [P10 design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

One attempted broad `apply_patch` failed its context check around the early OTel reservation comment; inspection showed the comment had already changed in the previous increment. No partial edit occurred. The patch was split into smaller edits using exact current contexts.

The first final-search shell command failed because a Markdown backtick inside the PowerShell command string was parsed as an escape/quote boundary. It changed no files; rerunning with single-quoted search patterns succeeded. The spill build/tests themselves passed, with no code or environment failures.

## Validation

Final focused command, run twice (the second run includes an added assertion that all three tables share the same cache statistics):

```text
.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent:ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist
```

- Both runs compiled and linked successfully and passed 1/1 CTest target. The final run executed the selected low-level shared-storage, public query/snapshot, and snapshot/resume integration cases; CTest reported 3.21 seconds for the test target and 3.37 seconds total.
- The first run before the extra shared-cache assertion also passed: 0.38 seconds for the test target and 0.97 seconds total.
- `git diff --check -- <changed source, test, documentation, plan, and report paths>` passed; Git emitted only expected LF-to-CRLF notices.
- A source audit for direct `pending_dependencies[index]` and `.data()` access in the service and snapshot codec returned no matches (expected `rg` exit code 1). The corrected documentation search found the option, telemetry, tests, and plan entry in the intended files.
- No full Class Recovery suite or Mermaid snapshot validator was run; this increment changes one storage policy path and has focused low-level and resume-after-decode coverage.

## Performance and Process Reflection

Total wall-clock duration was 11 minutes 25 seconds (09:43:32–09:54:57 UTC). Investigation took about 2 minutes 40 seconds; implementation and documentation edits took about 2 minutes 20 seconds; final review/report work took about 1 minute 10 seconds. Two focused build/test invocations consumed about 5 minutes 14 seconds, mostly C++ module-dependent recompilation; the test executables took under four seconds each. One shell validation query was retried after a PowerShell quoting mistake, and one patch application was retried after a stale context. The command runner yielded the builds at 30-second boundaries, accounting for several waits; no parallel work or worktree conflicts occurred. The full suite was skipped because focused regression coverage exercised the changed store and real snapshot/resume path. A smaller dependency-aware test module target would reduce compile latency in future iterations.

## Final Outcome

Completed this P10 increment: pending dependency cursor rows can opt into the same shared, bounded page file/cache as type evidence and use observations; the snapshot-resume integration case proves the paged cursor rows survive decode and drain correctly. Focused tests and diff validation pass. P10 and the overall Program Semantic Model goal remain open because other authoritative facts, context/proof payloads, whole-model mapped-page limits, source-body-eviction equivalence, and the 200,000-function resource/throughput gate are still incomplete. No commit was made.
