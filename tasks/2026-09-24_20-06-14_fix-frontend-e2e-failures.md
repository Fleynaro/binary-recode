# Fix Frontend E2E Failures

## Task Statement

Fix the remaining mock and real-backend frontend E2E failures so the E2E checks pass after the extension packaging startup issue was fixed. Diagnose the failures, implement the necessary fixes, and rerun the affected E2E suites.

## Execution Timeline

- 2026-09-24 20:06:14 UTC: Began by locating the two failing test assertions and their captured run artifacts.
- 2026-09-24 20:06 UTC: Started independent read-only diagnostics for the mock listing timeout and real-backend analysis timeout; implementation is deferred until both causes are evidence-based.
- Baseline evidence: mock E2E ran 10 tests (9 passed, 1 listing viewport timeout). Real E2E activated the extension and reached backend `ready`, then timed out waiting for native analysis completion (0 passed, 1 failed, 5 pending).
- 2026-09-24 20:07 UTC: Confirmed the real backend returned successful completed analysis; the E2E test incorrectly expected response payload status in a lifecycle event that intentionally stores only method and operation ID. Updated both affected real-test predicates and began focused validation.
- 2026-09-24 20:07 UTC: Ran the focused extension typecheck and the full unit suite; typecheck passed and all 131 webview tests plus extension/node unit checks passed.
- 2026-09-24 20:09 UTC: Started the focused real listing E2E validation; it passed the native-analysis completion gate and proceeded into Global Search and listing navigation.
- The focused real listing run later failed at a subsequent assertion after exercising generated source, instruction listing, and symbol navigation; the captured result is being summarized before selecting any additional fix.
- 2026-09-24 20:15-20:19 UTC: Updated the mock test to wait for the selected source row and replayed viewport to settle, then reran the full mock suite; all 10 tests passed.
- 2026-09-24 20:21-20:23 UTC: Ran the real type-expression E2E after updating its duplicated analysis-completion predicate; the full scenario passed.
- 2026-09-24 20:24-20:26 UTC: The real listing failure was traced to another impossible test predicate: `TestHooks` intentionally stores only RPC method and operation ID, while the test expected request-line and response-address payloads. Replaced those RPC-payload assumptions with an explicit source-symbol revision and resolved source range check.
- 2026-09-24 20:29-20:32 UTC: Re-ran the focused real listing scenario; native analysis, source navigation, and the mapped C return assertion all passed.
- 2026-09-24 20:32-20:35 UTC: Ran the full mock listing-flow suite; all 9 tests passed, including manual scrolling and source-line/listing synchronization.
- 2026-09-24 20:36-20:37 UTC: Ran the mock listing performance suite; its viewport-jump latency test passed.
- 2026-09-24 20:37-20:39 UTC: Ran the mock Global Search E2E suite; its search/filter/listing navigation test passed.

## Implementation Details

- The mock listing assertion in [`native.test.ts`](../../re-vscode/e2e/native.test.ts) now waits for a selected addressed source row and two seconds of a stable viewport before forcing scroll-to-top. This respects [`analysisPanels.ts`](../../re-vscode/extension/src/analysisPanels.ts), which can replay source-selection messages for up to 1.5 seconds after a WebView becomes ready.
- Real analysis completion predicates were updated in [`real-backend-smoke.test.ts`](../../re-vscode/e2e/real-backend-smoke.test.ts) and [`real-type-expression.test.ts`](../../re-vscode/e2e/real-type-expression.test.ts) to recognize `rpc.response` for `analysis/start`, emitted only after `BackendClient` validates the response. The generated-header check remains as confirmation that the project was persisted.
- [`TestHooks`](../../re-vscode/extension/src/testHooks.ts) now persists a monotonic `activeSymbolRevision` and the full `ResolveSymbolResponse`. The real listing E2E captures the revision before clicking the assembly row, then checks that navigation produces a newer source-symbol resolution at the mapped return line. This replaces checks for RPC payload fields that are intentionally omitted from test event logs.

## Problems and Resolutions

- Pending.

## Validation

- Baseline `pnpm test:unit` — passed: 131 webview tests, 4 real-backend resolver tests, 3 telemetry tests, 4 write-notification tests, and extension source mapping checks. Vitest reported 38.19 seconds; the full command completed in about 42 seconds.
- `pnpm --filter recode-vscode typecheck` — passed after the real E2E predicate update.
- `pnpm exec prettier e2e/real-backend-smoke.test.ts e2e/real-type-expression.test.ts --check` — initially failed on formatting; ran Prettier write, then the check passed.
- `pnpm exec eslint e2e/real-backend-smoke.test.ts e2e/real-type-expression.test.ts` — passed.
- Focused `pnpm test:e2e:real:listing` — passed the native-analysis completion gate and proceeded into Global Search, listing navigation, and later assertions; it subsequently failed on a later condition, currently under diagnosis.
- `pnpm test:e2e` — passed all 10 tests after the mock viewport synchronization fix. Runner time: about 3 minutes 57 seconds. Artifacts: `test-artifacts/e2e/2026-09-24T20-15-15-100Z-36480/`.
- `pnpm test:e2e:real:type-expression` — passed its full real type-expression scenario in about 1 minute 13 seconds. Artifacts: `test-artifacts/e2e/2026-09-24T20-21-12-119Z-27772/`.
- `pnpm test:e2e:real:listing` — passed the complete project, analyzer, search, listing, and reverse source-mapping scenario (1 passing, 5 other scenarios pending by focused-run selection). E2E case time: about 52 seconds. Artifacts: `test-artifacts/e2e/2026-09-24T20-29-59-417Z-39028/`.
- `pnpm test:e2e:listing-flow` — passed all 9 mock listing-flow tests, including `keeps manual scrolling stable and does not recenter a directly clicked instruction`. Runner time: about 3 minutes 10 seconds. Artifacts: `test-artifacts/e2e/2026-09-24T20-32-35-370Z-35644/`.
- `pnpm test:e2e:listing` — passed the viewport jump latency test (1 passing, 12 seconds test time). Artifacts: `test-artifacts/e2e/2026-09-24T20-36-05-132Z-24852/`.
- `pnpm test:e2e:global-search` — passed its search/filter/listing navigation test (1 passing, 25 seconds test time). Artifacts: `test-artifacts/e2e/2026-09-24T20-37-42-473Z-2344/`.
- The focused real listing rerun completed with a later failure after the analysis wait; its exact result and next fix are pending diagnosis.
- `pnpm exec prettier e2e/native.test.ts e2e/real-backend-smoke.test.ts e2e/real-type-expression.test.ts --check`, `pnpm exec eslint` on the same files, and `git diff --check` — passed.
- A second real listing rerun found that its event predicate is unsatisfiable: `TestHooks.rpc` records only `{ operationId }` in each RPC detail, but the test looked for `detail.line` and `detail.address`. The test now observes a revisioned `activeSymbol` result rather than undeclared RPC fields; validation is pending.

## Performance and Process Reflection

- Total duration and command timings: pending.
- Investigation, editing, builds, tests, and wait times: pending.
- No parallel worktrees are planned.

## Final Outcome

- Pending.
