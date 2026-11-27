# Clean Rebuild and Analyzer Test Fixes

## Task Statement

Clean and rebuild the project in the `analyzer-oracle-min` worktree. Set `RECODE_DISABLE_PDB=1` in that worktree's root `.env` so project builds do not emit bulky PDB files. Fix all failing analyzer tests. Preserve step-by-step compatibility with Ghidra: test the same analyzer order, event triggers, decisions, and state transitions instead of weakening assertions to accept a different final result.

## Execution Timeline

- 2026-10-30 22:20:50 UTC — Started the clean rebuild and analyzer-test repair task in the requested worktree.
- 2026-10-30 23:10 UTC (approx.) — Ran `cmake --build build --target clean --config RelWithDebInfo` (0.965 s, 1,682 outputs cleaned), then `build.bat analyzer --test` (190.477 s, 863 Ninja steps); all 33 analyzer test executables passed after the focused fixture corrections.
- 2026-10-30 23:17 UTC — Inspected generated link commands and found 172 stale/recreated PDB files (18.43 GiB logical size): CMake removed `/DEBUG` but left `/INCREMENTAL`.
- 2026-10-30 23:19–23:25 UTC (approx.) — Updated PDB-free linker flags and CMake clean handling. A full `all` build then exposed a missing `AnalysisContext::take_references()` API called by the existing project adapter; added the move-only extraction API and documented its contract.
- 2026-10-30 23:25–23:31 UTC (approx.) — A full project build succeeded after the API addition. One analyzer test build intermittently failed with MSVC `C3474` while opening a BMI output; retrying with bounded parallelism passed all 33 suites.
- 2026-10-30 23:32–23:41 UTC (approx.) — Ran final CMake clean (9.078 s, 3,016 outputs cleaned; stale project PDBs removed while diagnostics and vcpkg outputs were preserved), a clean full build (`all`, 318.448 s, 1,582 steps), and a clean analyzer test build. The final analyzer run passed 33/33 tests in 78.417 s (CTest: 13.48 s).

## Implementation Details

- The worktree `.env` contains `RECODE_DISABLE_PDB=1`; CMake confirms `RECODE_DISABLE_PDB:BOOL=ON`.
- Root [CMakeLists.txt](../CMakeLists.txt) now strips both `/DEBUG` and `/INCREMENTAL` from MSVC linker flags when PDB generation is disabled. It also registers stale project PDB sidecars with CMake's clean target while excluding `vcpkg_installed`, `test-reports`, and `task_diagnostics`.
- Added rvalue-qualified `AnalysisContext::take_references()` in [analyzer_context.cppm](../services/analyzers/shared/src/analyzer_context.cppm). It transfers the completed reference vector in its original insertion/event order to the existing publication layer; it does not affect analyzer execution or reference discovery. Its consumed-context contract is documented in [the shared analyzer README](../services/analyzers/shared/README.md).
- Corrected analyzer fixtures to exercise their actual Ghidra-compatible triggers and outcomes:
  - [Constant Propagation tests](../services/analyzers/constant_propagation/tests/constant_propagation_tests.cppm) check that the late event dispatch does not create a new computed-call reference.
  - [Function Start Search tests](../services/analyzers/function_start_search/tests/function_start_search_tests.cppm) isolate the selected analyzer family and verify positive and negative candidate decisions.
  - [Function ID tests](../services/analyzers/function_id/tests/function_id_analyzer_tests.cppm) cover the `functionModifierChanged` callback that schedules Call-Fixup Change analysis.
  - [Disassemble Entry Points tests](../services/analyzers/disassemble_entry_points/tests/disassemble_entry_points_tests.cppm) use the real `memory_added` trigger and check entry-code-map and branch-queue results.

## Problems and Resolutions

