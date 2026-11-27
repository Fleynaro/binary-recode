# Non-Returning Analyzer Oracle Alignment

## Task Statement

Refactor the monolithic `non_returning_functions` implementation in the `analyzer-oracle-min` worktree into the two distinct analyzers represented by `non_returning_functions_known` and `non_returning_functions_discovered`. Study the corresponding original Ghidra Java implementations and preserve their separate responsibilities and configuration. The supplied Ghidra Analysis Options screenshot shows both analyzers enabled, a Function Non-return Threshold of `3`, and Repair Flow Damage enabled.

Remove old analyzer phase-cache files and keep phase caching disabled for every run in this task. Compare the new analyzers against the matched profile containing `create_address_tables`, `disassemble_entry_points`, `function_start_search`, `reference`, `subroutine_references`, `non_returning_functions_known`, and `non_returning_functions_discovered`. Inspect differential reports, make evidence-based hypotheses, and add small focused fixture tests before behavior fixes. Run a GTA5 comparison only if a fixture demonstrates a mismatch. The objective is zero differential mismatches for this profile while retaining the cache implementation in the repository but not using it.

## Execution Timeline

- 2026-10-21 11:15:01 UTC - Started in branch `re/analyzer-oracle-min` at `8469f4a2`; created this execution report. Two pre-existing untracked Python `__pycache__` directories were observed and left untouched.
- 2026-10-21 11:16 UTC - Found three old phase-cache files totaling 6,949,919,038 bytes (about 6.47 GiB). Both a recursive cleanup attempt and an explicit-path cleanup attempt were rejected by the execution policy before deletion. No cache files were removed. The cache is opt-in, so all native test and CLI runs explicitly set `RECODE_ANALYZER_PHASE_CACHE=0`; both native summaries confirm `enabled: false`.
- 2026-10-21 11:17 UTC - Reviewed Ghidra's `NoReturnFunctionAnalyzer.java`, `FindNoReturnFunctionsAnalyzer.java`, `NonReturningFunctionNames.java`, `ClearFlowAndRepairCmd.java`, and the `RefType`, `FlowType`, and `SimpleBlockModel` contracts. Confirmed separate priorities and the screenshot's defaults: known-name analysis at priority 97; discovered analysis at priority 302 with threshold 3, bookmarks on, and flow-damage repair on.
- 2026-10-21 11:18-11:28 UTC (estimated) - Split the former C++ module and tests, added shared mechanics under the analyzer shared module, moved registrations/build modes/configuration to the two named analyzers, documented the partial Java port, and added the exact seven-analyzer profile.
- 2026-10-21 11:29 UTC - The Known focused CTest log recorded 3/3 tests passing. The first `cmd /c` clean-build invocation exited 1 after 17.29 seconds without diagnostic output; direct PowerShell invocation of the repository wrapper proceeded. Its exact total duration could not be recovered after the process session expired.
- 2026-10-21 11:30 UTC - The first Discovered CTest run took 14.31 seconds and failed 1 of 22 tests because it asserted a fixture-global reference count. Changed the test to locate the specific call edge and check its override. A first recompilation then failed after 4.47 seconds because the test referenced a private helper; replaced that predicate with the exact expected reference kind. The next focused run passed all 22 tests in 11.56 seconds (0.70 seconds in GoogleTest).
- 2026-10-21 11:31 UTC - `build.bat analyzer_global_integration --test` passed after 26.51 seconds; the integration test itself took 10.90 seconds.
- 2026-10-21 11:32 UTC - Generated Ghidra `functions.json` for the Discovered fixture using the exact seven-analyzer selection. An optional Java differential-trace attempt failed after 10.70 seconds because the installed Ghidra runtime's `AnalyzerTelemetry` lacks `configureDifferentialTrace`; reran without that optional trace and generated the oracle successfully in 13.38 seconds. Generated the Known fixture oracle successfully in 11.56 seconds.
- 2026-10-21 11:35-11:37 UTC - Initial CLI build/run attempts failed before analysis because Ninja scheduled CLI module compilation without a direct dependency on the imported `ReCode::Core` IFCs (35.14 seconds, then 7.96 seconds). Added the direct target dependency. The next no-cache build and Discovered CLI run succeeded in 60.90 seconds, including a CMake/vcpkg reconfigure and build; analysis measured 193 ms. The Known CLI comparison then completed in 1.07 seconds.
- 2026-10-21 11:37 UTC - Inspected the differential indexes, oracle summaries, configuration/schema JSON, and final source diff. The two fixture comparisons report zero function, body-range, and no-return mismatches.
- 2026-10-21 11:39 UTC - Updated the execution report with final validation and limitations, then completed the analyzer-parity goal.

