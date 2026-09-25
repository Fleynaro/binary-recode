# Persistent VS Code WebDriver Automation

## Task Statement

Integrate production-quality WebdriverIO-based interactive automation into the VS Code extension project. Provide one persistent VS Code Desktop Extension Development Host and WebDriver session shared by a developer manually interacting with VS Code and Kilo through MCP. The integration must control native VS Code workbench surfaces and extension WebViews, including the Binary Recode React UI, and support appropriate `wdio-vscode-service` workbench APIs. Configure the official `@wdio/mcp` integration to attach to the existing WebDriver session rather than launching another VS Code instance.

Preserve the existing mock/real backend and ready/onboarding launch scripts and semantics. Use the project's existing package conventions and `pnpm`, add only necessary dependencies/configuration, make local Windows setup reproducible, expose commands to start persistent automation for both backend modes, and provide concise developer documentation. Keep the automation compatible with normal E2E testing and preserve/expose interaction recording or export capability where supported. Verify on Windows by launching the real Extension Development Host, checking extension load, using native VS Code UI and the Binary Recode WebView, attaching MCP to the same session, performing sequential MCP actions, and demonstrating that manual and MCP interaction can alternate on one VS Code instance. Diagnose and fix integration issues rather than stopping at static configuration.

## Execution Timeline

- 2026-09-24 21:20:49 UTC: Task began. Located the frontend checkout through `scripts/show_project_paths.bat`; it is `C:\RE\re-vscode`. Backend checkout is `C:\RE\re`.
- 2026-09-24 21:26 UTC (approx.): Inspected frontend launch/package scripts and official WebdriverIO docs/source. Confirmed `wdio-vscode-service` 8 supports WDIO 9 and `executeWorkbench`; current `@wdio/mcp` 3.14 supports attaching by session ID to an external W3C WebDriver endpoint and detaches externally managed sessions by default.
- 2026-09-24 21:31 UTC (approx.): Installed local WebdriverIO 9, VS Code service, `@wdio/mcp`, and MCP SDK. Initial root add command was rejected by pnpm workspace protection; reran with `-w`. pnpm 12 surfaced optional Edge/Firefox driver build approvals; marked those unused optional installers disabled in `pnpm-workspace.yaml`. `pnpm install --frozen-lockfile` subsequently passed.
- 2026-09-24 21:39-22:30 UTC (approx.): Implemented the persistent WDIO runner, authenticated loopback `executeWorkbench`/keyboard bridge, Kilo MCP configuration, lifecycle commands, and Windows smoke tooling. Iterative Windows starts exposed and fixed the wrong Node import, explicit-port driver lifecycle, upstream Windows argument handling, service-hook concurrency, ChromeDriver's switch-only executable arguments, early-captured WDIO globals, and Mocha's zero-timeout wrapper. Persistence was moved to the WDIO worker's `after` hook so the desktop session has no Mocha timeout.
- 2026-09-24 22:30-23:20 UTC (approx.): Mock-ready startup and external MCP handoff succeeded. The smoke inspected the Workbench, captured a screenshot, typed/filtered the ReCode search, detached for Windows desktop `Ctrl+Shift+P`, and reattached to the same WebDriver session. Additional iterations corrected MCP context reset and sibling/nested WebView frame selection.
- 2026-09-25 02:04-02:20 UTC (approx.): Added backend-root MCP forwarding using `scripts/show_project_paths.bat`, session-creation deny permissions, and a preflight check that refuses a second automation launch before build/package. The guard was verified while a host was live. Added a real-ready fallback for the UI's verified-project gate before analysis completes.
- 2026-09-25 02:20-02:34 UTC (approx.): Fixed a case-sensitive assertion against the real UI label `PROJECT VERIFIED`. The real-ready extension host and MCP smoke then passed on the PE project fixture.
- 2026-09-25 02:34-02:36 UTC: Final real-ready host reached persistent hold with the real backend and verified-project fixture. MCP smoke passed, including external attach, sequential WebDriver and `executeWorkbench` actions, Binary ReCode WebView inspection, screenshot, desktop keyboard input while detached, and reattachment to session `4e92183348ef0c8080ec4e961cf0e96b`.

