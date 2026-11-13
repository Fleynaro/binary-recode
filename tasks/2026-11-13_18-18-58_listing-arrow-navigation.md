# Listing Arrow Navigation Regression

## Task Statement

Investigate and fix the frontend Code/Data Listing arrow-navigation bug in the currently running `dev:extension:gta5` profile. When the user clicks the `JMP` operand targeting `0x140ff405c` on the instruction at `0x140025902` (shown in the first attached screenshot), the Listing navigates to the wrong visible location (shown in the second screenshot). Inspect Listing traces in Grafana to identify the failure and use the evidence to implement a fix.

The first screenshot shows `JMP 0x140ff405c` at `0x140025902`. The second screenshot shows a Listing viewport around `0x140FF3EC3` through `0x140FF3F23`, with overlapping flow arrows, function headers including `FUN_140ff3ebd`, and the requested destination address shown offscreen near the lower-left edge.

## Execution Timeline

- 2026-11-13 18:18:58 UTC: Began the investigation, checked repository state, found frontend checkout, and searched the Listing navigation implementation.
- 2026-11-13 18:20 UTC (approx.): Queried Tempo for the GTA5 Extension Host's Listing navigation traces. The backend resolver maps `0x140FF405C` to position `4,415,054`, and the row at that position is the expected `JMP` instruction. Frontend traces show the reveal's target position, row-load stage, and viewport-alignment result.
- 2026-11-13 18:23 UTC (approx.): Queried the live GTA5 backend read-only with `rpc-agent.bat`; project status was open/ready. `listing/resolvePosition` confirmed `0x140FF405C -> 4,415,054` and `0x140025902 -> 40,120`; `listing/range` at `4,415,054` returned `entry.0x140FF405C`.
- 2026-11-13 18:24 UTC (approx.): Identified that reveal expanded collapsed PE segments but not collapsed function bodies. Added reveal expansion and a component regression test.
- 2026-11-13 18:27 UTC (approx.): The first focused test exposed stale React callback dependencies; added the collapsed-function range map, its layout key, and state setter to the reveal callback dependencies.
- 2026-11-13 18:28 UTC (approx.): Focused regression passed; full `CodeDataListing` test file passed 78/78, and webview typecheck passed.
- 2026-11-13 18:29 UTC (approx.): Ran `pnpm run dev:extension:gta5`; frontend and extension compiled, backend build was reused because sources were unchanged, and an integrated GTA5 ready-mode host launched.
- 2026-11-13 18:30:43 UTC: Confirmed the newly launched backend endpoint is live and the GTA5 project is open/ready; `git diff --check` passed.

## Implementation Details

- In [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx), address reveal now detects whether its canonical target position lies inside a currently collapsed function range, removes that function from the folded state, waits for the layout update, and then continues normal bounded row loading and viewport alignment. The reveal callback tracks the collapsed-function range map and current collapse layout key so an address click sees the latest state.
- In [codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx), added a regression that folds a function, clicks a `JMP` operand targeting an instruction in that body, and verifies that reveal expands the function and mounts the destination row.
- No backend changes, schema changes, or environment variables were required. The implementation inspects only the active user-collapsed function ranges; it does not load project functions or listing data.

## Problems and Resolutions

- The initial combined repository inspection used unsupported PowerShell `Get-Date -AsUTC`; the command still exposed the relevant source search results. Subsequent report timestamps came from the UTC clock tool.
- Initial CUA visual inspection found the GTA5 Extension Development Host window minimized. The tool could not capture its contents, so live backend RPC and Grafana trace data were used as evidence; after the relaunch, runtime RPC confirmed the new host is live and ready.
- The first broad test invocation produced no output for 90 seconds and was interrupted. Re-running with the verbose reporter showed that the full file takes about 89 seconds, mostly from existing per-test waits; it completed successfully.
- The first targeted regression run failed because the new reveal logic used a stale callback closure that omitted the collapsed-function map and its layout key from the dependency list. Those dependencies were added; the focused rerun and full file then passed.
- A broad frontend typecheck completed successfully. The integrated frontend build reported the existing >500 kB JavaScript chunk advisory; it did not fail the build.

