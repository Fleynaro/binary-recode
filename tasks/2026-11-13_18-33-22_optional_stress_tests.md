# Execution Report: Make Stress Tests Opt-In

## Task Statement

Make stress tests optional during full backend test runs. They must be excluded by default and run only when explicitly requested through a dedicated flag. Choose a suitable organization mechanism (such as CTest labels or a naming convention), implement it consistently, and document how to invoke the opt-in stress tier.

## Execution Timeline

- 2026-11-13 18:33 UTC: inspected backend test entry points, CTest registration, existing test suite names, and the target worktree state.
- 2026-11-13 18:38 UTC: selected a CMake option defaulting OFF, controlled by a `build.bat --include-stress-tests` flag. CTest registers whole GoogleTest executables, so the wrapper composes exact GoogleTest filters. Review showed that Class Recovery's `Stress` suite contains many ordinary, small correctness tests and its `Scale` suite contains routine sample workloads; only explicit high-cardinality cases are opt-in. The Runtime RPC tests use a custom sharded CTest runner, so its existing shard filter must also compose the opt-in exclusion.
- 2026-11-13 18:50 UTC: configured both option values and inspected the generated CTest commands. Expanded the inventory to include the 40,000-type runtime lookup and 44,168-global RPC cache workload, then verified that the RPC shard filter composes the exclusion without disturbing its debugger-only exclusion.
- 2026-11-13 18:57 UTC: refined Class Recovery exclusions to exact high-cardinality test names, preserving ordinary tests in suites named `Stress` and `Scale`; reconfigured both modes, confirmed CTest registrations, ran the CLI guard, checked the final diff, and left the build cache at OFF.
- 2026-11-13 18:59 UTC: performed the final whitespace/status check and confirmed `RECODE_ENABLE_STRESS_TESTS:BOOL=OFF` remains cached.

## Implementation Details

- Added root CMake option `RECODE_ENABLE_STRESS_TESTS` (default OFF) and `recode_add_gtest_test`, which wraps selected registered tests in [run_gtest_with_optional_stress.cmake](../scripts/run_gtest_with_optional_stress.cmake). The runner preserves a caller's `GTEST_FILTER` and appends the default stress exclusions only when the option is OFF.
- Default CTest runs exclude only Class Recovery's high-cardinality 2,000-function recursion, 5,000/10,000/100,000/200,000-item cases; the million-node/large-recursion/10,000-relay Global DFG cases; 40,000-type and 200,000-function runtime index cases; the 44,168-global RPC cache workload; the million-row trace case; the 50,000-type closure limit case; and the opt-in GZF archive diagnostic. Smaller Class Recovery correctness cases remain in the default run even when their GoogleTest suite has `Stress` or `Scale` in its name. Explicitly `DISABLED_` cases remain disabled under GoogleTest's own behavior.
- Replaced direct test registrations with the filtered runner for the Class Recovery, Global DFG, runtime, trace analysis, source materialization, and GZF GTest executables. Other registered test targets keep their existing commands.
- Extended the existing sharded RPC test filter with the 44,168-global opt-in case; the RPC shard runner already preserves user-provided positive and negative `GTEST_FILTER` patterns.
- Added `--include-stress-tests` to `build.bat`. It requires `--test`, sets the CMake option ON, and forces reconfiguration when the cached option does not match the current invocation. Normal test commands configure it OFF; the `all`, `global_dfg`, and `class_recovery` modes all use the same CTest behavior.
- Documented the default and opt-in commands and the included stress tier in the root [README](../README.md).

## Problems and Resolutions

- CTest registers one process per GoogleTest executable, so CTest labels alone cannot omit individual expensive cases inside mixed binaries. The chosen runner invokes the same test executable with a composed GoogleTest filter. It keeps per-case opt-in precision without duplicating the mixed test executable in the CTest inventory.
- Existing `--gtest_filter` behavior must continue to work alongside default exclusions. The CMake runner composes the requested positive/negative patterns with the stress exclusion list, so focused runs remain selectable.
- A first CMake configure outside the Visual Studio Developer Command Prompt failed because `kernel32.lib` was not on the compiler's SDK search path. This was an environment setup failure, not a project error; repeating through `VsDevCmd.bat` configured successfully.

## Validation

- CMake configuration succeeded with `RECODE_ENABLE_STRESS_TESTS=ON` and `OFF` under the Visual Studio Developer Command Prompt. Repeated the configuration after the final filter changes; the build cache was left with the default `OFF` setting.
- Ran `ctest --test-dir build -N -V` (never `ctest` without `-N`) for the affected targets in both modes. With OFF, CTest commands carry each exact exclusion list, including the custom RPC shard exclusion. With ON, the generated commands pass `RECODE_GTEST_ENABLE_STRESS_TESTS=ON` and the RPC shard exclusion omits the extra scale case. This lists registrations only and does not execute a GoogleTest binary.
- Verified the CLI guard with `.uild.bat all --include-stress-tests`; it exited with the expected `--include-stress-tests requires --test` diagnostic before configuring/building.
- `git diff --check` passed. Git emitted only its configured LF-to-CRLF working-copy notices for two edited CMake files.
- No backend test binaries or suites were built or run. Validation was limited to CMake generation, CTest inventory inspection, CLI argument validation, and whitespace checks.

## Performance and Process Reflection

The task took about 26 minutes 10 seconds wall-clock from 18:33:22 UTC to 18:59:32 UTC. Investigation and test classification took an estimated 15 minutes, implementation and documentation about 7 minutes, CMake configure and CTest inventory execution/waiting about 1.5 minutes, and the remaining time went to review and reporting. CMake configuration was run repeatedly while checking both ON and OFF cache states: successful passes took about 6–15 seconds each, with one earlier OFF configure taking about 18 seconds. CTest inventory commands completed under one second each. One initial configure outside a Visual Studio Developer Command Prompt failed because the MSVC SDK environment was absent (`kernel32.lib` was unresolved); repeating inside `VsDevCmd.bat` succeeded. The CLI guard was invoked once and returned its expected usage error in under one second. No full or focused test/build was run; validation was limited to generated build/test metadata, CLI parsing, and whitespace checks. There were no parallel-agent or worktree conflicts. A future similar change could be faster by first inventorying all high-cardinality test fixtures and custom test runners before editing registration code.

## Final Outcome

Stress cases are opt-in through `build.bat all --test --include-stress-tests`; ordinary full backend CTest runs omit the identified resource-heavy cases by default. Focused `global_dfg` and `class_recovery` modes support the same flag. Small semantic regression tests remain in the default run, including those in suites named `Stress` or `Scale`. Generated CTest registrations were inspected in both option states, and the cache is left OFF. Test binaries were not built or executed, so runtime filter application remains unverified by an actual test run; the exact generated filters and wrapper composition were verified by CMake/CTest inventory inspection.
