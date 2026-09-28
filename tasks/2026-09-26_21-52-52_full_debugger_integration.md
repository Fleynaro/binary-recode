# Full Debugger Integration — Execution Report

## Task Statement

Implement the existing Windows live debugger and recorded-trace debugger as end-to-end features in the backend runtime and the VS Code extension. Expose debugger operations through the same runtime HTTP JSON-RPC server and rpc-agent access path already used by the backend. Support multiple independent launch and attach sessions at once, including repeated launches of the same executable. Expose process discovery, session lifecycle, process and thread state, modules, registers, stack, memory, symbols, events, stepping, breakpoints, watchpoints, and offline trace navigation through typed RPC methods.

Integrate the backend through VS Code's native Debug Adapter Protocol and standard Debug UI. Use native launch/attach configurations and a searchable process picker where VS Code has no suitable PID selector. Do not build a custom debugger webview.

Translate runtime virtual addresses to the analyzed PE's preferred image addresses only when the loaded module identity and bounds validate. Resolve exact mapped instructions through the existing bidirectional assembly/generated-C++ source map. In the Code/Data Listing, reveal and highlight the current instruction and display the corresponding generated C++ file and line. Show live register samples in the existing hover popup with raw bytes and useful labeled interpretations such as hexadecimal, signed/unsigned decimal, floating-point, and vector lanes.

The user requested careful investigation, a Markdown plan, critical review of that plan before implementation, broad relevant tests, and complete implementation. Work must happen in a paired isolated backend/frontend worktree. Do not run real frontend E2E tests.

## Execution Timeline

- 2026-09-26 21:52:52 UTC: Started the task and created this execution report before implementation. Inspected repository instructions, worktree tooling, runtime RPC dispatch, live and TTD debugger contracts, existing debugger tests, generated source maps, listing breakpoints/register hover, and VS Code extension structure.
- 2026-09-26 21:53 UTC: Created the paired backend/frontend worktrees with scripts/create_agent_worktree.bat.
- 2026-09-26 22:01 UTC: Wrote and critically reviewed the initial [debugger integration plan](2026-09-26_22-01-44_debugger-integration-plan.md) before implementation.
- 2026-09-26 22:25–22:31 UTC: Configured a separate preserved C++ build directory after finding the inherited build cache pointed at the source checkout. Fixed three initial RPC compilation issues involving std::expected construction, an exported namespace alias collision, and mutating helpers incorrectly marked const.
- During multi-session integration, an actual second live launch showed that independent in-process DbgEng sessions can block inside process creation. Reassessed the architecture and amended the plan: one private worker process now owns each live DbgEng session while the main backend remains the single HTTP/RPC server.
- 2026-09-27: Added session readiness publication and safe worker-close lifetime handling after self-review exposed races between launch enumeration and event delivery/close. Added worker publication beside the backend executable and wide DbgEng launch support for working directory, arguments, and environment overrides.
- 2026-09-27: Integrated the typed RPC debugger API, source-address resolution, inline DAP adapter, native process/trace selection, active debug state, instruction mapping, register hover formatting, and session breakpoint synchronization.
- 2026-09-27: Critical review found listing breakpoints were only reaching the active session. Updated the plan and implementation to synchronize each toggle to all open live ReCode DAP sessions whose loaded module matches the analyzed executable, with rollback on partial failure.
- 2026-09-27 01:48 UTC: Final backend build and full CTest run completed successfully: 56/56 targets passed.
- 2026-09-27 02:03 UTC: Finished initial frontend focused validation and module-local self-review reports. A subsequent critical review found and fixed the native attach process-discovery gap, then repeated final backend and frontend checks.
- 2026-09-27 02:10–02:23 UTC (approximate): Replaced unattached-engine process enumeration with a bounded Windows Toolhelp snapshot, added the HTTP-mode self-PID regression, corrected Windows SDK header ordering, and reran the focused debugger RPC case plus the complete C++ suite.
- 2026-09-27 after 02:23 UTC: Started the real backend with an ephemeral loopback HTTP port and used `rpc-agent.bat` for process discovery, live launch/close, attach/detach, and session cleanup. The smoke passed with backend exit code zero after configuring its .NET harness to avoid an empty-stdin UTF-8 BOM.

## Implementation Details

### Backend RPC and session isolation

