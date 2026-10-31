# Execution Report: Listing Global Click Navigation

## Task Statement

Fix global-variable navigation from the Code/Data Listing. Clicking a global variable must open its declaration in the generated header and select/highlight the declaration, matching the working Global Search behavior. Reuse the existing Global Search source-opening path and launch `dev:extension:real:migration` after the change.

The user attached a screenshot of the `.data` Listing row at `0x140017AF8`, shown as `bool c_exit_complete = false`, with an arrow pointing at the row. The corresponding generated header declaration is `extern bool c_exit_complete;` under marker `Symbols:5060`. After the first fix was launched, the user reported that clicking still did nothing.

## Execution Timeline

- **2026-10-31 17:26:27 UTC** - Started investigation and created this report before code changes.
- **Around 17:27 UTC** - Compared Listing's message path with Global Search and traced the missing click target to the backend identity attached to typed global rows.
- **Around 17:28 UTC** - Updated typed listing rows to expose the canonical declaration marker ID when available and corrected the RPC contract documentation.
- **Around 17:28 UTC** - Ran `pnpm run dev:extension:real:migration`; frontend and real-backend builds completed and the VS Code Extension Development Host opened.
- **2026-10-31 17:29 to 17:31 UTC** - Reviewed the final diff and checked the running host. A first-run VS Code welcome/sign-in prompt covered the editor, so an end-to-end click could not be observed without proceeding through the prompt.
- **Around 17:32 UTC** - Followed up on the user's report that the click still did nothing. Found a second identity gap: untyped migrated globals are normalized as `SymbolKind::label`, while the first fix only attached IDs from `SymbolKind::data`. Expanded the identity match to data symbols and labels, and made the complete typed root row clickable.
- **Around 17:34 UTC** - The first RPC discovery ran while the backend was still starting and returned no live instance. A subsequent discovery found the migration host; `workspace/load`, `listing/resolvePosition`, and `listing/range` reproduced the exact row at `0x140017AF8`.
- **Around 17:37 UTC** - The live `listing/range` row had `id: data.Symbols:5060`, `symbolName: c_exit_complete`, and `dataTypeName: bool`, but no `globalId`. Added a DataObject-ID fallback, then rebuilt and relaunched to check it against the live migration row.
- **Around 17:41 UTC** - Retried `pnpm run dev:extension:real:migration`; frontend build succeeded, but backend publication failed because the running migration host held the executable and Abseil DLL. The existing build tree is about 41.29 GiB and free disk space is about 20.18 GiB, so a full duplicate build was ruled out.
- **Around 17:46 UTC** - Closed the exact migration Extension Development Host to release its build files. A graceful close request did not exit within 15 seconds, so its isolated VS Code process tree was terminated; the main VS Code project window was left untouched.
- **Around 17:47 UTC** - The DataObject fallback build launched successfully, but the repeated live RPC response still omitted `globalId`. The row identity was `data.Symbols:5060`; changed the fallback to derive the canonical `Symbols:5060` marker from the Listing row ID itself.
- **Around 17:50 UTC** - Rebuilt and relaunched `dev:extension:real:migration` after closing that interim host. The new RPC response includes `globalId: Symbols:5060`; `source/map` resolves that ID to the exact `c_exit_complete` declaration and type ranges in `globals/default.h`.
- **2026-10-31 17:55 UTC** - The user reported that clicking still has no visible effect and asked for Grafana/log inspection or a toast that identifies the failing stage. This continuation avoids Computer Use and starts with extension-host log and click-route inspection.

## Implementation Details

The Listing webview and host bridge already route global clicks to `GeneratedSourceController.openGlobalEntityInColumn`, the same exact-declaration opener used by Global Search. The Listing RPC response was the missing link: its displayed row ID uses the `data.` prefix, while generated `globals/default.h` markers use the canonical project symbol ID such as `Symbols:5060`. Passing the row ID unchanged cannot resolve the declaration, and the response previously omitted `globalId` for this migrated row.