## Implementation Details

- Removed the old `services/analyzers/non_returning_functions` source module, test module, CMake target, and build selector. `analyzer_builtin.cpp` now imports and registers `DiscoveredNoReturnFunctionsAnalyzer` and `KnownNoReturnFunctionsAnalyzer` from their own modules.
- Added the production [Known module](../services/analyzers/non_returning_functions_known/src/non_returning_functions_known.cppm) and [Discovered module](../services/analyzers/non_returning_functions_discovered/src/non_returning_functions_discovered.cppm). Catalog matching and early symbol marking remain in Known; evidence inference, reconciliation, and caller-flow updates remain in Discovered.
- Moved common reference/body indexes and name-catalog mechanics into [non_returning_support.cppm](../services/analyzers/shared/src/non_returning_support.cppm). The catalog loader now checks `GHIDRA_SOURCE_DIR` before its repository-relative fallback.
- Split the old test module into [Known tests](../services/analyzers/non_returning_functions_known/tests/non_returning_functions_known_tests.cppm) and [Discovered tests](../services/analyzers/non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm), preserving the existing cases. Corrected the long-walk regression to assert against the intended call edge rather than the total references imported from its PE fixture.
- Updated CMake, root/module build selectors, builtin registration, analyzer profiles/schema, and relevant architecture/review documentation. Added `non_returning_pair.json` with exactly the five requested foundation analyzers plus Known and Discovered; its no-return threshold is 3, bookmarks are enabled, and evidence scanning is serial.
- Added an explicit `ReCode::Core` link to the opt-in CLI target because the CLI's configuration module imports core model modules directly. This makes the provider dependency visible to CMake/Ninja's C++ module graph.
- Added module READMEs and `GHIDRA_PORT.md` files documenting the Java behavior and remaining differences. In particular, Ghidra's enabled `Repair Flow Damage` command is not fully implemented in the native context. The fixture runs did not exercise a case where this option changes the final functions or body ranges.

## Problems and Resolutions

- **Cache cleanup blocked:** execution policy rejected both deletion commands before they ran. The files remain on disk. Runtime use was prevented by explicitly setting `RECODE_ANALYZER_PHASE_CACHE=0`; the generated summaries show the cache disabled. Cleanup remains unresolved.
- **Test assumption was too broad:** the Discovered long-walk test expected exactly one reference although its real PE fixture already contained other references. The test now locates the exact `(call, target, unconditional_call)` row and checks its `CALL_RETURN` override.
- **Test helper was not exported:** the first assertion revision used `is_call_reference`, which was not visible to the test module. Using the explicit `ReferenceKind::unconditional_call` fixed compilation and retained the intended assertion.
- **Installed Ghidra trace API mismatch:** the installed runtime did not contain the custom `AnalyzerTelemetry.configureDifferentialTrace` method used by the optional trace path. The standard Ghidra run without trace export still generated the function oracle and summary; therefore the reports correctly say that a Ghidra trace was not supplied.
- **CLI module dependency was implicit:** initial CLI builds failed to find `recode.core` while compiling its configuration module. Linking `ReCode::Core` directly fixed the target dependency graph and the subsequent CLI build completed.
- **Flow-repair parity remains incomplete:** native repairs selected call overrides and rebuilds caller bodies but does not implement Ghidra's full `ClearFlowAndRepairCmd` clearing/re-disassembly behavior or expose its independent option. The exact fixture outputs matched, but this remains a full-binary risk and is explicitly documented rather than claimed equivalent.

## Validation

