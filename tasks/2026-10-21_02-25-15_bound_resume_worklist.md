# Bound Resumable Dependency Worklist Storage

## Task Statement

Continue the active Program Semantic Model implementation from checkpoint `0aa5c8bb`. Inspect the P3 worklist requirements in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` and reduce the newly introduced resumable pointer-dependency worklist's unbounded retained-row growth without dropping work or weakening completeness/frontier claims. Preserve resumability across schema snapshots and immutable generations, keep work identity qualified by source membership, relation/range demand, semantic role, context, memory epoch, and session, and maintain focused tests, telemetry, and synchronized documentation. Keep the broader Program Semantic Model objective active.

## Execution Timeline

- 2026-10-21 02:25:15 UTC - Started after commit `0aa5c8bb`; verified the repository was clean after checkpointing the prior P3 increment.
- 2026-10-21 02:25-02:30 UTC (approx.) - Traced build and resume queue construction, snapshot identity/schema rules, compatibility migration helpers, and the existing pointer-resume integration fixture. Confirmed one queued row was retained for every outgoing relation.
- 2026-10-21 02:30-02:34 UTC (approx.) - Replaced new-build scheduling with one cursor per source membership, persisted the deterministic transfer ordinal in schema v42, retained schema-v41 legacy-row identity behavior, and added high-fanout test coverage.
- 2026-10-21 02:33-02:37 UTC (approx.; command duration 4m14s) - Ran the focused Class Recovery build/test wrapper. Both then-current dependency-resume tests passed and Mermaid validation parsed 4,753 diagrams across 660 reports. Follow-up telemetry naming and a fixture-strength assertion were edited after this run, so final validation remains pending.
- 2026-10-21 02:37-02:42 UTC (approx.; command duration about 5m05s) - The first full Class Recovery pass ran 162 tests and exposed 26 stale schema/report expectations. No independent semantic assertions failed. Confirmed all 16 report diffs were limited to model identity strings, then updated expected schema versions and reviewed report snapshots.
- 2026-10-21 02:48-02:53 UTC (approx.; command duration about 4m35s) - Reran the full Class Recovery target successfully: all 162 GoogleTests passed; Mermaid validation parsed 4,753 diagrams across 660 reports.
- 2026-10-21 02:53 UTC - Created the requested checkpoint commit for this increment; the current task report is included in that commit.

## Implementation Details

- Added `SemanticPendingDependency::transfer_ordinal` in [class_recovery.cppm](../core/contracts/class_recovery.cppm). New rows name the next directed edge in a deterministic per-source adjacency list; an absent ordinal is reserved for schema-v41 edge-per-row snapshots.
- Updated [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) so build and resume enqueue one compatible edge at a time and advance the cursor even when an edge derives a duplicate or reaches a coordinate-overflow frontier. Resume validates that each cursor ordinal resolves to its stored relation and that no source membership has duplicate cursors. New cursor identities use identity v25; legacy non-empty edge queues retain v24 hashing.
- Updated [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) to emit schema v42, serialize the optional ordinal, require it in v42 rows, and decode older v41 queue rows without inventing an ordinal.
- Extended [class_recovery_dependency_resume_tests.cppm](../services/class-recovery/tests/class_recovery_dependency_resume_tests.cppm) with a 48-branch COPY/LOAD fixture, cursor uniqueness and size assertions, snapshot round-trip, repeated bounded resume, and points-to checks for every branch. Existing chain coverage still verifies stale/zero-budget rejection, completeness, and span attributes.
- Updated service/test documentation, the current schema label in the packed-memory golden report, the schema migration helper, and the P3 checklist/log in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The first batched PowerShell inspection command failed to parse because its `rg` pattern embedded an escaped quote. No files changed; the searches were rerun as separate commands with simpler quoting.
- The first documentation patch did not match the service README's exact line wrapping and made no changes. I reread the source paragraph and applied a narrower exact patch.
- The initial focused test command triggered CMake reconfiguration and a broad dependent C++ module rebuild after the public contract changed. It completed successfully in about 4m14s; this was dependency rebuild cost rather than a source or environment failure.
- The first unfiltered test run had 26 failures: 22 assertions still expected schema v41, while eight paired report snapshots had only stale model-identity hashes. Updated current-version assertions to v42, refreshed the reviewed generated snapshots, and reran the complete target successfully; no graph, field, or traversal content differed in those reports.

## Validation

- `git diff --check` passed after the main edits; Git only reported repository line-ending normalization notices.
- `build.bat class_recovery --test --gtest_filter=ProgramSemanticModelDependencyResume.*` completed successfully once before the last telemetry/test-assertion edits: 2/2 CTest entries passed, including both GoogleTests and Mermaid validation (4,753 diagrams across 660 Markdown reports). The first build took about 4m14s; the selected GoogleTests took 157ms total and Mermaid validation took 35.51s.
- First full command, `build.bat class_recovery --test`, ran all 162 GoogleTests and exposed the 26 stale schema/report expectations described above; its Mermaid validation passed in 106.77s. Total CTest duration was 156.65s.
- Final command, `build.bat class_recovery --test`, passed all 162 GoogleTests (38.45s) and Mermaid validation (96.70s; 4,753 diagrams across 660 reports), with 2/2 CTest entries passing and 137.30s total CTest duration.
- `git diff --check` was run twice and reported no whitespace errors. Current schema-v41 test search returns only the intentional v41 migration helper. The generated and saved report content now matches under the full test suite.

## Performance and Process Reflection

- Total wall-clock task duration was about 28m21s, from the recorded 02:25:15 UTC start to the 02:53:36 UTC final check. Investigation/design and editing/documentation together used about 14m26s (estimate); build/test/wait time across the focused run and two full runs was about 13m54s.
- The focused wrapper ran once (about 4m14s); the unfiltered wrapper ran twice (about 5m05s for the stale-expectation failure and about 4m35s for the final pass). C++ module dependency invalidation required recompiling the shared test executable; CTest itself took 37.71s, 156.65s, and 137.30s respectively. The selected GoogleTests took 157ms; full GoogleTests took 49.31s on the first run and 38.45s on the successful run; Mermaid validation took 35.51s, 106.77s, and 96.70s.
- One quoting error and two patch-context misses cost under a minute combined and made no unintended edits. The build ran in this worktree; no rebase, blocked-file, or duplicated-work conflicts occurred. A previously observed build in another worktree was not part of this validation and did not alter this checkout.
- A faster similar pass would first update all schema assertions and migration snapshots in the same change as the schema bump, then run one filtered test before one complete feature suite. This would have avoided the first full suite's predictable golden-version failures.
- For similar changes, first inspect migration/schema boundaries and exact README context in separate small reads, then make the public contract and codec changes together before the focused module build to avoid avoidable rebuilds.

## Final Outcome

- This bounded-retention increment is complete, validated, and checkpointed. P3 still has open requirements for resumable non-pointer dependency families and explicit whole-program memory-state epoch identity; the broader Program Semantic Model objective remains active.
