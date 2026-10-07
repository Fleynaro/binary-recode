# Callback and Recursive Function Snapshot Investigation

## Task Statement

Investigate why snapshots are not created for `callback_mask` and `FUN_140001180` from `recode\\traces\\test_analyzers_integration.run`. Examine Tempo operations `op_2c2da2ea-a493-448d-b180-8fa6051bf649` for `callback_mask` and `op_c82b5fcb-d1a5-4bab-926f-f74ec3c2f6eb` for `FUN_140001180`, and identify the failure point from the operations and repository code. The user states the trace contains executions of both functions. The attached screenshot shows `FUN_140001180(int4 param_1)` branching for `param_1 < 1`, calling `FUN_1400011B0(param_1 + -1)`, and returning that result plus one. The listing is stopped at address `0x140001180`. Its Debug Console separately reports `Variable functions has no addressable storage in the selected function`. This is an investigation request; no implementation change has been authorized. Preserve the earlier instruction not to create or run E2E tests.

## Execution Timeline

- 2026-10-04 19:03:50 UTC — Began the investigation in the existing isolated worktree. The unrelated primary checkout was left untouched.
- 19:06 UTC — Retrieved both Tempo traces. `FUN_140001180` had two matched invocations, both unsupported; `callback_mask` had no matched invocation. Runtime RPC discovery found no live backend to inspect, and the selected `.run` file was not present in the worktree.
- 19:08 UTC — Read the snapshot target construction, ABI proof, replay callbacks, TTD API declarations, and existing callback snapshot coverage.
- 19:11 UTC — Disassembled the existing analyzer integration fixture with `llvm-objdump`. Confirmed that `invoke_callback` ends in an indirect tail jump to the callback pointer, while the snapshot replay registers only call/return callbacks.
- 19:15 UTC — Completed the source and telemetry correlation. No product source or test files were changed.

## Implementation Details

No implementation changes were made. The investigation identified two different failure paths:

1. **`callback_mask`: tail call is invisible to the snapshot entry matcher.** Tempo records the target at `0x140001100` and reports `invocations_scanned=0`, `unsupported=0`, `result_category=no_invocations`. The analyzer fixture's `invoke_callback` loads the table entry and ends at `0x1400012a2` with `jmpq *%rax`; the callback body at `0x140001100` then returns to the original caller. TTD documents `CallReturnCallback` for call/return instructions and exposes a separate `IndirectJumpCallback` for indirect jumps. The snapshot replay installs `SetCallReturnCallback` but does not install `SetIndirectJumpCallback`. Therefore the optimized indirect tail call is not registered as a target entry. The existing snapshot test exercises an indirect `call` whose result is stored, not this optimized tail-jump shape. Relevant files: [analyzer fixture](../services/analyzers/tests/data/test_analyzers_integration.cpp#L399), [fixture build flags](../services/analyzers/tests/data/build.bat#L30), [snapshot replay callback registration](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm#L1202), [TTD callback contracts](../services/debugger/win_ttd/dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5/sdk/include/TTD/IReplayEngine.h#L1804), [existing indirect-call test](../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm#L1275).