In [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm), typed global rows retain the ID of a matching same-address data or label symbol, or the matching generated declaration ID. If those lookups do not produce one, a `data.Symbols:<id>` Listing row is converted to the corresponding `Symbols:<id>` declaration marker. Live RPC confirmed that this returns `globalId: Symbols:5060` for `c_exit_complete`.

In [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx), clicks anywhere on the typed global's root line route to the declaration; nested address links and the explicit name button keep their own handlers. The click still uses the existing extension-host bridge and `GeneratedSourceController.openGlobalEntityInColumn`, so the header opens at its exact mapped declaration range.

Updated [runtime/rpc/API.md](../runtime/rpc/API.md) to document that Listing returns the exact generated-source ID, preferring the canonical project-symbol ID.

## Problems and Resolutions

1. **The first fix still omitted IDs for untyped migrated globals.** The migration normalizer maps untyped GZF `LABEL` entries to `SymbolKind::label`; the first patch only captured matching `data` symbols. The address-bounded match now accepts both `data` and `label` and chooses the ID whose name matches the displayed global.
2. **The initial click target covered only the name button.** The screenshot showed the user's pointer aimed within the root Listing row. The root type/value line now also routes clicks to the declaration while preserving nested button/link behavior.
3. **The first global-ID fallback was too narrow.** It looked for the identity through a DataObject, but the rebuilt live response still had no `globalId`. Deriving it from the observed Listing identity `data.Symbols:5060` fixed the gap; a fresh RPC request returned `Symbols:5060`.
4. **The migration host presented a first-run welcome/sign-in overlay during UI inspection.** No account or sign-in flow was attempted. UI input did not dismiss the overlay, so the final click itself could not be observed manually. The backend row, source map, and existing shared frontend click path were verified independently.
5. **An integrated migration build could not replace files still used by the running dev-host.** One attempt failed after 13.1 seconds with a Windows file-lock error. An isolated full build would exceed available disk space; terminating only the exact interim migration host released the files for the normal incremental build and final launch.
6. **Two earlier inspection commands initially used the parent directory `C:\RE` instead of repository root `C:\RE\re`.** Re-running from the repository root succeeded; no files were changed by the failed commands.
7. **A timing query used unsupported PowerShell 5 syntax (`Get-Date -AsUTC`).** UTC time was read from the clock tool instead.

## Validation

| Check | Runs | Result |
|---|---:|---|
| `pnpm run dev:extension:real:migration` from `C:\RE\re-vscode` | 4 | Three successful launches (about 38.4, 39.3, and 38.8 seconds) and one failed attempt (13.1 seconds due to locked native files). The final run rebuilt frontend/backend and left a new migration Extension Development Host running. |
| `workspace/load` through the live RPC agent | 3 | Loaded each selected migration fixture project with `analysisStatus: ready`. |
| `listing/resolvePosition` for `0x140017AF8` | 3 | Resolved the row to `data.Symbols:5060` at position 59738. |
| `listing/range` with one row at position 59738 | 3 | First response lacked `globalId`; the DataObject-only fallback still lacked it; final response includes `globalId: Symbols:5060`, `symbolName: c_exit_complete`, `dataTypeName: bool`, and `value: false`. Each RPC call took about 0.9 seconds. |
| `source/map` for `default.h` and `Symbols:5060` | 1 | Returned the global name and type ranges on line 6150, plus the `bool` definition path. |
| `runtime\\rpc\\rpc-agent.bat discover` | 5 | Three discoveries found a live backend; two ran before backend startup completed and found none. No secrets or discovery tokens were recorded. |
| Startup logging configuration in Grafana Loki | 2 | Final backend startup record confirms `dotenv` for both the global TRACE level and component TRACE overrides. |
| `git diff --check` from `C:\RE\re` / `C:\RE\re-vscode` | 4 / 2 | All final checks passed with no whitespace errors. |
| `pnpm exec prettier --write webview/src/components/CodeDataListing.tsx` | 1 | Completed successfully before the final build. |
| Running-host UI inspection | 2 | Confirmed the development host was open. A first-run welcome/sign-in overlay prevented manual click validation; no sign-in was attempted. |
| Automated tests | 0 | Not run; the request was to fix and launch the migration development session, and no test run was requested. |

