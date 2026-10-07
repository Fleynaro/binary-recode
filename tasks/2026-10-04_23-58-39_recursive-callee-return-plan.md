# Plan: Correlate Recursive Callee Returns with Their Dynamic Frames

## Scope

Investigate and fix the incorrect direct-callee result captured in the `FUN_140001180` function snapshot. The supplied snapshot has invocation argument `3`, a mock call to `FUN_1400011B0` with argument `2` and result `3`, and `expectedReturn` `7`. Given the displayed functions, the outer beta call should return `6`; the value `3` belongs to the base beta frame called with zero. Trace mock return capture through nested/repeated call frames and make it preserve the result belonging to the exact dynamic call.

Add regression coverage that distinguishes the base and recursive callee frame results, plus production-path coverage where the existing analyzer trace allows it. Do not add or run VS Code E2E tests. Work in the existing isolated worktree.

## Work Plan

1. [x] Recompute the expected call tree and identify which dynamic beta activation owns each return value.
2. [x] Trace TTD call/return callback pairing, invocation ownership, callsite ordinals, and serialization of `SnapshotMockCallPlan` results. Find where recursive returns can be associated with the wrong pending call.
3. [x] Inspect existing snapshot extraction and RPC tests and identify the narrowest layer where the failure can be reproduced deterministically.
4. [x] Review this plan against the actual callback/pending-call contracts before changing source.
5. [x] Fix frame-specific mock result association without changing input-state or caller memory-effect semantics. Keep unsupported/ambiguous correlation fail-closed.
6. [x] Add tests that prove the inner beta(0) return value 3 cannot close the beta(2) mock or selected target frame, whose return is 6, and verify alpha(3) returns 7.
7. [x] Update C++ documentation and execution report; run focused TTD extraction/RPC tests, formatting, and read-only tidy checks. Do not run E2E tests.

## Acceptance Criteria

- Every mock call's `result` matches the `RET` of that exact dynamic callee frame, even when recursive frames share function identity, callsite address, and return PC.
- For the supplied alpha/beta logic, alpha(3) has a beta(2) mock result of 6 and expected return 7; selecting beta(2) also records return 6 instead of the inner beta(0) value 3.
- The failure is reproduced and guarded by focused regression tests. The production snapshot flow is checked where the available trace supports it.
- The change preserves the recursive Step Over implementation, which lives outside snapshot replay. The focused regression covers the supplied recursive snapshot case; no separate non-recursive snapshot or Step Over test is required here. No VS Code E2E tests are added or run.

## Plan Review

Reviewed 2026-10-05 00:03:52 UTC against `trace_test_snapshot_replay.cppm`, the `ActiveMockCall` model, the Microsoft TTD Replay SDK callback contract, the existing recursive Step Over implementation, and the analyzer-trace RPC integration test.

- The TTD SDK documents a callback for every CALL/IRET/RET. A call reports the destination plus the caller fallthrough; a return reports the address it returns to and a null fallthrough. The callback position is the call or return instruction, so the API provides no activation token that would distinguish recursive frames sharing an address.
- `finish_mock_call` currently pops the pending mock when only its return address equals the RET destination. `FUN_140001180` and `FUN_1400011B0` recurse through the same static callsites, so the inner `FUN_1400011B0(0)` can return to the same `FUN_140001180` fallthrough held by the outer `FUN_1400011B0(2)` mock. The current code therefore reads the inner EAX value `3` and consumes the outer record before `FUN_1400011B0(2)` returns `6`.
- `win_ttd.cppm` already handles recursive Step Over by counting nested CALL/RET events. The snapshot replay can use the same event-depth principle per active mock: increment existing pending mock frames on every CALL, including calls that are intentionally opaque, and only match a RET to a frame that had no nested call open before that RET. This preserves same-address recursion without relying on stack-layout assumptions.
- Regression coverage will assert the concrete scalar arguments/results/expected return in the existing production RPC test against the analyzer trace. The current trace is available in the task environment. E2E tests remain out of scope.

Plan accepted for implementation. One refinement: callback pairing will use explicit nested CALL depth, rather than adding another return-address heuristic or comparing stack pointers.

#### Review addendum — 2026-10-05 00:18:43 UTC

The first fixed-path run passed the `FUN_140001180` assertions (`beta(2) = 6`, `alpha(3) = 7`) but the added beta-target check found that selecting `FUN_1400011B0` itself produced an unsupported invocation. `complete_invocation` has the same return-PC-only ambiguity: the inner `beta(0)` returns to the same PC as the outer selected `beta(2)` frame. Extend the same nested CALL-depth guard to selected target frames, and keep the second-pass audit's target-frame stack paired by dynamic depth as well. Recursive entries of the selected target remain one root snapshot by existing design, so the regression asserts that the outer beta(2) snapshot returns 6 rather than adding a separate beta(0) snapshot.

Final validation also attempted the repository-wide compile-only `build.bat all`. It failed in an unrelated decompiler link step with MSVC LNK1227 due to conflicting weak `AddrSpace` destructor defaults between `sleigh_runtime` and `recode.decompiler`. Focused RPC build/tests pass; no E2E or full CTest run was made.
