# Execution Report: Isolated Snapshots of Edited Functions

## Task Statement

Fix function snapshot tests so they invoke the function produced by ReCode's **Edit function** operation directly from its generated header and editable `.cpp`. The tests must run in a standalone process, testing only the edited function and not the original executable function or an installed hook. Diagnose and fix the failure to create snapshots from the default trace `recode/traces/test_analyzers_integration.run` when the user starts `dev:extension:real:ready` with `services/analyzers/tests/data/test_analyzers_integration.exe`. Add tests and verify the workflow end to end.

The user attached a screenshot of `FUN_140001000_snapshot_tests.cppm`. It included `functions/FUN_140001000/FUN_140001000.h` and called `run_all_snapshots<&filler_engine_a>`, but also passed `TargetAddress::main_executable(0x1000ULL)`. The user clarified that only the edited function from the `.cpp` is under test, outside the original process.

The work was required in a separate paired worktree. The user also required a Markdown plan, review of that plan, and implementation only after the review.

## Execution Timeline

- 2026-10-04 10:01:13 UTC: Started in the paired backend/frontend worktree and created this report and the implementation plan before product changes.
- 10:03-10:09 UTC, approximate: Inspected the generated adapter and SDK, then launched `pnpm dev:extension:real:ready`. Confirmed that `run_all_snapshots<&filler_engine_a>` already selected the editable function pointer, while the extra `TargetAddress` was used as snapshot-header identity metadata. Reproduced the first backend error: the function metadata endpoint recovered a prototype, but snapshot extraction rejected an empty analyzed signature.
- Before implementation: Reviewed the plan in [the plan file](2026-10-04_10-01-13_snapshot-edited-function-replay-plan.md). The review covered the direct function pointer contract, TTD trace behavior, focused regressions, standalone compilation, and final repository validation.
- Frontend implementation: Replaced the generated adapter's runtime-address identity with `SnapshotFunctionIdentity{module, relative_entry}`; retained the canonical header include and direct function pointer. Added safe migration for only the exact previous generated adapter and tests for generated source, migration, standalone build, and runtime behavior.
- Backend diagnosis, approximate 10:15-11:40 UTC: Repeated live ready-mode RPCs exposed and fixed a series of distinct issues: shared prototype fallback, carrying that signature into the extraction target, defaulting a missing x64 calling convention, mapping display architecture `x86-64` to Sleigh `x86:LE:64:default`, accepting the real `POPCOUNT` parity helper, and normalizing direct `ram` varnodes plus the canonical x64 RET stack load.
- Final ready trace diagnosis: Snapshot extraction still failed to read global RVA `0x302c`, even though the debug-session process-memory endpoint read all four bytes at the same sequence/step. The installed TTD header explains why: callback `IThreadView` is guaranteed to use `ThreadLocal` and may omit memory observed by another thread. Added a dedicated cursor positioned at the callback thread/position and `GloballyConservative` reads.
- Hermeticity regression follow-up: Once process-wide reads allowed extraction to continue, the synthetic concurrent-writer test exposed an audit gap during a blocking helper. Added a trace-position interval check to flag cross-thread writes that overlap captured objects while an invocation is active, and updated the test to assert that precise rejection reason.
- Focused validation: `cmd /c build.bat ttd_analysis --test` passed, as did debugger formatting, backend RPC compilation, and the frontend tests/typecheck/lint subset.
- Final real workflow, about 11:49 UTC: Rebuilt/launched the ready extension host with the updated backend. `traceTestSnapshot/create` created one JSON snapshot for `filler_engine_a` from the requested trace.
- Standalone validation, about 11:50 UTC: Used the frontend's compiled Edit Function transformation and adapter renderer to materialize the editable source and generated test module in the ready project. The generated CMake workflow compiled the real editable `.cpp` plus snapshot adapter and passed CTest.
- 11:51 UTC, approximate: Started the required full `cmd /c build.bat all --test` after stopping the ready-mode backend so the linker could replace its executable.
- 11:58:57 UTC: Full native build and CTest completed successfully: all 58 registered tests passed; total CTest time was 406.38 seconds.

## Implementation Details

