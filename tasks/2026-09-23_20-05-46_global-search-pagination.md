# Global Search Server Pagination

## Task Statement

Implement real pagination for Global Search so the initial response is bounded and each “Show more” action requests another page from the backend instead of revealing results already downloaded to the client. Optimize for projects with very large function/type collections, add native `runtime/rpc` tests, and cover the frontend paging workflow with tests. Continue in the existing paired backend/frontend worktree created for Global Search.

The user-provided screenshot shows the Functions subfilters `All (0)`, `Export (49)`, `Import (4)`, and `Internal (56)`, with `RESULTS 109` and an initial five-row export list followed by “Show more (+30)”. It demonstrates that category totals must remain available while result pages stay bounded, and that the active All count should represent the combined total.

## Execution Timeline

- 2026-09-23 20:05:46 UTC: Began the pagination follow-up in the existing paired `global-search-defaults` worktree.
- 2026-09-23 20:06 UTC: Confirmed the prior implementation downloads and sorts the complete result set; `Show more` only raises a local visible-count. Began designing bounded per-group cursor pages.
- 2026-09-23 20:07 UTC: Selected keyset cursors (`lastModified`, stable entity ID), page-local selection capped at 30 rows per group, category-count metadata, and lazy source-navigation materialization to avoid both full-result retention and expensive source mapping for discarded rows.
- 2026-09-23 20:08-20:22 UTC: Added cursor/limit/count RPC contracts, bounded native top-page retention, lazy source navigation, mock parity, and frontend fetch-on-demand behavior. Removed the old `types/get` plus `source/tree` fallback from the search view because it bypassed pagination by fetching unbounded lists.
- 2026-09-23 20:23-20:33 UTC: Added runtime/rpc cursor and category-count assertions, mock cursor-page coverage, and UI follow-up request tests. Resolved compile/API issues in the mock JSON value handling and native query helper.
- 2026-09-23 20:33-20:43 UTC: Ran full native RPC validation (all tests passed), mock CTest, focused UI tests, package typechecks, lint, formatting, and the read-only clang-tidy wrapper.
- 2026-09-23 20:43-20:47 UTC: Corrected the direct `fields` page-category validator, rebuilt the native backend, reran mock/UI/typecheck/lint validation, and appended scoped pagination reviews while preserving previous module review history.
- 2026-09-23 20:47-20:53 UTC: Completed final source/diff review, verified module report checklists and relative references, and recorded the remaining server-scan/snapshot limitations.

## Implementation Details

- The current request/response definitions are in [`index.ts`](../../re-vscode/contracts/src/index.ts); UI grouping, result counts, and the local-only `showMore` handler are in [`GlobalEntitySearch.tsx`](../../re-vscode/webview/src/components/GlobalEntitySearch.tsx).
- Native search currently accumulates every entity, stable-sorts the full vector, and returns it from [`backend_service.cppm`](../runtime/rpc/backend_service.cppm). Its regression coverage is in [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).
- The shared [`SearchRequest`](../../re-vscode/contracts/src/index.ts) now carries `categoryFilter`, `pageCategory`, a keyset `cursor`, and an optional hard-capped `limit`. [`SearchResponse`](../../re-vscode/contracts/src/index.ts) carries total results and per-group counts. Initial searches return at most five rows per visual group; “Show more” returns at most 30 rows for one group.
- [`backend_service.cppm`](../runtime/rpc/backend_service.cppm) scans canonical records and retains only bounded sorted candidates per bucket, ordered by `lastModified` descending and ID ascending. It does not retain or serialize a full result vector; source-map/navigation work is deferred until rows are selected for the response. Category counts are calculated during the scan.
- [`GlobalEntitySearch.tsx`](../../re-vscode/webview/src/components/GlobalEntitySearch.tsx) sends a follow-up RPC on “Show more”, appends the page, preserves counts, and shows group-local loading/error state. The unbounded type/source fallback was removed; canonical type rows now use the same pageable backend path.
- The deterministic mock backend in [`model.cpp`](../../re-vscode/backend-mock/src/model.cpp) implements the same bounded buckets, cursor order, count metadata, and validation.

## Problems and Resolutions

- The first native compile attempt failed because the existing `lower` helper accepts an owning `std::string`, not `std::string_view`; passing an owned string resolved it.
- The first mock build failed because its JSON `Value` has no `is_number`/`is_object` helpers and integer literals were ambiguous. Validation now uses supported variant storage checks and explicit `int64_t` page sizes.
- ESLint initially rejected `Date.now()` inside the Show more handler as impure render-scope work. Page request IDs now use only the component's monotonic request counter; lint passes.
- One UI assertion initially read the All count before the filter-change request resolved. Waiting for the Export count before asserting the aggregate count fixed the test timing; the UI suite passes.
- The initial final-validation UI run caught the same assertion-order race once; the test was corrected and rerun successfully.
- `tidy.bat rpc --check` completed but skipped 13 MSVC C++ module consumers because the wrapper's clang-tidy cannot parse `.ifc` imports.

## Validation

- `build.bat rpc`: native backend and RPC tests compiled; the full RPC CTest target passed (1/1 target, full RPC test binary, 327.19 s).
- `build.bat rpc --no-test`: final backend-only build passed after the `fields` page-category validation correction.
- `pnpm build:backend` and `ctest --test-dir backend-mock/build --output-on-failure`: passed (1/1 self-test, 0.44 s final run). The mock build reports 19 existing aggregate-initializer warnings unrelated to pagination.
- `pnpm typecheck`: contracts, webview, and extension typechecks passed.
- `pnpm --filter @recode/webview exec vitest run tests/globalEntitySearch.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`: 11/11 passed (1.98 s final run).
- Targeted ESLint passed for the changed contract, backend client, Global Search component, and its tests.
- `format.bat rpc`, targeted mock `clang-format`, and Prettier completed successfully. Final `git diff --check` passed in both worktrees after the pagination implementation and review addenda.
- No performance benchmark with a synthetic 100,000-entity project was run. Bounded response retention and cursor continuation are covered by runtime/rpc tests.

## Performance and Process Reflection

- Total wall-clock duration is approximately 47 minutes (20:05:46-20:53:11 UTC). Estimated effort breakdown: about 5 minutes investigating contracts and grouping, 21 minutes implementing and correcting tests, 8 minutes building/waiting on validation, and 13 minutes final review/report work. The existing paired worktree is reused; no parallel agents or conflicts occurred.
- The native RPC CTest process took 327.19 s; UI Vitest took 13.72 s on its first run and 1.98 s on the final run; the mock CTest process took 0.44 s. The native wrapper also performed a backend-only rebuild; its exact wall time was not recorded. Full-project tests were not run; the focused UI suite and full RPC target cover this change.
- Backend memory and response size are bounded by page size, but the current query rescans canonical records to compute totals and select a cursor page. This is O(N) server CPU per page, with O(page-size × group-count) retained result memory; an indexed/snapshot cache was intentionally not introduced in this focused RPC change.

## Final Outcome

- Completed in the paired worktree. Global Search now transfers only five initial results per visual group and fetches later pages (up to 30 rows) from the backend using a stable `(lastModified, id)` cursor. Counts remain complete while result payloads are bounded; the former unbounded type-list fallback was removed. Runtime/rpc, mock, UI, typecheck, and lint validation passed. Residual limitations: each page rescans canonical backend records, results are not snapshot-pinned across concurrent entity edits, and no 100,000-entity performance benchmark was run.
