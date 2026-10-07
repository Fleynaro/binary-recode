# Function Snapshot Failures: Integer Address and Callback Mask

## Task Statement

Investigate and fix the missing snapshots reported for two functions edited in ReCode: `FUN_140001A80` (operation `op_8fd9656e-34ee-4532-9652-43e4db066e5d`) and `callback_mask` (operation `op_379300e3-15dc-4c84-b7c5-755db30d2ece`). Add focused regression tests and validate the affected implementation in the existing isolated backend/frontend worktree pair. The user attached a screenshot showing `FUN_140001A80(int8 param_1, int4 param_2)` mutating a 32-bit value at `param_1 + 0x18`, together with a breakpoint and runtime hook registration. The second screenshot shows `callback_mask(uint4 param_1)` returning `(param_1 ^ 0xffa5a5a5) & 0xffffff`. Snapshots must replay the edited source function in the standalone test project rather than call the original executable implementation. A prior user instruction excludes creating or running E2E tests; this task requests focused tests.

## Execution Timeline

- 2026-10-04 17:52:49 UTC — Began in the existing `ttd-snapshot-tests` backend/frontend worktree pair. The backend tree had no source changes before this task.
- 2026-10-04 — Inspected the reported Tempo/Loki operations. The integer-address operation had one recorded invocation but no snapshot and an unsupported ABI diagnostic. The callback operation had zero invocations and result category `no_invocations`.
- 2026-10-04 — Added a conservative p-code address-origin proof, normalized object-root serialization, arena address materialization for integer-typed arguments, telemetry, and real TTD/SDK regression coverage. Added a frontend warning and operation count for targets absent from the selected trace.
- 2026-10-04 — Formatted changed C++ areas, built and ran focused SDK and TTD integration tests, ran focused VS Code unit tests and TypeScript typecheck, reviewed diffs, and restored generated tracked TTD fixture binaries.
- 2026-10-04 18:32:32 UTC — Completed final diff checks and report update. Elapsed wall-clock time was approximately 39 minutes 43 seconds.

## Implementation Details

- [`../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm) back-propagates effective-address use through p-code copies and constant-offset additions/subtractions. Only signed or unsigned eight-byte positional integer arguments proven by that flow become object roots. Dynamic integer-derived indexes remain on the separate bounded-index path; unknown-width values are not promoted based on width alone.
- [`../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm) records proven integer roots as normalized argument objects and captures bounded input/output bytes using root-relative offsets. The existing DEBUG log includes a bounded count of these roots.
- [`../sdk/patch/snapshot_test_runtime.cppm`](../sdk/patch/snapshot_test_runtime.cppm) converts a pointer-valued snapshot argument back into arena address bits when the compiled edited function declares the parameter as an integer the size of `uintptr_t`. Scalar snapshots still decode as scalar values.
- [`../sdk/patch/tests/patch_sdk_tests.cppm`](../sdk/patch/tests/patch_sdk_tests.cppm) adds an SDK regression where an `int64_t` argument is used as an address and must mutate only the test arena.
- [`../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm`](../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm) adds real TTD integration cases for the integer-address mutation and a scalar callback reached through an indirect function-pointer call.
- [`../services/debugger/win_ttd/tests/data/debugger_debuggee.cpp`](../services/debugger/win_ttd/tests/data/debugger_debuggee.cpp) and [`../services/debugger/win_ttd/tests/data/debugger_snapshot_function.cpp`](../services/debugger/win_ttd/tests/data/debugger_snapshot_function.cpp) provide deterministic state and separately optimized targets for those cases.
- In the paired frontend worktree, [`../../re-vscode/extension/src/functionSnapshotCommands.ts`](../../re-vscode/extension/src/functionSnapshotCommands.ts) counts `no_invocations` targets in operation telemetry and warns that a trace must execute the function before a snapshot can be created. [`../../re-vscode/extension/tests/functionSnapshotCommands.test.ts`](../../re-vscode/extension/tests/functionSnapshotCommands.test.ts) verifies the warning and operation event.
- Updated [`../services/debugger/win_ttd/analysis/README.md`](../services/debugger/win_ttd/analysis/README.md) and [`../sdk/patch/README.md`](../sdk/patch/README.md) to describe the p-code criterion and runtime ABI-preserving arena substitution.

## Problems and Resolutions

- The `FUN_140001A80` operation showed one recorded invocation but no snapshot because an eight-byte integer parameter was treated as a scalar, while the p-code memory proof required a resolved pointer type before admitting a dereference. The proof now promotes only an integer register whose value demonstrably flows to a memory effective address through fixed offsets; the SDK substitutes the isolated object address at invocation time.
- The `callback_mask` operation showed `invocation_count=0`. That trace contains no entry, input, or return data from which a valid invocation snapshot can be built. The extractor already returned `no_invocations`; the frontend previously displayed a generic success notice because it warned only for unsupported or failed targets. It now reports the condition as a warning with trace-recording remediation. A real TTD regression proves that an actual indirect callback invocation is snapshot-able.
- The first TTD compile failed after an unmatched parenthesis in the new proof condition (10.4 seconds). Replaced the nested condition with a named, bounds-checked `supported_memory_root` predicate; the next build compiled successfully.
- The first new fixture build failed because its separately compiled C++20 source used `std::uint64_t` without importing or including that type (1.5 seconds). Changed the fixture parameter declaration to ABI-compatible `unsigned long long`; the fixture then built successfully (2.3 seconds).
- The first TTD integration attempt failed because the tested executable was a prebuilt tracked fixture without the new exported symbols (24.9 seconds). The build script expects the debuggee to be built through `services/debugger/win_ttd/tests/data/build.bat`; after rebuilding it, the focused TTD integration test passed. Generated tracked binaries and PDBs were restored after validation.
- An initial frontend test command ran from the monorepo root, where `tsx` was not on the executable path (1.3 seconds). Re-running from the `extension` package directory passed; no dependency installation was needed.
- The `clang-tidy` wrappers completed but skipped all module consumers because the configured clang-tidy path cannot parse MSVC `.ifc` module consumers. No source translation units were analyzed by those two wrapper runs.

