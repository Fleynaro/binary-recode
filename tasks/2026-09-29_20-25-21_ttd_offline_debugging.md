# Execution Report: Offline TTD Debugging

## Task Statement

Implement full offline time-travel debugging through Windows Time Travel Debugging (TTD) traces in a separate paired backend/frontend worktree. The existing VS Code frontend supports online win_dbg_eng launch and attach through DAP, with instruction- and line-granularity stepping. The offline trace workflow should reuse the current debugger integration wherever practical and provide comparable capabilities: thread listing, call stack, breakpoints, variables, and value popups for registers in listings and variables in decompiled code. Add a reverse-navigation control to the debug toolbar.

Provide a trace launch configuration that opens VS Code's native searchable picker over trace files under the user project’s recode/traces directory, including nested folders. Add a file Explorer context-menu command that starts debugging the selected trace. Store traces in the user project's recode/traces alongside generated project artifacts.

Record a TTD trace for services/analyzers/tests/data/test_analyzers_integration.exe and make it available specifically in dev:extension:real:ready without affecting other development modes. Add the needed tests except e2e. Analyze recent commits and current implementation, write and review a detailed English Markdown plan before implementation, then implement the plan. Exercise debugger behavior through the runtime RPC agent using JSON-RPC. Do not add or run e2e tests.

## Execution Timeline

- 2026-09-29 20:25 UTC: Started investigation and created the prescribed paired backend/frontend worktree with the repository scripts. The first script call used the parent directory and failed; the corrected call from the repository root succeeded.
- 2026-09-29 20:26 UTC: Reviewed the recent online debugger commits and current backend/frontend implementation, then wrote and reviewed the detailed plan before changing implementation code. See [implementation plan](2026-09-29_20-25-21_ttd_offline_debugging_plan.md).
- 2026-09-29 20:34 UTC: Implemented recursive trace discovery, native Quick Pick launch, generated trace launch configuration, and Explorer context-menu launch.
- 2026-09-29 20:46 UTC: Added directional replay continue, trace-owned breakpoint routing, expanded x64 registers, TTD stack/symbol support, and trace state handling in RPC.
- 2026-09-29 21:05 UTC: Added the ready-only trace preparation helper and unit coverage. Confirmed the installed TTD recorder can produce the requested trace.
- 2026-09-29 21:18 UTC: Recorded a real trace for the analyzer integration executable and used it for the focused replay tests.
- 2026-09-29 21:30 UTC: Added RPC integration coverage, DAP reverse/step/breakpoint tests, user-project trace-folder creation, and documentation.
- 2026-09-29 21:45–22:10 UTC (approx.): Ran paired frontend/backend checks and started two real-ready extension instances. Live JSON-RPC verification exposed incorrect current-thread flags when no thread had been selected; the implementation and regression tests were updated.
- 2026-09-29 22:10–22:20 UTC (approx.): Re-ran focused replay and RPC coverage, formatter/tidy wrappers, DAP tests, and real-ready RPC checks. Reviewed the diff and added task-specific self-review sections to six module reports.
- 2026-09-29 22:32 UTC: Formatted the task and module review reports, validated their required sections, and recorded final validation status, including the interrupted broad CTest run and its accidentally executed architecture end-to-end target. Final elapsed wall time is approximately 127 minutes.

## Implementation Details

- The reviewed plan is [tasks/2026-09-29_20-25-21_ttd_offline_debugging_plan.md](2026-09-29_20-25-21_ttd_offline_debugging_plan.md). It was written and reviewed before implementation, then updated during implementation with confirmed replay semantics and current-thread behavior.
- The frontend adds recursive .run discovery over workspace folders, native searchable selection, a generated launch entry, an Explorer start command, and trace-aware DAP stepping, breakpoints, reverse control, stop state, and cache invalidation. See the paired worktree [debugTraceCatalog.ts](../../re-vscode/extension/src/debugTraceCatalog.ts), [debugAdapter.ts](../../re-vscode/extension/src/debugAdapter.ts), [extension.ts](../../re-vscode/extension/src/extension.ts), and [trace preparation helper](../../re-vscode/tools/prepare-ready-ttd-trace.mjs).
- The backend adds replay continue-to-breakpoint in both directions, replay breakpoint ownership, stack snapshots and optional symbols using DbgHelp, complete supported x64 register snapshots, current-thread selection, and trace RPC telemetry/state. See [win_ttd.cppm](../services/debugger/win_ttd/win_ttd.cppm), [debugger_sessions.cppm](../runtime/rpc/debugger_sessions.cppm), and [runtime API](../runtime/rpc/API.md).
- The ready launcher records services/analyzers/tests/data/test_analyzers_integration.exe to recode/traces/test_analyzers_integration.run in each fresh dev:extension:real:ready project only. It validates that the .run exists and is non-empty before starting the extension host. The two successful ready runs each generated a Replay-loadable trace. The binary is not checked into Git.
- Added TTD_EXE to the environment table, documenting the optional recorder override; the default remains ttd.exe on PATH.
- Updated the debugger, RPC, integration, and TTD port documentation. Added module-local review addenda for the changed TTD, RPC, core contract, frontend extension, frontend contracts, and tools modules. All six reports document no findings in this task diff.