2. **`FUN_140001180`: invocations are found, then static ABI proof rejects them.** Tempo reports target address `0x140001180`, two invocations, two unsupported invocations, and diagnostic code `3`. In [function_test_snapshot.cppm](../core/domain/function_test_snapshot.cppm#L67), code `3` means `unsupported_abi`. The parameter-specific diagnostic fields are unset, so the rejection is in a generic proof branch rather than a specific top-level parameter mismatch. The screenshot's direct call to `FUN_1400011B0` corresponds to the fixture's direct call from `mutual_alpha` at `0x140001194` to `mutual_beta` at `0x1400011b0`. The top-level target proof infers missing positional Windows x64 storage for recovered prototypes ([proof](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm#L950)), while `validate_scalar_callee_abi` requires the direct callee to already have explicit positional register storage ([proof](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm#L800)). The backend passes a callee's analyzed signature through without applying the target-level inference ([backend service](../runtime/rpc/backend_service.cppm#L511)). This makes the direct callee prototype the likely rejection point. The Tempo span stores only diagnostic code and not the returned RPC diagnostic message, so the precise generic proof branch cannot be distinguished between missing callee metadata and missing callee ABI annotations from this operation alone.

The screenshot's Debug Console text, `Variable functions has no addressable storage in the selected function`, is separate from both snapshot outcomes: it belongs to listing variable resolution, while these snapshot RPC operations reach TTD extraction and return aggregate target statuses.

## Problems and Resolutions

- Snapshot RPC spans have transport/result status `ok` even when extraction creates no files. The extension operation events do contain the meaningful counters and `targets_without_invocations`; they do not make an RPC error out of unsupported/no-invocation target results.
- Tempo telemetry for these operations omits the full per-target diagnostic message and target entry-match details. The targeted Loki query returned no log lines, so exact ABI diagnostic text was unavailable.
- The actual selected `.run`/`.idx` pair was unavailable in this worktree, and runtime RPC discovery found no live instance. The integration fixture executable and source were available for read-only disassembly; no attempt was made to replay another trace in its place.

## Validation

- Read both Tempo operations and their spans. `FUN_140001180`: module RVA `0x1180`, `invocation_count=2`, `unsupported_count=2`, `first_diagnostic_code=3`. `callback_mask`: module RVA `0x1100`, `invocation_count=0`, `result_category=no_invocations`.
- Queried Loki for backend snapshot logs over 2026-10-04 19:02:35–19:04:00 UTC; zero log entries were returned. The stats endpoint also returned zero entries for the narrower backend selector.
- Ran `& 'C:\Program Files\LLVM\bin\llvm-objdump.exe' --disassemble --disassemble-symbols=invoke_callback --demangle services/analyzers/tests/data/test_analyzers_integration.exe`. It showed `jmpq *%rax` at `0x1400012a2`.
- Ran `& 'C:\Program Files\LLVM\bin\llvm-objdump.exe' --disassemble --disassemble-symbols=callback_mask --demangle services/analyzers/tests/data/test_analyzers_integration.exe`. It showed `callback_mask` at `0x140001100`.
- Ran `& 'C:\Program Files\LLVM\bin\llvm-objdump.exe' --disassemble --start-address=0x140001180 --stop-address=0x1400011d0 --demangle services/analyzers/tests/data/test_analyzers_integration.exe`. It showed `mutual_alpha` at `0x140001180` calling `mutual_beta` at `0x1400011b0`.
- Inspected TTD API callback declarations and snapshot replay callback registration; only `SetCallReturnCallback` is registered for the extraction pass.
- Read existing snapshot tests; the indirect-call callback scenario expects and asserts one snapshot. No tests, builds, E2E tests, or source edits were performed because this request was investigation-only.
- Repository source status remained unchanged; only this task report was created/updated.

## Performance and Process Reflection

- Wall-clock duration: approximately 12 minutes 3 seconds from the recorded 19:03:50 UTC start to the final report update at 19:15:53 UTC.
- Estimated time split: roughly 9 minutes on Tempo/source investigation, 1 minute on fixture disassembly, and 2 minutes on report writing. Builds, tests, and service waits took zero time. Individual local read/disassembly commands completed in under one second according to the command runner; Tempo calls also returned promptly.
- The initial Loki query was empty; narrowing the query did not produce logs. The Tempo attributes were sufficient to distinguish the two failure stages, and source plus disassembly established the tail-jump issue without test execution.
- No retries, worktree conflicts, agent delegation, rebases, or duplicated edits occurred. For a faster follow-up, retain target diagnostic text in structured backend logs and add a bounded count for call, indirect-jump, and matched target-entry events.

## Final Outcome

- **Confirmed:** `callback_mask` is missed because the optimized fixture dispatches to it with an indirect tail jump, while extraction observes calls/returns only. This is consistent with the zero-invocation Tempo result despite execution in the trace.
- **Strongly indicated:** `FUN_140001180` is rejected by `unsupported_abi` during static proof. The direct call to `FUN_1400011B0` reaches a callee validation path that does not infer the positional Windows x64 storage that the top-level target path infers. The exact per-target diagnostic needs to be retained or retrieved to distinguish the precise generic proof failure.
- The next implementation should account for TTD indirect jumps and tail-call return boundaries, make recovered direct-callee ABI inference consistent with target inference, and add focused regressions for optimized tail calls and direct calls to recovered prototypes. No fixes or tests were started because the user requested investigation only.
