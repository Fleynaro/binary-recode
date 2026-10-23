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

## Final Outcome

The constant-time capacity lower bound, its span/log attributes, focused telemetry assertions, and corresponding documentation are implemented and validated. This is a measurement checkpoint only: spillable fact/context/proof tables and compact generation publication remain open, so P10 and the broader Program Semantic Model objective are not complete. The full class-recovery suite passed with one pre-existing intentional skip, and this checkpoint is committed before proceeding to the actual bounded table-storage design.
