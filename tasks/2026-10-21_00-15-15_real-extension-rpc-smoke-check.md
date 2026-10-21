# Real Extension Session RPC Smoke Check

## Task Statement

Run `pnpm run dev:extension:real:ready` and inspect the actual session by exercising several runtime RPC methods, including the listing methods, to determine why the user did not see data load.

## Execution Timeline

- 2026-10-21 00:15:15 UTC: Created this report while continuing the investigation. The first integrated ready-mode launch had completed in the preceding turn in about 68 seconds.
- 2026-10-21 00:15–00:20 UTC (approx.): Selected the backend instance for `C:\RE\re`, inspected the RPC API and startup telemetry, and attempted `project/status`. The call did not return; a health probe later timed out and discovery marked the instance unresponsive.
- 2026-10-21 00:20–00:27 UTC (approx.): Inspected the Extension Development Host and its output log. The host was on Welcome, and its log showed `workspace/load` but no listing requests. Read-only telemetry showed SQLite startup with RAM mode and mmap enabled.
- 2026-10-21 00:28:24 UTC: Started a second fresh `pnpm run dev:extension:real:ready` session to repeat the check against a new backend instance. The frontend build succeeded and the backend build was reused.
- 2026-10-21 00:28–00:29 UTC: Discovery found the new `C:\RE\re` backend live. A `workspace/load` call through `rpc-agent` did not return after about 25 seconds and was interrupted; discovery then marked that instance unresponsive.
- 2026-10-21 00:29–00:34 UTC: Queried correlated telemetry and the second host's logs, confirmed that the selected host never issued `listing/info` or `listing/range`, reviewed repository status, and made the final report update at 00:34:29 UTC.

## Implementation Details

