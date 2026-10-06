# Tail-JMP Snapshot Rejection Follow-Up

## Task Statement

Continue fixing the high-priority findings from the TTD function snapshot review. Investigate and resolve why snapshot operation `op_90540279-f999-4c7d-91ff-054d8ba4236e` rejects `update_entity_pointer` with `A call executed inside the target has no analyzed same-image scalar callee identity.` The user identifies the call to `FUN_1400012B0` as a direct `JMP` tail transfer rather than a machine `CALL`, and expects this ordinary function to be supported. Reproduce the failure where possible, trace its operation ID through backend diagnostics and actual analyzed instruction/callee metadata, fix the correct admission/replay path rather than masking the diagnostic, and add regression coverage. Also continue a scoped, high-impact unresolved item from the deep review if it can be fixed and validated without compromising the concrete-execution contract. Preserve current user changes and do not commit.

The user attached a screenshot. It shows the decompiled `update_entity_pointer(int8 param_1, int4 param_2)` early-returning for `param_1 == 0`, then calling `FUN_1400012B0(param_1, param_2 + 1)` and returning the result. The corresponding Code/Data Listing shows an early conditional path (`TEST`, `JNZ`, `LEA`, `RET`) and the tail block ending with `JMP 0x1400012B0` at approximately `0x14000130B`. The screenshot's red arrows point to the decompiled helper expression and direct tail-JMP destination.

## Execution Timeline

- 2026-10-06 12:46:52 UTC: Follow-up task started in the existing paired `ttd-snapshot-tests` worktree. Backend and frontend working trees were clean; the last backend commit is `3527376` (`fix(ttd): validate snapshot dispatch identity and ABI boundaries`).
- 12:47-12:55 UTC: Searched the supplied diagnostic and replay callback paths. No live RPC backend instance was available to inspect; Grafana Loki had no matching record for the supplied operation ID. Located the matching checked-in `update_entity_pointer` fixture in `services/analyzers/tests/data/test_analyzers_integration.cpp`; its generated CFG has an early conditional return and ends with a direct JMP to `update_entity`.
- 12:56 UTC: Added an RPC regression reproducing this target with the existing fresh `TTD_TEST_TRACE`. Before the fix it failed with the same `A call executed inside the target has no analyzed same-image scalar callee identity` reason.
- 12:58-13:04 UTC: Added bounded context to the no-callee diagnostic, then reran. The diagnostic showed nested transfers at module RVAs `0x1CB0` and `0x1BD0`, while the target had one validated direct candidate but zero planned tail calls. Replay had not mocked the `update_entity` JMP and therefore kept traversing its body, misattributing its internal calls to `update_entity_pointer`.
- 13:05-13:20 UTC: Allowed direct tail planning despite preceding returns/conditional branches; kept ABI class/width checks but removed the invalid requirement that tail args equal entry-register values. Added direct-tail execute watchpoints and create the mock at the actually executed JMP, capturing final register values after `INC EDX`, rather than speculatively at function entry. Removed direct-tail entry preparation and enabled callee-entry stack-slot reads for transfer-time tail arguments.
- 13:21 UTC: The first new RPC test compiled with an assertion comparing a `JsonValue` to a string; changed it to compare `.string()`.
- 13:22 UTC: Both RPC regressions extracted snapshots, but the second test failed on deterministic generated-file collision and a restored recovered parameter name rejected by prototype validation. The typed test now clears only its generated snapshots inside its isolated temporary project and restores an equivalent callee prototype with valid test-only parameter names.
- 13:24 UTC: Both direct-tail regressions passed together on the real fixture: recovered prototype metadata generated snapshots, and the explicit two-argument case asserted the mock received exactly target argument 2 plus one.
- 13:25 UTC: `ttd_analysis --test` passed 16/16 GoogleTests and 2/2 CTests; final tidy and report updates continued.
- 13:26-13:32 UTC: Removed stale generated snapshots before each isolated regression run, reran both RPC cases against final source (92.03 s, both passed), reran analysis tests/tidy, and updated review and execution reports.

## Implementation Details

- The gap was in the proof/replay handoff. `validate_scalar_abi` disqualified a terminal direct-tail candidate if any return/control transfer preceded it and rejected a positional argument register rewritten before the JMP. With no tail plan, no execute watchpoint was installed at that site; TTD does not synthesize a CALL callback for the JMP, so replay entered the callee's body and later blamed its internal calls on the wrapper.
- [`trace_test_snapshot_proof.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm) now admits terminal direct JMPs after ordinary conditional returns. It retains positional ABI class/width and return compatibility checks while allowing path-computed argument values.
- [`trace_test_snapshot_replay.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm) registers a narrow execute watchpoint for each planned direct-tail instruction, reusing full function-range watchpoints for dynamic memory targets. On the actual JMP it captures the callee's ABI arguments, starts an opaque mock at the owner's original caller-return boundary, and captures tail stack arguments using callee-entry RSP layout. No mock is created when the early-return path does not execute the JMP.
- The missing-callee diagnostic now includes observed destination RVA, owner module/RVA, analyzed prototype match count, validated callee count, and planned direct-tail count. This distinguishes absent tail plans from an unrecognized callee ABI.
- [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) adds two fresh-trace regressions: one uses recovered prototype metadata for `update_entity_pointer`; the other uses a typed pointer-plus-integer ABI and checks the computed second argument exactly.
- This advances the direct-tail/mixed-exit portion of review finding H05 and tail finding M01. General whole-function static opcode/callee admission, H01 pre-call memory constraints, and complete callee-side memory effects remain unresolved.

