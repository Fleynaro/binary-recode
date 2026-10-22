# Disable PDB Generation

## Task Statement

Add an environment variable that disables PDB generation and can be read from the repository root .env file. Enable that setting for the build, clean the build directory, regenerate the RPC build with build.bat rpc, and compare free disk space before and after. The user clarified that the PDB-disable setting should be active during the build. The phrase “freed memory” is interpreted as free disk space because the request concerns large PDB files and cleaning the build directory.

## Execution Timeline

- 2026-10-22 22:00:27 UTC — Started implementation and created this report.
- 2026-10-22 22:02 UTC — Inspected the CMake debug-information abstraction, environment table, explicit PDB-producing targets, and build-cache reuse behavior.
- 2026-10-22 22:05:38 UTC — Recorded the pre-clean disk sample: build was 30.24 GiB and C: had 11.07 GiB free.
- 2026-10-22 22:07–22:09 UTC — Ran build.bat rpc --clean with process environment RECODE_DISABLE_PDB=1; the RPC build completed successfully.
- 2026-10-22 22:09 UTC — Confirmed the remaining PDB files were all under build/vcpkg_installed, then recorded the first post-build storage sample.
- 2026-10-22 22:10 UTC — Added RECODE_DISABLE_PDB=1 to the local root .env, removed the process variable, and ran build.bat rpc again to verify .env resolution and CMake regeneration. It completed successfully.
- 2026-10-22 22:11:42 UTC — Recorded final disk usage and verified there were no project-output PDBs or PDB/debug-info flags in generated target commands.

## Implementation Details

- [CMakeLists.txt](../CMakeLists.txt) resolves RECODE_DISABLE_PDB from the process environment first, then the root .env file, with values 1/true/yes/on or 0/false/no/off. It defaults to off and rejects invalid or duplicate .env assignments with a clear error. When enabled for MSVC, it suppresses the CMake compiler debug-information format and removes linker /DEBUG flags while retaining the optimized RelWithDebInfo configuration.
- [cmake_build_cache_matches.ps1](../scripts/cmake_build_cache_matches.ps1) resolves the same setting before reusing Ninja state. Changing the process value or root .env value therefore triggers configuration instead of silently keeping an old PDB-enabled graph.
- [RPC test CMake](../runtime/rpc/tests/CMakeLists.txt) and [patch snapshot test CMake](../sdk/patch/runtime_patch_test_targets.cmake) now omit their explicit /Zi and /DEBUG:FULL flags when PDB generation is disabled. PDB-dependent debugger tests need symbol files and should run with this switch off.
- [AGENTS.md](../AGENTS.md) documents the switch. The ignored local root .env now contains RECODE_DISABLE_PDB=1 so future builds use the setting by default in this checkout.
- The CMake cache after both builds records RECODE_DISABLE_PDB=ON and CMAKE_BUILD_TYPE=RelWithDebInfo. Generated build.ninja has no /Zi, /Z7, or /DEBUG flags for project targets.

## Problems and Resolutions

- The root .env initially had no RECODE_DISABLE_PDB entry. The first clean build enabled the process variable explicitly as requested. I then added the setting to the local .env and ran an incremental RPC build with the process variable removed; CMake reported that it read the setting from root .env.
- vcpkg restores PDB sidecars for installed third-party packages regardless of this project's CMake setting. The final tree therefore contains 36 dependency PDBs (542.69 MiB), all under build/vcpkg_installed; no PDBs remain in project build output.
- No build failures occurred. MSVC emitted non-fatal C4251 warnings during compilation.
- Git reports that the modified PowerShell helper's LF line endings will be converted to CRLF on a future checkout operation. git diff --check found no whitespace errors.

## Validation

- git diff --check — passed.
- PowerShell parser inspection of scripts/cmake_build_cache_matches.ps1 — no syntax errors.
- Primary requested build: RECODE_DISABLE_PDB=1 build.bat rpc --clean — succeeded, all 1,187 Ninja steps completed. Duration measured across command waits: 142.4 seconds.
- .env-path verification: process RECODE_DISABLE_PDB removed; build.bat rpc — succeeded, CMake printed “MSVC PDB generation disabled by RECODE_DISABLE_PDB (root .env)”. CMake reconfigured and completed 175 Ninja steps. Duration measured across command waits: 46.4 seconds.
- Final CMakeCache checks: RECODE_DISABLE_PDB:BOOL=ON, CMAKE_BUILD_TYPE:STRING=RelWithDebInfo, BUILD_TESTING:BOOL=0.
- Generated Ninja flags search found no /Zi, /Z7, or /DEBUG options for project targets.
- Final PDB inventory: 36 files totaling 569,049,088 bytes (542.69 MiB), all under build/vcpkg_installed; zero PDB files outside that dependency directory.
- Storage comparison:
  - Before cleanup, 2026-10-22 22:05:38 UTC: C: free 11,886,252,032 bytes (11.07 GiB); build contained 8,921 files totaling 32,470,572,139 bytes (30.24 GiB).
  - After final build, 2026-10-22 22:11:42 UTC: C: free 43,095,056,384 bytes (40.14 GiB); build contained 4,589 files totaling 3,649,432,817 bytes (3.40 GiB).
  - Observed free-space increase: 31,208,804,352 bytes (29.07 GiB). Build-tree size decreased by 28,821,139,322 bytes (26.84 GiB). Free-space measurements can also reflect unrelated disk activity.
- No tests were run; the requested RPC build had BUILD_TESTING=0.

## Performance and Process Reflection

- Total wall-clock duration: 11 minutes 23 seconds, from 22:00:27 to 22:11:50 UTC.
- Investigation, implementation, review, and reporting took approximately 8 minutes 14 seconds. Build and wait time totaled approximately 3 minutes 9 seconds: 2 minutes 22.4 seconds for the clean build and 46.4 seconds for the .env verification build.
- The clean build restored 17 vcpkg packages from local archives in about 3.5 seconds; compilation and linking were the main cost.
- Running a second focused RPC build verified .env parsing and cache invalidation. It rebuilt 175 steps after CMake regenerated the Ninja graph; this was necessary to validate the requested .env path.
- No parallel agents or worktrees were used. The build directory was verified as a non-reparse-point path inside the workspace before the authorized clean.
- For a similar task, a short cache-matcher parser check before the clean build and recording the storage sample immediately before deletion keep the workflow auditable.

## Final Outcome

- Implemented RECODE_DISABLE_PDB with process environment precedence and root .env support, and enabled it in this checkout's .env.
- Cleaned the build directory and rebuilt the RPC target successfully in RelWithDebInfo with PDB generation disabled for project targets.
- Free space on C: increased by 29.07 GiB; build size decreased by 26.84 GiB.
- Third-party vcpkg package PDBs remain in the dependency installation tree and total 542.69 MiB. PDB-dependent debugger tests require RECODE_DISABLE_PDB to be off.
