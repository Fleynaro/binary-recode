# Global Variable Rename Across Decompiled Functions

## Task Statement

When a user renames a global variable in decompiled code in the frontend, the new name must appear everywhere that global is referenced, including other functions. Function renames already propagate correctly. Fix the behavior where renaming a global in one function leaves references in other functions using the default `iRam...` name. Perform the work in a separate worktree.

## Execution Timeline

- 2026-09-25 13:27 UTC: Began work and created the isolated backend/frontend worktree pair using `scripts/create_agent_worktree.bat variable-rename`.
- 2026-09-25 13:31 UTC: Confirmed the request crosses the backend source-map/mutation contract and its frontend TypeScript entity-type contract.
- 2026-09-25 13:32 UTC: Located an exact real-PE fixture regression case: `filler_engine_a`, `filler_engine_c`, and `filler_engine_d` all access the same `iRam000000014000302c` symbol at `0x14000302C`.
- 2026-09-25 13:36 UTC: Implemented RAM-backed global identity/rename overlays, added the multi-function backend regression test, and extended `SourceEntityType` with `global`.
- 2026-09-25 13:38 UTC: Formatted the RPC C++ module. Started `build.bat rpc`; the full RPC target graph is compiling in the new worktree and its CTest run has begun.
- 2026-09-25 13:38 UTC: Frontend `pnpm typecheck` completed successfully, including contract build, webview typecheck, and extension typecheck.
- 2026-09-25 13:45 UTC (approximate): A subsequent build attempt hit `LNK1168` because the RPC integration executable was locked while the earlier CTest process was active. The process tracker had lost the earlier command's final result; a fresh wrapper run resolved the contention and completed successfully.
- 2026-09-25 13:57 UTC: `build.bat rpc` passed. `recode_runtime_rpc_tests` passed 1/1 in 389.79 seconds, including the new multi-function global rename regression.
- 2026-09-25 13:58 UTC: Ran the read-only RPC clang-tidy check, reviewed both worktree diffs, and created module-local review reports for the backend RPC module and frontend contracts module.
- 2026-09-25 13:59 UTC: Verified both review reports and the final backend/frontend worktree diffs; recorded the execution outcome.
- 2026-09-25 19:48 UTC: During integration, verified primary `main` already uses `DAT_<address>` globals and newer `set_write_completed_hook` RPC API; updated the global regression lookup to rely on its address-stable ID and observed initial name rather than `iRam...`.
- 2026-09-25 20:02 UTC: Backend task commit `b678654` was merged into primary `main`. Resolved the RPC review-report conflict by preserving the current-main report and appending this task's review.
- 2026-09-25 20:02 UTC: Built the merged RPC backend with `build.bat rpc --no-test`, then rebuilt the RPC test target and passed the filtered `GeneratedGlobalRenamePropagatesAcrossFunctions` case in 33.14 seconds.
- 2026-09-25 20:02 UTC: Frontend task commit `acfdd31` was merged into primary `main`; the contract review conflict was resolved while preserving current-main history. Post-merge `pnpm typecheck` passed for contracts, webview, and extension.
- 2026-09-25 20:07 UTC: Verified both merge commits, independent task-branch ancestry, clean task checkouts, and clean primary `main` branches; no remote updates were made.

## Implementation Details

