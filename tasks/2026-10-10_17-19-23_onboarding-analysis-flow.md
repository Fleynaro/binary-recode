# Onboarding Project Creation and Analysis Flow

## Task Statement

In a separate backend/frontend worktree, fix the real onboarding extension flow. When a user launches `dev:extension:real:onboarding`, creates a project, selects an `.exe`, and clicks Create, the extension opens the project folder. Before analysis has been launched, generated files appear under `recode/functions/*`. The project's **Analyze project** button also fails to open the analyzer dialog. The expected outcome is that project creation leaves function-source files ungenerated until analysis is accepted, the Analyze project action opens analyzer settings, and function-source generation starts after analysis completes.

The user attached a screenshot showing the VS Code Explorer expanded at `recode/functions`, with many `FUN_...` folders and generated `.cpp`/`.h` files already present, beside the verified-project page for “New analysis project.” The page shows the binary target and compiler plus **Analyze project** and **Open folder in VS Code** buttons.

## Execution Timeline

- 2026-10-10 17:19:23 UTC — Started the task, created this report, confirmed the primary backend checkout was clean, and read the paired-worktree workflow.
- 2026-10-10 — Created the isolated backend/frontend pair with `scripts/create_agent_worktree.bat onboarding-analysis`; branches are `re/onboarding-analysis` and `re-vscode/onboarding-analysis`.
- 2026-10-10 — Traced startup through `workspace/initialize` and found it schedules function decompilation before analysis. Traced the lifecycle button through the Webview bridge and found the existing panel path only reveals its editor instead of telling its mounted React view to open analyzer settings.
- 2026-10-10 — Added a pre-analysis backend gate and a typed host-to-Webview analyzer-open event, queued until the reused view finishes its ready handshake. Added tests for the deferred source tree, event delivery, and UI modal.
- 2026-10-10 17:35–17:44 UTC — Ran three real onboarding E2E attempts. The first two exposed test-fixture path mistakes; the third confirmed the button could submit analysis but exposed that no post-analysis source-generation pass was scheduled. It also showed the test was checking a nonexistent snapshot field.
- 2026-10-10 — Updated `analysis/start` to schedule background function-source generation only after successful analysis. Changed the E2E assertion to observe generated files on disk and extended the focused backend integration test through the post-analysis state.
- 2026-10-10 17:48:55–17:50:34 UTC — Final real VS Code onboarding E2E passed, including empty pre-analysis function output, the Analyze project card route, successful analysis, and post-analysis source generation.
- 2026-10-10 — Rechecked TypeScript types, backend build/test status, whitespace, and both worktree diffs. No commit was created.

## Implementation Details

- In [backend_service.cppm](../runtime/rpc/backend_service.cppm), function inventory, cached artifacts, and materialization are gated by accepted analysis. Project initialization and direct `source/tree` reads still publish ordinary type/global files but leave `recode/functions` empty. A successful `analysis/start` starts the existing bounded background generator.
- In [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm), the lifecycle regression verifies the directory is empty before analysis and receives function sources afterward. The focused test continues checking project metadata and readonly type/global files.
- In [API.md](../runtime/rpc/API.md), documented when project open defers function output and when `analysis/start` starts generation.
- In the frontend worktree, [globalSearchView.ts](../../re-vscode/extension/src/globalSearchView.ts) now routes analyzer-open intent to the reused lifecycle Webview and queues it until the Webview-ready handshake. It also wires the lifecycle panel’s analyzer-open and close callbacks.
- Added the typed `showAnalyzerDialog` host message in [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts), dispatch/subscription support in [rpcClient.ts](../../re-vscode/webview/src/lib/rpcClient.ts) and [store.ts](../../re-vscode/webview/src/state/store.ts), and modal handling in [WorkspaceGate.tsx](../../re-vscode/webview/src/components/WorkspaceGate.tsx). The reused panel closes after successful analysis.
- Added Webview tests in [rpcClient.test.ts](../../re-vscode/webview/tests/rpcClient.test.ts) and [ui.test.tsx](../../re-vscode/webview/tests/ui.test.tsx). Extended [project-onboarding.test.ts](../../re-vscode/e2e/project-onboarding.test.ts) to verify real `.exe` project creation, no function files before analysis, reopening analyzer settings from the project card, and generated function files after analysis.

## Problems and Resolutions