- `build.bat non_returning_functions_known --test` - Known tests passed: 3/3 (individual tests 121 ms; CTest 0.21 s). A prior `cmd /c ... --clean --test` attempt exited 1 in 17.29 s with no output.
- `build.bat non_returning_functions_discovered --test` - first run failed 1/22 on the over-broad reference-count assertion (CTest command total 14.31 s; test executable 0.44 s). After the assertion fix and helper visibility correction, final run passed 22/22 (CTest total 11.56 s; test executable 0.70 s).
- `build.bat analyzer_global_integration --test` - passed 1/1 in 26.51 s total; test execution took 10.90 s. This compiled the updated integration-test imports against both split modules.
- Ghidra oracle generation, through the required `scripts/run_ghidra_python.bat` wrapper, used the exact analyzer list `Create Address Tables,Disassemble Entry Points,Function Start Search,Reference,Subroutine References,Non-Returning Functions - Known,Non-Returning Functions - Discovered`, with `--max-functions 0 --skip-function-reports`:
  - Discovered fixture: 11 local functions, successful oracle generation in 13.38 s; Ghidra analysis call took 0.16 s.
  - Known fixture: 4 local functions, successful oracle generation in 11.56 s; Ghidra analysis call took 0.15 s.
  - The optional trace-enabled command failed in 10.70 s due to the installed runtime API mismatch described above.
- Native CLI, with `RECODE_ANALYZER_PHASE_CACHE=0`, the new profile, explicit matching `functions.json`, `--allowed-errors 0 --no-time-limit --no-telemetry`:
  - Discovered fixture: CLI comparison completed; 11 expected and 11 exact functions, 0 body mismatch, 0 no-return mismatch, 0 missing/pending functions, and 0 detected oracle errors. Analysis took 193 ms; build plus invocation took 60.90 s. `analyzer_phase_cache.enabled` is `false`.
  - Known fixture: 4 expected and 4 exact functions, 0 body mismatch, 0 no-return mismatch, 0 missing/pending functions, and 0 detected oracle errors. CLI run took 1.07 s. `analyzer_phase_cache.enabled` is `false`.
- The Known oracle marks `abort` and `_abort`; the Discovered oracle marks `discovered_target`. All three observations agree with native output through the CLI's live oracle checks.
- `git diff --check` passed. The profile and schema parsed as JSON, the profile selected seven analyzers, and `rg` found no active source/documentation references to the removed monolithic module. A line-ending warning on the shared README did not affect validation.
- GTA5 comparison and the full backend suite were not run: neither small fixture produced a mismatch, so the user's fixture-first escalation rule did not call for a large run. No full-project build or unrelated test suite was run.

## Performance and Process Reflection

- Total wall-clock task duration through the final report update was approximately 24 minutes 3 seconds (11:15:01-11:39:04 UTC).
- Estimated active time: about 7 minutes studying source/configuration and locating cache artifacts, 8 minutes splitting code/tests and updating build/docs, and 4 minutes on builds/oracle/CLI runs. The remaining time was command startup, output inspection, and report/diff review. These categories are approximate because commands ran through a Windows batch/CMake wrapper.
- Focused checks were used throughout. The module tests took under one second of actual GoogleTest execution each. The single integration test took 10.90 seconds. No full backend or full analyzer suite was run.
- Repeated work was caused by two distinct setup issues: a shell invocation that exited without diagnostics, and missing direct module dependency metadata for the CLI target. The later direct dependency correction required a 60.90-second configure/build/run. The optional Ghidra trace was also attempted once and retried without that unsupported trace feature.
- There were no parallel-agent or worktree conflicts. Cache deletion attempts were blocked immediately by policy; the exact elapsed time was not reported by the command runner.
- A similar task would be faster if the CLI target declared all directly imported module-provider targets initially and the Ghidra trace script checked the installed `AnalyzerTelemetry` API before enabling that optional path. The test fix was narrow and avoided changing analyzer behavior.

## Final Outcome

The monolithic analyzer directory has been removed from the tracked project tree and its work is now separated into Known, Discovered, and shared support modules. The requested seven-analyzer profile is defined and the Known and Discovered fixture comparisons both report zero function/body/no-return mismatches. Focused module tests and the directly dependent integration test pass, with analyzer phase caching disabled.

The old cache files could not be deleted because the execution policy rejected both cleanup attempts; they remain on disk but were not used. The matched checks cover the small Known and Discovered fixture executables, not GTA5. The native `Repair Flow Damage` behavior remains a documented parity gap that those fixtures did not expose. No commit was requested or created.
