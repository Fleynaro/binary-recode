# Code Review Report: Analyzer Entity Promotion

## Task Statement

Review the implementation for the analyzer entity promotion task documented in [`2026-11-01_01-43-54_all-analyzer-entity-promotion.md`](2026-11-01_01-43-54_all-analyzer-entity-promotion.md) in the paired worktree supplied by the user. Identify actionable correctness, regression, or requirement issues and record the review findings here.

## Execution Timeline

- 2026-11-01 10:59:45 UTC: Created this report before starting the code review.
- 2026-11-01 11:00 UTC: Located the backend and frontend repositories inside the paired worktree; moved this report into the backend repository's `tasks/` directory.
- 2026-11-01 11:01–11:05 UTC: Inspected the task statement, backend and frontend diffs, analyzer promotion and project-query paths, event semantics, and Listing decoration.
- 2026-11-01 11:05 UTC: Recorded two actionable findings. No implementation files were changed.

## Implementation Details

- Review-only scope. Compared all current backend and frontend changes against their respective `HEAD` commits.
- Reviewed [`runtime/project/analysis/legacy_analysis_adapter.cppm`](../runtime/project/analysis/legacy_analysis_adapter.cppm), [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm), [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm), [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), the focused backend tests, and [`re-vscode/contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts).
- **P1 — Analyzer promotion can replace a user's selected data interpretation in Listing.** The adapter marks every promoted analyzer object `selected` ([`legacy_analysis_adapter.cppm:697`](../runtime/project/analysis/legacy_analysis_adapter.cppm#L697)). The SQLite root query returns the most recently updated selected candidate for each address ([`sqlite_entity_query.cppm:2400`](../runtime/storage/sqlite_entity_query.cppm#L2400)). `DefineData` also marks user choices selected and retains other candidates ([`project_session.cppm:6190`](../runtime/project/project_session.cppm#L6190)). Thus, if a user defines data at an analyzer-produced address and analysis runs again, the newer analyzer event can become Listing's selected root and hide the user's type/value. Add a regression covering user-defined data followed by reanalysis, and preserve user selection or apply an explicit source-priority rule.
- **P2 — Omitted or changed analyzer outputs are not reconciled, leaving stale current entities.** Promotion only emits upserts for objects and symbols present in the latest temporary context ([`legacy_analysis_adapter.cppm:707`](../runtime/project/analysis/legacy_analysis_adapter.cppm#L707), [`legacy_analysis_adapter.cppm:718`](../runtime/project/analysis/legacy_analysis_adapter.cppm#L718), [`legacy_analysis_adapter.cppm:1094`](../runtime/project/analysis/legacy_analysis_adapter.cppm#L1094)). It does not retire previously promoted analyzer-owned entities that a later run omits. In addition, the generic symbol ID hashes mutable snapshot fields, so a changed name/type/primary flag creates a new current symbol identity instead of replacing the earlier one. After analyzer options or outputs change, old strings can remain in search/listing and old symbol names can remain searchable. Add producer-scoped reconciliation/tombstones and cover a run where a prior output disappears or changes.

## Problems and Resolutions

- The supplied worktree path is a paired workspace wrapper rather than a Git repository; the backend checkout is in `re/` and the frontend checkout is in `re-vscode/`. The first Git status/diff command therefore failed with “not a git repository” (0.65 seconds). The report was moved from the wrapper into `re/tasks/`, and subsequent inspection used the actual repositories.
- Two exploratory `rg` commands initially referenced a nonexistent path (`re-vscode/src` from the wrapper and `runtime/storage/sqlite_projection_store` as a directory). They exited nonzero after approximately 0.20 and 0.30 seconds; both searches were corrected to the existing repository paths. These were investigation-path errors, not code failures.
- No source changes were made during the review.

## Validation

- Inspected repository state and all changed files using `git status --short`, `git diff --stat`, `git diff --name-status`, and `git diff HEAD -- <changed files>` in both repositories.
- Used targeted `rg` searches and source-line inspection to trace `DataObjectStateChanged`, selection handling, SQLite root ordering, and symbol identity behavior.
- No build, test, or runtime validation was run because this request was a code review. The task's existing execution report records earlier focused test failures and says validation after the latest bounded Listing query changes is pending; those checks were not rerun here.

## Performance and Process Reflection

- Total wall-clock duration: approximately 6 minutes, from 10:59:45 to 11:05:50 UTC.
- Investigation took approximately 4.5 minutes; report creation and final editing took approximately 1 minute. No build, test, profiling, or external-service wait time was incurred.
- No tests were added or run. The scope was static code review, and the existing task report already records the prior focused test results and pending post-change validation.
- Two path-selection mistakes cost approximately 0.5 seconds of tool time, plus the initial 0.65-second Git command against the wrapper directory. Correctly identifying the paired-worktree layout early would avoid this setup overhead.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation work occurred.
- A similar review would be faster if the provided paired-worktree path were immediately mapped to its backend and frontend repository roots.

## Final Outcome

- The review identified one user-selection regression risk and one stale analyzer-output lifecycle gap; both are documented above with source references and suggested regression coverage.
- No implementation changes were made. Build/test status after the latest task changes remains unverified in this review.