- The initial UTC timestamp command used `Get-Date -AsUTC`, which this PowerShell version does not support. `[DateTime]::UtcNow` supplied the recorded start time; the command failed immediately.
- The first E2E attempt used a placeholder `fixture.bin` path that does not exist in real mode and failed before project creation. The test now uses the backend integration PE fixture adjacent to the selected backend worktree.
- The second E2E attempt walked three parent directories from the backend executable and looked for the fixture under `C:\RE\wt\services`. Resolving one parent from `build/recode-backend.exe` fixed the helper.
- The third E2E run created the project, kept function files absent before analysis, and successfully submitted `analysis/start`, but timed out because the test expected `snapshot.generatedSource.files`, which is not part of the workspace snapshot. Disk inspection also showed that accepted analysis had no source-generation trigger after the new pre-analysis gate. `analysis_start` now schedules generation after native analysis completes, and the E2E waits for the actual function directory to populate.
- Adding a delivery rejection handler initially failed TypeScript checking because VS Code's `Webview.postMessage` returns `PromiseLike<void>`, which has no `.catch`. Using the rejection argument to `.then` passed the final typecheck.
- CMake printed existing module-location disagreement diagnostics for two analyzer modules during focused RPC builds. Both builds completed successfully and the focused tests passed; no source or build-system change was needed.
- Several subsecond inspection attempts also needed correction: the first screenshot lookup guessed `1.png` instead of the scenario-title filename; a report-link PowerShell one-liner had an unmatched parenthesis; and one `rg` call used backend-relative paths from the frontend worktree. The image, link targets, and code references were then opened from their actual paths. An initial patch hunk also missed because its expected comment text differed from the current source and was reapplied against the inspected lines.
- A later final reference lookup repeated the backend-path query from the frontend worktree and returned file-not-found errors in under a second; the backend references had already been confirmed from the backend worktree.

## Validation

- `pnpm install --frozen-lockfile` — passed in 27.7 seconds; lockfile unchanged.
- `pnpm --filter @recode/contracts build` — run once; passed in 1.7 seconds.
- `pnpm --filter @recode/webview typecheck` — run once and passed. `pnpm --filter recode-vscode typecheck` — run three times: initial pass, one failed run on the unsupported `.catch`, and the final pass after using the rejection argument to `.then`; final run took 2.9 seconds.
- `pnpm --filter @recode/webview test -- tests/rpcClient.test.ts tests/ui.test.tsx` — run once; 57 tests passed in two files in approximately 37 seconds.
- `pnpm build:frontend` — run once and passed in approximately 11 seconds. Vite emitted its existing large-bundle advisory.
- `& .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectLifecycleAndWorkspaceInitialization` — run twice. The first run configured and compiled the uncached RPC dependency graph in approximately 267.8 seconds; its focused test passed and all 3 registered CTest entries passed. The second incremental build took approximately 50 seconds; the focused test passed and CTest again reported 3/3 entries passed in 2.11 seconds.
- `node tools/run-real-e2e.mjs --test-file project-onboarding.test.js` — run four times. The final run passed: 1 test, 0 failures; the scenario took 28 seconds and the runner took approximately 99 seconds overall. The first three attempts failed on the fixture placeholder, an incorrect fixture root, and the invalid snapshot assertion/missing post-analysis generator trigger described above.
- `pnpm --filter recode-vscode typecheck` — final run passed in 2.9 seconds after the PromiseLike correction.
- `git diff --check` — passed in both paired worktrees after implementation. Final status contains only the listed source changes and this task report.
- PowerShell report check — the UTF-8 execution report has no trailing whitespace and each relative file link resolves.
- No formatting/static-analysis commands or full-project build/test suite were run. Validation stayed focused on the RPC lifecycle, Webview behavior, and real onboarding flow.

## Performance and Process Reflection

- Total wall-clock duration was approximately 35 minutes, from 17:19:23 UTC to the final report update at 17:54 UTC. Estimated phase totals: 9 minutes investigating, 8 minutes editing/reviewing, 15 minutes building/testing and waiting for commands, and 3 minutes for worktree/report setup and finalization.
- The first RPC build took approximately 4 minutes 28 seconds because the worktree had no configured build cache; the second focused build took approximately 50 seconds. The RPC test executable ran the selected lifecycle case through the `rpc` mode, while two small registered SDK tests also ran as that mode's dependencies. No full-project build was repeated.
- The Webview unit command ran once (57 assertions across two files); the focused backend build/test command ran twice; the real onboarding E2E command ran four times. Total E2E runner time was approximately 9 minutes 8 seconds; three failed attempts accounted for about 7 minutes 29 seconds, mostly due to test setup/assertion corrections and the additional post-analysis lifecycle bug they exposed.
- Dependency setup took 27.7 seconds. Frontend build/type checks were short; the longest waits were the initial native build and the real VS Code launch/package/test cycles. No tool or infrastructure outage occurred.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation occurred. Work stayed in the paired backend/frontend worktree.
- A similar task would be faster by resolving real fixture paths before the first E2E run and using observed test-hook state shapes before asserting them. Pairing the pre-analysis generation gate with an explicit post-analysis generation test at the start would also have exposed both halves of the lifecycle contract earlier.

## Final Outcome

- Project creation and workspace initialization no longer populate `recode/functions` before analysis. Analyzer settings open from the reused **Analyze project** action. After a successful analysis, the backend schedules function-source generation in its bounded worker.
- Focused backend, Webview, typecheck, and real onboarding E2E validation passed. No requirements were intentionally omitted.
- The backend and frontend changes remain in the paired worktree branches listed above; no commit or push was made. There are no known functional blockers. The repository continues to emit the existing CMake analyzer-module diagnostics during the focused RPC build.
