# Execution Report: Fix Project Events Inspector Response Parsing

## Task Statement

Fix the Project Events Log inspector failure reported when opening an event: the UI shows `Malformed response for events/get: required fields are missing`, and the inspector does not display the selected event. Investigate the frontend/backend RPC contract and implement the appropriate correction so event details load reliably. The user attached a screenshot showing the Project Events timeline with three loaded `Type File State Changed` events, the second event selected, and the malformed-response message in the Event Inspector.

## Execution Timeline

- 2026-10-07 23:03:53 UTC — Located the feature implementation in the paired worktree and created this report before editing.
- 2026-10-07 23:04 UTC — Compared the native `events/get` response construction with both Extension Host and Webview validators. Found that both validators required the detail object itself to satisfy the compact-list-row shape.
- 2026-10-07 23:05 UTC — Updated both validators to validate the nested summary and cross-check shared event identity/type fields. Added focused positive and negative contract tests.
- 2026-10-07 23:06 UTC — Typecheck, focused Webview and Extension Host tests, and whitespace validation passed; finalized this report.

## Implementation Details

- Corrected [`../re-vscode/webview/src/lib/rpcClient.ts`](../re-vscode/webview/src/lib/rpcClient.ts) and [`../re-vscode/extension/src/backendClient.ts`](../re-vscode/extension/src/backendClient.ts): `events/get` now validates the compact list item under `summary`, and checks root `eventId`, sequence, timestamp, aggregate kind, event type, and source against it. Inspector-only technical provenance continues to be validated at the root.
- Added a Webview RPC boundary test in [`../re-vscode/webview/tests/rpcClient.test.ts`](../re-vscode/webview/tests/rpcClient.test.ts) that accepts the actual inspector DTO layout and still rejects a mismatched event type.
- Added an Extension Host backend-client test in [`../re-vscode/extension/tests/backendClient.test.ts`](../re-vscode/extension/tests/backendClient.test.ts) for the same production-shaped DTO.
- The native backend already returns the intended layout: nested compact `summary` plus inspector provenance fields at the root. No backend change was necessary.

## Problems and Resolutions

- The response validator reused `isEventHistoryItem` on the whole detail response. That validator requires list-only root properties such as `kind`, `title`, and `operationId`; the `events/get` contract instead exposes those fields under `summary` and uses `eventType` and provenance fields at the root. Both transport boundaries rejected valid backend responses. The validators now check each shape at its proper level and preserve consistency checks across the nested and root identities.
- The first `pnpm exec vitest ...` attempt ran from the monorepo root, where Vitest is not a root dependency; it failed immediately with “Command `vitest` not found.” Reran via the Webview package script, which passed.
- The first typecheck found that the nested summary remained typed as `unknown`; added explicit record narrowing before reading its properties. The subsequent full frontend typecheck passed.

## Validation

- `pnpm typecheck` from the frontend worktree — passed (contracts build, Webview typecheck, Extension Host typecheck; 19.1 seconds on the successful run).
- `pnpm --filter @recode/webview test -- tests/rpcClient.test.ts tests/eventsLogViewer.test.tsx` — passed, 26 tests across 2 files (3.49 seconds reported by Vitest).
- `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts` — passed, 34 tests (9.41 seconds reported by the test runner).
- `git diff --check` in the frontend worktree — passed.
- No native rebuild was needed because the backend response implementation and its wire contract were unchanged.

## Performance and Process Reflection

- Total elapsed wall-clock time was about 2 minutes 47 seconds (23:03:53–23:06:40 UTC).
- Investigation and diff review took about 1 minute; edits and report updates about 1 minute; successful checks took about 30 seconds of wall time including command startup. No full-project tests or native builds were repeated because the change was isolated to frontend response validation.
- One root-level test invocation failed due to package command scope, and the first typecheck run exposed a local type-narrowing issue. Both were corrected immediately. No parallel agents or worktree conflicts occurred.
- For similar monorepo tasks, invoke package-local test scripts from the outset and use the existing shared response fixtures where possible.

## Final Outcome

The malformed-response error came from frontend validation, not from the backend event record or selection flow. Both transport validators now accept the contract's real `events/get` shape while checking that summary identity and type match the inspector root. Focused tests and typechecks pass. No implementation work remains for this fix.
