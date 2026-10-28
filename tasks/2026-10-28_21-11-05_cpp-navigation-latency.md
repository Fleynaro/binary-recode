# C++ Source Navigation Latency and Header Navigation

## Task Statement

Investigate the reported delay for operation `op_ba6b4a4a-a735-4653-b970-8b2154ed3524` and fix C++ source navigation in the VS Code extension. The attached screenshot shows the generated function source's header include and the CodeLens actions “Go to References” and “Go to Declaration.” The user reports that F12 and Go to Declaration do not navigate to the corresponding `.h` file, and Go to References is slow. Use Grafana and source code to identify the cause, preserve existing navigation behavior, add focused regression coverage, and launch the integrated ready-mode frontend after validation.

## Execution Timeline

- **2026-10-28 21:11:05 UTC** — Began investigation in backend checkout `C:\RE\re` and frontend checkout `C:\RE\re-vscode`.
- **21:14 UTC (approx.)** — Queried Grafana Loki and Tempo for the reported operation. Loki records `symbol/references` at 6,185,809 µs server time while client-to-backend transport is 1 ms. The correlated Tempo trace contains 11,961 spans, including 1,711 SQLite query snapshots and 3,424 PRAGMA spans.
- **21:17 UTC (approx.)** — Traced the delay to `SearchRpcService::symbol_references`: it traversed the full function inventory, checked materialization, and loaded generated artifacts even when the selected symbol identified one function.
- **21:20 UTC (approx.)** — Traced missing header navigation to the bounded remembered-source overlay: listing navigation remembers the opened function `.cpp`, but omits its paired `.h`. F12 and Go to Declaration resolve paths through the generated-source tree.
- **21:22 UTC** — Implemented an indexed reverse-reference path for function identities and changed the bounded frontend overlay to derive/merge the sibling `.h` from a remembered `.cpp`. Added focused regression tests for both.
- **21:22 UTC** — Frontend typecheck passed. The first direct test command could not find `tsx` at the workspace root; rerunning through the filtered package passed all 6 cases.
- **21:26 UTC** — Focused backend build/test passed. The build regenerated/rebuilt a broad C++ module dependency graph (641 steps); then the exact integration case was run directly and passed.
- **21:32 UTC (approx.)** — `pnpm run dev:extension:real:ready` completed successfully in the frontend checkout, built the extension/backend, and launched the VS Code Extension Development Host in ready mode.
- **21:32:43 UTC** — Reviewed both checkout diffs; `git diff --check` passed in each.
- **21:33 UTC** — Completed final report and verified focused source/test locations and clean diffs.

## Implementation Details

The reported RPC delay was server-side rather than transport latency: Loki logged a 6.19 s `symbol/references` handler, while client-to-backend transport was 1 ms. The trace showed substantial repeated SQLite and event-store activity. The previous function-reference path enumerated `context_.functions`, checked generated artifacts, and conditionally built source maps across the inventory.

For function identities, [`runtime/rpc/service/search.cppm`](../runtime/rpc/service/search.cppm) now looks up the target using indexed `function_by_identity`, reads incoming references through the indexed reverse-reference page API, and resolves source owners in bounded set-oriented batches through `function_candidates_containing_batch`. It only loads artifacts for the target and callers already materialized, adds the target header map for declaration navigation, and records bounded-work OTel attributes. This avoids a full function/artifact walk for this request. Other symbol categories retain their existing paths.

The source tree for large projects is intentionally a bounded summary, so it may not contain every generated source file. [`extension/src/generatedSourceInventory.ts`](../../re-vscode/extension/src/generatedSourceInventory.ts) now augments that summary with a missing sibling `.h` for a remembered function `.cpp`. It prefers the current backend path when a function was renamed, avoids duplicate headers, and operates only on the already-bounded remembered-file set. This makes the header available to include resolution and declaration lookup without fetching the full source tree.

Focused regressions were added in [`runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm`](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm) and [`extension/tests/generatedSourceInventory.test.ts`](../../re-vscode/extension/tests/generatedSourceInventory.test.ts).

## Problems and Resolutions

