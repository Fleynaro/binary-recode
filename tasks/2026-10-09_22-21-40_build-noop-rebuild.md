# Build Wrapper No-op Rebuild Optimization

## Task Statement

Update the module build workflow so that rerunning `build.bat` for an already-built module checks for relevant changes and does no compilation or linking when the module is up to date. Preserve normal incremental builds when source or build configuration inputs change, and establish whether the existing CMake/Ninja workflow can safely support this behavior.

## Execution Timeline

- 2026-10-09 22:21:40 UTC — Started by inspecting the root `build.bat`, module targets, and the current Ninja/CMake graph.
- Reproduced two consecutive `build.bat decompiler` runs. The repeat did no C++ compile or link, but still reran the explicit CMake/vcpkg configure step.
- Added a cache match check and moved its comparison logic into a PowerShell helper. The wrapper now skips explicit configuration when its settings match and relies on Ninja to notice source and CMake input changes.
- Validated an unchanged build, a changed source file, a changed `CMakeLists.txt` timestamp, and configuration mismatch handling. Restored the temporary file timestamps after those checks.
- 2026-10-09 22:28:41 UTC — Completed final no-op build and diff checks. Total elapsed wall time: 7 minutes 1 second.

## Implementation Details

- Updated [build.bat](../build.bat) to reuse an existing Ninja build graph when the source directory, generator, vcpkg toolchain and triplet, build type, test setting, and profiling setting match the wrapper's current configuration. A profile-enabled build also compares its mode and filters. Missing or mismatched cache values fall back to the existing CMake configure command.
- Added [cmake_build_cache_matches.ps1](../scripts/cmake_build_cache_matches.ps1) to parse `CMakeCache.txt` and make the cache decision. Ninja still runs on each invocation; it handles ordinary dependency checks and automatically reruns CMake when tracked project inputs change.
- No new environment variables or project dependencies were introduced. The helper documents that its expected cache properties must stay synchronized with the `-D` arguments in `build.bat`.

## Problems and Resolutions

- The first inspection attempted to read `services/hello/build.bat` and `services/decompiler/build.bat`; those paths do not exist in this checkout. The module modes are defined in the root `build.bat`; inspection continued using that file and the existing analyzer wrapper.
- The first post-change implementation put the PowerShell comparison inline in `build.bat`. It worked, but was hard to read, so the logic was moved to a documented `.ps1` helper.
- The CMake-input validation set `CMakeLists.txt`'s timestamp 10 seconds into the future. Since CMake configuration took longer than that interval, Ninja saw the file as newer again and performed a second configure pass. The build succeeded, the original timestamp was restored, and a subsequent no-op run completed normally. This was a validation setup artifact, not a build failure.
- One final inspection command allowed PowerShell to expand `$key` inside an `rg` pattern, producing an overly broad, truncated search result. It made no changes; a scoped inspection and `git diff --check` were rerun successfully.
- `apply_patch` initially changed `build.bat` line endings to LF. They were restored to CRLF before final validation.

## Validation

- Baseline `build.bat decompiler` runs, before the optimization: first run passed in 8.088 seconds and generated C++ module dependencies plus linked the CLI; the second passed in 5.261 seconds with no compile or link, but repeated CMake/vcpkg configuration (about 3.3 seconds).
- After the optimization, an unchanged `build.bat decompiler` run passed in 1.657 seconds and printed `ninja: no work to do.` It skipped explicit CMake configuration. An earlier smoke run against the same logic before extracting the helper took 1.798 seconds.
- The cache helper returned exit code 0 for the current `RelWithDebInfo` settings and exit code 1 when `BUILD_CONFIG` was changed to `Debug`, confirming the mismatch path.
- Changed-input check: temporarily advanced `services/hello/src/hello.cppm`'s timestamp and ran `build.bat hello` (1.880 seconds). Ninja scanned and recompiled the module and relinked `hello_service.lib`; the original timestamp was restored.
- CMake-input check: temporarily advanced `CMakeLists.txt`'s timestamp and ran `build.bat hello` (13.316 seconds). The wrapper reused the cache and Ninja printed `Re-running CMake`; the build passed. The timestamp was restored. The extra configure pass is described above.
- Final unchanged `build.bat hello` and `build.bat decompiler` runs passed in 2.064 and 1.681 seconds. The latter printed `ninja: no work to do.` A post-comment-edit run also passed in 1.908 seconds while Ninja refreshed dyndep files, without compiling or linking.
- `git diff --check` passed. No GoogleTest or CTest suite was added or run; focused build commands exercised the wrapper and dependency behavior. No output logs were saved separately; results are from the command transcripts.
- Total `build.bat` invocations: 9 (two baseline, one initial implementation smoke run, and six final implementation checks). The cache helper was directly checked twice (matching and mismatching configuration).

## Performance and Process Reflection

- Total wall-clock duration was 7m01s, measured from the task start and finish UTC timestamps.
- Estimated effort: about 3m10s investigating, 1m55s editing and reviewing, and 1m56s in build/validation commands. These subdivisions are estimates: shell calls expose their durations, but reading and editing time was not separately timed. The nine `build.bat` runs took 37.7 seconds total by their in-command stopwatches; remaining command time was helper checks and inspection. No asynchronous polling or external waits were used.
- The no-op repeat dropped from 5.261s to 1.681s in the measured decompiler comparison, saving about 3.6s (roughly 68%). Remaining 1.7–2.1s startup includes the Visual Studio environment setup and Ninja's up-to-date check.
- The only prolonged validation was the 13.316s CMake-input check, where the deliberately future timestamp caused Ninja to configure twice. A shorter timestamp offset would avoid that extra pass in future checks.
- Validation stayed focused on `decompiler` and `hello`; a full build and unrelated tests were intentionally skipped. There were no parallel-agent or worktree conflicts.

## Final Outcome

Repeated module builds now skip CMake/vcpkg reconfiguration when the wrapper's cached settings match, and Ninja reports no work when targets are current. Source changes still trigger compilation, and CMake input changes trigger automatic graph regeneration. Existing options such as `--clean`, `--config`, `--test`, and `--profile` still request the appropriate configuration when their cache settings differ. Toolchain changes outside the wrapper-checked paths continue to follow the repository's existing guidance to use `--clean` when a clean rebuild is required.