## Problems and Resolutions

- The initial worktree creation command ran from the wrong directory and failed to resolve the helper script. Retrying from the repository root created both paired worktrees.
- The first native compile found an incorrectly qualified replay address type; the interface was corrected to use recode::core::Address. The next compile found a TTD RegisterContext conversion issue; an explicit conversion to CROSS_PLATFORM_CONTEXT resolved it.
- The first replay test attempt had no TTD_TEST_TRACE configured. After confirming the recorder was installed, a real trace was generated and supplied to the focused test mode.
- The initial frontend typecheck ran before contract generation and reported cascading missing-contract errors. Building contracts first exposed a missing classification for the new trace continue RPC, which was added to the write-operation notification list.
- An early trace recorder helper test had a JavaScript parse error in its test title; the title was corrected and all four helper tests passed.
- Two full frontend unit attempts hit the default five-second timeout in an unchanged WebView test under concurrent load. The test passed in isolation; the full WebView suite then passed with a 15-second timeout.
- Running format.bat all touched formatting in two unrelated C++ files and reordered the Windows/DbgHelp include sequence. The unrelated file edits were restored; a comment preserving the required include ordering fixed the actual TTD compile issue. The feature-local debugger and RPC formatting wrappers were then run.
- The initial real-ready RPC thread listing marked all threads current when the cursor's default thread had not been selected explicitly. The provider now defaults to the replay cursor thread, and tests assert exactly one current thread.
- The full build mode initially reported Access denied while the ready test host held the backend output DLL open. Stopping the task's own test host released the file; native compilation then completed and CTest started.
- The backend worktree has no locally installed Prettier executable. Its first targeted report-formatting command failed in under one second with “Command prettier not found”; the paired frontend workspace's Prettier executable formatted and then checked the task reports and all six module review reports successfully.
- A broad build.bat all command launched architecture_end_to_end_tests before the no-e2e restriction was noticed. That native target passed, after which the remaining CTest run was interrupted at 50/56 tests. No VS Code/browser e2e suite was added or run. This was an accidental partial violation of the requested test boundary and is reported explicitly.
- The root pnpm format:check is not clean because it includes task reports and one older unrelated report. Changed source files and this task's reports were checked with targeted formatter commands.

## Validation

### Native backend

- build.bat ttd_replay --clean: first compile attempt failed after about 45 seconds on the replay address namespace issue.
- build.bat ttd_replay without TTD_TEST_TRACE: compilation succeeded, but its integration test failed because the required real trace was absent. This was an expected fixture-setup failure.
- build.bat ttd_replay with TTD_TEST_TRACE set to the generated real trace: passed after the fixes; the final run took about 12.3 seconds. The focused replay test mode was run multiple times, including after final formatting and the current-thread fix.
- build.bat rpc --gtest_filter=BackendServiceIntegrationTest.RecordedTraceRpcSupportsReplayInspectionAndContinue with the real trace: passed after final code changes; one selected CTest entry passed.
- A broad build.bat rpc run was interrupted after several minutes because it had entered the wider integration suite; the focused filtered RPC command above passed.
- build.bat all compiled native targets after releasing the ready host's file lock, then began 56 CTest entries. At 50/56 completed, the run was stopped to prevent further e2e tests. One native architecture_end_to_end_tests target had already passed accidentally. The full build-and-test mode therefore did not complete.
- format.bat debugger and format.bat rpc completed. format.bat all was run once, and its two unrelated source changes were restored after inspection.
- tidy.bat debugger --check passed but skipped all 18 translation units due the wrapper's MSVC module-import limitation. tidy.bat rpc --check passed with one translation unit processed and 22 module consumers skipped.

### Frontend and tools