- The paired checkout paths were resolved from this session's earlier task worktree creation and execution report, then confirmed with `git rev-parse --show-toplevel` and the two repositories' `git worktree list --porcelain`: backend task `C:/RE/wt/variable-rename/re` on `re/variable-rename`, frontend task `C:/RE/wt/variable-rename/re-vscode` on `re-vscode/variable-rename`; derived workspace root `C:/RE`.
- Backend RPC currently assigns every non-stack/non-unique decompiler varnode a function-scoped `.parameter.<create-index>` ID, and applies variable rename overlays only to source whose function ID prefixes that ID. As a result, RAM-backed global symbols are treated as function-local parameters and cannot propagate to other functions: [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm).
- TypeScript source-map contract has no `global` source entity type: [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts).
- The user-provided screenshot shows the same `iRam000000014000302c` global reference in multiple `filler_engine_*` functions and points to it in both the listing and the decompiled function editor.
- RAM-backed markup varnodes now use stable `global.<space>.<address>` IDs and emit source-map entries as `global`; rename overlays apply to all generated functions and their source-map token ranges. The regression covers all three real fixture functions sharing the target address: [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).
- The frontend contract now includes the source entity type `global`: [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts).
- The regression does not assume a particular default global spelling, so it remains valid after the primary decompiler switches from `iRam...` to `DAT_<address>`: [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).
- Review reports: [`runtime/rpc/REVIEW_REPORT.md`](../runtime/rpc/REVIEW_REPORT.md) and [`contracts/REVIEW_REPORT.md`](../../re-vscode/contracts/REVIEW_REPORT.md).

## Problems and Resolutions

- A bare `format.bat rpc` command was not resolved by Windows PowerShell because the current directory is not searched for scripts by bare name. Re-running as `& .\format.bat rpc` succeeded and formatted the RPC module.
- An intermediate RPC build hit `LNK1168` while attempting to overwrite `recode_runtime_rpc_tests.exe`, which was still locked during prior CTest process completion. The background process tracker no longer retained the prior command result; checking for a lingering process found none, and a fresh `build.bat rpc` retry passed. The earlier invocation's final outcome remains unverified.
- `Get-Date -AsUTC` is unavailable in Windows PowerShell 5.1. Switched to `[DateTime]::UtcNow` for the report timestamp.
- `tidy.bat rpc --check` could not analyze MSVC C++ module units because clang-tidy cannot consume their `.ifc` files. The command exited successfully after skipping all 13 translation units; focused build and integration tests passed instead.
- The first filtered CTest after `--no-test` used a stale executable, reported success while matching zero GoogleTests, and was rejected as validation. `--gtest_list_tests` confirmed the case was absent. Running the normal `build.bat rpc` wrapper rebuilt the test executable; the filter then matched and passed the regression.
- Backend merge conflicted in the module review report only. The merge base, primary `main` report, and task report were inspected. Resolution retained the primary report content and appended the global-rename review before completing the merge.
- Frontend merge conflicted in `contracts/REVIEW_REPORT.md`. The main and task versions were reviewed; existing primary review history and the new global-source contract review were retained, and the merged contract passed typechecking.

## Validation

- Worktree creation completed successfully; both isolated paths were verified with `scripts/show_project_paths.bat`.
- `& .\format.bat rpc`: passed; formatted 13 files. One initial bare `format.bat rpc` invocation failed in PowerShell because current-directory batch files require `.`/`&`; corrected immediately.
- `pnpm typecheck`: passed once; contracts compiled, then webview and extension typechecks succeeded. Initial package setup linked 1,475 cached packages and took about 31.3 seconds.
- `& .\build.bat rpc`: final attempt passed; the RPC integration CTest target passed 1/1 in 389.79 seconds. This is the narrowest project wrapper for the changed backend boundary.
- `& .\tidy.bat rpc --check`: exited successfully but analyzed zero files and skipped all 13 translation units because clang-tidy cannot parse the repository's MSVC `.ifc` module consumers.
- `git diff --check`: passed in both backend and frontend worktrees.
- One intermediate `build.bat rpc` attempt failed at link with `LNK1168: cannot open ...recode_runtime_rpc_tests.exe for writing`. A process query later found no remaining RPC test process; the next full wrapper invocation passed. The first background build's final exit status was not retained after its tracker disappeared, so only the last successful CTest result is counted as confirmed.
- One `Get-Date -AsUTC` timestamp command failed because Windows PowerShell 5.1 does not support `-AsUTC`; `[DateTime]::UtcNow` provided the completion timestamp instead.
- In primary backend after the merge, `& .\build.bat rpc --no-test` succeeded (exact duration was not emitted; estimated 2-3 minutes from the recorded tool-call interval and dependency-graph refresh). A filtered `& .\build.bat rpc` then passed the RPC CTest target 1/1 in 33.50 seconds; `GeneratedGlobalRenamePropagatesAcrossFunctions` took 33.14 seconds. `--gtest_list_tests` confirmed the regression is registered.
- One pre-rebuild filtered CTest command took 0.05 seconds but matched zero tests because the binary was stale; this was diagnosed and not counted as test coverage. The first full RPC suite pass (389.79 seconds) preceded the name-agnostic test update; the filtered pass above validates the updated test on current `main`.
- After the frontend merge, `pnpm typecheck` passed for contracts, webview, and extension. The filtered CTest result was the focused backend integration test; no full project test suite was run during integration.
- Both primary checkouts were rechecked clean and on `main`; `merge-base --is-ancestor` passed independently for `re/variable-rename` and `re-vscode/variable-rename`. Both configured upstream comparisons were `2 0` immediately after merge (local ahead 2, behind 0); a report-only backend commit was then prepared to record final merge IDs.

