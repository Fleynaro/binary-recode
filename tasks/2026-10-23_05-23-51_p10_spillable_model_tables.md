# Task Execution Report: P10 Spillable Model Table Work

## Task Statement

Continue the active Program Semantic Model implementation after the P10 snapshot/eviction checkpoint. Investigate the remaining P10 requirement for spillable semantic fact, context, and proof tables, generation-qualified node indexes, and deterministic compaction. Select a bounded implementation seam that fits the current service contracts and large-program resource budgets, implement it with focused tests and telemetry, and update the design plan with evidence. Do not claim P10 complete while required storage or scale gates remain open.

## Execution Timeline

- 2026-10-23 05:23:51 UTC — Started after checkpoint commit `d9670643`.
- 2026-10-23 — Inspected P10 storage requirements, current `ProgramSemanticModel` vector ownership, deterministic query-index rebuild, and existing snapshot boundaries. Chose constant-time vector-capacity accounting as an evidence-gathering seam before selecting a spill format; it does not scan individual rows and is explicitly a lower bound rather than RSS.
- 2026-10-23 — Added model-build span/log capacity attributes for authoritative tables, derived query postings, occurrences, and the stable node directory; added assertions to the existing identity/telemetry test and documented the estimate's limits.
- 2026-10-23 — Refined P10 checklist to distinguish already implemented identity/posting guarantees from the still-open spillable-table and compact-generation requirements.
- 2026-10-23 — Focused validation completed after CMake reconfiguration and dependent module rebuild; the full class-recovery validation then passed without additional compilation.
- 2026-10-23 — Committed the measurement checkpoint after both focused and full module validation passed.

## Implementation Details

The `class_recovery.build` span and completion log now expose capacity bytes for top-level authoritative model vectors and derived query-index vectors. Occurrence and durable node-index vectors are reported separately so their fixed row-buffer costs are directly visible. The calculation uses each vector's `capacity() * sizeof(Row)` and has no row-wise pass; it excludes nested vectors, strings, allocator metadata, and the model object, so it is a lower bound, not a peak-memory claim. See [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm), and [README.md](../services/class-recovery/README.md).

The P10 plan now marks function-generation/node-kind-qualified lookup and deterministic query-posting rebuild as implemented, while retaining spillable authoritative tables and compact durable generation publication as open requirements. See [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). This measurement seam does not itself implement spill storage; that remains the next P10 design/implementation step.

## Problems and Resolutions

No implementation or test failure occurred. The main design limitation is deliberate: capacity counters cannot establish total memory consumption or choose a spill threshold by themselves. They provide a low-cost lower bound for the fixed row buffers while further work must account for nested payloads and staging duplication without introducing an unbounded in-memory estimate pass.

## Validation

Commands run in the active worktree:

- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.MovesIdentityPayloadIntoFunctionManifestWithoutDuplicateStringStorage` — passed; CTest 2/2. The filtered GoogleTest executable passed (0.18 s) and Mermaid validation passed (41.11 s). The command took approximately 445.6 s end to end because the existing CMake graph reconfigured and rebuilt 58 dependent module/link steps; this was the first build after the telemetry edit.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\build.bat class_recovery --test` — passed; CTest 2/2 in 55.43 s. The executable ran 199 tests across 41 suites: 198 passed and the existing `ClassRecoverySnapshotStore.ProcessQuotaWorker` was intentionally skipped. Mermaid validation passed in 19.74 s.
- `git diff --check` — passed.

The full repository build and CTest suite were not run; validation was scoped to the changed class-recovery service and its report generator.

## Performance and Process Reflection

The elapsed task window from the report start to final validation is about 14 minutes. The focused command consumed about 7 minutes 26 seconds, mostly due to mandatory dependent module recompilation after CMake reconfiguration; the full follow-up check took about 56 seconds and did not rebuild. Investigation and editing together are estimated at 5 minutes, with the remainder spent inspecting results and recording them. Each validation command ran once; no retries, failures, or setup errors occurred. No agents or extra worktrees were used. Future iterations should separate measurement-only changes from module-graph changes and avoid altering CMake inputs unless necessary; after this rebuild the preserved build is warm.

## Final Outcome at the Initial Capacity Checkpoint

The constant-time capacity lower bound, its span/log attributes, focused telemetry assertions, and corresponding documentation are implemented and validated. At that point, spillable fact/context/proof tables and compact generation publication remained open. The checkpoint was committed as `ed921ff3` before implementing bounded table storage.

## Query-Index Spill Checkpoint Update (2026-10-23)

### Execution Timeline

