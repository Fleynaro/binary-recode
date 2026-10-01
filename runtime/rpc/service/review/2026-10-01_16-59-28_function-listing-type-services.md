# Function, Listing, and Type Service Review

## Review Metadata

- [x] Scope: the new `FunctionRpcService`, `ListingRpcService`, and `TypeRpcService` modules, their contexts, and the shared listing-row address projection.
- [x] Date and reviewer: 2026-10-01 UTC; Codex implementation self-review.
- [x] Reviewed diff: working tree changes against `HEAD` for this refactor task.
- [x] Assumptions: each collaborator is constructed and consumed synchronously while `BackendService` holds its request lock; existing endpoint behavior is the contract.
- [x] Inspected sources: [`functions.cppm`](../functions.cppm), [`listing.cppm`](../listing.cppm), [`types.cppm`](../types.cppm), [`listing_row.cppm`](../listing_row.cppm), [`../../backend_service.cppm`](../../backend_service.cppm), [`CMakeLists.txt`](../../CMakeLists.txt), and [`README.md`](../README.md).
- [x] Inspected tests: [`../../tests/backend_service_integration_tests.cppm`](../../tests/backend_service_integration_tests.cppm) and [`../../tests/rpc_tests.cppm`](../../tests/rpc_tests.cppm).
- [x] Validation performed: RPC build and CTest, full build and CTest, formatting, tidy check, and diff check.
- [x] Areas not inspected: source-tree generation internals beyond callbacks used by these groups; they remain documented in the source package review.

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

- [x] Function endpoints consume canonical snapshots and bounded callbacks for DTOs, source refresh, generated artifacts, and prototype mutation; telemetry remains at decompiler and High P-Code operation boundaries.
- [x] Listing rows remain non-owning indexes into request-locked snapshots. Marker/settings mutations stay in process-local state, while only live-session synchronization crosses back through a callback.
- [x] Type DTOs and validation are separated from the composition root, and canonical type/file mutations still pass through `ProjectFacade`.
- [x] Borrowed-state and listing-row index/address preconditions are documented at their declarations.

## Reviewed Areas With No Findings

- [x] Function prototype search/set, address resolution, CFG and instruction ownership, decompiler/High P-Code mapping, and dependency response paths.
- [x] Listing range/edge bounds, row projection, marker validation, breakpoint callback behavior, and settings normalization.
- [x] Type descriptor parsing, path validation, revision checks, file/member rebinding, impact reporting, and mutation response assembly.
- [x] The extracted files contain no direct `project_state_`, `source_state_`, `query_state_`, or `listing_state_` references.

## Validation Results

- [x] `format.bat runtime` passed five times during iteration; the final run formatted 169 runtime files successfully.
- [x] `build.bat rpc --test` passed the RPC integration target (1/1).
- [x] `build.bat all --test` passed all 56/56 CTest entries.
- [x] Final `tidy.bat runtime --check` exited 0; one translation unit was processed and 168 module consumers were skipped due to MSVC `.ifc` support limits.
- [x] Final `git diff HEAD --check` passed.

## Unresolved Questions

- [x] No confirmed service-boundary or behavior defect remains.

## Residual Risks

- [x] Context references and callbacks must not outlive the locked dispatch; the current factories return short-lived collaborators and the lifetime requirement is documented.
- [x] The full source-generation and source-mutation decomposition remains unchecked in `REFACTOR.md`; this review does not claim that broader work is complete.

## Follow-Up Decision

- [x] No critical, high, or medium finding IDs require remediation.
