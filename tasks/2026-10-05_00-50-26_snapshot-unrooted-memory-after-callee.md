# Snapshot Failure with an Incompletely Recovered Direct Callee

## Task Statement

Investigate operation `op_87e42151-5c17-4cc2-9a2e-79e3e7a6fda9` and fix why snapshot creation for `FUN_140001B60` fails with `A load or store is not rooted in a resolved pointer, a p-code-proven positional address value, or a direct module-global address.` Add focused tests for the cause and fix.

The caller supplied by the user is `int4 FUN_140001B60(int8 param_1, uint4 param_2)`: it updates the 32-bit field at `param_1 + 0x18`, calls `FUN_140001B40()` with no source-level arguments, then returns the call result plus the updated field. The supplied callee is `int4 FUN_140001B40(int8 param_1, int4 param_2)`: it updates `DAT_14000302c` using its two parameters and the field at `param_1 + 8`, then returns the field plus `param_2`. The user emphasized that the recovered call expression omits the callee parameters and that the caller snapshot needs the call result; irrelevant callee arguments/effects must not make the caller's own memory unrootable.

The user attached a screenshot of `FUN_140001B60.cpp` showing the two-argument caller prototype, the field update at offset `0x18`, the zero-argument `FUN_140001B40()` expression, and the final read of that field. Work in the existing isolated worktree, create and review a Markdown plan before implementation, add tests, and do not create or run VS Code E2E tests.

## Execution Timeline

- 2026-10-05 00:50:26 UTC - Started in the isolated `ttd-snapshot-tests` worktree after confirming it was clean. Created this report and the plan before investigation.
- 2026-10-05 00:59:48 UTC - Retrieved operation trace `9fe6bd5e2de4fe7119f3bee8be45a623`. It showed both functions decompiled successfully and the target invocation rejected during snapshot proof. Reviewed the initial plan before editing.
- 2026-10-05 01:05:12 UTC - Added the production RPC regression and reproduced the user's unsupported diagnostic on the supplied analyzer trace.
- 2026-10-05 01:17:05-01:40:19 UTC - Inspected returned p-code. Corrected the initial wrong call-boundary hypothesis: the first rejection was a `PUSH RBX` stack store. Found that raw Sleigh p-code includes an optional leading `const` address-space selector before later normalization.
- 2026-10-05 01:42:36 UTC - After pairing the stack save/restore, the rejection moved to the post-call field load through RBX. This showed that the validated direct-call transfer also needed to retain only full-width Windows x64 nonvolatile GPR roots.
- 2026-10-05 01:53 UTC - The next failure identified the remaining mock-effect issue. Reviewed and amended the plan before changing that behavior: a caller-written output can remain the trace oracle, while uninitialized reads still fail closed; zero-argument edited calls must not be forced to supply stale prototype values.
- 2026-10-05 01:59 UTC - Focused RPC and Patch SDK tests passed after the initial conservative fix.
- 2026-10-05 02:00 UTC - Final review narrowed the stack matcher to require the exact RSP decrement/increment by eight in the p-code sequence, then updated the plan before implementing this guard.
- 2026-10-05 02:06 UTC - Rebuilt and reran the focused tests against the exact RSP sequence; all selected tests passed again.
- 2026-10-05 02:07 UTC - Ran final diff checks, formatting, and the debugger tidy wrapper; completed this report and plan.

## Implementation Details

The reviewed plan is [`2026-10-05_00-50-26_snapshot-unrooted-memory-after-callee-plan.md`](2026-10-05_00-50-26_snapshot-unrooted-memory-after-callee-plan.md).

