# PSM Storage Audit and Next Bounded-Residency Step

## Task Statement

Continue the active Program Semantic Model and Class Recovery implementation goal. Revalidate the current worktree and the storage requirements in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, identify the next important incomplete bounded-residency requirement after relation-fact row paging, and implement a concrete step with contracts, service integration, telemetry, documentation, and focused tests. Keep the full objective active; do not treat this incremental task as completion of P10 or the overall goal.

## Execution Timeline

- 2026-10-24 11:32:20 UTC: Created this report before the storage-gap audit.
- 2026-10-24 11:32–11:40 UTC (approx.): Revalidated the active `re/global-isolated-dfg` worktree and audited P10's unresolved whole-build residency gate. Selected the durable identity directory because its fixed node rows and 32-bit occurrence permutation grow with every DFG node and were still only in the primary mapping, despite being a high-volume core lookup table.
- About 8–14 minutes after report creation: Added shared-page-store support for identity rows and the occurrence permutation. Changed read paths to return checked copies before exposing stable views into the separately mapped text arena. Added resident/page-backed/opt-out comparisons, COW mutation, snapshot reload, and page-byte telemetry coverage.
- About 14–18 minutes after report creation: The wider spill suite found three telemetry assertions whose late span fields were missing from the bounded 128-attribute capture. Inspection counted 178 distinct explicit spill-span keys. Removed redundant per-table before/after flags from the span, retained useful page-family flags and aggregate metrics, and kept detailed backing-byte values in structured lifecycle logs. This reduced the explicit spill-span key count to 120.
- About 23 minutes after report creation: Re-ran the whole spill test class successfully (7/7 GoogleTests; 1/1 CTest target), then ran `git diff --check` on the increment's changed files.

## Implementation Details

The durable node identity catalog is stored by [`SemanticNodeIndexTable`](../core/contracts/class_recovery.cppm). Its sorted `SemanticNodeIndexRow` table and 32-bit occurrence-to-row permutation now have a default-on `page_back_node_identities` policy using the shared aligned fact-page file and existing per-model/process page-cache limits. The identity string arena remains in the primary mapping: `view()` copies the fixed row and then returns stable text views into that contiguous arena, so no pointer or view outlives an evictable page lease. The occurrence permutation is read by value as well. Copy-on-write mutations still materialize independently.

The spill writer records the node-row and permutation byte totals in its aggregate attributes and structured lifecycle log, and reports the policy in its aggregate backing category. [`PublicQueriesAndSnapshotReloadRemainStorageIndependent`](../services/class-recovery/tests/class_recovery_tests.cppm) compares every identity entry across resident, page-backed, and page-backing-opt-out modes; it exercises occurrence lookup, copy-on-write mutation, snapshot decoding/re-encoding, and the page-byte telemetry. Documentation and the P10 continuation in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) describe the segment boundary and remaining limits.

The broad spill-span attribute list was also compacted from 178 unique explicit keys to 120. This avoids exceeding the runtime SDK's 128-attribute default and the test capture's matching cap. Redundant per-table `backed_before` and `backed` booleans were removed from the span; successful spill status, row and payload counts, bounded page-family state, aggregate page bytes, and key P10 dimensions remain available there. Exact backing-byte values for abstract regions, indirect targets, CFG identities, tag assignments, observed layouts, and object groups remain in the structured lifecycle log.

Files changed:

- [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm): checked identity row/permutation reads for page-backed access.
- [`semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm): option, shared page-file/cache integration, lifecycle telemetry, and bounded span key set.
- [`class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm): full identity parity, opt-out, COW, snapshot, and telemetry assertions.
- [`core/contracts/README.md`](../core/contracts/README.md), [`services/class-recovery/README.md`](../services/class-recovery/README.md), and [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md): storage-policy documentation.
- [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md): P10 progress and remaining gates.

## Problems and Resolutions

