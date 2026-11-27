# Analyzer Test, Commit, and Main Merge

## Task Statement

Pause the active GTA 5 analyzer-equivalence work. Run analyzer-focused tests in the current worktree and verify that they pass before committing the current worktree changes, excluding the generated progress JSON file. Identify why that progress file appeared. Then merge only committed changes from the main checkout into this worktree, preserve all uncommitted main-checkout work, resolve merge conflicts carefully, rerun the analyzer-focused tests, and stop after reporting the outcome.

## Execution Timeline

- 2026-10-30 21:52:14 UTC — Started this stabilization task. The target worktree was `C:\RE\wt\analyzer-oracle-min\re` at `6000b4db`; the main checkout was `C:\RE\re` at `c150e9cf`. No `analyzer_cli.exe` process was running.
- 2026-10-30 21:52-21:56 UTC — Ran `cmd /c build.bat analyzer --test` with build and CTest parallelism capped at two. CMake regenerated and compiled/linked 159 targets. The command took 245.7 seconds; CTest took 23.15 seconds.
- 2026-10-30 21:56 UTC — Initial test gate failed: 25 of 33 analyzer test executables passed; 8 executables failed, containing 12 failing GoogleTest cases. No analyzer-diff commit was made.
- 2026-10-30 21:57-21:59 UTC — Inspected the failure log and compared the main commit range. Main's committed history changes many analyzer paths also changed in this worktree, so the diff was stashed before merging.
- 2026-10-30 22:00 UTC — Merged committed `main` as `df8be582`. Resolved five documentation conflicts in `AGENTS.md`, `observability/cpp/README.md`, `runtime/rpc/service/source/README.md`, `tests/ghidra_analysis_oracle/README.md`, and one integration report. Main-checkout working-tree changes were not used.
- 2026-10-30 22:00-22:01 UTC — Reapplied the saved target-worktree diff. Resolved the root `AGENTS.md` conflict by keeping main's logging settings and adding the analyzer JSONL trace settings; omitted the obsolete function-generation variable no longer present in main's source. Restored the analyzer changes and untracked fixtures.
- 2026-10-30 22:01-22:08 UTC — Reran `cmd /c build.bat analyzer --test` with parallelism capped at two. Main changes triggered a larger CMake regeneration and build of 384 actions. The command took 434.6 seconds; CTest took 23.54 seconds.
- 2026-10-30 22:08 UTC — The second test gate produced the same 8 failing executables and 12 failing cases. The requested analyzer-diff commit was therefore skipped.
- 2026-10-30 22:10 UTC — Unstaged the restored worktree diff to return it to its prior review state. Confirmed `main` still points to `c150e9cf` and has 405 dirty entries. The recovery stash remains as a backup.

## Implementation Details

- No analyzer behavior was changed as part of this stabilization task. The worktree's current analyzer changes and fixture additions were preserved across the main merge.
- The merge commit is `df8be582` (`Merge branch 'main' into re/analyzer-oracle-min`). It includes only committed main history plus resolutions for the five committed-file merge conflicts.
- The untracked `analyzer_progress.json` is a CLI progress artifact, not source data. Its JSON payload identifies the target as `services/analyzers/tests/data/test_analyzers_integration.exe`, status `completed`, and `updated_at_utc` `2026-10-30T19:05:41.290Z`. The CLI profile sets `progress_json` to the relative path `analyzer_progress.json`, so a run launched from the repository root writes this artifact at the root. It is not staged or committed. Git's stash restore refreshed its filesystem modification time; the timestamp inside the JSON is the run time.
- The current worktree diff is unstaged and preserved. `stash@{0}` (`preserve analyzer-oracle-min changes before committed main merge`) remains as a recovery copy.
- The main checkout's uncommitted changes were left in place. Its HEAD remains `c150e9cf`.

## Problems and Resolutions