- [`trace_test_snapshot_proof.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm) now normalizes only exact Windows x64 register-save/restore p-code sequences. Matching requires a full-width non-RSP register copy, `RSP -= 8`, `[RSP]` store, matching `[RSP]` load, `RSP += 8`, and restoration to the same register. Raw optional Sleigh space selectors are accounted for before normalization. The CALL return-address store remains handled separately; unmatched stack operations remain unsupported.
- The memory proof preserves an already-proven pointer origin only in a full-width Windows x64 nonvolatile integer register (RBX, RBP, RSI, RDI, R12-R15) across a validated direct CALL. Volatile and partial register facts are invalidated.
- A caller read after a call is still rejected when the read byte was not initialized by the caller and cannot be tied to a modeled pointer argument/global effect. If the caller wrote that byte before the call, its final output remains the trace oracle; the SDK's output and return comparisons expose a callee mutation that the zero-argument mock does not reproduce. No unobserved callee effects are imported.
- [`snapshot_test_runtime.cppm`](../sdk/patch/snapshot_test_runtime.cppm) permits a zero-argument edited call to dispatch a mock whose trace contains stale recovered prototype arguments. Callee identity and call order are still matched, and the recorded return and caller outputs/return are still checked. If both trace and edited call contain arguments, ordinary argument comparison remains active.
- [`backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) adds a production `traceTestSnapshot/create` regression on the analyzer trace. It verifies that the B60 snapshot is created, the caller object remains rooted, the callee RVA and scalar return are captured, there are no guessed mock effects, and the caller's expected return agrees with the recorded call result and output.
- [`patch_sdk_tests.cppm`](../sdk/patch/tests/patch_sdk_tests.cppm) adds a runtime regression where the mock has two recorded ABI arguments but the edited source expression supplies none, then verifies the captured return and caller output.
- Updated [`analysis/README.md`](../services/debugger/win_ttd/analysis/README.md) and [`patch/README.md`](../sdk/patch/README.md) to document the proof and SDK behavior. Existing snapshot operation spans and result diagnostics already cover this boundary; no new per-item telemetry was added.

## Problems and Resolutions

- The original assumption that CALL handling caused the first unrooted access was wrong. P-code showed the first rejected operation was the implicit RSP store from `PUSH RBX`; the exact LIFO stack-save pair was then normalized through proof-local storage.
- The first p-code matcher missed the pair because the prepass ran before the later normalization removed Sleigh's leading constant address-space selector. The prepass now accounts for that selector and requires exact stack adjustment shape.
- Once stack traffic was normalized, the post-call address depended on RBX. Preserving only validated full-width nonvolatile GPR roots moved the proof to the actual remaining caller-effect diagnostic.
- The callee has scalar-typed recovered parameters, so they cannot safely own pointer effects. The fix does not reinterpret them as pointers: caller-initialized bytes stay output oracles, and uninitialized bytes without a modeled effect remain unsupported.
- An early attempt to check nonvolatile registers with `std::ranges::find` against `std::array::end()` hit an MSVC debug-iterator incompatibility (`0xc0000409`). Replaced that comparison with an explicit bounded switch over the register-space offsets.
- Formatting `runtime/rpc` once touched line endings in 29 unrelated RPC modules. Those clean-start files were restored; only the intended RPC regression remains changed.
- Two patch-tool attempts did not apply because the patch helper resolved the main checkout instead of the active worktree / a text replacement used a literal newline marker. They caused no compiled source damage; subsequent checked PowerShell replacements succeeded. A documentation-edit script also failed to parse an apostrophe and was corrected before any build.

## Validation

The real analyzer trace was supplied to the RPC integration test through `TTD_TEST_TRACE`. The same focused command was run 10 times during the investigation: eight diagnostic attempts before the final two passes, then the exact-stack-shape pass repeated after tightening the matcher.

| Attempt | Result | Wall time |
|---|---|---:|
| 1 | Reproduced the original unrooted-memory diagnostic at function entry | 72.31 s (test 18.32 s) |
| 2 | Same rejection; an early nonvolatile-register-only change did not address the earlier PUSH store | 63.04 s (test 18.94 s) |
| 3 | Same rejection; assembly-mnemonic matcher did not pair the p-code-only function body | approx. 58 s |
| 4 | Same rejection; p-code matcher did not account for the raw Sleigh selector | approx. 58 s |
| 5 | Diagnostic/probe confirmed zero pairs; first access still the RSP save | approx. 58 s |
| 6 | Selector-aware pair succeeded; rejection moved to post-call `RBX + 0x18` | approx. 28-58 s (estimate) |
| 7 | Process exited `0xc0000409` with the MSVC iterator comparison attempt | approx. 28 s (estimate) |
| 8 | Register preservation worked; proof then correctly exposed the unmodeled caller memory effect | 27.78 s (test 22.39 s) |
| 9 | Focused RPC and SDK tests passed before the final stack-shape guard | 60.2 s total; CTest 22.48 s |
| 10 | Focused RPC and SDK tests passed after requiring exact RSP +/- 8 p-code | 59.1 s total; CTest 24.53 s |