Added typed debugger RPC methods in [debugger_sessions.cppm](../runtime/rpc/debugger_sessions.cppm) and documented them in [API.md](../runtime/rpc/API.md). The API covers capabilities, process enumeration, launch, attach, trace open, per-session close, session/thread/register/stack/module inspection, memory read/write, symbol resolution, continuation and pause, step variants, code/data breakpoints, event retrieval, and TTD trace position/seek/step/watchpoint operations.

Each live launch or attach receives a separate opaque session ID and a private stdio-only debugger worker process. The main backend proxies that session over framed JSON-RPC, correlates responses, forwards asynchronous events, and keeps the only HTTP listener and discovery entry. Continuation acknowledges promptly so another request can pause or inspect a running target. HTTP clients poll session events; stdio clients receive debug/event notifications. Trace sessions use the in-process TTD replay adapter and report unavailable runtime capabilities through diagnostics.

The worker transport is implemented in [debugger_worker.cppm](../runtime/rpc/debugger_worker.cppm) and [debugger_worker_main.cpp](../runtime/rpc/debugger_worker_main.cpp). [CMakeLists.txt](../runtime/rpc/CMakeLists.txt) and [build.bat](../build.bat) build and publish the helper beside the backend. [backend_service.cppm](../runtime/rpc/backend_service.cppm) routes debugger calls outside the project-wide service lock and shuts down sessions before service teardown.

On Windows, `debug/processes` uses a bounded Toolhelp snapshot instead of querying targets in a fresh DbgEng session. It returns PID, UTF-8 image path (or the executable name when path access is denied), an empty command line, and `unknown` state until a debugger session observes the process. The native picker filters by process name or PID and displays the image path and PID. The RPC integration test in [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm) asserts that the HTTP-mode dispatcher lists its own PID, then exercises two launches of the same debuggee, a third attached target, session enumeration during launch, events, stepping, registers, independent close behavior, detach/terminate defaults, and breakpoint-owner deduplication. A new attach fixture is in [debugger_attach_debuggee.cpp](../runtime/rpc/tests/debugger_attach_debuggee.cpp).

### Address mapping and generated source

Project state now carries the parsed PE preferred image base independently of the legacy listing imageBase field; see [project_state.cppm](../runtime/project/project_state.cppm) and [project_session.cppm](../runtime/project/project_session.cppm).

The frontend mapper in [debuggerAddressMapping.ts](../../re-vscode/extension/src/debuggerAddressMapping.ts) uses 64-bit BigInt arithmetic and exact normalized executable-module identity. It translates runtime VA to RVA to preferred image VA after bounds checks, and reverses that mapping for breakpoints. The DAP adapter then resolves exact static instruction addresses through the existing source-map APIs to generated C++ files and lines.

### Native VS Code DAP and listing UI

The inline [debugAdapter.ts](../../re-vscode/extension/src/debugAdapter.ts) provides native launch, attach, trace replay, threads, stack frames, register variables, memory, continue/pause/step/step-back, source/instruction/data breakpoints, and disconnect/terminate behavior. [debugConfiguration.ts](../../re-vscode/extension/src/debugConfiguration.ts) adds native executable/trace pickers and a searchable process Quick Pick with PID and command details.

Listing breakpoint changes are persisted and routed through [debuggerBreakpointRouting.ts](../../re-vscode/extension/src/debuggerBreakpointRouting.ts) to all open live ReCode sessions for the analyzed executable. Session groups remain separate and duplicate engine addresses are deduplicated. A partial install is rolled back across DAP sessions and project persistence. Newly created sessions restore enabled persisted listing markers before execution. Sessions debugging another executable skip process installation.

The extension sends the active DAP session state into the existing listing store. [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx) shows the generated C++ location, reveals the mapped instruction, and highlights its row in red. Its existing register hover now includes sampled raw hex, signed and unsigned decimal, floating-point interpretations, and vector lanes when byte order and width permit. Unknown byte order never produces guessed numeric values.

### Documentation and review artifacts

Updated the runtime RPC API and module documentation, debugger and project documentation, extension README and backend integration reference. Added the required module-local self-review reports:

