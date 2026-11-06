# Execution Report: Listing Refresh After Entity Mutations

## Task Statement

Investigate where the application must be fixed so the Code/Data Listing immediately reflects entity renames and data type changes. The scope includes global variables, functions, parameters, types, and similar entities. A rename can move an entity to a different position in its current generated file, so after saving it the editor must navigate back to that entity. If an entity's definition file changes, open the new file and navigate to the entity there. This is investigation only: do not change application code. Identify the implementation points and gaps.

The user attached a screenshot showing Global Search for `state`, the Listing row at `0x140017AC8` with `uint4` and a truncated `engine_static_cac...` label, and `recode/globals/default_0001.h` around declarations for `engine_state` and `engine_static_cache`. Red arrows connect the listing row and source declaration as context for the request that these views stay synchronized.

## Execution Timeline

- 2026-11-05 20:30:12 UTC — Started the investigation and created this report before repository inspection.
- 20:30–20:32 UTC — Ran `scripts/show_project_paths.bat`, confirmed the paired backend and VS Code repositories, and located listing, mutation, and source-navigation modules.
- 20:32–20:35 UTC — Traced the extension-host write notification policy, Webview store refresh logic, editor save paths, generated-source invalidation, and bounded backend Listing reads.
- 20:35–20:37 UTC — Checked the focused existing tests and both worktree statuses.
- 20:37–20:41 UTC — Verified stable parameter source-map identities, refined the post-save navigation gap, and completed the diagnosis without changing application code.
- 2026-11-05 20:41:56 UTC — Completed the investigation and updated this report.

## Implementation Details

No application code was changed. The issue is primarily a missing frontend reconciliation/navigation path after local editor mutations.

### Listing refresh path

