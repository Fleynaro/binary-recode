# Software Model Query Module Review

## Review Scope

- [x] Scope confirmed: phase-2 query extraction diff against `HEAD`, limited to [query.cppm](query.cppm), [../software_model_projection.cppm](../software_model_projection.cppm), runtime CMake registration, package documentation, and related runtime tests.
- [x] Date and reviewer: 2026-10-01, Codex implementation self-review.
- [x] Assumptions: event application order, projection-owned synchronization, and the public project-query contract remain unchanged.
- [x] Source inspection completed for the borrowed `QueryContext`, shared-lock scopes, immutable-copy return values, and delegation from `SoftwareModelProjection`.
- [x] Tests inspected: [../../tests/runtime_tests.cppm](../../tests/runtime_tests.cppm) and the existing project/event replay coverage.
- [x] Validation: final clean all-target build/test passed 56/56; runtime focused suite passed after extraction.
- [x] Areas not inspected: no event-family reducer extraction was attempted, so reducer branch parity was outside this review's changed implementation.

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

- [x] The context borrows reducer-owned maps and mutex and does not extend row lifetimes.
- [x] Query methods take the shared lock before accessing the referenced state and return value copies.
- [x] Mutations, event ordering, replay, and batch rollback remain owned by the projection.

## Reviewed Areas With No Findings

- [x] Query delegation, canonical ordering, range filtering, and CMake/module registration showed no confirmed regression.

## Validation Results

- [x] `build.bat runtime --test`: passed the runtime CTest target after query/telemetry extraction.
- [x] `build.bat all --clean --test`: passed 56/56 CTest entries, including projection replay/query coverage.
- [x] `git diff --check`: passed with only Git line-ending notices.

## Unresolved Questions

- [ ] Event-family reducer ownership remains in the parent projection and is a separate roadmap item.

## Residual Risks

- [x] QueryContext references are valid only during the parent projection's lifetime; callers currently use them synchronously under the existing facade/request flow.
- [x] This module does not add isolated reducer/event-family validation.

## Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
