# RPC Module Review Report

## Review Scope

- [x] Scope confirmed: reviewed the uncommitted diff in `runtime/rpc` against baseline commit `91a5fc9`.
- [x] Source inspected: [`backend_service.cppm`](backend_service.cppm), including generated-function source maps, signature recovery, return-type mutation, parameter-type mutation, and function-name ranges.
- [x] Tests inspected: [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm), especially `DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource`.
- [x] Assumptions recorded: source tokens are generated from the function declarator; stable synthetic parameter IDs use `<function-id>.parameter.<ordinal>`.
- [x] Areas not inspected: unrelated RPC methods and non-RPC services.
- Reviewer: Kilo.
- Review date: 2026-09-24.
- Reviewed diff: uncommitted changes against `91a5fc9`; no commit was created.

## Critical

No findings.
- [x] No critical remediation is outstanding.

## High

No findings.
- [x] No high remediation is outstanding.

## Medium

No findings.
- [x] No medium remediation is outstanding.

## Low

No findings.
- [x] No low remediation is outstanding.

## Verified Strengths

- Function-name ranges in `.cpp` are searched after generated includes, avoiding accidental mapping to the function's own header path.
- Return and parameter type entries carry their exact source range, current `typeId`, `editTarget`, function owner, and parameter ID where applicable.
- The integration test resolves the current function name from both `.cpp` and `.h` maps as well as resolving return and parameter types.
- Return-type mutation uses `AssignFunctionSignature` and rejects an unrecoverable signature rather than silently changing a function.
- Signature recovery strips trailing calling-convention text when matching registered return types and accepts the explicit `void` case.
- Added integration assertions cover type resolution in both generated files and verify return-type regeneration.

## Reviewed Areas With No Findings

- [`backend_service.cppm`](backend_service.cppm): return-token ownership and parameter-token ordinal mapping align with the extension's existing source mutation route.
- [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm): stream handles are closed before generated files are rewritten on Windows.

## Validation Results

- [x] `cmd /c "build.bat rpc"`: full RPC integration suite passed, 25 test cases, 351.27 seconds.
- [x] Focused `DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource` rerun after final source-map assertions and signature lookup changes: passed, 64.57 seconds.
- [x] Repository RPC format wrapper completed successfully and formatted 13 files.
- [x] RPC tidy check completed but processed 0 files and skipped all 13 module consumers because clang-tidy cannot parse the MSVC module interfaces in this configuration.
- [x] `git diff --check`: passed.

## Unresolved Questions

- [x] No unresolved design decision blocks the reviewed scope.

## Residual Risks

- [x] Signature recovery intentionally supports the emitted one-line declaration and simple comma-separated parameters; nested function-pointer declarators and other unusual C declarators were not exercised.
- [x] If a non-void return spelling cannot be resolved to a registered data type, recovery fails without mutating the function. No incorrect fallback mutation is performed.
- [x] clang-tidy provided no source analysis because every `.cppm` translation unit was skipped for the documented MSVC `.ifc` limitation.

## Previous Review History

- [x] Earlier 2026-09-23 RPC reviews remain preserved in Git revision `91a5fc9` at `runtime/rpc/REVIEW_REPORT.md`; those reviews covered generated type includes and type-header path moves.

## Final Follow-Up Decision

- [x] No critical, high, or medium findings were identified; no remediation is requested by this review.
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

## Additional Review: CALL Source Mapping (2026-09-25)

### Review Record