## Performance and Process Reflection

- Total wall-clock duration: approximately 32 minutes 20 seconds, from the task start at 2026-09-25 13:27:04 UTC through final verification at 13:59:24 UTC.
- Time allocation estimate: investigation 5 minutes; implementation and tests 6 minutes; frontend package setup/typecheck 31 seconds; backend build/test and retries approximately 16 minutes; final review/reporting and other tool overhead approximately 5 minutes. These estimates are rounded from the recorded milestones; the final CTest duration is exact.
- Validation command counts: `format.bat rpc` twice (first path invocation failed immediately, corrected invocation passed); `pnpm typecheck` once and passed in 31.3 seconds including dependency hard-link setup; `build.bat rpc` three invocations (the first background result was not retained, the next encountered `LNK1168`, the final passed); confirmed CTest pass count is 1 with an exact 389.79-second duration; `tidy.bat rpc --check` once, exit success with zero files analyzed; `git diff --check` passed for both worktrees.
- The first isolated RPC build required a broad 615-step dependency graph build. The successful final retry was incremental. The RPC test executable's full integration suite took 6 minutes 29.79 seconds, so it was run as one final validation rather than repeated during editing. Full-project build/tests were intentionally skipped because only the RPC/backend source-map contract and one frontend type union changed.
- Time was lost to the unusually long RPC CTest suite, a transient linker lock during overlapping process completion, and an initial PowerShell batch-file invocation mistake. The locked-executable attempt was retried successfully. No agent conflicts, rebases, or blocked source files occurred.
- For a similar task, start the focused RPC build earlier and retain its process result until CTest exits; avoid launching a second build while an earlier test process may still hold the executable. The module-only clang-tidy check currently provides no coverage for these MSVC C++ module units.
- The worktree pair was created in one script invocation; no parallel worktree conflicts are known.
- Integration occurred later in a separate user-requested session; its additional compile/test time is recorded above rather than included in the original 32-minute 20-second implementation duration.
- Integration session elapsed time was approximately 20 minutes from 19:48 UTC to the 20:07 UTC final ancestry/status checks; most was spent on merge-report conflict preservation, the focused C++ rebuild, and typechecking.

## Final Outcome

- The frontend can rename an address-backed global once and the generated source-map identity/name and source text stay consistent across all references in other functions.
- The backend behavior is covered by the real-PE RPC integration regression; frontend contracts, formatting, and focused compilation/tests passed.
- No requirements were intentionally omitted. Remaining limitations are that the rename overlay remains process-local, the RPC integration suite is slow, and clang-tidy cannot inspect the MSVC module consumers in this environment.
- Work was performed in the requested paired worktrees and both task branches were integrated into their corresponding primary checkouts. Backend task/merge commits: `b678654` / `1e8f3ea`; frontend task/merge commits: `acfdd31` / `ba5360c`. The branches are local only; no remote branch was updated.
