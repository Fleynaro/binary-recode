# Global Search Single-Character Failure Investigation

## Task Statement

Investigate why Global Search fails when the user enters a single character. The attached screenshot shows the ReCode Global Search panel with the query `p`, the All filter selected, a displayed result count of 12,864, and the error: “Search failed: Malformed response for search/global: required fields are missing.” Study the cause only; do not fix or modify the implementation.

## Execution Timeline

- 2026-11-12 19:01:18 UTC — Started the investigation and created this report before inspecting implementation details.
- 2026-11-12 19:01-19:02 UTC — Traced the `search/global` request handling, frontend response validator, public TypeScript contract, backend response construction, and error-state rendering.
- 2026-11-12 19:02:52 UTC — Recorded the root cause and completed the investigation without modifying source files.

## Implementation Details

- No implementation changes were made, per the user's instruction.
- Root cause: the backend can include child namespace results in an `all` search. In [`search.cppm`](../runtime/rpc/service/search.cppm#L796), it emits a result with `kind`/`entityKind` equal to `namespaces` and a navigation target whose kind is `namespace`. The public contract in the frontend already models namespace results and navigation in [`index.ts`](../../re-vscode/contracts/src/index.ts#L75) and [`index.ts`](../../re-vscode/contracts/src/index.ts#L122).
- However, the Webview's separate runtime validator in [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts#L2121) has a closed allowlist of result kinds that omits `namespaces`; its navigation validation only accepts `listing` and `source` targets. Therefore, any response page containing a namespace result fails `record.results.every(isSearchResult)`. The outer `search/global` validator then throws the exact generic “required fields are missing” error at [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts#L1080) and [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts#L1256).
- This explains why a one-character query is especially likely to expose the problem: broad matches can include namespace paths. The query length itself is not the failing condition; the mismatch occurs when a namespace result appears in the response.
- The displayed count 12,864 is not evidence that the failed response contained that count. On request failure, [`GlobalEntitySearch.tsx`](../../re-vscode/webview/src/components/GlobalEntitySearch.tsx#L225) sets the error but does not clear the previously stored results or `totalCount`; the visible number can remain from the prior successful search (including the initial empty-query result state).
- An incomplete generated-global overlay is not the cause of this exact validation error in the inspected backend: the current response construction emits `isComplete: true` at [`search.cppm`](../runtime/rpc/service/search.cppm#L1095). The missing namespace support in the client validator is sufficient to explain the screenshot.

## Problems and Resolutions

- The initial broad repository search was truncated by many historical Global Search references. Narrowed subsequent searches to the Webview validator, shared frontend contract, backend namespace-result construction, and error-state handler. No source changes were made.
- Final `git status --short` showed pre-existing edits in `runtime/rpc/service/listing.cppm` and `runtime/rpc/tests/unit/function_listing_tests.cppm` in the backend checkout, plus a pre-existing untracked task report in the frontend checkout. These unrelated files were left untouched.

## Validation

- Read-only source inspection only; no tests, builds, or live RPC requests were run, consistent with the request to investigate without fixing.
- Inspected exact code paths with `rg` and PowerShell `Get-Content` in `C:\RE\re` and `C:\RE\re-vscode`. The evidence establishes that backend-produced namespace results are rejected by the active Webview validator.
- No validation command failed as a code check. The first broad search produced truncated output; targeted source searches resolved that limitation.

## Performance and Process Reflection

- Wall-clock duration: approximately 1 minute 34 seconds, from 19:01:18 to 19:02:52 UTC.
- Investigation and reading: approximately 1 minute 30 seconds. Editing/building/testing: 0 seconds. No waits, retries, builds, test commands, or parallel agents were used.
- The first broad `rg` search was too wide and its output was truncated; targeted searches immediately afterward were more efficient. For a similar issue, start from the displayed error string and trace only its producer and the corresponding response-shape producer.

## Final Outcome

- Identified a frontend/backend contract validation mismatch: backend search can return namespace results for All, but the Webview runtime validator rejects both the `namespaces` result kind and `namespace` navigation target.
- No fix was applied. The retained count shown beside the error can be stale UI state, not the count in the failed response.
- No remaining investigation dependency is needed to explain the screenshot. A live RPC capture could confirm which namespace result was present for that exact project/query, but was unnecessary to establish the deterministic contract defect.