- pnpm build:contracts: passed.
- pnpm --filter recode-vscode typecheck: passed after adding the trace continue RPC classification.
- pnpm lint: passed. Focused ESLint and Prettier checks on changed frontend files also passed.
- pnpm --filter recode-vscode test: passed, 59/59 tests, including DAP reverse continue, Step Back, Step Over/Out, source breakpoints, recursive trace discovery, and launch configuration coverage.
- Full WebView unit suite: passed, 203/203 with a 15-second timeout in 139.01 seconds. Two earlier attempts using the default timeout failed only on an unchanged slow test under load; that test passed alone.
- node --test tools/prepare-ready-ttd-trace.test.mjs: passed, 4/4. An earlier attempt failed on the test title parse error and was rerun after correction.
- pnpm test:unit was attempted twice; both attempts hit the unchanged WebView test's default timeout. The helper/tool tests passed in both root runs. The full extension and WebView suites passed separately afterward with the adjusted WebView timeout.
- pnpm format:check: failed because task Markdown files, including this task's reports, and one older unrelated task report were not formatted under the root-wide policy. Targeted formatting/checks passed after formatting this task's Markdown, all six module review reports, and changed source files. The backend-local Prettier attempt failed because that checkout does not install Prettier; using the paired frontend workspace's Prettier succeeded.

### Runtime RPC and ready-only trace

- pnpm dev:extension:real:ready: passed twice. Both runs recorded a fresh real TTD trace under that ready project's recode/traces directory. Other launcher modes were not changed to record traces.
- Through runtime/rpc/rpc-agent.bat, discovered and explicitly selected the task's live ready backend, then exercised debug/trace/open, state, threads, registers, stack, modules, memory read, breakpoint installation, forward continue to an execute breakpoint, reverse continue to the trace boundary, and close. Verified x64 registers R8–R15, a fixture_entry call-stack frame, exactly one current thread, and clear read-only errors for memory writes. No bearer tokens were exposed.
- git diff --check in both worktrees: passed; only line-ending conversion warnings appeared.

### E2E boundary

- No VS Code/browser e2e suite was added or run.
- One native CTest target named architecture_end_to_end_tests ran and passed because build.bat all starts it; the run was stopped immediately after detecting this and before the remaining test targets. This accidental execution is also recorded in the affected module review reports.

## Performance and Process Reflection

Total wall-clock duration was approximately 127 minutes from 2026-09-29 20:25 UTC through 22:32 UTC. Estimated wall time by phase: 22 minutes for repository/commit investigation and plan review; 52 minutes for implementation and code review; 44 minutes for builds, tests, and live RPC validation; and 9 minutes for final reports and diff review. These are rounded elapsed-time estimates, not CPU time. Focused compile/test runs generally took seconds to tens of seconds. The full WebView suite took 139.01 seconds; the broader native CTest run took several minutes before interruption.

The fastest feedback came from focused TTD replay and filtered RPC modes, targeted frontend DAP/catalog tests, and the helper unit suite. The full WebView suite was run once with an increased timeout after two timeout-only runs. The broad C++ mode was run once for final integration validation; this was too broad for the user's no-e2e boundary because its CTest list included architecture_end_to_end_tests. The broad RPC mode was interrupted and replaced by a focused test. The root formatter was run once too broadly, touching two unrelated files that were restored. Tidy was run once for each changed C++ module and reported its documented module-import skips.

Time lost to retries/setup was about 12 minutes: correcting the initial worktree path, resolving the first native compile errors, rebuilding contracts, fixing a test title, rerunning the slow WebView suite with a larger timeout, resolving the ready-host file lock, and stopping the broad CTest. No parallel agents or worktree conflicts occurred. A similar task would be faster by checking available CTest names before invoking an all-mode under a no-e2e constraint, using only the feature formatter selectors from the start, and running the slow WebView suite with a project-appropriate timeout when native builds are active.

## Final Outcome

Implemented the offline TTD replay path in a separate paired worktree. Users can choose traces through a recursive native Quick Pick, start a selected .run file from the Explorer, navigate forward and backward, step at instruction or line granularity, inspect threads/registers/stack/modules/memory, and use mapped source/instruction breakpoints and existing variable/value projections. Real-ready launches now record the analyzer integration fixture under recode/traces; this behavior is isolated to dev:extension:real:ready.

Focused native, frontend, tooling, and live JSON-RPC validation passed. The complete native all-mode test run remains incomplete: 50/56 CTest entries finished before interruption, and architecture_end_to_end_tests accidentally ran and passed. No VS Code/browser e2e suite was run.

Known unsupported cases are TTD replay outside Windows x64, data breakpoints, trace memory writes, and asynchronous replay event queues. Stack frame names depend on available DbgHelp/unwind metadata and PDBs. These constraints are described in the debugger port documentation.

Implementation worktrees are the paired backend/frontend task worktrees. No changes were committed.
