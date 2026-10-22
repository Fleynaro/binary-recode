# PSM Continuation: Compact CFG Operation Membership

## Task Statement

Continue the PSM P2 detached-projection residency audit after checkpoint `369c4ee8`. Inspect every Class Recovery consumer of per-block operation membership, reduce detached storage to the smallest facts that preserve branch-frontier explanation and all other behavior, and retain a safe fallback if the source graph does not satisfy the required invariant. Add focused regression coverage and aggregate span/log telemetry for omitted memberships, update module documentation and the PSM design ledger, run focused and complete Class Recovery VERIFY checks, commit the validated checkpoint, and continue the larger PSM objective.

## Execution Timeline

- 2026-10-22 03:55:53 UTC - Started the next P2 projection-residency slice after committing the previous execution-report update as `8730803d`.
- 2026-10-22 03:56 UTC - Consumer audit found block operation IDs are needed by CFG-frontier explanation and two call-delimited lifetime passes; this prevents dropping memberships without replacing those consumers.
- 2026-10-22 03:58 UTC - Added exact structural validation for dense canonical operation IDs, parent-block ownership, per-block subsequence order, and call-boundary coordinates. Verified graphs retain only each block's final operation ID; malformed graphs retain complete block lists.
- 2026-10-22 04:00 UTC - Updated lifetime transfer to use sparse call-boundary bits grouped by block and to assign operation epochs in one canonical operation scan. Extended the guarded fixture with an opaque call between two reads of the same receiver field and added span/log/epoch assertions.
- 2026-10-22 04:02 UTC - Updated service/source/test documentation and the PSM design ledger; `git diff --check` passed.
- 2026-10-22 04:03 UTC - Focused Class Recovery VERIFY passed, including the targeted residency case and Mermaid validation.
- 2026-10-22 04:04 UTC - Complete Class Recovery VERIFY passed. Final review then replaced the temporary validation hash map with direct dense block-ID cursors, avoiding an extra directory allocation while the source graph lease is pinned.
- 2026-10-22 04:08 UTC - Repeated the focused Class Recovery VERIFY after that simplification; the targeted epoch regression and Mermaid validation passed.
- 2026-10-22 04:09 UTC - Repeated the complete Class Recovery VERIFY on the final implementation; both CTest entries passed and final diff review completed.
- 2026-10-22 04:10 UTC - Tightened the test to require distinct zero/nonzero lifetime epochs and completed the required declaration/body comments.
- 2026-10-22 04:13 UTC - Repeated focused VERIFY after the final test/comment edits; the C++ case and Mermaid validation passed.
- 2026-10-22 04:15 UTC - Repeated full Class Recovery VERIFY after all edits; the complete service executable and Mermaid validation passed.
- 2026-10-22 04:15 UTC - Created checkpoint `e21af8a3` (`perf(class-recovery): compact CFG operation memberships`) after the final staged-diff check.

## Implementation Details

Added `has_canonical_block_operation_membership` and the compact/fallback projection choice in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm). The validation checks dense block and operation IDs, each operation's parent-block coordinate, each block's exact canonical operation subsequence, and every call boundary's operation/block pair. A per-block cursor vector validates the source without building a second hash directory while the source graph is pinned. A verified projection retains only the final operation in each nonempty block because CFG-frontier explanation uses that terminator; all other lifetime work now reads canonical operations. Unverified inputs keep their original per-block vectors.

