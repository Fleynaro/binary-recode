# Execution Report: Listing Type Picker and Symbol Rows

## Task Statement

Fix three regressions reported in the ReCode Listing. First, when the type QuickPick has a suggestion selected, pressing Enter must apply that selected type even if the text input contains only a partial query such as `image_do`; it must not try to resolve the partial input as a complete type name. Second, assigning a type from the Listing must refresh the affected Listing rows immediately and must not cause existing functions to disappear or be rendered as external symbols. Third, address-backed global variables that have known symbols and data types must not be shown as `external symbol`; retain external-symbol labeling only for actual external imports such as imported functions from `kernel32.dll`.

The user supplied three screenshots. Screenshot 1 shows a type picker for address `0x140000000`, with `_IMAGE_DOS_HEADER` visibly selected while the input contains `_IMAGE_DOS_HEADER` (the reported failing case uses the partial query `image_do`); Enter reports that the incomplete type does not exist. Screenshot 2 shows the `.text` function `filter_engine_a` at `0x140001000`, with function metadata available above it, but the row is labeled `external symbol`. Screenshot 3 shows known globals such as `snapshot_heap_published_object`, `engine_state`, and `snapshot_output_only_global` alongside their generated C declarations and types, while their Listing rows are labeled `external symbol`; it also shows duplicate typed rows at one address.

## Execution Timeline

- 2026-10-23 00:14:45 UTC — Started the task and created this report before implementation.
- Investigation — Traced the QuickPick accept path, the backend write-completion method catalog, Listing row construction, and typed-data decoration. Confirmed the picker compared a fuzzy query with `startsWith`, the real RPC registry omitted `listing/data/setType`, and every address-backed symbol row was serialized as `external symbol`.
- Implementation — Changed the picker to accept the active canonical type; classified `listing/data/setType` as a backend write; made Listing choose one canonical symbol row per address, keep function entry addresses under their function headers, and reserve `external symbol` for actual PE imports. Extended the existing Listing integration test for typed roots, a typed global, and a function after the edit.
- Validation — The focused extension test and typecheck passed. The RPC-focused build and selected tests passed. The required `dev:extension:real:ready` command built the frontend/backend and launched the real VS Code Extension Development Host successfully.
- 2026-10-23 00:31:10 UTC — Completed implementation, validation, launch, and final report updates.

## Implementation Details