- Both analyzer test runs failed the same eight test executables: `analyzer_shared_function_body_tests`, `analyzer_global_integration_tests`, `analyzer_constant_propagation_tests`, `analyzer_reference_tests`, `analyzer_disassemble_entry_points_tests`, `analyzer_function_id_tests`, `analyzer_function_start_search_tests`, and `analyzer_shared_return_calls_tests`.
- The 12 failing cases were:
  - `AnalyzerGlobalIntegrationTest.RunsCompleteBuiltinPipelineAndRemainsStable` (registered analyzer count 36, expected 35).
  - `AnalyzerPipelineTest.ConvertsSharedReturnJumpToCallReturn` (missing expected fallthrough on the reference).
  - `ConstantPropagationAnalyzer.SchedulesLateComputedCallForSubroutineFunctionDiscovery`.
  - `ConstantPropagationAnalyzer.RestoresCallerStackBeforeResolvingLaterIndirectCall`.
  - `ConstantPropagationAnalyzer.PreservesValidComputedCallIntoExistingFunctionBody` (also produced an access-violation exception after the failed assertion).
  - `ReferenceAnalyzerTest.PreservesImportedCallPointerReadsFromPreindexedIatAddresses`.
  - `AnalyzerPipelineTest.PreservesExportNameOnPromotedExternalEntry`.
  - `FunctionIdAnalyzerTest.FIDNameChangeDoesNotRequeueCallFixupInstaller`.
  - `AnalyzerPipelineTest.PatternSearchCreatesPositiveCandidate`.
  - `SharedReturnCallsIntegrationTest.ReusesBoundedInstructionLookupCacheAcrossCandidateBodyWalk`.
  - `SharedReturnCallsIntegrationTest.KeepsPageOverlapCacheCurrentAcrossSharedTailCandidates`.
  - `SharedReturnCallsDifferentialTest.PreservesSeparateReferenceTableCallbackScopes`.
- The merge itself had five documentation conflicts and the stash reapply had one conflict in `AGENTS.md`; all are resolved. The main source changes auto-merged.
- Since the post-merge analyzer tests still fail, the conditional commit of the analyzer diff was not made. The merge commit was still created to complete the explicitly requested main-history integration.

## Validation

- `cmd /c build.bat analyzer --test` — run twice, each with `CMAKE_BUILD_PARALLEL_LEVEL=2` and `CTEST_PARALLEL_LEVEL=2`.
  - Before merge: 245.7 seconds total, 23.15 seconds in CTest; 25/33 executables passed, 8 failed.
  - After merge: 434.6 seconds total, 23.54 seconds in CTest; the same 25/33 passed and the same 8 failed.
  - Details: [`LastTest.log`](../build/Testing/Temporary/LastTest.log) and [`LastTestsFailed.log`](../build/Testing/Temporary/LastTestsFailed.log).
- `git diff --cached --check -- AGENTS.md services/analyzers` — passed after merge conflict resolution and before rerunning tests.
- `git diff --check` — passed before the first test run; Git emitted only line-ending normalization warnings.
- Main checkout integrity: `git rev-parse HEAD` in `C:\RE\re` remains `c150e9cffb139671ac7eb72f86c85f55c61464ec`; `git status --porcelain` still reports 405 entries. No full backend tests were run, per the focused-test request.

## Performance and Process Reflection

- Wall-clock duration: 18 minutes 39 seconds from 21:52:14 UTC to 22:10:53 UTC.
- The analyzer build/test command ran twice. Combined command time was 680.3 seconds (11 minutes 20.3 seconds); combined CTest time was 46.69 seconds. The remaining roughly 7 minutes 18 seconds went to state inspection, stash/merge conflict handling, and report/validation work.
- Approximate compile/configure time was 222.6 seconds before merge and 411.1 seconds after merge. The second run rebuilt many shared/core/decompiler dependencies because the committed main branch changed their module graph; this was necessary to test the merged worktree rather than stale binaries.
- The focused analyzer target was used instead of the full backend test suite. No extra test retry was run after the two required gates gave identical failure sets.
- Five content conflicts were resolved during the merge and one during stash reapply. No parallel-agent or worktree collision occurred. The main checkout had 405 uncommitted entries and was left untouched.
- A faster similar pass would keep analyzer fixture changes isolated from analyzer implementation changes, then use the preserved build for focused test executables when no shared module graph changes; the post-merge dependency rebuild could not be avoided here because main changed shared project inputs.

## Final Outcome

- Committed main history is merged into this worktree as `df8be582`.
- The analyzer-focused tests still fail in the same 8 executables after merge. The current analyzer diff was not committed because the requested test gate did not pass.
- The progress JSON is untracked and excluded from commits. The current analyzer diff and fixtures remain in the worktree, unstaged; a recovery stash is retained.
- The active GTA 5 equivalence goal is paused at the user's request. The exact GTA 5 mismatch investigation remains incomplete and has not been claimed as solved.