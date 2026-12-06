# Task Execution Report: Queued Function Assembly Materialization

## Task Statement

Add a queued RPC command that materializes `.asm` files for every function without decompiling functions and without materializing `.h` or `.cpp` files. Write the `.asm` files into the same folders used by the existing function-source flow. Add a button for this command to the Task Queue frontend. Run the `dev:extension:test_analyzers_integration_no_pdb` profile and verify the queue execution, the generated function `.asm` contents, and the corresponding Grafana traces. Fix any failures found during validation.

The user supplied two screenshots. The first showed the Task Queue page and its available action cards, with an arrow identifying the area for the new action. The follow-up screenshot showed `recode/functions/__FrameHandler3/FUN_140006420/FUN_140006420.asm` containing only the file header, MASM helper macro, and `END`, with no function body. This exposed that the initial implementation produced empty assembly skeletons.

## Execution Timeline

- 2026-12-05 23:54:09 UTC: Started the task, created this report and goal, and inspected repository instructions and RPC/source-refresh code.
- 2026-12-05 23:57 UTC: Confirmed `regenerateAllSources(masmOnly: true)` also regenerates PE-section `.asm/.inc`; selected a separate queued scope for function companions only.
- 2026-12-06 00:00–00:12 UTC: Implemented the queued RPC, durable coordinator scope, protocol/client contracts, frontend action, and initial tests. Fixed an indexing-readiness race in the RPC integration fixture and added coordinator dispatch for the new scope.
- 2026-12-06 00:16–00:23 UTC: Ran the requested no-PDB profile and checked backend readiness. The command admitted and completed, but the first output review did not yet catch that function ownership rows were absent.
- 2026-12-06 00:34 UTC onward: Added the Task Queue button and its validator/tests. Traced the initial live run in Grafana; found `function_count=343`, `owner_count=0`, and `staged_file_count=0`. Enabled generated-source layout preparation for the assembly-only scope.
- 2026-12-06 00:50–01:05 UTC: Re-ran the profile, found that workers required C++ linker metadata, and enabled deterministic private address-based link names for assembly-only generation. Confirmed this produced 343 files, then inspected them and found their bodies were still suppressed by the MASM renderer.
- 2026-12-06 01:10 UTC: Added explicit retention for private function bodies and a focused MASM regression test.
- 2026-12-06 01:12–01:14 UTC: `source_materialization` focused test build passed, including the new test.
- 2026-12-06 01:14–01:18 UTC: Re-ran `pnpm dev:extension:test_analyzers_integration_no_pdb`; build and isolated VS Code launch succeeded. The imported project reported ready with 343 indexed functions. The new RPC queued task #256, and the coordinator plus all 343 companion tasks completed.
- 2026-12-06 01:18 UTC: Inspected all output files and Grafana coordinator/worker traces. Verified 343 `.asm` files, 343 procedure bodies, 11,082 instruction lines, no empty bodies, and no `.cpp`/`.h` under the generated function tree. Ran the frontend button test and `git diff --check`.

## Implementation Details

- Added `taskQueue/regenerateAllFunctionAssembly` as a durable asynchronous source-refresh task. It pages indexed function ownership, prepares normal source-layout metadata, and enqueues MASM companion workers without scheduling decompilation, publishing `.h`/`.cpp`, or generating PE-section assembly artifacts.
- Added assembly-only layout preparation in [project_session.cppm](../runtime/project/project_session.cppm) and publication metadata in [backend_source_rpc_publication.cppm](../runtime/rpc/backend_source_rpc_publication.cppm). Assembly-only workers use deterministic private address-based link names and do not request missing C++ linker identities in [backend_source_rpc_masm.cppm](../runtime/rpc/backend_source_rpc_masm.cppm).
- Fixed empty assembly output by adding `emit_private_definition` to MASM functions. The renderer now retains explicitly requested private bodies even when no other function references them. Assembly-only workers enable this flag while keeping those definitions private. Added a regression test in [masm_materialization_tests.cppm](../services/source_materialization/tests/masm/masm_materialization_tests.cppm).
- Added the Task Queue action and acknowledgement handling in the frontend: [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx), [rpcClient.ts](../../re-vscode/webview/src/lib/rpcClient.ts), and tests in [taskQueueViewer.test.tsx](../../re-vscode/webview/tests/taskQueueViewer.test.tsx) and [rpcClient.test.ts](../../re-vscode/webview/tests/rpcClient.test.ts).
- Updated backend protocol routing, Python/TypeScript contracts, generated client metadata, and API docs. The RPC implementation and expected bounded behavior are described in [API.md](../runtime/rpc/API.md).
- The final live project was `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-EutT0s`. Its function output directory contained 343 `.asm` files totaling 1,396,218 bytes. Every file had a `PROC` body with at least one decoded instruction line; aggregate instruction-line count was 11,082. Grouping all files by extension returned only `.asm`; there were no `.cpp` or `.h` files in `recode/functions`.
- Grafana Tempo coordinator trace `56771fc6bb405626572171787d528b20` contained 244 spans with zero error-status spans. Its `source.refresh.function_file_owners` span staged 343 files for 343 functions. A representative worker trace `4d18e4355ad26f2ab0a9316362b67313` contained 97 spans and zero error-status spans; it captured 15 instructions / 50 bytes, rendered one function with zero diagnostics, and published a 2,372-byte `.asm` artifact.

## Problems and Resolutions

