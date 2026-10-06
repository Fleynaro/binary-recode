# Implementation Plan: Dynamic TTD Function Snapshot Coverage

## Objective and governing order

Expand the existing TTD function-snapshot pipeline in the current worktree `C:\RE\wt\ttd-snapshot-tests`. Do not create or switch worktrees. Preserve the current isolated reimplementation-testing model and its fail-closed behavior while adding dynamic control-flow extraction, normalized indirect and virtual mocks, and Windows x64 stack arguments. The required order is: finish source/history study, write this plan, critically review it, incorporate review corrections, then begin implementation.

The source study is complete and implementation has not started. This plan is the implementation contract and remains a checklist that will be updated as work proceeds.

## Concept

The snapshot is an observation of one real invocation, not a recording that replays the original function. TTD supplies the concrete executed instruction path and runtime values; the analyzed instruction and Sleigh/Low P-code explain the meaning of those values. The extractor turns that evidence into a portable input, expected output, and ordered mock contract. A generated test then runs the edited C++ function in isolation with reconstructed memory, consumes only recorded mock results/effects, and compares the function's real result and writes. The edited implementation chooses its own branches and loop counts; the snapshot must not inject original branch decisions or expected outputs into it.

```mermaid
flowchart LR
  T[Recorded TTD trace] --> E[Invocation and call-boundary index]
  E --> D[Dynamic executed instructions]
  D --> P[Sleigh / Low P-code meaning and provenance]
  P --> S[Portable JSON snapshot]
  C[Edited C++ source] --> B[Generated standalone GTest build]
  S --> R[Isolated SDK arena and ordered mocks]
  B --> R
  R --> V[Compare actual return and observable writes]
```

## Current architecture and limits found

- `core/domain/function_test_snapshot.cppm` owns portable schema-v1 values, object references, input/output paths, globals, and ordered `mockCalls`. A `mock_argument` path is already rooted by call ordinal and callee argument index. `diagnosticCallsiteAddress` is explicitly diagnostic-only.
- `core/contracts/trace_test_snapshot.cppm` sends decoded target instructions plus a per-target list of statically discovered direct call targets. It has no shared dynamic function catalog or ABI-location abstraction yet.
- `services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm` builds a static p-code plan and rejects ordinary branches/calls in pointer-bearing bodies. `trace_test_snapshot_model.cppm` captures only positions 0–3 from RCX/RDX/R8/R9 or XMM0–3. `trace_test_snapshot_replay.cppm` already uses TTD call/return callbacks, an execute watchpoint, per-thread recursive frame depths, and a second pass to reject concurrent writes.
- The TTD 0.9.5 contract exposes executed instruction addresses and a read-only thread view with position, registers, stack pointer, and thread-local memory queries. The call callback identifies a call by its instruction and fallthrough and points at that instruction; it does not directly carry a normalized callee identity. Callback ordering, register/memory timing, and stack argument offsets must be verified with a compiled TTD fixture before relying on them.
- `sdk/patch/snapshot_test_runtime.cppm` dispatches typed `function_reference` calls against the next ordered expectation and checks arguments/results/effects. The C++ template already accepts a parameter pack, but captured snapshot ABI data and runtime validation are currently limited to four positions. `snapshot_test_context.cppm` only dispatches stable direct references.
- The paired `re-vscode/extension/src/runtimePatchTransform.ts` rewrites known named `FUN_*`/`DAT_*` references but currently does not turn arbitrary function-pointer or virtual-call expressions into isolated dispatch.
- Existing production RPC integration tests verify extracted JSON from a real trace, while SDK tests exercise generated-test runtime behavior separately. They do not yet verify the whole trace → RPC → generated project → compiled GTest chain.

## Required invariants

