# Trace Recorder Follow-up

## Task Statement

Resolve five reported Trace Recorder issues in the existing paired backend and VS Code worktrees:

1. Fix the malformed `traceRecorder/processes` response shown when the user chooses **Choose process...** in **Attach to Process** mode.
2. Rename the blue completed-trace action from **Open Trace** to **Start Trace**, because it starts the selected trace.
3. Add an Output checkbox that controls whether capture also generates a `.out` file, and implement the option in the backend.
4. Make **Delete** remove both the generated `.run` file and its companion `.out` file when present; deletion must succeed when `.out` is absent.
5. Include the generated timestamp in the output-path preview when **Timestamp** naming is selected.

The user reports that recording itself now works. The first attached screenshot shows **Attach to Process** selected, the **Choose process...** action, and the banner `Malformed response for traceRecorder/processes: required fields are missing`; it also shows a completed `hello.run` capture with **Open Trace** and **Delete** actions, and an Output section with no `.out` option. The second screenshot shows the Output naming selector set to **Timestamp** while the preview remains `.../traces/hello.run`, without a date/time component.

Expected outcome: process selection works with the actual backend response; the action label accurately describes its behavior; `.out` generation is user-selectable and honored by the backend; deleting a capture removes its `.run` and optional `.out`; and timestamp naming previews the actual timestamped output path.

## Execution Timeline

- 2026-10-02 10:39:45 UTC — Started follow-up investigation in the existing paired task worktrees; recorded the five user-reported issues and screenshot evidence.
- 2026-10-02 10:54 UTC (approx.) — Traced the malformed process list to Windows PID 0 (System Idle Process), which violates the attach contract's positive-PID invariant. Confirmed TTD creates a `.out` diagnostic sidecar and does not expose a documented switch to disable it.
- 2026-10-02 11:05 UTC — Implemented the backend process filter, sidecar retention/cleanup request, output-name reservation, and focused C++ regression coverage. Added provider metadata so the option appears only for providers that declare a companion log.
- 2026-10-02 11:14 UTC (approx.) — Connected the `.out` option through the shared TypeScript/RPC contracts, updated the result action label and timestamp preview, and made trace deletion remove its optional sidecar. Added focused frontend tests and registered the deletion test in the extension test script.
- 2026-10-02 11:16–11:20 UTC — Focused WinTTD, RPC, Webview, and extension checks passed after correcting one TypeScript test fixture and one assertion that intentionally matched two copies of the preview path.
- 2026-10-02 11:20–11:29 UTC — Ran the full C++ `all --test` workflow. Its 56 registered CTest tasks finished with 55 passing; one unrelated RPC method-metadata consistency assertion failed.
- 2026-10-02 11:32 UTC — Reviewed both worktree diffs, recorded final validation limitations, and completed this report.

## Implementation Details

