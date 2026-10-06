# Critical Plan Review: Dynamic TTD Function Snapshot Coverage

## Scope

Review the implementation plan for expanding TTD function snapshots. This review checks task coverage, consistency with the existing snapshot architecture and TTD 0.9.5 API, the safety of indirect/virtual dispatch and stack normalization, performance requirements, and whether the validation proves the complete production path. This is a plan review; implementation has not started.

## Review Metadata

- Date: 2026-10-05 UTC
- Reviewer: Codex (`/root`)
- Reviewed commit: `82d4f3d` (plan/report only; no implementation edits)
- Reviewed plan: [`../2026-10-05_13-55-54_dynamic-ttd-snapshot-coverage-plan.md`](../2026-10-05_13-55-54_dynamic-ttd-snapshot-coverage-plan.md)
- Assumptions: TTD 0.9.5 callbacks are the production observation source; exact callback timing and ABI stack offsets remain hypotheses until confirmed with a compiled TTD fixture. The user-authorized scope includes backend, SDK, and paired extension changes when required.

## Inspected Sources and Tests

- [`../../docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md`](../../docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md) and linked snapshot implementation/edge-case task reports and prior review.
- [`../../core/domain/function_test_snapshot.cppm`](../../core/domain/function_test_snapshot.cppm) and [`../../core/contracts/trace_test_snapshot.cppm`](../../core/contracts/trace_test_snapshot.cppm): schema-v1 roots, ordered mock contract, per-target static call metadata.
- [`../../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm`](../../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm), [`../../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm`](../../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm), and [`../../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm`](../../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm): static pointer proof, register-only four-slot capture, TTD callbacks, recursive pairing, and mutation audit.
- TTD 0.9.5 [`IReplayEngine.h`](../../services/debugger/win_ttd/dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5/sdk/include/TTD/IReplayEngine.h): execute/call callbacks, `IThreadView`, and replay boundaries.
- [`../../sdk/patch/snapshot_test_context.cppm`](../../sdk/patch/snapshot_test_context.cppm), [`../../sdk/patch/snapshot_test_runtime.cppm`](../../sdk/patch/snapshot_test_runtime.cppm), and [`../../sdk/patch/patch_runtime.cppm`](../../sdk/patch/patch_runtime.cppm): isolated ordered reference dispatch and runtime behavior.
- Paired extension [`runtimePatchTransform.ts`](../../../re-vscode/extension/src/runtimePatchTransform.ts): current named-reference transformation; indirect-call transformation is absent.
- Existing focused test entry points: [`../../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm`](../../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm), [`../../runtime/rpc/tests/backend_service_integration_tests.cppm`](../../runtime/rpc/tests/backend_service_integration_tests.cppm), and [`../../sdk/patch/tests/patch_sdk_tests.cppm`](../../sdk/patch/tests/patch_sdk_tests.cppm).

## Findings

### Critical

- [x] No findings.

### High

- [x] **P-H01 — The virtual-call identity bridge was initially underspecified.** The first plan draft said that a typed abstraction would carry identity, but did not say how the runtime distinguishes two compiled virtual overrides without invoking the selected function or persisting the original vtable pointer. That leaves a path where a wrong override could consume the next mock and appear valid. The reviewed source confirms the SDK currently dispatches only stable direct `TargetAddress` references and the extension transforms only named `FUN_*` references. The plan now requires a registry from edited callable addresses/selected virtual slots to stable `TargetAddress` values, ordered identity and argument checks, lazy live-call behavior, and fail-closed handling for unregistered destinations. Regression risk is contained by a compiled fixture with distinct Player/NPC-style overrides and a wrong-override test. See implementation plan section 3.
- [x] **P-H02 — The first performance description could still allow broad per-target replay.** “One ordered replay” did not explicitly distinguish invocation indexing from extraction or prove the task's requirement to process selected intervals without scanning the whole trace for every target. The plan now requires one shared trace-wide invocation/call index followed by extraction over a sorted, overlap-merged union of selected intervals, with any hermeticity audit restricted to a shared interval/range pass where TTD permits. It also requires measurements of replay count and selected work. See implementation plan section 2.

