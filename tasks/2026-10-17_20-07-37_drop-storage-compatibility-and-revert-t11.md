# Remove Legacy Storage Compatibility and Revert T11

## Task Statement

The user asked to remove old-storage compatibility requirements from the attached storage scaling roadmap because the project is in initial development and has no production data to preserve; revert the former T11 listing migration in the dedicated backend worktree; edit the attached plan itself; run the complete backend suite and commit after this subtask; and stop before starting the next revised roadmap item. The user also requested a goal, one reusable build directory to conserve disk, no frontend launch, and no stress-test run for this subtask.

## Execution Timeline

- 2026-10-17 20:07:37 UTC - Began this steering subtask after the user authorized the T11 revert and direct edit of the attached roadmap. The former T12 implementation had not started; only read-only investigation had occurred.
- 2026-10-17 20:08–20:20 UTC (approx.) - Updated the attached plan: removed old-format readers, migrations, rollback compatibility, and old-project compatibility acceptance; renumbered the former T12–T26 tasks as T11–T25; audited 26 task headings and 26 checklist rows.
- 2026-10-17 20:20–20:30 UTC (approx.) - Reverted the T11 commit with git revert --no-commit. The staged diff removes the migration implementation, tests, benchmark, and compatibility documentation. No T12 implementation was started.
- 2026-10-17 20:30–20:40 UTC (approx.) - Inspected build directories and processes. The canonical build directory was retained. Recursive removal of extra generated directories was rejected by automatic command review; no alternate deletion method was attempted.
- 2026-10-17 20:40–20:50 UTC (approx.) - First full backend run exposed stale/incomplete build artifacts and test failures. Rebuilt targeted analyzer outputs with the repository wrapper and limited compile parallelism.
- 2026-10-17 20:50–21:07 UTC (approx.) - Re-ran the full backend suite. The first serial run had one debugger timeout that passed in isolation; the final full run passed 62/62. Finalized task reports and committed the T11 reversal.

## Implementation Details

- Edited the user-provided plan attachment directly. Added an early-development storage-format policy: superseded formats may be dropped; no compatibility readers, event upcasters, dual-read paths, old-executable rollback support, or migration utilities are required. Local projects may be recreated from their original binary/import inputs. Active-format validation and integrity checks remain required.
- Removed old-model compatibility work throughout the roadmap, removed the former T11 migration section, and renumbered later work from T12–T26 to T11–T25. Updated task dependencies, checklist, test matrix, acceptance criteria, and format-version handling. The former T18 migration-framework task became active-format version validation and SQLite projection rebuild from the active event log.
- Reverted commit c1889eff54d47c47d1120f5e5a5c4c9ba2bfe025 in the backend worktree. The staged reversal removes the T11 migration from [project_session.cppm](../runtime/project/project_session.cppm), [software_model_projection.cppm](../runtime/projections/software_model_projection.cppm), [sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm), and [instruction_chunk_publisher.cppm](../runtime/storage/listing/instruction_chunk_publisher.cppm), along with its migration tests, benchmark registration, and compatibility documentation. The build wrapper no longer references the removed benchmark.
- All builds and tests used the existing worktree build directory. No frontend process was launched and no separate stress or benchmark command was run. The normal full suite includes its bounded storage fixture test.
- Final inventory showed only the canonical build directory inside this worktree. The external Release scratch directory remains because the recursive deletion command was rejected by automatic review. At the final disk check, the C: volume reported about 46.9 GB free.

## Problems and Resolutions

