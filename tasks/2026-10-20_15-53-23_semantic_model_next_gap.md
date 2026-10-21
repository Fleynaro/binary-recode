# Program Semantic Model Next Implementation Gap

## Task Statement

Continue the user's active objective to implement the Program Semantic Model from `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including its required tests and the stress fixture, after checkpoint commit `b4c47ef2`. For this increment, advance the P3 requirement for an explicitly resumable dependency worklist: preserve pointer-transfer dependencies with their source membership, relation and destination, bit demand, semantic role, context, memory-state epoch handle, and pinned query session; resume from an immutable model after snapshot reload without retaining Global DFG graph bodies; validate stale or malformed work; and keep completeness/frontier claims sound. Add focused tests, OpenTelemetry and structured logging, and synchronized English documentation. Keep the larger implementation goal active and do not claim the complete design is finished.

## Execution Timeline

- 2026-10-20 15:53:23 UTC - Started after checkpoint commit `b4c47ef2`; the worktree was clean.
- 2026-10-20 - Compared the P3 plan gate with `derive_abstract_memory_facts`; the existing pointer queue already carried contextual axes but was build-local and could not be resumed after budget exhaustion.
- 2026-10-20 - Added the public pending-dependency contract, snapshot schema v41 persistence, and an immutable resume API. A first regression exposed that queue-retention truncation could leave only a frontier and silently omit queued relations; changed the budget to limit processing while retaining every scheduled compact dependency row.
- 2026-10-20 - Added snapshot round-trip, bounded repeated-resume, stale-generation, zero-budget, completeness-restoration, and span-attribute coverage. Updated schema-v41 expectations, the v41-to-v40 migration fixture, test documentation, and the affected packed-memory report baseline.
- 2026-10-20 - Ran the focused dependency test, snapshot tests, and full Class Recovery test target. The first full run found one stale golden-report schema label; refreshed that single line and reran successfully.
- 2026-10-21 - Revalidated the final frontier-retirement adjustment with the focused dependency-resume test and Mermaid parser; both passed on the final source state.

## Implementation Details