- [ ] Execute only the edited target implementation during isolated tests. Never call the original target or original callee as a fallback.
- [ ] Capture only values observed at a real invocation boundary. Do not use expected return/output bytes to repair execution or force a branch.
- [ ] Classify bytes by last relevant owner: entry input read before a target-owned write, target-owned output, caller-visible mock effect, or supported module global. Reject unexplained provenance.
- [ ] Keep mock callees opaque in the test. Their ordered portable records include normalized identity, actual ABI arguments, observed result/completion, and only effects needed by the caller.
- [ ] Preserve object identity, interior aliases, null edges, pointer chasing, and relocation independence. Never serialize original process pointers, stack addresses, vtable addresses, or absolute call destinations as identity.
- [ ] Keep target stack locals out of the snapshot object graph. A stack-passed ABI parameter is a parameter location, not automatically a modeled memory root. If a target-local address escapes, support only a provable, portable call-argument effect; otherwise reject it.
- [ ] Treat branch/loop instructions as observed path evidence. Do not record branch choices as test instructions. A changed implementation's return, writes, mock order/identity, or call arguments must expose the tested regressions.
- [ ] Retain recursion-safe per-thread invocation and call pairing, deterministic call ordinals, bounded allocations, hermeticity checks, telemetry, and actionable fail-closed diagnostics.
- [ ] Keep the JSON schema backward-compatible; make any required additive field optional on read, deterministic on write, validated, and covered by schema tests.

## Implementation checklist

### 1. Build reusable ABI-location and call-boundary evidence

- [x] Introduce one documented Windows x64 positional-argument locator used for both target-entry and mock-call capture. It models positions 0–3 as GPR or XMM according to the positional slot and positions 4+ as eight-byte stack slots, including mixed floating/integer signatures. Stack roots are normalized by argument ordinal and object identity, never by the original stack slot address.
- [x] Express stack locations relative to a named TTD boundary, not an unlabelled `RSP` offset. Compiled TTD evidence established that the production `CallReturnCallback` context already has callee-entry stack shape: argument five is at RSP+0x28, with later positions in eight-byte slots. The pure locator also models pre-CALL RSP+0x20 for callers that need that shape. Invalid boundary, width, and arithmetic overflow are rejected; non-Windows-x64, aggregate, varargs, and unreadable-memory cases fail in the existing ABI/replay validators.
- [x] Add small pure tests for ABI locations (0–3, 4, 5, 8, mixed XMM/GPR, invalid size, and offset overflow) independent of TTD.
- [ ] Build a compiled Windows x64 fixture containing 5/6/8-argument targets and mock callees, including mixed float/integer slots, pointer aliases, null, and a pointer with a nested object. Confirm observed values match compiler ABI behavior in an actual TTD replay.
- [ ] Record callback position, thread, program counter, stack pointer, and relevant stack bytes in bounded test diagnostics only; do not add raw addresses to production telemetry or JSON.

### 2. Replace linear memory proof with invocation-specific dynamic execution

- [ ] Keep static decoding and ABI/type validation, but stop requiring every p-code instruction in a decoded body to execute or appear in linear order. Pre-index decoded instructions by stable module-relative address and reuse that index across targets/invocations.
- [ ] Add a dynamic instruction observer driven by TTD execution events, restricted to active target invocation intervals. Verify the event's instruction address and state timing against the actual TTD fixture before capturing memory or arguments.
- [ ] Interpret the supported Low P-code operations for each executed instruction in execution order, retaining concrete value plus provenance for register/temporary values. Use the trace for concrete values and P-code for address/dataflow meaning; do not build High P-code, decompiled CFG IR, or a whole-program symbolic executor.
- [ ] Derive effective addresses at runtime and associate accesses only with a proven function argument, nested pointer object, direct module global, or active mock argument. Enforce object bounds, signedness, overflow, alignment constraints where relevant, and a configured maximum allocation size.
- [ ] Track byte ownership and read-before-write dynamically. A read before any write owned by the target becomes input using bytes from the invocation-entry position; a target store becomes output using bytes from the completion position; bytes changed by an opaque call become a mock effect only when the caller subsequently observes them. Preserve call/global effects and read/write overlap without duplicating or misattributing bytes.
- [ ] Rebuild aliases and nested pointer edges from concrete observed values while persisting only object IDs and relative paths. Do not promote an integer to a pointer without p-code proof. Do not include target-local stack data in entry inputs/outputs.
- [ ] Support the observed path through conditional branches, both branch outcomes across invocations, loops with zero/one/many iterations, nested loops, dynamic array offsets, pointer chasing, and loop-carried values. Include loop-carried mock calls and effects read by the caller before a later branch. Reject executed unsupported P-code, unresolved effective addresses, invalid paths, unmodeled calls, and unsupported exits with the exact instruction/operation context.
- [ ] Preserve untouched alternate paths as ordinary edited-function behavior. Add positive and negative implementations whose wrong branch/loop must fail through output or mock-contract comparison, rather than a stored branch decision.
- [ ] Build one shared trace-wide invocation/call index, then replay the sorted union of selected invocation intervals (merging overlaps across targets) for dynamic extraction. Restrict hermeticity audit work to the shared selected interval/range union where the TTD API permits it. Do not replay the full trace separately per function or invocation. Measure replay count, selected interval span, callback/decoded-instruction counts, and temporary memory.

