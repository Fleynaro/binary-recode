# Materialization Refactoring Plan

## Task Statement

Create a detailed English Markdown plan for refactoring all current code-materialization responsibilities. Move materialization logic out of the RPC layer into the materialization service; move project-entity reads (including references) out of RPC into runtime; design provider interfaces consumed by the service and implemented by runtime; keep RPC as a thin proxy/adapter that constructs typed requests and delegates. Cover all materialization-related concerns, including source mapping and the previously identified reparsing of generated C++ for MASM ABI names. Set an explicit goal and end the plan with a short plain-language summary. Work in the current task worktree. No implementation change was requested.

## Execution Timeline

- 2026-11-28 00:05:23 UTC: Task started. Created the requested explicit goal and this report before research.
- 2026-11-28 00:05 UTC: Reviewed existing source-service extraction and source-refresh plans, the service and runtime source READMEs, provider call sites, RPC mapping/mutation/MASM code, and repository constraints.
- 2026-11-28 00:10 UTC: Drafted the unified roadmap at `todo/source-materialization-full-refactor-plan.md`.
- 2026-11-28 00:14–00:15 UTC: Checked document structure, relative links, whitespace and worktree status; finalized this report.

## Implementation Details

Documentation-only task. Created a 335-line, approximately 42 KB English plan at [todo/source-materialization-full-refactor-plan.md](../todo/source-materialization-full-refactor-plan.md). It sets the target ownership boundary; defines runtime provider ports and service workflows; covers ABI metadata, generated-code reparsing, source maps, runtime data reads, async refresh, publication/recovery, latency/resource budgets, migration phases, acceptance criteria, risks, and documentation status. It integrates the earlier [service extraction study](../todo/source-materialization-service-extraction.md) and [unified source-refresh plan](../todo/unified-decompilation-and-source-refresh-plan.md) as focused sub-designs.

The explicit goal is to create the detailed end-to-end materialization refactoring roadmap; it was created at task start and is to be marked complete after this final report update.

## Problems and Resolutions

- An attempt to write the full plan through one oversized PowerShell command failed before execution with Windows error 206 (command/filename too long), in about 0.2 seconds. No document content was lost. Resolved by applying the Markdown file directly with the patch tool.
- Existing extraction and refresh documents overlap with the requested scope. Resolved by making the new document the overall roadmap and retaining those as focused companion designs, with an explicit instruction to reconcile their status checklists during implementation.

## Validation

- Checked 14 relative Markdown links in the plan; every target exists.
- Confirmed plan structure: 335 lines and 18 top-level/section headings, including the final plain-language summary.
- `Select-String` trailing-whitespace check passed for the plan and this report.
- Confirmed branch `re/materialization-research`; `git status --short` shows the two task reports from this worktree and the new plan as untracked deliverables.
- No build or tests were run: this task changed documentation only, and no code behavior was altered.

## Performance and Process Reflection

- Total wall-clock duration: approximately 10 minutes, from 00:05:23 to 00:15:23 UTC.
- Investigation: approximately 3 minutes, based on the source/plan review interval and command timings. Drafting/editing: approximately 6 minutes. Document QA and reporting: approximately 1 minute. Build/test time: 0. Tool waits/setup: under 10 seconds in command wall time, excluding model reasoning.
- The oversized command attempt consumed approximately 0.2 seconds before failing; switching to the patch tool resolved it without retries against the repository. No build/test command was run repeatedly or skipped after a code change; validation was appropriately document-focused.
- No agents, parallel worktrees, conflicts, rebases, or duplicated implementation work occurred. The current worktree was reused from the preceding materialization investigation.
- For a similar task, starting from the existing service-extraction and unified-refresh plans was effective. The new master plan should stay an overview and delegate detailed publication/worklist designs to those documents to reduce future duplication.

## Final Outcome

The English master plan is complete at [todo/source-materialization-full-refactor-plan.md](../todo/source-materialization-full-refactor-plan.md). It explicitly assigns rendering and source policy to the service, indexed entity/reference reads and storage/filesystem implementations to runtime providers, and request/wire adaptation to RPC. It includes a phased path to generate ABI and mapping metadata alongside code rather than reparsing internally generated C++. No implementation or tests were part of this task.
