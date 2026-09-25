# Review Report: Project Runtime Logging

- Review date: 2026-09-24
- Reviewer: Kilo
- Reviewed diff: working-tree changes based on `08a5162` on branch `re/observability-logs`
- Assumptions: project-level INFO records should be emitted once at load/analysis completion; detailed stage timing remains available through existing spans.
- [x] Scope confirmed: binary-load and analysis lifecycle logging in [`project_session.cppm`](project_session.cppm).
- [x] Source inspected, including analyzer failure checks and surrounding lifecycle status updates.
- [x] Test setup inspected; project runtime end-to-end coverage was run.
- [x] Validation status recorded below.
- Areas not inspected: other project mutation methods, the full analyzer implementations, and live Collector/Grafana ingestion.

## Findings
### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths
- [x] Successful load and analysis logs carry the project ID and bounded aggregate counts.
- [x] Legacy analyzer errors and incomplete-profile invariant failures are surfaced at ERROR without dumping error payloads.
- [x] No per-analyzer or event-commit success logs were added.

## Reviewed Areas With No Findings
- [x] `ProjectSession::load_primary_binary()` preserves the existing empty-seed and normal success paths.
- [x] `ProjectSession::analyze()` retains its analyzer-count invariant and existing transaction behavior.

## Validation Results
- [x] `format.bat runtime`: passed.
- [x] `build.bat project`: passed.
- [x] `ctest --test-dir build --output-on-failure -R "^recode_project_tests$"`: passed; `RealExecutableCompletesNativePipeline` took 20.89 seconds.
- [x] `tidy.bat runtime --check`: wrapper completed; 0 files processed and 103 module consumers skipped due to MSVC `.ifc` limitations.
- [x] `git diff --check`: passed.

## Unresolved Questions
- [x] None.

## Residual Risks
- [x] clang-tidy could not analyze the changed C++ module consumer; compilation and end-to-end runtime execution passed.
- [x] Logs were not queried from a live Collector/Loki stack.

## Remediation Tracking
- [x] No findings require remediation.

## Final Follow-Up Decision
- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Review Addendum: Additional Caller Decompilation (2026-09-25)

- Reviewer: Kilo, final self-review.
- Reviewed diff: uncommitted changes against `8b37c613b35143038aa8b471170bbcd2fe661662` on `re/decompile-fun-140001b10`.
- Assumptions: production RPC projects promote legacy analyzer facts into canonical project events, and this is the path exercised by the real-PE integration test.
- [x] Scope confirmed: [`project_session.cppm`](project_session.cppm), [`README.md`](README.md), no-return event persistence in [`function_events.cppm`](../../core/events/function_events.cppm), and the exact-address test in [`end_to_end_tests.cppm`](../../tests/integration/end_to_end_tests.cppm).
- [x] Source inspected: analyzer-to-project conversion, function-event commit ordering, idempotency, and promotion gating were reviewed.
- [x] Test inspection completed: the integration test asserts `engine_abort.no_return` before decompiling the target callers.
- [x] Validation status recorded below.
- [x] Areas not inspected: old persisted project databases from an installed frontend; historical event replay risk is documented below.

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths
- [x] PE unwind-body repair remains gated by `promote_legacy_analysis`; analyzer-only behavior is unchanged.
- [x] The promoted `no_return` value is taken from the analyzed function and reaches the durable project snapshot.
- [x] Stable snapshot idempotency distinguishes changes to the effective termination contract.

## Reviewed Areas With No Findings
- [x] `ProjectSession::analyze()` performs body repair and function promotion before committing the event batch.
- [x] The project README reflects promotion behavior.
- [x] The end-to-end regression uses the production-equivalent flag and exact executable fixture.

## Validation Results
- [x] `build.bat integration`: passed the full-pipeline golden and exact-address decompilation tests.
- [x] `build.bat all`: passed all 56 registered tests in 513.96 seconds.
- [x] `format.bat runtime`: completed.
- [x] `tidy.bat runtime --check`: completed read-only; clang-tidy skipped MSVC module consumers.
- [x] `git diff --check`: passed; only line-ending normalization warnings were emitted.

## Unresolved Questions
- [x] None requiring a user decision.

## Residual Risks
- [x] Existing project event streams without a no-return fact still need analysis replay to recompute that fact; idempotency now permits its updated snapshot to be persisted.
- [x] clang-tidy could not inspect module consumers under the current MSVC `.ifc` setup.

## Remediation Tracking
- [x] No findings require remediation.

## Final Follow-Up Decision
- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Review: FUN_140001B10 Backend Repair

- Review date: 2026-09-24
- Reviewer: Kilo
- Reviewed diff: uncommitted working-tree diff against `14fb19e6733d65e425d8c0e22df2ad85a5ba545d` on `re/decompile-fun-140001b10`.
- Assumptions: production RPC projects enable `promote_legacy_analysis`; the focused regression uses the same setting and the checked-in PE fixture.
- [x] Scope confirmed: promotion of PE unwind-function bodies in [`project_session.cppm`](project_session.cppm), focused regression in [`end_to_end_tests.cppm`](../../tests/integration/end_to_end_tests.cppm), and synchronized module documentation in [`README.md`](README.md).
- [x] Source inspected: project configuration, RPC project setup, function-body promotion, decompiler fallback, and the regression assertions were read against the final diff.
- [x] Test inspection completed: exact-address test, its real PE fixture, and the complete CTest suite were inspected.
- [x] Validation status recorded below.
- [x] Areas not inspected: the frontend extension's live `dev:extension:real:ready` session and a live backend UI session; diagnosis was reproduced directly through the backend's ProjectFacade/RPC-equivalent configuration.

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths
- [x] Repair is gated by `promote_legacy_analysis`, so the general analyzer pipeline and its existing expectations are unchanged.
- [x] Only one-byte functions with PE provider bounds are considered; body rebuilding uses the existing bounded flow and runs before canonical snapshots are published.
- [x] Telemetry records only the project ID and aggregate repaired-function count.
- [x] The integration regression asserts complete native decompilation, non-fallback source, a return expression, and terminal `RET` for `0x140001B10`.

## Reviewed Areas With No Findings
- [x] `ProjectSession::analyze()` keeps the 34-analyzer profile check, the promotion gate, and event commit ordering.
- [x] The exact function lookup and range/diagnostic output in the test provide actionable failures if the function regresses to a one-byte placeholder.
- [x] No changes remain in the general entry-point analyzer after narrowing the initial implementation.

## Validation Results
- [x] `build.bat integration`: passed; exact real-PE regression passed in 40.97 seconds.
- [x] `build.bat all`: passed; all 56 registered CTest tests passed in 341.07 seconds.
- [x] `format.bat runtime` and `format.bat tests`: completed.
- [x] `tidy.bat runtime --check` and `tidy.bat tests --check`: wrappers completed; clang-tidy skipped 103 runtime and 6 test module consumers because MSVC `.ifc` files are unsupported.
- [x] `git diff --check`: no whitespace errors; Git emitted only line-ending normalization warnings.

## Unresolved Questions
- [x] None affecting the backend root cause or fix.

## Residual Risks
- [x] clang-tidy could not analyze C++ module consumers; the affected code compiled in both focused and full builds, and end-to-end tests passed.
- [x] The frontend development session was not rerun because the failure and correction were verified at the real backend boundary.

## Remediation Tracking
- [x] No findings require remediation.

## Final Follow-Up Decision
- [x] No critical, high, or medium finding IDs are proposed for remediation.