### 3. Normalize dynamic direct, indirect, and virtual calls

- [ ] Extend the trace-side function catalog so a concrete call destination can be resolved once to an exact analyzed function entry and stable `(module, RVA)` identity with a verified callable ABI. Reuse the catalog across targets; do not issue one symbol/function query per observed call.
- [ ] At each dynamic call boundary, obtain the actual destination from validated P-code/TTD execution evidence and reconcile it with the executed callee entry. Support direct, register-indirect, memory-indirect/function-pointer, and virtual dispatch when the destination maps unambiguously to a same-image or otherwise supported module function.
- [ ] Record calls in dynamic order, with distinct call ordinal and per-callee occurrence. Permit one static callsite to select different concrete callees across invocations and permit repeated/looped calls. Keep dynamic callsite absolute address diagnostic-only; add a stable callsite identity only if the runtime contract needs it.
- [ ] Capture mixed register/stack arguments through the shared ABI locator, scalar/XMM result or a p-code-proven normalized object pointer, normal completion, and only caller-visible writes. Keep recursive call/return pairing tied to the dynamic frame, not return address alone.
- [ ] For indirect/virtual source dispatch, implement the smallest typed SDK/transform abstraction that maps an executed edited function pointer or selected virtual-table slot through a generated registry of edited callable addresses to a stable `TargetAddress`. The abstraction must validate that normalized identity against the next ordered expectation and actual arguments, and must not invoke the supplied machine address in snapshot mode. Wrap the live callable lazily so non-snapshot behavior still invokes it. Unregistered pointers fail closed. Never persist an original vtable/function pointer in JSON.
- [ ] Ensure a wrong virtual target, wrong occurrence/order, wrong argument, missing call, or unexpected additional call fails clearly. If destination identity or ABI cannot be established, fail closed with target RVA, callsite RVA, P-code op, operand/provenance category, and the missing evidence (sanitized from telemetry).
- [ ] Cover changing targets at one callsite, function-pointer calls, an actual compiled C++ virtual-dispatch fixture with distinct registered overrides, repeated/branch/loop dispatch, polymorphic Player/NPC-style targets, mixed stack-argument mocks, and a composite recursion + dynamic CFG + indirect dispatch + stack-argument scenario.

### 4. Extend snapshot serialization and the isolated SDK runtime

- [ ] Update domain/contract validation and JSON serialization only as required for stable indirect-call matching; retain deterministic v1 compatibility for old direct-call snapshots.
- [ ] Reconstruct stack-passed target inputs through the positional ABI locator, preserving scalar bytes and pointer-object aliases without storing stack addresses.
- [ ] Extend the SDK reference/context dispatch only for typed indirect/virtual references. During isolated execution, resolve the expected stable identity from the reference/edited-function registry and consume one ordered mock; never dereference/call an original address. Outside the snapshot scope, preserve existing live call behavior.
- [ ] Keep return and output checks strictly post-execution. Do not write expected return/output values into the target's storage; write only the explicit effects of a dispatched mock at that mock call boundary.
- [ ] Validate mock argument bytes and pointer aliases for register and stack positions, effects before a later branch, null/nested paths, extra/missing calls, wrong identities, type/width mismatches, and repeated invocations.
- [ ] Retain backward-reading tests for existing schema-v1 snapshots and reject malformed, duplicate, ambiguous, out-of-order, or nonportable new metadata.

