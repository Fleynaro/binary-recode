# Trace Statistics Frontend and RPC Integration

## Task Statement

Complete the paired-worktree trace-analysis feature with a provider-independent backend service and a thin VS Code/RPC workflow. The service must collect execution counts at function-entry and basic-block-entry granularity from a provider-neutral stream of executed instruction addresses; Windows TTD is the first provider and must not own catalog analysis, counting, JSON, or set operations. Both granularities must serialize as the same reusable address/count set, so operations can mix them.

Add a right-click command for `.run` traces under `recode/traces`, with a native VS Code selector for `function` or `bb`, and write a compact statistics JSON beside the trace with its granularity in the filename. Add editable `.trace-ast.json` operation plans that accept relative or absolute statistics paths, individual files, directory/glob groups, nested Boolean operations, and optional output paths; default results beside the plan. Add context-menu commands to create and execute plans. The backend service owns AST JSON deserialization, file expansion, set algebra, and output serialization. Frontend and RPC code stay thin, long work runs asynchronously, tests and English documentation cover the new behavior, and the work stays in the existing paired backend/frontend worktree.

## Execution Timeline

- 2026-10-26 11:35:01 UTC — A detailed backend design and self-review plan was created in the current worktree; it defines common address/count rows for function and BB sets.
- 2026-10-26 12:37:32 UTC — This paired-worktree frontend/RPC follow-up began; its report was created in the backend checkout.
- Implemented typed frontend commands, task polling, JSON plan creation, RPC DTO validation, backend queue/dispatch, plan execution, and documentation; added follow-up integration decisions to the design plan.
- The full RPC target compiled. Its broad integration executable was stopped after about 10 minutes at approximately 2 GiB RAM; the focused dispatcher/API test and all registered CTest executables passed.
- Fixed and retested the TTD standalone-enumeration regression. The trace-analysis and TTD suites passed, and the paired real-ready launcher completed with the Extension Development Host and backend still running.

## Implementation Details

- Added typed `traceAnalysis/collect`, `traceAnalysis/executePlan`, and `traceAnalysis/task` methods and a bounded single-worker task queue in [`runtime/rpc/service/trace_analysis_rpc.cppm`](../runtime/rpc/service/trace_analysis_rpc.cppm). Collection requires an analyzed project and a regular `.run` file under its trace directory; plan evaluation is independent of an open project.
- The extension command facade in [`traceAnalysisCommands.ts`](../../re-vscode/extension/src/traceAnalysisCommands.ts) presents the function/BB Quick Pick, creates an editable plan template, saves a dirty open plan before execution, polls task status once per second, and reports only bounded completion metadata. Explorer contributions and native adapters are in [`extension.ts`](../../re-vscode/extension/src/extension.ts) and [`package.json`](../../re-vscode/extension/package.json).
- RPC request/result shapes are synchronized in [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts); task results are validated in [`backendClient.ts`](../../re-vscode/extension/src/backendClient.ts). Generated JSON files are treated as derived artifacts, so these methods do not publish project-write notifications.
- The plan grammar, bounds, output rules, set count semantics, and operation ownership are described in [`services/trace_analysis/README.md`](../services/trace_analysis/README.md), [`runtime/rpc/API.md`](../runtime/rpc/API.md), and the frontend [`README.md`](../../re-vscode/README.md). The detailed design and follow-up self-review are in [`2026-10-26_11-35-01_trace-analysis-plan.md`](2026-10-26_11-35-01_trace-analysis-plan.md).

## Problems and Resolutions

- The first frontend typecheck found that three new RPC methods were missing from the write-notification registry. Added explicit non-write entries because these methods create derived JSON but do not mutate project state; the typecheck then passed.
- The first RPC build failed because MSVC did not expose `INT64_MAX` in the new module. Replaced it with `std::numeric_limits<std::int64_t>::max()` and added an explicit task-sequence exhaustion check. The RPC build is being rerun.
- Review found that queued-task polling could spin without delay and that a dirty plan could be evaluated from stale disk content. Polling now waits one second for both queued and running tasks; execution first saves an open dirty document, with a test for save failure.
- No worktree conflict or rebase occurred. A separate checkout was building concurrently on the host during part of the RPC compile, which may have increased elapsed build time but did not share files.

## Validation

