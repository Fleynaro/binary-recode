# Global Trace Start Hotkey

## Task Statement

Add an operating-system-wide keyboard shortcut that starts trace recording for an attached process, so the user can begin capture while a game or other target application has focus and cannot reach the VS Code editor quickly. Choose the shortcut, implement the behavior, and clearly show the shortcut in the Trace Recorder interface for Attach mode.

## Execution Timeline

- 2026-10-02 12:59:09 UTC - Began inspecting the paired backend and VS Code worktrees and the existing recorder lifecycle.
- 2026-10-02 13:15 UTC - Confirmed the recorder Webview remains alive while hidden and selected Ctrl+Shift+F9 through Windows RegisterHotKey. Kept capture startup in the existing Webview RPC flow.
- 2026-10-02 13:20 UTC - Implemented the hidden PowerShell message-pump helper, typed host bridge, Attach-only controls, lifecycle cleanup, and focused tests.
- 2026-10-02 13:23-13:31 UTC - Resolved CommonJS/ESM type-import issues, the shared Button variant mismatch, and focused lint findings. Compiled the embedded Win32 helper source without registering a real key.
- 2026-10-02 13:40 UTC - Added coverage for a shortcut press arriving before its native registration response; final Webview typecheck, focused lint, nine recorder tests, and production build passed.
- 2026-10-02 13:43 UTC - Reviewed the paired-worktree diffs, confirmed no generated files or whitespace errors, and finalized the task report.

## Implementation Details

The paired VS Code checkout is available at `../../re-vscode`. The Trace Recorder Attach panel displays Ctrl+Shift+F9 and an Arm/Disarm control. The shortcut becomes available only when a selected Attach target and its recording configuration are ready. After arming, the user can switch to a game and press the key; the extension host forwards the event to the retained Webview, which runs the regular validation and trace-start RPCs. The host releases the OS registration on a key press, manual start, panel disposal, or extension deactivation. A changed target cannot be selected while armed. A conflicting key registration produces an actionable error.

Windows registration uses a hidden PowerShell child process with a small Win32 message loop and no new dependency or environment variable. The shared key contract is defined in [contracts](../../re-vscode/contracts/src/index.ts); the OS registration and lifecycle are in [globalTraceStartHotkey.ts](../../re-vscode/extension/src/globalTraceStartHotkey.ts). The extension panel bridge is in [traceRecorderPanel.ts](../../re-vscode/extension/src/traceRecorderPanel.ts), while the Attach UI and global event handling are in [TraceRecorder.tsx](../../re-vscode/webview/src/components/TraceRecorder.tsx). Source boundaries are documented in [extension source README](../../re-vscode/extension/src/README.md) and [Webview component README](../../re-vscode/webview/src/components/README.md).

## Problems and Resolutions

- The extension compiles as CommonJS while the contracts package is ESM. Importing the shared key constant at runtime from the extension caused module-resolution failures. The extension now uses a type-only contract import with a compile-time checked literal; the Webview reads the exported runtime constant.
- Initial Webview checks found an unsupported Button variant and a React lint violation from updating a ref during render. The button now uses supported variants, and a layout effect refreshes the stable event handler. A separate test protects the race where the key is pressed before the registration response reaches the panel.
- The first focused extension lint run found import ordering issues; the first Webview lint run found the ref update issue. Both were corrected and the focused linters passed afterward.
- Full package ESLint commands did not return a result within the command runner's 30-second yield. Focused ESLint commands covering every changed source and test file completed successfully.
- A repository-wide Prettier check flagged seven files. The two new files were formatted and pass the focused check. The other five modified files were confirmed to fail the same check at HEAD, so reformatting them would add unrelated changes.

## Validation

- `pnpm --filter @recode/contracts build` - passed 3 times (0.98 s, 1.83 s, and 1.52 s).
- `pnpm --filter recode-vscode build` - passed once (2.93 s).
- `pnpm --filter @recode/webview build` - passed twice (1.78 s and 1.45 s). Vite reports the application JavaScript chunk exceeds 500 kB; the build succeeds.
- Typechecks: `pnpm --filter recode-vscode typecheck` ran 5 times: 3 passes (1.67 s, 3.15 s, 2.21 s) and 2 initial failures (2.23 s and 2.03 s) caused by the import/runtime boundary and PromiseLike handling. `pnpm --filter @recode/webview typecheck` ran 6 times: 5 passes (4.36 s, 6.49 s, 5.05 s, 4.78 s, 5.31 s) and one initial failure (7.38 s) caused by the unsupported Button variant. Contract typecheck passed once (1.96 s).
- `pnpm --filter recode-vscode exec tsx --test tests/globalTraceStartHotkey.test.ts tests/protocolBridge.test.ts` ran 4 times: 3 passes with 9 tests each (5.63 s, 6.27 s, and 1.27 s), plus one initial module-load failure (1.45 s) caused by a CommonJS-to-ESM runtime import.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/traceRecorder.test.tsx` ran 5 times and passed each time. The final run passed all 9 tests in 4.39 s (Vitest reported 3.23 s); earlier runs preceded the additional registration-race test.
- Focused ESLint passed for the changed extension files (4.26 s) and Webview files (6.67 s). The first focused runs reported import ordering (4.54 s) and a render-time ref write (6.36 s), both fixed. Full package lint commands each yielded at 30 seconds without a final exit status.
- `pnpm exec prettier --check extension/src/globalTraceStartHotkey.ts extension/tests/globalTraceStartHotkey.test.ts` passed. The full changed-file formatting check failed in 2.83 s due to existing formatting in five modified files and the two new files before they were formatted; HEAD versions of those five files were checked and showed the same formatting failures.
- Compiled the embedded C# Win32 declarations with PowerShell `Add-Type` twice (0.34 s and 0.40 s). This did not call `RegisterHotKey` or send a key into the desktop.
- `git diff --check` passed. The full extension suite, full Webview suite, monorepo integration suite, and VS Code integration suite were not run; focused tests cover the native bridge/helper and recorder UI paths changed here. A live key press in a game was not performed; the extension-host process lifecycle and UI event delivery are covered with fakes.

## Performance and Process Reflection

Total wall-clock duration was about 44 minutes 37 seconds, from 12:59:09 to 13:43:46 UTC. Estimated effort was 16 minutes investigating/designing the OS integration, 18 minutes implementing and reviewing the helper/UI/bridge, and about 10 minutes in validation and tooling waits; these are estimates and validation calls were often run in parallel. The longest focused validation was the first Webview run at 17.33 seconds. The full lint calls each consumed one 30-second tool yield without returning a final status; focused lint was used afterward. Prettier baseline checks took about 2.5 seconds across five files. No parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation occurred. Focused tests were used because only the VS Code extension and Webview changed; no C++ backend behavior changed. A future implementation could save time by checking the extension module format before adding cross-package value imports and by running scoped lint before repository-wide lint.

## Final Outcome

Complete. When the Attach configuration is ready, the user can arm Ctrl+Shift+F9, switch to the target application, and start one trace without returning to VS Code. The interface shows the key and armed status. Registration conflicts and helper failure are surfaced, and the reservation is released after a press or when its panel closes. Validation covered builds, typechecks, focused lint, protocol/helper tests, and nine recorder UI tests. Remaining limitation: the OS-wide shortcut is Windows-only, consistent with the TTD recorder provider. A live game capture was not performed.
