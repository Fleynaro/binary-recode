# Execution Report: Restore PDB Names in Real Ready Analysis

## Task Statement

Enable `services/analyzers/pdb_universal` in the frontend `dev:extension:real:ready` workflow so analyzed functions and global variables in `services/analyzers/tests/data/test_analyzers_integration.cpp` receive their source names instead of generated names such as `FUN_1400012B0` and `DAT_14000302c`. If the analyzer is already enabled, identify why the names are not being applied, including whether the fixture needs a PDB, whether the PDB parser is failing, or whether another stage is responsible. Add a focused test in `runtime/rpc/tests/backend_service_integration_tests.cppm` proving that source names resolve to addresses, with a function example such as `my_bubble_sort` to `0x140001452` and an equivalent global-variable assertion. Limit restoration to functions and global variables; do not restore parameters, structures, or other data types. Run only focused tests, not the full test suite.

## Execution Timeline

- **2026-10-07 20:46:34 UTC:** Started investigation and created this report before implementation.
- Inspected the frontend ready launcher, backend default analysis profile, fixture files, PDB analyzer, and RPC test setup. The ready project uses the complete default profile and the PE has a neighboring PDB.
- Inspected the PE and PDB with LLVM tools. The fixture PDB GUID and age match the PE. `update_entity` is at RVA `0x12B0`; `engine_state` is at RVA `0x302C`. The example `my_bubble_sort` is not present in the checked-in C++ source, so the test uses names that actually exist in the fixture.
- Added automatic sibling-PDB selection for the complete/default profile, names-only application, durable global-symbol promotion, RPC fixture copying, and focused assertions.
- The first parser/application checks exposed that the global DBI symbol stream was being read at the wrong offset. Fixed the stream boundary and reran the PDB analyzer tests.
- A focused RPC attempt first exposed a mistaken expected analyzer count, then an address-string case mismatch. Corrected each and reran the focused RPC test.
- **2026-10-07 21:07 UTC:** The final focused PDB and RPC checks passed; reviewed the diff and updated this report.

## Implementation Details

- The ready-mode frontend project descriptor selects complete analysis. In [`legacy_analysis_adapter.cppm`](../runtime/project/analysis/legacy_analysis_adapter.cppm), the complete/default profile previously forced both PDB providers off and cleared the PDB path. It now checks for a sibling `.pdb`, enables PDB Universal when present, and records the decision in telemetry. Explicit analyzer profiles retain their configured PDB settings.
- PDB function names already entered legacy function state, but global PDB symbols were not promoted beyond the temporary analysis context. The adapter now emits durable symbol events for PDB global data names so RPC search can resolve them after project commit.
- The DBI global `SymRecordStream` is an unprefixed sequence of CodeView records. [`pdb_universal.cppm`](../services/analyzers/pdb_universal/src/pdb_universal.cppm) now parses it from byte zero; the previous four-byte skip hid initial global records. The applicator now publishes function/global names only. It no longer applies PDB types, signatures, parameters, data objects, or inferred storage.
- [`pdb_universal_tests.cppm`](../services/analyzers/pdb_universal/tests/pdb_universal_tests.cppm) covers parsing and application of a global name and verifies that function parameters and PDB types remain absent.
- [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) creates a ready-mode project and verifies `update_entity` -> `0x1400012B0`, `engine_state` -> `0x14000302C`, plus PDB-only function/global names. [`runtime/rpc/tests/CMakeLists.txt`](../runtime/rpc/tests/CMakeLists.txt) copies the paired PDB next to the executable fixture.
- Updated the analyzer catalog text, [`services/analyzers/pdb_universal/README.md`](../services/analyzers/pdb_universal/README.md), [`GHIDRA_PORT.md`](../services/analyzers/pdb_universal/GHIDRA_PORT.md), [`runtime/rpc/tests/README.md`](../runtime/rpc/tests/README.md), and [`docs/ARCHITECTURE.md`](../docs/ARCHITECTURE.md) to describe the names-only contract.

## Problems and Resolutions

- **PDB names were disabled in the ready profile.** `configure_complete_legacy_profile` set `pdb_universal=false` and cleared the path. The profile now enables the analyzer from an adjacent PDB when available.
- **The first global records were skipped by the parser.** The DBI global symbol stream does not have the four-byte module-stream signature prefix. Removing the incorrect skip exposed records such as `S_GDATA32` and `S_LDATA32`.
- **Global names disappeared after analysis.** They existed only in the temporary legacy context. Promoting them through symbol events makes them visible to project and RPC searches.
- **The first RPC check expected 35 analyzers, but the scheduler reported 34.** There are 34 registered built-ins, all scheduled on memory events even when an optional analyzer is a no-op. The expected count was kept at 34 when PDB Universal is enabled.
- **The first RPC compilation failed with MSVC `C2230` while a referenced core module BMI was being built concurrently.** A subsequent build completed successfully; the failed attempt was a module-build scheduling/tooling issue, not a source error in the PDB changes.
- **One focused RPC assertion differed only by hex-string casing.** The service returns uppercase hexadecimal digits; the expected address was corrected to `0x140001C60` for the PDB-only control assertion.
- **The initial selected PDB tests failed before the parser fix.** The first applicator test could not find `pdb_universal_global`; a parser-level test then confirmed the global record was absent. After the stream fix, the PDB suite passed.

