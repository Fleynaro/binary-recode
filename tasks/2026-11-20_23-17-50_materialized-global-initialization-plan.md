# Execution Report: Materialized Global Initialization Plan

## Task Statement

Create a detailed, reasoned English Markdown implementation plan in a separate worktree for initializing materialized global variables from their initial values in the binary data segments. The plan must address generated globals currently emitted as `{}`; use declared types to interpret scalar, array, aggregate, and pointer values; resolve function pointers to project functions and include their declarations; resolve data pointers to other materialized globals; and handle deeply nested aggregates containing arrays and pointers. Give particular attention to virtual tables, whose entries must resolve to the right materialized functions and whose constructor references should use a named project vtable instead of a numeric address. Cover regeneration after type edits, since a new type may require a different interpretation of the same bytes. Place this in the broader goal of producing recovered C++ that compiles, links, initializes correctly, and can run. The requested profile is `dev:extension:migration`.

The userвЂ™s screenshot shows the Ghidra oracleвЂ™s Ped vtable at `0x14000c348`, named `??_7Ped@engine@@6B@`, with entries for `Ped::update`, `Ped::kind`, and destructor functions. The user says the project global `__7Ped_engine_6B` exists but is not displayed in the materialized constructor. The checked-in analysis report for `FUN_140001ED0` already displays `engine::Ped::vftable`.

Follow-up clarification: the project already has References, and these can be used to determine pointer targets.

## Execution Timeline

- 2026-11-20 23:17:50 UTC вЂ” Started the task; checked worktree setup, current paths, repository status, and free disk space.
- 2026-11-20 23:17 UTC вЂ” Created the requested backend/frontend worktree pair with `scripts/create_agent_worktree.bat materialized-global-init-plan`. Kept all task changes in the backend worktree.
- 2026-11-20 23:18вЂ“23:27 UTC вЂ” Traced global rendering, symbol/type contracts, project memory access, source-file regeneration/dependencies, analysis report, and materialized-source build integration.
- 2026-11-20 23:28 UTC вЂ” Drafted `todo/materialized-global-initialization-plan.md` with the current renderer behavior, proposed typed initializer pipeline, definition-file/build model, dependency invalidation, phases, acceptance tests, and scale criteria.
- 2026-11-20 23:29 UTC вЂ” Applied the userвЂ™s References clarification. Verified `Reference` fields, the existing bounded batch `IProjectQuery::references_from_pages` query, and indexed SQLite source/target lookup. Updated the plan to make suitable pointer-slot references primary target evidence, check them against bytes/relocations, and invalidate output when outgoing references at a pointer slot change.
- Final documentation and worktree checks completed before handoff; exact elapsed time and validation counts are recorded below.

## Implementation Details

- Added the implementation plan at [`materialized-global-initialization-plan.md`](../todo/materialized-global-initialization-plan.md). It recommends a revision-pinned, bounded global initializer snapshot and a pure type-directed planner/formatter in `services/source_materialization`.
- The plan reuses the existing address-aware References model and `IProjectQuery::references_from_pages` batch query for outgoing references at exact pointer-slot addresses. It filters by slot/type/reference semantics, uses stable `target_entity` when available, resolves addresses through indexed function/global lookups otherwise, validates against normalized bytes and relocation facts, and falls back to decoding pointer-width bytes only when suitable references are absent.
- The plan proposes `extern` global declarations plus exactly-once per-shard definition translation units, typed initializers, source maps, reference/type/memory dependencies, strict diagnostics, incremental invalidation, migration-fixture checks, and C++23/MSVC compile/link/run acceptance.
- Confirmed the existing analysis-profile `FUN_140001ED0.md` already names `engine::Ped::vftable`; the plan therefore starts by locating why the migration path differs instead of proposing an unconditional numeric-literal rewrite.
- No backend or frontend implementation files were changed. The paired worktree is `C:\RE\wt\materialized-global-init-plan\re` and `C:\RE\wt\materialized-global-init-plan\re-vscode`.

## Problems and Resolutions

