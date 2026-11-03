# Data Type Picker Latency Investigation

## Task Statement

Investigate why the VS Code menu for changing or assigning a data type opens with a delay. The likely cause is that the menu loads the full set of available types. Recommend a way to make the interaction responsive, such as searching only for matching types or paging results; the project may contain 40,000 or more types. Do not change application code during this task. Identify where the work should be done and how.

The user attached a screenshot showing a VS Code Quick Pick titled вЂњChange type of param_1 (Enter applies; append * or [N])вЂќ. Its input asks for a base type name, and the visible results include type names paired with sources/kinds such as `primitive`, `unknown`, and `ghidra.type.100`. The screenshot visually points to the menu title and shows many result rows, consistent with the reported large type catalog.

Original request: вЂњWhen I want to change or assign a data type, this menu pops up in VS Code, but with a delay. The types and so on seem to load. We need to remove this delay, for example with pagination, so we only search for specific types, or another solution. There may be 40,000 types or more. For now, don't change the code; just look where and what needs to be done.вЂќ

## Execution Timeline

- 2026-11-03 20:05:59 UTC вЂ” Started repository and frontend source investigation. Confirmed the worktree already contains unrelated modifications; these will be preserved.
- 2026-11-03 20:05:59 UTC вЂ” Created this report before investigation, as required by the repository instructions.
- 2026-11-03 20:06вЂ“20:08 UTC (approx.) вЂ” Traced both Change Type command paths, the native Quick Pick builder, type-expression resolution, the backend RPC handler, and the existing indexed type-search path.
- 2026-11-03 20:09:27 UTC вЂ” Confirmed two independent pre-display costs: an unbounded full-catalog RPC and quadratic per-item label formatting. Reviewed existing SQLite search constraints and wrote a bounded-search recommendation.

## Implementation Details

No application code was changed. The delay has two separate causes:

