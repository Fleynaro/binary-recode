# Hypothesis Backend OpenTelemetry Instrumentation

## Task Statement

Add detailed OpenTelemetry instrumentation to the backend hypothesis system only; do not change the frontend. Add enough structured logs and spans to follow where, when, and how hypothesis processing runs. Use multiple severity levels, including opt-in TRACE for the most detailed paths. Warnings and errors should contain the most useful bounded diagnostic context available. Use [the decompiler trace-internals report](2026-09-24_16-27-00_decompiler-trace-internals.md) as a style and depth reference. Do not run tests; compile the affected backend code only and report whether compilation succeeds.

## Execution Timeline

- **2026-10-07 17:35:53 UTC** - Created this report before repository investigation.
- **17:36-17:40 UTC (approx.)** - Read the decompiler trace-internals report, observability policy, telemetry facade, and hypothesis store/resolver, scheduler, coordinator, event projection, and RPC paths. Confirmed existing spans were present but several boundaries lacked structured start/outcome/error logs.
- **17:40-17:46 UTC (approx.)** - Added bounded diagnostics to scheduling, proof resolution, registry mutations, event replay/preview, analysis coordination, hypothesis RPC handling, and snapshot-lease lifecycle. Updated observability and hypothesis-module documentation.
- **17:46 UTC (10.57 seconds)** - Ran `format.bat runtime`; all 212 runtime files were formatted, with diffs confined to the intended source files.
- **17:46 UTC (15.15 seconds)** - `build.bat runtime` completed successfully without running tests.
- **17:47-17:48 UTC (about 32 seconds)** - `build.bat project` completed successfully without running tests.
- **17:48-17:49 UTC (about 32 seconds)** - `build.bat rpc` compiled the modified RPC source and linked `recode_runtime_rpc.lib`; final backend executable linking failed because the existing `recode-backend.exe` was locked by a running backend process.
- **17:50-17:52 UTC (about 47 seconds)** - Added a structured outcome wrapper around the shared ProjectSession publication lane, then formatted the runtime sources and rebuilt the project target successfully.
- **17:53 UTC** - Reviewed the final changed-file set and ran `git diff --check`; no whitespace errors were reported.
- **17:55-17:57 UTC (about 90 seconds, estimated)** - Retried `build.bat rpc` into an isolated output directory so the active backend would not be overwritten. All targets, including `recode-backend.exe`, were produced. The command stopped with an access-in-use error on the optional post-build TTD runtime copy step; the fresh executable and both TTD DLLs are present in the isolated output. Source inspection confirmed the batch script had not yet reached its later publication step.
- **17:58 UTC** - Inspected the generated Ninja rule and output timestamps to distinguish compilation/linking from the failed post-build copy. Updated this report with the exact limitation; did not retry or stop the running backend.
- **17:59 UTC** - Performed final status/stat and whitespace review. Confirmed only the nine intended backend/docs files are modified by this task; the separately staged DFG-navigation task report is unrelated and was left untouched. No tests were run.

## Implementation Details

