# Execution Report — Global Search Namespaces and Comments

## Task Statement

Investigate the frontend Global Search changes needed to show namespaces for types, functions, and global variables; show the native function address as `native function at {address}`; display comments below functions and global variables when available; and remove the default `No comment` label from types while keeping actual comments visible. The user explicitly requested investigation only and asked not to implement or fix the code. Identify the relevant frontend files, data flow, and a concrete proposed change scope without changing implementation code.

The user attached a screenshot of ReCode Global Search for `update`. Function results in the left pane show short names such as `update` and the generic detail `native function`; the listing/decompiled source shows a qualified signature such as `engine::Entity::update(...)`. The screenshot highlights this namespace mismatch. Global Search result rows currently use a separate name, detail, and optional third-line comment area.

## Execution Timeline

- **2026-11-03 19:39:36 UTC** — Started the investigation and created this report. Read the workspace path helper and confirmed the frontend checkout is `C:\RE\re-vscode`.
- **19:40–19:42 UTC (approx.)** — Located the Global Search component, shared result contract, protocol validators, UI tests, and backend `search/global` response construction. Compared namespace and comment fields across function, type, symbol, and generated-global models.
- **19:43 UTC (approx.)** — Confirmed that the UI already renders optional comments, native function detail omits an address in the backend response, globals already include addresses, and global-symbol comments have no current model/event field. Recorded recommended change boundaries; no implementation code was changed.

## Implementation Details

