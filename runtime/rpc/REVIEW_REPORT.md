# RPC Type Include Review
# Review Report

## Scope And Assumptions

- [x] Scope confirmed: follow-up diff on `re/rpc-type-import-20260923`, based on `8000037`.
- [x] Review date: 2026-09-23.
- [x] Reviewer: Kilo coding agent.
- [x] Reviewed [`backend_service.cppm`](backend_service.cppm), [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm), and [`README.md`](README.md).
- [x] Assumption: generated type declarations and their owning file paths are represented by canonical `DataTypeDescriptor` and `DataTypeFileBinding` records.
- [x] The frontend checkout was not reviewed or changed; the reported defect and requested fix are within backend RPC source materialization.
- [x] Confirmed the uncommitted `header-file-picker` backend diff against its worktree base on 2026-09-23; reviewer: Kilo.
- [x] Inspected [backend_service.cppm](backend_service.cppm), [backend_service_integration_tests.cppm](tests/backend_service_integration_tests.cppm), and [README.md](README.md).
- [x] Assumption: selectable existing headers are generated type-file bindings; custom paths follow the backend's existing normalized `types/*.h` validation.
- [x] Inspected tests and validation results for custom-path creation, exact-path reuse, binding transfer, and empty-header deletion.
- [x] Validation status: focused RPC build/integration tests passed; clang-tidy limitation is recorded below.
- [x] Areas not inspected: unrelated runtime services and full-project `NEW` integration targets.

## Findings

### critical

No findings.

### high

No findings.

### medium

No findings.

### low

No findings.

## Verified Strengths

- [x] Function headers derive includes from canonical signature and local-variable types; function sources receive these types through their own header.
- [x] Pointer and array type wrappers resolve to the element declaration because wrappers do not materialize standalone headers.
- [x] Include paths are relative to each generated function file, sorted deterministically, and duplicate source includes are suppressed.
- [x] The regression test assigns a custom structure-pointer type over RPC and verifies its owning header is included in `.h` but not repeated directly in `.cpp`.

## Reviewed Areas With No Findings

- [x] Type dependency selection in [`backend_service.cppm`](backend_service.cppm) and the contract that `.cpp` imports types through its own header.
- [x] Function declaration header generation and include de-duplication in [`backend_service.cppm`](backend_service.cppm).
- [x] Real-PE regression setup, assertions, and generated file stream lifetime in [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).
- [x] RPC module documentation describing the new generated include behavior in [`README.md`](README.md).

- [x] Finding remediation tracking: no findings require remediation.

## Verified Strengths

- A path-only update resolves an exact existing binding or allocates a collision-checked binding ID for a new path.
- Type and destination binding are committed together when ownership changes; the previous binding is removed when its last type moves.
- Runtime coverage asserts both removed paths and destination membership for custom and existing destinations.

## Reviewed Areas With No Findings

- Type update input validation, optimistic revision handling, destination membership, and response construction.
- Integration coverage for old-header removal and exact relative-path reuse.

## Validation Results

- [x] `build.bat rpc` with the focused regression filter: isolated RPC targets compiled and the test passed (CTest `1/1`, 51.74 seconds).
- [x] `& .\format.bat rpc`: passed; 13 RPC C++ files processed.
- [x] `& .\tidy.bat rpc --check`: wrapper passed; clang-tidy skipped all 13 MSVC `.ifc` module consumers.
- [x] `git diff --check`: passed; final worktree inspection confirmed only RPC source, test, documentation, and task/review reports changed.

## Unresolved Questions

- [x] None requiring user confirmation.

## Residual Risks

- [x] clang-tidy did not analyze C++ module consumers; compiler build and focused RPC integration test provide available validation.
- [x] `build.bat all` is not planned because the change is confined to RPC include placement; focused RPC integration validation is appropriate.

## Remediation Tracking And Follow-Up

- [x] Critical findings remediation: not applicable; no findings.
- [x] High findings remediation: not applicable; no findings.
- [x] Medium findings remediation: not applicable; no findings.
- [x] Low findings remediation: not applicable; no findings.
- [x] Final follow-up decision: no findings; the duplicate direct includes were removed from generated `.cpp` files and the focused regression passes.
- `build.bat rpc`: passed; 247-second cold build including registered RPC integration tests.
- `tidy.bat rpc --check`: wrapper completed but skipped all 13 module-consumer translation units because the configured clang-tidy workflow cannot consume MSVC `.ifc` files; zero files were analyzed.
- `git diff --check`: passed.