- Frontend adapter generation is in [runtimePatchSnapshot.ts](../../re-vscode/extension/src/runtimePatchSnapshot.ts). It includes the canonical header, invokes `run_all_snapshots<&filler_engine_a>` directly, and passes only a `SnapshotFunctionIdentity` for JSON identity verification.
- Frontend command orchestration and safe old-adapter migration are in [functionSnapshotCommands.ts](../../re-vscode/extension/src/functionSnapshotCommands.ts). The tests assert the direct function pointer and ensure the old `TargetAddress::main_executable` identity is absent.
- Standalone test-project setup and the direct-function compilation contract are covered in [runtimePatchProjectBuild.test.ts](../../re-vscode/extension/tests/runtimePatchProjectBuild.test.ts). The test executable compiles editable sources but does not link the DLL entry point or initialize hooks.
- SDK identity validation is in [snapshot_test_context.cppm](../sdk/patch/snapshot_test_context.cppm) and [snapshot_test_runtime.cppm](../sdk/patch/snapshot_test_runtime.cppm). The new identity stores module basename and RVA, and only validates snapshot metadata; it does not load or resolve the original executable.
- Consistent analyzed/decompiler signature fallback is in [backend_service.cppm](../runtime/rpc/backend_service.cppm).
- Real trace p-code normalization and the `POPCOUNT` acceptance are in [trace_test_snapshot_proof.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm). Normalization is restricted to direct image-global `ram` copies and the canonical return-address stack load; unknown or pointer-indirect RAM accesses remain unsupported.
- Process-wide callback-boundary reads and invocation capture are in [trace_test_snapshot_model.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm). A separate cursor uses `GloballyConservative` at the exact thread/position while the main cursor retains ordered replay ownership.
- Cross-thread mutation auditing is in [trace_test_snapshot_replay.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm). It compares memory-watchpoint event positions with captured invocation intervals and rejects overlapping writes from another thread.
- The extraction regression in [trace_test_snapshot_extraction_tests.cppm](../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm) models real Sleigh operand forms, global entry/output bytes, and a concurrent global writer.
- Runtime snapshot validation used the default analyzer fixture trace. The resulting JSON had no arguments, global entry bytes `[0,0,0,0]`, output bytes `[17,0,0,0]`, module `test_analyzers_integration.exe`, and RVA `4096`. The standalone adapter compiled the edited `build/FUN_140001000.cpp` and compared its actual result against those bytes.

## Problems and Resolutions

- **Prototype mismatch:** Metadata recovered a function prototype through decompilation, while snapshot setup required `FunctionSnapshot.signature`. Both now use a shared effective-signature helper, and the resolved signature is carried into the extraction target.
- **ABI and language metadata mismatch:** The source signature may omit its convention and the ready project advertises `x86-64` while Sleigh uses a language identifier. Snapshot target construction fills `windows-x64` when needed and maps the architecture to `x86:LE:64:default`, while retaining the existing prototype fingerprint.
- **Real trace p-code differs from simplified fixtures:** The compiler-generated trace includes `POPCOUNT`, direct `COPY ram[...]` global accesses, selector operands, and a RET return-address load. Added bounded normalization and regression coverage for those exact shapes.
- **Thread-local TTD memory omission:** `IThreadView.QueryMemoryBuffer` returned zero bytes for a global value that process memory could read at the same trace position. TTD API documentation states that callback views use `ThreadLocal`. Snapshot reads now use a second cursor and `GloballyConservative` policy.
- **Concurrent-write audit surfaced after the memory fix:** The first run with the new cursor made the previously under-read mock/global view consistent, which changed the test from a read mismatch to an accepted snapshot. A second focused run showed that callback-stack matching alone could miss a writer running while the target was blocked. Memory-watchpoint events now use their global trace position and the recorded invocation interval; the regression passes and rejects the snapshot as non-hermetic.
- **Initial focused test failures:** After the cursor change, expected aggregate snapshot counts changed from 14/5 to 15/4 and the concurrent case was accepted. After adding position-based auditing, counts/status matched but the diagnostic assertion still expected the former mock-view mismatch text. Updated the test to require the new concurrent-writer diagnostic. The final focused suite passes.
- **Wrong build working directory:** One build command was initially launched from a nonexistent `NEW` folder and failed before starting. Located the root `build.bat` and reran from the backend worktree root.
- **Tidy coverage limit:** `tidy.bat debugger --check` exited successfully but clang-tidy processed zero files because the wrapper skipped 35 MSVC module consumers it cannot parse with `.ifc` files. The focused and full MSVC builds compile those modules.
- **Frontend command-line setup limitation:** `tsx` is not installed as a standalone executable, and direct Node TypeScript import treated the package as CommonJS. Used the already-built extension JavaScript helpers to create the editable source and adapter in the disposable ready project; no repository artifacts were added by this workaround.

## Validation

### Passed