## Validation

- `services\debugger\win_ttd\tests\data\build.bat` — passed; rebuilt the real MSVC debuggee containing the two added targets.
- `build.bat patch --test --gtest_filter=PatchSdkSnapshotRuntimeTests.ReplaysPcodeProvenIntegerAddressThroughArena` — passed twice (21.3 seconds and 14.4 seconds). CTest also started the paired runtime-test executable with the same filter.
- `build.bat ttd_analysis --gtest_filter=WinTtdFunctionTestSnapshot.CapturesRecoveredAddAbiAndReportsUnsupportedTargetInOnePass` — passed after rebuilding the fixture (7.8 seconds). The real TTD integration verified 16 processed targets, 21 invocations, 16 created snapshots, 5 unsupported invocations, the integer-root input/output at offset 24, and callback scalar/return bytes. Two earlier attempts failed for the code and stale-fixture reasons above. The mode also passed its automatic TTD recorder test.
- `pnpm exec tsx --test tests/functionSnapshotCommands.test.ts` — one attempt from the monorepo root failed because `tsx` was not on that command path; two subsequent attempts from `extension` passed all 9 focused unit cases, including the new `no_invocations` warning test. Latest test duration was 1.30 seconds.
- `pnpm exec tsc -p tsconfig.json --noEmit` from `extension` — passed twice (5.9 seconds, then within a 5.4-second combined test/typecheck command).
- `format.bat patch` — passed once (1.7 seconds). `format.bat debugger` — passed four times (2.9, 2.4, 2.4, and 2.2 seconds) while the fixture source was corrected and reviewed.
- `tidy.bat patch --check` — exited successfully in 0.8 seconds and skipped all 21 module consumers. `tidy.bat debugger --check` — exited successfully in 1.3 seconds and skipped all 35 module consumers plus test fixture sources. These are wrapper limitations, not positive clang-tidy analysis results.
- `git diff --check` — passed in both worktrees. Final source diffs were reviewed; generated TTD `.exe`, `.lib`, and `.pdb` artifacts were restored.
- No E2E tests were created or run. No full-project build was run; focused SDK, TTD integration, and frontend checks covered the changed paths.

## Performance and Process Reflection

- Total wall-clock duration: approximately 39 minutes 43 seconds, from 17:52:49 UTC to 18:32:32 UTC.
- Estimated time split: 10 minutes investigating operation telemetry and code paths; 14 minutes implementing and reviewing changes; 4 minutes running focused builds/tests and formatting; 12 minutes on fixture/tool discovery, failed compile/fixture retries, and process overhead. Estimates are reconstructed from command durations and the task timeline.
- Build/test commands were focused. The patch SDK build ran twice; the TTD analysis integration ran three times, with two failures followed by a pass; the real fixture build ran twice, with one failure followed by a pass; the frontend unit test ran three times overall, including one wrong-working-directory attempt; and TypeScript typecheck ran twice. Formatting ran five times total across the two wrappers. No full-project validation was repeated.
- Setup cost came mainly from discovering that the TTD analysis build consumes a prebuilt tracked debuggee rather than rebuilding it, and that the VS Code `tsx` command must run inside the `extension` package. Building the fixture first and using package-local commands would have avoided those retries.
- No agents or parallel worktrees were used. No merge conflicts or duplicated implementation occurred. Parallel execution was limited to independent formatting, frontend test/typecheck, and status checks.
- A TTD test wrapper that rebuilds its fixture dependency automatically would eliminate the stale-symbol retry. The tidy wrapper should report when every selected C++ module was skipped so a successful exit cannot be mistaken for module-level analysis.

## Final Outcome

- Fixed snapshot extraction and standalone runtime replay for eight-byte integer parameters proven by fixed-offset p-code to carry object addresses. The edited function keeps its integer signature and receives an arena address, while JSON snapshots store stable object identities and relative bytes.
- Added and passed a real trace regression for the `param_1 + 0x18` read/write pattern and an indirect scalar callback regression, plus an SDK arena-replay test.
- No snapshot can be created for `callback_mask` from operation `op_379300e3-15dc-4c84-b7c5-755db30d2ece` as reported because that trace contains zero callback invocations. The extension now warns with this cause and directs the user to record or select a trace that calls the function. The integration regression proves the callback path works when a call exists.
- Remaining follow-up is to retry snapshot creation for `callback_mask` against a trace that actually executes it. E2E validation remains intentionally omitted under the existing user constraint.
