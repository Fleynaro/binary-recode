# Program Semantic Model Next P10 Gap

## Task Statement

Continue implementing the Program Semantic Model and class-recovery service described by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including its Global DFG extensions, Core contracts, service, observability, automatic whole-program analysis, durable compact index, and planned unit, integration, and stress tests based on `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. The overall goal remains active until every planned requirement is implemented and validated. For this iteration, audit the current post-`e6700951` P10/P12 state, select a concrete remaining requirement, implement it with focused regression coverage, update documentation/design notes, and validate it without redefining the overall goal around this increment. The user also asked for a clear status explanation of the SQLite and rename references.

## Execution Timeline

- 2026-10-27 02:48:24 UTC: Created this report before auditing the next gap. Confirmed the active worktree was `C:/RE/wt/global-isolated-dfg/re`, clean, at `e6700951`.
- 2026-10-27 02:49 UTC (approx.): Audited P10–P12 and existing residency tests. Confirmed `ReloadedQueriesAndProvenanceSurviveZeroBodyCache` covers three graph bodies loaded from a portable snapshot under a zero-byte cache, semantic snapshot query parity, and content-qualified provenance lookup after decode.
- 2026-10-27 02:50 UTC (approx.): Searched the build projection’s graph-row consumers. `local_input_reads` had one semantic consumer in ABI formal discovery but remained allocated until final graph projection teardown.
- 2026-10-27 02:51 UTC (approx.): Released detached local-input-read rows directly after formal discovery and added span/log counts plus a residency regression using a machine-backed entry read.
- 2026-10-27 02:52–02:55 UTC (approx.): Updated tests README and the P10 progress log. Ran the focused build/test command; the existing build reconfigured and rebuilt dependent C++ modules, then CTest completed successfully.
- 2026-10-27 02:56 UTC: Ran the selected GoogleTest directly and all seven `ClassRecoveryResidencyTest.*` cases; both passed. Reviewed the diff and confirmed there is no rename in the current worktree.

## Implementation Details

- Added an early release stage in `services/class-recovery/src/class_recovery_service.cppm`. Once ABI formal demands are seeded from actual entry reads, it frees each detached `FunctionWorkGraphProjection::local_input_reads` vector. This reduces retained cross-stage storage while preserving the source Global DFG, model facts, and later call resolution.
- The release span and structured log report functions containing rows, row count, inline vector-capacity estimate, estimate scope, and zero remaining rows.
- Updated `ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` in `services/class-recovery/tests/class_recovery_tests.cppm` to use a machine-backed entry-read fixture and assert exact row count, nonzero released capacity, zero remainder, correct release order, and retained semantic results.
- Documented the regression in `services/class-recovery/tests/README.md` and recorded this increment in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`.
- The status question was checked against the current worktree. This change adds no SQLite usage and no file rename. Existing SQLite references come from repository-level storage infrastructure and `semantic_snapshot_quota_ledger.cppm`; the Class Recovery semantic fact/page store in this area uses temporary file-backed pages and a bounded page cache.

## Problems and Resolutions

- P10/P12 contain broad unfinished gates, so the next change was selected from a concrete last-consumer audit instead of treating the prior paging change as full completion. The source-body eviction/provenance test already exists and passes in the current suite; the uncovered local-input vector lifetime was a smaller, independently testable memory improvement.
- The first focused build took about 178 seconds because touching the large service C++ module triggered CMake regeneration and broad dependent module/test rebuilds. The service and tests compiled successfully; subsequent direct test runs reused the resulting executable.
- The user asked about “rename.” `git status --short` and `git diff --name-status HEAD` showed no renamed paths; only the source, test, documentation, design-plan, and required task-report files were modified/untracked. Prior report-folder moves may appear as Git-detected renames in historical diffs, but none are part of this change.

## Validation

- `git diff --check` — passed; only Git line-ending normalization warnings were emitted.
- `services\\class-recovery\\build.bat --test --gtest_filter=ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` — build and CTest passed. Build command elapsed approximately 178.4 seconds across the initial 30-second call and five bounded session waits; CTest reported both selected executables successful in 0.32 seconds. The direct executable run below confirms one actual GoogleTest case matched.
- `build\\services\\class-recovery\\tests\\class_recovery_tests.exe --gtest_filter=ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` — 1 test passed in 9 ms.
- `build\\services\\class-recovery\\tests\\class_recovery_tests.exe --gtest_filter=ClassRecoveryResidencyTest.*` — all 7 residency tests passed in 32 ms.
- The full Class Recovery test matrix and the P12 200,000-function representative-density/RSS/throughput gates were not rerun in this increment.

## Performance and Process Reflection

- Total elapsed time from task-report creation through final validation was approximately 8 minutes 27 seconds (02:48:24–02:56:51 UTC).
- Investigation and source/test review took approximately 2 minutes; implementation and documentation took approximately 2 minutes; the focused C++ build took 178.4 seconds; direct test execution totaled less than one second.
- One focused build command was run. It rebuilt many dependent modules because the changed module is central to the Class Recovery test target; this is the main time cost. The focused GoogleTest filter and then the seven-case residency suite provided fast validation without rerunning the full integration matrix.
- No subagents, parallel worktrees, rebases, or merge conflicts were involved. The worktree was clean at task start. No optimization benchmark or large-scale RSS claim was made because the change is a lifecycle release and P12 representative-scale validation remains open.
- A similar change would be faster with a narrower build target that avoids recompiling all dependent test translation units after edits to the large service module, if the project’s module dependency graph permits it.

## Final Outcome

- Completed one verified P10 build-residency increment and its regression/documentation updates.
- The report’s SQLite/rename audit found no SQLite addition and no rename in the current worktree. SQLite exists elsewhere in repository storage dependencies; it is not the Class Recovery semantic page store.
- The overall Program Semantic Model goal is not complete. P10 still needs broader authoritative-table/build-residency and resource-bound validation; P11 and P12 remain open, including the full stress matrix and representative-scale measurements.