### 5. Add layered fixtures and the full production-chain regression

- [ ] Add focused Low P-code/extractor tests for branches, loops, pointer paths, memory ownership, mock effects, and fail-closed unsupported semantics. Keep helpers/comments clear and test each contract at the narrowest layer.
- [ ] Add SDK/runtime tests for target stack arguments, stack mock arguments, mixed XMM/GPR arguments, aliases/null/nested objects, changing indirect targets, and virtual identity checks. Include deliberately wrong implementations and assert they fail for the expected result/call reason.
- [ ] Extend the analyzer fixture with compiled branch/loop, function-pointer, polymorphic virtual, recursive, and >4-argument cases. Record/reuse a deterministic TTD trace containing those invocations; document how it is produced and avoid committing machine-specific absolute paths or secrets.
- [ ] Extend `BackendServiceIntegrationTest` to invoke `traceTestSnapshot/create` on that trace through the production RPC and inspect normalized JSON records and absence of raw addresses.
- [ ] Add a production-chain harness that takes the RPC-created JSON, generated/edited C++ source, and SDK CMake project, compiles the standalone GoogleTest executable, and runs it. Verify correct code passes and each intentionally incorrect branch/dispatch/output implementation fails. Existing separate RPC JSON tests and SDK unit tests alone do not satisfy this criterion.
- [ ] Exercise the live extension-host backend using `runtime/rpc/rpc-agent.bat discover` and the documented RPC API when the intended worktree instance is available; select it explicitly and record the operation/trace IDs without exposing bearer tokens. If no live instance exists, record that limitation and still run the production backend RPC integration path.

### 6. Telemetry, docs, and performance

- [ ] Add aggregate/stage spans and bounded structured attributes for dynamic indexing, target invocation extraction, dynamic-call resolution, ABI stack capture, and final status. Propagate operation context. Never emit raw instruction bytes, memory values, function-argument contents, process pointers, full paths, or request/response payloads.
- [ ] Add telemetry/context tests if the changed worker/RPC boundaries alter context propagation. Keep per-instruction callbacks free of artificial spans/logging and avoid high-cardinality labels.
- [ ] Update `services/debugger/win_ttd/analysis/README.md`, `docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md`, and `sdk/patch/README.md` with the dynamic observation boundary, ABI stack layout, indirect-call identity routing, example JSON, supported cases, and honest remaining limitations.
- [ ] Update relevant analyzer fixture/test instructions and extension transform docs/tests if the indirect-call source transformation changes.
- [ ] Measure the real trace before and after: total replay passes, extraction duration, number of selected instructions/invocations, temporary memory, and JSON bytes. Keep work proportional to the shared trace/index plus selected active intervals, not targets multiplied by full trace length.

## Test matrix

| Layer | Positive cases | Required negative evidence |
|---|---|---|
| Pure ABI | positional registers, XMM slots, argument 4+, mixed slots, pointer aliases/null | overflow, unknown convention, aggregate/varargs, unreadable stack slot |
| P-code/extractor | both branch outcomes, empty/nonempty/nested loops, dynamic indexes, linked objects, target writes, globals, loop-carried call/effect observed before a later branch | unsupported op, unrooted access, out-of-bounds path, missing/ambiguous boundary |
| Mock replay | direct and dynamic indirect destinations, changing virtual overrides, recursion, repeated/looped calls, effects read after return | wrong target/order/args, extra call, ambiguous destination, nonportable module |
| SDK | >4 target/mock args, mixed scalar/XMM/stack values, arena aliases and effects | original-pointer fallback blocked; bad return/output/call cannot pass |
| RPC/generated GTest | trace → production RPC → JSON → compiled generated source → GTest; both recorded paths and recursive/stack-argument fixture | deliberately wrong branch, virtual override, output, or mock identity fails |
| Regression | old direct-call, globals, recursion, pointer graph and schema-v1 fixtures | old malformed snapshots remain rejected |

