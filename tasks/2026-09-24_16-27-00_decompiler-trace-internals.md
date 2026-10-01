# Execution Report: Decompiler Internal Trace Logging

## Task Statement

Add numerous opt-in TRACE logs and, where useful, spans inside the decompiler. Inspect the decompiler sources to identify suitable instrumentation points throughout the processing pipeline, including Low P-code, High P-code, action/rule execution, C rendering, and related stages. The diagnostics should make it possible to understand where incorrect decompilation output was introduced. Keep detailed logging disabled by default and make it enableable with `$env:RECODE_LOG_LEVELS = 'decompiler=TRACE'`.

## Execution Timeline

- 2026-09-24 16:27:00 UTC: Task started; checked the existing isolated worktree and primary checkout status.
- 2026-09-24: Traced the native pipeline through body decoding, provider metadata installation, `followFlow`, raw p-code, optional signature normalization, action/rule execution, graph/AST/provenance capture, C rendering, and optional markup.
- 2026-09-24: Added TRACE-only stage snapshots, changed-action and successful-rule records, bounded ActionPool snapshots, stage attributes/failure status, and the filtered telemetry enabled check. Updated observability policy documentation.
- 2026-09-24 17:09:18 UTC: Decompiler clean build retries completed successfully; project/runtime integration build started.
- 2026-09-24 17:17:48 UTC: Project/runtime integration build and native decompilation end-to-end test passed.
- 2026-09-24: Final decompiler build passed all 7 registered focused tests (3.58 seconds CTest time); final runtime relink/end-to-end test also passed.
- 2026-09-24 17:30:10 UTC: Re-ran project integration with `RECODE_LOG_LEVELS=decompiler=TRACE`; the instrumented path passed 1/1 test.
- 2026-09-24 17:34:03 UTC: Completed final diff review, whitespace check, and module-local review addenda.

## Implementation Details

- Worktree: `C:\RE\wt\observability-logs\re`, continuing in branch `re/observability-logs`.
- [`services/decompiler/src/decompiler_impl.cppm`](../services/decompiler/src/decompiler_impl.cppm): emits capped 64 KiB snapshots for provider decode summaries, Low P-code, optional signature-normalized High P-code, final High P-code, CFG, AST, C output, and optional markup. Stage spans now carry function identity/count attributes, are bounded to their stage lifetime, and mark failures before rethrowing.
- [`services/decompiler/src/interface_runtime.cppm`](../services/decompiler/src/interface_runtime.cppm): emits TRACE records when native child actions change IR, when rules successfully rewrite an operation (including rule name, opcode before/after, and p-code address), and captures bounded post-pass Low P-code after changed ActionPool passes. Failed rule attempts and per-op traversal remain unlogged.
- [`runtime/telemetry.cppm`](../runtime/telemetry.cppm): added `enabled()` for level checks before constructing large optional records/snapshots; global/component filtering, including exact component `decompiler`, is reused by `log()`.
- [`services/decompiler/CMakeLists.txt`](../services/decompiler/CMakeLists.txt): linked the decompiler engine to the telemetry module required by its opt-in internal hooks.
- [`OBSERVABILITY.md`](../docs/OBSERVABILITY.md): documented opt-in traces, per-record cap, changed-action/rule behavior, and binary-derived-data caution.
- Detailed content snapshots are emitted only when `RECODE_LOG_LEVELS` resolves `decompiler` to TRACE; the default INFO level avoids IR serialization and per-rule record construction.

## Problems and Resolutions

- First clean compile failed in `ActionPool::apply` because a transient breakpoint logging condition referenced an `ActionGroup` iterator that does not exist there. Removed that invalid condition; the follow-up build progressed to the frontend.
- Second incremental compile failed because the shared snapshot helper is in `detail` but call sites were unqualified. Qualified all seven call sites; the next decompiler build succeeded.
- Build commands overlapped with active source iteration during investigation, so one compile saw a stale pre-fix version. Subsequent validation was performed after formatting and without source edits during the build.
- CMake emitted an unused `CMAKE_TOOLCHAIN_FILE` CLI-variable warning on incremental wrapper invocation; configuration completed successfully. Decompiler test compilation also emitted three existing `C4834` warnings in `decompiler_tests.cppm`, outside modified files.