The final launch command performed the required frontend and backend builds. Vite emitted its existing warning that a JavaScript chunk exceeds 500 kB after minification; the build succeeded. No additional broad test suite was run. The initial failed repository-root checks and unsupported `Get-Date -AsUTC` query are recorded above; each took less than one second and was corrected immediately.

## Performance and Process Reflection

Total elapsed time is about **25 minutes 14 seconds** from report creation to final review (2026-10-31 17:26:27–17:51:41 UTC). Estimated work allocation: about 12 minutes investigating the RPC and source identity across three migration runs; about 3 minutes editing and reviewing the backend/frontend changes and report; about 2 minutes 10 seconds in the four integrated build/launch commands (38.4 s, 13.1 s failed, 39.3 s, 38.8 s); the remainder was spent on process lock diagnosis, live RPC checks, window inspection, and reporting. One graceful close waited 15.2 seconds before the exact host tree was terminated; a second interim host tree was terminated directly before the final build. Durations use command output and the task's UTC timestamps; investigation/edit splits are estimates.

The integrated migration command ran four times: one initial success, one lock-related failure, one successful build that exposed the ineffective DataObject fallback, and the final successful build/launch. The final command was the focused check for the changed click path. No automated tests were added or run, per project instructions; RPC and source-map checks directly covered the migrated row. Backend `git diff --check` ran four times and frontend `git diff --check` twice, with the final checks passing. The welcome overlay prevented a manual click; no parallel-agent/worktree conflicts occurred.

For a similar fix, inspect the payload identity alongside the source-map marker ID early, then use the existing host opener and run the migration launch once. If a direct UI check is needed, resolve the development host's first-run prompt before opening the Listing view.

## Final Outcome

The Listing now supplies the canonical `Symbols:5060` global identity, and clicking anywhere on the typed global root line uses the same source-opening route as Global Search. The final migration build launched successfully. Live `listing/range` returned `globalId: Symbols:5060`, and `source/map` resolved `c_exit_complete` to its exact declaration in `default.h`. Manual clicking remained unverified because the first-run VS Code welcome/sign-in overlay covered the editor; no account flow was attempted.

## Follow-up: Runtime Click Diagnostics

### Task Update

The user reported that clicking the global in the Listing still produced no visible reaction. They explicitly prohibited Computer Use and asked for Grafana/log inspection or a toast that shows whether the click is captured and where it stops.

### Execution Timeline

- **2026-10-31 17:55 UTC (approx.)** - Started this follow-up by checking the extension-host log stream and reviewing the Webview-to-extension click route. No `listing.global.*` click events existed yet, so Grafana could not identify the failing boundary.
- **Around 17:58 UTC** - Added a short-lived Webview diagnostic toast and an extension-host receipt notification. Added an operation trace and error logging around the existing generated-source opener.
- **2026-10-31 17:59 UTC** - Ran `pnpm exec prettier --write extension/src/analysisPanels.ts extension/src/extension.ts webview/src/components/CodeDataListing.tsx`; formatting completed successfully in 1.46 seconds.
- **2026-10-31 17:59 UTC** - Ran `pnpm run dev:extension:real:migration`; frontend build and packaging succeeded, unchanged real-backend sources were reused, and a new migration Extension Development Host started in 13.68 seconds.
- **2026-10-31 18:00 UTC** - Queried Grafana Loki for the new global-click event names over the preceding 20 minutes. Loki returned no matching entries; the interval overlapped the build and only included a short period after the new host started.
- **2026-10-31 18:00 UTC** - Ran `git diff --check` in the frontend checkout; it passed. No Computer Use call was made.

### Implementation Details

In [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx), clicking a typed global's root row now shows an eight-second toast. It distinguishes a captured click with a missing global ID, a missing Webview API, a successful `postMessage` send, and a synchronous send exception. The root row is wired when it has a global ID or a symbol name, so missing identity produces a visible explanation instead of a dead pointer cursor. The explicit variable-name button uses the same handler.

