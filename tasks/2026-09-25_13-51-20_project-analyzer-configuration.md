# Project Analyzer Configuration

## Task Statement

Replace the project's current analysis dialog, which exposes only two analyzers, with a Ghidra-like analyzer configuration flow. PE Loader is a PE image parser and must run by default rather than appear as a selectable analyzer. Populate the dialog with the analyzers implemented under backend `services/analyzers`, let users enable or disable analyzers individually, render each analyzer's own settings when present, and start the selected analyzers with their chosen settings when the user selects Analyze. Perform all changes in the requested separate paired backend/frontend worktree.

## Execution Timeline

- 2026-09-25 13:51:20 UTC: Began task; inspected multi-repository worktree instructions and current checkout state.
- 2026-09-25: Created paired worktrees using `scripts/create_agent_worktree.bat analyzer-config`; backend branch `re/analyzer-config`, frontend branch `re-vscode/analyzer-config`.
- 2026-09-25: Began tracing the frontend analyzer dialog/catalog and backend analyzer registrations.
- 2026-09-25 14:00 UTC: Confirmed the dialog already rendered backend setting schemas, but production exposed two pseudo-stages and the mock exposed four unrelated analyzers. Confirmed project creation already loads/parses the PE before user-triggered analysis.
- 2026-09-25 14:00 UTC: Added a 29-entry native analyzer catalog, typed selection/settings propagation through the project facade, configurable legacy `AnalysisOptions`, and matching mock catalog IDs. Added a focused UI regression test and began updating integration coverage.
- 2026-09-25 14:04-14:15 UTC: Installed isolated frontend dependencies offline, ran frontend typecheck/UI checks, and built the native RPC target. The first native compile exposed a lost no-argument reopen path; it was restored. The complete RPC CTest target subsequently passed in 355.9 seconds.
- 2026-09-25 14:15-14:27 UTC: Expanded per-analyzer setting schemas and mappings, synced the mock catalog, and ran focused integration/unit checks. A repeated-analysis experiment exposed a pre-existing optimistic revision race; an attempted revision refresh did not resolve it and was removed. The regression remains scoped to one fresh-project onboarding run.
- 2026-09-25 14:27-14:32 UTC: Rebuilt the final RPC changes with a focused GTest filter; selected `ascii-strings` with a custom minimum-length setting passed. Built the C++ binding target and re-ran mock CTest/integration checks.
- 2026-09-25 14:32-14:36 UTC: Completed final frontend typecheck, all 137 unit tests, formatting/lint/whitespace checks, and module-local review reports.
- 2026-09-25 14:36-14:42 UTC: Added validation for conflicting PDB-provider paths (the native option model has one shared path), reran the focused native RPC test successfully, completed final diff checks, and finished review-report verification.

## Implementation Details

- Backend [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) now returns the 29 analyzer modules represented by the registered pipeline, defines their configurable settings, validates selected IDs/settings, and maps submitted settings into `AnalysisOptions`. It rejects conflicting paths when both PDB providers are selected because the native option model has one PDB path. PE parsing is deliberately absent from this catalog and remains part of project loading.
- Backend [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) and [`runtime/api/project_facade.cppm`](../runtime/api/project_facade.cppm) carry a selected option profile into the native analyzer manager while preserving the pre-existing complete-profile overload for non-UI callers.
- Frontend [`webview/src/components/WorkspaceGate.tsx`](../../re-vscode/webview/src/components/WorkspaceGate.tsx) now supports text/path settings, accessible checkbox selection, and an explicit empty enabled set without resetting defaults. [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts) adds the text setting kind.
- Frontend mock [`backend-mock/src/model.cpp`](../../re-vscode/backend-mock/src/model.cpp) exposes the same stable analyzer IDs, and integration expectations/API examples were updated. [`webview/tests/ui.test.tsx`](../../re-vscode/webview/tests/ui.test.tsx) verifies that disabled analyzers are omitted and edited settings are sent in the RPC request.
- Native coverage in [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) asserts the 29-entry catalog, absence of PE/pseudo stages, setting metadata, invalid/incompatible-setting rejection, and a successful selected-analyzer request with a custom value.

## Problems and Resolutions

- The source checkout contains unrelated pre-existing modifications in runtime/RPC files. The requested isolated worktrees were created from committed HEAD, and those source-checkout changes are being left untouched.
- The runtime previously exposed only an aggregate pseudo-analyzer and unconditionally ran the complete legacy profile. A typed selected-options overload was added while preserving the established no-argument full-profile behavior.
- Initial `build.bat rpc` failed because an existing analyzed-project reopen path still called the changed no-argument helper; a full-profile overload restored that path. The corrected full RPC test target passed.
- Initial mock compilation rejected passing the `Value` wrapper where a `Value::Array` was expected. Passing the contained options array fixed compilation; the mock build now succeeds with 19 pre-existing aggregate-initializer warnings.
- Initial targeted ESLint found import ordering in the telemetry integration test; the imports were reordered and final targeted lint passed.
- `pnpm test:backend` is not a configured script. Validation was rerun with `ctest --test-dir backend-mock/build --output-on-failure` and passed.
- A direct CMake configure outside the Visual Studio developer environment failed to find the Windows SDK library. Subsequent builds used the repository `build.bat` wrapper successfully.
- A second analysis request in the same project session reproduced a revision conflict (`expected 577, current 580`; an earlier attempt reported `611` versus `802`). A post-scheduler revision refresh did not remove the asynchronous race, so that attempted fix was removed. The intended first-run onboarding flow passes; rerunning analysis remains a documented follow-up (`MEDIUM-001` in [`runtime/project/REVIEW_REPORT.md`](../runtime/project/REVIEW_REPORT.md)).
- Whole-file clang-format on the legacy mock source initially generated unrelated formatting churn. That self-generated formatting was restored and the catalog patch was reapplied; only the changed catalog block was formatted.

