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

## Parallel Batch Decompilation Self-Review (2026-09-26)

- [x] Scope confirmed: `ProjectSession::decompile_batch()`, priority-aware single-function submission, wave draining, and bounded callback result storage in [`project_session.cppm`](project_session.cppm).
- [x] Reviewer: Kilo, implementation self-review. Reviewed diff: uncommitted changes against `33c23a7` on `re/batch-decomp`.
- [x] Assumptions: the owning session/facade remains alive until the synchronous batch orchestration returns; callback code does not retain the borrowed result span.
- [x] Source inspected: request preparation, queue submission, task draining, failure propagation, and telemetry summary.
- [x] Tests inspected: [`tests/project_tests.cppm`](tests/project_tests.cppm) verifies `2+2+1` waves, order, and nonempty artifacts.
- [x] Areas not inspected: cancellation of the entire project while a third-party caller invokes the new API directly.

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

- [x] The code drains a complete submitted wave before propagating either a submission or worker error.
- [x] Shared-future tasks are released before artifact conversion, avoiding retention of duplicate completed results.
- [x] Background priority lets queued interactive work outrank bulk source materialization.

### Validation Results

- [x] `build.bat project` passed; `recode_project_tests` passed in 20.31 seconds on final code.
- [x] RPC cold source-tree suite and native decompiler suite passed.
- [x] `tidy.bat runtime --check` skipped module consumers; `git diff --check` passed.
- [x] `build.bat all`: full build passed; 56/56 CTest targets passed in 355.64 seconds.

### Unresolved Questions And Residual Risks

- [x] No API decision remains open; callers must keep the consumer synchronous because its span is borrowed.
- [x] No 100,000-function synthetic load benchmark was run.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs from this diff are proposed for remediation.

---

## Analyzer Selection Review (2026-09-25)

### Review Record

- [x] Scope confirmed: reviewed the selected `AnalysisOptions` overload and its lifecycle interaction against backend base `4eca538`.
- [x] Sources inspected: [`project_session.cppm`](project_session.cppm) and RPC caller [`../rpc/backend_service.cppm`](../rpc/backend_service.cppm).
- [x] Tests inspected: [`../rpc/tests/backend_service_integration_tests.cppm`](../rpc/tests/backend_service_integration_tests.cppm); it exercises selected analysis on a fresh project, while a repeated-run experiment is recorded below.
- [x] Assumptions: initial project analysis is the requested onboarding flow; users may still invoke the RPC again through other callers.
- [x] Areas not inspected: scheduler internals and all concurrent event-store writers.
- Reviewer: Kilo. Review date: 2026-09-25. Diff: uncommitted changes against `4eca538`.

### Findings By Severity

#### critical

- [x] No findings; remediation not applicable.

#### high

- [x] No findings; remediation not applicable.

#### medium

### MEDIUM-001: Repeated project analysis can fail on an optimistic revision conflict