- [`services/debugger/win_ttd/recorder/win_ttd.cppm`](../services/debugger/win_ttd/recorder/win_ttd.cppm) now excludes PID 0 from process discovery, preventing one non-attachable Windows pseudo-process from invalidating the typed RPC result. It declares `.out` as the provider companion extension, removes generated sidecars by default after capture, preserves them when requested, and applies the same policy to child traces.
- [`core/domain/trace_recording.cppm`](../core/domain/trace_recording.cppm), [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), and [`runtime/rpc/trace_recording.cppm`](../runtime/rpc/trace_recording.cppm) carry provider metadata and the `keepDiagnosticLog` option across the backend boundary. The coordinator reserves both `.run` and declared sidecar names so captures cannot silently collide with an existing companion file.
- [`runtime/rpc/API.md`](../runtime/rpc/API.md), [`services/debugger/win_ttd/recorder/README.md`](../services/debugger/win_ttd/recorder/README.md), and [`services/debugger/win_ttd/recorder/GHIDRA_PORT.md`](../services/debugger/win_ttd/recorder/GHIDRA_PORT.md) document the RPC contract and TTD sidecar behavior.
- [`contracts/src/index.ts`](../re-vscode/contracts/src/index.ts), [`extension/src/backendClient.ts`](../re-vscode/extension/src/backendClient.ts), and [`webview/src/lib/rpcClient.ts`](../re-vscode/webview/src/lib/rpcClient.ts) synchronize shared provider/request DTOs and runtime validation.
- [`webview/src/components/TraceRecorder.tsx`](../re-vscode/webview/src/components/TraceRecorder.tsx) sends the sidecar-retention choice, shows the provider-specific checkbox, displays a UTC timestamp suffix when Timestamp naming is selected, and labels the completed-trace action **Start Trace**.
- [`extension/src/traceRecorderFiles.ts`](../re-vscode/extension/src/traceRecorderFiles.ts) removes the `.out` companion when present before deleting `.run`, while tolerating a missing sidecar. [`extension/src/traceRecorderPanel.ts`](../re-vscode/extension/src/traceRecorderPanel.ts) invokes it after workspace and regular-file validation.
- Regression coverage was added to [`runtime/rpc/tests/trace_recording_tests.cppm`](../runtime/rpc/tests/trace_recording_tests.cppm), [`services/debugger/win_ttd/recorder/tests/win_ttd_tests.cppm`](../services/debugger/win_ttd/recorder/tests/win_ttd_tests.cppm), [`webview/tests/traceRecorder.test.tsx`](../re-vscode/webview/tests/traceRecorder.test.tsx), and [`extension/tests/traceRecorderFiles.test.ts`](../re-vscode/extension/tests/traceRecorderFiles.test.ts).

## Problems and Resolutions

- `traceRecorder/processes` failed schema validation because Windows includes PID 0, which is not a valid attach target. The backend now filters it before serialization; regression coverage checks the predicate and native inventory contract.
- TTD creates its own `.out` log and its documented CLI has no suppression switch. The option therefore governs whether ReCode retains the generated sidecar after capture. The unchecked path removes it, while the checked path keeps it for troubleshooting; this behavior is described in the Output control and module documentation.
- An initial targeted Prettier check failed on seven touched TypeScript files because applying default formatting would rewrite large pre-existing sections. Those broad rewrites were reverted and the focused edits reapplied without unrelated churn.
- The first Webview type check found two test request fixtures missing the newly required typed `keepDiagnosticLog` field. After adding it to the request fixture, the Webview check passed.
- The first timestamp preview assertion expected one match, but the UI displays the same projected path in both the timeline and Output preview. The assertion now checks both occurrences; the focused Webview suite passes.
- The full C++ suite reported one failure in `RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher`: the current method metadata list has 61 entries while the dispatcher test's set has 54. [`runtime/rpc/tests/rpc_tests.cppm`](../runtime/rpc/tests/rpc_tests.cppm) was not changed, and this task adds no RPC method. The task-specific trace recorder coordinator tests and all other registered CTest tasks passed; the unrelated registry mismatch remains unresolved.

## Validation

