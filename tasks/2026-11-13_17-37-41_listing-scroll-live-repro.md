# Task Execution Report: Live Listing Scroll Reproduction

## Task Statement

Inspect Grafana telemetry for the user's live GTA 5 listing reproduction: they navigated to `FUN_140ff3fe9`, scrolled upward, and the listing became stuck again. The previously attempted measurement-anchor expiry fix was canceled by the user and must remain canceled. Identify what the current instance logged, determine why manual scrolling is pulled back to the function, and implement a different fix that gives the viewport to the user after they start scrolling.

The user attached a screenshot of the ReCode Global Search panel beside the listing around `FUN_140ff3fe9`; arrows point to the function heading and the narrow vertical scrollbar thumb. The screenshot contains no separate task wording.

## Execution Timeline

- 2026-11-13 17:37:41 UTC — Started live-reproduction telemetry check; confirmed the canceled follow-up changes were absent from the frontend worktree.
- 2026-11-13 17:43 UTC — Queried Loki for the active GTA 5 Extension Host (PID 16980) and correlated the Global Search navigation, source-selection timing, and viewport positions. The search navigation aligned successfully; a later source-selection result applied after scrolling had already started.
- 2026-11-13 17:45 UTC — Matched periodic viewport jumps to the native source-selection reveal effect. Its dependency on the virtualizer's `scrollScale` can restart the reveal as row measurements change total listing height. Chose a scroll-intent revision captured when source selection begins, plus a latest-scale ref so measurements do not restart alignment.
- 2026-11-13 17:53 UTC — Implemented scroll-intent revision tracking in the app store and wired wheel, keyboard, pointer, and custom scrollbar input to it. The native selection reveal now suppresses a delayed reveal if the user moved the viewport after that selection began.
- 2026-11-13 17:56 UTC — Changed the reveal effect to read the latest scale through a ref and keyed it to the selection/header destination so row measurement updates do not repeat the same automatic scroll. Added a bounded TRACE event when manual scrolling suppresses a late reveal.
- 2026-11-13 17:59 UTC — Verified backend/frontend checkout paths. The workspace setup script encountered a noninteractive template-replacement prompt, preserved the existing workspace, and reported it ready.
- 2026-11-13 18:00 UTC — `pnpm run dev:extension:gta5` completed successfully and started the GTA 5 Extension Development Host.
- 2026-11-13 18:01 UTC — Ran a final frontend build after minor compatibility/formatting adjustments; it completed successfully.
- 2026-11-13 18:05 UTC — Completed the report and final worktree/status review.

## Implementation Details

- The live events establish that the initial search navigation completed with `target_found=true`, `aligned=true`, and one attempt.
- `listing.source_selection.started` occurred at 17:31:12.461Z and `listing.source_selection.applied` at 17:31:17.927Z (5.466 seconds later). The first repeated viewport jump back to row 4415001 was at 17:31:18.043Z, after the viewport had moved upward to row 4414984.
- Subsequent jumps from rows around 4414994 back to 4415001 repeated roughly every 1.8 seconds through 17:31:28.920Z without new Global Search navigation events. The source-selection Tempo trace includes a bounded `listing/range` response returning 512 rows in about 353 ms; this does not indicate a stuck backend request.
- The selected approach records a non-rendering user-scroll revision in the app store and captures it when native source selection starts. A late result may reveal itself only if no manual viewport movement occurred since that start. `CodeDataListing` reads the current scroll scale through a ref and only runs once per selection/header target, avoiding restart on measurement updates.
- [CodeDataListing.tsx](../re-vscode/webview/src/components/CodeDataListing.tsx) records user intent for wheel, keyboard, pointer, and custom-scrollbar movement; it cancels pending native-selection frames, skips late source-selection reveals after intervening scrolling, and reads the latest scale without depending on measurement changes.
- [store.ts](../re-vscode/webview/src/state/store.ts) captures the scroll-intent revision when a native source selection starts and exposes the last applied selection identity/revision without publishing a store update for each wheel event. It includes the revision in the existing source-selection TRACE events.
- [ListingScrollbar.tsx](../re-vscode/webview/src/components/ListingScrollbar.tsx) reports user-driven thumb, track, arrow, wheel, and keyboard movement to the listing. The callback is optional for existing standalone consumers.
- A suppressed late reveal emits `listing.selection.native_reveal_suppressed` with bounded selection and scroll revision fields, so the behavior can be checked in Loki/Tempo after the next repro.