## Validation

- `llvm-pdbutil dump --gsi-records services/analyzers/tests/data/test_analyzers_integration.pdb` and `llvm-readobj --coff-exports services/analyzers/tests/data/test_analyzers_integration.exe` confirmed the fixture records `update_entity` at RVA `0x12B0` and `engine_state` at RVA `0x302C`. The PE/PDB GUID and age also matched: `{8757A407-B3DE-F1B4-0713-F297ABBC0C2E}`, age `20`.
- `.\build.bat pdb_universal --test --gtest_filter=PdbUniversal.AppliesRecordsToAnalysisContext` — failed once in about **26.2 s** because the parser skipped the global symbol stream prefix.
- `.\build.bat pdb_universal --test --gtest_filter=PdbUniversal.ParsesSupportedMsfCodeViewRecords` — failed once in about **11.5 s**, confirming the global record was missing at parser level.
- `.\build.bat pdb_universal --test --gtest_filter=PdbUniversal.*` — passed after the parser fix in about **12.16 s**; rerun after adding the test module-purpose and contract comments and passed again in **11.36 s**. The PDB test target contains three focused cases.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames` — run **five times**. Run 1 failed after about **46.9 s** with the MSVC module BMI error. Run 2 reached the test and failed on the incorrect expected count of 35. Run 3 failed only on address-string casing. Run 4 passed the initial PDB-only RPC assertions. Run 5 passed after adding the exact reported address/name pairs.
- `.\build.bat rpc` — compile-only RPC build passed in **76.28 s** after the analyzer-count correction.
- The fifth RPC wrapper run passed in **80.12 s** overall; the matching RPC test case passed in **23.525 s**. RPC mode selected three CTest executables; only the requested RPC case matched, while the two patch-SDK executables ran zero cases under the same GoogleTest filter. No full test suite was run.
- `git diff --check` — run four times and passed each time. Git emitted only its existing LF-to-CRLF working-copy warning for `runtime/rpc/tests/README.md`.
- No formatter or static-analysis command was run, in accordance with the repository instructions. No `all` build or full CTest suite was run, as requested.

## Performance and Process Reflection

- **Wall-clock duration:** approximately 22 minutes from **2026-10-07 20:46:34 UTC** through the final validation/report update; this includes investigation, edits, builds, tests, and tool waits.
- **Measured build/test command time:** at least 7 minutes 5 seconds across focused PDB/RPC validation attempts with retained wrapper durations, plus the second RPC attempt's 25.74-second CTest run (its total wrapper duration was not retained). Investigation, source/PDB inspection, implementation, documentation, and final diff review account for the remaining time; those portions are estimated from task timestamps.
- **Command counts and durations:** the two initially failing PDB-focused commands ran once each (26.2 s and 11.5 s); the three-case PDB suite ran twice (12.16 s and 11.36 s). The compile-only RPC build ran once (76.28 s). The filtered RPC build/test command ran five times: one module-build failure (46.9 s), two assertion failures (CTest recorded 25.74 s and 28.59 s), and two passing runs (CTest recorded 29.47 s and 28.79 s; the last wrapper took 80.12 s overall). The exact wrapper durations for RPC runs 2 through 4 were not retained.
- **Retries and waiting:** one MSVC/Ninja module-build failure required a retry. Several RPC wrapper commands exceeded the command runner's 30-second synchronous window and needed continuation waits; each wait was used only while the active build/test process continued.
- **Validation scope:** focused PDB analyzer cases and one RPC integration case were used; that RPC case ran five times during debugging. RPC mode also invoked two CTest executables with no matching GoogleTest cases, but no unrelated test cases ran. The full project build/test was intentionally skipped because the user asked to avoid it.
- **Parallel work:** no subagents or additional worktrees were used; there were no agent conflicts or duplicated edits.
- **Process improvement:** discover the exact PDB/global stream layout before writing the RPC assertion, and use the narrowest CTest target possible when the wrapper's RPC mode includes neighboring test executables. The broad C++ module rebuilds consumed most validation time; making preserved module dependency scans more incremental would improve future RPC test iterations.

## Final Outcome

- Complete/default ready analysis now enables PDB Universal from an adjacent PDB and publishes PDB global names into project search state.
- Fixed DBI global symbol parsing and restricted PDB application to function and global names.
- Added a focused RPC integration test for the reported addresses and PDB-only controls; focused PDB and RPC tests pass.
- The example name `my_bubble_sort` is absent from the current fixture source; the test uses `update_entity` and `engine_state`, whose names map to the reported addresses.
- Parameters, signatures, types, structures, and inferred global storage remain intentionally unapplied. The current image model does not cross-check the PDB GUID/age against the PE before applying an automatically detected sidecar; the checked-in PE/PDB pair was verified to match, but identity checking remains a follow-up risk for stale or mismatched sidecars.