## Validation sequence

1. Verify test registration and run pure ABI, SDK/runtime, P-code, and TTD extractor filters through the repository's `build.bat` wrappers.
2. Run the RPC integration filter with `TTD_TEST_TRACE` pointing at the owned deterministic fixture recording; verify JSON path identity and generated GTest compile/run, including expected failing mutations.
3. Run `runtime/rpc/rpc-agent.bat api` and `discover`, then invoke the production endpoint on the explicitly selected matching worktree instance if available. Save sanitized operation/trace identifiers and results in the execution report.
4. Run format and static analysis through repository wrappers: affected module format wrapper and read-only `tidy.bat <module> --check`; run the paired extension formatter/linter/test commands for changed TypeScript.
5. Run the broad native build/test workflow required by repository policy after focused tests pass. Do not run VS Code UI/E2E tests; this task requires native/RPC/generated-GTest production-path validation, not UI automation.
6. Review all diffs, schema compatibility, comments/docs, telemetry privacy, status, and report. Record exact command, exit status, duration, retries, environmental failures, and skipped checks.

## Risks and containment

- TTD execute callbacks expose a position and thread-local state, but the exact before/after timing for memory stores and call stack slots must be measured. The ABI and dynamic evaluator work must remain behind evidence-backed boundary helpers; ambiguous callback timing is an unsupported case, not a guessed offset.
- P-code memory semantics are instruction-specific and not every operation will be supported. The interpreter must preserve unsupported-op diagnostics and bound work. Avoid implementing a general decompiler or whole-program symbolic engine.
- Indirect/virtual calls are the largest SDK/frontend boundary change. Require stable edited-function registration and ordered identity checks before claiming virtual-call support; never fall back to a function pointer while snapshot mode is active.
- A full trace and generated project build can be expensive. Use narrow fixture traces and focused filters during iteration, then reserve one broad final pass. Measure rather than repeat the broad workflow.
- The local extension-host RPC instance or an appropriate TTD trace may not be available. Discover first; use repository integration coverage as a fallback and report any live-instance limitation rather than claiming unperformed validation.

## Implementation status through 2026-10-05