- [ ] Remediation pending; this pre-existing lifecycle behavior is outside the fresh-project analyzer-selection scope.
- Source: [`project_session.cppm:467-469`](project_session.cppm#L467-L469) and [`project_session.cppm:588-608`](project_session.cppm#L588-L608).
- Component: `ProjectSession::analyze_impl` scheduler-to-result commit boundary.
- Technical evidence: a second `analysis/start` after a successful first run failed with `Project revision changed before commit (expected 577, current 580)`; an earlier reproduction reported expected revision 611 versus current 802.
- Expected behavior: a subsequent analysis request should either complete against a stable revision or return a deliberate “already analyzed/retry” result before partial commit.
- Actual behavior: the scheduler/event writers advance the log after the analysis snapshot, and the legacy projection commit can lose its optimistic-revision race.
- Impact: callers attempting to rerun selected analyzers on an already analyzed project receive a failure instead of refreshed analyzer results. The requested onboarding flow runs once on a new project and passes.
- Reproduction: create/open a project, call `analysis/start` with `ascii-strings`, then call it again with `ascii-strings` in the same project session.
- Root cause: asynchronous scheduler/event-store changes can continue across the snapshot-to-commit interval; a one-time revision refresh did not eliminate the race and was removed.
- Recommended fix: coordinate scheduler quiescence and result commits, or retry the commit from a reconciled canonical snapshot; retain a regression that runs analysis twice.
- Regression risks: retries must not duplicate non-idempotent event projections or mark partial runs completed.
- Relevant validation: the fresh-project selected-analyzer RPC regression passes; the repeated-run experiment failed as described. The attempted post-scheduler revision refresh also failed and is not retained.

#### low

- [x] No findings; remediation not applicable.

### Verified Strengths And Reviewed Areas

- [x] Both public analysis entry points share one implementation; the established complete-profile route remains intact.
- [x] The selected profile is moved into the legacy analysis context and the full-profile-only analyzer-count assertion remains scoped to the no-argument path.

### Validation And Residual Risks

- [x] Focused selected analysis on a fresh project passed through the native RPC integration test.
- [x] `format.bat runtime` and `git diff --check` passed; `tidy.bat runtime --check` skipped module interfaces.
- [x] Full-project build was not run; the full RPC suite passed earlier, and the final regression was rerun with a focused GTest filter.

### Unresolved Questions And Final Follow-Up Decision

- [x] No decision is needed to complete the one-time onboarding flow.
- [ ] `MEDIUM-001` remains a follow-up candidate for repeated analysis lifecycle work.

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

## Debugger PE Image Base Self-Review (2026-09-27 UTC)

### Review Record

- [x] Scope confirmed: reviewed the PE preferred image base projection added to project state and the workspace/load snapshot, plus its documentation and RPC consumers.
- [x] Reviewer: Codex implementation self-review.
- [x] Reviewed diff: debugger integration changes in the isolated backend worktree against 61644c9de16af3743d573ccdb99a71ec36659225.
- [x] Assumptions: the preferred image base comes from the parsed PE image metadata; the legacy imageBase field remains the first listing-row address for compatibility.
- [x] Source inspection: image loading, ProjectSession snapshot construction, state storage, and BackendService serialization were inspected.
- [x] Test inspection: RPC source-address and loaded-module mapping tests were inspected with the backend integration test.
- [x] Validation status: the RPC target and relevant mapping tests passed; build.bat all passed 56/56 CTest targets in 268.25 seconds.
- [x] Areas not inspected: non-PE file formats and frontend real E2E.

### Findings By Severity

#### critical

- [x] No findings.

#### high

- [x] No findings.

#### medium

- [x] No findings.

#### low

- [x] No findings.

### Verified Strengths

- [x] Preferred image base is stored as a separate 64-bit value in [project_state.cppm:34](project_state.cppm#L34).
- [x] Workspace serialization adds preferredImageBase without changing the established imageBase meaning.
- [x] Address conversion callers validate loaded-module identity and containment before mapping.

### Reviewed Areas With No Findings

- [x] Parsed PE metadata transfer into ProjectState.
- [x] ProjectSession snapshot and project-close reset behavior.
- [x] Workspace load DTO compatibility and relative module documentation.

### Validation Results

- [x] RPC compilation and focused address mapping integration coverage passed.
- [x] Final all-target backend build/test passed 56/56 CTest targets in 268.25 seconds.
- [x] Diff review found no accidental changes in unrelated project lifecycle behavior.

### Unresolved Questions

- [x] No project-state contract decision remains open.

### Residual Risks

- [x] Non-PE executable mapping remains unsupported by this preferred-base contract and is reported as unmapped.

- [x] No project-state contract decision remains open.
- [x] Non-PE executable mapping remains unsupported by this preferred-base contract and is reported as unmapped.

### Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs require remediation.
- [x] Complete the final backend build/test before closing the task.

## Self-Review Addendum: Persisted CFG and Conditional Branches (2026-09-29 UTC)

### Review Metadata and Scope

- [x] Scope confirmed: Reviewed [`project_session.cppm`](project_session.cppm) and the PE lifecycle coverage in [`end_to_end_tests.cppm`](../../tests/integration/end_to_end_tests.cppm): seed CFG creation and legacy analyzer promotion.
- [x] Reviewed diff: working-tree changes against HEAD 4352aeb on branch main.
- [x] Reviewer and date: Codex implementation self-review, 2026-09-29 UTC.
- [x] Assumptions: direct decoded branch targets, valid fallthrough addresses, and persisted instruction facts define the CFG available to the viewer.
- [x] Source and regression-test inspection completed for the scope stated above.
- [x] Validation status recorded below.
- [x] Not inspected: no live user runtime RPC instance was discoverable, so the active VS Code process could not be queried; the checked-in PE fixture exercises the same backend path.

### Findings by Severity

#### critical
- [x] No findings in this task diff.

#### high
- [x] No findings in this task diff.

#### medium
- [x] No findings in this task diff.

#### low
- [x] No findings in this task diff.

### Verified Strengths

- [x] The fixture function at 0x1400013A0 is split at the conditional branch fallthrough 0x1400013AF and taken target 0x1400013C3.
- [x] Function-state events retain block ownership and topology; projection replay and RPC return those facts.
- [x] The RPC response distinguishes taken and fallthrough edges and reports each instruction's actual owning block.

### Reviewed Areas With No Findings

- [x] Compatibility with older blockless function events is covered by canonical-flow reconstruction.
- [x] CFG facts are available before the optional legacy analysis pass and remain present after projection replay.
- [x] The generated Markdown changes only reflect newly visible block counts and CFG event fields.

### Validation Results

- [x] `RECODE_BUILD_DIR=C:\RE\re\build-cfg-verification .\build.bat all`: full build completed and all 56/56 CTest suites passed (CTest elapsed 349.07 seconds).
- [x] Focused core CFG/event tests passed 2/2; the RPC conditional-branch test passed 1/1; both focused integration scenarios passed 1/1 each.
- [x] `format.bat core`, `format.bat runtime`, `format.bat tests` and read-only `tidy.bat core --check`, `tidy.bat runtime --check`, `tidy.bat tests --check` completed. Clang-tidy skipped MSVC module consumers because it cannot read their `.ifc` imports.
- [x] `git diff --check` passed.

### Unresolved Questions

- [x] None blocking for the checked-in fixture and current event/runtime contracts.
- [x] Live-instance behavior remains unverified because runtime RPC discovery returned no live process.

### Residual Risks

- [x] A legacy event can be reconstructed only when its canonical instruction-flow records remain available; absence of both block facts and instructions leaves no graph to infer.

### Final Follow-up Decision

- [x] No critical, high, or medium finding from this diff requires remediation; unrelated historical findings already recorded elsewhere in this report were not reassessed.

---

# Project Runtime Refactor Review

## Review Scope

- [x] Scope confirmed: working-tree diff against `HEAD` on 2026-10-01, limited to the project-session integration, CMake registration, and package documentation.
- [x] Reviewer: Codex. Assumption: the existing project facade API, lifecycle lock, and event commit order remain compatibility contracts.
- [x] Sources inspected: [`project_session.cppm`](project_session.cppm), [`CMakeLists.txt`](CMakeLists.txt), [`README.md`](README.md), and [`GHIDRA_PORT.md`](GHIDRA_PORT.md). Extracted implementations are separately reviewed in `analysis/REVIEW_REPORT.md` and `loading/REVIEW_REPORT.md`.
- [x] Tests inspected: [`tests/project_tests.cppm`](tests/project_tests.cppm) and the project CTest registration.
- [x] Validation status: `build.bat project --clean --test` and the final `build.bat all --test` passed.
- [x] Areas not inspected: frontend code beyond the project/RPC contract references already recorded in `REFACTOR.md`; no frontend files changed in this diff.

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

- [x] `ProjectSession` retains the mutation lock and commit callback boundary while delegating load and analysis work.
- [x] CMake registers the new project modules in the owning target and package documentation links them in place.

## Reviewed Areas With No Findings

- [x] Session composition, import dependencies, and existing lifecycle-facing tests showed no defect in the reviewed diff.
- [x] Port documentation accurately describes the compatibility adapter as a migration boundary rather than claiming full equivalence.

## Validation Results

- [x] `build.bat project --clean --test` passed after the extraction.
- [x] `build.bat all --test` passed 56/56 CTest entries; log: [`../../build/refactor_all_test.log`](../../build/refactor_all_test.log).

## Unresolved Questions

- [ ] Broader API contract audit and remaining project lifecycle extraction are open roadmap items, not review blockers; see [`../../REFACTOR.md`](../../REFACTOR.md).

## Residual Risks

- [x] Existing project test coverage exercises the extracted paths, but the remaining backend lifecycle methods still reside in `BackendService` and require later ownership work.

## Follow-up Decision

- [x] No finding IDs require remediation. Continue with the unchecked lifecycle and endpoint ownership items in the refactor plan.
