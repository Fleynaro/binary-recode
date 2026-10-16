# Ten Realistic Boundary Integration Tests for Global DFG

This is a test-design proposal based on commit `9d0cb2c1a61eaffa34f7b2925780bd424fffb0d5` (2026-10-13). The investigation inventoried 18 ordinary integration cases, one large class-recovery integration case, and 85 unit/contract cases. The scenarios below have not been implemented or executed; source observations describe risks, not confirmed failing tests.

The aim is to find mistakes in common binary patterns with small, auditable fixtures. Existing tests already cover register and RAX transit, sequential mixed register returns, implicit recursion, local register overlaps, XMM lane composition, fifth stack arguments, guarded contexts, and residual indirect targets. Repeating those fixtures with different constants would add little value. These proposals combine mechanisms at boundaries where existing coverage is weaker.

## Selection and Acceptance Rules

- Build graphs only from canonical Low P-code, decoded flow, explicit machine-effect profiles, and installed call targets. Source sketches explain the fixture and never supply semantics to the analyzer.
- `CALL` contains its actual target operand. Do not add prototype-derived argument/result operands or artificial `COPY RAX, RAX` operations just to expose transit state.
- Compare symbolic producer identities, byte ranges, guards, call-site provenance, and traversal edges. Constant folding is not a prerequisite: an ADD result may stay an operation-output reference.
- Separate correctness from precision. An exact answer contradicted by a feasible path is a correctness failure. Explicit Unknown at a documented unsupported boundary is acceptable conservative behavior, but should be recorded as a precision limit. In a fully modeled straight-line case, unnecessary Unknown is a precision regression or missing feature, rather than permission to weaken the test silently.
- Every case gets semantic assertions before snapshot comparison, a call graph at the beginning, local CFG/DFG diagrams, and backward/forward traversal graphs at the end. Class-recovery cases also get a separate evidence/layout report and an independent source-model oracle.
- Priorities below rank implementation value and expected defect exposure on a 1-10 scale. They are not severity scores for reproduced bugs.

| ID | Priority | Proposed GoogleTest name | Main risk |
|---|---:|---|---|
| BT-01 | 10 | RepeatedCallsitesKeepArgumentsAndReturnsSeparate | Crossing two dynamic contexts of the same local callee graph |
| BT-02 | 10 | UnreachableCalleeExitsDoNotPolluteReturnOrMemory | Treating a dead terminal block as a real callee exit |
| BT-03 | 10 | OutParameterWritesRespectKnownAndUnknownAliases | Reusing stale caller memory after a pointer-based callee STORE |
| BT-04 | 10 | OverwrittenSelfLinkKeepsDistinctObjectProvenance | Treating a constructor self-link as a permanent object identity |
| BT-05 | 9 | ConditionalRaxWriteKeepsPreservedPathSeparate | Losing or incorrectly widening the callee path that preserves incoming RAX |
| BT-06 | 9 | PartialAlCalleeWritePreservesCallerHighBytes | Forgetting caller-provided bytes in a partial callee output |
| BT-07 | 9 | ReusedFifthArgumentSlotsFollowRbpFrameAliases | Mixing stack-slot lifetimes or frame-pointer coordinates |
| BT-08 | 9 | TailAdjustorThunkPreservesArgumentsAndReturnFrame | Adding a normal call frame to a tail branch or losing an adjusted receiver |
| BT-09 | 9 | CommonAllocatorDoesNotEstablishNestedTypeIdentity | Promoting a common allocation/helper target into exact pointee-type equality |
| BT-10 | 8 | LoopCarriedCalleeMemoryUpdateRetainsZeroAndRepeatedPaths | Collapsing a memory recurrence or traversing it without a finite boundary |

## BT-01: Two Callsites, One Callee, Different Inputs and Returns

**Typical binary pattern:** one arithmetic/helper method is called twice in the same function, with its first result saved across the second call.

```text
caller:
    RCX = 0x111
    CALL helper
    R12 = RAX
    RCX = 0x222
    CALL helper
    R13 = RAX
    RAX = R12 + R13
    RETURN
helper:
    RAX = RCX + 1
    RETURN
```

Use two functions, two distinct call-site identities, and one installed helper graph. The helper must not consume the saved-result registers. No register self-copies are inserted in the helper.

**Assertions:** `resolve_call_input` at the first call reaches only `0x111`, and at the second only `0x222`. Both call outputs may reference the same helper ADD operation, but their incoming binding and caller continuation must remain call-site-specific. Backward traversal from the saved first result reaches its first argument and first CALL; it must not reach the second argument or second call-result path. The second result obeys the symmetric rule. Traversal from the final sum deliberately includes both paths.