## Validation

- `scripts/show_project_paths.bat`: passed; verified backend and frontend checkout paths.
- `scripts/create_agent_worktree.bat analyzer-config`: passed; created the paired worktrees.
- Initial `git status --short --branch` checks in both worktrees: clean.
- `pnpm install --offline --frozen-lockfile`: passed in the frontend worktree, 26.3 seconds.
- `pnpm typecheck`: passed twice, including final contract/webview/extension typechecks.
- `pnpm --filter @recode/webview test -- tests/ui.test.tsx`: passed twice; all 10 tests passed in both runs. The final full suite also includes the new dialog test.
- `pnpm test:unit`: final run passed 137/137 tests across 19 webview files plus extension source-mapping, telemetry, notification, and real-backend resolver tests; Vitest duration 42.17 seconds.
- `pnpm exec eslint contracts/src/index.ts webview/src/components/WorkspaceGate.tsx webview/tests/ui.test.tsx extension/tests/backend.integration.ts extension/tests/backendTelemetry.integration.test.ts`: passed on final run. The first run failed only the telemetry-test import-order rule; that was corrected.
- `pnpm exec prettier ... --check`: passed for all modified frontend source/test/API-doc files.
- `pnpm test:integration`: passed; final mock RPC asserts at least 29 entries, omits `pe-load`/`native-analysis`, requires ASCII setting metadata, and completes analysis.
- `pnpm build:backend`: passed after final mock changes. The compiler emitted 19 pre-existing aggregate-initializer warnings outside the analyzer catalog block.
- `ctest --test-dir backend-mock/build --output-on-failure`: passed, 2/2 tests, 0.87 seconds on the final run.
- `build.bat rpc` with `GTEST_FILTER=BackendServiceIntegrationTest.NativeAnalysisCatalogAndExecution`: final build and focused native test passed in 4.00 seconds of CTest time, covering selected `ascii-strings` with a custom setting and conflicting-PDB-path rejection. A previous complete `build.bat rpc` run passed the full RPC target in 355.9 seconds.
- `build.bat rpc --no-test`: passed after native analyzer settings were expanded.
- `build.bat bindings --no-test`: passed, compiling the new C++ binding overload.
- `format.bat rpc`, `format.bat runtime`, `format.bat bindings`, and focused frontend Prettier formatting/checks: passed.
- `tidy.bat rpc --check`, `tidy.bat runtime --check`, and `tidy.bat bindings --check`: wrappers passed but skipped module consumers (0 files processed) because clang-tidy cannot consume MSVC module interface artifacts in this configuration.
- `git diff --check`: passed in both worktrees.
- A full all-project build was not run. Validation used the affected native RPC target, its complete suite once before final metadata expansion, a final focused native analyzer test, the binding target, and complete frontend unit/typecheck checks.

## Performance and Process Reflection

- Wall-clock duration: 50 minutes 53 seconds, from 13:51:20 UTC to 14:42:13 UTC.
- Estimated task time: investigation/design 11 minutes; implementation/report updates 13 minutes; build/test/tool waiting 20 minutes; final review/reporting 0.5 minute. Estimates are derived from recorded milestone timestamps and command output durations.
- Expensive validation: the complete RPC build/test target ran once and took 355.9 seconds. It was not repeated after metadata-only changes; the final native build used the focused `GTEST_FILTER` and passed. The final frontend full unit suite ran once in 42.17 seconds; typecheck ran twice; focused UI tests ran twice (10/10 each).
- Other command counts: final mock CTest passed twice after catalog changes (2/2 each); mock RPC integration passed three times; mock backend build passed multiple times, with the final source build successful; targeted ESLint passed after one import-order correction; `pnpm test:backend` was attempted once but no such script exists. Repository format wrappers were run for RPC three times and runtime/bindings once each, with final RPC/runtime formats after the last source edits.
- Workflow/tooling cost: first native build spent about 145 seconds before failing on the missing overload; a repeated-analysis test plus an ineffective revision-refresh experiment consumed about one minute and were removed. A manual CMake configure outside the MSVC developer environment and one direct test-target build attempt were abandoned in favor of repository wrappers. One broad mock formatter run was undone and reapplied narrowly to avoid unrelated churn.
- Final PDB-path validation caused one additional focused RPC rebuild/test, passed in 4.00 seconds including CTest startup.
- The custom paired-worktree script isolated both repositories; no merge/rebase or peer-worktree conflicts occurred. Source-checkout edits in the original backend were left untouched.
- To make similar work faster: inspect `AnalysisOptions` before defining settings, set the GoogleTest filter on the first native run, and avoid full-suite reruns when only catalog metadata changes. No module-friendly clang-tidy route was available.

## Final Outcome

Implemented in the requested paired worktrees: 29 analyzers are selectable/configurable, PE parsing remains automatic and is not listed, selected IDs/settings reach native `AnalysisOptions`, and UI/mock/catalog contracts have regression coverage. No full all-project build or live VS Code visual E2E was run. Known follow-up: repeated analysis in an already analyzed project can hit an optimistic revision conflict (`MEDIUM-001`); the requested fresh-project onboarding path is verified. Module review reports are recorded in `runtime/rpc`, `runtime/project`, `runtime/api`, `bindings/cpp`, `webview`, `contracts`, `backend-mock`, and `extension`.