- The Listing already has a working targeted refresh precedent for `listing/data/setType`: the extension opts that local write into Webview notification; [`shouldForwardWriteCompletionToWebviews`](../../re-vscode/extension/src/writeOperationNotifications.ts#L165) forwards it; and [`refreshAfterExternalWrite`](../../re-vscode/webview/src/state/store.ts#L601) reloads Listing metadata, resolves the selected address to its new position, fetches a page capped at 512 rows, and updates the relevant runtime overlay if one is already loaded. [`store.test.ts`](../../re-vscode/webview/tests/store.test.ts#L628) covers this behavior.
- Other local semantic mutations are not opted in. [`ProtocolBridge`](../../re-vscode/extension/src/protocolBridge.ts#L355) dispatches Webview RPCs through the extension-owned `BackendClient`; the extension considers their active operation IDs local. The current forwarding policy only opts local `analysis/start`, `listing/breakpoint/set`, and `listing/data/setType` writes in. It suppresses local `source/renameSymbol`, `source/setSymbolType`, `function/prototype/set`, `type/update`, and `source/entity/location/set` completion events, even though those methods are classified as writes.
- The editors issue those writes but do not refresh Listing state afterward: [`GlobalVariableEditor.save`](../../re-vscode/webview/src/components/GlobalVariableEditor.tsx#L87), [`FunctionPrototypeEditor.save`](../../re-vscode/webview/src/components/FunctionPrototypeEditor.tsx#L208), and [`DataTypeEditor.save`](../../re-vscode/webview/src/components/DataTypeEditor.tsx#L302). The native rename and Change Type commands also finish without a Listing refresh in [`extension.ts`](../../re-vscode/extension/src/extension.ts#L3957) and [`#L4070`](../../re-vscode/extension/src/extension.ts#L4070).
- Backend `source/changed` is currently consumed by [`GeneratedSourceController.handleSourceChange`](../../re-vscode/extension/src/generatedSource.ts#L1633) through the extension handler at [`extension.ts#L3007`](../../re-vscode/extension/src/extension.ts#L3007). That reconciles generated files, but does not notify the Listing store. Its payload contains changed, removed, and invalidated file paths plus a source version, not the entity/address needed for precise Listing refresh.
- Generic external-write reconciliation in [`refreshAfterExternalWrite`](../../re-vscode/webview/src/state/store.ts#L601) reloads project status and workspace state, selects a function, and calls [`refreshListing`](../../re-vscode/webview/src/state/store.ts#L879). Local edits bypass that path; using the generic path for all local changes would do more work than needed. The existing `listing/data/setType` branch is a better pattern: preserve the selected address, resolve its new position, and fetch one bounded page. A type definition update can affect several visible rows that share that type, so refresh the bounded visible page(s), not every project assignment.
- The backend can serve current row metadata on demand: [`BackendService::listing_range`](../runtime/rpc/backend_service.cppm#L5186) pins the live project projection, and [`decorate_listing_data_entries`](../runtime/rpc/backend_service.cppm#L4500) resolves current symbol/type information for the bounded page. The range endpoint caps requests at 512 rows in [`listing.cppm`](../runtime/rpc/service/listing.cppm#L1335). No Listing RPC or persistent-projection rebuild appeared necessary from source inspection; the missing step is to replace cached frontend rows after the mutation.

### Post-mutation source navigation

- There are native-editor navigation primitives already available: [`openGlobalEntityInColumn`](../../re-vscode/extension/src/generatedSource.ts#L870) fetches the global's current file and exact declaration range; [`openEntityInColumn`](../../re-vscode/extension/src/generatedSource.ts#L707) opens function source and resolves the requested address; [`navigateToGeneratedSourceEntity`](../../re-vscode/extension/src/generatedSource.ts#L480) resolves a file member by stable entity ID and role, then finds its current declaration range; and [`openTypeDefinition`](../../re-vscode/extension/src/generatedSource.ts#L980) resolves a type ID to its current definition.
- Current save flows do not invoke those primitives after success. `GlobalVariableEditor` refreshes its own detail with `global/get`; `FunctionPrototypeEditor` only updates its local form state; `DataTypeEditor` updates the type DTO after a move. The shared [`EntityEditorHeader`](../../re-vscode/webview/src/components/EntityEditorHeader.tsx#L20) offers a manual same-file entity chooser, but only when the user selects it. The global editor's `openLayout` action opens a layout view and is likewise manual. The generated-source layout helper resolves function members, not arbitrary parameter tokens. Parameter rename/type navigation can use the owner function's `source/map` result and match the stable parameter ID: [`SourceMapEntry`](../../re-vscode/contracts/src/index.ts#L1814) carries entity ID and range, and the backend source builder emits parameter entries ([`function_artifact_builder.cppm`](../runtime/rpc/service/source/function_artifact_builder.cppm#L1784)).
- Navigation should use stable entity identity after the mutation and resolve the new owner path/range from backend state. Do not reuse the pre-mutation line/range or old file path: a rename can reorder declarations and a location change can remove the entity from the old file. `source/entity/location/set` returns `entityId` and optional `fileId` in the contract ([`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts#L3670)); the global, function, and type detail reads can also provide the current owner binding. For a rename, use the entity ID and a fresh source map/file lookup after generated-source reconciliation.

### Recommended fix boundaries

1. Add one shared post-mutation reconciliation path for local Listing-affecting writes. It needs the stable entity ID and an address or owner-function anchor where applicable; mutation method plus operation ID alone is insufficient. It should refresh the anchored Listing position and bounded visible page, preserving the user's address selection.
2. After successful rename, type, or definition-file changes, invoke a shared native-source navigation helper with the stable entity ID and role. Resolve the current path/range after the write so both same-file reordering and file moves land on the new declaration. For parameters, resolve the owner function source map and match the parameter ID. Keep navigation caller-aware because the desired target differs for globals, functions/parameters, and types.
3. Wire these behaviors into the extension-host rename/type commands and the Webview global, function-prototype, and data-type save flows. Include type-file and other entity editors if they can change a definition binding.
4. Add focused frontend tests for local write forwarding/reconciliation, Listing cache replacement and selection anchoring, and post-save navigation after rename/reordering and after moving declaration/definition files. Existing tests cover write classification and Listing type assignment refresh, but the inspected save tests focus on persistence and do not establish these post-save behaviors ([`writeOperationNotifications.test.ts`](../../re-vscode/extension/tests/writeOperationNotifications.test.ts#L115), [`globalVariableEditor.test.tsx`](../../re-vscode/webview/tests/globalVariableEditor.test.tsx), [`functionPrototypeEditor.test.tsx`](../../re-vscode/webview/tests/functionPrototypeEditor.test.tsx), [`dataTypeEditor.test.tsx`](../../re-vscode/webview/tests/dataTypeEditor.test.tsx)).

## Problems and Resolutions

- The initial repository-wide `rg` search returned a large, truncated result. Narrowed subsequent searches to the extension, Webview, RPC, mutation, and listing modules; no finding depended on the truncated output.
- One combined command, `Get-Content contracts/src/index.ts | Select-Object -Skip 3655 -First 74; Get-Content contracts/src/index.ts | Select-Object -Skip 1940 -First 100; Get-Content runtime/rpc/API.md | Select-Object -Skip 375 -First 38`, ran from the frontend checkout; its final `Get-Content` reported a missing path (under one second for the command batch). Re-read the API file from the backend checkout.
- The command `rg -n "refreshAfterExternalWrite|listing/data/setType|source/renameSymbol|source/setSymbolType|source/entity/location/set|type/update|function/prototype/set|navigateToGeneratedSourceEntity|openGlobalEntityInColumn|sourceChanged" tests extension/tests webview/tests` included a nonexistent top-level `tests` directory in the frontend checkout and reported a path error (under one second for the command batch). Re-ran it against `extension/tests` and `webview/tests`.
- A later command beginning `Get-Content contracts/src/index.ts | Select-Object -Skip 1808 -First 58; Get-Content runtime/rpc/service/source/function_artifact_builder.cppm ...` also ran from the frontend checkout; both backend `Get-Content` reads failed (under one second for the command batch). Re-ran the targeted search from the backend checkout and confirmed parameter source-map entries.
- These were investigation command/path issues, not application failures. No code fix was attempted because the user explicitly limited the task to investigation.

## Validation

- `scripts/show_project_paths.bat` — passed; reported `C:\RE\re` and `C:\RE\re-vscode` as the paired checkouts.
- Inspected extension host and Webview mutation/refresh paths, RPC contracts and notifications, backend Listing construction and data decoration, existing editor navigation helpers, and focused tests using scoped `rg -n` and `Get-Content` commands.
- `git status --short` — the frontend checkout had no changes. The backend checkout showed task-report files only, including this report; no application source edits were made. Other untracked task reports were preserved.
- Builds and tests were not run because this was an investigation-only request and no application code changed.

## Performance and Process Reflection

- Total wall-clock duration: **11 minutes 44 seconds** (20:30:12–20:41:56 UTC).
- Estimated time: about 9 minutes investigating and cross-checking paths; about 2 minutes 44 seconds creating and updating this report. No build or test time was incurred.
- Approximately 36 shell command invocations were used, mostly scoped searches and short file reads. Each focused batch completed in under 11 seconds. Three exploratory command invocations had incorrect paths and were corrected immediately; no implementation retry or test retry occurred.
- No parallel agents, worktrees, rebases, blocked files, or duplicated implementation work were used. The frontend stayed clean, and only this task report was written by this investigation.
- For a similar diagnosis, begin with path-scoped searches and split backend/frontend commands from the outset; that would avoid the oversized first search and the three wrong-root probes.

## Final Outcome

The key missing pieces are identified: local rename/type/prototype/location writes do not trigger Listing cache reconciliation, and no save flow automatically reopens/reveals the edited entity at its new source location. The backend already provides fresh, bounded Listing pages and exact entity-based source navigation primitives; the fix belongs mainly in frontend mutation reconciliation and post-save navigation, with stable entity identity and current owner/range resolution. No application code was changed, and no test/build was run. The next implementation task can reuse the targeted `listing/data/setType` refresh pattern and existing generated-source navigation APIs.



