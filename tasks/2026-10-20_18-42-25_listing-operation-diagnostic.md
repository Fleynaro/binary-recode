# Listing Operation Diagnostic

## Task Statement

Investigate why the ReCode listing fails to load instructions for operation `op_5d2fda35-ede9-4821-844f-6904375e1423`, use the attached screenshot and runtime evidence to identify the failure, and implement a focused fix. The user later reported that the same symptom remained under operation `op_2e46e57b-476d-4297-ae63-aa438f177625`. Run only focused backend checks, run the full frontend test suites except E2E, then run `pnpm run dev:extension:real:ready` from the frontend checkout and verify that the integrated real-backend session starts and serves listing instructions.

The user attached a VS Code Extension Development Host screenshot with a red error banner, Dismiss/Retry controls, many repeated `fin$0 [unknown]` rows, a `638 entries` indicator, external-symbol rows, and no visible decoded instruction rows. The Global Search pane displayed 3,180 results.

## Execution Timeline

- 2026-10-20 18:42:25 UTC - Began investigating the failed listing operation and created this report.
- 2026-10-20, approximately 18:45 UTC - Queried the first operation's Tempo trace. `listing/edges` failed while collecting a batched set of references for positions `[0, 512]`; nearby `listing/range` calls returned rows but reported unavailable XREF enrichment and `projection_failure`.
- 2026-10-20, approximately 18:50 UTC - Inspected the software-model listing projection. It already merges active chunk candidates with legacy instruction entities and chooses the latest publication per address, so the entity-storage migration was not missing from the listing projection.
- 2026-10-20, approximately 19:00 UTC - Added a fallback for the optional XREF batch in `listing/edges` and a focused unit test. A clean-fixture integration test passed, but did not reproduce the user's project state.
- 2026-10-20, approximately 19:05 UTC - Ran the first `dev:extension:real:ready` launch. Frontend and native backend compilation succeeded and the Extension Host opened; that backend stopped about 61 seconds later, so this was not a persistent runtime verification.
- 2026-10-20, approximately 19:10 UTC - The follow-up operation `op_2e46e57b-476d-4297-ae63-aa438f177625` showed a second failure path: native decompilation completed, but `decompiler/get` failed retrieving the generated source artifact. Frontend function selection awaited `function/get`, `cfg/get`, and `decompiler/get` together, so that failure prevented it from requesting the initial instruction window.
- 2026-10-20 19:17 UTC - Ran focused `BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts`; it passed.
- 2026-10-20, around 19:18 UTC - Changed the `decompiler/get` span to preserve bounded exception details, then built the RPC backend successfully with `.\build.bat rpc --no-test` (about 75 seconds).
- 2026-10-20, approximately 19:20-19:35 UTC - Changed frontend function selection so instruction loading no longer depends on source-artifact retrieval. Added a regression test and stabilized a Go To assertion that was sensitive to late viewport-edge requests. The focused new test passed. The first full frontend unit run exposed that assertion race; after correcting it, the complete unit run and all frontend integration suites passed.
- 2026-10-20 19:36:16 UTC - Started the final `pnpm run dev:extension:real:ready` command.
- 2026-10-20, approximately 19:36:46 UTC - The final frontend build, native backend build, extension preparation, and Extension Host launch completed successfully. The first discovery request ran before backend registration; a subsequent discovery found the live backend.
- 2026-10-20, approximately 19:37 UTC - Verified the live project state and called `listing/info`, `listing/range`, `instructions/get`, and `decompiler/get`. All succeeded; the instruction response included `MOV` at `0x140001000`.
- 2026-10-20, approximately 19:38 UTC - Verified the backend startup telemetry reported TRACE configuration loaded from dotenv and completed the final diff/report review.

## Implementation Details

- [runtime/rpc/service/listing.cppm](../runtime/rpc/service/listing.cppm) now treats reference/XREF enrichment in `listing/edges` as optional and returns an empty edge page when its batch is unavailable, matching the resilient behavior already used by `listing/range`.
- [runtime/rpc/tests/unit/function_listing_tests.cppm](../runtime/rpc/tests/unit/function_listing_tests.cppm) covers the unavailable reference-batch case. [runtime/rpc/API.md](../runtime/rpc/API.md) documents the fallback.
- [webview/src/state/store.ts](../../re-vscode/webview/src/state/store.ts) now loads and commits function metadata/CFG first, then requests generated decompiler source separately while it loads the initial instruction window. A source-artifact failure is shown as a source-loading error but cannot suppress `instructions/get`.
- [webview/tests/store.test.ts](../../re-vscode/webview/tests/store.test.ts) verifies that the selected function and initial instruction cache remain available when `decompiler/get` rejects.
- [webview/tests/codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx) now waits for and checks both Go To resolution calls by method and parameters. The old last-call assertion could fail when an unrelated asynchronous viewport-edge request arrived later.
- [runtime/rpc/service/functions.cppm](../runtime/rpc/service/functions.cppm) now records the caught standard exception on the `decompiler.artifact.get` span, with a bounded generic diagnostic for non-standard exceptions. This preserves useful failure detail without adding source or request payloads to telemetry.

## Problems and Resolutions