## Problems and Resolutions

- Strongly correlated cause: repeated viewport resets begin just after a delayed native source selection is applied; `CodeDataListing`'s native-selection reveal depended on `scrollScale`, which is derived from total measured listing height. That dependency made the reveal effect eligible to re-run as the sparse virtualizer measured rows.
- The initial Global Search alignment itself completed; the backend returned its requested bounded range. No evidence from this trace indicates that the listing-range RPC is stuck.
- Two scrollbar patch attempts and one duplicate store patch did not apply because their context no longer matched after earlier edits. They took under one second each and were resolved by re-reading the focused source ranges and splitting the patches into smaller hunks.
- The first `setup_multi_workspace.bat` invocation displayed a Y/N replacement prompt without receiving a choice and printed an error about invalid choices (0.13 seconds, exit code 0). It explicitly kept the existing workspace and reported the multi-workspace as ready; no workspace file was replaced.

## Validation

- Grafana Loki: queried the `recode-vscode` stream for 2026-11-13 17:30:50–17:31:35 UTC. Correlated `listing.navigation.*`, `listing.source_selection.*`, and `listing.viewport.visible_loaded` events for PID 16980.
- Grafana Tempo: inspected source-selection trace `2f5017c6fe270c11efa973b6ea27d8ee`; its `rpc.listing.range` span returned 512 rows in 353.35 ms.
- Code inspection: reviewed `CodeDataListing.tsx`, `ListingScrollbar.tsx`, `virtualizer.ts`, `viewportAlignment.ts`, and selection/navigation state in `store.ts`.
- `git diff --check` — passed three times; no whitespace errors.
- `pnpm run dev:extension:gta5` — passed once (9.15 seconds). It compiled contracts, webview, and extension, reused the existing backend build/dependencies, packaged the GTA 5 migration profile, and started the Extension Development Host for the existing GTA 5 project. Vite reported its existing >500 kB chunk-size warning.
- `pnpm build:frontend` — passed once after the final source edits (6.62 seconds); contracts, Vite webview build, and extension TypeScript compilation succeeded. The same Vite chunk-size warning appeared.
- No tests were run; the task was to fix the behavior and inspect live traces, and the applicable development instruction says not to run tests unless requested. The integrated profile launch and final frontend build provided compilation validation.

## Performance and Process Reflection

- Total wall-clock duration: approximately 27 minutes 50 seconds (17:37:41–18:05:31 UTC).
- Estimated work split: about 13 minutes investigating telemetry and code paths, 9 minutes editing/reviewing and resolving patch contexts, about 5 minutes on report/checkout handling and final review, under 16 seconds in the two builds/launch command, and less than one second on the workspace prompt. Grafana/tool calls were synchronous and each returned in under one second; no polling waits were used.
- Validation counts and durations: `pnpm run dev:extension:gta5` ran once in 9.15 seconds; `pnpm build:frontend` ran once in 6.62 seconds; `git diff --check` ran three times and passed each time. The focused frontend build was repeated after small final edits so the final source state was compiled. No tests were run under the no-tests-unless-requested instruction.
- Three patch applications failed on stale context, each under one second; focused source rereads and smaller patches resolved them. The setup script's noninteractive prompt took 0.13 seconds and preserved the existing workspace. No parallel agents, alternate worktrees, merge conflicts, or duplicated implementation were involved.
- A similar task could be faster by querying narrowly filtered Grafana event families at the start and parsing only timestamps/position/trace fields, and by splitting source patches into smaller context-stable hunks. The initial combined Loki response was truncated because it returned too many entries.

## Final Outcome

- Grafana confirms the search navigation completed, while the delayed source-selection response landed after manual scrolling began. Repeated jumps correlate with the native selection reveal effect being rerun while the virtualizer's measurements changed.
- Implemented and compiled a different fix: auto-reveal stops after intervening user scroll, repeated reveal is decoupled from measured `scrollScale`, and a suppression event is available for the next trace review.
- Successfully launched the GTA 5 migration development profile. The next user repro can confirm the new `listing.selection.native_reveal_suppressed` event and verify that scrolling remains under user control.
- No tests were run. No backend changes were needed; the trace showed a bounded backend range call rather than a hung listing RPC. Remaining verification is the user's live reproduction in the launched extension host.
