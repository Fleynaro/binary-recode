# Require References for Undefined-Function Entries

## Task Statement

Add a configurable option to Undefined Function Coverage that tightens candidate acceptance by requiring at least one
reference to the final function entry instruction. The option must be enabled by default and must flow through all
backend analysis configuration, RPC/settings serialization, and the VS Code analyzer dialog so users can see and change
it. Apply the reference check only after Ghidra-inspired simple/isolated block-model discovery has selected the actual
entry for the entire reachable body. Do not use instruction-specific heuristics such as rejecting NOPs. Add focused
tests for final-entry reference acceptance/rejection, ensure the option defaults to enabled and is persisted/presented
consistently, and validate the implementation with relevant builds/tests.

The user attached a screenshot showing an orange `FUN_14000B6DF` Undefined Function header at address `0x14000B6DF`
whose only displayed instruction is `NOP` (`90`). The preceding function body ends at `0x14000B6DA`, and ordinary
function code resumes at `0x14000B6E0`; a generated source tab is shown under `recode/functions/undefined/_global/`.
The screenshot motivates requiring reference evidence at the block model's selected function entry, independent of
the specific instruction mnemonic.

## Execution Timeline

- 2026-11-29 19:09:36 UTC: Created this report. Traced the analyzer option path from native `AnalysisOptions` through RPC catalog/configuration, CLI profiles, and the generic VS Code analyzer dialog.
- 2026-11-29 19:20–19:30 UTC (approx.): Added the default-on selected-entry reference gate after the simple/isolated block models resolve and validate the complete body. Added RPC serialization, CLI profile/schema support, frontend mock/catalog coverage, and documentation.
- 2026-11-29 19:30–19:39 UTC (approx.): Ran focused analyzer and UI checks. The first UI check exposed a checkbox accessibility-label gap; added the label and reran successfully. Built the RPC integration target and executed the selected settings test.
- 2026-11-29 19:39–19:45 UTC (approx.): Attempted the analyzer CLI target. Its configuration module compiled, but the build stopped while emitting an unrelated PE-loader C++ module BMI.
- 2026-11-29 19:45-19:55 UTC (approx.): Final review found that checking shifted entries one by one could cause one persisted query per candidate. Changed this to resolve candidates in bounded batches of 32 and use the existing set-oriented SQLite query; added a batch test and updated resource/port documentation. Reran the focused analyzer test successfully and performed final diff checks.

## Implementation Details

- Added `AnalysisOptions::undefined_function_require_entry_reference`, defaulting to `true`, in [`analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm). The existing `undefined_function_coverage` stage toggle remains independent from this confidence setting.
- In [`undefined_function_coverage.cppm`](../services/analyzers/undefined_function/src/undefined_function_coverage.cppm), the analyzer first builds the bounded candidate graph, asks `find_function_using_simple_block_model` and, if needed, `find_function_using_isolated_block_model` for the entry, and validates the complete body. Only then does the new filter check for an incoming reference to that selected entry. It accepts references of any kind. A reference to the interior seed does not satisfy the filter if the model selected an earlier instruction. This is instruction-agnostic and does not special-case NOPs.
- Candidate targets already come from reference-backed discovery, so the common case where `selected_entry == candidate_target` needs no second lookup. Same-run references are read from the current context index. Shifted entries are resolved in batches of at most 32 and passed together to the existing `ProjectQuery::references_to_pages` backed SQLite window query. Resolved function plans are bounded to the same batch size; the upper raw body-address storage at the graph cap is approximately 16 MiB per full batch, excluding vector/range overhead. Query failures and malformed result counts are propagated instead of being interpreted as absent references. Rejections are reported in analyzer telemetry.
- Added the `requireEntryReference` checkbox (default `true`) to the Undefined Function Coverage RPC catalog and parser in [`analysis.cppm`](../runtime/rpc/service/analysis.cppm), and documented its wire setting/default in [`API.md`](../runtime/rpc/API.md). Added API-level coverage in [`backend_service_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_analysis_tests.cppm).
- Added the option to CLI configuration parsing and schemas/profiles in [`analyzer_cli_config.cppm`](../services/analyzers/tests/cli/analyzer_cli_config.cppm), [`analyzer_config.schema.json`](../services/analyzers/tests/cli/analyzer_config.schema.json), and `all.json`, `default.json`, and `minimal.json`.
- Extended [`undefined_function_coverage_tests.cppm`](../services/analyzers/undefined_function/tests/undefined_function_coverage_tests.cppm) with simple-model and isolated-model cases, interior-reference rejection, data-reference acceptance, generic persisted-reference acceptance, and a batch test verifying local-index merging and one multi-target project query.
- Updated the analyzer module [`README.md`](../services/analyzers/undefined_function/README.md), [`GHIDRA_PORT.md`](../services/analyzers/undefined_function/GHIDRA_PORT.md), and shared analyzer options [`README.md`](../services/analyzers/shared/README.md).
- Updated the frontend mock analyzer in [`model.cpp`](../../re-vscode/backend-mock/src/model.cpp). The generic setting control in [`WorkspaceGate.tsx`](../../re-vscode/webview/src/components/WorkspaceGate.tsx) now exposes its label as the checkbox accessible name, and [`ui.test.tsx`](../../re-vscode/webview/tests/ui.test.tsx) verifies the default-checked state and that disabling it sends `false` in the analysis request.

## Problems and Resolutions