- The first operation failed in optional `listing/edges` XREF enrichment. A focused backend fallback and unit test were added. The follow-up operation exposed a distinct `decompiler/get` artifact-retrieval failure, so the edge fallback alone did not solve the missing instruction window.
- The operation `op_2e46e57b-476d-4297-ae63-aa438f177625` showed native decompilation succeeded for `filler_engine_a` at `0x140001000` (four instructions and 89 bytes of C output), but the original span replaced the caught exception with generic text. The new instrumentation preserves the exception detail for the next occurrence.
- A fresh standalone backend session and the final ready-mode session both retrieved source successfully for the same fixture function. The original artifact exception therefore remains unreproduced; no backend storage root cause is claimed. The frontend change removes its impact on instruction loading even if source retrieval fails again.
- The first full frontend unit run failed one Go To assertion because a delayed `listing/edges` call became the last API call; two Vitest worker update timeouts were also reported. The focused Go To rerun passed. The test now asserts the two relevant resolution calls directly, and the second full unit run passed.
- The initial ready-mode RPC discovery ran before the backend had published its instance manifest and returned no instances. A subsequent discovery found the intended live real backend. The final command exited successfully and that backend remained live for RPC verification.
- The first listing integration test and standalone repro used clean/prepared fixture state, which did not reproduce the original project-only failure. The final verification therefore confirms the mitigation and ready-mode runtime, not the unknown backend artifact failure's root cause.

## Validation

### Backend

- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingQueriesPreserveRowsAndEdges` - passed. Three CTest entries passed; the selected RPC test took 6.81 seconds and CTest took 7.31 seconds.
- `.\build.bat rpc --test --gtest_filter=RuntimeRpcListing.EdgesReturnEmptyPageWhenReferenceBatchUnavailable` - first run failed because its assertion compared a normalized span outcome with a detailed result attribute; after correcting the assertion, the focused run passed (3/3 CTest entries, 0.11 seconds).
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts` - passed (3/3 CTest entries, 5.08 seconds). The fixture did not reproduce the intermittent artifact error.
- `.\build.bat rpc --no-test` after the telemetry change - compiled successfully in approximately 75 seconds. The focused RPC test configuration also regenerated/compiled 408 incremental C++ module steps before its test run. No complete backend test suite was run, following the user's instruction to keep backend checks focused.

### Frontend

- `pnpm --filter @recode/webview test -- tests/store.test.ts` - passed 18/18 tests in 17.35 seconds.
- First `pnpm test:unit` - failed 1 of 333 Webview tests due to the late `listing/edges` call invalidating the last-call assertion; Vitest also reported two worker `onTaskUpdate` timeouts. The overall failed-run wall time was not retained.
- Focused Go To regression rerun - passed 1/1. Its exact duration was not retained.
- Second `pnpm test:unit` - passed: tools 20/20, Webview 333/333 (2m42s), extension 167/167 (about 48s). This was the full frontend unit suite.
- `pnpm test:integration` - passed.
- `pnpm test:integration:real` - passed; reported `recode-cpp23/1.0` readiness.
- `pnpm test:integration:vscode` - passed; VS Code integration reported 12 passing tests in about 12 seconds, in addition to its build step.
- No frontend E2E command was run.

### Final integrated session

- `pnpm run dev:extension:real:ready` - exited successfully after about 31 seconds. It rebuilt the frontend, ran the real backend build in `RelWithDebInfo`, prepared the extension, launched the VS Code Extension Development Host, and started a live real backend. Frontend output included a non-blocking Vite large-chunk warning; npm/TLS and Copilot API notices also appeared.
- `runtime/rpc/rpc-agent.bat discover` - after startup, found the live instance for the intended backend worktree (PID 39644 at verification time).
- `project/status` - returned `open`, `ready` for the prepared analyzed integration project.
- `listing/info` - returned 11,877 entries, image `image.real-ready-test-analyzers`.
- `listing/range` - returned 20 rows successfully, including code/instruction rows.
- `instructions/get` - returned the initial instruction range successfully; the first instruction was `MOV` at `0x140001000`.
- `decompiler/get` - returned generated C source for `filler_engine_a` successfully.
- Inspected the backend `.env` logging settings and queried the startup record in Loki. The current backend reported both global and component logging sources as `dotenv`, with TRACE minimum severity.
- `git diff --check` passed in both checkouts. Git emitted only line-ending normalization warnings for files with existing mixed line endings.

## Performance and Process Reflection

Total elapsed wall time from task start through the final report update was about 56 minutes (18:42-19:38 UTC). Approximate effort was 30 minutes of trace/source investigation, 8 minutes of implementation and review, and 18 minutes in builds, tests, extension startup, and tool waits. The backend focused tests were selected instead of a full suite because the user explicitly requested focused backend checks. Frontend validation used the complete unit and integration suites and excluded E2E as requested.

Measured checks: the new frontend store test took 17.35 seconds; the successful full unit run reported 2m42s for Webview and about 48s for extension tests; focused backend tests took 0.11s, 5.08s, and 7.31s CTest wall time respectively; the telemetry rebuild took about 75 seconds; the final ready command took about 31 seconds. Durations for the failed full frontend run and integration scripts were not retained, so they are not estimated as precise values here. One full frontend unit suite was repeated after fixing its asynchronous assertion. There were no parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation edits. The first `workspace/load` diagnostic produced an unnecessarily large response; subsequent runtime checks used narrower methods and bounded output. A similar investigation would be faster by starting with narrowly scoped RPC operations and adding the selection-failure regression before the first full unit run.

## Final Outcome

The missing instruction-window failure is addressed: generated-source retrieval is now independent of instruction loading, with regression coverage. The optional listing XREF failure also has a backend fallback. The full frontend unit/integration checks passed excluding E2E, focused backend checks passed, and the final real-ready session compiled and remained live while returning listing rows and instruction data.

The original runtime `decompiler/get` artifact exception was not reproduced in the prepared real-ready project, so its underlying storage/runtime cause remains unknown. The new backend span records its exception details if it occurs again. The ready-mode verification exercised its prepared integration fixture; it did not recreate the exact original project state.
