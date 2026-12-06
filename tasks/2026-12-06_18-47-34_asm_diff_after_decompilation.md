# Task Execution Report: ASM-Only vs Decompiled Output

## Task Statement

Run `dev:extension:test_analyzers_integration_no_pdb` against a fresh project folder. Generate all function `.asm` files through the ASM-only queued RPC, initialize Git in the project and commit the ASM files as the baseline. Add all non-ASM project files to `.gitignore` so the comparison remains focused. Then run full queued decompilation, allow it to regenerate the ASM companions, and inspect the diff to determine how closely ASM-only output matches output after decompilation.

## Execution Timeline

- 2026-12-06 18:47:34 UTC: Started the comparison task and created this report.
- 2026-12-06 18:48 UTC (approximate): Ran the no-PDB integration profile in the frontend checkout with project override `C:\RE\projects\asm-decomp-diff-20261206`. The full native backend rebuild completed and the profile launched the Extension Development Host.
- 2026-12-06 18:54 UTC (approximate): Confirmed the migrated project was open and analysis-ready; invoked the queued ASM-only command (task 141).
- 2026-12-06 18:55 UTC: Verified the ASM-only task completed, wrote the project `.gitignore`, initialized a local Git repository, and committed the baseline as `ca7e061`.
- 2026-12-06 18:56:52 UTC: Started full queued decompilation with `taskQueue/startDecompileAll` (task 485).
- 2026-12-06 18:57:17 UTC (from task timestamps): The decompilation/source coordinator completed with `all_internal_functions_and_sources_complete`.
- 2026-12-06 18:57 UTC: Confirmed all 343 decompile tasks and all 343 regenerated MASM companion tasks completed without errors; compared the worktree against the baseline commit and found no ASM diff.
- 2026-12-06 19:01 UTC: Completed final Git/status checks, confirmed zero ASM diff, and finalized this report.

## Implementation Details

Ran the requested profile from `C:\RE\wt\asm-only-rpc-independent-20261206\re-vscode` with `CMAKE_BUILD_PARALLEL_LEVEL=4` and `RECODE_DISABLE_PDB=1`. It migrated the fixture into the new project folder and reached `project/status = open/ready`.

Called `taskQueue/regenerateAllFunctionAssembly {}` and waited for coordinator task 141 to complete. The baseline contained 367 `.asm` files under `recode/`: 343 function companions plus the existing supporting/data assembly files. Added this project-local `.gitignore`:

```gitignore
*
!*/
!*.asm
!.gitignore
```

Initialized Git only inside `C:\RE\projects\asm-decomp-diff-20261206` and committed the baseline as `ca7e061` (`Capture ASM-only generation baseline`). The commit contains 367 `.asm` files and `.gitignore`, with zero other files. The profile had created other project artifacts (including 29 `.cpp` files); they remain ignored.

Then called `taskQueue/startDecompileAll {}`. It completed task 485 with `all_internal_functions_and_sources_complete`; the decompilation queue had 343 `decompile_function` tasks, all completed with no errors. All 343 `regenerate_masm_companion` child tasks also completed successfully on attempt 2 after decompilation.

## Problems and Resolutions

1. Before the Extension Development Host had finished starting, an early read of `.recode/project.json` returned exit code 1 because the file did not exist yet. The profile later completed migration; `project/status` reported the new project as open and ready. This was a startup timing issue, not a project migration failure.
2. `git add` printed line-ending conversion warnings (LF to CRLF) for generated text files. The commit succeeded, and Git reported a clean ASM diff after decompilation; the warnings did not affect the comparison.

## Validation

Exact commands and results:

- `pnpm run dev:extension:test_analyzers_integration_no_pdb -- --project-dir-override C:\RE\projects\asm-decomp-diff-20261206` from the paired frontend checkout; `CMAKE_BUILD_PARALLEL_LEVEL=4`, `RECODE_DISABLE_PDB=1`. Exit code 0. Frontend build passed; CMake reconfigured for PDB-disabled output and the native backend completed its 470-step build; the development host launched.
- `runtime/rpc/rpc-agent.ps1 call <instance> project/status '{}'`: `state=open`, `analysisStatus=ready`, `analysisComplete=true`.
- `runtime/rpc/rpc-agent.ps1 call <instance> taskQueue/regenerateAllFunctionAssembly '{}'`: returned task 141; `taskQueue/runs` reported completed with `all_function_asm_artifacts_complete`.
- `git init`, `git add -A`, and `git commit -m 'Capture ASM-only generation baseline'` in the test project. Commit `ca7e061` contains 367 `.asm` files plus `.gitignore`; `git ls-tree` reports zero non-ASM tracked files besides `.gitignore`. `git check-ignore` confirmed `.cpp` is ignored and `.asm` is included.
- `runtime/rpc/rpc-agent.ps1 call <instance> taskQueue/startDecompileAll '{}'`: returned task 485. `taskQueue/runs` reports `completed` / `all_internal_functions_and_sources_complete`; queue listing reports 343 `decompile_function` rows, all completed, zero errors.
- `taskQueue/list` for `masm_companion_generation` and `regenerate_masm_companion`: 343 tasks, all completed, zero errors. Their attempt count is 2 and their latest run timestamps are after the full decompilation task began, confirming the companion regeneration pass ran after decompilation.
- `git diff --quiet` against the baseline exited 0; `git status --short` is empty; there are no untracked ASM files; total `.asm` count remains 367. Thus the 367 tracked ASM outputs are identical in Git's comparison after full decompilation.

## Performance and Process Reflection

Total wall-clock from report creation (18:47:34 UTC) to final verification (19:01:10 UTC) was 13 minutes 36 seconds. The profile command took about 4 minutes 51 seconds, including a full 470-step native rebuild caused by the PDB-disabled configuration; the CMake configure portion reported about 5.7 seconds. The ASM-only coordinator ran for about 4.8 seconds. The full decompilation/source coordinator ran for about 25.2 seconds, while the 343 per-function decompilation and 343 companion tasks were processed within that queued interval. Baseline Git initialization/staging/commit took about 6 seconds. Project migration duration was not measured independently; it was ready by the first status call after host startup.

The expensive profile was run once, as requested. No code was changed in this task; the test project and its Git repository were isolated under the specified new project folder, so no source worktree changes or commit conflicts occurred. No agents, rebases, or parallel-worktree conflicts were involved. The initial full rebuild was the main wait; for a repeat comparison, a cached no-PDB build configuration would avoid reconfiguring and rebuilding the backend.

## Final Outcome

Completed the requested baseline-vs-decompiled comparison. The ASM-only baseline is committed as `ca7e061`; all other project files are ignored. Full decompilation ran for 343 functions, and all 343 ASM companion tasks reran successfully afterward. Git reports no changes to any of the 367 `.asm` files, so the current result is **identical**, not merely near-identical, at Git's content-comparison level.

The test project is preserved at `C:\RE\projects\asm-decomp-diff-20261206` for review. No Courier Shift profile was run.