1. Both changeListingDataType and changeActiveSymbolType await types/get before calling the Quick Pick function, so the menu is not shown until the full catalog is fetched ([extension.ts](../../re-vscode/extension/src/extension.ts#L3980), [types/get contract](../../re-vscode/contracts/src/index.ts#L3805)). The backend's types_get() calls query->data_types(), converts every descriptor to a summary, resolves type names from the full in-memory vector, batches last-modified lookups, and returns the entire array ([types.cppm](../runtime/rpc/service/types.cppm#L286), [backend route](../runtime/rpc/backend_service.cppm#L751)). Each summary includes its field array, so work and response size grow with total types and fields.
2. Once the full response arrives, picker.items maps over all types and calls nativeTypeExpressionForId once per type ([extension.ts](../../re-vscode/extension/src/extension.ts#L4089)). That helper constructs a new Map from the entire types array on every call ([typeExpression.ts](../../re-vscode/extension/src/typeExpression.ts#L89)). For 40,000 types, this rebuilds a 40,000-entry map 40,000 times: about 1.6 billion map-entry insertions, with matching repeated allocations, before picker.show(). This is quadratic work and is likely a major part of the visible pause.

There is already a SQLite-backed type text-search path under search/global, with bounded result pages, FTS5 trigram candidates, and type-name indexes ([search service](../runtime/rpc/service/search.cppm#L87), [type-search query contract](../core/contracts/project_query.cppm#L653), [SQLite type query](../runtime/storage/sqlite_entity_query.cppm#L1568), [search indexes](../runtime/storage/sqlite_projection_store.cppm#L679)). It is useful infrastructure but not a drop-in picker API:

- search/global groups results by type category, returns generic Search DTOs, calculates exact category totals, and orders by modification time. The picker needs a small, deterministic list of canonical type candidates and enough relationship metadata to format pointer/array types.
- The current trigram fast path only applies to ASCII identifier queries of at least three characters. Shorter or other queries fall back to a project-document LIKE search, which is not a suitable guaranteed-fast path for keystroke RPCs.
- Reusing a general search page would also include field results unless explicitly filtered and could return up to 30 entries per category.

Recommended implementation direction:

1. Create and show the Quick Pick immediately with a short prompt and either a small indexed default page or no candidates until the user types. Handle onDidChangeValue with a short debounce, stale-response suppression, and a bounded result count (for example 30вЂ“50). Offer a continuation item/cursor only when the user needs more results; a server-filtered typeahead is a better fit than downloading all 40,000 and paginating locally.
2. Add a dedicated types/search RPC (or a picker-specific variant of the existing search query) that returns only type candidates: stable ID, name and namespace, kind, pointer/array target and extent, file ID, and any display fields actually needed. Do not include all fields, enum members, comments, or other full descriptor content. Use the existing trigram and name indexes for matching, add a prefix-indexed path for short queries, and use a stable name-plus-ID cursor/order. Avoid exact total counts if they require visiting every match.
3. Build the type-ID lookup once per returned page if formatting needs it. More importantly, format only the bounded page. The low-risk interim fix is to share the current Map across rows, which changes the repeated O(NВІ) map construction to O(N) construction; it still leaves the full RPC, transfer, and 40,000 Quick Pick rows and is not sufficient by itself.
4. Remove the full-catalog dependency from resolveNativeTypeExpression ([typeExpression.ts](../../re-vscode/extension/src/typeExpression.ts#L255)). Pass the selected canonical ID/summary and resolve wrapper types by deterministic ID or a point lookup. Today it copies and scans the full input catalog, scans all type.expr.* wrappers for file binding, and on a create conflict calls types/get again ([typeExpression.ts](../../re-vscode/extension/src/typeExpression.ts#L265), [conflict fallback](../../re-vscode/extension/src/typeExpression.ts#L304)). Those paths would otherwise reintroduce catalog-sized work after the menu fix.
5. Preserve the existing pointer/array expression grammar and row completion/button behavior while changing the source of suggestions. Existing E2E coverage exercises those interactions ([native-type-picker.test.ts](../../re-vscode/e2e/native-type-picker.test.ts#L111)).

For implementation validation, measure menu-visible time separately from search-RPC latency; require average RPC latency below 1 second and a hard 3-second maximum. Exercise a project with at least 40,000 types, inspect EXPLAIN QUERY PLAN for the short-query and trigram paths, and verify each response and retained Quick Pick list remain explicitly bounded. No measurements were run because this was an investigation-only task.

## Problems and Resolutions

- The repository started with multiple modified and untracked files. They are unrelated to this investigation and will not be altered.
- Several exploratory rg/Get-Content probes returned exit code 1 because a command was run from the other checkout, referenced a directory absent from this repository, or used an over-escaped regular expression. Each failed probe completed in under one second within its batched tool call; the paths and searches were corrected. These were investigation-command errors, not source, build, or environment failures.

## Validation

- Investigation only. No builds or tests were run because the user explicitly asked for analysis without code changes.
- Read-only source checks: traced command handlers, contracts, backend RPC dispatch, types_get(), indexed type-search query, SQLite index declarations, and existing native type-picker E2E scenario.
- scripts/show_project_paths.bat: passed; confirmed backend C:\RE\re and frontend C:\RE\re-vscode.
- git status --short in both checkouts: frontend clean; backend had pre-existing unrelated modifications. The only new untracked backend file from this task is this report.

## Performance and Process Reflection

- Wall-clock duration: approximately 4 minutes (start recorded at 2026-11-03 20:05:59 UTC; report finalized around 2026-11-03 20:10:02 UTC).
- Investigation: approximately 3 minutes. Report writing: approximately 1 minute. Build/test/wait time: 0; no builds or tests were appropriate for the requested read-only investigation.
- Each failed exploratory command completed in under one second; batching makes exact per-command timings unavailable. No retries of builds or tests, setup delays, or external-service waits occurred.
- No parallel agents or worktree operations were used. The task stayed within the two existing checkouts, and no source changes or conflicts were introduced.
- A narrower initial search for the named Quick Pick and its RPC would have avoided several failed cross-checkout probes. The successful trace was then direct and required no further tooling.

## Final Outcome

The menu delay is explained by both a full-catalog RPC before picker.show() and a quadratic frontend map rebuild while constructing rows. Implement a shown-first, debounced typeahead backed by a bounded SQLite search page, share or eliminate per-row map rebuilds, and change expression resolution to use selected type IDs and bounded point lookups. Existing generic type search and SQLite indexes provide a useful starting point, with the short/non-ASCII query fallback requiring special care.

No application code was changed; builds and tests were not run. Remaining follow-up is implementation plus latency/query-plan/resource validation at 40,000+ types; preserve the current pointer/array input and row-completion behavior.