The two successful runs used:

```powershell
$env:TTD_TEST_TRACE = <real-ready-workspace>\recode\traces\test_analyzers_integration.run
.\build.bat rpc --test '--gtest_filter=BackendServiceIntegrationTest.SnapshotCreationCapturesObjectAndCalleeResultWithRegisterSavePair:PatchSdkSnapshotRuntimeTests.ReplaysZeroArgumentCallAgainstRecoveredCalleePrototype'
```

Both runs built the RPC path and passed all three selected CTest registrations: `recode_runtime_rpc_tests`, `recode_patch_sdk_tests`, and `recode_patch_sdk_runtime_tests`. The filtered production snapshot test and zero-argument SDK runtime test passed. No VS Code E2E tests were created or run.

Formatting completed with these wrappers: `format.bat debugger`, `format.bat patch`, and `format.bat rpc`. The first three calls took 2.51 s, 1.33 s, and 4.85 s respectively when run in parallel; a final debugger format took 2.5 s and a final patch format took 1.7 s. The RPC formatter's unrelated changes were restored.

Read-only checks completed with `tidy.bat debugger --check`, `tidy.bat patch --check`, and `tidy.bat rpc --check`. They exited successfully, but clang-tidy could not parse the MSVC `.ifc` module consumers: debugger processed 0 and skipped 35, patch processed 0 and skipped 21, and RPC processed 2 and skipped 86. The final debugger tidy check again processed 0 and skipped 35. This is a validation limitation, not a code diagnostic. `git diff --check` passed.

## Performance and Process Reflection

Total wall-clock duration was 77 minutes 21 seconds (2026-10-05 00:50:26-02:07:47 UTC). Estimated allocation: about 48 minutes for investigation and plan revisions; 17 minutes for implementation, test authoring, and documentation; about 9 minutes waiting for focused build/test runs; and about 2 minutes for formatting, tidy, and diff review. The estimates separate the major stages but do not include every short tool call.

The same production regression ran 10 times: eight attempts were intentionally used to isolate independent proof stages and two final runs passed. Failed TTD attempts usually spent roughly 18-22 seconds in replay; the first two full build/test attempts took 72.31 and 63.04 seconds, later incremental attempts ranged from about 28 to 58 seconds, and the final two full wrapper runs took about 60 and 59 seconds. The RPC wrapper rechecked a broad module graph despite the focused test filter, so direct test-binary iterations would shorten future inner-loop work; the official wrapper was retained for final build/test validation.

Formatting took roughly 14 seconds cumulatively, including repeated checks after the final p-code guard. Tidy took about 13 seconds across the initial parallel set and final debugger rerun, but MSVC IFC incompatibility meant most modified module interfaces were skipped. No full-project CTest pass was run because the exact production trace regression plus SDK runtime regression covered the changed paths; no E2E suite was run per the user's constraint. There were no parallel-agent conflicts, worktree collisions, or rebases. One wrapper caused unrelated formatting churn, which was restored. A faster future investigation would start with a filtered production RPC regression and raw p-code dump, then avoid rerunning the broad wrapper until a milestone.

## Final Outcome

Snapshot creation for `FUN_140001B60` now succeeds on the supplied analyzer trace. It records the callee's real scalar return and caller-owned object output without inventing pointer arguments or callee effects. The SDK can replay the zero-argument edited call despite a two-argument recovered callee prototype, and the expected output/return comparisons remain active. Uninitialized post-call reads, unmatched stack traffic, volatile register origins, and unmodeled memory effects remain fail-closed. Focused RPC and SDK tests, formatting, and `git diff --check` passed. Tidy commands completed but could not analyze most module interfaces because clang-tidy does not parse the MSVC IFCs. No E2E tests were run.