- [runtime/rpc/REVIEW_REPORT.md](../runtime/rpc/REVIEW_REPORT.md)
- [runtime/project/REVIEW_REPORT.md](../runtime/project/REVIEW_REPORT.md)
- [win_dbg_eng/REVIEW_REPORT.md](../services/debugger/win_dbg_eng/REVIEW_REPORT.md)
- [contracts/REVIEW_REPORT.md](../../re-vscode/contracts/REVIEW_REPORT.md)
- [extension/REVIEW_REPORT.md](../../re-vscode/extension/REVIEW_REPORT.md)
- [CodeDataListing/REVIEW_REPORT.md](../../re-vscode/webview/src/components/REVIEW_REPORT.md)

## Problems and Resolutions

- The inherited C++ build cache pointed to the source checkout. Configured RECODE_BUILD_DIR to an isolated worktree build directory before compiling.
- The first RPC compile failed on std::expected error construction, then on a namespace alias collision, then on const qualification. Corrected all three. The first three builds failed after approximately 52, 19.3, and 11.9 seconds; the fourth compile/link completed in 21.2 seconds.
- Multiple independent DbgEng instances in one process did not meet the concurrent-launch requirement. Switched to one private worker process per live session and verified two launches plus attach can coexist through one backend RPC server.
- DbgEng initially rejected working-directory and environment launch options. Implemented the wide process-creation path, UTF-8/UTF-16 conversion, command-line quoting, and validated environment-block construction. Added a core contract test.
- Self-review found an enumeration race while a worker launch was initializing. Added an atomic ready publication point and an integration scenario that enumerates while launch is pending.
- Self-review found a worker could be released on its own notification reader thread during concurrent close. Close now copies the worker handle under the record lock and performs shutdown/join from the RPC caller thread. The integration test verifies closing one of several sessions leaves the others available; deterministic scheduling of every reader/close interleaving remains untested.
- Final listing-breakpoint review found current sessions could diverge. Broadcast to all matching live sessions and added tests for successful fan-out and rollback after one session rejects installation.
- The first TypeScript version attempted to use a VS Code debug.sessions collection not present in the supported API. Track DebugSession objects using start/terminate lifecycle events instead. A Thenable/Promise mismatch and an unsafe-return lint error were corrected with an awaited adapter callback. Final extension typecheck, build, unit tests, and lint passed.
- The whole-repository Prettier check reported pre-existing formatting issues in unrelated report/task documents. Formatted and checked the changed frontend source set directly; all changed source files pass. C++ formatting used the repository wrappers.
- The final process-picker review found that a new, unattached DbgEng context has no target processes to enumerate, leaving native Attach with an empty list. Replaced that lookup with Toolhelp32 process enumeration, limited-rights image-path queries, UTF-8 conversion, deterministic sorting, and a 16,384-process response bound. The first two compile attempts failed because clang-format restored alphabetical `tlhelp32.h`-before-`windows.h` ordering; using the SDK's `Windows.h` spelling preserves the required header order. A PowerShell-invoked batch wrapper also returned a command-not-found error after linking; rerunning via `cmd /c build.bat rpc_debugger` passed the focused live test. The focused test asserts the local PID is discoverable and that its state is `unknown`.
- The first live HTTP smoke correctly rejected the three-byte UTF-8 BOM that Windows PowerShell 5.1's default redirected `StandardInput` writer emitted on an otherwise empty stream. An attempted transport workaround did not address the harness preamble and was reverted. Selecting `UTF8Encoding(false)` for the smoke harness removed the BOM; the final smoke passed process discovery, launch, attach, detach, cleanup, and backend exit code zero. No transport change was retained for this harness-only issue.
- The first full C++ test output was too large to retain in the tool result, and a later ctest -N inventory query overwrote CTest's temporary last-run log. Re-ran build.bat all with a captured temporary log; the final result is recorded below.
- clang-tidy wrappers completed but skipped MSVC module consumers because the available IFC module artifacts are not supported by the configured clang-tidy version. MSVC builds and tests provide the available validation for those sources.
- After validation, recursive removal of the generated build-debugger directory was denied by the command execution policy even after its resolved path was verified inside the worktree. I kept the local build artifacts and final log so the successful result remains inspectable; git status reports build-debugger as untracked.

## Validation

### C++ build and tests

