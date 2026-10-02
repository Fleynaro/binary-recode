# Agent Comment Policy Update

## Task Statement

Update the agent rules in both the backend and frontend repositories to make meaningful English source comments a mandatory part of implementation. Require comments for every function and method and their parameters; for classes, structs, enums and their fields or enum entries; and within function bodies to explain meaningful and especially non-obvious control-flow decisions such as conditional branches. Require a detailed module-purpose description at the beginning of every source/module file, in addition to the existing README documentation. Make clear that comments must explain why each entity exists, its responsibility, contracts, or invariants rather than paraphrasing names or code or being added as a superficial checklist exercise.

## Execution Timeline

- 2026-10-02 07:52 UTC: Created this report before repository inspection.
- 2026-10-02 07:53 UTC: Located backend and frontend checkouts with `scripts/show_project_paths.bat`; inspected their root `AGENTS.md` files and working-tree status.
- 2026-10-02 07:53 UTC: Ran `cmd /c "echo N|scripts\setup_multi_workspace.bat"` to confirm the existing multi-repository workspace. The script reported that the workspace differs from its template; selected `N` to preserve the existing workspace file.
- 2026-10-02 07:54 UTC: Expanded backend and frontend comment rules and reviewed both diffs.

## Implementation Details

- Strengthened [backend agent rules](../AGENTS.md) to require meaningful purpose and contract documentation for source modules, functions and all parameters, classes, structs, enums, data fields, and enumerators. Added explicit requirements for consequential control flow, especially non-obvious conditional branches, while discouraging comments on trivial statements.
- Strengthened [frontend agent rules](../../re-vscode/AGENTS.md) with equivalent requirements, including TSDoc/JSDoc guidance, interfaces and object-contract fields, enum members, and stale-response/cancellation paths. Both rule sets explicitly reject superficial comments and state that source module descriptions supplement README files.
- Kept the changes in the repositories' existing root instruction files; no implementation code was modified.

## Problems and Resolutions

- The existing shared workspace differs from the repository template. The setup script offered to replace it; selected the keep-existing option to avoid changing unrelated workspace configuration. Both checkouts already existed, so no clone/setup issue occurred.
- Initial combined inspection output was truncated, so reran focused commands for each comment-policy section and diff.

## Validation

- `scripts/show_project_paths.bat`: completed successfully and identified `C:\RE\re` and `C:\RE\re-vscode`.
- `cmd /c "echo N|scripts\setup_multi_workspace.bat"`: completed successfully; preserved the differing workspace file.
- `git diff --check` in backend: exit code 0. Git emitted only its configured LF-to-CRLF working-copy warning for `AGENTS.md`.
- `git diff --check` in frontend: exit code 0.
- Manually reviewed both `AGENTS.md` diffs for the requested coverage and English language. Build and tests were intentionally skipped because only agent documentation changed.

## Performance and Process Reflection

- Total wall-clock duration: approximately 85 seconds (07:52:44–07:54:09 UTC).
- Investigation and workspace setup: approximately 20 seconds; editing and report maintenance: approximately 35 seconds; validation and final review: approximately 15 seconds; tool wait time was under 2 seconds. These are estimates from command timestamps and visible execution durations.
- Each repository's `git diff --check` ran once. The setup script and path discovery script each ran once. No build/test commands were run, and no repeated expensive validation was needed.
- No agent delegation, worktree conflicts, retries, or duplicated implementation occurred. One inspection output was truncated; focused reads resolved that without changing files.
- For similar policy changes, querying only the relevant section ranges from the start would avoid the initial oversized inspection output.

## Final Outcome

- Completed all requested policy updates in both backend and frontend root agent rules.
- No source files were retroactively annotated; this task updates the requirements for future work.
- No known remaining issue beyond the pre-existing workspace/template difference, which was preserved and is unrelated to these rule changes.