For verified graphs, lifetime fixed-point transfer uses only the compact call-boundary bits grouped by block. Per-operation epoch assignment scans the canonical operation vector once and maintains the current set independently for each parent block, preserving operation order within each block. Handoff telemetry reports source/retained/omitted membership rows, omitted row-payload bytes, compacted/fallback function counts, and the selected strategy in both the span and lifecycle log. The updated [residency regression](../services/class-recovery/tests/class_recovery_tests.cppm) places an opaque call between two reads through one unique-space pointer alias and checks that the field retains both empty and call-delimited lifetime epochs, as well as CFG identity, guard, omission metrics, and release metrics. Updated [service documentation](../services/class-recovery/README.md), [source-module notes](../services/class-recovery/src/README.md), [test catalog](../services/class-recovery/tests/README.md), and the [PSM design ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

The first documentation patch was rejected because its hunk was malformed; a second patch attempt used a path with the wrong directory spelling. Both were corrected immediately and made no filesystem changes. No source build or test failure occurred. The full-membership fallback is implemented and counted, but the normal public Global DFG builder always emits canonical operation memberships, so a public-service test cannot synthesize the malformed source graph needed to execute that fallback without adding an artificial test seam.

## Validation

Validation was performed in the current worktree:

- `git diff --check` - passed three times during source/documentation review; a staged-diff check was also run after adding the execution report.
- `\.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` - passed three times. Run 1: targeted C++ test 0.06 seconds, Mermaid validation 20.69 seconds, CTest total 20.89 seconds; wrapper about 152 seconds while CMake regenerated and Ninja rebuilt 54 tasks. Run 2: C++ test 0.08 seconds, Mermaid validation 20.41 seconds, CTest total 20.54 seconds; wrapper about 104 seconds and rebuilt 25 tasks. Final run: C++ test 3.00 seconds, Mermaid validation 85.30 seconds, CTest total 88.37 seconds; wrapper about 180 seconds and rebuilt 27 tasks.
- `\.\services\class-recovery\build.bat --test --snapshot-mode=VERIFY` - passed three times. Run 1: full Class Recovery executable 13.29 seconds, Mermaid validation 21.12 seconds, CTest total 34.44 seconds. Run 2: full executable 13.43 seconds, Mermaid validation 20.69 seconds, CTest total 34.15 seconds. Final run: full executable 25.10 seconds, Mermaid validation 26.88 seconds, CTest total 52.03 seconds. Wrapper durations were about 35, 35, and 55 seconds; Ninja reported no build work for all three complete runs.
- Final `git diff --cached --check` - passed after staging all implementation, test, documentation, ledger, and execution-report changes.
- No full-project suite, formatter, or static-analysis command was run; the changed behavior is confined to Class Recovery and its focused VERIFY wrapper covers its complete service executable plus generated Mermaid reports.

## Performance and Process Reflection

The slice took about 19 minutes 41 seconds from 03:55:53 through 04:15:34 UTC. Source-use audit and invariant design took roughly 2 minutes; production, test, telemetry, and documentation edits took about 6 minutes; build/test waiting took roughly 9 minutes 20 seconds; final review and reporting used about 2 minutes. Focused VERIFY ran three times, with wrappers taking about 152, 104, and 180 seconds and rebuilds of 54, 25, and 27 Ninja tasks. Complete service VERIFY ran three times incrementally, taking 34.44, 34.15, and 52.03 seconds; the last C++ executable and Mermaid validator were slower than earlier runs, but passed. Runner sessions return after 30 seconds, so several bounded waits were required for the cold module rebuild and the final focused Mermaid run. Two patch-tool rejections (one malformed hunk and one misspelled worktree path) cost only a few seconds. No dependencies, parallel agents, other worktrees, or unrelated modules were involved. The canonical checker uses dense block cursors instead of a hash allocation; a malformed-source fallback test would require an artificial internal seam because the public Global DFG builder emits canonical memberships. The prior CFG-coordinate slice's measurements remain in [its execution report](2026-10-22_03-46-21_compact_cfg_block_coordinates.md).

## Final Outcome

Verified canonical graphs now omit duplicate per-block operation-ID payload while retaining CFG-frontier provenance and exact lifetime-boundary behavior. Structural mismatches preserve full block membership as a conservative fallback. Focused and full Class Recovery VERIFY, generated Mermaid validation, and whitespace checks all pass. Checkpoint `e21af8a3` contains the implementation, regression, telemetry, module documentation, and PSM ledger update. Broader P2 whole-build residency bounds, scoped streaming, remaining Global DFG locked reload paths, and P10 persistence remain open; the larger PSM objective continues.