- First live run completed but generated no function companions. Grafana showed zero file owners because the assembly-only coordinator skipped generated-source layout preparation. Enabled indexed layout preparation for this mode without invoking the C++ publisher.
- The next run created 343 artifacts but assembly-only workers attempted to load linker identities created by C++ materialization. Added a mode-specific path using deterministic private address-based names, with referenced functions handled the same way.
- The next file inspection showed boilerplate-only `.asm` output even though Grafana recorded 15 captured instructions. MASM intentionally retained private bodies only when referenced as operands. Added explicit private-body retention for assembly-only calls and a regression test. The subsequent complete profile output contained procedure bodies and instructions in every file.
- One repeat of the profile could not replace the running `recode-backend.exe`/`abseil_dll.dll`; the OS returned access denied. Stopped the backend process launched by this task before rebuilding, then reran the exact profile successfully.
- An earlier full `recode_project_tests` run (130.64 s) had 1 failure among 51 tests: `ProjectRuntimeTest.LegacyAnalyzerEntitiesArePromotedAndStable`. It was run while the profile backend was active. The focused source-materialization regression and final live RPC run passed; no project-test failure was observed in the targeted behavior. The later focused MASM command overwrote CTest's `LastTest.log`, so the detailed failure text is not retained.
- The initial webview test selection had one unrelated existing task-history search timeout while the new RPC validation and button tests passed. The narrowed button test passed again after the final profile build.
- A first MASM backend compile used `function.entry`, but `FunctionSnapshot` exposes `function.key.entry`; corrected the field reference and rebuilt successfully. The profile rebuild recompiled 649 native build steps after the shared materialized-file interface had changed.
- Whole-file `clang-format --dry-run --Werror` reported repository-wide formatting differences on untouched module content and was not used as a formatter. `git diff --check` passed in both repositories.

## Validation

- Passed focused backend regression and build:
  - `./build.bat source_materialization --test --gtest_filter=MasmMaterialization.EmitsRequestedPrivateFunctionBodiesWithoutMakingThemPublic` — 1/1 test passed; 0.05 s CTest runtime, about 80 s including incremental build/configure.
- Passed requested profile:
  - `pnpm dev:extension:test_analyzers_integration_no_pdb` from `C:\RE\re-vscode` — exit code 0; frontend production build, no-PDB real backend build, packaging, migration, and isolated VS Code Extension Development Host launch succeeded.
- Passed live project checks using `rpc-agent.bat` against the profile backend:
  - `project/status`: project open, `analysisStatus=ready`, `analysisComplete=true`.
  - `taskQueue/status`: function indexing ready, 343 functions, no running or failed tasks.
  - `taskQueue/regenerateAllFunctionAssembly`: returned task ID 256.
  - `taskQueue/list`: coordinator #256 completed with 343 total items; child tasks #257–#599 completed. Querying failed companion tasks returned an empty page.
  - Disk inspection: 343 `.asm` files, all with a `PROC` and instruction body; no `.cpp` or `.h` files in the function output tree.
- Passed Grafana Tempo checks on datasource `tempo`: coordinator and representative worker traces both have zero error spans; the worker trace confirms 15 captured Listing instructions and successful artifact publication.
- Passed frontend action test:
  - `pnpm --filter @recode/webview test -- taskQueueViewer.test.tsx -t "queues function assembly without starting project decompilation"` — 1 passed, 12 skipped, command exit code 0; Vitest reported 16.12 s.
- Earlier focused RPC contract test passed:
  - `pnpm --filter @recode/webview test -- rpcClient.test.ts -t "validates the function assembly regeneration acknowledgement"`.
- `git diff --check` passed in both `C:\RE\re` and `C:\RE\re-vscode`.
- One earlier focused frontend command, `pnpm --filter @recode/webview test -- taskQueueViewer.test.tsx rpcClient.test.ts`, had 41 passing tests and one unrelated existing task-history-filter timeout at 5 s. It was not repeated as a full two-file suite; the new button test was rerun narrowly.

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 1 hour 24 minutes, from 2026-12-05 23:54:09 UTC through 2026-12-06 01:18 UTC.
- Estimated active investigation/editing and review: 25–30 minutes. Native/frontend build and test waits: approximately 30–35 minutes. Profile setup, repeated project migrations, diagnostics, and command/tool retries account for the remainder. These categories are estimates from command durations and timestamps.
- Build/test waits included the failed full project test run (130.64 s), the focused source-materialization rebuild/test (about 80 s), and the final no-PDB profile build/package/start (about 3 minutes). The profile command was run three times overall: initial run exposed missing ownership; one retry was blocked by a live backend file lock; final run passed after fixes.
- Native builds were limited to source-materialization during the final regression iteration, then the requested profile's real-backend build. The broad project suite was not rerun after identifying its unrelated failure; live queue execution and focused renderer coverage directly exercised the changed behavior.
- No parallel agents or worktree conflicts occurred. There were repeated build/profile cycles because a status-only check was insufficient to detect missing artifact ownership and later empty MASM bodies. A future test should assert nonempty `.asm` bodies and inspect generated file contents as part of the integration fixture before relying on task completion counters.
- Free space was checked before and during final artifact generation; the drive had several GiB free before the final import, and the imported profile output was about 1.4 MB of assembly. No task-generated project output was deleted.

## Final Outcome

- Added the queued backend RPC and Task Queue button for function-only assembly generation.
- Fixed both causes of missing output: absent source-layout ownership and private bodies being dropped by the renderer.
- The final requested no-PDB profile and live queue run passed. All 343 functions produced nonempty `.asm` files in the existing function folders; no `.h`/`.cpp` were materialized and no decompilation was queued.
- Focused MASM and frontend button tests passed. Grafana confirmed successful coordinator and worker execution without error spans.
- Remaining unrelated validation item: one legacy project test failed in an earlier broad run while the profile backend was active. The focused checks and requested end-to-end profile passed; retain the failure as a follow-up for a separate reproducible project-test run.