- The first focused UI test failed because the generic checkbox had no accessible name of its own. Added `aria-label` from the setting label, then reran the same test successfully.
- The first direct `cmake --build build --target analyzer_undefined_function_tests --parallel 4` attempt (about 5.3 seconds) found cached `BUILD_TESTING` disabled. Reconfigured with `cmake -S . -B build -DBUILD_TESTING=ON` (about 5.8 seconds). A second direct build (about 0.8 seconds) failed because the PowerShell session lacked the Visual Studio include environment (`assert.h: no include path set`); the repository `build.bat` wrapper initialized the VS developer environment and the focused analyzer build passed.
- The RPC build printed CMake module-location disagreement diagnostics for the PDB and Microsoft demangler modules during Ninja regeneration, but continued to compile/link and exited successfully. CTest completed all seven registered RPC/patch test targets; the exact selected GoogleTest also passed when run directly.
- The analyzer CLI build failed twice at an unrelated `services/pe_loader` generated module output with MSVC `C3474: could not open output file ... pe_loader@synth_0.dir/b92e4f4ab721.bmi` (first attempt about 61 seconds, retry about 16 seconds). The directory exists, is writable, and the drive had about 31.9 GB free, so disk exhaustion was not the cause. The changed `analyzer_cli_config.cppm` compiled during the first attempt, but the CLI executable target did not complete. No third retry was made.

## Validation

- `cmake -S . -B build -DBUILD_TESTING=ON` — passed, about 5.8 seconds.
- `cmake --build build --target analyzer_undefined_function_tests --parallel 4` — run twice before switching to the official wrapper: first failed because tests were disabled; second failed because direct PowerShell lacked VS headers. Both failures and durations are recorded above.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '4'; .\build.bat undefined_function_coverage --test` — passed before the final batching change: analyzer test executable 1/1; total wrapper time about 70 seconds.
- The same `build.bat undefined_function_coverage --test` command was rerun after introducing batched selected-entry checks and the new batch test — passed: `analyzer_undefined_function_tests` 1/1 (0.24 seconds test time, 0.51 seconds CTest total; about 40 seconds including incremental build).
- `pnpm --filter @recode/webview exec vitest run tests/ui.test.tsx -t 'submits only enabled analyzers with their edited settings'` — first run failed in about 19.9 seconds due to the missing checkbox accessible label; second run passed in about 4.1 seconds (1 passed, 36 skipped).
- `pnpm --filter @recode/webview typecheck` — passed in about 6.1 seconds.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '4'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.NativeAnalysisCatalogAndExecution` — completed after a cold module rebuild of about 6 minutes; CTest reported 7/7 registered targets passed (2.90 seconds test time). To verify the exact case, `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.NativeAnalysisCatalogAndExecution` ran 1 test and passed (7.04 seconds).
- `$env:CMAKE_BUILD_PARALLEL_LEVEL = '4'; .\build.bat analyzer_cli` — attempted twice and failed at the PE-loader BMI emission described above. The modified CLI configuration module itself compiled in the first attempt.
- `git diff --check` — passed in both backend and frontend checkouts; only line-ending normalization notices were printed for backend Markdown/source files.
- The full `dev:extension:analysis` / migrated-project workflow was not rerun for this option change. Validation is focused on block-model entry semantics, current/persisted reference merging, RPC setting serialization, and the VS Code dialog. No Grafana query was needed because no project-scale analysis run was performed; analyzer telemetry records whether the option is enabled and how many candidates fail the entry-reference filter.

## Performance and Process Reflection

- Total wall-clock time from report creation to final review was approximately 45 minutes (19:09:36-19:55:01 UTC).
- Estimated time split: about 13 minutes investigating analyzer/configuration and the existing `ProjectQuery` path; about 21 minutes editing implementation, tests, and documentation; about 11 minutes in builds, tests, and command waits. These estimates were reconstructed from the task timeline, not profiler measurements.
- Validation command counts: backend configure once; direct analyzer build twice (both setup/cache failures); official focused analyzer build twice (both passed, the second after batching); frontend UI test twice (one expected failure before accessibility repair, one pass); frontend typecheck once; RPC wrapper build/test once plus the exact GoogleTest executable once; analyzer CLI build twice (same generated-BMI failure); `git diff --check` once per checkout.
- The RPC command was the most expensive useful validation because the native C++ module graph was cold after configuration changes. It was run once at the appropriate milestone and followed by the exact test case, instead of repeatedly rebuilding the full runtime.
- The CLI retry was used to distinguish a transient output issue from a reproducible one. The same PE-loader BMI error recurred, so further retries would not provide useful evidence. The focused analyzer suite was rerun after the final code change; frontend and RPC contracts were unchanged by that final backend-only batching refactor.
- No agents, parallel worktrees, or parallel build processes were used. No source/project data or generated task artifacts were deleted. No full-profile run or peak-RAM benchmark was performed; the new candidate-plan batch has an explicit bound, while the pre-existing `AnalysisContext` remains proportional to the analysis snapshot.

## Final Outcome

- Implemented a default-on configurable requirement for a reference to the final block-model-selected entry, applied after complete body discovery and validation. It accepts any reference kind and uses no instruction-specific heuristics.
- Exposed `requireEntryReference` in RPC and the VS Code analyzer dialog, carried it through CLI parsing/profile schema, added focused block-model/query/UI/RPC coverage, and documented resource bounds and Ghidra relationship.
- Focused analyzer, RPC settings, UI, and type checks passed. The remaining validation limitation is the analyzer CLI executable build, blocked by the reproducible unrelated PE-loader BMI output error; its changed configuration source compiled successfully. The feature was not exercised on a full migrated or dev-extension project in this task.