- [`extension/src/typeExpression.ts`](../../re-vscode/extension/src/typeExpression.ts) now treats a highlighted type as the canonical accepted expression even when a fuzzy query such as `image_do` is not a prefix of `_IMAGE_DOS_HEADER`. Pointer and array syntax remains a typed expression, and the accept handler uses active items with selected items as a fallback in [`extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts).
- [`runtime/rpc/protocol/methods.cppm`](../runtime/rpc/protocol/methods.cppm) classifies `listing/data/setType` as a write. The existing write-completion path therefore publishes the event that the frontend already consumes to refresh workspace and Listing state. The API notification inventory and transport tests are synchronized in [`runtime/rpc/API.md`](../runtime/rpc/API.md) and [`transport_server_tests.cppm`](../runtime/rpc/tests/unit/transport_server_tests.cppm).
- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) orders same-address symbols so imports and typed data are preferred, collapses aliases to one canonical Listing row, and suppresses non-import symbols at known function entry addresses so function headers retain those addresses. The symbol walk and sorted function walk are linear after sorting; no cache or persistent storage was added.
- [`runtime/rpc/service/listing.cppm`](../runtime/rpc/service/listing.cppm) now labels only `SymbolKind::external` symbols whose source is `import` as `external symbol`. Other symbol rows show their actual symbol category or resolved type and derive the code/data region from the containing memory region. Typed global/data symbols continue through the existing bounded type decorator; import rows without an explicit user data object bypass global type decoration.
- [`extension/tests/sourceMapping.test.ts`](../../re-vscode/extension/tests/sourceMapping.test.ts), [`runtime/rpc/tests/unit/transport_server_tests.cppm`](../runtime/rpc/tests/unit/transport_server_tests.cppm), and [`runtime/rpc/tests/integration/backend_service_query_tests.cppm`](../runtime/rpc/tests/integration/backend_service_query_tests.cppm) cover fuzzy type acceptance, write completion, one typed row per address, a known global, and function-header retention.
- No new telemetry boundary was needed: the backend write-completion event already carries its operation and trace IDs, and Listing rendering remains part of the existing RPC operation. No per-row instrumentation or retained working set was introduced.

## Problems and Resolutions

- The first exploratory `rg` used a frontend-relative `contracts` path while running from the backend checkout, so it exited with a path-not-found error in under one second. Re-ran the search with the frontend checkout's absolute path and completed the contract inspection. An earlier wildcard-form `rg` probe was also invalid for the PowerShell invocation; the exact source paths were queried directly instead. Neither failure affected implementation.
- `build.bat rpc --test` reconfigured the existing CMake build and regenerated a broad set of module/test dependencies. This was expected build work rather than a compiler failure; the focused RPC test target completed successfully afterward.
- `dev:extension:real:ready` repeated the real-backend build and installed the prepared extension's dependencies before launch. It completed successfully. Vite reported a large bundled JavaScript chunk and npm reported environment/package deprecation warnings; none prevented the session from starting.

## Validation

- `pnpm --filter recode-vscode exec tsx tests/sourceMapping.test.ts` — passed; 12.09 seconds.
- `pnpm --filter recode-vscode typecheck` — passed; 3.55 seconds.
- `pnpm --filter recode-vscode exec tsx --test tests/writeOperationNotifications.test.ts` — passed; 9 tests, 1.04 seconds.
- `build.bat rpc --test --gtest_filter=RuntimeRpcServer.*:BackendServiceIntegrationTest.ListingChangeTypePersistsAndDecoratesMappedHeaderData` — passed; about 2 minutes 30 seconds including CMake configuration and compilation. CTest reported 3/3 selected RPC/dependency test executables passed; the RPC executable took 12.16 seconds.
- `git diff --check` — passed in both backend and frontend checkouts.
- `pnpm run dev:extension:real:ready` — exited successfully after about 1 minute 56 seconds. It rebuilt the frontend and real backend, packaged the extension, prepared a ready-mode project, and reported that the VS Code Extension Development Host started.
- The full project test suite, formatting, and clang-tidy were not run; the focused RPC build/tests and directly affected frontend checks were used. No build or test command failed.

## Performance and Process Reflection

- Total wall-clock duration was 16 minutes 25 seconds (00:14:45–00:31:10 UTC). Investigation and editing took about 8 minutes 30 seconds before the first build; final review/report work took about 3 minutes 15 seconds, both estimated from the recorded start/end timestamps and command outputs.
- The RPC build and focused CTest run took about 2 minutes 30 seconds; the real-ready build/package/launch took about 1 minute 56 seconds. The direct extension source test took 12.09 seconds, typecheck 3.55 seconds, and notification test 1.04 seconds. Each validation command was run once; no test retries were needed.
- About 4 minutes 26 seconds were spent waiting for the two backend compilation/launch workflows, including CMake regeneration and the ready-mode dependency install. The RPC build mode was focused, though CMake rebuilt hundreds of module/test targets after reconfiguration. A clean/full-project build was avoided.
- The new Listing grouping uses scalar indexes and the already materialized sorted symbol/function vectors. It adds no retained cache or persistent database rows, and it emits fewer canonical Listing rows when aliases share an address. At the 200,000-function / 500,000-reference planning scale, the added symbol-to-function pass is linear in the number of symbol groups plus functions and does not change RAM growth beyond existing Listing rows.
- No parallel agents, worktrees, rebases, blocked files, or duplicated implementation work occurred. A faster repeat would reuse the configured RPC build graph and, where the required ready launch is still needed, avoid rebuilding the same backend target twice if the launch script can reuse the just-built artifact without changing its contract.

## Final Outcome

- Fixed the fuzzy-selected type Enter path, enabled immediate Listing refresh after `listing/data/setType`, preserved function entry rows, removed misleading `external symbol` labels from non-import globals/symbols, and deduplicated symbol aliases by address. True imported external symbols retain their label.
- Focused frontend and RPC validation passed, and the real-ready VS Code Extension Development Host launched successfully. No required work remains; no follow-up is currently needed.