- `cmd /c build.bat trace_recorder --test` — passed once in 14.62 s; `ttd_recorder_tests` passed (1 CTest executable, including PID inventory and sidecar cleanup coverage).
- `cmd /c build.bat rpc --test --gtest_filter=TraceRecordingCoordinator.*` — passed once in 45.84 s; all 8 selected coordinator tests passed. The RPC mode rebuilt a broad dependency graph (401 build steps) before running the focused test executable.
- `cmd /c build.bat all --test` — full build succeeded; CTest ran 56 registered tasks over 372.76 s. 55 tasks passed and `recode_runtime_rpc_tests` failed one of its 86 GoogleTests (`83 passed`, `2 skipped`, `1 failed`) on the unrelated registry-count mismatch above. The failure output is available in [`build/Testing/Temporary/LastTest.log`](../build/Testing/Temporary/LastTest.log).
- Formatting passed twice for `cmd /c format.bat core`, `rpc`, and `debugger`. The final pass took 4.62 s, 4.58 s, and 1.47 s respectively; each mode reported success (144, 81, and 27 files scanned). The `debugger` mode covers the recorder source.
- `cmd /c tidy.bat core --check`, `rpc --check`, and `debugger --check` exited successfully in 3.81 s, 3.95 s, and 0.65 s. clang-tidy skipped MSVC module consumers because it cannot parse the `.ifc` files in this workflow: 0 files were processed in `core`, 1 in `rpc`, and 0 in `debugger`. Thus these wrapper runs provide limited static-analysis coverage for changed modules.
- `pnpm --filter @recode/contracts build` passed in 2.77 s. `pnpm --filter recode-vscode typecheck` passed once in 3.70 s. `pnpm --filter @recode/webview typecheck` failed on the first run (7.36 s) due to the missing test fixture field above, then passed (4.41 s).
- `pnpm --filter @recode/webview exec vitest run tests/rpcClient.test.ts tests/traceRecorder.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` ran twice: first in 17.26 s with 19/20 tests passing because the new assertion matched two intended preview elements; the corrected run passed all 20 tests in 4.27 s.
- `pnpm --filter recode-vscode exec tsx --test tests/traceRecorderFiles.test.ts` passed both deletion tests in 1.10 s. `pnpm --filter recode-vscode test` then passed all 76 extension tests in 8.69 s, including the new deletion tests.
- Focused `pnpm exec eslint ...` over the changed TypeScript files passed in 34.77 s. The initial targeted `pnpm exec prettier --check` command failed in 2.88 s due to pre-existing formatting differences across seven files; broad formatting output was reverted rather than retained.
- `git diff --check` passed in both worktrees. Git emitted line-ending normalization warnings for backend files; there were no whitespace errors. No real TTD capture smoke test was run from this worktree.

## Performance and Process Reflection

Total wall-clock duration was approximately 52 minutes 27 seconds, measured from the report creation timestamp to the final review at 11:32 UTC. Investigation (including tracing process DTO validation and checking TTD sidecar behavior) took about 14 minutes; implementation and review took about 27 minutes; builds, tests, lint, format, and tidy commands consumed about 9 minutes of measured command time, including the 6 minute 13 second full CTest run. The remaining time was spent updating the execution report and waiting for long RPC integration work.

The C++ focused modes were useful for fast feedback, but the `rpc` mode rebuilt 401 dependency steps and took 45.84 seconds; a narrower build target for the coordinator tests would reduce that cost. The final full-project check was appropriate for the cross-module RPC change but exposed an existing suite failure after 372.76 seconds. clang-tidy wrappers exited cleanly but skipped changed module consumers due to the MSVC `.ifc` limitation. The failed Prettier check and first two targeted validation failures each received one corrective pass; broad formatting churn was discarded. No parallel agents, rebases, worktree conflicts, blocked files, or duplicated implementation occurred. For a similar task, preserve focused edits on baseline-formatted TSX files, ensure request test fixtures include new typed fields before type checking, and isolate full-project tests after task-focused passes.

## Final Outcome

All five requested issues are implemented in the paired worktrees. Process discovery omits PID zero; **Open Trace** now reads **Start Trace**; the Output checkbox controls `.out` retention; Delete removes `.run` and an optional `.out`; and Timestamp mode shows its date/time in the preview. The `.out` file is produced by TTD while capture runs because its documented CLI has no suppression switch; unchecked requests remove it after TTD exits.

Focused builds, tests, frontend checks, and lint passed. The full C++ build succeeded and 55/56 CTest tasks passed; one unrelated RPC metadata/dispatcher count assertion remains. Static analysis did not process the changed C++ modules due to the clang-tidy/MSVC `.ifc` limitation, and a live TTD capture was not repeated. No follow-up code changes are required for the five reported issues; the RPC registry mismatch should be handled separately.