- `pnpm --filter recode-vscode test`: 134/134 passed on the final run; 61.87 seconds. A prior run in this task also passed 134/134 in 49.15 seconds.
- `pnpm --filter recode-vscode typecheck`: passed.
- `pnpm exec eslint extension/src/functionSnapshotCommands.ts extension/src/runtimePatchSnapshot.ts extension/tests/functionSnapshotCommands.test.ts extension/tests/runtimePatchSnapshot.test.ts extension/tests/runtimePatchProjectBuild.test.ts`: passed.
- `pnpm typecheck`: passed earlier in the task.
- Targeted Prettier check on the five modified TypeScript files: passed. The repository-wide Prettier check reported 24 pre-existing unformatted files outside this change.
- `cmd /c format.bat debugger`: passed; ran three times during the final cursor/audit iterations, last run about 2.8 seconds.
- `cmd /c build.bat ttd_analysis --test`: final run passed in about 16.6 seconds; CTest passed `ttd_recorder_tests` (0.60 seconds) and `win_ttd_analysis_tests` (1.46 seconds). It ran six times: 23.52 seconds (pass after POPCOUNT), 22.63 seconds (failed on an over-broad selector normalization), about 40 seconds (pass after narrowing normalization), about 34.5 seconds (new process-wide cursor exposed changed concurrent-write expectations), about 26 seconds (only the old diagnostic text assertion failed), and 16.6 seconds (final pass after position-based audit and assertion update). CTest durations for the two failures were respectively about 1.75/1.72 seconds and 0.64/1.69 seconds for recorder/analysis.
- `cmd /c tidy.bat debugger --check`: exit 0 in 7.6 seconds; coverage limitation above.
- `cmd /c build.bat rpc`: passed three times while backend/proof changes were integrated; the final backend build took about 39.6 seconds and linked the updated backend.
- `cmd /c build.bat all --test`: passed; built the full native project and all 58/58 registered tests passed. CTest reported 406.38 seconds total; the complete command took about seven minutes from start to finish.
- `pnpm dev:extension:real:ready`: final run passed in about 38.9 seconds and opened an analyzed project for the requested executable and default trace.
- `traceTestSnapshot/create` for `function-5368713216` on `test_analyzers_integration.run`: succeeded in under one second; scanned one invocation, created one snapshot, and reported zero unsupported invocations or target failures.
- `cmake --workflow --preset recode-runtime-patch-tests` in the ready project's `recode/build`: passed in 22.8 seconds. It compiled `FUN_140001000.cpp` and `FUN_140001000_snapshot_tests.cppm`; `ReCodePatchSnapshotTests` passed in 0.09 seconds. This exercised the real generated global `data_reference` through the isolated arena-backed SDK runtime.
- `git diff --check` passed in both worktrees; only intended frontend/backend source, tests, SDK docs, and task report/plan files were modified.

### Failed or still running

- Earlier `pnpm lint` failed on unrelated baseline Webview errors; focused ESLint on all modified TypeScript files passed.
- Earlier root `pnpm test:unit` had 238/240 passing, with two unrelated Webview SSA tests failing.
- The first post-cursor `ttd_analysis` run failed the old concurrent-writer expectations; a follow-up failed only the outdated diagnostic string. Both were resolved and the final focused suite passed.
- One `pnpm exec tsx --version` attempt failed because `tsx` is not a standalone dependency. The compiled frontend helper workaround succeeded.
- No relevant focused or final native validations fail. The earlier broad frontend lint/unit commands still expose unrelated baseline Webview issues documented above.

## Performance and Process Reflection

- Start: 2026-10-04 10:01:13 UTC. Completion: 2026-10-04 11:58:57 UTC. Total wall-clock duration: 1 hour 57 minutes 44 seconds. Most time went to investigating the real trace representation and repeatedly rebuilding/launching ready-mode projects; frontend edits and the isolated test harness were comparatively small.
- Investigation and environment setup took an estimated 60-70 minutes, primarily to reproduce the ready workflow, inspect real TTD trace boundaries and p-code, and read the installed TTD API contract. Implementation/editing took an estimated 20-25 minutes. Focused TTD build/test commands consumed about 2.7 minutes cumulatively; three RPC builds about 1.75 minutes; frontend tests 111 seconds; the standalone CMake workflow 22.8 seconds; and the final full build/test about seven minutes, including 406.38 seconds in CTest. These categories overlap slightly with hands-on inspection while commands ran.
- Validation durations and run counts: frontend tests ran twice (49.15 seconds and 61.87 seconds); focused TTD analysis tests ran six times, including the documented failures and final 16.6-second pass; `format.bat debugger` ran at least five times across initial and final iterations (the final three took about 2.4-3.0 seconds, with the last at 2.8 seconds); `build.bat rpc` ran three times, with the final run about 39.6 seconds; `tidy.bat debugger --check` ran once (7.6 seconds); ready launch ran several times, including the final 38.9-second launch; actual snapshot RPC took under one second; standalone CMake workflow took 22.8 seconds; final CTest ran 58 tests once and passed all 58 in 406.38 seconds.
- Focused TTD tests were used after p-code/cursor changes for fast feedback. The required full build/test was reserved for the final milestone rather than repeated during implementation. The standalone CMake workflow was run once against the actual generated source and JSON snapshot.
- One wrong working-directory attempt failed before launching a command. Node TypeScript import setup took a short retry before switching to compiled frontend helpers. The TTD concurrency test needed two adjustment iterations after the memory-policy fix; these exposed a real audit gap rather than wasted repeat runs.
- No agents or parallel worktrees were used; the required paired worktree came from `scripts/create_agent_worktree.bat`. No merge/rebase or shared-build conflicts occurred. The real ready backend was stopped before the full repository build to avoid locking its executable.
- A similar investigation would be faster with a checked-in ready-trace snapshot integration command that calls the normal extension `createTests` flow, plus a focused TTD diagnostic for active cursor policy and callback positions.

## Final Outcome

- The adapter calls the edited function directly by function pointer and uses module/RVA only to validate stored snapshot identity.
- Snapshot extraction now handles the user's ready trace, including global reads that the callback's thread-local view previously omitted.
- A standalone test executable compiled and passed against the edited source and generated snapshot. Cross-thread mutation remains fail-closed.
- The full native build/test passed all 58 registered tests. The actual ready-mode snapshot was compiled into and passed by the standalone test executable.
