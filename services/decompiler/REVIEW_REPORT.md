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