In [analysisPanels.ts](../../re-vscode/extension/src/analysisPanels.ts), a received global-declaration message produces a VS Code information notification before the handler runs. If the handler was not registered, VS Code shows that exact routing failure instead of silently dropping the optional callback.

In [extension.ts](../../re-vscode/extension/src/extension.ts), the listing opener now starts an OpenTelemetry operation, records receipt and completion/failure events, and passes the operation handle into `GeneratedSourceController.openGlobalEntityInColumn`. That correlates its bounded `source/map` request with the click trace. On failures, telemetry includes the error type, message, and up to 8 KiB of stack; the structured extension log retains the full stack and operation/trace IDs. This is still the same generated-header declaration opener used by Global Search.

### Problems and Resolutions

1. **Grafana could not reveal the previous failure point.** The earlier click route had no click-specific telemetry, and the last 30-minute query returned no matching events. Added Webview and extension-host notifications plus a trace around the source-map/open operation so the next click identifies the boundary.
2. **There was no permitted way to synthesize a real UI click in this turn.** The user explicitly said not to use Computer Use. The migration host was rebuilt and launched, but the click was not manually triggered. The diagnostics are now visible in the launched host; cause remains unconfirmed until the route emits an event or the toast shows a failure.

### Validation

| Check | Runs | Result |
|---|---:|---|
| `pnpm exec prettier --write extension/src/analysisPanels.ts extension/src/extension.ts webview/src/components/CodeDataListing.tsx` | 1 | Passed; all three files were already formatted after the edit. |
| `pnpm run dev:extension:real:migration` in `C:\RE\re-vscode` | 1 follow-up run; 5 total for the task | Passed in 13.68 seconds. Built the contracts, Webview, and extension; reused the real backend build because backend sources were unchanged; launched the migration Extension Development Host. Existing Vite warning about a JavaScript chunk larger than 500 kB remains. |
| `git diff --check` in `C:\RE\re` and `C:\RE\re-vscode` | 3 follow-up runs; 6 backend / 3 frontend total | Both passed with no whitespace errors. |
| Grafana Loki query `{service_name="recode-vscode"} |~ "listing.global.click|listing.global.declaration"`, `now-20m` through `now` | 1 | Returned zero matching entries (1,179 lines scanned). This query was made shortly after the new launch, so it does not yet establish whether a click reaches the host. |
| Computer Use | 0 | Not used, per the user's instruction. |
| Automated tests | 0 | Not run; the user requested diagnostics and a migration launch, not a test run. The integrated frontend build compiled the changed TypeScript. |

### Performance and Process Reflection

The task elapsed about **34 minutes 25 seconds** from the initial report at 17:26:27 UTC to this update at 18:00:52 UTC. The follow-up portion took about **5 minutes 52 seconds**: approximately 2 minutes for log and route inspection, 2 minutes for implementation, under 2 seconds for formatting and the Loki query, and 13.68 seconds for the integrated launch; the remainder was spent reviewing changes and updating this report. These investigation/edit splits are estimates. The full migration command has now run five times across the task: four successful launches and one earlier failed attempt caused by locked native build files. The follow-up build reused unchanged backend outputs and finished faster. No tests were added or run, and no parallel-agent or worktree conflicts occurred. On a similar issue, adding a receipt event and a Webview-local signal before another end-to-end launch would have made the first failed click much easier to classify.

### Final Outcome

The canonical global-ID fix remains in place, and the migration development host now includes visible diagnostics at the Webview and extension-host boundaries, along with Grafana-correlated tracing and full-stack failure logs for declaration opening. The requested migration command completed successfully. No click event was present in Loki immediately after launch, so the underlying runtime failure is not yet proven; the new toast text and `listing.global.*` trace will identify its stage on the next click. No Computer Use was used.

## Follow-up: Migration Listing Host Bridge

### Task Update

The user attached a new screenshot showing the Listing toast `Listing click captured for c_exit_complete; sent Symbols:5060 to VS Code.` while the declaration editor remained closed. They noted that the same global opens correctly from Global Search.

### Execution Timeline