1. The first whole spill-suite run passed 4/7 selected tests and failed three assertions looking for late span attributes (`spilled`, contextual predicate counters, and virtual-table backing metrics). Root cause: the spill span emitted 178 unique explicit keys while the test capture retained at most 128; the same oversized set risked the SDK's default span-attribute limit. Rather than enlarge the capture/SDK limits, removed redundant per-table before/after booleans and six backing-byte span duplicates. Their nonredundant counts remain in span attributes; the six detailed byte totals remain in lifecycle log fields. The spill span now has 120 unique explicit keys. All seven spill tests passed after the correction.
2. The first `apply_patch` for the spill writer used stale neighboring text and was rejected without applying changes. Re-read the current lines and applied the edit in smaller patches.
3. The initial task-report creation command used the worktree parent as its working directory. Removed that exact misplaced file and recreated the report under the active repository's `tasks/`; no repository source was changed by the mistake.
4. Git emits existing LF-to-CRLF working-copy notices during diff checks. They are informational; the check exits successfully and no whitespace errors were reported.

## Validation

Final focused command:

```powershell
.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*
```

Passed after the telemetry-capacity correction: build mode `class_recovery`, RelWithDebInfo; CTest 1/1 target passed; GoogleTest reports 7/7 spill-policy tests passed in 0.607 seconds, with CTest total 1.95 seconds. `build/Testing/Temporary/LastTest.log` records the individual cases and timings.

Earlier focused commands also passed the identity parity test twice:

```powershell
.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent
```

The first filtered run passed before adding the opt-out comparison; the second passed after the opt-out comparison. A whole-class spill run before span compaction failed 3/7 tests only because the bounded capture dropped late attributes; the final whole-class run above passed after removing the cause. `git diff --check` on the increment's touched files passed; only existing line-ending notices were emitted.

No complete Class Recovery suite, full repository suite, report/Mermaid validation, 200,000-function memory/throughput benchmark, or source-body-eviction equivalence check was run. Those remain broader plan gates, not evidence established by this focused storage change.

## Performance and Process Reflection

Elapsed wall-clock time was approximately 23 minutes 31 seconds (11:32:20–11:55:51 UTC). The initial plan/code audit took roughly 6–8 minutes; implementation and test/documentation edits took roughly 5–7 minutes; four build/test command attempts consumed about 12–13 minutes, estimated from the command runner's 30-second waits. The two focused builds each took roughly 2–4 minutes to compile dependency modules; their CTest runs took 0.86 seconds and 0.14 seconds. The first whole spill-suite run took about 2.5 minutes including rebuild and failed in 0.40 seconds of CTest execution (3/7 tests); the final whole spill-suite run took about 4.5 minutes including rebuild and passed in 1.95 seconds of CTest time (7/7 tests, 0.607 seconds in the GoogleTest executable). The build and module dependency rebuilds dominated the work.

Validation was kept to the spill-policy test class because the implementation changes the canonical node identity row provider, page policy, COW access, snapshot reload, and spill telemetry. This class covers both the new path and existing spill limits, cancellation, cross-provider eviction, and telemetry consumers; running the entire repository would not improve attribution for this increment. No agents or parallel worktrees were used. One report file was briefly created in the worktree parent and immediately moved by deleting that exact file and recreating it in the repository. A failed patch was non-mutating. For similar work, count span attribute keys before adding instrumentation and use an existing test fixture that covers the complete spill policy rather than validating only the new happy-path case.

## Final Outcome

This increment is implemented and verified: the large fixed durable identity directory and occurrence permutation now use the bounded page cache by default; string views remain tied to the stable primary text arena; the opt-out and COW paths preserve identity; snapshot bytes and queries match resident storage; span attributes remain within the configured limit; and all seven spill-policy tests pass. P10 and the full Program Semantic Model objective remain incomplete. Identity text and other context/proof/memory-state payloads, build-time source/destination overlap, source-body-eviction equivalence, total working-set accounting, and the 200,000-function resource/throughput gates remain open.
