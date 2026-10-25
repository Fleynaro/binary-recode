# Migration End-to-End Coverage and Full Backend Validation

## Task Statement

Extend the frontend real end-to-end coverage for GZF project migration. After migration completes, the test must follow a selected imported function through the user interface and verify that Listing navigation and generated decompiled source work. Exercise a representative function interaction modeled on existing real-backend E2E tests; a type edit is an acceptable extra interaction if the migrated entity supports it. Run the complete backend test suite and report and resolve any failures.

The user asked to add practical UI coverage beyond the current import check and explicitly requested full backend tests.

## Execution Timeline

- 2026-10-21 14:06:22 UTC — Started the task and created this report.
- 2026-10-21 14:07–14:11 UTC — Located the paired worktrees, read frontend agent instructions, and inspected the migration E2E and real function-source/edit flows. Preserved the pre-existing uncommitted migration test changes.
- 2026-10-21 14:11 UTC (approx.) — First explicitly requested `build.bat all --test` completed the build and 62/63 CTest entries in 1089.23 seconds; the RPC method metadata parity case failed because three migration methods were absent from its expected list.
- 2026-10-21 14:30 UTC (approx.) — Added `project/migrationFormats`, `project/migrationEntities`, and `project/migrate` to the RPC method coverage list. The focused metadata test passed.
- 2026-10-21 14:40–14:47 UTC — Repeated real migration E2E exposed that extraction completion was marked as whole-migration `complete`, causing the UI to treat a later projection notification at 50% as terminal. Changed the extractor terminal phase to `extraction` and added integration assertions for the actual final `complete` notification.
- 2026-10-21 14:47–15:04 UTC — Iterated on the real E2E using artifacts and screenshots. Confirmed the selected function and decompiled editor open in the workbench; replaced brittle cross-system ID/iframe assertions with a post-click Listing RPC check, Listing editor tab check, and native C++ source-content check. Added a wait for the RPC result's storage-size section, which follows the terminal progress notification by about 117 ms.
- 2026-10-21 15:04 UTC — Focused real VS Code E2E passed: 1 test, 41.979 seconds for the Mocha case (about 95 seconds for the complete runner including packaging and VS Code startup).
- 2026-10-21 15:04–15:06 UTC — A subsequent full backend attempt found the GZF unit test still expected the extractor's phase to be `complete`; stopped the run after 57/63 entries had completed to fix the stale assertion.
- 2026-10-21 15:06–15:13 UTC — Updated that assertion to `extraction`; `build.bat all` without `--test` did not rebuild test executables, so its first focused CTest invocation exercised the stale binary and failed. Reconfigured and built test targets with a GoogleTest filter; the selected GZF case passed. The transition into test-enabled configuration recompiled 505 C++ module/test steps.
- 2026-10-21 15:13 UTC — Started the final unfiltered `build.bat all --test` run; 57/63 entries had passed by 15:15 UTC, including GZF, runtime, project, and analyzer/decompiler coverage. The long architecture and runtime RPC suites are still running.
- 2026-10-21 15:32 UTC — Final unfiltered backend run passed 63/63 CTest entries in 1149.26 seconds. `architecture_end_to_end_tests` passed in 526.12 seconds and `recode_runtime_rpc_tests` passed in 1143.22 seconds.
- 2026-10-21 15:34–15:36 UTC — Ran the required `pnpm run dev:extension:real:ready`; frontend build and 318-step real backend build completed, and the runner reported that the VS Code Extension Development Host started in ready mode.
- 2026-10-21 15:38 UTC — Re-ran final whitespace checks in both worktrees and completed this report. Total elapsed time from the recorded task start is 92 minutes 6 seconds.

## Implementation Details

- Extended the real VS Code migration scenario in [project-migration.test.ts](../../re-vscode/e2e/project-migration.test.ts), preserving its checks for new-window handoff, entity counts, compact event history, project files, Listing rows, and Global Search.
- After Global Search finds `filler_engine_a`, the test records completed `listing/resolvePosition` responses, selects the result, verifies a new Listing response and the `ReCode Listing` editor tab, then reads opened C++ documents until it finds the selected function definition. The test checks actual decompiled source rather than an archive-derived display stub.
- The completed report is now awaited through its accessible `Created project size` section before asserting storage labels; the final progress notification precedes the RPC result carrying those values.
- Changed [gzf_entity_extractor.cppm](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) to publish the extractor's terminal snapshot as `extraction`, leaving `complete` for the full migration after event-log and projection commit. Added the matching GZF unit assertion in [gzf_migrator_tests.cppm](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm) and terminal-notification checks in [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm).
- Added the three project migration RPCs to [http_protocol_tests.cppm](../runtime/rpc/tests/unit/http_protocol_tests.cppm) so dispatch metadata coverage remains synchronized.

## Problems and Resolutions