## Unresolved Questions

- None affecting this module's implemented contract.

## Residual Risks

- clang-tidy could not analyze C++ module consumers in this environment. Focused MSVC compilation and runtime tests passed.
- Header paths remain constrained by the existing `types/` ownership model; unrelated function/common headers are not type-file bindings.

## Follow-Up Decision

- [x] No critical, high, or medium findings remain; no remediation follow-up is required.
- [x] Keep the focused RPC integration test as the regression gate for path-based moves.

---

## Additional Review: Global Search Recency (2026-09-23)

### Review Record

- [x] Scope confirmed: reviewed the uncommitted `global-search-defaults` diff against `HEAD`, including native search serialization, marker timestamps, and integration assertions.
- [x] Sources inspected: [`backend_service.cppm`](backend_service.cppm), [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm), and [`software_model_projection.cppm`](../projections/software_model_projection.cppm).
- [x] Tests inspected: empty-query results, timestamp presence, recent marker ordering, and descending ordering assertions.
- [x] Validation status: native compilation and focused search integration passed. One unrelated timing-sensitive process-framing test failed in the full suite but passed in isolation.
- Reviewer: Kilo. Assumptions: `lastModified` is Unix epoch milliseconds; service-owned marker lifetime matches its existing process-local storage.

### Findings By Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Verified Strengths And Reviewed Areas

- [x] Empty query validation accepts an empty string but rejects missing/non-string values.
- [x] Search results include timestamps and are stably sorted newest-first; child fields inherit their parent type timestamp.
- [x] Bookmark and breakpoint mutations refresh timestamps, and the focused test verifies marker/category visibility and ordering.
- [x] The historical type-include review above is retained unchanged and is outside this Global Search review scope.

### Unresolved Questions

- [x] None requiring a user decision for this diff.

### Validation And Residual Risks

- [x] `build.bat rpc` compiled the target; `GlobalSearchReturnsStableEntityCategories` passed in isolation.
- [x] Full RPC suite ran twice; the second run's sole failure, `ProductionBackendFramesRequests`, passed when isolated (consistent with its asynchronous analysis race).
- [x] `tidy.bat rpc --check` skipped 13 MSVC module consumers. Marker records remain process-local, consistent with current storage semantics.

### Final Follow-Up Decision

- [x] No critical, high, or medium findings were identified in the Global Search diff; no remediation IDs are pending.

---

## Additional Review: Bounded Global Search Pagination (2026-09-23)

### Review Record

- [x] Scope confirmed: reviewed the uncommitted pagination diff against `HEAD`, including native RPC request validation, bounded result selection, count metadata, cursors, and runtime tests.
- [x] Sources inspected: [`backend_service.cppm`](backend_service.cppm) and [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).
- [x] Tests inspected: first-page bounds, category totals, keyset continuation, disjoint rows, and page-limit validation.
- [x] Validation status: `build.bat rpc` completed with the full RPC test target passing; the subsequent backend-only wrapper build also passed.
- Reviewer: Kilo. Assumption: pages order by modification time descending and ID ascending for deterministic ties.

### Findings By Severity

#### critical

- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Verified Strengths And Reviewed Areas

- [x] Initial search retains at most five rows per visual bucket; a cursor request retains at most 30 rows for only its requested bucket.
- [x] Candidate pages use bounded sorted vectors, and source navigation maps are generated only for rows selected into a response.
- [x] Response counts are computed across all matches without returning all result rows; malformed limits, categories, and cursors are rejected.
- [x] Existing historical RPC review findings above remain intact and are outside this pagination review scope.

### Unresolved Questions

- [x] None requiring user confirmation.

### Validation And Residual Risks

- [x] `build.bat rpc`: the full RPC CTest target passed (1/1 target, 327.19 s). The separate `build.bat rpc --no-test` backend rebuild also passed after a category-validation correction.
- [x] `tidy.bat rpc --check` skipped all 13 MSVC C++ module consumers because clang-tidy cannot consume the `.ifc` files.
- [x] Each page currently rescans canonical backend entities to recompute category totals and select the bounded page; memory/network are bounded, while backend CPU remains O(N) per request.
- [x] Cursor pages are not pinned to a point-in-time snapshot, so concurrent entity edits during paging can change ordering between requests.

### Final Follow-Up Decision

- [x] No critical, high, or medium findings were identified in this pagination diff; no remediation IDs are pending.

---
