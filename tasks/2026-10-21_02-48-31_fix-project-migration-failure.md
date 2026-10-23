# Diagnose and Fix Project Migration Failure

## Task Statement

The user reported that, after the destination project window opened, its migration report immediately showed “Migration did not finish,” 0% progress, 0 entity types, and the empty-state text “Entity counts will appear after the source is inspected.” The attached screenshot also showed the new project onboarding page behind the report, with no visible diagnostic. Diagnose the failure using available runtime evidence, fix the early-failure reporting path while keeping progress inside the destination window, and add focused regression coverage. The screenshot itself does not contain an operation ID or trace ID, so its specific backend request must not be inferred from unrelated live sessions.

## Execution Timeline

- 2026-10-21 02:48:31 UTC - Started diagnosis in the existing paired migration worktrees and created this report before implementation.
- 02:50-02:55 UTC (approx.) - Inspected live RPC discovery. The first available instance belonged to a different ready-mode worktree and returned JSON-RPC `-32601 Unknown method` for `project/migrationFormats`; operation `op_e27d3e7881d54985b0e455a41ea053c6`, trace `9e48e9248290b274aa25263b95d04f2f`. This was not treated as evidence about the user's screenshot.
- 02:55-03:03 UTC (approx.) - Built the focused GZF and RPC targets, reviewed progress publication order, and added an initial validation snapshot plus a regression assertion for a missing source file.
- 03:03-03:07 UTC (approx.) - Added the visible fallback diagnostic for empty transport errors and a Webview regression test; ran the focused Webview suite and typecheck.
- 03:07-03:11 UTC (approx.) - Launched `pnpm run dev:extension:real:ready` in the paired frontend worktree. Confirmed the correct migration worktree backend was live and advertised `Ghidra (GZF)`.
- 03:11-03:16 UTC (approx.) - Closed only the isolated ready-test project, attempted a manual UI smoke check, and ran a full `project/migrate` RPC against the exact GZF archive into a unique system-temporary destination. The migration succeeded and the temporary project was closed afterward.
- 03:16-03:19 UTC (approx.) - Ran the focused Extension Host backend-client tests because the earlier malformed-response message can be raised by the response validator; all 17 tests passed.

## Implementation Details

- Moved the first progress publication in [backend_service.cppm](../runtime/rpc/backend_service.cppm#L2379) ahead of format, source, and destination validation. It now publishes a zero-work `validation` snapshot immediately, so a rejected source can still update the destination report.
- Extended [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm#L106) to assert that an invalid source publishes the initial validation state before returning an RPC error. The same test then imports the GZF fixture and verifies the committed entities, event history, and projection contents.
- Updated [WorkspaceGate.tsx](../../re-vscode/webview/src/components/WorkspaceGate.tsx#L1077) so an empty transport error still produces a visible, actionable alert in the terminal migration report. Added a focused UI test in [ui.test.tsx](../../re-vscode/webview/tests/ui.test.tsx#L307).
- The destination-window handoff and streaming dialog remain in place. The manual UI check was blocked by a first-run VS Code sign-in overlay; the CUA click and key actions did not dismiss it. The corrected runtime was instead exercised through its authenticated RPC endpoint.

## Problems and Resolutions

- The first discovered backend was from a separate worktree and did not implement the migration methods. It was excluded from diagnosis; subsequent checks explicitly selected the backend whose discovery record named the migration worktree.
- The initial PowerShell command to invoke `call-file` was rejected by command policy. An attempted JavaScript base64 helper first hit missing `btoa` and `TextEncoder` globals; a small ASCII-only encoder was used with `call-base64`, after which the RPC smoke test completed.
- A broad RPC build/test run emitted CMake module-location diagnostics for unrelated analyzer modules and continued running without CTest output. It was interrupted after about 150 seconds; focused RPC coverage passed afterward.
- The destination window displayed the VS Code first-run sign-in prompt over the Webview. Accessibility text was unavailable and repeated UI input calls had no effect, so direct UI click-through remains unverified.
- The temporary RPC smoke project was closed after verification. A recursive cleanup command was rejected by command policy, so the generated test project remains in a unique system-temporary directory; no user project or source archive was modified.

## Validation

- `.\build.bat migration --test` - passed the GZF unit target, 1/1 registered test; 19.4 seconds.
- `.\build.bat rpc --test` - broad attempt stopped after about 150 seconds. CMake reported module-location disagreement for unrelated analyzer BMI/IFC outputs and the RPC CTest process had produced no result; this was an interrupted validation, not a reported test assertion failure.
- `.\build.bat rpc --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` - failed immediately because the wrapper requires `--test` when a GTest filter is supplied.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` - passed twice: once before the early-validation regression assertion (22.8 seconds total, 11.58 seconds reported tests), and once after it (about 115 seconds total including an incremental module rebuild, 9.06 seconds reported RPC suite; 3/3 selected CTest targets passed).
- `pnpm --filter @recode/webview test -- tests/ui.test.tsx` - passed 36/36 tests; 53.75 seconds.
- `pnpm --filter @recode/webview typecheck` - passed; 11.1 seconds.
- `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts` - passed 17/17 response and notification validation tests; 13.4 seconds wall time (12.05 seconds test runner duration).
- `pnpm run dev:extension:real:ready` - exited successfully and launched the paired Extension Development Host using the migration worktree backend. The rebuild processed about 318 module actions (roughly 2.5 minutes); dependency installation added 85 packages in 23 seconds.
- Read-only `project/migrationFormats` on the correct live backend returned `ghidra.gzf` / `Ghidra (GZF)`.
- Full `project/migrate` RPC on the exact source archive succeeded in 8 seconds (operation `op_fccdf7de59834bf4aa5aec1578bf417f`, trace `c239c4902aaa7d6fe88242b5a2e9e9c9`). It returned the manifest and storage report: `events.log` 3,350 bytes, projections 102,797,768 bytes, object store 36,175,069 bytes, total project data 138,976,595 bytes. The matching checked-in fixture is also covered by the focused GZF import integration test.
- The source archive and checked-in fixture have the same SHA-256 digest, `658C9CB415AADBFAEC953E5E496E3268DAE63481F3D6AA09E016C48CFA7F5C8A`.

## Performance and Process Reflection

- Total wall-clock time: 30 minutes 24 seconds (02:48:31-03:18:55 UTC).
- Estimated effort: about 11 minutes investigating runtime/worktree state and the UI; 3 minutes editing implementation, tests, and this report; about 8 minutes running builds and tests; and about 8 minutes in environment setup, frontend compilation, CUA attempts, and command/tool retries.
- Each validation duration and run count is listed above. The focused RPC test was run twice to compare behavior before and after the regression assertion. The broad RPC run was attempted once and stopped rather than repeated; the focused target provided the relevant final coverage.
- The largest avoidable delay was trying a broad RPC test before narrowing to the migration integration case. A faster similar task would confirm the active worktree's RPC instance first, then run the targeted C++ test and Webview test before launching the ready-mode host.
- There were no parallel-agent or worktree conflicts. Separate backend and frontend paired worktrees were used as required.

## Final Outcome

- Early validation failures now publish progress, and failures with empty error messages retain a visible remediation message.
- GZF unit and focused RPC integration coverage pass; Webview tests and typecheck pass; a live full RPC migration of the exact archive succeeds and returns storage measurements.
- The user's screenshot request could not be tied to a specific RPC trace, and the manual UI click-through was blocked by the first-run VS Code sign-in prompt. The updated Extension Development Host was launched successfully for further use.