Investigation only; no implementation changes were made. The frontend result renderer is [`GlobalEntitySearch.tsx`](../../re-vscode/webview/src/components/GlobalEntitySearch.tsx#L582): it prints `result.name` and `result.detail` directly, and conditionally prints `result.comment` below them. At line 591 it also substitutes `No comment` for missing type comments. The current comment condition checks only `undefined`, so an empty string would still create a blank line.

The shared [`SearchResult` contract](../../re-vscode/contracts/src/index.ts#L146) has optional `comment` and `parentName` fields, but no namespace/display-qualified-name field. Adding one would also require updating the validators in [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts#L2118) and [`backendClient.ts`](../../re-vscode/extension/src/backendClient.ts#L2366), then rendering it in `GlobalEntitySearch.tsx`. An alternative is to make `name` qualified in the backend response; that avoids a contract field but also makes dependency labels and action/dialog labels use the qualified spelling.

Backend findings and likely implementation scope:

- Internal native function results are built in [`search.cppm`](../runtime/rpc/service/search.cppm#L329). `FunctionSnapshot` already has `namespace_name` ([`function.cppm`](../core/domain/function.cppm#L34)) and an optional signature whose `comment` is persisted ([`function_signature.cppm`](../core/domain/function_signature.cppm#L42), [`function_events.cppm`](../core/events/function_events.cppm#L394)). The search response currently emits only `function.name`, sets detail to `native function` at line 357, and includes the entry address only in `navigation.address`. A qualified display name and nonempty signature comment can be composed from the already-hydrated bounded function result. The detail can use the already available formatted entry address.
- Global result details already include their address in both the canonical SQLite-symbol path (`search.cppm` around line 402) and the generated-global path (around line 480). No additional address transport is needed for globals.
- Type results currently use only `type.name`, although `DataTypeDescriptor` has `namespace_name`; the type search code already constructs qualified names for nested field-type details. It currently serializes `No comment` when a type comment is empty at `search.cppm` line 725. The same placeholder is emitted for fields at line 712.
- Symbol and generated-global models already carry namespaces ([`symbol.cppm`](../core/domain/symbol.cppm#L30), [`generated_global_symbol.cppm`](../core/domain/generated_global_symbol.cppm#L24)). The SQLite `symbols` table persists the `namespace` column ([`sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm#L526)), but the bounded symbol-search DTO lacks namespace ([`project_query.cppm`](../core/contracts/project_query.cppm#L554)) and its page query does not select the column ([`sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm#L1264)). The backend search response therefore cannot currently qualify canonical symbol-backed globals or imported/exported function symbols without carrying namespace through that bounded query result. Generated-global fallback records do have namespace available directly.
- The generic comment rendering path is already present. Internal functions can provide comments from `FunctionSignature.comment`, and types/fields already provide their model comments. Global symbols currently have no comment field in [`Symbol`](../core/domain/symbol.cppm), [`GeneratedGlobalSymbol`](../core/domain/generated_global_symbol.cppm), or the active symbol event schema ([`symbol_events.cppm`](../core/events/symbol_events.cppm#L29)); `source/setComment` handles types, fields, enum values, and functions/parameters, but not global symbols ([`mutations.cppm`](../runtime/rpc/service/source/mutations.cppm#L485)). Global comments therefore require a backend data source/model contract before the existing UI can display them.

Focused frontend coverage belongs in [`globalEntitySearch.test.tsx`](../../re-vscode/webview/tests/globalEntitySearch.test.tsx); its shared fixture currently assigns a comment to every result but has no explicit assertions for qualified names, address detail, or absence of a missing-comment placeholder. Backend response coverage belongs in [`backend_service_search_tests.cppm`](../runtime/rpc/tests/integration/backend_service_search_tests.cppm), which already covers search result categories and details.

## Problems and Resolutions

- Two initial frontend searches targeted `src` from the repository root, but this checkout places the UI under `webview/src`. They failed with “path not found” in 3.59 s and 3.21 s; subsequent searches used the repository-wide file layout and the correct `webview/src` path.
- Two later line-reference searches mixed backend and frontend paths while running from one checkout. They failed in 0.22 s and 0.16 s; the same references were obtained from the correct worktree roots. These were investigation-command path mistakes and did not affect project files.
- A combined read of large instruction and historical report files was truncated by the output limit. Follow-up searches targeted the relevant contracts and implementation locations.
- The backend worktree already contains unrelated modified files and task reports. Those files were left untouched. The frontend worktree was clean when inspected.

## Validation

- Read-only source inspection: `scripts/show_project_paths.bat`, the backend and frontend `AGENTS.md` files, `GlobalEntitySearch.tsx`, `SearchResult` contract and validators, `search.cppm`, SQLite search DTO/query/projection, core namespace/comment models and events, mutation routing, and focused search tests.
- `git status --short` in `C:\RE\re-vscode` showed no changes; branch was `main`.
- `git status --short` in `C:\RE\re` showed pre-existing backend modifications plus this report; no implementation file was changed by this task.
- No build or tests were run because the user requested investigation only.

## Performance and Process Reflection

- Total wall-clock duration: approximately 4 minutes 9 seconds, from 19:39:36 to 19:43:45 UTC.
- Estimated time: about 3 minutes 40 seconds investigating source and data flow; about 29 seconds creating and updating this report; 0 seconds changing implementation code, building, or waiting for external work.
- Build/test commands: 0 runs; no validation suite was appropriate for a read-only investigation. Four search commands failed due to incorrect checkout-relative paths, taking about 7.18 seconds combined; corrected searches completed the investigation. One large output was truncated, so focused searches were used afterward.
- No agents, extra worktrees, rebases, conflicts, or duplicated implementation work were involved. No long-running or external commands were used.
- For a similar task, establishing both checkout roots before the first `rg` invocation would avoid the four short path retries.

## Final Outcome

The change is primarily in the backend search response plus the existing frontend row renderer. Namespace data exists for functions, types, and global symbols, but the canonical symbol-search DTO/query currently drops the symbol namespace. The renderer already supports optional comments; functions can source theirs from the existing signature comment. Global comments cannot currently be populated because global-symbol models/events do not store one and the comment mutation endpoint does not support that entity kind. Native function address is available in the listing target but omitted from its detail string; global detail already includes the address. Missing type comments are represented as the literal `No comment` in both frontend and backend, so both placeholder paths need consideration. No code changes, builds, or tests were performed.
