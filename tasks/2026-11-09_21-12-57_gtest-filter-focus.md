# Focused Backend Test Filters in Parallel Mode

## Task Statement

In a separate worktree, investigate whether focused GoogleTest execution still works with the backend's default parallel test mode and sharding. Run a representative focused test through the user-facing command `build.bat rpc --test` with a GoogleTest filter. If filtering is broken, identify the cause and propose solutions; implement a clear, scoped fix when appropriate. Record the exact commands, observed behavior, and validation evidence.

## Execution Timeline

- 2026-11-09 21:12:57 UTC: Started the task; checked the source checkout status and inspected the prescribed paired-worktree script.
- 2026-11-09 21:13 UTC: Created paired backend/frontend worktrees with [`scripts/create_agent_worktree.bat`](../scripts/create_agent_worktree.bat) using the name `gtest-filter-focus`; backend worktree is `C:\RE\wt\gtest-filter-focus\re`.
- 2026-11-09 21:13 UTC: Created this execution report before investigation.
- 2026-11-09 21:14–21:17 UTC: Inspected [`build.bat`](../build.bat), RPC CTest registration, test names, local build prerequisites, and available disk space. Identified a likely CTest environment override in the shard definitions.
- 2026-11-09 21:17 UTC: Started the requested command, `build.bat rpc --test --gtest_filter=RuntimeRpcJson.ParsesUnicodeAndRejectsDuplicateKeys`, from the clean worktree.
- 2026-11-09 21:28 UTC: Confirmed the command started every RPC shard instead of one focused case. Stopped the broad run after 673.1 seconds; the build had completed, but the shard suite was still running.
- 2026-11-09 21:29–21:32 UTC: Confirmed GoogleTest's filtered `--gtest_list_tests` behavior and implemented a CMake test launcher that composes shard exclusions with positive and negative caller filters, plus selection-aware handling for the dedicated debugger test.
- 2026-11-09 21:32–21:36 UTC: Ran the shard launcher directly across all four shard indices and verified both positive and negative GoogleTest patterns.
- 2026-11-09 21:36–21:40 UTC: Ran the focused `build.bat rpc --test` command, then a verbose CTest reproduction. Confirmed one RPC case ran once and the other shards ran zero cases.
- 2026-11-09 21:41 UTC: Ran a second `build.bat` invocation with a negative filter and reviewed the diff.
- 2026-11-09 21:43 UTC: Cleaned the 2,987 generated compiler/linker outputs with the CMake clean target and removed temporary command logs. Retained the CMake/vcpkg cache in the isolated worktree for reuse.
- 2026-11-09 21:45 UTC: Completed final diff and whitespace review and updated this report.

## Implementation Details

The bug had two parts. `build.bat` passed `GTEST_FILTER` to the CTest process, but each RPC shard's CTest `ENVIRONMENT` property set a fixed `GTEST_FILTER` that replaced it. The dedicated debugger CTest entry also used a fixed command-line filter, and filtered `rpc` mode did not include that entry in its CTest name regex.

Added [`runtime/rpc/tests/run_gtest_test.cmake`](../runtime/rpc/tests/run_gtest_test.cmake). Shard entries now set only their shard index/count, and the launcher combines the user's positive and negative patterns with the debugger exclusion before starting GoogleTest. The dedicated debugger entry uses the same launcher: it lists tests under the active filter and skips itself when that filter does not select the debugger case. Explicitly filtered `rpc` mode now includes that dedicated CTest entry, allowing a debugger-specific filter to reach it.

Updated [`runtime/rpc/tests/README.md`](../runtime/rpc/tests/README.md) to document the filtered shard and dedicated debugger behavior. The worktree contains no frontend source changes.

## Problems and Resolutions

The baseline filter command built the clean RPC target but ran the broad shard suite because the per-test environment overrode the incoming filter. The run had not completed after 673.1 seconds, so it was stopped once the incorrect selection was established. The failure was in CTest filter wiring, not in GoogleTest's CLI parser.

The first CMake/Ninja regeneration after the test graph change took 222.8 seconds and rebuilt RPC C++ module targets. This was environmental build work; the subsequent focused CTest run completed in under one second. One status-inspection command used an invalid worktree path and failed in under one second; it was immediately corrected. An existing MSVC warning at `runtime/rpc/tests/integration/backend_service_search_tests.cppm:423` reports a discarded `[[nodiscard]]` value; it did not fail the build and was unrelated to this change.

