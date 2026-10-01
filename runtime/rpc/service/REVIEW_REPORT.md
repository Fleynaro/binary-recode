# RPC Service Package Review

## Review Scope

- [x] Scope confirmed: working-tree diff against `HEAD` on 2026-10-01 for analyzer response ownership, listing-row value extraction, RPC service state integration, and package documentation.
- [x] Reviewer: Codex. Assumptions: BackendService retains serialized access and owns the canonical project mutation callback.
- [x] Sources inspected: [`analysis.cppm`](analysis.cppm), [`listing_row.cppm`](listing_row.cppm), [`../backend_service.cppm`](../backend_service.cppm), and [`README.md`](README.md). Generated-source algorithms have a child report in [`source/REVIEW_REPORT.md`](source/REVIEW_REPORT.md).
- [x] Tests inspected: [`../tests/rpc_tests.cppm`](../tests/rpc_tests.cppm) and [`../tests/backend_service_integration_tests.cppm`](../tests/backend_service_integration_tests.cppm).
- [x] Validation status: final full build/test passed.
- [x] Areas not inspected: not-yet-extracted function, listing, and type endpoint groups, which remain in the roadmap.

## Findings

### Critical

No findings.

### High

No findings.

### Medium

No findings.

### Low

No findings.

## Verified Strengths

- [x] Analysis option validation and response mapping use a narrow callback for project execution.
- [x] Listing rows remain non-owning indexes protected by the composition root's request lock.
- [x] New package documentation describes ownership and navigation.

## Reviewed Areas With No Findings

- [x] Analyzer response mapping, option validation, row lifetime assumptions, and CMake registration showed no defect.

## Validation Results

- [x] Focused analyzer catalog/run and listing cases passed within `build.bat all --test` (56/56); log: [`../../../build/refactor_all_test.log`](../../../build/refactor_all_test.log).
- [x] `git diff --check` passed.

## Unresolved Questions

- [ ] Full endpoint ownership and API semantics remain open items in [`../../../REFACTOR.md`](../../../REFACTOR.md).

## Residual Risks

- [x] Analysis execution still delegates native project work through BackendService; this is intentional until project and endpoint lifecycles are fully separated.

## Follow-up Decision

- [x] No finding IDs require remediation. Continue extracting cohesive endpoint owners without widening their state access.

## Phase 2 Project Endpoint Review Addendum (2026-10-01)

### Review Scope

- [x] Scope confirmed: [project.cppm](project.cppm), project dispatch/context adaptation in [../backend_service.cppm](../backend_service.cppm), service CMake registration, [README.md](README.md), and [../tests/project_endpoint_tests.cppm](../tests/project_endpoint_tests.cppm).
- [x] Reviewer/date: Codex implementation self-review, 2026-10-01.
- [x] Assumptions: the backend request mutex remains held during callbacks; project facade ownership and existing RPC status/error shapes remain unchanged.
- [x] Source and test inspection completed, including closed/open status, workspace defaults, descriptor validation, lifecycle callback order, and cleanup failure mapping.
- [x] Validation: project endpoint filter passed all 3 tests; final clean full build/test passed 56/56.
- [x] Not inspected: native project loader internals were not changed; they remain owned by the runtime project layer.

### Findings

#### critical

- [x] No findings; no remediation items.

#### high

- [x] No findings; no remediation items.

#### medium

- [x] No findings; no remediation items.

#### low

- [x] No findings; no remediation items.

### Strengths and Reviewed Areas With No Findings

- [x] ProjectRpcService owns status/workspace mapping and endpoint validation/orchestration through narrow callbacks.
- [x] BackendService retains runtime/facade ownership, state mutation, descriptor persistence, and the serialized dispatch boundary.
- [x] Cleanup failure is read only after close executes and is mapped to the established RPC error code.

### Validation and Residual Risks

- [x] `build.bat rpc --test --gtest_filter=RuntimeRpcProjectEndpoints.*`: all 3 project endpoint contract cases passed on retry.
- [x] `build.bat all --clean --test`: passed 56/56.
- [x] `git diff --check`: passed.
- [ ] Function, listing, type, and search endpoint groups remain in BackendService and are not claimed as extracted here.

### Final Follow-up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