## Validation

- `.\format.bat decompiler` and `.\format.bat runtime`: passed; the decompiler wrapper was rerun after corrective edits.
- `.\build.bat decompiler --clean`: failed at compile step 278/333 on the transient `state` identifier issue described above; dependencies restored from local vcpkg cache and CMake configure/generate completed.
- `.\build.bat decompiler`: first retry failed on unqualified `trace_stage_snapshot` references. The next and final incremental builds passed all 7 focused CTest targets (3.96 and 3.58 seconds CTest time; `decompiler_tests` took 3.86 and 3.48 seconds).
- `.\build.bat project`: passed twice, each running `ProjectRuntimeTest.RealExecutableCompletesNativePipeline` once (19.08 and 19.00 seconds observed CTest time; the final build output rounded to 19.14 seconds).
- `$env:RECODE_LOG_LEVELS = 'decompiler=TRACE'; ctest --test-dir build --output-on-failure -R "^recode_project_tests$"`: passed 1/1 in 23.10 seconds, exercising the opt-in internal trace path.
- `.\tidy.bat decompiler --check` and `.\tidy.bat runtime --check`: both wrappers completed. They processed 0 files and skipped 128 and 103 MSVC module consumers, respectively.
- Formatting wrappers passed repeatedly: `decompiler` five times and `runtime` once. `git diff --check` passed seven times, including the final source/report diff.
- Full `build.bat all` was not run: both focused build targets cover all changed modules and the project native-pipeline test exercises the end-to-end behavior. No live Loki/Grafana query was run.
- Module-local self-review addenda exist in [`services/decompiler/REVIEW_REPORT.md`](../services/decompiler/REVIEW_REPORT.md) and [`runtime/REVIEW_REPORT.md`](../runtime/REVIEW_REPORT.md); each contains all four severity sections and no findings for this change.

## Performance and Process Reflection

- Total wall time was approximately 67 minutes, from 16:27:00 to 17:34:03 UTC. Estimated active effort was about 18 minutes of source/design investigation, 24 minutes of code/docs/report editing, 19 minutes building/testing, and 6 minutes formatting/static/review work. Three user-requested resumptions interrupted tool batches; idle time cannot be separated reliably from active work during those intervals. Individual background build wall times were not reported exactly.
- Validation command counts: `build.bat decompiler --clean` once (failed); incremental `build.bat decompiler` three times (one failed, two passed with 7 tests each); `build.bat project` twice (both passed); project CTest rerun once with TRACE enabled (passed). Runtime and decompiler tidy selectors each ran once and skipped all module consumers. Formatter selectors passed five times for decompiler and once for runtime; `git diff --check` ran seven times and passed.
- Focused test durations: decompiler CTest 3.96 seconds and 3.58 seconds; project integration CTest 19.08 seconds and 19.00 seconds; TRACE-enabled project integration 23.10 seconds. Setup/configuration was dominated by the first clean scan/compile; vcpkg packages were already cached. Failed build retries consumed an estimated 6-8 minutes combined; they were code/instrumentation compile failures, not dependency or infrastructure failures.
- No worktree conflict or duplicated parallel implementation occurred. Reusing the existing isolated pair preserved the previous task's backend/frontend boundary.
- Efficiency improvement for similar tasks: check module/namespace qualification before the first clean build and do not edit source while Ninja's module scan is active. The two compile failures were found and resolved in focused rebuilds.

## Final Outcome

- TRACE logging and bounded snapshots are implemented. Default verbosity remains INFO and internal snapshots/action/rule records are filtered by the per-component `decompiler` threshold.
- Decompiler tests pass 7/7, project integration passes 1/1 in default and TRACE-enabled runs, formatting and final diff check pass. No self-review findings were identified.
- Remaining validation limits: clang-tidy skipped MSVC module consumers, full `build.bat all` was not run, and no live Loki query verified exported record rendering. Snapshot payloads contain binary-derived information and should be sent only to a trusted Collector.