- The initial analyzer suite had failures in Disassemble Entry Points, Function Start Search, and Function ID. Their fixtures supplied an unrelated event, enabled unrelated analyzer side effects, or omitted Ghidra's function-modifier reentry. The tests were corrected to model the original trigger paths; their behavioral assertions were not loosened.
- PDB disabling initially appeared enabled in `.env` and CMake cache, but generated link commands still had `/INCREMENTAL`. Removing that flag fixed generation, and adding PDB sidecars to the CMake clean manifest removed stale project PDBs without deleting diagnostic records or vcpkg artifacts.
- The clean full build first failed because `legacy_analysis_adapter.cppm` called `take_references()` but `AnalysisContext` did not expose it. The move-only accessor fixed this API mismatch without changing analysis behavior; the final clean full build passed.
- MSVC twice emitted `C3474: could not open output file` for a C++ module BMI during parallel analyzer-test builds. The named BMI compiled individually in 0.324 s; a subsequent analyzer build with four jobs passed. The failure did not reproduce in the final test run, but its intermittent filesystem/compiler cause was not proven.

## Validation

- `.env` — verified `RECODE_DISABLE_PDB=1`; `build/CMakeCache.txt` — verified `RECODE_DISABLE_PDB:BOOL=ON`.
- `cmake --build build --target clean --config RelWithDebInfo` — final run passed in 9.078 s and cleaned 3,016 build outputs. It removed project PDB sidecars and preserved `build/task_diagnostics` and `build/test-reports`; 36 vcpkg-owned PDBs (0.53 GiB) remained.
- `build.bat all` with `CMAKE_BUILD_PARALLEL_LEVEL=8` — passed from clean state in 318.448 s; all 1,582 Ninja steps completed.
- `build.bat analyzer --test` with `CMAKE_BUILD_PARALLEL_LEVEL=4` — final run passed in 78.417 s; all 33/33 registered analyzer test executables passed, with CTest reporting 13.48 s total.
- The final analyzer test run created or updated zero PDB files; the PDB count remained 36, all under `vcpkg_installed`.
- `git diff --check` — passed; Git only reported existing LF/CRLF normalization warnings.
- Logs: [full build](../build/task_diagnostics/final_full_build.log), [final analyzer tests](../build/task_diagnostics/analyzer_tests_clean_final_retry.log), [intermittent BMI failure](../build/task_diagnostics/analyzer_tests_clean_final.log), and [serial BMI retry](../build/task_diagnostics/bmi_serial_retry.log).
- The full backend test suite was not run. The request was to verify all analyzer tests; the full project was rebuilt, and the focused analyzer CTest suite was run after that clean build.

## Performance and Process Reflection

- Wall-clock time from the recorded start through final validation was approximately 80 minutes 44 seconds.
- Final clean took 9.078 s; final full build took 318.448 s; the final analyzer build/test took 78.417 s, including 13.48 s of CTest execution. Earlier validation also included a 190.477 s clean analyzer build, a 145.092 s incremental full-build retry, analyzer retries of 69.193 s and 94.182 s, and two BMI-output failures of 83.576 s and 69.193 s respectively; exact command durations are recorded in the diagnostic logs where available.
- The task included three CMake clean runs (0.965 s, 8.113 s, and 9.078 s), multiple analyzer-suite runs, two full-build retries before the final from-clean run, and one individual BMI compile (0.324 s). Repeated builds were needed to validate the PDB flag correction, resolve the API compile error, and verify behavior after the final clean.
- Exact active editing versus investigation time was not measured in the earlier portion of the session. The measured build/clean/test commands account for roughly 19 minutes; the remaining elapsed time includes diagnosis, source/test inspection, edits, and gaps between tool calls, and cannot be divided reliably from the available records.
- The first attempt at a final clean analyzer run failed on a BMI output at default parallelism; a later run also hit a different BMI once at four jobs. Retrying the individual BMI serially and rerunning the suite with four jobs succeeded. No parallel agents or worktree conflicts occurred.
- For future clean rebuild tasks, verify effective CMake link and module-output commands immediately after configuration, then run the narrow relevant suite before the full build. Preserve full build logs from the first failure so its diagnostic is available without a second broad rebuild.

## Final Outcome

- Completed the clean full project build and all analyzer tests; all 33 analyzer suites pass.
- Analyzer tests continue to assert Ghidra-compatible events, scheduling, and candidate outcomes rather than accepting mismatched behavior.
- `RECODE_DISABLE_PDB=1` is set. Project PDB outputs were removed during clean and none were generated or updated by the final analyzer run; only vcpkg's 36 package PDBs remain.
- No full backend runtime-test suite or commit was requested or performed.
- The intermittent MSVC BMI output error did not reproduce on final validation; its underlying transient cause remains unconfirmed.
