# Project API Review Report

## Analyzer Options Forwarding Review (2026-09-25)

- [x] Scope confirmed: reviewed the selected `AnalysisOptions` overload in [`project_facade.cppm`](project_facade.cppm) against backend base `4eca538`.
- [x] Source inspected: facade ownership/delegation and the project-session overload it calls.
- [x] Tests inspected: native RPC selected-analyzer integration test and project lifecycle coverage.
- [x] Assumptions: the facade remains a thin adapter and does not interpret analyzer-specific settings.
- [x] Areas not inspected: unrelated project facade operations and scheduler implementation.
- Reviewer: Kilo. Reviewed diff: uncommitted changes against `4eca538`, 2026-09-25.

### Findings By Severity

#### critical

- [x] No findings; remediation not applicable.

#### high

- [x] No findings; remediation not applicable.

#### medium

- [x] No findings in this module; the repeated analysis revision issue is tracked as `MEDIUM-001` in [`../project/REVIEW_REPORT.md`](../project/REVIEW_REPORT.md).

#### low

- [x] No findings; remediation not applicable.

### Verified Strengths And Reviewed Areas

- [x] The facade adds only a typed `AnalysisOptions` overload and delegates ownership/execution to `ProjectSession`.
- [x] Existing no-argument `analyze()` behavior and return type are preserved.

### Validation And Residual Risks

- [x] `build.bat rpc` compiled the facade dependency; `build.bat bindings --no-test` passed.
- [x] `format.bat runtime` and `git diff --check` passed.
- [x] `tidy.bat runtime --check` skipped module interfaces under the current MSVC configuration.

### Unresolved Questions And Final Follow-Up Decision

- [x] No facade API decision remains open; no remediation is requested for this module.

## Parallel Decompilation API Self-Review (2026-09-26)

- [x] Scope confirmed: additive `ProjectFacade::decompile_batch()` forwarding API in [`project_facade.cppm`](project_facade.cppm).
- [x] Reviewer: Kilo, implementation self-review. Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: the facade remains an adapter; bounded scheduling, ordering, and failures belong to `ProjectSession`.
- [x] Source inspected: facade signature, session implementation, and RPC caller.
- [x] Tests inspected: the project test consumes each result wave and verifies order; the RPC integration test generates every function file.
- [x] Areas not inspected: downstream callers outside this workspace.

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

- [x] The consumer receives the first input index and a span that cannot safely outlive the callback.
- [x] The facade does not retain a project-sized vector of decompilation results.

### Validation Results

- [x] `build.bat project`, `build.bat rpc`, and `build.bat rpc --no-test` passed.
- [x] `build.bat all`: 56/56 CTest targets passed in 355.64 seconds.
- [x] `tidy.bat runtime --check` completed but skipped module consumers.
- [x] `git diff --check` passed.

### Unresolved Questions And Residual Risks

- [x] No current caller requires a different ordering or lifetime contract.
- [x] No performance percentage was claimed; no controlled before/after benchmark was run.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.
