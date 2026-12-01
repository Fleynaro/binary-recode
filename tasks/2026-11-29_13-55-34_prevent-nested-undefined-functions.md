# Prevent Nested Undefined Functions

## Task Statement

Fix Undefined Function Coverage, which created functions whose entries fell inside other functions and caused the function count to grow from 356 to more than 1,000 on `dev:extension:analysis`. Read the user's attached Ghidra note and inspect the original Ghidra sources that discover code outside function bodies. Apply the relevant orphan-code ownership and entry-selection model in ReCode, and ensure inferred functions do not overlap existing function bodies. Run `dev:extension:analysis` and verify that the final project contains no more than 500 functions.

The user attached a screenshot showing `FUN_14000a241` at `0x14000A241`, with `MOV`, `XOR`, `MOV`, `CMP`, conditional jump, and `CALL` instructions. It visually appears as an entry inside another function. The user's latest acceptance limit supersedes the earlier 400-function target: the final count must be at most 500.

## Execution Timeline

- 2026-11-29 13:55:34 UTC: Created this report and began investigating the attached Ghidra note and analyzer code.
- 13:56–14:02 UTC (approx.): Read the note and compared Ghidra's `FindInstructionsNotInsideFunctionScript`, `CreateFunctionsFromSelection`, `UndefinedFunction`, and `IsolatedEntrySubModel` with ReCode's coverage pass.
- 14:02–14:04 UTC (approx.): Traced the nesting bug to candidates created before all analyzer callbacks drained and an option that let persisted instruction evidence bypass the live local function-owner check. Moved creation into the last analyzer finalization and added live body-range rejection.
- 14:05 UTC (approx.): First `build.bat analyzer --test` run failed compilation because `has_local_inferred_reference` had been removed while the final project scan still used it. Restored the bounded helper.
- 14:06–14:08 UTC (approx.): Second `build.bat analyzer --test` compiled but exited non-zero: the new analyzer inventory invalidated a stale expected count of 36, and an unrelated ASCII string test expected size 24 but received 22.
- 14:09 UTC (approx.): Focused Undefined Function Coverage CTest passed.
- 14:10–14:13 UTC (approx.): Ran `pnpm run dev:extension:analysis`; the isolated fixture project completed analysis successfully.
- 14:14–14:19 UTC (approx.): Read-only SQLite audit found 359 functions and no overlapping exact body ranges. Queried Grafana Tempo; the old priority-899 analyzer trace was timestamped before this task's source edit and was treated as stale evidence.
- 14:20–14:22 UTC (approx.): Updated the global integration test's built-in analyzer count from 36 to 37. An initial broad rebuild failed on an MSVC `.bmi` output error; a direct CMake attempt lacked the Visual Studio include environment; a non-test build mode had tests disabled. Switched to the repository's test-enabled focused build mode.
- 14:22–14:23 UTC (approx.): `build.bat analyzer_global_integration --test` rebuilt the relevant target and passed its CTest.
- 14:29 UTC (approx.): Corrected the Ghidra block-model source links to the actual `Framework/SoftwareModeling` paths used by this checkout and completed the final diff/report check.

## Implementation Details

- [undefined_function_coverage.cppm](../services/analyzers/undefined_function/src/undefined_function_coverage.cppm) now uses the maximum signed scheduler priority and defers function creation until `analysis_ended`, after other analyzers have drained. Its final scan combines pinned project ownership and project references with local same-run instruction/reference state, then creates inferred candidates and bounded residual coverage owners.
- [analyzer_context.cppm](../services/analyzers/shared/src/analyzer_context.cppm) no longer lets persisted instruction evidence bypass local ownership checks. `create_project_coverage_function` rejects an entry already contained by a live function and rejects any proposed inclusive body range intersecting a live function body. It uses the existing page-to-function body index, so overlap checks examine owners in pages touched by the proposed body rather than scanning all functions.
- [undefined_function_coverage_tests.cppm](../services/analyzers/undefined_function/tests/undefined_function_coverage_tests.cppm) now checks that inferred creation waits for finalization and rejects a persisted reference candidate inside a same-run function body even when the pinned project snapshot reports no owner.
- [analyzer_global_integration_tests.cppm](../services/analyzers/tests/analyzer_global_integration_tests.cppm) now expects 37 built-in analyzers, matching the registered pipeline.
- [README.md](../services/analyzers/undefined_function/README.md) and [GHIDRA_PORT.md](../services/analyzers/undefined_function/GHIDRA_PORT.md) document the finalization priority, ownership rule, Ghidra source behavior, and known differences. Ghidra block-model links point to `Framework/SoftwareModeling`, where the original sources reside.

Ghidra's helper constructs an address set from decoded instruction extents, subtracts registered function bodies, and uses `IsolatedEntrySubModel` to find possible entry addresses. `CreateFunctionsFromSelection` skips any address for which `getFunctionContaining` already returns a function. ReCode now follows the body-subtraction/no-owner invariant and performs the work after stronger function discovery. Its reference heuristics and residual coverage grouping do not yet reproduce the full `SimpleBlockModel`/`MultEntSubModel`/`IsolatedEntrySubModel` predecessor traversal; this partial parity is explicitly recorded in `GHIDRA_PORT.md`, and fallback coverage owners are not claimed as semantic function discoveries.

## Problems and Resolutions

