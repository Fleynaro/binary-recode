# Execution Report: Review of Source Impact Index Plan

## Task Statement

Re-review `todo/source-impact-index-plan.md` for correctness across realistic source-layout, mutation, task-queue, coverage, and restart cases. Identify only critical issues that could cause missed or incorrect regeneration, unbounded project-wide work, or unjustified complexity. Incorporate the user's clarification that no old projects exist, and update the plan where that changes its scope. Do not implement application code. Explain the result simply in Russian.

## Execution Timeline

- 2026-11-07 20:43:39 UTC — Started the review and recorded the worktree state.
- ~20:44–20:48 UTC — Checked stable queue identity/run semantics in `sqlite_task_queue.cppm`, source publication fencing, incomplete dependency coverage, include dependencies, and the current `SourceTreeGlobalFile` path.
- ~20:48–20:50 UTC — Revised the plan to close concrete correctness/liveness gaps and removed old-project source-index backfill.
- 2026-11-07 20:51 UTC — Rechecked the final plan's links, formatting, and required corrections; completed this report.

## Implementation Details

- No application code changed. Updated only [`todo/source-impact-index-plan.md`](../todo/source-impact-index-plan.md).
- The plan now requires file-task runs to include the requested project revision and layout/source-overlay fingerprint, with a per-file generation fence and recheck before publish. This prevents a completed old run from satisfying a newer edit and prevents an older render from overwriting newer output.
- The plan distinguishes transient `pending` publication from terminal `partial`/`unknown` dependency coverage. Pending files are recovered by indexed file identity; incomplete coverage finishes with an explicit partial result and diagnostic instead of an endless retry or a false “no dependents” result.
- The user clarified that there are no old projects. The plan no longer proposes a source-file inventory backfill or historical reindex. It requires index updates during every new file publication and retains only the existing function-dependency backfill. The old `dependency_fanout` dispatch alias remains for durable queue rows that can survive a backend restart/code rollout; this is independent of old project data.
- The plan now covers current source identity owners, including grouped `GeneratedSourceFile` layouts, `SourceTreeGlobalFile` shards, `DataTypeFileBinding` headers, and function layouts. It also indexes direct include-file edges so a moved header can trigger regeneration of its includers.

## Problems and Resolutions

- **A stable file ID alone could suppress a later refresh.** The durable queue reuses one logical task row; changed input/revision must create a new execution run. Added revision and input-fingerprint requirements and an explicit repeated-edit test case.
- **A per-path write lock alone did not fence stale input snapshots.** Added capture-under-fence and final generation revalidation, plus pending state and indexed recovery for a crash between file replacement and dependency-index commit.
- **Waiting for `partial`/`unknown` coverage could hang fan-out indefinitely.** The plan now waits only on transient pending publication, then reports partial impact with a diagnostic for terminal incomplete coverage.
- **The first plan proposed a full source-file backfill for older projects.** Removed it per the user's clarification. New files are indexed when published; project open does no source-file inventory scan.
- **Current global shards bypass the generic materialization layout, and moved headers affect include paths.** Added `SourceTreeGlobalFile` metadata requirements and direct include-file dependency edges.

These are substantive correctness/liveness and scope issues, not stylistic concerns. The revised plan addresses them; no additional critical plan defect was found in the reviewed cases.

## Validation

- Read the complete plan and inspected `runtime/task_queue/sqlite_task_queue.cppm` enqueue semantics, `runtime/rpc/service/source/tree.cppm` global-shard identities, `SourceMaterializedFile` include identities, and source/index coverage behavior.
- Final document QA: 178 lines; nine unique relative links checked, zero missing targets, zero trailing-whitespace lines. Explicit checks passed for removal of old-project file backfill, revised file-task fingerprinting, stale-generation fencing, finite partial handling, global-shard coverage, include indexing, and the plain-language ending.
- No builds, tests, or benchmarks were run because this was a plan review and no implementation changed.
- All commands completed successfully. No code or environment failures occurred.

## Performance and Process Reflection

- Total wall-clock duration: 7 minutes 55 seconds, from 20:43:39 to 20:51:34 UTC.
- Approximate time: 4 minutes for source/queue case review, 2.5 minutes for plan edits, about 1 minute for final checks, and under 30 seconds for report/setup work. These are milestone-based estimates; shell commands took under 1 second each.
- Review used targeted source reads and searches after the full plan read. Tests/builds were intentionally skipped because no code changed and the user asked for plan review, not implementation verification. No expensive validation command was repeated.
- No agents or parallel worktrees were used; no conflicts, retries, blocked files, or duplicated implementation occurred.

## Final Outcome

Completed the review and updated [`todo/source-impact-index-plan.md`](../todo/source-impact-index-plan.md). The plan now avoids old-project file reindexing and explicitly handles repeated edits to one file, stale concurrent publications, pending recovery, permanently incomplete dependency coverage, global-shard identities, and include-path dependents. Application behavior remains unchanged.