- [`../runtime/analysis/analysis_scheduler.cppm`](../runtime/analysis/analysis_scheduler.cppm): records the pinned input revision, analyzer dispatch/skips, task creation/execution failures, stale analyzer output, incomplete/budget-limited output, and aggregate run counts. Optional skipped-analyzer detail remains behind the `hypothesis=TRACE` level.
- [`../runtime/hypotheses/hypothesis_resolver.cppm`](../runtime/hypotheses/hypothesis_resolver.cppm): records request bounds, the pinned eligible view, read-set sizes, candidate partitions, candidate proof-closure outcomes, unresolved subjects, and partial/budget-exhausted resolution. TRACE item counts are capped at 128 partitions, 256 candidate attempts, and 64 unresolved-subject summaries; truncation is represented explicitly.
- [`../runtime/hypotheses/hypothesis_store.cppm`](../runtime/hypotheses/hypothesis_store.cppm): adds stable IDs and scope to proposition/recipe/support lifecycle records, idempotent retry outcomes, activation collision/withdrawal diagnostics, and producer-publication reconciliation metadata. Producer output detail is capped at 32 activation records. Serialized proposition payloads are not logged.
- [`../runtime/project/project_session.cppm`](../runtime/project/project_session.cppm): adds a parent publication span and structured start/success/failure logs around the shared atomic commit lane, including input counts, read/expected/committed revisions, correlation identity, error code, bounded diagnostic, and remediation. This also covers publication flows that do not pass through the analysis coordinator.
- [`../runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm): instruments durable hypothesis-event decoding and registry application with project/revision/event/schema/payload-size context, plus structured decode/validation failures. Preview staging reports per-family totals and caps TRACE detail at 128 events. Event payload bytes/content are never logged.
- [`../runtime/project/analysis/analysis_coordinator.cppm`](../runtime/project/analysis/analysis_coordinator.cppm): logs run/correlation identities and stage outcomes for history loading, pinned-snapshot validation, scheduler execution, read-set revalidation, authority selection, compatibility analysis, combined publication, and completion. Failure records include stage, revision, error code, bounded message, and remediation.
- [`../runtime/rpc/service/functions.cppm`](../runtime/rpc/service/functions.cppm): adds consistent TRACE-start/DEBUG-completion and WARN/ERROR-failure logs for all 11 hypothesis RPC handlers, including method, elapsed time, code/category, bounded diagnostic, and recovery guidance. It also records snapshot lease reuse, creation, resolution, expiration, capacity eviction, and cleanup. Request parameters and response payloads are not copied into logs.
- [`../docs/OBSERVABILITY.md`](../docs/OBSERVABILITY.md) and [`../runtime/hypotheses/README.md`](../runtime/hypotheses/README.md): document the backend component override, the major instrumented boundaries, and TRACE caps.

The primary opt-in setting for detailed hypothesis diagnostics is:

```powershell
$env:RECODE_LOG_LEVELS = 'hypothesis=TRACE,analysis=DEBUG'
```

## Problems and Resolutions

- An initial repository search targeted `runtime/rpc/service/function.cppm`; that filename does not exist. The actual source is `runtime/rpc/service/functions.cppm`, which was located and inspected.
- Two patch attempts did not match the current formatted source context (producer reconciliation and the RPC helper insertion). No partial edit was applied by either failed patch; the files were reread and changes were reapplied against the exact source.
- Several read-only PowerShell searches had quoting/target errors (a regex pipe was parsed as a shell pipe, and a directory was passed where a file was expected). Each took less than a second; the searches were corrected with `Select-String` and exact file paths.
- One execution-report patch attempt did not match because of Windows backslash escaping. It made no file change; the report was updated with a bounded PowerShell text replacement. The shell also did not support `Get-Date -AsUTC` (under a second); UTC timestamps were obtained through the available clock tool instead.
- `build.bat rpc` in the shared output printed `Access is denied` for the existing backend and Ninja failed to link with `LNK1168: cannot open recode-backend.exe for writing`; a running `recode-backend` process held that output. The RPC module object and static library had compiled. The wrapper returned exit code 0 despite Ninja's failure, so that invocation was not counted as a successful build.
- An isolated `build.bat rpc` invocation compiled and linked a fresh backend executable, then exited 1 while copying the optional TTD runtime beside it (`The process cannot access the file because it is being used by another process`). The fresh isolated backend executable, debugger worker, and TTD DLLs exist with current timestamps. The generated Ninja rule confirms the error happened in the executable's `POST_BUILD` copy command, after the linker step. The exact locked file was not established; the build wrapper therefore remains failed as a whole even though compile/link output is available. No process was stopped and no further build retry was made.

## Validation

- `.\format.bat runtime` - passed three times (10.57, 11.69, and 10.93 seconds); each pass formatted 212 runtime files.
- `.\build.bat runtime` - passed in 15.15 seconds; runtime hypothesis store, resolver, scheduler, and projection compiled and the runtime static library linked. No tests were run.
- `.\build.bat project` - passed three times (about 32, 18.25, and 17.45 seconds); analysis coordinator, ProjectSession publication wrapper, and project runtime static library compiled and linked. No tests were run.
- `.\build.bat rpc` in the shared output - modified `functions.cppm` compiled and `recode_runtime_rpc.lib` linked; the final executable link failed with `LNK1168` because the existing backend output was in use. The batch wrapper's exit code was misleading as described above.
- `$env:RECODE_BUILD_DIR = 'C:\RE\re\build\hypothesis-otel-validation'; .\build.bat rpc` - isolated RPC build reached the backend executable link and produced `recode-backend.exe` plus its worker. The command then failed in the optional post-build TTD DLL copy (the generated rule labels it "Copying the optional TTD runtime beside recode-backend"). The exact locked path is unknown. The executable and TTD DLL outputs are present. No tests were run.
- `git diff --check` - passed six times with no whitespace errors. Git printed line-ending conversion notices for edited LF files; these were not content or whitespace failures.
- No test command, CTest run, integration test, or frontend command was run, as explicitly requested.

## Performance and Process Reflection

- Total wall-clock time through final review was about **23 minutes 8 seconds** (17:35:53-17:59:01 UTC). Estimated active effort: **3 minutes** investigating boundaries and policy, **9 minutes** editing code and docs, **about 4 minutes 10 seconds** in build commands (runtime once, project three times, RPC shared-output attempt once, isolated RPC attempt once), **33 seconds** formatting, and **about 5 minutes** reviewing/reporting and resolving build-output diagnostics. Roughly **30 seconds** went to failed shell/patch retries; the isolated RPC compile took about **90 seconds**. These are estimates and review overlapped with command waits.
- Validation command counts: formatter three times (all pass); `build.bat runtime` once (pass); `build.bat project` three times (all pass); `build.bat rpc` twice (shared output: module/static library pass but executable link failed due a locked output; isolated output: executable link produced an output, but optional TTD post-build copy failed); `git diff --check` six times (all pass). Tests were intentionally run zero times.
- Runtime and project builds were focused on the modified layers. The RPC build was needed to compile the changed handlers and then verify the executable target; the shared build output was locked, so one isolated output was used without stopping the user's backend. No full-project/all-target build or tests were run. The isolated RPC command did more compile work than the changed source alone, but it was the narrowest existing wrapper that exercised the RPC executable target.
- No worktree conflicts, parallel edits, or duplicated work occurred. The three project builds followed successive edits to the ProjectSession publication wrapper, so each compile checked a distinct source state; no unchanged state was rebuilt deliberately. The formatter scanned all 212 runtime files but only intended modified files appear in the final status.
- Similar work would be faster if the RPC build script offered a compile-only/static-library mode that did not relink an executable already running in the shared development session.

## Final Outcome

- Detailed backend-only hypothesis instrumentation is in place across scheduling, resolution, registry state, the shared publication commit lane, projection replay/preview, analysis coordination, RPC handlers, and snapshot lease management. TRACE detail is opt-in and bounded; normal operation avoids per-candidate/event detail. Logs retain stable identities and diagnostic context without recording full payloads or RPC bodies.
- Runtime and project compilation passed. The changed RPC module and static library compiled, and the isolated backend executable link produced a fresh executable. However, `build.bat rpc` did not finish successfully: the shared-output attempt failed at executable linking due to a locked destination; the isolated attempt failed afterward during the optional TTD runtime copy. No tests were run per instruction.
- Remaining validation limitation: a successful end-to-end `build.bat rpc` wrapper completion is not established. Once the file involved in the TTD post-build copy is no longer locked, the isolated wrapper can be rerun; the active backend was deliberately left untouched. No frontend files were changed.