## Validation

- Worktree setup: `scripts\create_agent_worktree.bat gtest-filter-focus` — succeeded in 3.9 seconds.
- Baseline reproduction, run once: `build.bat rpc --test --gtest_filter=RuntimeRpcJson.ParsesUnicodeAndRejectsDuplicateKeys` — the clean build completed, then all four RPC shard CTest entries started. The process was stopped after 673.1 seconds while the broad shard run was still active; CTest had not completed.
- GoogleTest listing, run once: with `GTEST_FILTER=RuntimeRpcJson.ParsesUnicodeAndRejectsDuplicateKeys`, `recode_runtime_rpc_tests.exe --gtest_list_tests` listed only the requested test.
- Positive shard validation, run once across shard indices 0–3: the requested case passed once in shard 0; the other three shards ran zero tests.
- Negative-pattern validation, run once: `RuntimeRpcJson.*-RuntimeRpcJson.ParsesUnicodeAndRejectsDuplicateKeys` ran the other three `RuntimeRpcJson` tests and passed them. The dedicated debugger launcher also skipped itself under a nonmatching filter.
- Fixed user-facing command, run once: `build.bat rpc --test --gtest_filter=RuntimeRpcJson.ParsesUnicodeAndRejectsDuplicateKeys` — exit code 0; all 7 selected CTest entries passed. The CTest portion took 0.79 seconds; the whole command took 222.8 seconds because CMake regenerated and rebuilt RPC targets.
- Verbose focused CTest, run once: `cmake -E env GTEST_FILTER=RuntimeRpcJson.ParsesUnicodeAndRejectsDuplicateKeys ctest --test-dir build -R "^(recode_runtime_rpc_tests(_shard_[1-3])?|recode_runtime_rpc_debugger_test|recode_patch_sdk_tests|recode_patch_sdk_runtime_tests)$" --parallel 16 -V` — exit code 0 in 1.74 seconds; output confirms exactly one RPC case ran, three shards ran zero cases, and the unrelated dedicated debugger case was skipped.
- Negative-pattern user-facing command, run once: `build.bat rpc --test --gtest_filter=RuntimeRpcJson.*-RuntimeRpcJson.ParsesUnicodeAndRejectsDuplicateKeys` — exit code 0; all 7 selected CTest entries passed, with 0.29 seconds reported for the CTest run.
- `git diff --check` — passed.
- Cleanup: `cmake --build build --target clean` — succeeded and removed 2,987 generated build files. The CMake and vcpkg cache remains in the isolated worktree to keep future incremental work fast; the temporary command logs were removed.
- The full unfiltered RPC suite was not run after the change; validation focused on filtered shard selection and negative-pattern composition.

## Performance and Process Reflection

Total task wall-clock time at final review was about 32 minutes (21:12:57–21:45 UTC). The prescribed paired worktree setup took 3.9 seconds. Investigation, editing, review, and report work took approximately 17 minutes, estimated by subtracting measured command time from total elapsed time.

Measured build/test command time was 904.7 seconds across three `build.bat` invocations: 673.1 seconds for the initial clean build and incomplete broad baseline run, 222.8 seconds for CMake regeneration, incremental RPC rebuild, and the passing positive-filter run, and 8.8 seconds for the passing negative-filter run. CTest took 0.79 and 0.29 seconds in the two successful commands. Direct launcher checks took approximately 0.6 seconds and 0.2 seconds; verbose CTest confirmation took 1.74 seconds. No test or build command was repeated after the code stabilized except for the deliberate negative-pattern validation. The initial long run was stopped because the filter failure had already been demonstrated and it was executing the broad suite.

There were no agent or worktree conflicts. One mistyped status-inspection path cost less than one second. The large first build was the primary delay; for a repeat investigation, reusing an existing isolated build cache would avoid most of that setup cost, then the direct CTest verbose check would give fast feedback.

## Final Outcome

Focused GoogleTest filters now survive RPC sharding, negative patterns compose with the shard-only debugger exclusion, and filtered `rpc` mode can select the dedicated debugger case. The fix and test documentation are in the isolated backend worktree `C:\RE\wt\gtest-filter-focus\re` on branch `re/gtest-filter-focus`.

The unfiltered RPC suite was intentionally not run after the change because its broad shard run exceeded 11 minutes during baseline reproduction; full-suite regression evidence remains the only follow-up limitation. The failed baseline and existing compiler warning are documented above.