- [x] Added a shared named-boundary Windows x64 positional locator and pure tests for register/XMM positions, fifth/sixth/ninth positions, stack offsets, bad widths, invalid boundaries, and overflow.
- [x] Added real TTD evidence for mixed six-position target and direct-mock calls, including a stack-passed pointer, and retained SDK variadic calls beyond four positions.
- [x] Added observed branch, zero/one/many loop, nested-loop, repeated-call and indirect-destination coverage, plus a bounded instruction-local Low-P-code interpreter for concrete effective addresses and bytes on the TTD-observed path. Successfully interpreted memory accesses are reconciled with static proof ranges. This does not yet carry provenance across the full trace or rescue failed static root proofs; pointer-chasing and loop-carried provenance coverage remain incomplete.
- [x] Added real TTD virtual-dispatch evidence for a single indirect callsite selecting two concrete overrides, with a receiver object, no serialized vtable pointer, caller-visible state effects, and checked return values.
- [x] Added SDK identity-taking indirect and virtual-member helpers and negative tests for wrong module/RVA.
- [x] Ran one production `traceTestSnapshot/create` RPC integration from a recorded analyzer fixture through normalized JSON and `SnapshotTestRuntime`; the correct callback reimplementation passed and an intentionally incorrect one failed.
- [x] Added eight-position target and direct-mock capture evidence to the compiled analyzer fixture and exercised it through production `traceTestSnapshot/create`, JSON parsing, generated SDK test compilation/execution, and a deliberately incorrect implementation. Full stack pointer/null/nested cases beyond the existing pointer-graph fixtures are still pending.
- [x] Added a path-sensitive branch/mocking regression: deferred effect bytes are read from the saved TTD mock-return boundary after the observed path produces memory ranges; the executed-call path records the expected mutation and the call-skipped path has no mock record.
- [x] Updated the snapshot lifecycle, analysis README, SDK README, and RPC API reference to describe the implemented paths and remaining provenance/identity limitations.
- [x] Discovered that the only live RPC backend belongs to `C:\RE\re`, not the requested worktree; did not mutate it. Ran the current-worktree production RPC integration test instead.
- [ ] Add a runtime-only registry mapping stable callee module/RVA identities to edited callable/virtual-slot selections, then reject mismatches before consuming a mock. Current generated-source metadata has no such callable registry; generic calls only validate order/arguments, while caller-supplied `TargetAddress`/`function_reference` routes validate identity. The restored indexed callback-table fixture now captures and checks the actual terminal indirect-tail callee RVA from TTD, but this original-code identity capture does not map an edited virtual/function-pointer selection. See the evidence and minimum metadata contract in [`2026-10-06_00-27-59_ttd-function-pointer-identity.md`](2026-10-06_00-27-59_ttd-function-pointer-identity.md).
- [ ] Complete concrete Low-P-code value/provenance interpretation for dynamic addresses, arrays, pointer chasing, null/nested/alias roots, arbitrary loop-carried values, and mock effects across later branch decisions. A bounded slice now carries one statically rooted pointer through checked constant `PTRSUB`/`PTRADD` facts and a real nested-loop fixture's fixed six-access P-code contract; static root discovery now runs before branch/static-memory analysis selection and per-invocation proof retains that verified root while reconstructing an inferred register slot from the validated Windows x64 ABI plan. The real `snapshot_damage` TTD/RPC test verifies both the non-null object mutation and null early-return branches. A valid XOR-reconstructed but unrooted address remains rejected. Arbitrary iteration counts and concrete register values across callback boundaries are still unsupported; see [`2026-10-06_00-22-25_dynamic-pcode-provenance-slice.md`](2026-10-06_00-22-25_dynamic-pcode-provenance-slice.md).
- [ ] Extend stack argument coverage to stack-pointer alias/null/nested-object mock cases and a recursion + dynamic CFG + virtual dispatch + stack-argument composite. Extraction and SDK separately cover a stack-rooted pointer graph and a scalar stack mock; the eight-position scalar target/mock fixture passes the production RPC/generated SDK path.
- [ ] Complete the standalone generated GoogleTest coverage for stack-pointer/recursion/virtual composites and wrong virtual override/mock identity. The production RPC/JSON/standalone-GTest test for `snapshot_damage` passes with two captured branches, the correct object update, and expected failures for both wrong-branch and wrong-output implementations. A separate fresh-trace production RPC/generated-GTest test now verifies the restored indexed callback table's per-index callee identity and scalar results; virtual-override and identity-mutation negatives remain unimplemented.
- [ ] Run a usable clang-tidy analysis over changed C++ module sources. The root `build.bat all --test` now passes 58/58 CTest targets. The `tidy.bat debugger --check`, `tidy.bat rpc --check`, and `tidy.bat analyzer --check` wrappers all exited successfully but skipped module consumers because they cannot pass MSVC `.ifc` imports to clang-tidy (debugger: 0 files/39 skipped, RPC: 2 files/86 skipped, analyzer: 0 files/171 skipped). Module-level static-analysis coverage remains unresolved.

## Critical self-review status

- [x] Plan reviewed against the user attachment, prior task review findings, TTD API, source contracts, and repository instructions.
- [x] Review findings incorporated; independent review report written at [`review/2026-10-05_13-36-26_dynamic-snapshot-plan-review.md`](review/2026-10-05_13-36-26_dynamic-snapshot-plan-review.md).
- [x] Implementation authorized to start only after the review artifact is complete and no blocking plan gap remains; review verdict approved implementation.
