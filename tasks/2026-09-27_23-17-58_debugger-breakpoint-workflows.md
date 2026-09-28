# Debugger Breakpoint Workflows

## Task Statement

Implement the user's requested debugger breakpoint workflows across the paired backend and VS Code extension worktrees. The request has four outcomes: (1) remove the redundant `image 0x140001698` text from the stopped-at banner while keeping the runtime address clickable, and make the `FUN_1400014B0.cpp:96` source location clickable so it opens the corresponding decompiled C++ file; (2) synchronize native VS Code editor breakpoints and Code/Data Listing breakpoints in both directions, mapping a source-line breakpoint such as line 103 to the first corresponding assembly instruction (the screenshot identifies a highlighted LEA instruction); (3) add an `Add Breakpoint...` context-menu action and a bookmark-like dialog for an informative user-supplied name and functional breakpoint options, and show those names in Global Search; and (4) support working read and write memory breakpoints. Add focused tests wherever appropriate. Do not run real frontend end-to-end tests, consistent with the user's earlier explicit constraint.

The user attached a screenshot showing a red editor-gutter breakpoint at line 103, a corresponding highlighted LEA row in the listing, and a stopped banner containing `Stopped at runtime address 0x7ff6038b1698 · image 0x140001698 · FUN_1400014B0.cpp:96`. The expected behavior is bidirectional breakpoint synchronization, clearer source navigation, and usable named/configurable code and memory breakpoints.

## Execution Timeline

- 2026-09-27 23:17:58 UTC — Began work in the existing paired debugger worktree and created this report before investigation.
- 2026-09-27 23:25–23:50 UTC (approx.) — Traced listing breakpoint persistence, RPC ownership groups, DAP source maps, native editor APIs, watchpoint access modes, and webview navigation. Confirmed the backend had live read/write watchpoints but lacked naming/search integration, one-shot transport, and source/listing synchronization.
- 2026-09-27 23:50–2026-09-28 00:15 UTC (approx.) — Implemented named code and memory breakpoints, breakpoint option transport, Global Search entries, source-line-to-first-instruction mapping, listing/editor synchronization, clickable stop locations, and the memory breakpoint dialog.
- 2026-09-28 00:15–00:32 UTC (approx.) — Built the RPC target and exercised the full 40-test RPC suite. Resolved a `search_global` const-qualification compile error and a Windows LNK1168 lock caused by overlapping RPC test processes. Initial webview suite runs exposed two test-harness failures that passed when isolated.
- 2026-09-28 00:32–00:46 UTC (approx.) — Fixed test isolation for the cached VS Code webview API, then found and corrected a shared one-shot breakpoint ownership edge case. Added an RPC regression scenario and reran focused debugger and marker tests successfully.
- 2026-09-28 00:50 UTC — Completed formatting, type checks, focused tests, diff checks, and this final report update. Total elapsed wall time was about 92 minutes.

## Implementation Details