- **RPC protocol metadata coverage lagged behind migration methods.** The first full CTest run reported 78 metadata entries versus 75 direct dispatcher methods. Added the three migration RPC method names to the parity test; the focused test passed.
- **Extraction progress looked terminal to the frontend.** Artifacts showed the extractor publishing `phase=complete` before projection later returned to 50%, which caused the progress UI to terminate early. The extractor now reports `phase=extraction`; the project migration integration test asserts that only the final notification is `complete`, with 100% work.
- **Migration E2E initially asserted inconsistent UI identifiers and stale iframe state.** Search and Listing use different source-system alias forms, and the E2E bridge could not reliably inspect the nested Listing header despite the screenshot showing the correct function and editor. The final test checks a new Listing RPC, the Listing editor tab, and the generated C++ definition after selecting the search result.
- **The storage report assertion raced the migration RPC result.** The completed progress event arrived around 117 ms before the response that sets the `ProjectMigrationResult`; the test now waits for the rendered storage-size section.
- **A progress phase assertion remained stale in the GZF unit test.** Updated its extractor-level expectation from `complete` to `extraction`. A compile-only build did not refresh the test executable, so the first focused CTest run still exercised the old binary; a test-enabled filtered build rebuilt it and passed.
- **Full backend coverage required a long RPC integration run.** The final unfiltered run completed all entries successfully; its RPC executable took 1143.22 seconds. Another user's RPC CTest process was active in a different worktree during part of the wait, so it was left untouched and reported as competing system load.

## Validation

- `pnpm exec tsc --noEmit -p e2e/tsconfig.json`: passed after the final E2E changes in 2.2 seconds.
- `node tools/run-real-e2e.mjs --test-file project-migration.test.js`: final run passed 1/1 tests; Mocha scenario duration 41.979 seconds and runner duration about 95 seconds. Earlier E2E runs failed on the progress terminal phase, result-render timing, and brittle Listing DOM/ID access; each issue was resolved and the final run passed.
- Frontend `git diff --check`: passed after the final test changes.
- `build.bat all --test` run #1: completed 403 Ninja build steps; CTest ran 63 entries for 1089.23 seconds, with 62 entries passing and the RPC metadata parity test failing (173/174 RPC cases passed).
- Focused RPC metadata parity test: passed after adding the three migration methods.
- `build.bat all --test` run #2: found the stale GZF unit phase expectation; stopped after 57/63 CTest entries had completed. `build.bat all` then built without tests and did not refresh the test executable; its subsequent focused CTest invocation failed against that stale binary.
- `build.bat all --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress`: passed; test-enabled reconfiguration rebuilt 505 steps and the filtered CTest phase completed with 100% of 63 registered test entries passing (only the named GoogleTest case was selected).
- Final unfiltered `build.bat all --test`: passed all 63/63 entries; CTest total was 1149.26 seconds. The long architecture and runtime RPC tests passed in 526.12 seconds and 1143.22 seconds, respectively; no filters were applied.
- `pnpm run dev:extension:real:ready`: passed once in about 108 seconds, including a 318-step real-backend build; output confirmed the ready-mode VS Code Extension Development Host started.
- `pnpm exec tsc --noEmit -p e2e/tsconfig.json`: passed nine times across the task (four times during the final E2E iteration; the last run took 12.72 seconds under backend test load). The real E2E runner also compiled the E2E package on each of its six runs.
- Frontend `git diff --check`: passed four times across the task; backend `git diff --check` passed at final review. Git emitted only normal LF-to-CRLF working-copy warnings on existing C++ files.

## Performance and Process Reflection

Total wall-clock time was 92 minutes 6 seconds (14:06:22–15:38:28 UTC). Investigation and implementation took an estimated 15–20 minutes; native E2E setup, runs, and artifact review took about 20–25 minutes across six attempts. The successful E2E runner took 95 seconds end to end, including roughly 42 seconds for the Mocha scenario. Backend configure/build/test work took about 40 minutes, dominated by the 1089.23-second failing first full suite and the 1149.26-second successful final suite. The final test-enabled reconfiguration took about 2.5 minutes and rebuilt 505 steps after an earlier compile-only build left the test executable stale. The ready-mode build and startup took about 108 seconds and rebuilt 318 backend steps. One unrelated RPC CTest process in another worktree overlapped with the final suite; no worktree files were blocked or modified by it. The main avoidable cost was changing between test-disabled and test-enabled CMake configurations after editing a test; retaining test-enabled mode and running the E2E only after progress semantics and result handoff settled would make a similar task faster.

## Final Outcome

The real frontend migration E2E verifies successful new-window migration, final storage reporting, Global Search, Listing navigation, and opening the selected function's decompiled source. Backend progress phases, GZF unit expectations, and RPC method metadata coverage are synchronized. All 63 backend CTest entries pass, the frontend type check and real E2E pass, final diff checks are clean, and the real VS Code Extension Development Host was launched in ready mode. A type edit was not performed because the user described it as optional and the selected-function Listing/decompilation workflow already exercises a substantive post-migration interaction.



