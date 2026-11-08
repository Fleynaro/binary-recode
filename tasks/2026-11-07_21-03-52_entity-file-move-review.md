# Execution Report: Entity Moves and Include Impact

## Task Statement

Review the Source Impact Index plan for a file-bound entity, such as a data type, moving between generated headers. Determine whether ownership, old/new file regeneration, semantic users, include users, and dependency-index updates are covered. Inspect how include relationships are handled today and refine the plan so only necessary direct include consumers are refreshed, with typed identities and correct index updates when rendered bytes do not change. Add missing critical steps to the English plan. Do not implement application code.

## Execution Timeline

- 2026-11-07 21:03:52 UTC — Started the move-case review and created this report before edits.
- 2026-11-07 21:04–21:08 UTC (approx.) — Inspected current type-file rebinding, generated-file ownership projections, and path reassignment behavior. Confirmed the existing type path handler finds dependent function owners through the function dependency index and republishes bounded function header files.
- 2026-11-07 21:09–21:15 UTC (approx.) — Followed the include-edge question through materialization and publication code. Updated the plan to distinguish owner, semantic-use, and direct-include edges; added move and minimal-include fan-out cases.
- 2026-11-07 21:17 UTC — Final link and whitespace checks passed; no source implementation or test files changed.

## Implementation Details

- Updated [`todo/source-impact-index-plan.md`](../todo/source-impact-index-plan.md) to capture pre-move owner identities, refresh old/new owner outputs through the existing direct publication path when present (otherwise queue file regeneration), and retain semantic fan-out by stable entity ID.
- Documented that today's [`SourceMaterializedFile`](../core/domain/source_materialized_file.cppm) reports include IDs for one rendered output but does not persist a reverse include index. Type-path reassignment currently uses the function reverse index to find and republish dependent function headers; this is a bounded special case, not generic include fan-out.
- Required typed include identities, direct edges only, fan-out only on target identity/path/existence changes, no fan-out for content-only changes at a stable path, and dependency-snapshot commits even when byte digests match.
- Added focused acceptance cases for old/new grouped-file membership, removed/path-changed headers, same-path identity replacement, direct-only include fan-out, and no needless content-only/transitive refreshes.
- Relevant implementation references: [`types.cppm`](../runtime/rpc/service/types.cppm), [`backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm), and [`materialization_service.cppm`](../services/source_materialization/src/materialization_service.cppm).

## Problems and Resolutions

- One broad `rg -n -C 6` context query around type rebinding produced more output than was useful; narrowed it to focused matches and selected line windows. No code issue was involved.
- The first Markdown link checker resolved links relative to the repository root and falsely reported nine plan links missing. Corrected it to resolve from the document directory; all plan links then passed.

## Validation

- Relative Markdown link check, using each document's directory as the base: plan 11 links and report 5 links, 0 missing.
- Direct trailing-whitespace scan: plan 0 lines, report 0 lines.
- `git diff --check` returned exit code 0. The deliverables are untracked in this worktree, so the direct whitespace scan is the meaningful content check.
- No tests or builds were run: this is a documentation-only review and no application code changed.

## Performance and Process Reflection

- Start: 2026-11-07 21:03:52 UTC. Wall-clock duration through the last validation: approximately 13 minutes 14 seconds.
- Estimated effort: 4.5 minutes investigating source behavior, 5.5 minutes editing the plan, and 3.25 minutes validation/reporting. Build/test/wait time: 0 minutes. Individual shell inspections and checks returned in under one second each; elapsed time was primarily reading and reasoning.
- One output-volume retry and one corrected link-check path consumed under a minute combined. No worktree conflicts, parallel agents, or duplicated code changes occurred.
- For a similar review, begin with narrow searches around materialization output, reverse-index queries, and mutation publishers; this reduced repeated broad searches after the initial oversized result.

## Final Outcome

Completed the plan review and include-edge refinement. The plan now separates file ownership from semantic use and direct include relationships, preserves old/new owner identities across moves, and avoids regenerating unrelated or transitively including files. No application code was changed. Remaining work is implementation and its focused source/index tests, as specified by the plan.
