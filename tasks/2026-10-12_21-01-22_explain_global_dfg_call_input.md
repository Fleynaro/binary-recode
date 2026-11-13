# Explain Global DFG Call Input Resolution

## Task Statement

Explain how `resolve_call_input` in the Global DFG service works. Trace the Microsoft x64 fastcall example for `stack:0x28`, including the callee request, call-frame adjustment, caller STORE lookup, and result. Compare that path with a query for global memory and identify the relevant limits without changing implementation behavior.

## Execution Timeline

- 2026-10-12 21:01:22 UTC — Started source inspection and created this report in the active Global DFG worktree.
- 2026-10-12 21:01:22–21:01:42 UTC — Read the public query entry point, stack-frame mapping, local-value resolver, and memory reaching-store logic.
- 2026-10-12 21:01:42–21:02:02 UTC — Cross-checked the Microsoft x64 golden report and the focused stack-argument test, then wrote the explanation below.

## Implementation Details

- No implementation was changed. The public contract says the requested location is expressed at callee entry; the implementation locates the owning call boundary, checks revisions, and delegates to the locked resolver ([contract](../core/contracts/global_dfg.cppm#L863), [public query](../services/global_dfg/src/global_dfg_service.cppm#L907)).
- The stack path requires a known calling-convention profile and a single provable caller stack-pointer delta. For a normal call it subtracts the return-address width, then adds the caller's current stack displacement. It maps the resulting bytes to caller state immediately before CALL ([stack transform](../services/global_dfg/src/global_dfg_service.cppm#L3210), [call-input resolver](../services/global_dfg/src/global_dfg_service.cppm#L3249)).
- When Low P-code models the stack argument using STORE/LOAD, the resolver turns the mapped stack slot into a memory-content query only when its address space is unambiguous. The memory resolver searches backward for exact reaching STOREs, preserves path guards and provenance, and keeps unknown alternatives for uncovered or ambiguous paths ([memory dispatch](../services/global_dfg/src/global_dfg_service.cppm#L2245), [memory search](../services/global_dfg/src/global_dfg_service.cppm#L2580), [STORE matching](../services/global_dfg/src/global_dfg_service.cppm#L2930)).
- The concrete report example maps callee `stack:0x28:8` to caller `[RSP + 0x20]` and resolves constant `0x55`; `stack:0x30:8` maps to `[RSP + 0x28]` and resolves `0x66` ([golden report](../services/global_dfg/tests/reports/MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md#L32)). The focused unit test independently checks the frame mapping ([test](../services/global_dfg/tests/global_dfg_tests.cppm#L2583)).
- Global-memory content requests use the same caller-before-call memory search but do not undergo stack-frame offset translation. Earlier call effects may be expanded while walking memory history; absent, ambiguous, or budget-limited evidence remains explicitly unknown.

## Problems and Resolutions

- The confusing part is that `stack:0x28` names the callee's entry-frame coordinate, while the caller's STORE is indexed relative to the pre-CALL stack pointer. Explained the coordinate translation explicitly: a normal x64 CALL contributes an 8-byte return address, so `0x28 - 0x08 = 0x20` when the caller stack pointer has no additional displacement at the call.
- No implementation defect was found during this explanation-only inspection. The explanation distinguishes proven values from the resolver's conservative unknown/partial outcomes.

## Validation

- Read-only source inspection completed with PowerShell `Get-Content` and `rg` against the public contract, `resolve_call_input`, its stack mapping helper, the memory resolver, the integration golden report, and the focused unit test.
- No build or tests were run because this task requested an explanation and made no code or golden-file changes. The referenced test/report were inspected as source evidence, not executed or regenerated.
- `git status --short -- tasks/2026-10-12_21-01-22_explain_global_dfg_call_input.md` confirmed the new task report is the only file created for this explanation task.

## Performance and Process Reflection

- Start timestamp: 2026-10-12 21:01:22 UTC; final report timestamp: 2026-10-12 21:02:02 UTC; total elapsed wall time: about 40 seconds.
- Investigation took about 20 seconds and drafting/report maintenance took about 20 seconds. No editing of source, build, test, formatting, or static-analysis time was needed.
- Each of the three read-only inspection command batches completed in under one second; each was run once. No retries, setup delays, long waits, or parallel-worktree conflicts occurred.
- A source-focused explanation was sufficient; running a build or test would not add validation value because no behavior changed. A future explanation task could be faster if the query contract, stack-frame formula, and golden example are linked together in the service documentation.

## Final Outcome

- Explained the query lifecycle, the stack-frame arithmetic behind the `0x28` to `0x20` mapping, the exact caller STORE lookup, how ordinary register inputs differ, and how global memory uses the same memory-history resolver without stack adjustment.
- No implementation behavior was changed. Residual limitation: this explanation is grounded in the inspected fixture and current implementation; it does not claim that every ABI profile or dynamically adjusted stack can be resolved exactly.