### Medium

- [x] **P-M01 — Stack ABI layout and root identity needed an explicit boundary contract.** Merely saying “stack slots” risks mixing caller pre-CALL and callee-entry RSP values or serializing a stack location as an object identity. The plan now states the Windows x64 shadow-space hypothesis (fifth argument at entry RSP+0x28 or pre-CALL RSP+0x20), requires validation against a compiled trace, and requires roots by argument ordinal/object identity. The offsets are expressly hypotheses, not implementation constants, until verified. See implementation plan section 1.
- [x] **P-M02 — Several requested interaction cases were not explicit in the initial test matrix.** The initial checklist mentioned branches, loops, and calls but did not require both branch outcomes across invocations, a call effect that changes a later branch, or the combined recursion/CFG/indirect/stack scenario. Those are now explicit in the extraction, mock, composite fixture, and matrix requirements. See implementation plan sections 2, 3, and “Test matrix.”
- [x] **P-M03 — The initial production validation wording risked stopping after RPC JSON.** Existing backend integration tests verify extracted snapshots, while SDK tests separately verify runtime logic; neither proves generated source compiles and executes those production snapshots. The plan now requires a harness that passes RPC-produced JSON and edited source into the standalone CMake/GTest project, plus deliberately incorrect implementations whose failures are asserted. Live RPC-agent discovery and the repository production RPC fallback are also explicit. See implementation plan section 5 and “Validation sequence.”
- [x] **P-M04 — A post-review source recheck corrected which stack shape the current entry callback uses.** While preparing the ABI helper, inspection of `begin_target_invocation` and TTD's `CallReturnCallback` showed normal target arguments are currently captured on the caller's CALL instruction, before CALL pushes the return address. The first reviewed wording assigned the callee-entry shape to target entry and would shift stack arguments by eight bytes. The plan now explicitly uses pre-CALL RSP for ordinary target and mock `CallReturnCallback` entries, and reserves callee-entry RSP for an execute-at-entry callback or a tail-jump entry. The compiled fixture remains required to verify the API observation. This correction happened before any implementation change. See implementation plan section 1.

### Low

- [x] No findings.

## Verified Strengths

- [x] The plan preserves post-execution comparison and forbids expected-return/output injection or stored branch decisions.
- [x] Dynamic values remain tied to P-code-proven roots, and unrooted accesses, unknown semantics, and ambiguous call targets remain fail-closed.
- [x] Stack locals, stack-passed ABI parameters, pointer aliases, and serialized-address privacy are treated as separate contracts.
- [x] The plan covers telemetry, bounded performance instrumentation, schema compatibility, documentation, focused validation, and broad final validation.
- [x] The plan records that callback timing and stack offsets require empirical TTD verification rather than being assumed from a general ABI description.

## Validation Performed

- [x] Read the plan from disk and compared each requirement against the pasted task, prior edge-case reports, current contracts, current runtime dispatch, TTD API declarations, and test entry points.
- [x] Re-read the actual target-entry and mock-entry call sites during ABI implementation setup; corrected the plan to match the current pre-CALL callback boundary before modifying code.
- [x] Confirmed the review corrections are present in the plan and no implementation file has changed.
- [ ] Builds/tests intentionally not run: this review gates implementation and changes only planning artifacts.

## Areas Not Inspected

- [ ] New implementation, because it is intentionally prohibited until this plan review is complete.
- [ ] Runtime behavior of the live TTD trace, because stack offsets and callback timing must be verified as the first implementation milestone.

## Review Verdict

**Approved for implementation.** All identified plan gaps were corrected in the reviewed plan. No critical, high, or medium plan findings remain unresolved. Implementation may start in the existing worktree.
