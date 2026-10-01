# Function, Listing, and Type RPC Dispatch Review

## Review Metadata

- [x] Scope: the function, listing, and type route extraction from `BackendService` into endpoint collaborators.
- [x] Date and reviewer: 2026-10-01 UTC; Codex implementation self-review.
- [x] Reviewed diff: working tree changes against `HEAD` for this refactor task.
- [x] Assumptions: direct RPC method names, JSON result/error shapes, notification behavior, and request serialization are compatibility contracts.
- [x] Inspected sources: [`backend_service.cppm`](../backend_service.cppm), [`CMakeLists.txt`](../CMakeLists.txt), [`README.md`](../README.md), [`service/README.md`](../service/README.md), and [`REFACTOR.md`](../../../REFACTOR.md).
- [x] Inspected tests: [`backend_service_integration_tests.cppm`](../tests/backend_service_integration_tests.cppm), including function/decompiler, CFG, High P-Code, listing/marker/settings, and type/file cases.
- [x] Validation performed: RPC target build, RPC integration CTest, full `build.bat all --test`, tidy check, and diff check.
- [x] Areas not inspected: VS Code client implementation and external live Extension Host interoperability; neither was changed in this task.

## Findings

### Critical

- [x] No findings.

### High

- [x] No findings.

### Medium

- [x] No findings.

### Low

- [x] No findings.

## Verified Strengths

- [x] `BackendService::handle` still acquires the request mutex before constructing or invoking the extracted services.
- [x] Direct routes preserve the existing function, listing, and type method names and forward the original parameter objects.
- [x] Backend-owned breakpoint/session synchronization remains behind a narrow listing callback; project and generated-source resources remain composed in the backend.
- [x] CMake registers all three service modules, and the package README describes their ownership boundaries.

## Reviewed Areas With No Findings

- [x] Dispatch order, unknown-method handling, lock scope, collaborator lifetime, and module registration showed no defect in inspection or the integration suite.
- [x] `REFACTOR.md` marks only the completed endpoint-group items; remaining source-map, generated-source, and query work stays unchecked.

## Validation Results

- [x] `build.bat rpc` passed after three compile-time integration issues were corrected.
- [x] `build.bat rpc --test` passed `recode_runtime_rpc_tests` (1/1; CTest time 343.41 seconds).
- [x] `build.bat all --test` passed all 56/56 CTest entries (CTest time 365.98 seconds).
- [x] `tidy.bat runtime --check` exited 0; it processed one translation unit and skipped 168 MSVC module consumers because clang-tidy cannot parse `.ifc` files.
- [x] `git diff HEAD --check` passed.

## Unresolved Questions

- [x] No unresolved dispatch or ownership question blocks this extraction.

## Residual Risks

- [x] The service context factories borrow backend state and capture `this`; correctness depends on the current synchronous call under the request lock. This lifetime is documented and preserved by the dispatch path.
- [x] Static analysis does not cover the skipped MSVC module consumers; the full MSVC build and tests provide their primary validation in this environment.

## Follow-Up Decision

- [x] No critical, high, or medium finding IDs require remediation. Continue with the unchecked items in [`REFACTOR.md`](../../../REFACTOR.md) as separately scoped work.