- Backend RPC changes in [`runtime/rpc/debugger_sessions.cppm`](../runtime/rpc/debugger_sessions.cppm) accept grouped code breakpoints with per-address one-shot behavior and retain names for live read/write watchpoints. A persisted listing owner can update the shared native breakpoint's one-shot setting without losing DAP owner groups; conflicting unrelated owner requests remain rejected. One-shot-hit events retire the native breakpoint from every owner group.
- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) persists listing breakpoint names and one-shot state, synchronizes those options to matching live processes, and exposes named live watchpoints in Global Search with removal support. [`runtime/rpc/API.md`](../runtime/rpc/API.md) documents the wire contract. RPC integration coverage was extended in [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).
- Frontend contracts in [`../../re-vscode/contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts) carry breakpoint names, one-shot settings, and memory watchpoint options. [`../../re-vscode/extension/src/debugAdapter.ts`](../../re-vscode/extension/src/debugAdapter.ts) maps each native source-line breakpoint to its first address-ordered source-correlated instruction, installs it, and persists the corresponding listing marker. [`../../re-vscode/extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts) projects listing markers into native C++ source gutters and routes listing changes through active ReCode DAP sessions.
- The stopped banner in [`../../re-vscode/webview/src/components/CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) omits the redundant preferred-image VA, retains a clickable runtime VA, and makes the mapped C++ file/line clickable. The row context menu opens an Add/Edit Breakpoint dialog with a name and working one-shot option for code breakpoints, or a name, address, access mode, and byte size for memory breakpoints. Live watchpoints are shown on overlapping listing rows and can be removed there or through Global Search.
- [`../../re-vscode/webview/src/listing/imageAddressNavigation.ts`](../../re-vscode/webview/src/listing/imageAddressNavigation.ts) converts runtime VAs, preferred-image VAs, and RVAs to process addresses using the active image mapping, and matches watchpoint ranges to listing rows. Address and breakpoint UI/store behavior is covered by the webview tests.

## Problems and Resolutions

- The first RPC build found `search_global` calling mutable session RPC through a `const` method (`C2662`). Removed the unnecessary `const`; the RPC target subsequently compiled.
- A later RPC link failed with `LNK1168` because overlapping `ctest` processes from earlier build attempts held the test executable open. Confirmed both process trees belonged to this worktree, stopped those test processes, and reran validation sequentially.
- A test-only variable introduced for shared one-shot reconfiguration shadowed a later `listing_owner` string. The compiler caught it; renaming the new result to `shared_reconfigured` fixed the test build.
- Passing `--gtest_filter` to `build.bat rpc` did not select cases because that mode ignores the option. The resulting repeated full suite was stopped, and the repository's `rpc_debugger` mode was used for the focused debugger test instead.
- Webview tests initially used different spies even though production `postWebviewMessage` intentionally caches the acquired VS Code API object. Replaced those with one stable per-file spy and made the immediate hover-popup assertion synchronous. The combined focused WebView suite then passed.
- `tidy.bat rpc --check` reports that clang-tidy cannot parse 20 C++ module consumers built with MSVC `.ifc` files; it processed the one supported translation unit. This is a tooling limitation, not a reported source diagnostic.

## Validation

- `build.bat rpc` — 6 invocations across the task. One complete RPC CTest run passed all 40 tests in 269.19 seconds. Other attempts exposed the const error, duplicate-process link lock, the temporary test shadowing error, or launched a redundant full suite that was stopped after discovering the mode ignored the supplied filter.
- `build.bat rpc_debugger` — 1 invocation; build succeeded and `BackendServiceIntegrationTest.DebuggerSupportsConcurrentLaunchAttachAndBreakpoints` passed (18.468 seconds test body, 21.760 seconds total process). It verifies named watchpoints, shared one-shot changes, concurrent sessions, and a mapped listing breakpoint.
- `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.MarkersAndSettingsRoundTripThroughRpc` — 1 invocation; passed (16.976 seconds test body, 20.364 seconds total).
- `format.bat rpc` — 4 invocations; all completed successfully. `tidy.bat rpc --check` — 2 invocations; each processed one file and skipped 20 module consumers because of MSVC IFC support limitations.
- `pnpm build:contracts` — 2 successful invocations. `pnpm --filter @recode/webview typecheck` and `pnpm --filter recode-vscode typecheck` — 2 successful invocations each; final runs passed after the webview test harness update.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/imageAddressNavigation.test.ts tests/codeDataListing.test.tsx` — 7 invocations across iteration, including isolated reruns and timeout diagnosis. The final run passed 40/40 tests in 50.55 seconds. The two earlier UI failures were traced to test timing and the cached API mock and are now fixed.
- `pnpm --filter recode-vscode exec tsx tests/debuggerAddressMapping.test.ts` — 2 successful invocations, 6/6 tests each. `pnpm --filter recode-vscode exec tsx --test tests/protocolBridge.test.ts tests/debuggerBreakpointRouting.test.ts` — 2 successful invocations, 6/6 tests each.
- `pnpm exec prettier --check` over the 11 changed frontend TypeScript files passed. `git diff --check` passed in both worktrees (Git emitted only line-ending notices for two backend files).
- Real frontend E2E and GUI launch tests were not run, per the user's constraint.

## Performance and Process Reflection

- Total wall-clock duration was approximately 92 minutes. Milestone ranges indicate about 25 minutes of investigation, 42 minutes of implementation and test-harness work, and 25 minutes of build/test waits, retries, and reporting; these are estimates because the command runner did not expose a single task stopwatch.
- The longest successful validation was the RPC CTest suite at 269.19 seconds. The focused debugger build/test took about 50 seconds including build work, the standalone marker test about 21 seconds, and the final focused WebView suite 50.55 seconds. Typechecks took 2.10 and 3.95 seconds on the final run; contract build took 1.18 seconds; format and tidy checks took about 2 seconds each.
- Several `build.bat rpc` retries cost time due to one compile error, duplicate CTest processes locking the executable, and a mode that ignored `--gtest_filter`. Using `rpc_debugger` for the final narrowed run avoided repeating the 269-second full suite. A faster future loop would start with `rpc_debugger` after RPC changes, then run `rpc` once at a milestone.
- Frontend validation took seven focused Vitest invocations while diagnosing UI timing and a cached API mock. Running the final two-file suite after removing the cross-test mock leak produced a clean 40/40 result.
- No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. The existing untracked `build-debugger` directory predated this task and was left untouched.

## Final Outcome

- All four requested breakpoint workflows are implemented across the paired backend/frontend worktrees. Named and one-shot code breakpoints, bidirectional native editor/listing synchronization, clickable stopped source locations, and named read/write memory breakpoints are covered by focused tests.
- No product issue remains known from the reviewed paths. Real frontend E2E and GUI testing remain intentionally unperformed; validation used unit tests, the RPC integration suite, and focused DAP tests.