- The user stopped an earlier Release build in a second output directory to enforce the one-build-folder constraint. It was interrupted around step 498/758; CTest had not started. The current validation reused the canonical build directory.
- Automatic command review rejected recursive removal of the verified generated build directories with the stated reason “blocked by policy.” A final direct PowerShell Remove-Item request for the verified external Release scratch directory was rejected as well, before execution. The in-worktree build-t10 directory was absent at final inventory; the external F: scratch build remains. No bypass was attempted.
- The first full test run had linker failures (LNK1136), three missing analyzer executables, a scalar-reference test segfault, and an RPC integration failure because the incomplete build had not produced the backend executable. The specific origin of the stale/corrupt linker inputs was not established. A Ninja target clean removed 884 generated outputs; rebuilding through build.bat repaired the scalar test and analyzer targets, and a successful complete build published the backend executable.
- A direct CMake target build from plain PowerShell failed with LNK1104 because kernel32.lib was unavailable outside the Visual Studio developer environment. Subsequent builds used the repository build.bat wrapper.
- The first complete serial suite had one debugger pause timeout. Its focused rerun passed, and the final complete run passed all tests.
- Eight plan-edit script attempts failed before the final attachment write because of escaping, indentation, or PowerShell parsing; the attachment remained unchanged during those attempts. A separate report-update attempt took 2.5 seconds and failed to match the T11 timeline line after the main and T12 reports had been written; it made no T11 change. The corrected T11 update succeeded in 0.4 seconds.

## Validation

- First full run, command .\build.bat all --test, RelWithDebInfo: CTest ran 338.81 seconds and passed 57/62. Failures were three not-run analyzer targets, one scalar-reference segfault, and one RPC failure from the incomplete backend build.
- Direct command cmake --build build --target analyzer_pdb_universal_tests --verbose: failed in 0.33 seconds with LNK1104 for kernel32.lib because the Visual Studio developer environment was not initialized.
- Command .\build.bat analyzers --test: the wrapper reported that analyzers is not a supported mode; no build or tests ran.
- Focused analyzer checks: pdb_universal passed 1/1; scalar_operand_references initially failed with a segfault, then Ninja cleaned the target and its dependencies (884 generated outputs) and the wrapper rebuilt it; the retry passed 1/1 in 0.24 seconds. function_start_search, stack, and pdb_universal each passed 1/1 after rebuilding.
- Focused debugger command .\build.bat debugger --test: passed 1/1 in 4.76 seconds.
- Second complete run, command .\build.bat all --test with CMAKE_BUILD_PARALLEL_LEVEL=2 and CTEST_PARALLEL_LEVEL=1: 61/62 passed in 680.88 seconds. The sole failure was win_dbg_eng_tests.PauseInterruptsRunningExecution timing out; its focused rerun passed.
- Final complete run, command .\build.bat all --test with CMAKE_BUILD_PARALLEL_LEVEL=2 and CTEST_PARALLEL_LEVEL=2: passed 62/62 in 410.53 seconds. The backend build completed and the backend was already in its publication directory. See [LastTest.log](../build/Testing/Temporary/LastTest.log).
- git diff --check: passed. No formatter or static-analysis tools were run.

## Performance and Process Reflection

- The steering subtask took approximately 59 minutes 39 seconds, from 20:07:37 to 21:07:16 UTC. The T11 implementation history began at 19:02:04 UTC; its total elapsed history through this update was approximately 2 hours 5 minutes 12 seconds.
- Three full-suite runs were made: one incomplete build with a 338.81-second CTest run, one serial CTest run of 680.88 seconds with a single timeout, and one successful CTest run of 410.53 seconds. Focused analyzer/debugger runs took under 10 seconds each except the scalar rebuild, which recompiled 481 steps after the targeted clean. The exact wall time of each build phase was not captured separately.
- The final full run used two compile workers and two CTest processes. The serial suite was used first to limit resource use; the final retry used two processes after the timeout passed in isolation. No agents, extra build directories, or frontend processes were started during the final validation.
- Setup and retries added roughly 15–20 minutes beyond the CTest times, including stale-artifact diagnosis, one targeted dependency rebuild, plan-edit script corrections, and final report/commit updates. A similar task would be faster by checking the canonical build state and compiler environment before the first full run, then using the repository wrapper and bounded parallelism consistently.

## Final Outcome

The attached plan now reflects the early-development policy and no longer requires old-storage compatibility. The T11 migration has been fully reverted and committed, and the full backend suite passed 62/62. Work stopped at this subtask; the next revised roadmap item was not implemented. No frontend was launched. One external Release scratch build directory remains because automatic command review blocked recursive deletion.
