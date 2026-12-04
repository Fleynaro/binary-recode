# Compact Symbol Lookup Optimization Plan

## Task Statement

Investigate, without changing implementation code, whether source materialization can be accelerated with a compact in-memory index of all symbols or a compact cache of the most frequently used symbols. Determine which symbol facts generation of `.h`, `.cpp`, and `.asm` files repeatedly reads from SQLite, whether SQLite access is a measured bottleneck, how any proposed index/cache would be built quickly and kept current, and what implementation would provide the largest safe speedup. Produce a detailed English Markdown plan naming the code areas, data flow, update/invalidation rules, bounded memory and startup costs, and validation required. Work only in the existing paired worktree at `C:\RE\wt\masm-data-sections-20261202`; do not edit implementation code, run builds/tests, or launch/modify a project.

## Execution Timeline

- 2026-12-03 21:22:58 UTC — Started the read-only performance investigation and created this report before inspecting implementation details.
- 2026-12-03 21:23 UTC — Found that the requested paired-worktree root contains the backend checkout in `re` and frontend checkout in `re-vscode`; the root itself is not a Git checkout. An initial status command against the pair root failed for that reason. Investigation is scoped to the backend checkout unless frontend call sites are needed to explain the flow.

## Implementation Details

This is an investigation and design-plan task. No implementation edits are authorized. The detailed, evidence-linked implementation proposal will be recorded below after inspecting the current code and runtime evidence.

## Proposed Implementation Plan

Pending inspection.

## Problems and Resolutions

- The pair-worktree root is not itself a Git repository; the backend Git checkout is its `re` child. The initial read-only `git status` failed, and subsequent repository inspection uses `C:\RE\wt\masm-data-sections-20261202\re`.

## Validation

- No build, test, code-generation, database mutation, or project launch will be performed for this read-only investigation. Source inspection, existing reports, Tempo traces, and bounded read-only SQL diagnostics may be used.

## Performance and Process Reflection

Pending final timing and command accounting.

## Final Outcome

Pending investigation.