- **After 2026-10-31 18:00 UTC** - Used the screenshot as evidence that the Webview row handler ran and called `openGlobalDeclaration` with `Symbols:5060`. Queried Grafana Loki and compared the Global Search event stream with the Listing bridge code.
- **Around 18:10 UTC** - Located the missing route: the migration Listing is rendered by `GlobalSearchViewProvider.openWidePanel`, whose `ProtocolBridge` had no global-declaration handler. The global route existed only on the separate `AnalysisPanelProvider` Listing. Global Search itself calls `GeneratedSourceController.openGlobalEntityInColumn` directly.
- **Around 18:11 UTC** - Added the missing callback to the migration-owned project panel. It opens the same generated-header declaration, shows the extension-host receipt toast, and records operation/trace events and full failure details.
- **2026-10-31 18:12 UTC** - Ran `pnpm run dev:extension:real:migration`; the build succeeded and started a fresh migration Extension Development Host in 13.48 seconds.
- **2026-10-31 18:12 UTC** - Ran `git diff --check` in both checkouts; both passed.

### Implementation Details

The actual tab titled `ReCode Listing` during migration is `GlobalSearchViewProvider`'s reusable `projectPanel`, with its own `ProtocolBridge`. Its bridge already routed function clicks but never registered `setOpenGlobalDeclarationHandler`, so the Webview's valid message had no host callback to invoke. The handler is now installed on that lifecycle bridge in [globalSearchView.ts](../../re-vscode/extension/src/globalSearchView.ts). It calls the same `GeneratedSourceController.openGlobalEntityInColumn` used by Global Search, with the adjacent editor column and a correlated operation handle. The earlier handler on the standalone `AnalysisPanelProvider` Listing remains for that separate panel type.

The new host route shows the same “click reached extension host” notification, records `listing.global.click.received` and declaration outcome events in Grafana, and includes the full stack in the extension output on failure. This complements the Webview toast added in [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx).

### Problems and Resolutions

1. **The Webview sent the click, but the migration Listing had no receiving callback.** The screenshot's local toast confirmed the selected row and canonical ID. Source inspection showed that only the standalone Listing registered a receiver; the migration `projectPanel` did not. Registered the callback on the lifecycle panel's bridge.
2. **The click path differs from Global Search.** Grafana showed successful `listing.global_search.route.started` / `.completed` events, and the corresponding Tempo trace showed `source/map` completed with `mapped_selected_global` in about 9.35 ms. Global Search invokes the generated-source opener directly, which bypasses the missing project-panel bridge registration. The migration Listing now routes through that same opener after its bridge receives the message.
3. **Formatting the full legacy `globalSearchView.ts` introduced unrelated reflow.** Restored that file to its original worktree state and re-applied only the route and helper additions. The final diff for that file contains only the intended 58 added lines.

### Validation

| Check | Runs | Result |
|---|---:|---|
| Grafana Loki query `{service_name="recode-vscode"} |~ "listing.global|openGlobalDeclaration|Symbols:5060"` | 1 | Found two successful Global Search route start/completion pairs and no migration Listing click event before the fix. |
| Grafana Tempo trace `1371648181d22b06ec0ec0fd6261884f` | 1 | Confirmed `source/map` succeeded with `recode.result=mapped_selected_global`; the backend span took 9.35 ms. |
| `pnpm run dev:extension:real:migration` in `C:\RE\re-vscode` | 1 continuation run; 6 total for the task | Passed in 13.48 seconds. Built contracts, Webview, and extension; reused unchanged backend sources; launched a fresh migration Extension Development Host. Vite's existing large-chunk warning remains. |
| `git diff --check` in both checkouts | 3 frontend / 3 backend runs in this continuation | All passed; the backend report was checked after its final update. |
| Automated tests / Computer Use | 0 / 0 | No tests were requested; no Computer Use was used. The integrated launch compiled the new extension bridge. |

### Performance and Process Reflection