- **Slow Go to References:** The handler did project-wide work for a function-specific request. Replaced that function path with indexed target/reference queries and bounded caller lookup; the regression checks that inspected function/artifact counts remain below the project function count and that the target declaration is returned.
- **F12 / Go to Declaration did not find the generated header:** The source inventory remembered the `.cpp` opened through listing navigation, but not its paired `.h`. The overlay now adds that sibling while preserving an authoritative current path and bounded memory behavior.
- **Runtime replay:** RPC discovery before the ready-mode launch found no live backend, so the reported operation was diagnosed from its correlated Grafana trace/logs and covered with a focused backend integration test. The ready-mode extension was subsequently launched; this task did not manually click F12 in the UI.
- **Validation command scope:** `pnpm exec tsx --test extension/tests/generatedSourceInventory.test.ts` failed in 0.45 s because the root workspace could not resolve package-local `tsx`; the package-filtered command passed. A combined `&&` status command was also rejected by Windows PowerShell (about 0.2 s); rerunning the checks with PowerShell separators succeeded. One inspection command referenced a backend path from the frontend checkout and returned “path not found”; no source was changed by it.

## Validation

- `pnpm --filter recode-vscode typecheck` — passed (3.46 s).
- `pnpm exec tsx --test extension/tests/generatedSourceInventory.test.ts` — failed immediately because `tsx` is package-scoped (0.45 s); not a code failure.
- `pnpm --filter recode-vscode exec tsx --test tests/generatedSourceInventory.test.ts` — passed, 6/6 (1.77 s wall; 0.83 s test-reported duration).
- `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReferencesUseIndexedOwnersInsteadOfWalkingAllFunctions` — selected CTest checks passed, 3/3 executables in 9.09 s. The full command took approximately 3 min 15 s because CMake regenerated and rebuilt 641 C++ module steps.
- `runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.FunctionReferencesUseIndexedOwnersInsteadOfWalkingAllFunctions` from `build` — passed exactly 1/1 selected integration test; 1.522 s test body, 2.389 s total.
- `pnpm run dev:extension:real:ready` from `C:\RE\re-vscode` — passed; frontend bundle and backend build completed, then the Extension Development Host opened in ready mode. The backend build recompiled 334 steps and took approximately 107 s.
- `git diff --check` — passed in both backend and frontend checkouts.
- Full backend/frontend suites and E2E were not run; validation stayed focused on the changed code.

## Performance and Process Reflection

- **Total wall-clock duration:** Approximately 22 min 29 s, from 21:11:05 UTC to 21:33:34 UTC.
- **Investigation:** Approximately 9 min across Grafana trace/log inspection and code tracing.
- **Editing:** Approximately 2 min for the targeted implementation and regression coverage.
- **Focused validation:** Frontend typecheck 3.46 s; frontend unit test 1.77 s wall; backend focused test body 1.522 s and direct command 2.389 s. The focused CMake/CTest invocation took about 3 min 15 s overall, primarily due to a 641-step module rebuild. The required ready-mode launcher rebuilt 334 steps in approximately 107 s before starting VS Code.
- **Retries/tooling:** One package-scope test invocation and two inspection commands failed due to command/workspace selection; their retries succeeded or were unnecessary. They caused under a minute of overhead. No parallel agents, worktree conflicts, or duplicated code edits occurred.
- **Validation choice:** Used only typecheck, directly affected unit/integration tests, `git diff --check`, and the required ready-mode launch. Full suites and E2E were intentionally skipped to keep feedback focused, consistent with the user's earlier instruction.
- **Process improvement:** The backend test build and ready launcher used different build configurations/target dependency paths and each rebuilt many modules. Reusing the built backend/configuration for the launch, when supported, would reduce this setup cost. The Grafana trace was highly informative, but should be paired with a live RPC reproduction in a future validation pass when the intended project instance is available.

## Final Outcome

Implemented the indexed function-reference path and bounded `.cpp`/`.h` source-inventory pairing. Focused backend and frontend tests passed, both diffs are clean, and the ready-mode VS Code Extension Development Host is running for interactive verification. The original operation's 6.19 s duration is supported by Grafana evidence; no post-fix live latency measurement was taken. Full suites, E2E, and manual F12 interaction were not performed. Other symbol-reference categories were not changed.
