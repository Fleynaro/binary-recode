# Execution Report: Source Impact Index Plan

## Task Statement

In a separate worktree, thoroughly analyze the current runtime decompilation index, durable queue coordination, mutation paths, and source materialization behavior. The current index is built as functions are decompiled and is used to find dependent functions when a referenced entity changes, so those functions can be decompiled again. Since generated `.h` and `.cpp` files can now contain multiple functions, types, globals, and other entities, plan how to find dependent physical source files as well as dependent functions.

Preserve the distinction between native decompilation and source materialization. A change can require regenerating files that use the changed entity and re-decompiling dependent functions; a function task then materializes the function where it is defined. Recommend a clearer name for the existing fan-out coordinator and extend its planned responsibilities to coordinate both kinds of work. Duplicate file regeneration is acceptable in the initial design, but keep the approach simple and reuse existing logic where practical. Produce a detailed, reasoned implementation plan in English Markdown under `todo/`; do not implement the proposed changes. At the end, explain the plan in simple Russian.

## Execution Timeline

- 2026-11-07 20:22:07 UTC — Started the task; checked repository paths, dirty source-checkout state, free disk, and multi-workspace scripts.
- ~20:22 UTC — Ran the multi-workspace setup, preserved the existing customized workspace, and created paired worktrees with `scripts/create_agent_worktree.bat source-code-index-plan`.
- ~20:23–20:31 UTC — Traced decompilation dependency persistence, bounded reverse lookups, mutation refresh admission, coordinator payload/cursor behavior, grouped-file membership, materialization output, and source-map lifecycle. Read the recent type-rename investigation and source-materialization notes as context.
- ~20:31–20:37 UTC — Wrote and refined [`todo/source-impact-index-plan.md`](../todo/source-impact-index-plan.md), covering the proposed index, file task, coordinator rename, coverage/backfill, durable compatibility, performance, and acceptance criteria.
- 2026-11-07 20:38 UTC — Verified worktree state, plan links and formatting, then completed this report.

## Implementation Details

- No product code changed. The deliverable is [`todo/source-impact-index-plan.md`](../todo/source-impact-index-plan.md), plus this required execution report.
- The plan names the generalized capability **Source Impact Index**, recommends keeping function dependencies for native refresh and adding file-level dependency edges for physical source regeneration, proposes `source_impact_fanout` and `regenerate_source_file`, and keeps the current runtime index package/storage owner for the initial implementation.
- The plan is based on clean worktree commit `f08f0ebb` and also considers the source-materialization changes visible in the original checkout. The original checkout had ten modified source/test files and several untracked task reports; none were copied or edited.
- The plan specifically distinguishes durable generated-file membership from semantic file-use edges and on-demand source maps. It also accounts for mixed-file whole-file composition, legacy type-file identity, old durable task payloads, async backfill, bounded SQL pages, file generation fencing, and source compilation/navigation acceptance.

## Problems and Resolutions

- The existing shared workspace differed from its template. The setup script was run with the replacement prompt answered `N`; the customized workspace was retained and the script reported multi-workspace ready.
- The main backend checkout contained uncommitted source-materialization changes. The mandated worktree creation script starts from committed HEAD, so the plan/report were written only in the new worktree and the dirty files were consulted read-only. The plan does not claim those uncommitted changes are present in the new branch.
- The initial broad code search produced truncated output. Follow-up searches were narrowed by runtime, queue, materialization, and mutation paths. No command failed with a code or environment error.

## Validation

- `scripts/show_project_paths.bat` — passed; reported backend `C:\RE\re` and frontend `C:\RE\re-vscode`.
- `cmd /c "echo N|scripts\setup_multi_workspace.bat"` — passed; kept the customized shared workspace.
- `scripts/create_agent_worktree.bat source-code-index-plan` — created backend branch `re/source-code-index-plan` and paired frontend branch `re-vscode/source-code-index-plan` under `C:\RE\wt\source-code-index-plan`.
- `git worktree list --porcelain` and `git status --short` in the new backend worktree — confirmed the expected branch/base and only the two intended untracked Markdown deliverables.
- Markdown QA — 171 lines, nine unique relative links checked, zero missing targets, zero trailing-whitespace lines, and the requested plain-language section is present.
- No product tests, builds, or performance benchmarks were run because this task requests investigation and a plan only; no implementation changed.

## Performance and Process Reflection

- Total wall-clock duration: 15 minutes 56 seconds, from 20:22:07 to 20:38:03 UTC.
- Approximate time allocation: 8–9 minutes for source tracing, about 6 minutes for planning and writing, under 1 minute for workspace/worktree setup and report creation, and about 1 minute for document/worktree validation. These are estimates from the milestone interval; shell commands themselves usually completed in under 2 seconds, except paired worktree creation (4.9 seconds).
- Focused source searches were used after one broad search returned truncated output. No long build/test command was run repeatedly. Test/build runs: zero; durations: not applicable. The large-binary performance criteria are documented as implementation acceptance work and were not measured for this documentation-only task.
- The setup script's workspace comparison required preserving the customized file; no setup retry was needed. No network wait, code/build environment issue, worktree conflict, rebase, parallel-agent work, or duplicated implementation occurred.
- A similar investigation can be faster by starting from the README ownership map and running separate searches for the index, task handler, and source publication paths before any repository-wide query.

## Final Outcome

Completed the detailed English plan at [`todo/source-impact-index-plan.md`](../todo/source-impact-index-plan.md). It recommends retaining the current function dependency path, adding a bounded file-level dependency index, adding a one-file regeneration task, and upgrading the durable coordinator to process both streams while preserving old queue rows. The plan includes migration, coverage, performance/resource budgets, test scenarios, and a final plain-language walkthrough. No application code was changed.

The new worktree is based on `f08f0ebb`; uncommitted source-checkout changes remain outside it by design. If implementation begins in this branch, those changes may need to be incorporated separately where relevant.