**Reports:** the call graph has two separately labelled edges to the same callee. Include traversal origins for both saved results and the final sum, rather than trusting a single union graph.

**Coverage gap:** [SlicesMatchCalleeOutputToCallerContinuation](global_dfg_tests.cppm#L1639) checks one call. [CrossReturnContextsKeepCallerGuardsMatched](global_dfg_tests.cppm#L1695) checks different caller functions. [SequentialCalleeCallsImplicitlyForwardRax](global_dfg_integration_tests.cppm#L826) uses different callees and intentionally transfers state between them. None is the repeated-callsite isolation scenario above.

**Source area:** [matched traversal frames](../src/global_dfg_service.cppm#L4280) and call-effect/entry expansion.

## BT-02: A Dead Return Block Must Not Be a Callee Exit

**Typical binary pattern:** decoded function ranges contain a skipped block, an obsolete/cold fragment, or bytes after an unconditional transfer. A supplied decoded block does not automatically become executable.

```text
callee entry: BRANCH live
dead:
    RAX = 0xdead
    STORE [global_cell], 0xdead
    RETURN
live:
    RAX = 0x11
    STORE [global_cell], 0x11
    RETURN
caller:
    CALL callee
    saved = RAX
    loaded = LOAD [global_cell]
```

All branch destinations and fallthrough facts are explicit. There is no reachable predecessor edge to the dead block. Keep its operations in the input and rendered local graph so the test checks reachability, rather than deleting the problematic evidence.

**Assertions:** call-output queries for both RAX and the memory cell contain the live producer and no dead producer. An `unreachable`-guarded dead value must not survive as a real return alternative. Dead instructions do not contribute to caller backward traversal or to effective input summaries. A backward slice bound to the caller result must exclude the dead constant, dead STORE, and dead RETURN. The live STORE can be the reaching memory producer.

**Reports:** label the dead block and show the CFG path that bypasses it. The caller traversal should make the excluded dead origin visually apparent.

**Coverage gap:** [UnreachableInputReadDoesNotAffectSummary](global_dfg_tests.cppm#L949) protects local input-use summaries, not cross-function returned registers or memory.

**Source observation:** [resolve_function_exit_locked](../src/global_dfg_service.cppm#L3608) enumerates blocks without successors; the [memory call-output path](../src/global_dfg_service.cppm#L3825) has a similar terminal-block loop. This is a high-value place to verify that reachability is enforced. A failure has not been reproduced in this investigation.

## BT-03: Out-Parameter STORE, Caller Reload, and Alias Uncertainty

**Typical binary pattern:** a setter or output-parameter function writes through its pointer argument, then its caller reloads the same field.

```text
setter(RCX):
    STORE [RCX + 0x20], 42:4
    RETURN
caller:
    STORE [p + 0x20], 10:4
    RCX = q
    CALL setter
    result = LOAD [p + 0x20]:4
```

Use a complete installed setter body and three small subcases: (a) `p == q`, established by the exact same concrete address; (b) known disjoint concrete addresses; (c) q is an unresolved incoming pointer and may alias p. Keep the address and contents queries distinct.

**Assertions:** in (a), the setter STORE is the expected new producer; the old caller STORE must not be an exact post-call result. In (b), the known-disjoint STORE must not be reported as writing p's field. In (c), the result must include uncertainty about the setter effect; an unchanged old value may survive only as a possible alternative, never as a complete must result. The precise cases also expose any missing argument-to-memory substitution as a precision gap.

**Traversal:** backward from the caller LOAD follows memory content through the setter STORE and its call-bound RCX. Forward from the setter's stored value reaches the caller reload for the aliasing case. An address-only dependency is insufficient evidence that the content was traced. The disjoint control must not acquire a must-alias memory-content edge.

**Coverage gap:** [KnownCalleeStoreInvalidatesCallerMemoryValue](global_dfg_tests.cppm#L2333) and [OverlappingCalleeStoresComposeCallerMemoryBytes](global_dfg_tests.cppm#L2053) use explicit addresses; [DynamicStoreAddressRemainsUnknownForAbsoluteRead](global_dfg_tests.cppm#L2503) is local. The missing combination is a symbolic callee receiver grounded by a specific caller.

**Source area:** [memory resolver](../src/global_dfg_service.cppm#L2608), [call memory effects](../src/global_dfg_service.cppm#L3688), and `resolve_call_input`.

## BT-04: A Self-Link Initialized by a Constructor Is Later Overwritten

**Typical binary pattern:** an intrusive-list sentinel, owner/back pointer, or graph node initially points to itself and later points to another object.

```text
constructor(p):
    p->type = 1
    p->link_0x28 = p
method(p, q):
    p->link_0x28 = q
    if p->type == 1:
        linked = LOAD [p + 0x28]:8
        value = LOAD [linked + 0x50]:4
```

p and q are distinct machine roots. Include a caller that supplies different concrete addresses where needed to prove they are different instances. The constructor is included in the same recovery request. q may belong to a distinct layout/family; its source name is not analysis input.

**Assertions:** the method's link LOAD is sourced from the q assignment, rather than the constructor's earlier self assignment. The `+0x50` access belongs to the object reached through the pointer chain `[0x28]`, not automatically to p at root offset `0x50`. p's discriminator does not prove q's discriminator. The recovery result preserves the nested path or explicitly reports unresolved ownership; it must not rebase the access merely because some constructor once stored p at that offset. Correct recursive layout relationships remain allowed for accesses whose self identity is actually proven.

**Traversal:** start at the loaded link and final loaded field. Backward traversal reaches the later q STORE and q binding; the self initialization must not be the sole must producer. The class report displays the owner path and evidence provenance beside the recovered offset.

**Coverage gap:** [current self-reference assertions](simple_class_recovery/class_recovery_integration_tests.cppm#L1797) cover initialization and dereference while the self relation stays intact. They do not overwrite that relation before the dereference.

**Source observation:** [self-pointer evidence collection](simple_class_recovery/class_recovery.cppm#L653) records the relation by family/field; [self-pointer rebasing](simple_class_recovery/class_recovery.cppm#L702) later uses it across collected evidence. The proposal specifically tests its lifetime and ownership assumptions.

## BT-05: One Callee Writes RAX on One Exit and Preserves It on Another

**Typical binary pattern:** a machine-state helper or optimized routine conditionally updates a register, with an early return on the other path.

```text
caller:
    RAX = 0x1111
    RCX = flag
    CALL maybe_update
    saved = RAX
maybe_update:
    if RCX != 0: RAX = 0x2222
    RETURN
```

The unwritten path has no COPY, synthetic result operand, or local RAX use. This is a machine-state test, not a claim about a C function returning an uninitialized source variable.

**Assertions:** the writing exit reaches `0x2222` under the writing guard. The other exit does not justify either an unconditional `0x2222` or unconditional preservation. The precision target is the caller's `0x1111` rebound under the nonwriting guard. If the current resolver retains Unknown for that implicit-entry exit, record that explicitly as its documented precision limit; do not accept an exact contradiction or silently erase the path.

**Traversal:** backward from the caller call-effect result shows the two different origins/remaining frontier. Forward from the old caller RAX must not cross the branch that replaces it as an unchanged full-register value.

**Coverage gap:** [MultipleTargetsJoinPreservedAndExactWriteEffects](global_dfg_tests.cppm#L1879) joins two target functions. This case requires path-specific preservation inside one callee body. Existing return-transit reports have one relevant modeled return state.

**Source observation:** [callee exit rebinding](../src/global_dfg_service.cppm#L4006) currently distinguishes concrete definitions from local-entry exit values. This case measures where conservative fallback loses a caller binding.

## BT-06: AL Is Written in the Callee; the Other Seven RAX Bytes Come from the Caller

**Typical binary pattern:** byte status/flag operations preserve the remaining register bytes. This differs from x64 EAX zero extension.

```text
caller:
    RAX = 0x1122334455667788
    CALL byte_update
    saved = RAX
byte_update:
    AL = 0xaa
    RETURN
```

Supply an explicit machine-effect rule for the AL slice: one byte at the RAX offset, full range eight bytes, `preserve_unwritten_bits`. A second subcase omits that rule as a conservative control. The full numeric reference is `0x11223344556677aa`, but assertions should follow composition producers rather than require constant folding.

**Assertions:** with the rule, the returned composition contains the callee AL definition and the caller's preserved upper seven bytes. It is not the old full RAX and is not a zero-extended byte result. Without the rule, the full value remains explicitly uncertain. A raw `RETURN` has no invented RAX operand.

**Traversal:** backward from the caller's full RAX result follows both producers and crosses callee entry for the preserved component. Forward from the caller seed reaches only its surviving bytes; the AL definition reaches the final composition.

**Coverage gap:** [PartialEaxCallOutputNeedsExplicitWriteRule](global_dfg_integration_tests.cppm#L2734) tests zero extension, which needs no caller high-byte input. [XmmSecondFloatLaneMemoryRoundTrip](global_dfg_integration_tests.cppm#L2465) tests local preservation, not a partial callee return with caller components.

## BT-07: RBP Alias, Callee Prologue, and Two Lifetimes of the Fifth-Argument Slot

**Typical binary pattern:** a frame-pointer function uses one outgoing stack slot for successive calls and the callee reads it after reserving its own local frame.

Use Win64 with an explicit eight-byte return-address mapping. The caller copies its entry RSP to RBP, reserves `0x40` bytes, and writes argument five at `[RSP + 0x20]`, equivalent to `[RBP - 0x20]`. The first call receives pointer p and the second receives pointer q through the same address. A callee reserving `0x30` bytes reads its incoming fifth slot at `[RSP + 0x58]`, which corresponds to its entry `[RSP + 0x28]`. Include balanced local-frame restoration and a clearly modeled frame re-establishment before the second call if needed to isolate slot reuse from SP-return precision.

**Assertions:** each call binds to its own most recent STORE, not the first STORE in the function or a nearby saved-register/local slot. Equivalent RBP/RSP expressions denote the same bytes. The callee's prologue is counted once. Distinct preserved return snapshots let the test verify both call lifetimes. A path-dependent/unproven SP transform must yield explicit Unknown rather than a guessed slot.

**Traversal:** selected callee pointer/data values trace backward to the appropriate first or second caller STORE. The call-site-bound graph must not connect both values to one slot lifetime unconditionally.

**Coverage gap:** [StackFrameAdjustmentWithRawLoadStoreCopy](global_dfg_tests.cppm#L2770) covers constant RSP adjustment and [FifthStackPointerTransitsAcrossThreeFunctions](global_dfg_integration_tests.cppm#L2976) covers raw stack transit. There is no RBP alias or reused outgoing slot integration case.

**Source area:** [stack expression normalization](../src/global_dfg_service.cppm#L3171) and frame mapping at call entry.

## BT-08: Adjustor Tail Thunk, Fifth Stack Argument, and RAX Return

**Typical binary pattern:** a C++ receiver-adjustment thunk subtracts a base-subobject offset and jumps to the real method.

```text
A:
    RCX = complete_object + 0x10
    STORE [RSP + 0x20], extra_pointer
    CALL adjustor_B
    saved = RAX
B:
    RCX = RCX - 0x10
    BRANCH real_method_C     // out-of-body tail transfer; no synthetic RETURN
C:
    object_value = LOAD [RCX + 0x20]:8
    extra = LOAD [entry_RSP + 0x28]:8
    extra_value = LOAD [extra + 0x40]:8
    RAX = object_value + extra_value
    RETURN
```

B adds no normal call frame. All flow facts and the established stack profile are supplied explicitly. The result's memory addresses should correspond to A's complete object and its fifth argument.

**Assertions:** C's receiver is the adjusted pointer; `+0x20` is relative to that receiver, not A's subobject pointer. The fifth argument has only A's normal call return-address shift; B's tail branch adds none. C's RAX result returns through B to A's continuation. No continuation inside B is fabricated after the tail branch.

**Traversal:** backward from A's returned result follows both pointer-derived loads, B's receiver subtraction, and A's stack STORE. Forward from A's receiver/stack pointer reaches C and A's actual return continuation with matched frames.

**Coverage gap:** [TailcallDoesNotPushAnotherReturnAddress](global_dfg_tests.cppm#L3097) checks a stack-input transform, not the full receiver-adjustment plus returned-value path. Existing return transit uses ordinary CALL/RETURN relays.

## BT-09: A Common Raw Allocator Is Not Proof of One Nested Type

**Typical binary pattern:** unrelated object types use the same allocation function, pool, pointer-validation helper, or factory entry.

Two separate parent families have a pointer field at `+0x10`. One calls a common raw allocator with size `0x30`, the other with size `0x40`, and each stores the returned RAX pointer in that field. Neither writes all child fields at creation. Later, one context accesses a four-byte field at child `+0x20`, while the other accesses an incompatible eight-byte field at that same offset and a separate field at `+0x30`. The allocator graph is opaque/non-type-specific; its function name is irrelevant to recovery.

**Assertions:** preserve all original field widths, parent ownership, and pointer paths. A common direct call target alone must not establish an exact common source type or unconditional field-layout equality. Separate targets, a union/alternative layout, or explicit ambiguity are acceptable policies, depending on the recovery contract. A single asserted shared layout requires additional compatible machine evidence. The design deliberately tests the distinction between returning a pointer and establishing the identity of its pointee type.

This case includes an aggregation-policy requirement; if the present result model cannot represent ambiguous pointer-target identity, that should be reported as a design/precision gap instead of mislabeling a valid local DFG as broken. Source type names and allocator size arguments remain oracle context, never hidden type hints.

**Traversal:** from each parent's stored pointer and each child field access, retain its own allocation call-site context and its distinct receiver path, even if both use one callee graph.

**Coverage gap:** the current large class-recovery fixture intentionally calls one genuine shared `XXX` constructor to join compatible partial field observations. It has no negative control where sharing a pointer-producing helper is insufficient evidence.

**Source observation:** [direct call-target extraction](simple_class_recovery/class_recovery.cppm#L51), [pointer-field identity collection](simple_class_recovery/class_recovery.cppm#L653), and [constructor-based aggregation](simple_class_recovery/class_recovery.cppm#L824) are the relevant assumption boundaries.

## BT-10: A Callee Updates Memory Inside a Loop

**Typical binary pattern:** per-element accumulation, counter updates, checksum helpers, and repeated setters called from a loop.

```text
driver:
    STORE [counter], 0:4
    i = 0
    while i < count:
        RCX = counter
        CALL increment_cell
        i = i + 1
    result = LOAD [counter]:4
increment_cell:
    old = LOAD [RCX]:4
    next = old + 1
    STORE [RCX], next:4
    RETURN
```

Use one real loop back edge, a count input, and one complete helper. Count zero has no call; positive counts have a memory recurrence through repeated dynamic occurrences of the same call site. Two small budgets, such as 128 and 512 visited states, check bounded behavior without requiring a general arithmetic-loop solver.

**Assertions:** the initial STORE can represent the zero-iteration path. A positive-count path must not be described as exact unchanged zero or as exactly one increment. The loop PHI, helper STORE, and any unresolved recurrence frontier remain visible. No proof is based solely on revisiting the same function/call site. Unknown with an explicit loop/call/state boundary is acceptable under the current documented memory-summary limit; an unconditional exact initializer or infinite expansion is not.

**Traversal:** backward from the final LOAD reaches the zero-iteration origin and the possible helper write path with their guards/frontier. Forward from the helper update follows loop-relevant consumers and the final reload. Verify that all returned edge endpoints exist in the returned node set and `visited_states` respects the configured bound.

**Coverage gap:** the irreducible-loop report is register-oriented; the array recovery fixture observes address shape; the recursion report is a call-graph cycle. None combines local loop iteration, callee LOAD/STORE, and a memory state subsequently observed by the caller.

**Source area:** [memory predecessor walking](../src/global_dfg_service.cppm#L2608), call memory-effect expansion, and bounded traversal frame/state keys.

## Implementation and Report Workflow

Implement the eight graph/service cases as a small new integration module beside [global_dfg_integration_tests.cppm](global_dfg_integration_tests.cppm), and the two recovery cases in the applied-example module at [simple_class_recovery/class_recovery_boundary_integration_tests.cppm](simple_class_recovery/class_recovery_boundary_integration_tests.cppm). Reuse [global_dfg_test_support.cppm](global_dfg_test_support.cppm) and the ordinary [report generator](global_dfg_report_generator.cppm). Keep helpers narrow so an unexpected origin can be traced to one fixture operation.

Begin with BT-02 and BT-04, which target concrete source assumptions, then BT-01 and BT-03, which protect everyday caller state. BT-09 needs an explicit ambiguity policy before an exact source-type equality assertion is added. The remaining cases stress preservation, stack/frame transforms, and bounded memory recurrence.

For each test, first run semantic assertions and inspect the generated report. A Markdown golden alone is insufficient: it can preserve a wrong graph indefinitely. Capture relevant existing query spans (`global_dfg.query.resolve_call_input`, `global_dfg.query.resolve_call_output`, `global_dfg.query.backward_slice`, and `global_dfg.query.forward_slice`) and the class-recovery run/aggregation spans where applicable. Check outcomes, graph/target revisions, state counts, and incomplete reasons; do not assert timing, unstable node counts, or an incidental number of internal spans.

Current repository instructions require the shared `tests/report_snapshots.cppm` workflow for Markdown snapshots. This worktree did not contain that module when inspected. Before implementing new snapshot ownership, bring the shared snapshot infrastructure/configuration into the worktree or resolve that branch integration gap. Keep generated artifacts under the build tree, review diffs before `--snapshot-mode=rewrite`, and finish in verify mode. This design task changes no snapshot baselines.

Use the focused `global_dfg` build mode and only the owning new cases during iteration. Broaden to the relevant existing integration cases after a service fix. Runtime registration, RPC, frontend work, large compiler corpora, concurrency stress, malformed input fuzzing, and exotic architectures are outside these ten proposals.
