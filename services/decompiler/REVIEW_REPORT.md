# Review Report: Decompiler Logging

- Review date: 2026-09-24
- Reviewer: Kilo
- Reviewed diff: working-tree changes based on `08a5162` on branch `re/observability-logs`
- Assumptions: existing OpenTelemetry spans remain the detailed stage timeline; structured logs should be aggregate-only and avoid source, binary, and raw exception payloads.
- [x] Scope confirmed: `decompile()` queue and worker paths in [`decompiler_service.cppm`](decompiler_service.cppm).
- [x] Source inspected, including adjacent native pipeline/fallback boundaries.
- [x] Test setup inspected; the runtime end-to-end test exercises the native decompilation path.
- [x] Validation status recorded below.
- Areas not inspected: the full native decompiler algorithm implementation and live Collector/Grafana ingestion.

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
- [x] Queue, cancellation, successful completion, invalid-request, and native fallback outcomes are correlated with function identity/address.
- [x] Normal decompilation emits at DEBUG; fallback and unexpected failure paths use warning/error severities.
- [x] Logs contain bounded aggregate counts and stable failure categories, not generated source or exception text.

## Reviewed Areas With No Findings
- [x] `DecompilerService::decompile()` queues the existing immutable request/context without changing scheduling behavior.
- [x] `DecompilerService::decompile_now()` preserves validation, native execution, and fallback semantics.

## Validation Results
- [x] `format.bat decompiler`: passed.
- [x] `build.bat project`: passed and compiled the decompiler service as a project dependency.
- [x] `ctest --test-dir build --output-on-failure -R "^recode_project_tests$"`: passed; native pipeline test took 20.89 seconds.
- [x] `tidy.bat decompiler --check`: wrapper completed; 0 files processed and 128 module consumers skipped because clang-tidy cannot consume MSVC `.ifc` modules.
- [x] `git diff --check`: passed.

## Unresolved Questions
- [x] None.

## Residual Risks
- [x] clang-tidy did not statically analyze the changed module consumer; successful MSVC compilation and end-to-end execution provide the available validation.
- [x] Live OTLP export and Grafana log queries were not run for this change.

## Remediation Tracking
- [x] No findings require remediation.

## Final Follow-Up Decision
- [x] No critical, high, or medium finding IDs are proposed for remediation.

## Review Addendum: Internal TRACE Pipeline (2026-09-24)

- Reviewer: Kilo.
- Reviewed diff: worktree changes based on `bca051e` on `re/observability-logs`.
- Assumptions: binary-derived IR snapshots are acceptable only when operators explicitly enable component TRACE and use a trusted Collector; default INFO behavior must not serialize diagnostic snapshots.
- [x] Scope confirmed: [`src/decompiler_impl.cppm`](src/decompiler_impl.cppm), [`src/interface_runtime.cppm`](src/interface_runtime.cppm), [`CMakeLists.txt`](CMakeLists.txt), plus telemetry integration in [`../../runtime/telemetry.cppm`](../../runtime/telemetry.cppm).
- [x] Source inspection completed for provider decode, symbol/prototype setup, flow recovery, Low/High P-code snapshots, signature normalization, action/rule dispatch, CFG/AST/provenance, C rendering, and markup.
- [x] Test inspection/validation completed for the focused decompiler CTest targets and project runtime integration test.
- [x] Validation status recorded below.
- Files not inspected: the complete imported Ghidra algorithm source tree, every individual native action implementation, live Loki/Tempo records, and full-project test suites.

### critical
- [x] No findings.

### high
- [x] No findings.

### medium
- [x] No findings.

### low
- [x] No findings.

## Verified Strengths

- [x] High-volume detail is gated by the existing exact component override `decompiler=TRACE`; default INFO avoids snapshot serialization and per-rule field construction.
- [x] Snapshots are bounded per record and report their original size/truncation state.
- [x] Rule records are emitted only for successful rewrites and include before/after opcode, action/rule identity, and operation address; unsuccessful per-op attempts remain silent.
- [x] Optional diagnostics catch record/snapshot construction failures inside the native action path so trace allocation does not interrupt IR processing.
- [x] Stage spans have narrow lifetimes and identify failures at decode, flow recovery, action, artifact, C, and markup boundaries.

## Reviewed Areas With No Findings

- [x] Component-level filtering and `telemetry::enabled()` use the same configured threshold as `telemetry::log()`.
- [x] CMake links the native engine to the telemetry target without changing public decompiler interfaces.
- [x] Default and TRACE-enabled project-native decompilation both pass the integration contract.

## Validation Results

- [x] `format.bat decompiler`: passed.
- [x] `build.bat decompiler`: passed 7/7 focused CTest targets; final CTest total was 3.58 seconds.
- [x] `build.bat project`: passed the real-executable native pipeline integration test (19.14 seconds in the final build).
- [x] `RECODE_LOG_LEVELS=decompiler=TRACE ctest --test-dir build --output-on-failure -R "^recode_project_tests$"`: passed 1/1 in 23.10 seconds.
- [x] `tidy.bat decompiler --check`: wrapper completed; clang-tidy processed 0 files and skipped 128 MSVC module consumers.
- [x] Final `git diff --check`: passed.

## Unresolved Questions And Residual Risks

- [x] No unresolved implementation questions.
- [x] clang-tidy could not inspect module consumers; MSVC compilation and focused tests provide the verification instead.
- [x] Trace-enabled integration was exercised, but emitted records were not queried from a live Loki/Grafana endpoint; full-project validation was not run.

## Remediation Tracking

- [x] No findings require remediation.

## Final Follow-Up Decision

- [x] No critical, high, or medium finding IDs are proposed for remediation.