- The worktree already contained a tracked, incomplete task report with the exact start timestamp and task slug from the base commit. Preserved that report path and completed it in this worktree rather than creating a duplicate report.
- Several broad repository searches produced truncated output; narrowed subsequent searches to the relevant service, contract, projection, and build files.
- Two `rg` invocations mistakenly named nonexistent `runtime/rpc/services`; corrected the paths to the actual `runtime/rpc/service` layout and obtained the needed results. Each failed search took under one second and did not affect the work.
- One validation-script draft failed in the JavaScript wrapper because `${path}` was interpreted by the wrapper before PowerShell ran; changed the PowerShell formatting expression and reran it successfully.
- Plan-edit retries hit quoting errors: a JavaScript template literal conflicted with Markdown backticks, and two PowerShell attempts parsed an embedded apostrophe incorrectly. No repository edit occurred in the failed attempts; the replacement was simplified and then applied successfully.
- Two report-edit retries failed because PowerShell parsed an embedded possessive apostrophe inside a single-quoted expression; the sentence was rewritten without that character and the edit succeeded. No file change occurred in the failed attempts.
- The final `git diff --check` found an extra blank line at EOF in this report; it was trimmed and the check was rerun. This formatting issue took 0.7 seconds and did not affect the plan.
- No unresolved blocker remains. The migration-profile output discrepancy itself is not reproduced here because this task delivers a plan, not implementation.

## Validation

- `scripts/show_project_paths.bat` resolved the expected backend and frontend source checkouts.
- `cmd /c scripts\create_agent_worktree.bat materialized-global-init-plan` completed successfully and created both paired worktrees.
- Reviewed current source for global rendering, type model, memory and relocation facts, source dependencies, reference schema/query, and SDK build behavior.
- The planвЂ™s relative-link checker verified all local Markdown links resolve. Its whitespace scan found no trailing whitespace in the plan or this report.
- The final documentation scan checked 15 relative links across the plan and report; all targets exist and neither file has trailing whitespace. The final `git diff --check` passed after removing an extra blank line it had identified in an earlier run.
- `git status` showed only this report update and the new plan document.
- No build or tests were run: the requested deliverable is an implementation plan, and no product code changed. The integrated `dev:extension:migration` session was not launched because no frontend implementation changed; the plan makes that profile the first reproduction/implementation validation gate.

## Performance and Process Reflection

- Total wall-clock duration: about 25 minutes from 23:17:50 UTC through final documentation checks, measured with the UTC clock tool.
- Estimated active investigation: 13 minutes, including source, reference-query, build, and existing report review. Estimated writing/editing: 6 minutes for the plan, follow-up refinements, and report. Validation: about 1 minute. Build/test time: 0. No blocking waits; worktree creation took about 5 seconds.
- Build commands run: 0. Test commands run: 0. The plan was validated with focused documentation and repository checks rather than a build or full suite because no code changed.
- `cmd /c scripts\create_agent_worktree.bat materialized-global-init-plan` ran once. `git diff --check` ran five times total: four successful checks and one check that found the extra blank line; the last successful run followed its removal. Relative-link/trailing-whitespace validation ran five times; the last checked 15 local links across the final plan and report, all resolved, with no trailing whitespace. One earlier successful diff check printed a Git LF-to-CRLF notice. The migration profile was not launched.
- Two invalid-path searches, two failed plan-edit attempts, and one failed validation-script draft caused under 5 seconds of direct command/tool time; composing and retrying them added an estimated 1вЂ“2 minutes. Broad initial `rg` output was truncated, so narrowing queries early would have saved review time.
- No agents, parallel worktrees, rebases, file conflicts, or duplicated implementation work were used. The only paired worktree was the one requested by the user.
- For a similar task, first check whether the timestamped task report already exists in the selected worktree, use one structured source inventory, and inspect the projectвЂ™s bounded reference-query API before designing pointer-resolution infrastructure.

## Final Outcome

- Completed the detailed English plan at [`todo/materialized-global-initialization-plan.md`](../todo/materialized-global-initialization-plan.md) in the separate backend worktree.
- The plan uses existing References as first-class pointer-target evidence, while retaining byte and relocation validation and a bounded raw-value fallback. It explicitly covers vtables, nested typed aggregates, function/data pointer rebinding, type-edit regeneration, source navigation, compile/link/run behavior, diagnostics, and large-project resource limits.
- Implementation, migration-profile execution, compilation, and runtime validation are intentionally not part of this planning task; they are laid out as implementation phases and acceptance gates in the plan.