- **Same-run function ownership was invisible to the pinned project snapshot.** A persisted owner query can correctly say “unowned” relative to its captured revision even after an earlier callback has created a local function. The previous authoritative flag bypassed the live check. Creation now waits until finalization and always checks live function membership and body-range overlap.
- **The broad analyzer build exposed two failures.** `AnalyzerGlobalIntegrationTest` expected 36 registrations after the undefined analyzer was added; updated it to 37 and rebuilt the focused target successfully. `ReferenceAnalyzerTest.AlignsAsciiStringAfterStoredPointerReference` still reports expected size 24 versus actual 22 and was outside this change.
- **An attempted direct CMake build failed because the command did not inherit the Visual Studio include environment (`stdarg.h` was unavailable).** The test-disabled focused mode also had no registered target. The repository wrapper's test-enabled `analyzer_global_integration --test` mode successfully configured, built, and ran the target.
- **Grafana returned an analyzer trace reporting priority 899, which disagreed with the current source.** Its 13:46 UTC timestamp predates the 14:04 source edit and 14:10 backend build. It was not treated as evidence for the current binary. The isolated fixture's project ID did not appear in an analyzer-specific Tempo search result; source/build evidence and the successful dev profile run were used for current validation.
- **SQLite summary extents appeared to contain two inferred entries.** `functions.end_address` is an extent summary and can span holes. The authoritative `function_current_by_range` rows contained zero pairwise intersections, so the two envelope pairs were not actual body overlap.

## Validation

- `build.bat analyzer --test` was run twice before the final focused check. The first run failed compilation (`has_local_inferred_reference` missing, about 29.4 seconds); the helper was restored. The second compiled but failed two tests (about 88.8 seconds): the stale 36-versus-37 analyzer count, later fixed, and the unrelated ASCII string-size mismatch.
- `ctest --test-dir build -R "^analyzer_undefined_function_tests$" --output-on-failure`: passed, 1/1 test, about 0.54 seconds. This covered the inferred-entry lifecycle, idempotence, and no-nesting fixture.
- `pnpm run dev:extension:analysis` in `C:\RE\re-vscode`: exited 0 after about 160 seconds. The analyzer task completed; `workspace/load` reported **359 functions** (`functionsComplete=false` because the request did not enumerate the catalog). Task queue status reported no pending, running, or failed work.
- Read-only SQLite audit of the run's projection: `functions` contained **359 rows**, including 3 with source service `undefined_function_coverage`; `function_current_by_range` contained 384 exact body ranges across 359 functions. A pairwise same-space interval check over these exact body ranges returned **zero overlaps**. The audit read only the SQLite projection and changed no project data.
- Grafana Tempo was queried for analyzer and task spans. The older priority-899 trace was excluded because it predates the changed source and backend build. Current task/function-count evidence came from the successful profile run and its project projection.
- After updating the stale built-in count, `build.bat analyzer_global_integration --test`: passed; CTest reported 1/1 passed in 11.75 seconds (about 58 seconds including incremental build/configuration).
- Failed follow-up attempts were recorded: direct `cmake --build build --target analyzer_global_integration_tests` initially found no target while tests were disabled; a later direct CMake build lacked the MSVC include environment; a test-disabled wrapper mode also found no target; a broad test-enabled rebuild stopped on MSVC `C3474` creating an IFC output. The focused repository wrapper mode resolved the build configuration issue. Free space on C: during this investigation was about 42.6 GB.

## Performance and Process Reflection

- Total wall-clock time was about 34 minutes from report creation through the final documentation and validation checks; elapsed time is based on the recorded start timestamp and final tool timestamps.
- Estimated active effort: about 8 minutes inspecting Ghidra and project code, 6 minutes editing and reviewing, 9 minutes diagnosing build/test failures, and 7 minutes running validation, inspecting SQLite/Tempo evidence, and updating this report. Build/profile waiting totaled about 6.5 minutes across the initial builds, profile run, and final focused rebuild.
- The broad analyzer command was used twice because the first compile exposed a missing helper; the second run provided suite coverage but exposed unrelated/stale test assertions. It was not repeated after the focused global integration test passed. The profile was run once after the implementation build; subsequent code changes affected only the analyzer-count test expectation.
- Tooling retries cost roughly one minute: an unknown target from a test-disabled build, one direct CMake invocation without the MSVC environment, and a failed broad rebuild on an IFC output path. A test-enabled repository wrapper with the dedicated `analyzer_global_integration` mode was the shortest successful check.
- No subagents or additional worktrees were used. The shared checkout already contained many unrelated staged changes; this task kept edits limited to the analyzer, its context guard and tests, module documentation, the stale analyzer-count assertion, and this report.
- For a similar task, inspect the active CMake `BUILD_TESTING` mode before invoking a focused target, use `build.bat <focused-mode> --test` from the start, and filter Tempo by the actual analysis operation ID before interpreting analyzer priority spans.

## Final Outcome

- Fixed the nested-entry cause and added a live exact-body overlap rejection. The focused analyzer and global integration tests pass.
- `dev:extension:analysis` completed successfully with **359 functions**, below the user's updated limit of 500. The run's persisted exact function-body ranges have zero pairwise overlaps.
- Ghidra's decoded-instruction ownership subtraction and “skip an address already contained by a function” invariant are reflected in the port. Full isolated-entry block-graph traversal remains an explicitly documented follow-up; ReCode keeps its residual-coverage behavior so every decoded executable instruction can receive an owner.
- The broad analyzer suite still has the unrelated ASCII string-size failure (`expected 24`, `actual 22`). No current analyzer-specific Grafana trace for the isolated fixture was recovered, and the stale 899-priority trace was not used as proof.