## Problems and Resolutions

- No live operation diagnostics were available: runtime RPC discovery found no connected backend instance in this worktree, and Loki returned no matching operation record. The checked-in analyzer PE reproduces the exact tail control-flow and error path locally.
- An intermediate diagnostic build failed because `TraceTestSnapshotTargetIdentity` has no `.name`; changed it to module and relative entry. This was a source compile retry.
- The first tail-test compile failed because GoogleTest compared a `JsonValue` with a string literal. Changed the assertion to use `.string()`.
- The next test run encountered deterministic snapshot path collisions between tests and an invalid recovered parameter name during fixture restoration. The second test now removes only its own generated snapshots in the isolated project and sanitizes restored test parameter names.
- Clang-tidy wrappers pass but cannot parse the configured MSVC `.ifc` module consumers. Final debugger tidy processed 0 and skipped 39 module consumers; RPC tidy processed 2 files and skipped 86. Builds remain the compiler validation; static-analysis coverage is limited by the current toolchain integration.

## Validation

- Baseline `git status --short`: clean in both worktrees.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationSupportsDirectTailJmpAfterAnEarlyReturn:BackendServiceIntegrationTest.SnapshotCreationCapturesComputedDirectTailJmpArguments` — final run exit 0, 92.03 s total; RPC CTest 42.39 s, two actual RPC GoogleTests passed. It proves snapshot creation using recovered ABI metadata and an explicit two-argument callee prototype with transfer-time `tick + 1`. SDK executables selected by the RPC-only filter matched zero cases and are not counted as SDK validation.
- The filtered RPC command was invoked repeatedly while reproducing and fixing the issue, including the initial implementation failure, diagnostic build retry, test assertion compile failure (39.57 s), fixture output/restoration failure (88.76 s), and successful runs (89.00 s, 90.07 s, and final 92.03 s).
- `build.bat ttd_analysis --test` — final run passed in 22.24 s: 2/2 CTests; `win_ttd_analysis_tests` 2.25 s; 16/16 TTD analysis GoogleTests.
- The RPC test command compiled the changed replay module and integration tests in its incremental CMake/Ninja workflow. No PE fixture source or checked-in golden report was changed.
- `format.bat debugger` and `format.bat rpc` ran after final code edits. `tidy.bat debugger --check` passed but processed 0 files, skipping 39 module consumers. `tidy.bat rpc --check` passed but processed 2 files and skipped 86 module consumers. No automatic tidy fixes were applied.
- Final `git diff --check` passed. Frontend remains unchanged. No commit was made.

## Performance and Process Reflection

- Total wall-clock duration: approximately 45 minutes, from 12:46:52 UTC to 13:32:18 UTC. Estimates: 11 minutes source/diagnostic investigation, 15 minutes implementation and regression edits, 15 minutes CMake/TTD/RPC waiting, and 4 minutes reporting/final review. No parallel worktree conflicts occurred.
- The filtered RPC integration mode was invoked approximately 8 times: initial reproduction, diagnostic build attempts, assertion compile failure, snapshot/prototype cleanup failure, and final passing runs. Long attempts took 75-92 seconds from module scan/build plus TTD replay; the final two-case RPC CTest took 42.39 seconds. `ttd_analysis --test` ran once (22.24 seconds).
- The main retry costs were the C++ format/build/test loop and the fixture's repeated snapshots/prototype restoration, corrected without changing user source or suppressing verification. The final fix reused the existing build/trace; no clean rebuild was needed.
- Only focused RPC and TTD analysis suites ran; the full project and game corpus were not run. Clang-tidy did not analyze MSVC module consumers because of `.ifc` incompatibility.
- Future efficiency: persist operation-owned extraction detail in RPC logs when available; the operation ID was not visible in the current Loki/backend services. The checked-in test PE provided an exact, faster local reproduction.

## Final Outcome

The reported direct tail-JMP is now recognized even when an early return precedes it. A transfer-time execute watchpoint captures real positional arguments, including the computed `param_2 + 1`, and starts the mock boundary before the callee body executes. The two real-trace RPC regressions pass. Tail stack capture uses the callee-entry stack layout but still lacks a dedicated >4-argument tail regression.

The direct-tail/mixed-exit portion of H05 is fixed. General whole-function static opcode/callee restrictions remain. H01 memory preconditions, dynamic object-graph growth, and complete caller-visible callee effects remain follow-up work. Screenshot wording and control-flow description are preserved above. No frontend changes or commits were made.