| Command or check | Runs and result |
|---|---|
| build.bat rpc --clean --no-test / incremental retries | Four compile/link attempts: first three failed at 52.0 s, 19.3 s, and 11.9 s on the source issues above; the fourth passed at 21.2 s. |
| build.bat debugger | Focused debugger CTest target passed 1/1, including launch-option contract coverage. Exact wrapper duration was not retained. |
| build.bat rpc | Earlier RPC suite passed 39/39 tests in 252.27 s, before the final worker-close lifetime refinement. |
| build.bat rpc_debugger | Focused concurrent launch/attach/breakpoint RPC test passed after the final registry and worker-lifecycle fixes; the test itself took about 1.0 s and the wrapper took about 31 s. |
| build.bat all | The final full build after process discovery passed all 56/56 registered CTest targets. CTest reported 274.56 s; wrapper duration was approximately five minutes. The build also published the debugger worker beside recode-backend. See [`build_all_final.log`](../build-debugger/Testing/Temporary/build_all_final.log). Earlier full runs passed before the final process-enumeration change. |
| build.bat rpc_debugger | Final focused rerun passed the concurrent launch/attach/process-discovery integration test 1/1; the test took 1.156 s and the GoogleTest process reported 3.569 s total. The successful wrapper invocation used `cmd /c` and took about 36.2 s. See [`rpc_debugger_final.log`](../build-debugger/Testing/Temporary/rpc_debugger_final.log). |
| Live HTTP and rpc-agent smoke | Passed in 4.43 s using `powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File build-debugger\Testing\Temporary\debugger_http_agent_smoke.ps1`. Started a separate backend with an ephemeral loopback listener; `rpc-agent.bat discover`, `debug/processes`, `debug/launch`, launch close, `debug/attach`, detach, empty `debug/sessions`, and backend exit code 0 all passed. The retained script and logs are under [`Testing/Temporary`](../build-debugger/Testing/Temporary/debugger_http_agent_smoke.log). |
| format.bat rpc and format.bat debugger | Both repository format wrappers passed once. |
| tidy.bat rpc --check | Passed once; analyzed one available file and skipped 20 MSVC module consumers. |
| tidy.bat debugger --check | Passed once; analyzed zero module consumers and skipped 18 module consumers plus two fixtures because of IFC support limits. |
| git diff --check | Final checks passed in both worktrees. Git emitted only line-ending normalization warnings. |

### Frontend builds and tests

| Command or check | Runs and result |
|---|---|
| pnpm install --frozen-lockfile | Passed once in about 20 s. |
| Contracts typecheck and build | Each passed once in about 2 s. |
| Extension typecheck | Final pass after the process-picker change took 2.24 s. During implementation, two attempts exposed the unsupported sessions collection and Thenable return type; both were corrected. |
| pnpm --filter recode-vscode build | Final pass after the process-picker change took 4.84 s; earlier builds passed as well. |
| pnpm --filter recode-vscode test | Ran four times; the final pass after process-picker changes passed 20/20, including listing breakpoint fan-out and rollback, in 2.72 s. Earlier runs passed 18/18 or 20/20 as tests were added. |
| pnpm lint | Final root ESLint pass after process-picker changes took 22.35 s. Seven runs were made across implementation: earlier failures surfaced DAP lint issues that were corrected. |
| Webview typecheck | Passed twice; final run took 4.89 s. |
| Full webview Vitest suite | Passed 20 files and 149 tests in 62.26 s. |
| Focused CodeDataListing Vitest | Passed 27/27 tests twice; the final run took 44.57 s including startup and environment setup. |
| Targeted Prettier check | Final check across changed TypeScript/TSX/JSON files passed. |
| cmd /c format.bat rpc | Final RPC formatting wrapper passed after the Windows SDK include-order correction; it formatted 21 files in 1.95 s. |
| cmd /c tidy.bat rpc --check | Final check passed in 4.83 s; clang-tidy processed one file and skipped 20 MSVC module consumers because of IFC support limits. |
| Full pnpm format:check | Failed once on unrelated/pre-existing report and task-document formatting. The changed frontend source set was formatted and its targeted check passed afterward. |
| Real frontend E2E | Not run, as explicitly requested. |

The backend HTTP RPC integration test exercises Server's HTTP-mode JSON-RPC dispatcher. A separate live smoke opened a loopback TCP listener, selected it through rpc-agent.bat discover, and executed process-list, launch, attach, close, and detach calls over HTTP. The user explicitly excluded real frontend E2E, so no headed VS Code GUI session was launched. The generated isolated build-debugger directory remains as an untracked local build artifact because the execution policy blocked recursive cleanup.

## Performance and Process Reflection