## Implementation Details

The paired frontend checkout contains the persistent WDIO configuration/runtime under [`automation/`](../../re-vscode/automation/session-state.mjs), launch/stop/MCP commands under [`tools/`](../../re-vscode/tools/launch-automation.mjs), and frontend Kilo config in [`.kilo/kilo.jsonc`](../../re-vscode/.kilo/kilo.jsonc). The backend-root Kilo config forwards to the paired frontend through [`scripts/vscode_automation_mcp.mjs`](../scripts/vscode_automation_mcp.mjs). Developer start/attach instructions are in the [frontend README](../../re-vscode/README.md). Official `@wdio/mcp` attaches to the session manifest's runtime-resolved WebDriver endpoint; the companion bridge exposes VS Code commands and keyboard input through the original `browser` object. Existing `dev:extension:*` launch scripts and ExTester E2E infrastructure were not changed.

## Problems and Resolutions

- pnpm 12's root-workspace guard rejected the first `pnpm add -D`; rerunning with `pnpm add -Dw` correctly targeted the root package.
- pnpm 12 required explicit policy for optional Edge/Firefox driver installers. They are irrelevant to the required VS Code/Chromedriver runtime and are explicitly disabled; install now passes with `pnpm install --frozen-lockfile`.
- First WDIO config import failed because `dirname` came from `node:url`; corrected to `node:path`.
- An explicit WDIO port disabled automatic local-driver startup and produced `UND_ERR_SOCKET`; removed fixed connection fields and publish the live `browser.options` endpoint instead.
- `wdio-vscode-service@8.0.0` has an open Windows argument-rewrite defect (upstream #170), and this environment inherits `ELECTRON_RUN_AS_NODE`. Added a Windows-only subclass of the official service plus a locally compiled wrapper that filters Chrome-only flags, restores extension CLI case, and removes the Electron-as-Node override.
- A separate service hook could not run after the official hook because WDIO runs hooks concurrently. A plain Node script could not be used as ChromeDriver's binary because it treats arguments as switches. The final solution subclasses the official worker service and builds an ignored local `.exe` with `@yao-pkg/pkg`.
- WDIO's test wrapper turns Mocha `timeout: 0` into a negative timer; moved indefinite session holding to the WDIO worker `after` hook, outside Mocha.
- An inline `executeWorkbench` callback was temporarily extracted as a named function; the service serializer requires a self-contained function expression and MCP returned `Cannot read properties of undefined (reading 'call')`. Restored the inline callback and reran the live MCP smoke successfully.
- A real-ready project can show the verified-project gate before analysis, not the search input. Startup/MCP checks accept that valid state but still reject connection errors and an unregistered project. A case-sensitive assertion against the UI's uppercase `PROJECT VERIFIED` label was corrected.
- A second launch while the first host was active initially reached packaging and Windows refused to unlink its running mock executable (`EPERM`). Added a preflight before build/package; it now fails early with the existing session ID and does not mutate the running extension package.
- One syntax-check command was run from the backend checkout using frontend-relative paths and failed path resolution; reran syntax checks from the correct workdirs successfully.
- A Prettier invocation included `.gitignore`, for which Prettier has no inferred parser. Reran the formatting check excluding `.gitignore`; all supported changed files passed.

## Validation

- `scripts\\show_project_paths.bat`: succeeded and verified paired backend/frontend paths.
- `pnpm install --frozen-lockfile`: passed twice; final run completed in approximately 0.54 seconds with pnpm 12.4.1.
- `pnpm exec wdio --version`: passed with WebdriverIO 9.32.0.
- `node --check` across new frontend/backend `.mjs` and `.cjs` modules: passed. A check from the wrong checkout failed path resolution once, then passed from the correct workdirs.
- Focused `pnpm exec eslint` over automation/MCP modules: passed in final validation. Earlier checks caught and fixed missing WDIO globals, an unused token binding, and error-cause formatting.
- Focused `pnpm exec prettier --check` on supported changed files: passed in final validation. The initial invocation including `.gitignore` failed parser inference and was rerun excluding it.
- `git diff --check` in both checkouts: passed.
- `pnpm dev:automation:mock:ready` and `pnpm automation:smoke:mcp`: passed on Windows. Verified extension activation, native command palette, search WebView type/filter, screenshot, external attach, sequential MCP actions, detach, desktop `Ctrl+Shift+P`, same-session reattach, and clean stop.
- `pnpm dev:automation:real:onboarding` and `pnpm automation:smoke:mcp`: passed on Windows. Verified onboarding WebView click/type and desktop/MCP handoff.
- `pnpm dev:automation:real:ready` and `pnpm automation:smoke:mcp`: passed on Windows using the PE fixture and verified-project WebView state.
- Backend-root MCP forwarding was tested with MCP SDK stdio clients. The `wdio` command exposed `attach_session`; `vscode-workbench` exposed session info, VS Code command, and keyboard tools.
- A second `pnpm dev:automation:real:ready` while a session was live was intentionally rejected by preflight before build/package.
- `pnpm automation:stop` was exercised; stop-marker teardown removed the manifest and exited the tracked runner before subsequent clean mode launch.
- Approximately 18 `dev:automation:*` launch attempts were made during diagnosis; the first 10 were iterative mock-ready integration failures before the persistent session worked. Remaining attempts exercised real-onboarding, real-ready, preflight, and final session handoffs. VS Code, ChromeDriver, and wrapper artifacts are cached.
- Existing ExTester/unit suites were not rerun because application and E2E sources were unchanged; actual Windows Extension Development Host and focused MCP interactions validated the changed integration surface.

## Performance and Process Reflection

- Total wall-clock duration: approximately 5 hours 21 minutes 05 seconds, from 2026-09-24 21:20:49 UTC to 2026-09-25 02:41:54 UTC.
- Time estimates from tool/message timestamps: about 25 minutes investigating API compatibility, 75 minutes editing/integration, and 95 minutes dependency/build/host/MCP validation; roughly 120 minutes were idle/resume gaps between interrupted turns and user `continue` messages. These are wall-clock estimates, not CPU timings.
- Later cached `pnpm build` runs took about 5-10 seconds; extension packaging took about 9 seconds; initial VS Code/driver download and wrapper compilation took about 2 minutes combined. Full WDIO startup/check typically took 45-70 seconds; one failing WDIO run was measured at 1 minute 42 seconds. Final MCP smoke runs took roughly 10-20 seconds.
- Approximate command counts: `pnpm install --frozen-lockfile` 2 runs (both passed); `pnpm dev:automation:*` about 18 attempts; `pnpm automation:smoke:mcp` about 12 iterations; focused Prettier and ESLint checks about 6 iterations each, with final checks passing. Counts are estimates from background-process and tool runs; failed iterations are documented above.
- Repeated host starts were expensive but useful to resolve actual Windows lifecycle and MCP integration issues. The VS Code 1.139.0 archive, ChromeDriver 150, and compiled wrapper are cached under ignored local directories.
- One read-only `explore` subagent inspected a large captured host log; no subagent edited files, and no worktrees, rebases, merges, or shared-file conflicts occurred. Session preflight now prevents builds from touching an active host.
- Narrow checks were used: frontend build/package plus actual WDIO/MCP smoke instead of rerunning the unchanged ExTester/unit suite. Focused lint, formatting, and syntax checks covered the new automation code.

## Final Outcome

The integration is complete. The final real-ready host remains running with session ID `4e92183348ef0c8080ec4e961cf0e96b`; its dynamic endpoint and bridge metadata are in the ignored frontend `.automation/session.json`. Kilo's official `@wdio/mcp` attaches with `provider: external`, and closing the MCP attachment does not close VS Code. Mock-ready, real-onboarding, and real-ready launch/MCP smoke flows were exercised on Windows. Existing `dev:extension:*` and ExTester scripts remain unchanged. Remaining untested environments are Windows ARM64 and non-Windows platforms; native OS file-picker interactions were not part of the smoke, while native workbench commands and desktop keyboard input were verified.