- [x] Scope confirmed: reviewed the uncommitted source-body mapping change and `GeneratedCallInstructionMapsToCallExpression` test against base commit `14fb19e6733d65e425d8c0e22df2ad85a5ba545d` on `re/call-selection-sync`.
- [x] Source inspected: [`backend_service.cppm`](backend_service.cppm#L1943-L2000), especially the include prefix and markup token fallback.
- [x] Test inspected: [`source_text_for_range`](tests/backend_service_integration_tests.cppm#L54-L76) and [`GeneratedCallInstructionMapsToCallExpression`](tests/backend_service_integration_tests.cppm#L722-L765).
- [x] Assumption: markup tokens describe the decompiled C body; generated include paths are not valid source locations for instruction provenance.
- [x] Areas not inspected: the user's exact binary is unavailable in the checked-in fixture; real E2E testing was excluded at the user's request.
- Reviewer: Kilo.
- Review date: 2026-09-25.
## Additional Review: Function Header Parameter Interaction (2026-09-24)

### Review Record

- [x] Scope confirmed: reviewed the uncommitted header-parameter source-map change and regression test against backend baseline `14fb19e`.
- [x] Sources inspected: [`backend_service.cppm`](backend_service.cppm), including function-header map construction and parameter signature token mapping.
- [x] Tests inspected: [`backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm), including header symbol resolution, rename, type assignment, generated-header assertions, and fixture restoration.
- [x] Validation status: final `build.bat rpc` run passed the complete RPC test target; formatting and whitespace checks passed. clang-tidy skipped MSVC module consumers.
- Reviewer: Kilo. Assumptions: header parameter identity follows the existing stable `<function-id>.parameter.<ordinal>` contract, and the function signature is the source of truth for generated parameter names/types.
- [x] Uninspected areas recorded: frontend command implementations were not modified; actual VS Code editor/menu execution was not tested because real e2e was excluded by the task.

### Findings By Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths And Reviewed Areas

- [x] `source_body_offset` is computed from the completed include prefix before that prefix is prepended to `artifact.source`.
- [x] Both the forward and fallback markup lookups begin at or after the C body, so a callee name in a generated header path cannot capture a call-site address.
- [x] The test checks the mapped text contains `FUN_140001180(` and excludes `#include`, rather than relying on generated line numbers.
- [x] The source/test helper validates that its half-open range remains within the generated C text.
- [x] No frontend source, environment variable, secret, or unrelated file changed in the paired frontend worktree.

### Unresolved Questions

- [x] None requiring a user decision. The existing PE fixture validates the mapping contract but does not reproduce the exact user's binary failure before the fix.

### Validation And Residual Risks

- [x] `format.bat rpc`: passed; 13 files scanned and only the intended source/test files changed.
- [x] `build.bat rpc --no-test`: passed after the fix.
- [x] `build.bat rpc`: passed; CTest reported 1/1 in 382.39 seconds, 382.87 seconds total.
- [x] The focused GoogleTest passed before the fix in 44.719 seconds and was included in the post-fix RPC test target.
- [x] `tidy.bat rpc --check`: exited successfully but processed zero files and skipped 13 MSVC module consumers due the `.ifc` limitation; compilation and runtime tests passed.
- [x] `git diff --check`: passed. Real E2E tests were not run.
- [x] Residual limitation: the exact user binary was unavailable, and the fixture test passes before the fix as well as after it; the fix is supported by the source-level finding that fallback previously searched in the include prefix.

### Final Follow-Up Decision

- [x] No critical, high, or medium findings remain to remediate.
- [x] No implementation beyond the approved source-mapping task was started.
- [x] No findings in this diff.

#### high

- [x] No findings in this diff.

#### medium

- [x] No findings in this diff.

#### low

- [x] No findings in this diff.

### Verified Strengths And Reviewed Areas

- [x] Header parameter entries use the same stable parameter IDs the rename and type mutation RPCs already consume.
- [x] The entry carries current parameter name/type and function owner metadata, enabling the existing frontend's renameable/type-changeable context checks.
- [x] The regression verifies initial resolution, rename persistence after regeneration, type-change persistence, and restoration of the shared fixture state.
- [x] No unrelated backend source files were changed by formatting.

### Unresolved Questions

- [x] None requiring user confirmation for this source-map and mutation contract.

### Validation And Residual Risks

- [x] `cmd /c "build.bat rpc"`: final RPC CTest target passed (25 GoogleTest cases; 369.40 seconds). The preceding full-suite run failed one downstream test because the first version of this test left a shared fixture parameter renamed; the test now restores both name and type.
- [x] Focused `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GeneratedFunctionHeadersImportUsedPrimitiveAliases`: 1/1 passed in 59.16 seconds before the fixture-restoration addition; the final full run exercised the restored test.
- [x] `cmd /c "format.bat rpc"` completed successfully; `git diff --check` passed.
- [x] `cmd /c "tidy.bat rpc --check"` returned success but analyzed 0 files and skipped 13 MSVC module consumers because clang-tidy cannot consume the generated `.ifc` inputs.
- [x] Actual F2 dispatch, native context-menu visibility, and the VS Code picker UI remain unverified because the user explicitly excluded real e2e tests; their existing frontend routes consume the now-resolvable parameter entity type.

### Final Follow-Up Decision

- [x] No critical, high, or medium findings were identified in this diff; no remediation IDs are pending.

---

## Analyzer Selection Review (2026-09-25)

### Review Record

- [x] Scope confirmed: reviewed the analyzer catalog, RPC request validation, and selected-options mapping against backend base `4eca538`.
- [x] Sources inspected: [`backend_service.cppm`](backend_service.cppm) and [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm).
- [x] Tests inspected: catalog completeness/no-PE-stage assertions, setting schema validation, and one selected analyzer with a custom setting.
- [x] Assumptions: analyzer IDs are stable RPC identifiers; PE parsing is owned by project loading, not the analysis selection list.
- [x] Areas not inspected: analyzer implementation algorithms and UI behavior outside the paired frontend report.
- Reviewer: Kilo. Review date: 2026-09-25. Diff: uncommitted changes against `4eca538`.

### Findings By Severity

#### critical

- [x] No findings; remediation not applicable.

#### high

- [x] No findings; remediation not applicable.

#### medium

- [x] No findings in the RPC module; repeated-analysis revision risk is tracked in [`../project/REVIEW_REPORT.md`](../project/REVIEW_REPORT.md) as `MEDIUM-001`.

#### low

- [x] No findings; remediation not applicable.

### Verified Strengths And Reviewed Areas

- [x] The catalog exposes 29 selectable analyzer modules and omits the PE parser and aggregate pseudo-profile.
- [x] Selected IDs and setting keys are validated before native analysis; per-analyzer options map into `AnalysisOptions`, and incompatible provider-specific PDB paths are rejected.
- [x] The no-argument full-profile route remains available for existing callers.

### Validation And Residual Risks

- [x] `build.bat rpc` with `GTEST_FILTER=BackendServiceIntegrationTest.NativeAnalysisCatalogAndExecution`: passed, one focused CTest target/test path.
- [x] `format.bat rpc` and `git diff --check`: passed.
- [x] `tidy.bat rpc --check`: exited successfully but skipped the MSVC module interfaces; see tool limitation below.
- [x] Only the fresh-project first-run flow is covered here; repeated analysis has a project revision conflict documented in the project-module review.

### Unresolved Questions And Final Follow-Up Decision

- [x] No RPC contract decision remains open; no RPC finding requires remediation.