From the prior report update at 18:00:52 to this update at about 18:12:31 UTC, roughly **11 minutes 39 seconds** elapsed. The diagnosis, source comparison, and small bridge change took about 7–8 minutes; the integrated build and launch took 13.48 seconds; the two final diff checks took about 0.34 seconds. The full migration launch has now run six times across the task: five successful launches and one earlier file-lock failure. One whole-file Prettier run was reverted because it reformatted unrelated legacy code; the final source diff is limited to the intended handler. No tests or parallel agents were used. The total elapsed time since the original task report is about **46 minutes 4 seconds**.

### Final Outcome

The root cause was the missing `openGlobalDeclaration` callback on the migration-owned Listing's `ProtocolBridge`. The callback now opens the declaration through Global Search's existing source path. The latest migration build launched successfully. The user's screenshot confirmed Webview click capture before this fix; post-fix visual clicking has not yet been independently confirmed, so the new host receipt toast and Grafana event remain the direct confirmation points in the fresh host.

## Follow-up: Remove Click Diagnostics and Narrow the Click Target

### Task Update

The user confirmed that declaration opening now works, then requested removal of the temporary click diagnostic UI and related instrumentation. They want declaration navigation only when clicking the variable name, with the pointer cursor on that name only; the surrounding Listing row must not navigate or look clickable. The attached screenshot shows the `.data` Listing row at `0x140017AF8` as `bool c_exit_complete = false` and points at the variable name area.

### Execution Timeline

- **2026-10-31 18:18:43 UTC** - Started the cleanup follow-up and recorded the request before making changes.
- **2026-10-31 18:20 UTC** - Completed the report update and ran a final backend `git diff --check`.

### Implementation Details

Removed the temporary eight-second Webview toast, its timer/state, and the click handler on the full data row from [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx). The global declaration action remains on the variable-name button only; `cursor-pointer` is now applied to that button and nowhere on the surrounding global row.

Removed the temporary extension-host receipt notifications and click-specific OpenTelemetry/log instrumentation. Kept the migration-owned Listing bridge route added to [globalSearchView.ts](../../re-vscode/extension/src/globalSearchView.ts), which invokes the same generated-header opener as Global Search. It displays an error only if opening fails. Restored the standalone Listing bridge to its prior behavior in [analysisPanels.ts](../../re-vscode/extension/src/analysisPanels.ts), and removed its temporary global-click telemetry from [extension.ts](../../re-vscode/extension/src/extension.ts).

### Problems and Resolutions

1. **Diagnostic UI was still attached to the entire root row.** Removed the row-level click handler and placed the pointer cursor only on the variable-name button, preserving click-to-open on the name itself.
2. **Temporary success notifications and trace noise were no longer needed after the user confirmed the fix.** Removed the local toast, extension-host information notification, and temporary click-specific telemetry/logging while retaining the actual migration Listing route and normal error handling.

### Validation

| Check | Runs | Result |
|---|---:|---|
| `pnpm run dev:extension:real:migration` in `C:\RE\re-vscode` | 1 cleanup run; 7 total for the task | Passed in 12.93 seconds. Built the changed Webview and extension and launched a fresh migration Extension Development Host; reused the unchanged real backend. Vite's existing large-chunk warning remains. |
| `git diff --check` in `C:\RE\re-vscode` and `C:\RE\re` | 2 frontend / 2 backend checks in this follow-up | All passed. |
| Search for removed diagnostic strings in the changed extension/Webview files | 1 | Returned no matches. The combined shell command used for this search returned status 1 because `rg` correctly found nothing; the separate diff checks passed. |
| Automated tests / Computer Use | 0 / 0 | Not requested and not used. The integrated migration build compiled the changed TypeScript. |

### Performance and Process Reflection

This cleanup took about **1 minute 28 seconds**, from 18:18:43 to 18:20:11 UTC: roughly 50 seconds editing/reviewing and updating the report, 12.93 seconds for the migration build and launch, and under one second for the final diff checks. The seven migration launches across this task include six successful runs and one earlier file-lock failure. No tests or UI automation were run. The diagnostic additions were removed directly without touching the working declaration-opening route.

### Final Outcome

The temporary click toasts, host receipt notifications, and diagnostic telemetry are removed. Clicking the global variable's name still opens its definition; the rest of the row has neither a click-to-open handler nor a pointer cursor. The latest migration development session launched successfully.