- Total wall-clock task duration: approximately 5 hours 14 minutes, from 2026-09-26 21:52:52 UTC through final reporting at approximately 2026-09-27 03:06 UTC.
- Estimated effort by milestone: investigation and design about 50 minutes; implementation and documentation about 2 hours 35 minutes; build/test execution and tool waiting about 1 hour 23 minutes; final review and reporting about 26 minutes. These are approximate wall-time allocations; test waits overlapped documentation and review work.
- Longest focused backend test run: RPC CTest at 270.13 s in the final suite. Final full CTest run: 274.56 s; wrapper duration was approximately five minutes.
- The initial RPC compilation needed four attempts and cost 104.4 s total. The first three failed on code issues; the fourth passed.
- The full all-target build/test was invoked three times: the original output log was later overwritten by a test-list query, the captured rerun passed before the process-discovery addition, and the final post-addition run passed 56/56 in 274.56 s. Preserving the first full-run log before querying test registration would have avoided one repeat; the final repeat was required to validate the process-enumeration change.
- The last RPC wrapper needed two compile retries (10.6 s and 9.65 s) while correcting Windows SDK include ordering, followed by one PowerShell-launched wrapper failure after linking; invoking it explicitly through `cmd /c` passed in about 36.2 s.
- A `build.bat rpc_debugger --no-test` attempt exited in 4.67 s because disabling tests removes the `recode_runtime_rpc_tests` target. One test-enabled invocation with a relative custom build path linked but could not launch its target; using an absolute `RECODE_BUILD_DIR` fixed the wrapper path. The final focused rebuild/test and live HTTP smoke both passed.
- The first two live-smoke exits were harness failures from an emitted UTF-8 BOM; they took 4.55 s and 4.60 s and did not indicate a product transport regression. One `build.bat rpc_debugger --no-test` attempt exited in 4.67 s because disabling tests removes the `recode_runtime_rpc_tests` target; the test-enabled wrapper is required. Two invocations with a relative custom build directory linked successfully but could not launch the target because the wrapper re-entered that relative path; setting `RECODE_BUILD_DIR` to an absolute path fixed it. The final live smoke passed in 4.43 s with a BOM-free redirected stream.
- Frontend feedback remained focused: extension unit tests, typechecks, lint, focused listing tests, and one complete webview unit suite. No real frontend E2E was run.
- Seven root lint runs were made, with the final one passing after earlier DAP and routing errors were corrected. The final extension test suite ran four times; the final suite includes 20 passing tests. The focused listing component suite ran twice and passed 27 tests each time.
- No agents or parallel worktrees were used. The paired worktree script created the required repositories; there were no worktree conflicts or duplicated implementation.
- A faster similar task would capture full test output in a retained worktree-local log on the first run, avoid ctest -N after a full CTest run unless the prior log has been copied, and prototype one concurrent DbgEng target before committing to an in-process ownership model.

## Final Outcome

The requested backend RPC, live multi-session launch/attach, operating-system process discovery, native VS Code DAP integration, TTD replay access, runtime-to-image-to-generated-source mapping, listing instruction highlight, live register hover, and debugger breakpoint lifecycle are implemented in the paired worktrees. The final backend integration build/test passed 56/56 CTest targets, the focused launch/attach/process-discovery integration test passed, and a separate backend process completed live launch/attach operations through the real HTTP listener and rpc-agent.bat with clean shutdown. Frontend unit tests, builds, typechecks, lint, and targeted formatting passed. No real frontend E2E test was run.

TTD replay depends on the optional Microsoft TTD runtime; capability discovery reports a diagnostic when it is unavailable. Conditional and log breakpoints remain unsupported and are explicitly reported by DAP. Trace replay does not claim live process instruction/data breakpoint capabilities; its RPC API provides trace navigation and watchpoint search. The live TCP listener/rpc-agent smoke passed; headed manual VS Code GUI verification was not run. These are the remaining validation limits.

The existing WinDbgEng module review still records process/thread snapshot completeness as partial (`HIGH-WDBG-005`) and retains medium findings `MEDIUM-WDBG-001` through `MEDIUM-WDBG-005` outside this integration scope. In particular, OS process discovery reports an empty command line, while live thread states may remain unknown in the underlying core adapter. The task-specific RPC and DAP integration tests pass, but these core-model limitations should be addressed in a separate focused change.
