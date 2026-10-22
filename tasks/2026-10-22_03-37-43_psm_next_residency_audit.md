# PSM Continuation: Next Residency and Correctness Slice

## Task Statement

Continue implementation of the Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, following checkpoint `c9a4bae2`. Audit detached CFG block residency and eliminate any copied predecessor/successor adjacency that duplicates the canonical CFG-edge table, but only if all Class Recovery consumers can continue to reconstruct the same routes. Add bounded telemetry and regression coverage, update module documentation and the PSM ledger, run focused and complete Class Recovery VERIFY validation, commit a validated checkpoint, and keep working toward the full objective rather than treating this slice as completion.

## Execution Timeline

- 2026-10-22 03:37:43 UTC - Confirmed checkpoint `c9a4bae2` and a clean worktree; started the next PSM audit slice.
- 2026-10-22 03:39 UTC - Audited all `GlobalDfgBlock` uses in Class Recovery: durable CFG identity needs block ID/first instruction, incomplete-edge explanation needs the last block operation, and lifetime analysis needs entry membership, ordered operations, and the loop-header bit. No Class Recovery consumer reads block predecessor/successor lists; the lifetime pass already derives both directions exclusively from `cfg_edges`.
- 2026-10-22 03:40 UTC - Changed graph projection handoff to copy only consumed block facts and added exact incoming/outgoing omitted-row and source-capacity telemetry. Expanded the existing CFG residency regression to use a guarded branch and check all CFG identities and the guarded payload observation.
- 2026-10-22 03:42 UTC - Focused VERIFY passed after a CMake regeneration and 54-task Ninja rebuild; the targeted GoogleTest and Mermaid validation both passed.
- 2026-10-22 03:44 UTC - Complete Class Recovery VERIFY passed (all C++ cases and Mermaid validation); `git diff --check` and the final consumer audit passed.

## Implementation Details

Changed `make_function_work_graph_projection` in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) to construct each detached block from its ID, instruction sequence, operation sequence, and loop-header marker, leaving predecessor/successor lists empty. This avoids cloning edge membership twice: the detached `cfg_edges` rows are authoritative and the lifetime pass already derives predecessor/successor indexes from those rows. Before releasing each source lease, the graph-handoff stage counts the omitted incoming/outgoing memberships and the source vector-capacity bytes that would otherwise have been copied; those values are published as bounded span attributes and one structured lifecycle log. The existing `ClassRecoveryResidencyTest.ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` now builds a guarded branch, compares exact omitted counts against the source graph, checks all CFG identities and the guarded +0x10 field remain, asserts detached block links are empty at the later release boundary, and retains the downstream zero-block check. Updated the module README, source/test inventories, and [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

The first multi-hunk edit used a stale description of the graph-projection helper and was rejected without changing files. Re-read the current wording and applied smaller patches against the actual source. The first code build and both subsequent validation runs succeeded; no semantic, compiler, or environment failures occurred.

## Validation

- `git diff --check` - passed; only expected LF-to-CRLF notices were printed.
- `\.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` - passed. CMake regenerated and Ninja completed 54 tasks (including the changed service and aggregate test module); the filtered C++ executable passed and Mermaid validation passed (22.21 seconds), CTest total 22.47 seconds. Wrapper elapsed time was approximately 148 seconds, including four bounded continuations under the command runner's 30-second cap.
- `\.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed the full Class Recovery C++ test executable (14.26 seconds) and Mermaid validation (22.21 seconds); CTest total 36.49 seconds. Ninja reported no work to build; wrapper elapsed time was approximately 37 seconds.
- Source audit confirmed Class Recovery reads block predecessor/successor vectors only for the post-lifetime release accounting; route reconstruction uses `cfg_edges`.
- No full-project suite, formatter, or static-analysis command was run.

## Performance and Process Reflection

This slice took about 7 minutes 34 seconds from 03:37:43 through 03:45:17 UTC. Consumer/lifetime investigation took roughly 2 minutes; implementation, exact counters, branch regression, and docs took roughly 2 minutes; the focused cold wrapper took about 148 seconds; complete incremental verification took about 37 seconds; diff review and report updates took about 1 minute. The focused wrapper regenerated CMake and compiled 54 Ninja tasks, requiring four bounded output continuations; its large vcpkg package summary was environment/tool output and all dependencies were already installed. The targeted regression ran once, and the complete service suite ran once. Complete Class Recovery VERIFY was appropriate because CFG edges influence identity, frontier placement, and object lifetime analysis. No tests failed, no dependency install was needed, and there were no worktree/agent conflicts or duplicated edits. A warm module dependency scan would shorten this validation path; the supported service wrapper was retained.

## Final Outcome

Detached CFG blocks no longer retain cloned predecessor/successor edge-ID buffers. Exact CFG route identities, guarded payload evidence, and downstream reclamation are covered by the branch regression; focused and complete Class Recovery VERIFY plus Mermaid validation pass. The change is ready for checkpoint commit. This only reduces one graph-handoff duplication: the full operation/value projections, remaining contexts/facts, bounded whole-build residency, and P10 persistence work remain unfinished.