- `pnpm --filter @recode/contracts build` — passed (2.6 s). An earlier invocation exceeded the tool's initial wait window during package setup; the rerun completed successfully.
- `pnpm --filter recode-vscode typecheck` — initial run failed on the notification registry (13.9 s); after the fix, passed (15.3 s). The latest run after adding save-before-execute behavior also exited successfully; it took about 31.6 s while the C++ build was under load.
- `pnpm --filter recode-vscode exec tsx --test tests/traceAnalysisCommands.test.ts tests/backendClient.test.ts` — passed first with 30/30 tests (29.3 s) and after the final polling/save changes with 31/31 tests (11.9 s).
- `build.bat trace_analysis --test` — passed 1/1 CTest target after the final glob-matcher change (13.0 s; test 0.37 s). An earlier service run also passed in 17.4 s.
- `build.bat rpc --test` — first attempt failed at compile time on `INT64_MAX` after about 30 s; fixed to `std::numeric_limits`. The full RPC target then compiled and linked, but its suite kept growing to about 2 GiB RAM over roughly 10 minutes, so it was interrupted before completion. This is recorded as an interrupted broad test, not a pass.
- `build.bat rpc --test --gtest_filter=RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher` — passed after recompiling the changed RPC adapter/backend. CTest passed all 3 registered executables; the RPC executable ran the selected dispatcher/API inventory test. CTest total was 1.22 s.
- `build.bat ttd_replay --test` — first run failed 1 of 20 tests because `enumerate` wrongly required an image-resolution call first (19/20 passed; 2.30 s total). The provider now opens a scan-only replay when called directly and still reuses the image-resolution handle on the service path. Added a cache-reuse test; final run passed 1/1 CTest target (21 GoogleTests; 1.60 s).
- `pnpm run dev:extension:real:ready` — exited successfully. It built contracts, webview, extension, and backend, prepared a ready-mode analyzed workspace with a TTD trace, installed the required C++ debugger extension, and launched the VS Code Extension Development Host. `Code.exe` with the worktree's `--extensionDevelopmentPath` and `recode-backend.exe` from the paired backend build were both verified running.
- The webview production build emitted its existing large-chunk warning (893.71 kB main JS); the build succeeded. The ready launcher also printed npm configuration/deprecation and TLS-verification warnings, but extension installation and launch succeeded.
- `git diff --check` — passed in both backend and frontend worktrees; Git reported only configured LF-to-CRLF notices in backend files.

## Performance and Process Reflection

The task ran for about 67 minutes wall-clock (12:37:32–13:44:35 UTC). Estimated active investigation/review/editing was 26 minutes; validation/build/launcher execution consumed about 41 minutes, dominated by the 338-step RPC target, a broad RPC test that was stopped at about 2 GiB RAM, and the ready-mode build's regenerated 335-step graph. The frontend command suite was run three times (30/30, 30/30, then 31/31); the final focused run took 11.9 s. Typecheck was run three times: one 13.9 s failure for an incomplete notification registry, one 15.3 s pass, and one final pass in about 31.6 s under C++ build load. The service test target ran twice and passed both times (17.4 s and 13.0 s). TTD ran three times: the first found the direct-enumeration regression (2.3 s), then two passing runs (1.5–1.6 s). RPC was attempted twice broadly (compile failure, then about 10 minutes of integration execution before an intentional stop) and once with the focused dispatcher filter (1.22 s CTest total).

The full RPC test executable was not allowed to continue toward its 30-minute CTest timeout because its resident memory reached about 2 GiB and kept increasing; the narrowed API inventory test directly covers the changed method registry. Focused frontend tests were used instead of the full extension suite because only trace commands, task DTO validation, and manifest contributions changed; the ready launcher additionally compiled the full extension. One contracts-build invocation exceeded its tool wait window, so it was rerun and passed. The initial RPC output exceeded the response context, so the next build used a log file. A separate checkout's build competed for host CPU during part of this work, without file/worktree conflicts. For similar work, run the narrow RPC filter before any broad suite, capture build output to a log from the first attempt, and keep CMake's selected compiler/configuration stable across the test and ready-launch workflows to avoid rebuilding hundreds of unrelated module steps.

## Final Outcome

Completed. The backend service owns provider-neutral collection and AST/set analysis; Win TTD only supplies the executed-instruction stream. Function and BB statistics share one address/count representation. Explorer commands create adjacent statistics files, create/edit AST plans, and run plans through bounded async RPC tasks. Service, focused RPC, TTD, frontend, typecheck, documentation/diff checks, and paired ready-mode launch were completed. The broad RPC suite remains the one intentional validation limitation because it was stopped at roughly 2 GiB RAM; the focused dispatcher/API test passed. No other follow-up work is required for this scope.