- About 09:37 UTC — Began the derived query-index spill implementation after the capacity measurement checkpoint.
- About 09:41 UTC — The clean target-graph rebuild reached 377 of 420 steps, then failed in the existing Global DFG snapshot codec with MSVC C1060 while the machine had approximately 454 MiB free and another process held about 8.3 GiB private memory.
- About 09:43 UTC — Retried incrementally after memory became available. New Core table and service spill modules compiled. Compiler diagnostics identified and fixed missing module exports and invalid telemetry-helper references.
- About 09:48 UTC — Test compilation found and fixed the missing vector-compatible `back()` accessor on the replacement query-row table.
- About 09:50–09:55 UTC — Focused spill tests passed; the filter-only CTest invocation then lacked generated report files for Mermaid validation. The full suite regenerated reports and both CTest entries passed.

### Implementation Details

The rebuildable sorted postings now use [`SemanticRowTable<Row>`](../core/contracts/semantic_table.cppm), which supports resident construction rows and immutable model-owned external views. [`semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm) moves all 17 fixed-layout posting tables into one temporary file-backed mapping when resident vector capacity exceeds the configured threshold. The default is 64 MiB per model, a model may map at most 2 GiB, and simultaneous mappings share a 4 GiB process reservation. Copies are staged in bounded 1 MiB chunks with cancellation checks; rows are rebound only after the full copy succeeds. Copy-on-write materializes resident rows before mutation. Build, resume, hypothesis projection, and snapshot reload apply the same storage policy through [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm). Core and service READMEs, the test README, and the P10 checklist were updated. The OS controls mapped-page residency; this limits vector capacity and temporary file bytes, not hard RSS.

The tests cover posting value/order preservation, mapped-owner cleanup, copy-on-write, spill-budget rejection, cancellation with resident source rows retained, service query equivalence, canonical snapshot-byte equivalence, and spill rebuilding after decode.

### Problems and Resolutions

The initial clean build exhausted compiler memory in existing downstream code; the incremental retry reused the completed portions of the build. The first service compile found that the new module's options and spill function were not exported. The next compile found two telemetry counters referenced from the wrong scope. After those fixes, compiling the existing test suite showed that a call site used `back()`. Each issue was corrected from the exact compiler diagnostic. The initial filtered test command passed the focused class-recovery test but failed the Mermaid CTest because filtering skipped report-producing tests; the unfiltered class-recovery suite regenerated the expected report directory and passed the Mermaid validation.

### Validation

- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\build.bat class_recovery --clean --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — failed after about 3m45s with MSVC C1060 in `global_dfg_snapshot_codec.cppm`; environmental memory pressure, 377/420 steps reached.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — the first retry compiled new modules but exposed API errors; subsequent retries fixed module exports and telemetry helper references. The final focused GoogleTest selection passed. Its Mermaid CTest failed only because the filtered run did not generate the full report directory.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\build.bat class_recovery --test` — passed; CTest 2/2. The GoogleTest executable ran 202 tests across 42 suites: 201 passed and the pre-existing parent-controlled `ClassRecoverySnapshotStore.ProcessQuotaWorker` was intentionally skipped. Mermaid report validation passed. CTest total was 104.93 seconds.
- `git diff --check` — passed before committing this checkpoint.

### Performance and Process Reflection

The spill increment took approximately 18 minutes of wall time from implementation start to full validation, including tool and user-interaction time. Build and test commands consumed about 17 minutes cumulatively: one 3m45s clean build, incremental compile retries (one roughly 5m test-module rebuild plus shorter diagnostics/fixes), and a 104.93s warm full suite. Editing and investigation used the remaining roughly one minute. The large recompilation was caused by adding a Core module and thus invalidating many dependent C++ modules; after that rebuild, subsequent changes should use the warm target graph. The filtered Mermaid failure was avoidable by running the full report-producing suite first; future focused validation should invoke the GoogleTest binary directly when report validation is not part of the change, or run the complete feature suite once at the milestone. No parallel agents or worktree conflicts occurred.

### Final Outcome

Spill for rebuildable query postings is implemented, documented, and fully validated in the class-recovery feature suite. The P10 item is committed separately after this report update. Authoritative fact/context/proof storage and compact durable generation publication remain open, so P10 and the overall Program Semantic Model objective are still incomplete.

## Canonical Type-Evidence Spill Checkpoint Update (2026-10-23)

### Execution Timeline

- About 10:00 UTC — Continued the P10 fact-storage work from the clean `20c25dbb` checkpoint. Inspected the PSM's fixed-layout type-use rows, model copies, snapshot batch assembly, spill policy, and current README/plan descriptions.
- About 10:05 UTC — Changed `ProgramSemanticModel::type_evidence` to `SemanticRowTable<SemanticTypeEvidence>` and included its resident capacity and rows in the same bounded mapping as rebuildable postings. Updated build, resume, hypothesis projection, and snapshot-reload call sites.
- About 10:08 UTC — The first filtered build failed after about 102 seconds because the snapshot batch helper accepted only `std::vector`; added row-table append support in the codec path.
- About 10:17 UTC — The filtered `ClassRecoveryQueryIndexSpillTest.*` build and CTest run passed after the dependent C++ module rebuild. Follow-up refinements made decoded resident batches move into the generation without retaining a duplicate and prevented already mapped type rows from being copied again during a later posting rebuild.
- 2026-10-23 10:30 UTC — The final full `class_recovery --test` run passed CTest 2/2, including all GoogleTests and Mermaid report validation. The command completed in approximately 5.5 minutes including incremental compilation; CTest itself took 75.22 seconds.

### Implementation Details

`SemanticTypeEvidence` is a canonical model fact table with fixed-layout rows, so it can share `SemanticRowTable`'s immutable mapped view without changing its serialized order or semantic model identity. `spill_semantic_model_tables` now applies one 64 MiB resident-capacity threshold and one per-model/process mapping budget to the postings plus resident type-use facts. If type evidence is already backed by a prior model generation, a later reindex leaves its owner intact rather than transiently duplicating its mapping. Mutations still detach a copied row table through copy-on-write.

Snapshot decoding uses `SemanticRowTable::append_from` to move each resident type-evidence batch into the destination generation, avoiding an extra full resident copy during table assembly. Snapshot encoding remains canonical and storage-independent. The mapping policy is applied after decode just as it is after build. Updated module docs, service/test READMEs, telemetry names/attributes, and the P10 design continuation. See [`semantic_table.cppm`](../core/contracts/semantic_table.cppm), [`class_recovery.cppm`](../core/contracts/class_recovery.cppm), [`semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm), [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm), and [`class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm).

### Problems and Resolutions

The first compile exposed one vector-specific snapshot helper. The type-evidence batch is now appended through the table abstraction, with a resident move path and an immutable-backed copy path. A later resource review found that reindexing a model with already mapped type evidence could copy those rows into a second mapping while the prior generation remained pinned. The spill now leaves that fact table on its existing owner and maps only newly resident postings. No unresolved build or test failure remains for this checkpoint.

### Validation

- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — first attempt failed after approximately 102 seconds with MSVC C3889 in `semantic_snapshot_codec.cppm`; the decoded-table helper had no overload for `SemanticRowTable<SemanticTypeEvidence>`.
- The same filtered command was rerun after the decoder fix and passed CTest 2/2. The filtered GoogleTest executable passed; Mermaid validation passed in 30.31 seconds.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '1'; .\build.bat class_recovery --test` — passed on the final implementation; CTest 2/2. The class-recovery GoogleTest executable took 48.04 seconds and Mermaid validation took 27.15 seconds; total CTest time was 75.22 seconds.
- `git diff --check` — passed before this report update.

### Performance and Process Reflection

This continuation took approximately 30 minutes of wall time, estimated from the prior 09:55 UTC checkpoint and the 10:30 UTC final validation. The first focused build took about 1 minute 42 seconds before its codec error. The corrected filtered build took about 9 minutes including dependent module recompilation and Mermaid validation. The final full build/test command took about 5.5 minutes, of which 75.22 seconds were CTest execution. The build command ran three times in this continuation: one failed focused attempt, one passing focused retry, and one passing full feature run. `git diff --check` was run once before this report update. The C++ Core contract change caused recompilation of downstream test modules; the final run reused that completed graph. No agents, extra worktrees, or conflicting changes were involved. Future fact families should first be grouped by fixed versus nested payload representation so they can move through a shared table arena rather than triggering repeated Core contract rebuilds.

### Final Outcome

Canonical type-use facts now spill with rebuildable postings under their combined resident and disk/mapping budgets, survive snapshot encode/decode, and retain copy-on-write mutation semantics. The focused and full Class Recovery checks pass. This is one fixed-layout fact family only: fields, relations, memory state, points-to/escape, contexts, guard/proof payloads, and durable compact generation publication remain open. The P10 gate and overall Program Semantic Model goal are therefore still active and incomplete.

## Canonical Use-Role Spill Continuation (2026-10-23)

### Execution Timeline

- 2026-10-23 10:30 UTC — Began the next bounded P10 row-family increment from clean checkpoint `2dfcd499`; inspected every use-observation mutation, snapshot assembly path, and spill call site.
- 2026-10-23 10:35–10:40 UTC — Converted use-role observations to `SemanticRowTable`, added them to the shared spill mapping, updated build/resume/projection/decode call sites, and expanded direct spill/storage-equivalence tests. The first focused build failed after about four minutes because the unfiltered use-role query still assigned the row table directly to a vector; changed this to a row-range assignment.
- 2026-10-23 10:42 UTC — The incremental retry compiled the service and found a test-only vector-equality assertion against the new row-table type; changed it to compare row ranges.
- 2026-10-23 10:51 UTC — The focused spill filter passed; CTest 2/2, with the selected GoogleTests passing in 0.16 seconds and Mermaid report validation passing in 70.15 seconds.
- 2026-10-23 10:53 UTC — The full Class Recovery suite passed CTest 2/2 in 80.18 seconds without rebuilding.

### Implementation Details

`SemanticUseObservation` is a fixed-layout canonical fact row: it records a value's operation, memory, control-flow, PHI, call-boundary, or callback role together with occurrence handles, optional bit range, context, certainty, and relation provenance. It now uses `SemanticRowTable` and shares posting/type-evidence mapping and combined resident/disk accounting. Snapshot assembly appends row-table batches without creating a second batch copy; model decode rebuilds use-role postings and then applies the same spill policy. Resume skips sort/dedup when the role table remains immutable and already backed; an appended row detaches it through copy-on-write.

The direct spill test now checks all three mapped table families under budget rejection, cancellation, successful mapping, cleanup, and copy-on-write. The model storage-equivalence test checks resident and mapped query results, canonical snapshot bytes, and decoded role rows. See [class_recovery.cppm](../core/contracts/class_recovery.cppm), [semantic_table.cppm](../core/contracts/semantic_table.cppm), [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm), [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm), and [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm).

### Problems and Resolutions

Inspection exposed an immutability edge case: resume invokes canonical sort/dedup even when no new role row was appended, but backed tables correctly reject sorting. Resume now preserves an already sorted backed table and only sorts resident tables. Compilation exposed one service conversion and one vector-specific test assertion; both now use row iterators. Focused and full Class Recovery validations pass.

### Validation

- `git diff --check` — passed before the focused build.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — run three times: first failed after about four minutes with C2679 at `class_recovery_service.cppm:20266` (row-table to vector assignment); second failed after about two minutes during test compilation at `class_recovery_tests.cppm:8183` (row-table equality); third passed. CTest 2/2; filtered GoogleTests passed in 0.16 seconds and Mermaid validation in 70.15 seconds (CTest total 70.90 seconds).
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test` — passed on the warm graph; CTest 2/2. The full test executable took 59.07 seconds and Mermaid validation 21.05 seconds (CTest total 80.18 seconds).
- `git diff --check` — passed after implementation and documentation edits.

### Performance and Process Reflection

This continuation took about 23 minutes wall-clock time from 10:30 to 10:53 UTC. Investigation, editing, and documentation took roughly eight minutes; build/test commands consumed about 15 minutes: the first focused command about four minutes, the second about two minutes, the successful focused rebuild and Mermaid pass about eight minutes, and the final full warm run 80.18 seconds. The focused build command ran three times (two compiler failures, one pass); the full feature command ran once. The full suite was run at the milestone, while the filter gave faster behavioral feedback but still invoked the Mermaid validator. The Core contract change caused a 74-target rebuild. No external setup, agents, worktree conflicts, or duplicated implementation occurred. A future row-family increment can be faster by grouping fixed-layout fact contracts and adding a small conversion audit before triggering the dependent module rebuild.

### Final Outcome

Canonical use-role rows now spill with type-use facts and derived postings under the combined resident and mapping budgets. Snapshot bytes and query behavior remain storage-independent; spill rejection/cancellation preserve resident inputs and copy-on-write keeps prior generations unchanged. Focused and full Class Recovery validation pass. This is still one more fact family within partial P10 coverage: other authoritative facts, nested context/proof payloads, durable compact generations, source-body eviction equivalence, and baseline-scale resource measurements remain open. The overall Program Semantic Model goal is not complete.

## Resumable Dependency-Cursor Spill Continuation (2026-10-23)

### Execution Timeline

- 2026-10-23 10:54 UTC — Committed the use-role spill checkpoint as `f8b7a1fd`; audited remaining model rows for high-volume fixed-layout candidates and selected persisted pointer-transfer cursors.
- 2026-10-23 10:55 UTC — Began converting `SemanticPendingDependency` to the row-table abstraction and extending the bounded mapping, snapshot batch assembly, resume handoff telemetry, and resume-after-reload integration coverage.
- 2026-10-23 11:10 UTC — Focused spill and mapped-resume validation passed CTest 2/2. The filtered test executable passed in 0.35 seconds; Mermaid report validation passed in 64.28 seconds.
- 2026-10-23 11:12 UTC — The full Class Recovery suite passed CTest 2/2 on the warm graph. The test executable took 63.15 seconds and Mermaid validation took 32.71 seconds.

### Implementation Details

The selected rows hold generation-local source/destination/relation handles, bit demand, path context, memory epoch, role, and a deterministic transfer cursor. They now use `SemanticRowTable`, join the combined spill mapping, and are serialized in the same canonical order. Resume copies the bounded queue into its private deque, then drops only its private table reference; the caller's immutable partial generation stays pinned. Telemetry distinguishes ordinary resident capacity from mapped payload bytes because a mapped table has zero vector capacity. Snapshot decoding appends batches through the row-table API. See [class_recovery.cppm](../core/contracts/class_recovery.cppm), [semantic_table.cppm](../core/contracts/semantic_table.cppm), [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm), [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm), and [class_recovery_dependency_resume_tests.cppm](../services/class-recovery/tests/class_recovery_dependency_resume_tests.cppm).

### Problems and Resolutions

No source or test failure occurred in this continuation. Replacing vector storage required an explicit range assignment for the resumed deque suffix and row-range snapshot comparisons. Review also found that prior handoff telemetry described a vector capacity that no longer exists for mapped rows; the span/log now report resident capacity and mapped row payload separately.

### Validation

- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*:ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist` — passed; CTest 2/2. The selected GoogleTests passed in 0.35 seconds and Mermaid validation in 64.28 seconds (CTest total 65.71 seconds).
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test` — passed on the warm graph; CTest 2/2. The full test executable passed in 63.15 seconds and Mermaid validation in 32.71 seconds (CTest total 95.90 seconds).
- `git diff --check` — passed before and after validation.

### Performance and Process Reflection

This continuation took about 18 minutes wall-clock time from 10:54 to 11:12 UTC. Investigation, implementation, and documentation used roughly six minutes; the Core and service dependency rebuild took about 11.5 minutes, followed by a 65.71-second focused test/validator pass and a 95.90-second full feature pass. The focused command ran once and the full command ran once; no retries, failures, package setup, agents, or worktree conflicts occurred. The focused filter still invokes Mermaid validation, so most of its wall time was unrelated report parsing; future checks can run the built GoogleTest executable directly for fast behavioral feedback, then use the complete feature wrapper at milestones.

### Final Outcome

`SemanticPendingDependency` now shares bounded temporary storage with canonical type evidence, use-role observations, and derived postings. The focused mapped-resume test and full Class Recovery suite pass, including snapshot equivalence and Mermaid validation. Other nested-payload facts, context/proof tables, durable compact generations, source-body eviction equivalence, and 200,000-function resource measurements remain open; the overall Program Semantic Model goal and P10 remain active.

## Canonical Escape-Fact Spill Continuation (2026-10-23)

### Execution Timeline

- 2026-10-23 ~11:14 UTC — Confirmed the prior checkpoint `497ded07` and selected `SemanticEscapeFact` as the next bounded P10 family after inspecting its definition and every mutation, sorting, query, snapshot, and resume use.
- 2026-10-23 ~11:17–11:25 UTC — Converted escape rows to `SemanticRowTable`, added a dedicated segment to the shared spill mapping, updated snapshot batch assembly, resume copy-on-write sorting, telemetry, tests, module documentation, and the P10 progress log. Core contract changes triggered a CMake reconfigure and dependent rebuild.
- 2026-10-23 ~11:25 UTC — Focused spill and escape-resume checks passed CTest 2/2; Mermaid validation also passed.
- 2026-10-23 ~11:27 UTC — The full Class Recovery test executable and Mermaid validation passed CTest 2/2.
- 2026-10-23 ~11:29 UTC — Added a public occurrence-filtered escape-query assertion against a decoded mapped model; the focused checks passed again.

### Implementation Details

`SemanticEscapeFact` is a fixed-layout machine-derived route fact: it records the possible region, pointer occurrence, escape sink, optional publishing boundary, context, strength, open-target state, and optional region-relative displacement. `ProgramSemanticModel::escape_facts` now uses `SemanticRowTable`; the class-recovery spill allocator places its rows in a separate aligned segment and counts those rows against the combined resident and mapping budgets. Snapshot encoding keeps the existing canonical JSON shape. Decode batch assembly appends rows without first materializing another table-wide vector, then the same policy maps the rebuilt model.

Resume reads the mapped rows through their immutable range. If widening adds routes, the private generation detaches on its first append and later sorts/deduplicates the resident copy; if no rows change, it keeps the already sorted backing. The temporary copy used to iterate widening rows reports both resident-capacity and mapped-payload bytes and releases its mapping reference after use. Tests cover atomic rejection/cancellation, mapped row equality, copy-on-write isolation, mapped snapshot reload, public occurrence queries through rebuilt postings, and preservation of all preexisting routes during bounded resume. See [class_recovery.cppm](../core/contracts/class_recovery.cppm), [semantic_table.cppm](../core/contracts/semantic_table.cppm), [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm), [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm), [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm), and [class_recovery_dependency_resume_tests.cppm](../services/class-recovery/tests/class_recovery_dependency_resume_tests.cppm).

### Problems and Resolutions

`SemanticRowTable` exposes immutable iterators, so the old vector sort/erase code could not be retained. Canonicalization now uses its checked resident-only `sort` method and adjacent-dedup helper. Resume skips those mutations when the table remains backed; appending widening alternatives triggers copy-on-write first. The existing snapshot-release capacity metric would have reported zero for mapped input, so it now includes the fixed row payload reported by the table. No build or test failure occurred in this continuation.

### Validation

- `git diff --check` — passed before final documentation and after the query assertion.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeTypeAndUseRoleFactsShareTheBoundedMapping:ProgramSemanticModelDependencyResume.EscapeSnapshotIsReleasedAfterWidening` — passed twice, CTest 2/2. First run: CTest total 35.95 seconds; selected executable 0.13 seconds and Mermaid validation 35.36 seconds. Second run after adding the public-query assertion: CTest total 30.02 seconds; selected executable 0.19 seconds and Mermaid validation 29.77 seconds.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test` — passed once, CTest 2/2. The full Class Recovery GoogleTest executable took 61.74 seconds; Mermaid validation took 36.89 seconds; total CTest time was 98.66 seconds.

### Performance and Process Reflection

This continuation took approximately 15 minutes of wall-clock time, estimated from the first inspection at about 11:14 UTC through final focused validation at about 11:29 UTC. Investigation, implementation, tests, and documentation used roughly four minutes; CMake reconfiguration and the single-job Core-dependent rebuild used about eight minutes; the initial focused run, full suite, and final focused rerun together used about 2.75 minutes. The focused command ran twice and the full feature command once; no retries, failures, package setup, agents, worktree conflicts, or duplicated work occurred. The full Class Recovery executable was appropriate at this completed row-family boundary; the second focused run validated the additional public-query assertion without repeating the full suite. A future P10 row-family pass should first inventory all mutation and snapshot paths and then group compatible fixed-layout rows to amortize Core module rebuilds.

### Final Outcome

Escape routes now share bounded temporary storage with type-use, use-role, and resumable dependency rows. Spill rejection and cancellation preserve resident sources, mapped snapshot reload preserves canonical rows, public queries still resolve through rebuilt postings, and resume widening keeps prior routes while using copy-on-write. Focused and full Class Recovery checks pass. Payload-rich points-to, field, relation, memory-state, context, guard/proof facts, durable compact-generation publication, source-body-eviction query equivalence, and measured planning-baseline resource checks remain open; P10 and the overall Program Semantic Model goal remain active and incomplete.

## Points-to Membership and Support-Arena Spill Continuation (2026-10-23)

### Task Statement

Continue bounded P10 storage work by moving points-to memberships and their nested provenance handles into compact canonical row tables. Preserve existing owning query results and the snapshot JSON shape, spill both rows and support handles through the model mapping, retain copy-on-write behavior during resume, and validate storage-independent public queries after snapshot reload.

### Execution Timeline

- 2026-10-23 11:30 UTC (estimated) — Began auditing points-to storage, callsites, snapshot codec, resume code, and query materialization after the escape-fact checkpoint.
- 2026-10-23 11:39 UTC — Identified that exact `reserve(size + 1)` in the new append helper could trigger per-row allocations; changed the row-table API to geometric append reservation and added compact-range and mapped-query coverage. Validation is pending.
- 2026-10-23 ~11:45 UTC — The focused Class Recovery build and test command passed CTest 2/2, including points-to growth, spill, snapshot/query, resume, and Mermaid validation.
- 2026-10-23 11:50 UTC — The complete Class Recovery suite passed CTest 2/2 on the warm graph; Mermaid validation passed.

### Implementation Details

`SemanticPointsToFact` remains the owning value returned by public queries. The model now stores fixed-layout `SemanticPointsToFactRow` rows plus a contiguous `uint32_t` support arena; row offset/count coordinates preserve sorted provenance without one vector allocation per fact. Snapshot encoding emits the existing `supports` array, decoding and resume pack/rebase flat ranges, and query materialization recreates the owning result. Spill assigns separate aligned segments to memberships and support handles. Snapshot validation checks that row ranges are contiguous, in-bounds, sorted, unique, and consume the full arena. `SemanticRowTable::reserve_for_append` keeps single-row builders geometrically growing instead of reserving the exact next size. See [class_recovery.cppm](../core/contracts/class_recovery.cppm), [semantic_table.cppm](../core/contracts/semantic_table.cppm), [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm), [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm), [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), and the points-to storage/resume tests in [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) and [class_recovery_dependency_resume_tests.cppm](../services/class-recovery/tests/class_recovery_dependency_resume_tests.cppm).

### Problems and Resolutions

The first implementation reserved exactly `size + additional` before every row append. Since `std::vector::reserve` need not grow geometrically, that pattern could repeatedly reallocate and copy the entire table. It was replaced with capacity-aware geometric growth in `SemanticRowTable`; batched appends preflight all source ranges before modifying the destination. A snapshot row with an invalid or gapped support offset could otherwise appear to have an empty safe span, so validation now checks direct offsets and requires complete contiguous arena coverage.

### Validation

- `git diff --check` — passed before validation and again after the final report/plan updates.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --gtest_filter=ProgramSemanticModelPointsToStorage.*:ProgramSemanticModelDependencyResume.EscapeSnapshotIsReleasedAfterWidening:ClassRecoveryQueryIndexSpillTest.AuthoritativeTypeAndUseRoleFactsShareTheBoundedMapping` — passed, CTest 2/2. GoogleTest process took 0.11 seconds; Mermaid validation took 49.32 seconds; CTest total was 49.89 seconds. The Core contract change caused CMake reconfiguration and a 76-step single-job dependent rebuild; the command occupied about 6 minutes 46 seconds based on tool-reported waits, with no compiler errors.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test` — passed, CTest 2/2 on the warm build. Full GoogleTest process took 47.37 seconds; Mermaid validation took 21.25 seconds; CTest total was 68.65 seconds. Ninja reported no work to do.

### Performance and Process Reflection

This continuation took roughly 21 minutes wall-clock from the first storage inspection through full validation, estimated from tool timestamps. Investigation and implementation took about 8 minutes; the focused single-job rebuild and CTest pass occupied about 6 minutes 46 seconds, and the warm full feature command took 68.65 seconds. The focused command ran once and the full feature command ran once; neither failed. The selected test executable was fast, while Mermaid validation accounted for nearly all focused-run test time. Reconfiguring the existing build after changing a Core contract rebuilt 76 Ninja steps even though only a narrow filter was requested; this dependency cost was expected and the next row family should be chosen to amortize another Core rebuild. No setup, agents, worktree conflicts, retries, or duplicated implementation occurred.

### Final Outcome

Points-to membership rows and their support provenance now spill as fixed rows plus a flat support arena. Snapshot bytes and public query values retain the prior owning `SemanticPointsToFact` shape; decoded mapped rows, occurrence postings, and resume widening preserve support routes. The focused and full Class Recovery suites pass. This closes only one more P10 storage family: fields, relations, memory alternatives, nested context/proof payloads, durable compact-generation publication, source-body eviction equivalence, and planning-baseline memory/runtime measurements remain open. P10 and the overall Program Semantic Model goal remain active and incomplete.

## Exact-Value Group Member-Arena Continuation (2026-10-23)

### Task Statement

Continue the P10 compact-storage work by removing per-group heap vectors from exact-value identity groups. Preserve canonical group membership, stable model identity, existing snapshot shape and tag propagation behavior; place fixed group rows and member occurrence handles in bounded spillable tables and validate build, decode, query, and snapshot behavior.

### Execution Timeline

- 2026-10-23 11:53 UTC — Started the next storage audit from clean checkpoint `7b128b34`; selected exact-value groups because their only nested payload is a list of occurrence handles and the group IDs remain generation-local.
- 2026-10-23 ~12:02 UTC — Replaced owner vectors in the model with fixed group rows plus one flat member-occurrence arena; threaded both through identity hashing, tag propagation, snapshot codec, spill mapping, row-capacity telemetry, and tests.
- 2026-10-23 ~12:04 UTC — Audit found that streamed snapshot batches need generation-global contiguous group IDs, and exact-value groups are never singleton groups. Added preflight checks, explicit construction-time member sorting, and a no-mutation rejection test for conflicting IDs.
- 2026-10-23 ~12:05–12:10 UTC — Focused Class Recovery build/test passed CTest 2/2. The focused GoogleTest process took 0.08 seconds; Mermaid validation took 18.37 seconds; total CTest time was 18.72 seconds.
- 2026-10-23 ~12:10–12:16 UTC — Full Class Recovery build/test passed CTest 2/2. GoogleTest took 57.55 seconds; Mermaid validation took 72.44 seconds; total CTest time was 130.02 seconds.
- 2026-10-23 ~12:16 UTC — Large-corpus review identified geometric arena slack as avoidable because the temporary partition map already holds final group/member totals. Added a one-pass count and exact pre-reservation before transfer, plus span/log metrics and an assertion for the reservation/capacity values.
- 2026-10-23 ~12:18–12:25 UTC — The grouping/reservation focused build/test passed CTest 2/2. GoogleTest took 0.10 seconds; Mermaid validation took 23.94 seconds; CTest total was 24.08 seconds.
- 2026-10-23 ~12:25–12:26 UTC — Final full Class Recovery build/test passed CTest 2/2 without rebuild work. GoogleTest ran 205 tests across 44 suites: 204 passed and the process-quota worker was intentionally skipped. Mermaid validation parsed 4,835 diagrams across 674 reports; total CTest time was 59.08 seconds.
- 2026-10-23 ~12:27 UTC — Passed the staged diff check and committed the validated exact-value group storage checkpoint.

### Implementation Details

`ProgramSemanticModel` now stores fixed `(id, member_offset, member_count)` rows in `SemanticRowTable` and occurrence handles in one flat `SemanticRowTable<uint32_t>` arena. The owning `SemanticExactValueGroup` remains as a value-oriented input/materialization type, and snapshot JSON still emits the same `{id, members}` objects. Construction sorts each component before packing, counts final group/member rows, and reserves both model tables once; identity hashing and semantic-tag propagation read flat ranges directly. Snapshot decode appends streamed batches by rebasing member offsets while requiring dense generation-global IDs, and snapshot validation checks minimum group size, contiguous arena coverage, sorted unique members, and occurrence back-references. Both tables receive separate aligned spill slots, backing telemetry, budget/cancellation coverage, and copy-on-write checks. The 4,097-group storage test checks geometric capacity growth, order, materialization, batch offset rebasing, and rejection of conflicting batch IDs before mutation. Grouping telemetry exposes reserved row counts and actual table capacities. See [class_recovery.cppm](../core/contracts/class_recovery.cppm), [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm), [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm), and [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm).

### Problems and Resolutions

The first table helper rebased occurrence ranges but did not state that group IDs in decoded batches are already generation-global. Treating it as a generic merge of independent models could duplicate group IDs and invalidate every occurrence back-reference. The helper now requires and checks that the source batch begins exactly at the destination's current group count, without changing those IDs. Validation also now rejects empty and singleton groups, matching the builder's canonical behavior. A Core contract documentation adjustment after the first focused run changed the module fingerprint and caused one additional dependent rebuild before the first full suite. The later pre-reservation and telemetry assertion also caused a service/test-module rebuild, followed by a warm full suite. No code or test failure occurred. One investigative command incorrectly piped `rg` to Unix `head` in PowerShell; it failed immediately and was rerun with `Select-Object -First` in under a second.

### Validation

- `git diff --check` — passed after the source, README, report, and plan edits. Git emitted only its configured LF-to-CRLF notices and a missing optional commit-graph warning.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --gtest_filter=ProgramSemanticModelExactValueGroupStorage.*:ClassRecoveryQueryIndexSpillTest.AuthoritativeTypeAndUseRoleFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent` — passed, CTest 2/2. The Core contract change triggered a 74-step single-job dependent rebuild and CMake reconfiguration; the command occupied about 4 minutes 40 seconds based on tool-reported waits. The selected GoogleTest process took 0.08 seconds; Mermaid validation took 18.37 seconds.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryValueIntegration.DiscoversExactAndComputedRelationsWithoutASelectedRoot:ProgramSemanticModelExactValueGroupStorage.*` — passed, CTest 2/2. The service and dependent test modules were rebuilt in about 7 minutes 30 seconds based on tool-reported waits. The selected GoogleTest process took 0.10 seconds; Mermaid validation took 23.94 seconds; CTest total was 24.08 seconds.
- Final `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test` — passed, CTest 2/2 with Ninja reporting no work to do. GoogleTest took 40.46 seconds (204 passed, one process-quota worker skipped); Mermaid validation took 18.59 seconds and parsed 4,835 diagrams in 674 reports; CTest total was 59.08 seconds.

### Performance and Process Reflection

This continuation took about 33 minutes wall-clock from the report's 11:53 UTC start through final checks at 12:26 UTC. Investigation, implementation, and documentation took roughly 13 minutes; four build/test commands occupied about 19 minutes 40 seconds total, including about 3 minutes 52 seconds of CTest execution. Two focused and two full feature runs were used: focused checks covered group storage/spill and then builder telemetry; full checks covered snapshot compatibility, the broader service, and all generated Mermaid reports. All passed. A Core documentation edit after the first focused check caused an avoidable dependent rebuild; grouping interface and comment edits before the first build would have saved about 6 minutes. The later service/test change required a rebuild of importing test modules under the C++ module graph. No setup delay, implementation failure, agent/worktree conflict, or duplicated implementation occurred; the one failed shell search was corrected in under a second. The main checkout had unrelated dirty files; all work remained isolated in this task worktree. No full-project build was run. The expected storage change, calculated for the 10-million-value upper-bound case where all values form two-member groups, reduces fixed group-row payload from about 160 MB (`5M * 32 B`) to about 120 MB (`5M * 24 B`); the 40 MB member-handle payload remains logically unchanged and is pre-reserved once. If the model spill threshold is crossed, these rows add about 160 MB to the temporary mapped file; the mapping is released with the model owner and is not durable. These are payload estimates, not measured RSS or a 200,000-function benchmark; allocator metadata, OS page residency, and staging peak are excluded. The model build performs one additional linear member copy into the flat arena, while removing per-group heap-vector blocks from the published model and enabling contiguous traversal.

### Final Outcome

Exact-value identity groups now use fixed rows and a shared spillable member arena with one pre-reserved destination allocation, while preserving serialized JSON and semantic model identity. Focused and full Class Recovery suites pass, including snapshot checks and Mermaid validation. This closes only this P10 storage family: other nested fact families, durable compact-generation publication, source-body eviction equivalence, and planning-baseline resource measurements remain open; P10 and the full Program Semantic Model goal remain active and incomplete.