- [class_recovery.cppm](../core/contracts/class_recovery.cppm) now defines the value-only `SemanticPendingDependency` record and `resume_pending_dependencies` contract.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) serializes the pointer-transfer queue when build processing reaches its budget, validates the model digest and queued handles before use, resumes bounded deltas without Global DFG body access, updates points-to/escape facts and query postings, and instruments the resume boundary with bounded span attributes and structured outcome logs.
- [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) writes/reads schema v41, migrates older schemas to an empty queue, and validates dependency direction, bit demand, context, source membership, and memory-state event handles.
- [class_recovery_dependency_resume_tests.cppm](../services/class-recovery/tests/class_recovery_dependency_resume_tests.cppm) builds a 24-step Low P-code pointer-adjustment fixture, round-trips a partial queue, resumes in small deltas, checks stale/zero-budget failures and completeness restoration, and asserts resume-span counters. [CMakeLists.txt](../services/class-recovery/tests/CMakeLists.txt) registers it and enables MSVC `/bigobj` for the aggregate test executable.
- Updated [service README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), schema-v41 assertions/migration helpers in [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm), and the packed-memory golden report [S3_10PackedCurrentMemoryAlternativesRetainBitRanges.md](../services/class-recovery/tests/reports/semantic_model/S3_10PackedCurrentMemoryAlternativesRetainBitRanges.md).
- Appended the implementation status and remaining P3 limits to the [Program Semantic Model plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The plan remains open for a bounded-retention adjacency cursor, dependency families beyond pointer inclusion, and whole-program memory epoch keys.

## Problems and Resolutions

- The initial compile-only `build.bat class_recovery` invocation reused a tests-disabled build cache and failed because `class_recovery_tests` was not configured. Reconfigured through the supported `--test` mode; this was a build-configuration issue.
- MSVC first failed compiling the existing aggregate test object with C1128, “number of sections exceeded object file format limit.” Added `/bigobj` to the test target, matching the library's existing setting.
- The first new test compile used `graph->values` on a `Result<shared_ptr<...>>`; corrected it to use the dereferenced immutable graph.
- The first runtime regression showed an empty persisted queue despite a pointer-propagation budget frontier. Root cause: scheduling itself stopped at `maximum_work_items`, discarding the unscheduled fan-out. Scheduling now preserves every compact dependency and the budget limits processed work. This keeps work resumable but leaves queue-storage budgeting as a scale risk.
- Full VERIFY first reported only a stale `schema-v40` sentence in the packed-memory golden report. Updated its schema label to v41; the subsequent full suite passed.
- The task worktree is `C:\RE\wt\global-isolated-dfg\re`; an initial command used the default `C:\RE\re` checkout, so all inspection/build commands were then pinned explicitly to the task worktree.

## Validation

- `build.bat class_recovery` - failed once in 8.45 s because the reused CMake cache had tests disabled and the wrapper requested a nonexistent test target; subsequent `build.bat class_recovery --test ...` reconfigured the target graph.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsOrdinaryFieldStoreAcrossTransitiveCalls` - failed after approximately 90 s with MSVC C1128. Resolved by `/bigobj` on `class_recovery_tests`.
- `build.bat class_recovery --test --gtest_filter=ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist` - first compile failed in 23.51 s due to the test's graph dereference; the next run compiled but exposed the lost-queue bug. A later adjustment-chain attempt still failed the queue assertion. After removing scheduling truncation, the focused test and Mermaid validator passed (build/test command approximately 129 s, including dependency recompilation and report parsing).
- `build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotTest.*:ProgramSemanticModelDependencyResume.*` - passed snapshot compatibility and the new resume test, with Mermaid validation; repeated after adding pre-resume handle validation and passed again. The final run took approximately 118 s, largely because C++ module interface changes rebuilt dependent modules.
- First `build.bat class_recovery --test` full feature run executed 161 GoogleTests: 160 passed and one failed only because the generated report said schema-v41 while its baseline still said schema-v40. Mermaid validation passed. After updating the baseline, the rerun passed all 161 GoogleTests across 38 suites and Mermaid validation (CTest total 29.33 s; GoogleTests 12.14 s; Mermaid validation 17.16 s).
- After the final frontier-retirement edit, `build.bat class_recovery --test --gtest_filter=ProgramSemanticModelDependencyResume.*` passed the filtered GoogleTest and Mermaid validation on the final source state (CTest total 85.12 s; filtered GoogleTest 0.37 s; Mermaid parsing 84.27 s). The prior all-161 run predates only this small frontier-status adjustment; the final code change compiled and its directly affected resume test passed.
- `git diff --check` passed. No formatter, clang-tidy, or unrelated project test suite was run.

## Performance and Process Reflection

- Start: 2026-10-20 15:53:23 UTC. Final report update: 2026-10-21 02:24 UTC. Total wall-clock duration was about 10 h 31 min, including roughly 9 h between implementation turns when no commands were running.
- Estimated active effort: about 17 minutes investigating implementation/plan and test behavior, 12 minutes editing and reviewing code/docs, and 12 minutes in builds/tests/tool waits (estimates from command spans; category boundaries overlap slightly).
- The Class Recovery wrapper was invoked 11 times across compile-only, filtered, and full-suite checks, including one initial C1128 attempt. Six focused or filtered validation attempts were made before the full suite; the final dependency test and both snapshot-filter runs passed. The full class-recovery suite ran twice: one golden mismatch, then all 161 passed.
- Most wall time came from rebuilding C++ module dependants after contract/codec/service interface changes; Ninja rebuilt up to 30 test objects in a snapshot validation run. Focused validation was used first, then the full relevant service suite at the schema/report milestone. This avoided unrelated project builds while checking all direct Class Recovery dependants.
- Retry cost was roughly 5 minutes across the initial test compile error, two failing queue assertions, one stale report baseline, and final tool-session recovery. `/bigobj` added a separate one-time toolchain correction. A different build was observed in the separate `pcode-vm` worktree; there was no same-worktree conflict or agent duplication.
- A faster iteration would isolate the new resume test in a smaller executable or module target, and would avoid changing the exported C++ contract and snapshot codec in separate rounds; the project currently links all Class Recovery test modules into one large executable.

## Final Outcome

- The pointer-inclusion worklist can now survive snapshot reload and continue through immutable bounded delta generations. Current schema, migration expectations, report baseline, tests, telemetry, and documentation are synchronized, and the full Class Recovery test target passes.
- This does not complete P3 or the larger Program Semantic Model objective. The current queue handles pointer inclusion only; queue storage may exceed the processing budget; future work must add a bounded-retention adjacency cursor, resume other semantic dependency families, and replace the event fact handle with the required whole-program memory epoch model.
