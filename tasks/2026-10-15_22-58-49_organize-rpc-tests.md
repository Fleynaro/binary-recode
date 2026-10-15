# Organize RPC Tests into Focused Directories

## Task Statement

Reorganize the crowded `runtime/rpc/tests` directory into clear subdirectories so test sources are easier to locate and understand. Update build configuration and documentation to match the new layout. Compile the affected RPC target after the reorganization, but do not execute any tests.

## Execution Timeline

- 2026-10-15 22:58:49 UTC - Began the task and created this execution report.
- 2026-10-15 23:00 UTC - Inspected the RPC test inventory, CMake target and RPC module guidance. Grouped the 47 C++ test/support sources into unit, integration and fixture categories; confirmed the snapshot root path is passed independently through a compile definition and identified live documentation links that need updating.
- 2026-10-15 23:03 UTC - Moved 16 unit/support modules, 27 integration modules and 4 native fixtures. Updated the CMake file set, fixture source paths, test hierarchy documentation, and 37 links in 16 existing live Markdown documents.
- Around 23:05 UTC - Ran `build.bat rpc` successfully in compile-only mode. The wrapper configured `BUILD_TESTING=OFF`, so this validated production RPC targets but did not compile the test executable.
- Around 23:08-23:12 UTC - Configured CMake with `BUILD_TESTING=ON` and built only `recode_runtime_rpc_tests`; all moved test modules compiled and the executable linked. No test runner was invoked.
- 2026-10-15 23:12 UTC - Reviewed the working tree, module counts, updated RPC test links, and whitespace checks.
- 2026-10-15 23:13:45 UTC - Repeated the final whitespace, module inventory, and compile-log checks after updating this report.

## Implementation Details

Moved unit scenarios and their test-only import helpers to [`runtime/rpc/tests/unit/`](../runtime/rpc/tests/unit/README.md), backend fixture/scenario modules to [`runtime/rpc/tests/integration/`](../runtime/rpc/tests/integration/README.md), and native debuggee/DLL inputs to [`runtime/rpc/tests/fixtures/`](../runtime/rpc/tests/fixtures/README.md). Updated [`runtime/rpc/tests/CMakeLists.txt`](../runtime/rpc/tests/CMakeLists.txt) to register the new paths and updated the runtime-patch source-path definitions. Kept snapshot/report data at the test root because the test-source-root compile definition resolves those paths there. Reworked [`runtime/rpc/tests/README.md`](../runtime/rpc/tests/README.md) into a directory map and synchronized cross-references in the RPC, debugger, analyzer, decompiler, and related documentation.

## Problems and Resolutions

The first broad Markdown-link rewrite used `.NET Path.GetRelativePath`, which is unavailable in this Windows PowerShell runtime; that command failed after about 10 seconds. A follow-up recursive rewrite exceeded the command runner's 30-second wait and produced empty local link targets. The source move itself was unaffected. I restored the tracked documentation files touched by that attempt (the worktree was otherwise clean at task start), replaced it with a scoped link updater based on `Uri.MakeRelativeUri`, fixed the three new README parent links directly, and confirmed no blank Markdown links remain. The initial broad CMake patch also failed because one source-target context did not match; splitting it into the source-list and fixture-path changes applied the intended edits cleanly. One broad stale-path `rg` expression also had an unmatched group and failed immediately; the scoped link check and simpler path checks replaced it.

## Validation

- `build.bat rpc` - passed in 3 minutes 7.79 seconds. It compiled the production RPC target set with `BUILD_TESTING=OFF`; it did not compile or run test targets. Log: [`rpc-test-layout-compile.log`](../build/rpc-test-layout-compile.log).
- `cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=<VCPKG_ROOT>/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTING=ON -DRECODE_TEST_SNAPSHOT_MODE=VERIFY`, followed by `cmake --build build --target recode_runtime_rpc_tests --parallel` - passed in 3 minutes 31.27 seconds and completed 419 Ninja actions. It compiled the moved `unit/` and `integration/` modules and linked the RPC test executable. Log: [`rpc-tests-compile-only.log`](../build/rpc-tests-compile-only.log). The configured command did not invoke CTest or the executable.
- `git diff --check` - passed.
- Source inventory - 16 modules in `unit/`, 27 in `integration/`, 4 native sources in `fixtures/`, and no C++ sources left at the `tests/` root.
- Link scan - no missing links to moved RPC test sources. The broader scan also surfaced existing references to unavailable Ghidra/VS Code sources and generated report output outside this task.
- Tests run: zero, as requested. The compile log contains no CTest/test execution entries.

## Performance and Process Reflection

Total wall-clock duration was 14 minutes 56 seconds (22:58:49-23:13:45 UTC). Inventory, implementation, documentation, and review took approximately 8 minutes 17 seconds; the two compile-only builds took 6 minutes 39.06 seconds combined. Each build/configure flow ran once. The 3:07.79 `build.bat rpc` pass covered production targets; the 3:31.27 CMake flow compiled the test target. The Windows command runner caps each initial wait at 30 seconds, so both builds needed short continuation waits and log-tail checks. Roughly one minute was lost to the PowerShell link-rewrite failures and recovery. No agents, worktrees, or parallel-edit conflicts were involved. The wrapper currently couples enabling test targets with running CTest, so a future `--compile-tests-only` mode would make this user-requested validation more direct. No tests or unrelated full-project checks were run.

## Final Outcome

Completed: the RPC test directory is organized into unit, integration, and fixture subdirectories; CMake and live documentation references match the new paths; the RPC test executable compiled and linked successfully. Tests were intentionally not run. The only validation limitation is the wrapper's lack of a built-in compile-tests-without-CTest mode, so the test target was built directly through CMake after configuring the existing Ninja build with tests enabled.