- No product code was changed. The task was a runtime investigation.
- The first host used backend instance `op_b6fc07c4e957542371b98bbc5b004cee` (PID 35244, port 60905). The second fresh host used `op_cdf358234c5b41106be0d9bb0471fccc` (PID 43236, port 59810). Both belonged to `C:\RE\re`; an unrelated live backend in `C:\RE\wt\pcode-vm\re` was excluded from this validation.
- Both hosts started with local dotenv configuration selecting `RECODE_AUTO_FUNCTION_GENERATION_LIMIT=500` and `RECODE_SQLITE_RAM_MODE=1`. Startup telemetry confirmed `mmap_enabled=true` and `ram_mode=true` for the second host's SQLite projection.
- The Extension Host output log at `C:\Users\Fleynaro\AppData\Local\Temp\recode-real-vscode-uRyuEm\logs\20261021T052824\window1\exthost\output_logging_20261021T052827\1-ReCode Backend.log` records a successful `workspace/load` response (operation `op_b826cfa0-5056-47d8-8c90-65e79a7140cc`, trace `a093c2bf7873e7283f16974f26976440`) followed by a `workspace/initialize` request. The same log contains no `listing/*` requests.
- The initialization trace (`ccec9ece3bba27194209019a25efa1c0`) records SQLite projection open and project loading. Telemetry reports the ready fixture's entry materialization at 46 functions and 871 instructions. The projection opened in about 15 ms and `project.open` completed in about 28 ms. The frontend log had no matching `workspace/initialize` response, so the trace proves the project-open work ran but does not prove that the extension completed reconciliation.
- The launched VS Code window remained on Welcome, with the ReCode Global Search view in the sidebar and `ReCode: Ready` in the status bar. The ready launcher does not itself open the Code/Data Listing view. A TraceQL search scoped to the target Extension Host process PID 12976 returned no `listing/info` or `listing/range` traces. Listing calls seen in telemetry belonged to the unrelated pcode-vm host and were excluded.
- Relevant implementation references: [`../runtime/rpc/API.md`](../runtime/rpc/API.md), [`../runtime/rpc/rpc-agent.ps1`](../runtime/rpc/rpc-agent.ps1), [`../runtime/rpc/http_server.cppm`](../runtime/rpc/http_server.cppm), [`../runtime/rpc/server.cppm`](../runtime/rpc/server.cppm), [`../runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), [`../runtime/rpc/service/project.cppm`](../runtime/rpc/service/project.cppm), [`../runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm), [`../../re-vscode/extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts), and [`../../re-vscode/tools/launch-real-extension.mjs`](../../re-vscode/tools/launch-real-extension.mjs).

## Problems and Resolutions

- An initial command ran from `C:\RE` instead of `C:\RE\re`, so it could not find `runtime/rpc/API.md` and created a report outside the repository. The command was rerun from the backend root, and the stray report was removed.
- A later `rg` command looked for frontend files from the backend root and exited with code 1. The search was rerun from `C:\RE\re-vscode`.
- `rpc-agent` did not return `project/status` from the first target backend. A direct health probe timed out after 5.289 seconds; discovery classified the still-running process as `unresponsive`. The second target backend accepted health checks initially, but `workspace/load` through `rpc-agent` yielded no result for about 25 seconds; the client was interrupted, and discovery then also classified this instance as `unresponsive`. Because the client prints operation and trace IDs only after receiving a response, these failed calls returned no IDs.
- The computer-use screenshot and accessibility inspection worked, but repeated `sky.click` and `sky.press_key` actions produced no visible UI change in the elevated Extension Development Host. The command palette could not be opened through that interface. The screenshot emitter was initially passed an unsupported field; using the returned screenshot URL fixed display.
- `workspace/load` succeeded over the extension's stdio transport, but the selected host did not issue listing calls. The target's HTTP RPC path did not provide responses, and the GUI action path did not open the listing command, so listing behavior remains unverified for these sessions.
- Startup logs from an unrelated pcode-vm backend included successful listing RPCs. They were not treated as evidence for the selected `C:\RE\re` sessions.
- The first run's configuration and earlier telemetry show the 500-function auto-generation setting can start background decompilation. This is a plausible contributor to contention, but the available traces do not establish it as the cause of the HTTP unresponsiveness.

## Validation

- `cmd /c pnpm run dev:extension:real:ready` in `C:\RE\re-vscode`: first run completed successfully in about 68 seconds; it built the extension/backend and launched a ready-mode Extension Development Host.
- `cmd /c pnpm run dev:extension:real:ready` in `C:\RE\re-vscode`: second run exited successfully after about 30 seconds. Vite reported a successful frontend build in 1.91 seconds; extension packaging installed 85 packages in 26 seconds; the backend build reused the unchanged existing output. The command emitted existing npm configuration/deprecation and large-chunk warnings, none of which failed the launch.
- `runtime\rpc\rpc-agent.bat discover` in `C:\RE\re`: ran repeatedly (individual runs took about 2.6–4.7 seconds) and identified both target instances by worktree. It reported both as `unresponsive` after the RPC attempts. A separate pcode-vm instance remained live and was not selected.
- Extension-log and Tempo checks confirmed the second host received a successful `workspace/load`; the backend completed project-open and instruction-entry materialization. A TraceQL search for `{ span.rpc.method =~ "listing/(info|range)" && resource.process.pid = 12976 }` over 2026-10-21 00:28–00:35 UTC returned no traces.
- `rpc-agent call ... project/status "{}"`: no response within the 30-second wait in the first attempt. `GET /health` on port 60905 timed out after 5.289 seconds.
- `cmd /c runtime\rpc\rpc-agent.bat call op_cdf358234c5b41106be0d9bb0471fccc workspace/load "{}"`: no output after a 10-second initial wait and a further 15-second wait; interrupted with Ctrl+C.
- No automated test suite was run. No source code changed; focused runtime launch, discovery, RPC, UI, and telemetry checks were used instead of unrelated C++ tests or a full project build.
- One full Tempo trace response was excessively large and truncated in tool output; subsequent inspection parsed it and returned only the relevant spans and attributes.

## Performance and Process Reflection

- Wall-clock duration was 19 minutes 14 seconds from this report's creation at 00:15:15 UTC to the final review at 00:34:29 UTC. Including the preceding first ready-mode launch, the observed task span was about 20 minutes 22 seconds; this is approximate because the first command began before this report was created.
- Product-code editing: 0 minutes. Report maintenance and final review: about 2 minutes. Investigation and telemetry/UI analysis: about 15 minutes, estimated from the remaining wall-clock time; the blocking waits listed below are part of that investigation time.
- Ready-mode build/launch was run twice: about 68 seconds for the first run and about 30 seconds for the second. On the second run the backend build was reused; the 26-second package installation and 1.91-second Vite build were included in the overall command duration.
- Known blocking waits were about 30 seconds for the first `project/status` attempt, 5.289 seconds for its health probe, and 25 seconds for the second `workspace/load` attempt. The second call was interrupted because it produced no response and the backend had become unresponsive. These waits overlap the total wall-clock timeline with other investigation work only where commands were explicitly running concurrently.
- Focused runtime checks were appropriate because no implementation changed. No C++ test or build was run independently; the ready command reused the existing backend build. A full test suite was intentionally skipped.
- Setup/tooling overhead included one wrong working-directory attempt (about 0.72 seconds), one wrong frontend search root (about 0.13 seconds), repeated GUI actions that did not alter the elevated window, and one screenshot-emitter correction. No parallel agents, worktree conflicts, rebases, or duplicated code edits occurred.
- A deterministic ready-mode smoke harness that opens the Listing view and records `workspace/load`, `project/status`, `listing/info`, and one bounded `listing/range` result would make a repeat investigation faster and avoid reliance on manual UI input.

## Final Outcome

- Both ready-mode development launches completed, and the extension's `workspace/load` request succeeded over stdio. Telemetry confirms that SQLite opened with mmap and RAM mode enabled and that the ready fixture's project-open work materialized 46 functions and 871 instructions.
- The user-visible host remained on Welcome; no listing view was opened, and the selected host emitted no `listing/info` or `listing/range` calls. Thus the observed blank view is consistent with the listing never being opened, while project-open reconciliation is not fully confirmed because its frontend log has no response entry.
- Direct HTTP RPC calls to both target backend instances did not return; each instance became `unresponsive` to discovery. Listing methods therefore remain unverified in the selected sessions. The exact cause of the HTTP stalls is unresolved; the configured automatic generation limit of 500 is a possible contention factor, not a proven cause.
- No code changes were made. The next useful step is to resolve why target backend HTTP calls stall and expose a deterministic way to open the listing command in the elevated development host, then repeat `listing/info` and a bounded `listing/range` call.
