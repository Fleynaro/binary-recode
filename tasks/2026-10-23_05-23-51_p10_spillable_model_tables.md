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