## Validation

- Grafana Tempo query for `span.rpc.method = "listing/resolvePosition"` and trace fetch `788d80527de4e3aee0406e1f49a0b712`: backend reached `rpc.listing.resolve_position`, returned `position_resolved`, and used bounded listing scopes. Direct live RPC subsequently confirmed the exact requested address and row.
- Grafana Tempo traces for `listing.navigation.reveal` at target position `4,415,054` and related `listing.navigation.viewport_alignment` spans: row-loading stages completed from cache, but alignment reported `target_found=false` after six attempts. The following reveal targeted source position `40,120`. This is consistent with the target row being hidden by a folded function body.
- Live RPC: `project/status` returned `state=open`, `analysisStatus=ready`; `listing/resolvePosition` returned `0x140FF405C` at `4,415,054` and `0x140025902` at `40,120`; `listing/range` at `4,415,054` returned `JMP` at `0x140FF405C`.
- First focused regression attempt: `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 --testNamePattern="expands a folded function" --reporter=verbose` — failed in 4.2 s before the callback dependency correction, as intended to expose the incomplete implementation.
- Focused regression rerun with the same command — passed (one test, 3.15 s).
- Full Listing component tests: `pnpm --filter @recode/webview exec vitest run tests/codeDataListing.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 --reporter=verbose` — passed, 78/78 tests in 89.30 s.
- `pnpm --filter @recode/webview typecheck` — passed in 7.22 s.
- `pnpm run dev:extension:gta5` — passed in 9.58 s. The profile detected the existing GTA5 project and started a new ready-mode extension host; `project/status` on its newly discovered backend returned open/ready.
- `git diff --check` — passed.
- Initial full test command without verbose reporter was interrupted after 90 s with no output. No code failure was reported; the verbose retry completed in 89.30 s.
- C: drive availability before integrated launch was 48.8 GiB free. No task-generated large temporary files were created or retained.

## Performance and Process Reflection

- Total wall-clock duration: approximately 11 minutes 45 seconds (18:18:58–18:30:43 UTC).
- Estimated time by activity: about 5 minutes 15 seconds for Grafana/RPC/source investigation; 2 minutes 20 seconds for implementation and regression setup; 4 minutes 10 seconds for tests, typecheck, build/launch, and final checks. These activity splits are estimates from tool-call timing and the recorded command durations.
- Timed validation: first broad test attempt 90 seconds until interruption; targeted regression failure 4.2 seconds; targeted regression pass 3.15 seconds; full Listing component tests 89.30 seconds; typecheck 7.22 seconds; GTA5 profile build/launch 9.58 seconds; final live RPC and diff checks under 1 second each.
- One focused test run was used first for fast feedback, followed by the full directly related component test file because this changes Listing reveal behavior. No unrelated project suite was run.
- The test command without verbose output cost 90 seconds before being interrupted. Starting with `--reporter=verbose` would have shown the suite's slow existing per-test waits and saved the otherwise opaque first attempt.
- No parallel agents or worktrees were used; there were no merge or rebase conflicts. No code-generation or backend build work was needed; the integrated launcher reused the unchanged backend build.
- The UI inspection path was blocked by a minimized window; querying Grafana and the active backend RPC was a more direct diagnostic path and confirmed the address/position mapping.

## Final Outcome

The frontend now expands a folded destination function before scrolling to an address within its body. The regression test covers a click on a JMP operand into a folded function. Focused and full Listing tests, frontend typecheck, integrated GTA5 profile launch, live backend readiness, and diff checks passed.

The new Extension Development Host is running in ready mode on the existing GTA5 project. Visual confirmation of the final viewport was unavailable because the CUA window observation found the profile minimized; the same reveal behavior is verified by the regression test and the newly launched host is confirmed ready through runtime RPC. No follow-up work is known.
