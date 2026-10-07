# TTD Function Snapshot Deep Review

## Review Scope and Evidence

- Date: 2026-10-06 UTC. Reviewer: Kilo, with three independent source-audit workers and coordinator-owned experiments.
- Backend baseline: `d89348e` in the existing `ttd-snapshot-tests` paired worktree. Important predecessors: `5060eaf`, `900a086`, `82d4f3d`, `b060605`, `3ff4e74`, `fe71b63`, `ef2860f`, `81b9e79`, `65f8327`, and `21990b6`. Commit references were verified against `git log --oneline -35`, not inferred from report titles.
- Frontend baseline: `bd353ed`, following `031b51f`, `81c73e9`, and `a825a20`. Backend and frontend were initially clean. No implementation fixes were made.
- Scope: extraction service, ABI/proof/interpreter/replay/model/JSON, snapshot domain and serialization tests, real-trace extraction fixtures, production RPC target construction and selected generated-runner tests, patch SDK consumer/context, frontend transforms and test selection, recent commits, and task/plan reports.
- Product criterion: reconstruct the minimum external state needed to replay **one concrete recorded invocation**, including the actual path, calls, arguments, results, object relationships, aliases, and caller-visible effects. Do not require proof of unexecuted paths.
- Evidence labels: **Executed** means a command was run during this review. **Source-proven** means the failure condition follows directly from inspected code but its production reproduction was not executed. **Risk** means a necessary premise or propagation path remains unverified.
- Not inspected exhaustively: every TTD SDK internal, every source-generator transformation, all architecture instructions, and full interactive VS Code automation. No representative game/application corpus or frequency measurement exists. Support percentages below describe only the deliberately constructed fixture, never ordinary C++ as a population.
- Execution record: [coordinator report][execution]. Worker records: [proof/memory][proof-audit], [calls/ABI][call-audit], [consumer/frontend][consumer-audit].

## 1. Executive Summary

**No: this implementation cannot yet snapshot and reliably test almost any ordinary C++ function observed in TTD.** It is a working, thoughtfully tested **bounded snapshot slice**, not the general dynamic system in the requirement.

The work is not superficial. Real trace callbacks support branches, back edges, repeated instructions, nested pointer reads, positional stack arguments, direct scalar recursion, same-image indirect calls, explicit-receiver virtual dispatch, and narrow tail calls. End-to-end tests demonstrably build standalone edited C++ tests without launching the original PE, and deliberately wrong final values fail.

However, the extraction pipeline is still fundamentally:

```text
analyzed whole-function instruction inventory + typed candidate inventory
    -> whole-function admission checks
    -> static plan or dynamically observed path
    -> execution-ordered pointer-provenance proof
    -> rebuild entry object graph from the plan
    -> check observed memory against that plan
    -> synthesize mocks and final outputs
```

It is **not yet** simply executing a concrete instruction stream and incrementally discovering normalized state. The concrete interpreter is mostly a source of memory observations; symbolic/root proof remains the admission authority. Its presence does not remove the static verifier.

Highest-impact problems, in severity order:

| ID | Severity | Summary | Evidence |
|---|---|---|---|
| H01 | high | Mock post-state can overwrite a wrong target computation without checking pointee pre-state consumed by the callee. | Synthetic consumer false pass executed; production fixture already demonstrates missing callee pointee inputs. |
| H02 | high | Tested non-static member functions with implicit `this` are categorically rejected. | Source-proven target ABI gate. |
| H03 | high | Direct hidden-`this` callee effect ordinals use a different signature than replay. | Source-proven index mismatch; no production regression executed. |
| H04 | high | Hidden-`this` direct-tail validation can index beyond the raw parameter vector. | Source-proven unchecked indexing after receiver insertion. |
| H05 | high | Unexecuted instructions and callees still reject valid concrete invocations. | Source-proven pre-replay whole-function gate. |
| H06 | high | Pointer graph mutation, dynamic nested/indexed pointers, fresh returned objects, and recursion with memory remain unsupported. | Explicit rejection paths. |
| H07 | high | Normal external-library/imported calls have no accepted same-image candidate boundary. | Explicit same-image restriction. |
| H08 | high | Indirect-call proof validates unrelated candidates, not just the dynamically chosen destination. | Source-proven all-candidate pointer-root loop. |
| H09 | high | `PIECE` byte construction is reversed for little-endian values. | Source-proven against original Ghidra semantics; interpreter regression not executed. |
| M01 | medium | Tail calls initially required unchanged entry arguments; direct-tail transfer capture now supports computed args, but indirect-tail shape and stack-tail validation remain incomplete. | Direct-tail execute watchpoint added; two-argument trace verified, >4 tail arguments not yet tested. |
| M02 | medium | Generic callback/virtual dispatch does not verify the selected edited destination. | Synthetic consumer false pass executed. |
| M03 | medium | Empty recorded mock arguments accept unexpected actual arguments. | Synthetic consumer false pass executed. |
| M04 | medium | Indirect self-only recursion is excluded from candidates before dynamic recursion handling. | Source-proven. |
| M05 | medium | Unknown executed PCs are ignored rather than dynamically decoded or rejected as incomplete coverage. | Source-proven skip; final impact depends on later checks. |
| M06 | medium | Interpreter coverage/undefined arithmetic and missing intra-instruction memory forwarding limit trustworthy observations. | Source-proven gaps; real affected instruction combinations not reproduced. |
| M07 | medium | A source-discovered focused filter can produce a green zero-test run. | Source-proven frontend selection gap; backend command behavior observed. |
| M08 | medium | Multi-pass trace scans and per-invocation symbolic replay/candidate expansion scale poorly. | Source-proven architecture; no large-trace benchmark. |
| M09 | medium | Dynamic route validation rejects private stack traffic and trace-only dispatch loads skipped by proof. | Source-proven proof/validator mismatch; composite production regression missing. |
| M10 | medium | Whole-function opaque-root promotion can change a scalar argument on a non-dereferencing invocation. | Source-proven representation mismatch; generated-runner outcome not executed. |
| M11 | medium | Callee writes that escape at target return but have no target readback may be absent. | Source-proven effect-selection gap; exact wrapper regression not executed. |

No critical findings were established. Low findings are documentation/status drift and fragmented admission logic, described below. Severity is about product impact, not whether conservative rejection is safer than emitting a bad snapshot. Several current rejections are safer than the currently available alternative; they must be replaced with correct dynamic modeling, **not simply deleted**.

## 2. Current Architecture

### Backend-Owned Target Construction

[`BackendService::trace_test_snapshot_target`][rpc] at lines 373-605 obtains the current effective prototype, resolves ABI type descriptors, copies the analyzed instruction inventory, optionally decodes instructions already in that inventory, and collects direct and indirect callee metadata. It creates the generated snapshot directory and a normalized module/RVA identity. Direct tails are collected only at the maximum-address instruction (515-550). An indirect transfer causes enumeration of the analyzed same-image function inventory (567-590).

Good boundaries: RPC clients cannot invent an arbitrary extraction target, trace files must belong to the project catalog, and test output must remain under generated function directories ([rpc], 329-408, 488-497).

### Pre-Replay Admission

[`validate_scalar_abi`][proof] (2160-2672) validates the target ABI and **every analyzed instruction**, rejects every opcode outside `is_supported_scalar_opcode` (including integer divide/remainder, FP divide/sqrt, and `CALLOTHER`), rejects missing p-code, admits or rejects each direct/indirect/tail boundary, and creates typed mock candidates. `infer_pointer_memory_plan` performs static pointer and memory provenance when a dynamic plan is not required.

If the whole inventory has any memory operation and any non-tail `FlowKind::branch`, `conditional_branch`, p-code `BRANCH`, or `CBRANCH`, `requires_dynamic_memory_plan` is set (2631-2644). There is no fixed block-count gate; an internal `BRANCHIND` is not itself included in this trigger. This is a real improvement: ordinary branch/back-edge memory targets are no longer all rejected. It is not a replacement for the admission phase.

### Trace Passes

[`extract_supported_targets`][replay] (2160-2518):

1. Checks request metadata, trace presence and finalization, SDK availability, and module identity.
2. Builds admitted target/callee indexes.
3. For dynamic-memory targets, executes an additional full trace pass with per-instruction execution watchpoints to collect entry states, call events, and memory observations (2431-2460).
4. For ordinary targets, executes the main entry/call/return replay pass (2462-2472).
5. Runs a memory-write coverage pass over observed invocation object ranges to reject interfering writes (2478-2500).
6. Writes normalized JSON and returns created/partial/unsupported status.

### Concrete Instruction Interpretation

[`dynamic_instruction_callback`][replay] (1861-1963) records the actual TTD position, obtains current registers and process memory, and calls [`interpret_snapshot_instruction_memory`][interpreter] (111-361). This handles direct RAM normalization, effective addresses, scalar temporaries, loads, and stores. Repeated loop visits are distinct; duplicate delivery at the same exact position is suppressed. Only analyzed PCs in a precomputed index are interpreted.

### Plan Reconstruction Still Owns State

At target completion, [`finish_target_invocation`][replay] (535-890) materializes the observed address sequence and calls `infer_pointer_memory_plan(..., true, ..., dynamic_instruction_observations)`. It then reconstructs inputs and objects through [`make_snapshot_from_entry_boundary`][model] (671-1123) using the resulting plan, validates every observed access against that plan, attaches saved mock effects, and reads expected return/final output from TTD.

This separation explains the central mismatch: concrete addresses exist, but the system still asks whether an expression fits an accepted root-propagation/path form before using them.

### Isolated Consumer

[`SnapshotTestRuntime::run`][runtime] (148-164) materializes arguments from a bounded arena, installs a scoped context, invokes the **local edited function**, and compares return/output state. The SDK routes stable function references or generic transformed indirect calls into ordered mocks. Initial inputs/pointer fixups are copied before target execution; mock effect bytes are copied at call boundaries. Expected final outputs are **compared**, not copied into the local result.

[`runtimePatchTransform.ts`][transform] creates the routing in edited C++; [`runtimePatchSnapshot.ts`][frontend-snapshot] discovers adapters and GoogleTest filters. Standalone generated projects use the checked-in SDK CMake templates and vcpkg.

## 3. What Is Implemented Correctly

- [x] Concrete branch/back-edge order is observed, not guessed. The dynamic callback uses exact TTD positions and preserves repeated loop iterations ([replay], 1894-1909). The real fixture verifies both sides of a branch, zero/one/multiple loop iterations, and nested pointer-loop memory ([extraction-tests], 3366-3451).
- [x] ABI positional slots are centralized. [`locate_windows_x64_argument`][abi] (45-83) chooses RCX/RDX/R8/R9 or XMM0-3 **by ordinal**, then eight-byte stack slots at pre-CALL `RSP+0x20` or entry `RSP+0x28`. There is no general four- or eight-parameter cap.
- [x] Regular eight-argument calls, mixed FP/integer stack values, fifth-argument pointer graphs/effects, and register/stack aliases are tested. This is actual coverage, not merely a helper with no consumer ([extraction-tests], 2693-2699, 2849-2859, 3500-3693; selected RPC case executed).
- [x] Direct globals, ordinary scalar pointer mutation, fixed nested pointer chains, pointer returns into existing objects, interior aliases, and normalized arena fixups exist ([model], 742-898, 928-1123; [runtime], 368-708).
- [x] Write-before-read memory is not blindly seeded as entry input. The real `snapshot_store_then_read` fixture has no inputs and compares its target-written output ([extraction-tests], 3192-3206).
- [x] Caller-observed scalar callee effects avoid dumping all callee-touched memory. Saved return positions let dynamic plans request later-needed ranges rather than capturing entire allocations ([replay], 302-433).
- [x] Scalar direct recursion uses invocation IDs, per-thread stacks, and descendant depth, not a flat map keyed only by static return address ([replay], 1380-1454, 1648-1723; real recursion fixture executed).
- [x] Same-image indirect destinations are taken from TTD, not statically proven vtables. Explicit-receiver virtual and function-pointer fixtures demonstrate this ([extraction-tests], 1475-1627, 3590-3631).
- [x] Original target/native escape routes are blocked in snapshot mode. Trampoline/raw conversion/native address access and calls without propagated worker context fail closed ([patch], 364-389, 547-595; [context], 134-151).
- [x] Final return and expected output comparisons do not repair wrong final target writes ([runtime], 772-839). Real generated edited-C++ negative cases were rerun during review and passed their intended rejection assertions.
- [x] Schema/prototype/identity gates, JSON size and arena limits, normalized pointers, file/path checks, and non-hermetic diagnostics are valuable. These should survive simplification.
- [x] Operation telemetry exists around extraction, outcomes, and failures ([extractor], 46-86; [replay], 2427-2432, 2501-2518). No gratuitous per-byte spans are needed.

## 4. Current Coverage

### Experiments Executed During This Review

| Command / experiment | Result | Duration | What it establishes |
|---|---|---:|---|
| `.\build.bat ttd_analysis --test` | 2/2 CTests; analysis binary ran 12/12 GoogleTests, no skips | 11.48 s total; analysis CTest 2.48 s | Current extraction fixtures and helper regressions pass. |
| Repository `prepareReadyTtdTrace` helper with current analyzer PE | Fresh valid trace recorded | 0.39 s | Subsequent RPC tests use the exact current fixture image, not a stale recording. |
| `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationResolvesIndirectCallbackDestinationPerInvocation:BackendServiceIntegrationTest.SnapshotCreationAndGeneratedRunnerSupportEightPositionalArguments:BackendServiceIntegrationTest.SnapshotCreationAndGeneratedRunnerRejectWrongObjectMutationBranch` with fresh `TTD_TEST_TRACE` | Three actual RPC cases passed; standalone generated runners built and executed | 176.19 s total; cases 32.485/41.162/37.025 s | Production callback identities, eight positional args, and wrong branch mutation detection. SDK binaries selected by this RPC-specific filter ran **zero cases**, not extra coverage. |
| `.\build.bat patch --test` | SDK 56/56 and context 1/1 actual cases passed | 4.29 s | Consumer positive/negative tests independently run without the RPC filter. |
| `pnpm --filter recode-vscode exec tsx --test tests/runtimePatchTransform.test.ts tests/runtimePatchSnapshot.test.ts` | 27/27, no skips | 0.84 s | Source transform, parser correction, adapter and selection contracts. Not full workbench automation. |
| External generated SDK probe: wrong pre-call pointee, extra argument against zero recorded args, different generic callback | All three **undesired acceptances reproduced** | First build 25.49 s failed due probe module linkage; corrected workflow 10.77 s; actual GTests 6 ms | Consumer blind spots H01/M02/M03. Synthetic snapshots, not three production-extractor regressions. |

The probe was generated through `ensureRuntimePatchProject`, copied the unmodified SDK, and built through its existing CMake/vcpkg workflow. It lives outside both repositories in the approved temporary location. The linkage retry was test-harness setup, not an implementation failure; temporary-directory/module-fragment compiler warnings are recorded in [execution]. No source fixes, new checked-in tests, formatting, or broad full-project build were performed.

The real extraction batch explicitly asserts **29 targets, 42 invocations, 36 snapshots, and 6 unsupported invocations** ([extraction-tests], 2892-2948). Its deliberately supported invocations include branches, loops, stack arguments, indirect/virtual calls, and pointer graphs. Unsupported examples include a legacy unsupported target (four invocations), concurrent global effects (one), and an XOR-decoded unrooted pointer (one). Thus its 36/42 = **85.7% invocation success** is real fixture evidence, but **not a coverage estimate for games or applications**.

### Requirement Matrix

| Requested case | Actual current status | Evidence / qualification |
|---|---|---|
| Branch + memory | Works in bounded rooted slice | Real branch fixture executed, including differing outputs. Whole-function admission still applies. |
| Loop + memory | Works for tested scalar root updates | Zero/one/multiple iterations and dynamic observed index tests. |
| Nested loop + nested pointer | Works for a fixed nested route | Executed fixture reuses one nested scalar; not proof of arbitrary nested arrays/list traversal. |
| Switch | Not generally supported | Non-terminal jump-table `BRANCHIND` with memory is not admitted as ordinary observed control flow. No positive production switch fixture. |
| Early/multiple returns | Dynamic returning paths should work within admitted instruction/ABI set | Branch fixtures exercise return paths; no exhaustive shape guarantee. Tail-only admission is especially narrow. |
| Direct CALL | Same-image analyzed supported ABI | External imports/unresolved prototypes rejected. |
| Indirect/function-pointer CALL | Actual same-image destination resolved; bounded caller roots required | Real fixture and production RPC callback case executed. All-candidate proof remains restrictive. |
| Virtual CALL | Explicit receiver, known same-image ABI slice works | Real fixture executed; **not a snapshot of a target member with implicit `this`**. |
| Direct tail JMP | Terminal highest-address site; direct-tail arguments are captured at the executed JMP, including prior register transformations and stack slots | Follow-up RPC regressions cover early-return + tail transfer and a two-argument `tick + 1`; no >4-argument tail regression yet. |
| Indirect tail JMP | Highest-address scalar-return/scalar-callee slice | Synthetic proof tests plus callback-mask real entry coverage; pointer params/results/effects rejected. |
| Recursion | Direct scalar recursion works | Real fixture executed; recursive memory rejected. |
| Mutual/indirect recursion | Not generally established | Self-only indirect candidate rejection; selected-frame/tail interactions not comprehensively tested. |
| Many / stack / mixed FP arguments | Regular positional scalar/pointer calls work beyond four | Eight-argument production runner passed. No arbitrary count cap found; aggregates/variadics excluded. |
| Target member / implicit `this` | Unsupported | Explicit `signature.this_call` target rejection. |
| Nested pointers | Fixed acyclic/aliasable read graph works | Two-hop and stack-root fixtures. Mutated edges/dynamic indexed pointer tables remain gaps. |
| Arrays | Fixed and supported root index forms work | Concrete loop-index capture exists; nested dynamic pointer arrays excluded. |
| Direct globals | Supported bounded same-image roots | Real fixture executed. |
| Global pointer chain | Data structures and fixed-route code exist; no composite production regression run | Do not call it unsupported merely because a diagnostic says “direct global.” Mutation/indexing restrictions still apply. |
| Aliases | Register/stack/root/interior aliases supported | Existing SDK and extraction tests pass. Arbitrary provenance/graph updates not general. |
| Callee visible effects | Scalar/known-root post-state supported | Branch after mock covered. Pointee **pre-state** consumption not checked. Loop + multiple consecutive mutating calls lacks a convincing composite production test. |

**Expected practical coverage:** leaf/static/free functions with known scalar/pointer signatures and ordinary fixed reachable data often work; mainstream C++ object-oriented, STL/container, allocation-heavy, API-calling, switch-heavy, and recursive memory code encounter common hard exclusions. There is no defensible percentage for that population. The method-target and external-call exclusions alone rule out an “almost any normal C++ function” claim.

## 5. All Unsupported/Rejection Paths

This inventory covers distinct rejection conditions in the extraction path and the consuming runner. Repeated diagnostics for the same condition at entry, mock return, and target return share a row; they are not omitted as different product limitations. Path/filesystem/schema failures are included separately from function-shape support so environmental failures are not confused with ordinary-code coverage.

Classification: **R** = fundamentally difficult/reasonable boundary or invalid data; **G** = temporary implementation gap; **C** = unnecessary conservative restriction for one concrete TTD execution; **B** = likely bug/overengineering. Sorted broadly by practical impact, not source order.

### Function and Dynamic-State Admission

| # | Reason / exact gate | Class | Source / ordinary impact |
|---:|---|:---:|---|
| 1 | Target `signature.this_call` or `__thiscall` convention | C | [proof] 2176-2182; ordinary non-static methods rejected. |
| 2 | Direct/observed call has no analyzed **same-image** ABI candidate | G/C | [proof] 2452-2463; [replay] 1333-1337; imported runtime/library/engine calls. |
| 3 | Target has no prototype or unresolved parameter descriptor vector | G/C | [proof] 2169-2184; dynamic scalar values alone not enough for generated typed adapter. |
| 4 | Variadic or non-returning target | G/R | [proof] 2176-2178; variadic ABI needs a concrete adapter; non-returning semantics not implemented. |
| 5 | Not little-endian x86-64 Windows or unsupported convention | R/G | [proof] 2172-2182; explicit architecture scope, not a static-path defect. |
| 6 | Argument not scalar <=8 B, binary32/64, supported normalized pointer, or narrowly proven integer root | G/C | [proof] 2185-2258; aggregate-by-value, reference/hidden-indirect forms, unresolved pointer metadata. |
| 7 | Explicit parameter storage has wrong ordinal/register class/width or indirect storage | G/R | [proof] 2185-2239; ABI inconsistency should not be guessed; analyzer metadata may overreject valid trace. |
| 8 | Void return storage mismatch, unsupported aggregate/unknown/unresolved pointer return | G/R | [proof] 2269-2313; fresh/hidden-sret objects need modeling. |
| 9 | Target instruction inventory empty or entry not normalizable | G/R | [proof] 2319-2322; no on-demand trace decode fallback. |
| 10 | **Any analyzed** instruction has no p-code or failed direct-RAM normalization | C/G | [proof] 2370-2378; even an unexecuted cold path blocks extraction. |
| 11 | **Any analyzed** instruction contains an opcode outside the allowlist | C/G | [proof] 1327-1392, 2380-2397; integer DIV/REM, FP DIV/SQRT, `CALLOTHER`, `indirect`, `segment_op`, `cpool_ref`, `new_op`, `insert`, `zpull`, `lzcount`, `spull`, and unknown opcodes. Even dead arithmetic paths veto the target. |
| 12 | Scalar `conditional_call` admission | C/G | [proof] 2620-2622; dynamic path can say whether it occurred. |
| 13 | No analyzed RET or one admitted terminal-tail candidate | C | [proof] 2627-2630; observed completion should own interval boundaries. |
| 14 | Target-side pointer address has no supported root propagation rule | C/G | [proof] 790-803, 1103-1118; list traversal, computed/tagged pointers, selected scalar/address blends. |
| 15 | LOAD/STORE width >8 B in proof | G | [proof] 797-803; common 16-byte SIMD struct/vector moves. Interpreter allows larger payloads but proof rejects them. |
| 16 | Non-RAM or malformed memory operation | R/G | [proof] 738-742; [interpreter] 278-289, 301-312; TLS/other spaces need adapters. |
| 17 | Object access exceeds 64 KiB, zero/overflowing extent, ambiguous overlapping allocation, or pointer path exceeds 16 edges | G/R | [proof] 804-805, 1019-1048; [model] 682-715; common large buffers/deep lists hit arbitrary bounds, address overflow is reasonable. Invalid alignment in the model is normalized to one rather than rejected. |
| 18 | Global root/access outside the loaded image | R/G | [proof] 806-809; other modules need normalized module roots, invalid bounds should fail. |
| 19 | Dynamic index below a nested pointer field | G/C | [proof] 813-815; `obj->items[i]`. |
| 20 | Indexed pointer table needs element identity | G/C | [proof] 816-818; `objects[i]->field`. Dispatch-table-only exception does not generalize data graph. |
| 21 | Pointer field loaded after target wrote it | G | [proof] 825-827; linked-list insertion, field assignment then dereference. |
| 22 | Pointer edge used after a prior mock boundary without edge-effect proof | C/G | [proof] 828-830; even an unchanged pointer field read after unrelated call can fail. |
| 23 | Target stores into a previously used pointer edge | G | [proof] 831-833; pointer output mutation/relocation not compared. |
| 24 | Recursive target with memory or direct-tail memory cycle | G | [proof] 641-655; recursion through trees/graphs. |
| 25 | Incoming stack argument load does not match one whole declared value | C/G | [proof] 746-751; legitimate partial use of argument bits. |
| 26 | Pointer root lacks positional register storage when promoted from integer | C/G | [proof] 419-425; narrow opaque-address slice. |
| 27 | Pointer arithmetic/path displacement invalid, negative, overflowing, or beyond object bound | R/G | [proof] 910-919, 1019-1048, 1080-1086; valid interior negative movement needs an object base, overflow must fail. |
| 28 | Dynamic provenance sequence overflows / >1,000,000 observed instructions | G/R | [proof] 493-495; [replay] 1902-1909; resource bound reasonable, million-iteration normal functions unsupported. |
| 29 | Concrete LOAD address unavailable or TTD bytes unreadable | R/G | [interpreter] 278-289; semantics missing is a gap, genuinely absent trace bytes reasonable. |
| 30 | Concrete STORE address/value unavailable or payload >64 B | G/R | [interpreter] 301-312; missing ops/vector semantics and fixed write cap. |
| 31 | Observed address has no analyzed normalized root or exceeds its reconstructed object/path range | C/G | [replay] 448-526, 697-722; concrete oracle is only a validator for planned state. |
| 32 | Null/unreadable pointer edge, zero target object, unresolved object reference | R/G | [model] 699-898, 935-945; safe null not dereferenced should work; valid new graph identity needs implementation. |
| 33 | Returned pointer outside every previously captured argument/global object | G/C | [replay] 748-766, 1580-1609; allocations and factory/helper return objects. |

### Calls, Tail Calls, Frames, and Effects

| # | Reason / exact gate | Class | Source / ordinary impact |
|---:|---|:---:|---|
| 34 | Callee unresolved/variadic/inconsistent prototype or unsupported convention | G/R | [proof] 1893-1899; adapter needed, static complete metadata is excessive. |
| 35 | Callee argument not scalar/FP/bounded resolved pointer; return not supported scalar/pointer | G | [proof] 1901-1984; ordinary C++ aggregates/sret/library interfaces. |
| 36 | Unknown integer callee return not proven by immediate static use | C | [proof] 1824-1830, 1974-1982; concrete return registers should supply evidence. |
| 37 | Direct CALL/TAIL has no exact single `FlowTarget` p-code input | C/G | [proof] 2437-2463; normalization restriction rather than actual trace ambiguity. |
| 38 | Direct/indirect callsite address/length outside bounded image | R/G | [proof] 2464-2467, 2534-2538; dynamically decode valid unknown site, reject impossible address. |
| 39 | Direct tail is not the highest-address unconditional terminal branch or target appears in instruction inventory | C/B | [proof] 2328-2338, 2430-2444; a direct terminal JMP must still be identified, but earlier conditional returns no longer veto it. |
| 40 | Tail target has memory plus any other call/indirect call | C | [proof] 2468-2472; valid tail boundary after a regular dependency rejected. |
| 41 | Tail callee argument count exceeds target or classes/widths/positions differ | C/G | [proof] 2473-2486; adapter could capture concrete target-at-transfer slots. Hidden-`this` indexing is H04. |
| 42 | Any scanned instruction overwrites a tail argument register | **Resolved 2026-10-06** | Removed as an admission condition; an execute watchpoint captures final values at the direct JMP. Verified with `update_entity_pointer`'s `tick + 1` argument. |
| 43 | Tail return shape differs from target return | G/R | [proof] 2507-2509, 2595-2616; typed result conversion needs explicit semantics. |
| 44 | Tail pointer argument uses a dynamic displacement | C/G | [proof] 1286-1300; concrete adjusted pointer is observable. |
| 45 | Tail stack argument ordinal >=4 unavailable during capture | **Resolved in implementation; regression pending** | Direct-tail capture now reads stack slots using callee-entry RSP layout at the JMP ([replay], `begin_mock_call`). No >4-argument tail trace has been run yet. |
| 46 | CALLIND not exactly one normalized flow-target operation or no candidate | C/G | [proof] 2530-2559; self-only candidate is specifically excluded. |
| 47 | **Any candidate**, even unchosen, requires an unproven pointer argument | C/B | [proof] 560-604; unrelated analyzed functions influence observed invocation admission. |
| 48 | Observed indirect call lacks validated callsite-specific plan | C/G | [proof] 544-559, 624-625; known destination alone insufficient. |
| 49 | Indirect tail not final normalized BRANCHIND, target has memory, or callee has pointer args/result | C/G | [proof] 2341-2348, 2576-2616; common member tail dispatch excluded. |
| 50 | Memory path includes unobserved branch or non-tail BRANCHIND | C/G | [proof] 541-555; ordinary switch jump not interpreted as observed local control flow. |
| 51 | Direct memory callee raw prototype/slot absent; pointer not aliasing modeled caller root | G/C/B | [proof] 657-709; local temporary pointer args, hidden receiver offset mismatch. |
| 52 | Dynamic event destination not in runtime same-image callee set/validated indirect-tail candidates | G/C | [replay] 1333-1337, 1762-1811; concrete imported/unanalyzed targets. |
| 53 | Call callback lacks return PC; no exact/unique callsite fallthrough | R/G/C | [replay] 1177-1181, 1205-1239; unique-site fallback is another static workaround. |
| 54 | Prepared tail mock identity mismatch / callee outside module / unreadable owning return PC | R/G | [replay] 1195-1203, 1366-1371, 1813-1821. |
| 55 | Mock positional argument unreadable; null pointer with observed effects | R/G | [replay] 1247-1267, 1291-1302; missing bytes or impossible dereference reasonable. |
| 56 | Mock pointer is outside modeled argument/global object | C/G | [replay] 1306-1313, 1536-1548; stack temporary, fresh callee object, dynamic reachable object. |
| 57 | Saved mock count/ordinal/identity/callsite missing or inconsistent | R/G | [replay] 304-339; complete concrete frame identity should replace plan matching. |
| 58 | Effect pointer/index/root/range unresolved, null, overflowing, out of image, or unreadable | R/G | [replay] 342-429, 1525-1574; unknown semantic state versus truly absent memory must be distinguished. |
| 59 | Pointer output path/global output range unreadable or unresolved at target return | R/G | [replay] 778-865; mutated graphs can make formerly valid paths invalid. |
| 60 | Input changes without planned target output/mock effect, or mock effect later changes without coverage | R/G/C | [replay] 136-261; correct to reject unmodeled interference, incomplete observer paths may overreject. |
| 61 | Different thread writes captured ranges during invocation | R/G | [replay] 949-1092; concurrent environment snapshot semantics explicitly not implemented. |
| 62 | Completion not normal return, active mock interrupted, missing closing interval | R/G | [replay] 1630-1638, 2400-2423; exceptions, longjmp, termination, truncated trace. |
| 63 | Selected target is tail-called while another selected target owns the frame; caller discarded | G/C | [replay] 1830-1848; bulk-selection choices influence caller snapshot availability. |

### Request, Engine, Persistence, and Consumer Rejections

| # | Reason / exact gate | Class | Source / impact |
|---:|---|:---:|---|
| 64 | Invalid/empty trace or target identity/prototype/output metadata, wrong trace extension, missing file | R | [replay] 2166-2200; [rpc] 329-408; request hygiene. |
| 65 | TTD process/runtime DLLs unavailable, trace unfinished, engine/cursor initialization failure | R/G | [replay] 2201-2217, 2355-2369; environment, not function complexity. |
| 66 | Module basename absent/ambiguous or callee RVA outside module | R/G | [replay] 2005-2106; stronger content identity would reduce stale-image risk. |
| 67 | Cancellation, replay failure, callback exception, watchpoint installation/removal failure | R/G | [replay] 2221-2331, 2426-2500; fail closed with actionable diagnostics. |
| 68 | No complete observed target invocation / no produced supported snapshot | R/G | [replay] 2390-2423; absence must not be represented as successful coverage. |
| 69 | JSON snapshot directory/create/write/flush fails | R | [replay] 2110-2155; filesystem outcome. |
| 70 | RPC project/prototype/index/generated directory stale, trace/output path symlink/escape, decoding inventory inconsistency | R/G | [rpc] 333-408, 470-497; existing-PC-only decode is the architecture gap. |
| 71 | Consumer file missing/empty/>64 MiB, malformed JSON/root, wrong major schema/required collections | R | [runtime] 292-339. |
| 72 | Consumer non-hermetic/abnormal/diagnostic-bearing snapshot, stale prototype/module/RVA, wrong ABI | R | [runtime] 310-339; essential safety gate. |
| 73 | Invalid/duplicate object ID, object size/alignment or total arena cap, missing object, pointer offset outside object | R/G | [runtime] 368-432; 64 MiB object/256 MiB total are bounded runtime policy, unlike extractor 64 KiB. |
| 74 | Target argument count/width/kind mismatches edited prototype; reference binding to null | R/G | [runtime] 437-470; typed adapter safety. |
| 75 | Root missing, unsupported TLS/root, invalid field/array/deref traversal, pointer fixup/range outside arena | R/G | [runtime] 546-708; valid TLS/dynamic roots are feature gaps, malformed metadata should fail. |
| 76 | Unexpected/missing extra external call, changed stable identity/order, scalar/pointer argument mismatch | R | [runtime] 174-215, 715-743, 777-779; needed negative assertions, with M02/M03 bypasses. |
| 77 | Mock non-normal completion, missing/non-void result or incompatible result representation | R/G | [runtime] 752-769; exception adapter not available. |
| 78 | Actual return or expected output differs; missing/pointer/scalar/width mismatch | R | [runtime] 789-839; the core oracle comparison. |
| 79 | Snapshot reused, no JSON snapshots, directory inaccessible, JSON entry is symlink | R | [runtime] 148-153, 871-903. |
| 80 | Native target/global/trampoline/raw function-pointer escape, invalid snapshot-thread context | R | [patch] 364-389, 547-595; [context] 134-151; do not weaken isolation. |
| 81 | Generated unsafe identity/path, absent canonical header, build metadata collision, missing compiler/dependency/build executable | R/G | [transform], [frontend-snapshot], frontend project templates; orchestration failure, not TTD static proof. |
| 82 | Reference-return generic indirect adapter fails compile-time assertion | G | [patch] 429-430, 454-455; ordinary reference-return functions require an explicit adapter. |

Other paths that **should reject but currently may not**: unknown executed PC (M05), changed generic callee (M02), empty-recorded/extra actual mock args (M03), and changed pointee pre-state (H01). They cannot be credited as “support.”

## 6. Static-Proof Overengineering

### H05: Whole-Function Gates Before the Concrete Path

- File: [proof].
- Function/class: `validate_scalar_abi`; also RPC `trace_test_snapshot_target`.
- Current behavior: loops through the entire analyzed instruction vector and rejects missing p-code, every opcode outside the allowlist, unsupported direct callee, or tail shape before trace execution (2370-2397, 2437-2463). Integer DIV/REM and FP DIV/SQRT are absent even though the concrete scalar evaluator contains integer divide/remainder cases. Requires analyzed RET or highest-address tail. RPC collects callees before knowing the invocation destination.
- Why restrictive: cold exceptions, alternate switch cases, and unexecuted dependency paths must pass even when this invocation never visits them.
- Real example that still fails: `if (rare) unsupported_library_call(); return *p + 1;` for a valid trace with `rare == false`, or an unexecuted `x / divisor` or p-code userop block. A direct terminal tail JMP following an early return is no longer blocked; it is covered by the 2026-10-06 follow-up.
- Recommended simplification: validate architecture/typed target adapter once; decode and admit instructions/callee boundaries **only when executed**. Use actual completion to establish invocation interval. Preserve missing-semantics rejection for executed instructions, not unexecuted ones.

**Could following concrete TTD execution replace this logic? Yes.** Static whole-function admission has no product justification when it only determines whether a path that did not happen was analyzable.

### Execution-Ordered Symbolic Roots Are Still an Admission Authority

- File: [proof], [replay].
- Function/class: `infer_pointer_memory_plan`, `validate_observed_instruction_accesses`.
- Current behavior: even the dynamic-memory route rebuilds expression/root state from the observed instruction list. `PointerOrigin`, scalar-index origins, stack-displacement maps, backward `address_values`, dispatch exclusions, symbolic pointer paths, and per-byte route state drive acceptance. Observed memory addresses must match the rebuilt plan.
- Why restrictive: a valid concrete address does not create a node unless it fits the approved root/path rules. Multiple arithmetic transforms, pointer selection, dynamic table data, pointer edge updates, and stack-local boundary objects fall outside those rules.
- Real example that fails: `auto* n = objects[index]; return n->value;`, `obj->items[i] += delta`, or `obj->next = newNode; return obj->next->value;`.
- Recommended simplification: keep a concrete `(objectId, offset)` map and current byte provenance. Use p-code to compute the **current** address and connect an observed pointer slot to a newly encountered node. Do not build a symbolic formula for all future addresses. Record why each required external node belongs to the invocation so tagged/address-as-integer cases remain relocatable.

**Could concrete instruction interpretation replace this logic? Largely yes**, but relocation provenance, ownership, ABI interpretation, and byte-version/call-effect distinctions still need real modeling. Replacing it with “any readable integer is a pointer” would be incorrect.

### H08: Candidate Enumeration Becomes an Accidental Verifier

- File: [rpc] 567-590; [proof] 560-623, 2539-2559.
- Function/class: `trace_test_snapshot_target`, `infer_pointer_memory_plan` CALLIND branch.
- Current behavior: an indirect call gets candidate plans for the same-image inventory. Pointer provenance is checked for **each** candidate, even if TTD selected one scalar-only candidate.
- Why restrictive: unrelated analyzed `void other(int*)` can demand RCX pointer provenance for a site actually calling `int chosen(int)`. Adding or improving analysis metadata can make an unchanged trace less supported.
- Real example that fails: a caller dereferences its own object, sets RCX to an integer, and calls a scalar callback. Another included candidate expects a pointer in RCX; the memory proof returns unsupported for that candidate.
- Recommended simplification: record the concrete callee destination with the instruction observation; resolve and validate **that destination only**, optionally caching its ABI. Candidate sets can assist normalization, not act as proof obligations.

This is not merely complexity or performance overhead. It conflicts directly with the trace oracle requirement.

## 7. Dynamic-Path Opportunities

The existing watchpoint, process-memory, and concrete interpreter scaffolding is reusable. The next architecture need not discard the SDK, normalized JSON, ABI helper, trace frame tracking, or generated adapters.

Recommended dynamic state per invocation:

```text
InvocationFrame { thread, invocationId, entrySP, returnPC, concretePC, completion }
ObjectNode { objectId, observedAddressInterval, aliases, capturedExtent }
ByteVersion { input | targetWrite | externalEffect, definingEvent }
ExternalCallBoundary {
    concreteDestination,
    normalizedIdentity?,
    actualArguments,
    observedPreconditions,
    result,
    callerVisibleEffects,
    returnPosition/completion
}
```

Instruction algorithm:

1. At the current PC, decode current trace bytes if not cached and apply Sleigh/p-code semantics to current TTD register values and instruction temporaries.
2. For each actual LOAD, derive current address. Resolve/extend the object interval, discover a pointer edge when its value is later used as an address, and record external input only if no target/external defining event supplies it.
3. For each actual STORE, update byte versions and object/edge versions; keep local stack allocations private until an address crosses a boundary or must become an isolated object.
4. On an observed call/tail transfer outside the target's local dynamic execution, record the concrete boundary and actual ABI slots, then step over the opaque callee.
5. Record only callee state needed by the target after that boundary, but also validate the target-supplied preconditions consumed by the callee. Do not inject an absolute post-state over invalid local computation without such validation.
6. At completion, normalize inputs, boundary constraints/effects, and actual return/output comparisons into the existing portable arena model.

M05 specifically needs handling: [replay] 1883-1888 silently `continue`s when a runtime PC is not in the analyzed index. That is not dynamic coverage. Dynamically decode it, or mark the invocation incomplete. A CFG ownership mistake, cold discovered code, or changed trace image must not silently lose target LOAD/STORE observations.

## 8. Calls / Indirect Calls / Virtual Calls / Tail Calls

### Direct and Indirect CALL

Actual runtime destination handling is genuinely dynamic in [`call_return_callback`][replay] (1648-1723). No special statically proved C++ vtable is required for the tested virtual fixture. This should be retained.

The remaining high-level restrictions come from typed same-image candidates, root proof, and static callsite matching. `CALL rel32`, `CALL rax`, and `CALL [rax+offset]` should share the same boundary object once TTD establishes destination and frame completion. A dynamic destination resolver plus typed adapters for known and unknown imports is more general than separate candidate proof.

### H07: External Dependencies Are Excluded

- File: [rpc], [proof], [replay].
- Function/class: `trace_test_snapshot_target`, `validate_scalar_callee_abi`, `begin_mock_call`.
- Current behavior: candidates are taken from the analyzed image; runtime boundaries missing that set are unsupported.
- Why restrictive: most application/game code calls allocation, CRT, platform APIs, imported services, logging, synchronization, or another DLL.
- Real example that fails: `int f(int* p) { auto q = malloc(16); memcpy(q,p,16); ... }`, or a method calling an imported service, unless every boundary has been reexpressed as a supported same-image candidate.
- Recommended simplification: normalize actual `(loaded-module identity, RVA)` across all loaded modules, and capture boundary values/effects. Known signature metadata is useful for typed reconstruction, not a requirement that the callee belong to the target image.

Not every external API is instantly mockable. Handles, allocation lifetime, TLS, exceptions, and OS resources need explicit boundary policies. That is an implementation plan, not justification for excluding ordinary scalar imported calls.

### M01: Tail Support Was a Static Special Case (Partially Resolved)

- File: [proof] 2328-2348, 2430-2509, 2576-2616; [replay] 1247-1267, 1342-1376.
- Function/class: `validate_scalar_abi`, `begin_terminal_tail_mock`, `begin_mock_call`.
- Initial audited behavior: direct tail mock was prepared at target entry, and the proof rejected any argument-register rewrite or earlier return/conditional branch. This was corrected in the 2026-10-06 follow-up: planned direct tails now get an execute watchpoint on the actual JMP, where final register arguments are captured and the tail mock is opened only if that path executes. Stack slots are read at callee-entry layout after frame restoration.
- Remaining behavior: a direct tail must still be an analyzed highest-address unconditional branch with a resolved same-image ABI. Indirect tail retains its scalar/static-shape restrictions, and no >4-argument tail trace has been tested. Tail targets involving combinations of earlier calls, target memory, multiple indirect destinations, or ABI-shape changes need more evidence.
- Verified real example: `update_entity_pointer` has an early null return and a direct terminal JMP to `update_entity`; its snapshot now emits the resolved mock instead of walking into the tail callee and failing on an unrelated nested call. A typed two-argument regression verifies `param_2 + 1` at the transfer.
- Remaining simplification: generalize the executed-boundary representation to direct and indirect tail destinations, then remove highest-address proof constraints when TTD can establish frame termination. Add a five/eight-argument stack-tail regression.

### H04: Hidden Receiver Tail Indexing Is Unsafe

- File: [proof] 1863-1890, 2472-2486.
- Function/class: `validate_scalar_callee_abi`, tail argument validation in `validate_scalar_abi`.
- Current behavior: the callee ABI copy synthesizes hidden receiver argument 0; tail validation loops over this normalized count but indexes `callee->signature.parameters[ordinal]`, which remains raw.
- Why restrictive/incorrect: a raw zero-explicit-argument `C::clear()` has normalized count one. Tail validation reads raw `[0]` from an empty vector if earlier checks pass.
- Real example: a one-receiver wrapper tail-calling a recovered `C::clear()` prototype with implicit `this`.
- Recommended simplification: normalize one canonical signature/slot mapping once and use it everywhere. Bounds checking is necessary, but using two incompatible mappings is the root problem. This is source-proven undefined indexing; no crash experiment was run.

### M02: Edited Indirect Destination Is Not Verified

- File: [transform] 1000-1023, 1070-1093; [patch] 426-432; [runtime] 200-215.
- Function/class: `transformIndirectCallExpressions`, generic `invoke_indirect_call`, `SnapshotTestRuntime::invoke_next_function`.
- Current behavior: generic call body is deferred and never evaluated in test mode. Ordered dispatch checks arguments but not the selected callback identity. Stable-identity overloads and named function references do check identity.
- Why incorrect: changing selected callback/vtable slot to another same-signature implementation can still receive the original mock value/effects.
- Executed example: a deferred callback whose actual body returns 999 was accepted with the original mock result 40. This used a synthetic valid consumer snapshot, not a production extraction fixture.
- Recommended simplification: normalize edited function-reference identity when available and compare with the concrete trace destination. Otherwise explicitly report “destination unverified,” rather than claiming equivalent behavioral verification.

## 9. Memory and Object-Graph Handling

### H06: Graph Exists, but Does Not Grow Generally During Execution

- File: [proof] 735-833, 1103-1118; [model] 671-1123; [replay] 748-766.
- Function/class: `infer_pointer_memory_plan`, `make_snapshot_from_entry_boundary`, `normalize_observed_pointer`.
- Current behavior: pointer fields/routes are inferred and materialized from planned entry roots. Objects are rebuilt after observed-path proof. Target-written pointer fields, post-mock pointer edges, indexed pointer tables, and fresh pointer returns are rejected.
- Why restrictive: ordinary C++ modifies containers and links, receives objects from helpers, follows dynamic arrays, and uses fields as pointer roots after calls.
- Real examples that fail: `node->next = other; return node->next->value;`, `service(out); return out->child->value;`, `return factory();`, and `obj->items[i].field` where the array is behind a pointer field.
- Recommended simplification: dynamic object intervals and pointer-edge versions discovered from actual LOAD/STORE results, not a complete entry graph. A changed pointer edge must be serialized as an external or target-owned normalized edge update and compared appropriately.

The graph can already represent direct global roots and pointer routes rooted in them ([model], 872-898, 965-1072). Therefore “only direct module globals” would be an inaccurate blanket summary. The actual issue is **root origin and path/version restrictions**, plus same-image module normalization. No strong real global-pointer-chain composite test was executed, so source capability is not counted as verified general coverage.

### Arrays, Aliases, and Stack Objects

Basic array indexes and concrete loop-index observations are supported. Different aliases into the same/overlapping captured range are merged where representable. Integer-address arguments are promoted only in a narrow p-code-proven slice; arbitrary readable integer values are correctly not auto-rooted.

That last safeguard is valuable. The `5060eaf` unrooted XOR fixture intentionally rejects a valid concrete address. Broad ordinary support should add relocation-aware provenance for selected/tagged address transforms where justified, not indiscriminately copy all addresses TTD can read.

Target local stack memory stays private in proof (773-788), but local pointers passed to mocked callees cannot normalize into argument/global objects. A concrete stack temporary should become an isolated ephemeral node when it crosses a boundary. Ignoring all locals is inadequate for `int tmp = x; helper(&tmp); return tmp;`.

### M09: Proof and Dynamic Access Validator Disagree

- File: [proof] 730-737, 773-788; [replay] 468-528.
- Function/class: `infer_pointer_memory_plan`, `dynamic_access_has_portable_route`.
- Current behavior: proof skips private RSP-relative local traffic and backward-sliced vtable/function-pointer dispatch loads. The concrete interpreter still observes those loads/stores, while the later validator permits only complete incoming stack-argument slots, planned object/global ranges, and mock effects. It has no private-local or trace-only dispatch exception.
- Why restrictive: support depends on compiler register allocation and whether virtual dispatch appears together with a branch/loop that triggers dynamic planning.
- Real example that fails: a branching memory target that spills a temporary to `[rsp+offset]`, or a branching virtual call whose vtable load was deliberately omitted from serialized inputs. Existing fixtures test virtual dispatch and branch memory separately, not their composition.
- Recommended simplification: track private frame scratch with store-before-read ownership, and classify dispatch metadata as trace-only after concrete destination capture. This is an event classification problem, not a reason to serialize code pointers or reject ordinary stack locals.

### Caller-Observed Callee Effects

Post-call effect selection is useful and bounded. It handles a caller branch whose chosen path reads a known scalar effect; the new branch-mock fixture confirms two inputs with distinct post-call/target outputs ([extraction-tests], 1630-1826 and the real batch's assertions).

It is not fully general across repeated calls, looped calls, or aliasing written state: symbolic per-byte `latest_mock`/route state and write coverage are still the deciding mechanism ([proof], 837-894). A prior target write plus a later external dependency needs both dependency validation and a new byte version. Fixed pointer-path effects and post-mock graph reads remain excluded.

### M11: No-Readback Outputs Can Disappear

- File: [proof] 837-929; [replay] 302-433, 1505-1621; [model] 180-183.
- Function/class: memory-state effect attribution and mock effect capture.
- Current behavior: caller LOADs after a call create effect ranges. Callee writes themselves are not used to discover effects. The cross-thread write pass rejects interference but does not turn same-thread callee writes into caller-visible outputs.
- Why incorrect: caller-visible state includes memory that escapes at the **target's return**, not only memory the target rereads internally.
- Real example: `void wrapper(int* out) { helper_that_writes(out); }` returns without loading `*out`. It can lack the dependency write in its mock and final output plan, so isolation is incomplete even with a valid concrete boundary. This exact production wrapper was not executed during review.
- Recommended simplification: capture bounded callee writes that remain observable at target completion, using trace write events/byte versions; omit only bytes truly superseded before an observable boundary. Alternatively mark unverified mutating boundary effects incomplete until this exists.

Consecutive calls may pass when all roots/outputs fit these constraints, but the existing suite does not justify “general loop + call + alias + memory” support. That composite must become a primary regression, not another trivial helper unit test.

## 10. ABI / Stack Args / this

### ABI Strengths and Limits

The Windows x64 helper implements the correct four **positional** register slots and stack continuation, including mixed integer/floating slots. Regular calls have no arbitrary count cap; reviewed tests cover six and eight positions and pointer stack args. Width/offset overflow checks are appropriate. `this` is fundamentally receiver argument 0 in that same machinery.

Remaining ABI limits: variadics, aggregate-by-value, hidden indirect/sret storage, reference-return generic indirect adapters, unresolved function-pointer/pointee types, and all tail stack slots beyond four. The type-fingerprint/adapter requirement is understandable for compiling edited C++; it does not justify whole-function CFG gates.

### H02: Target Member Functions Are Not First-Class

- File: [proof] 2176-2182.
- Function/class: `validate_scalar_abi`.
- Current behavior: explicit rejection of `signature.this_call`; accepted target convention names do not include `__thiscall`.
- Why restrictive: an ordinary recovered `unsigned Widget::advance(unsigned)` is rejected despite a scalar result and a normal Windows x64 receiver in RCX.
- Real example: snapshot the method itself, not an explicit free/static wrapper that calls it.
- Recommended simplification: normalize the receiver into ABI argument 0 for **targets**, just as callee ABI validation already tries to do. The graph root can use the existing `this_pointer` kind or ordinary function-argument root. Preserve typed local adapters; do not require source-level special shape.

### H03: Receiver Normalization Is Inconsistent for Direct Memory Calls

- File: [proof] 657-715, 1863-1890; [replay] 1242-1321, 1525-1569.
- Function/class: callee normalization versus direct-call pointer/effect provenance.
- Current behavior: normalized ABI prepends receiver, but memory proof iterates raw parameters and uses raw index as effect ordinal.
- Why incorrect: for `void C::mutate(int* p)`, raw parameter 0 is `p` in slot RDX; normalized replay parameter 0 is `this` in RCX. An effect proven through `p` can be tagged argument 0 and read/applied through `this` instead.
- Real example: helper method mutates a separate scalar while the receiver is an unrelated captured object.
- Recommended simplification: one normalized ABI descriptor, including a map from explicit source parameters to machine slots, used for every call argument, pointer origin, effect, and generated mock. Do not patch offsets independently at each layer.

The virtual fixture uses an explicit receiver descriptor and does **not** catch H02/H03/H04. Its success cannot establish implicit-member support.

## 11. Correctness Risks

### Provenance Invariant: Partially Protected, Not Complete

Desired invariant:

```text
external read before any target write -> initial input
target write -> target-owned byte version
external call effect -> externally supplied byte version, after boundary validation
later target read of target write -> edited target result, never trace repair
```

Current strengths: write-before-read target memory is not seeded, output assertions are independent, and snapshot execution does not dynamically query TTD to restore target loads. The core final-value comparison is sound within captured ranges.

### H01: Boundary Effects Can Repair Bad Target Pre-State

- File: [runtime] 174-215, 715-745; [proof] 837-877; [replay] 302-433.
- Function/class: `invoke_function`, `invoke_next_function`, `verify_call_arguments`, effect selection/capture.
- Current behavior: boundary checks validate scalar values and pointer identity/offset, **not pointed-to bytes consumed by the callee**. Then absolute recorded effect bytes are copied into the arena. A later effect also clears prior target-written ownership in proof. No boundary precondition field captures callee-dependent incoming pointee state.
- Why incorrect: `*p = 10; callee(p); return *p;` with `callee` doing `*p += 30` depends on target-generated 10. An edited `*p = 999` should fail, but the mock can install recorded 40 and let the target pass.
- Executed reproduction: the external synthetic probe used an arena pointer, no initial inputs, one stable mock writing 40, a target that writes 999, and expected return/output 40. `SnapshotTestRuntime::run` accepted it.
- Production evidence: real `snapshot_external_mutate` increments `*value` by 25 ([fixture], 105-111). The extraction fixture for caller `snapshot_observe_external_effect` explicitly expects **empty inputs**, one effect 75, and result 75 ([extraction-tests], 3238-3248), even though the callee consumes pre-state 50. Thus callee pointee inputs are already omitted in an executed extraction case. The exact target-write-then-read/modify-call combination was not added to production source or run through RPC, so that final propagation is an explicit remaining regression, not falsely claimed as reproduced end-to-end.
- Recommended simplification: record/validate only target-supplied boundary memory actually consumed by the callee, with exact byte versions and normalized paths. If boundary input semantics cannot be extracted yet, fail or label incomplete **rather than allowing post-state to certify an unchecked computation**.

An unconditional callee overwrite that never reads the earlier value legitimately kills a target write. Do not reject every overwrite. The bug is the missing check for **consumed** pre-state, not the existence of post-call effects.

The minimal executed scenario was equivalent to:

```cpp
// Original dependency behavior assumed by this synthetic boundary: *p += 30.
int edited(int* p) {
    *p = 999; // Original concrete invocation wrote ten here.
    recorded_mock(p); // Checks pointer identity only, then copies recorded forty.
    return *p;
}
// Current SDK accepts expected return/output forty, despite the dependency
// needing to consume 999 and produce 1029 for this edited pre-state.
```

### M03: Empty Arguments Disable Count Checks

- File: [runtime] 715-723.
- Function/class: `verify_call_arguments`.
- Current behavior: returns when `values.empty() || actual.empty()`. This deliberately tolerates omitted edited args for stale prototypes but also permits added args when recording had zero.
- Executed example: zero-argument recorded mock was called from edited code as `callback(123)` and passed with original result 40.
- Recommended simplification: distinguish unavailable/omitted metadata from a **known zero-argument** boundary. Validate all verifiable actual/recorded slots; report partial argument verification explicitly rather than an unconditional bypass.

### H09 and M06: Interpreter Semantics Must Be Trustworthy

- File: [interpreter] 155-223, 277-359.
- Function/class: `evaluate_scalar`, `interpret_snapshot_instruction_memory`.
- `PIECE` defect: at 342-345 it stores `inputs[0]` bytes then `inputs[1]` bytes. Both vectors are little-endian, but p-code `PIECE(high, low)` requires low bytes first. Example high `0x11223344`, low `0x55667788` must yield bytes `88 77 66 55 44 33 22 11`, not the reverse grouping. Checked against original Ghidra `OpBehaviorPiece::evaluateBinary`, available under `GHIDRA_SOURCE_DIR/Ghidra/Features/Decompiler/src/decompile/cpp/opbehavior.cc:753-757`: `(in1 << ((sizeout-sizein)*8)) | in2`.
- Signed divide/remainder handles only zero divisor; signed minimum divided by -1 is undefined C++ arithmetic in the evaluator. This is a source-inferred interpreter hazard, not an executed trace failure.
- STORE observations do not update an instruction-local memory overlay, so a subsequent p-code LOAD in the same machine instruction reads original callback memory rather than the recorded store value. Whether a concrete supported x64 instruction currently reaches that sequence was not established.
- FP/SIMD/userop semantics are incomplete; unknown output values become unusable, and a LOAD/STORE depending on them fails. Wider register values require correct byte semantics and slice invalidation; the proof's <=8 B memory gate excludes many such cases earlier anyway.
- Recommended simplification: a small **concrete** p-code interpreter with validated scalar/vector primitives and intra-instruction read-after-write overlay. This is justified semantic execution, not symbolic whole-function proof. Add differential tests against original Ghidra behavior and trace observations before broadening acceptance.

### M04/M05: Recursion and Instruction Ownership

Direct scalar recursion frame tracking is soundly designed around unique invocation IDs and descendant depth. Repeated static return PCs do not alone mispair frames. However, CALLIND candidate building explicitly skips `target.identity` ([proof], 2540-2559), rejecting an indirect self-only function before recursive callbacks can help. Recursion with memory is explicitly rejected. Mutual recursion may be represented by opaque boundaries rather than reexecuted local target recursion, and its interaction with selected targets, indirect tails, and stack args is unverified.

Unknown executed PCs are silently ignored by the dynamic watchpoint callback; a later planned-memory check cannot verify an access that was never observed. This is a coverage completeness risk and should fail closed or decode dynamically.

### M10: Scalar Arguments Can Be Promoted by a Path That Did Not Execute

- File: [proof] 98-103, 179-205, 2252-2268; [replay] 626-643; [model] 900-963.
- Function/class: `infer_opaque_pointer_root_arguments`, dynamic plan preservation, entry argument materialization.
- Current behavior: full-body address dependencies promote an eight-byte scalar parameter to an object root before selecting the concrete path. Dynamic reconstruction preserves that classification even if no load through it executed.
- Why incorrect: `uint64_t f(uint64_t x, bool dereference) { if (dereference) return *(uint32_t*)x; return x; }` should preserve scalar bits when `dereference == false`. The snapshot instead can supply a relocated arena pointer as `x`, producing a different invocation.
- Recommended simplification: promote only actually address-used values on the observed path. Track dual scalar/address roles explicitly and reject unrepresentable dual-role invocations rather than changing scalar input silently. This is source-proven fidelity risk, not a reproduced generated-runner false pass.

### M07: Green Zero-Test Runs

[`googleTestFilterForModules`][frontend-snapshot] (73-89) discovers test macros from source text, including declarations excluded by preprocessing. The extension checks process exit code for focused runs ([extension], 973-983), not a positive executed-test count. GoogleTest exits zero when a filter matches nothing. The RPC-mode SDK zero-case behavior was observed during this review and was corrected in validation bookkeeping by running SDK tests separately; the frontend disabled-test scenario itself was not run.

Do not report a target as successfully tested without at least one executed invocation/test. This is a test orchestration defect, distinct from snapshot extraction support.

## 12. Performance Risks

### M08: Several Full Trace Passes and Large State

Files/functions: [replay] `extract_supported_targets`, `dynamic_instruction_callback`, `finish_target_invocation`; [proof] `infer_pointer_memory_plan`; [rpc] `trace_test_snapshot_target`.

- Dynamic targets add a complete instruction watchpoint replay before main replay; interference validation adds another memory pass. There is no measurement proving these full scans remain acceptable for long game traces.
- Each dynamic invocation retains up to one million instruction addresses and rich observations, including current register contexts and LOAD/STORE byte vectors. This is much larger than just the final minimum input/effect/output set.
- At completion, the observed sequence is replayed again through symbolic root proof and each observation is compared with plan ranges. This duplicates interpretation and repeatedly copies/interns paths.
- Every indirect site can expand to every analyzed same-image candidate; later root proof repeats ABI/pointer checks across candidates. In a large image this is potentially callsite-count times function-count work.
- Callee occurrences use scans of prior mock calls ([replay], 1187-1191), and stability checks scan overlapping outputs/later effects byte-by-byte (174-201, 214-250). Many calls/ranges can become quadratic.
- JSON is verbose, and the extractor's 64 KiB object bound is much tighter than the consumer's 64 MiB object/256 MiB arena bounds. Increasing bounds without sparse capture would increase work rather than solve the architecture.

Executed tests were fast at extraction-helper level (analysis CTest 2.48 s) but expensive at production generated-runner level (three RPC cases 110.672 s combined, 176.19 s total build/test command). That cost includes analysis, SDK copy, vcpkg/CMake/MSVC standalone projects and is **not a TTD replay benchmark**. Do not attribute all of it to extraction.

Recommended simplification: cached dynamic decode, selected-callee-only ABI resolution, streaming byte-version/object updates, batched memory reads, compact invocation event storage only when deferred observer needs require it, and cache reuse for generated runner builds. Keep a second interference-validation pass if required for soundness; its existence is justified by TTD state/other-thread ownership, unlike repeated static proof.

## 13. Simplification Opportunities

| Existing subsystem | Keep / replace | Reason |
|---|---|---|
| Shared Windows x64 positional helper | Keep and extend | Centralized register/stack contract is valuable; add normalized receiver/sret adapters. |
| Normalized object arena/aliases and pointer fixups | Keep, version edges | Necessary isolation and relocation semantics. |
| Scoped SDK context, original-PE escape blockers | Keep | Product correctness and safety, not unnecessary complexity. |
| Typed final return/output assertions | Keep | Independent local verification. |
| TTD thread/frame/return callbacks | Keep, unify tail transitions | Oracle for actual dynamic boundary identity. |
| Whole-function missing-p-code/userop/callee/RET admission | Replace with executed-instruction admission | Unexecuted paths are irrelevant. |
| All-candidate indirect proof | Replace with concrete destination resolver | TTD already chose the callee. |
| Highest-address static tail proof + entry mock | Replace with transfer-time frame transition | Current register/stack state is observable. |
| Symbolic nested/index offset proof | Replace with concrete interval/path discoveries | Values are known for this invocation. |
| Rebuild complete graph from entry after proof | Replace with incremental versioned graph | Calls/target writes can create new relationships. |
| Absolute mock effects without memory preconditions | Extend/replace boundary contract | Needed to prevent trace post-state repairing edited target bugs. |
| Readability-as-root temptation | Do not use | Concrete pointer value alone does not explain relocation or ownership. |
| Interference/stability checks | Keep but consolidate | Other threads and unmodeled writers are genuine correctness issues. |

The goal is **not** a miniature symbolic executor that proves all paths. It is a concrete event interpreter plus a normalized replay contract. Ownership/relocation/ABI and boundary dependencies justify their complexity; static shape proof does not.

## 14. Prioritized Problems

Findings remain unchecked because this task authorizes review only. IDs are stable for follow-up work.

### Critical

No critical findings established in inspected scope. No hostile-input security exploit or production trace corruption crash was reproduced. The H04 hidden-receiver index mismatch from the initial review has since been fixed and covered by receiver-normalization tests.

### High

- [ ] **H01: Unchecked callee pointee preconditions permit post-state repair.** Reproduction, evidence, and distinction from legitimate unconditional overwrite: Section 11. Fixing this contract is a prerequisite for claiming behavioral equivalence.
- [x] **H02: Implicit member targets categorically unsupported.** `normalize_windows_x64_implicit_this` inserts the implicit receiver for proof/replay and RPC maps `thisCall`/`__thiscall` to the SDK's `windows-x64` ABI. The production analysis batch now runs its pointer fixture with a recovered hidden receiver and checks its serialized pointer argument. See [fix execution report][fix-execution]. A true source-level class method generated runner remains future coverage.
- [x] **H03: Direct callee hidden receiver effect ordinals inconsistent.** ABI normalization now precedes pointer-argument/effect ordinal proof; default-storage inference operates on the same normalized positional slots used by replay. Regression coverage checks hidden and explicit receiver normalization, but a method-callee read-modify-write effect trace remains future coverage. See [fix execution report][fix-execution].
- [x] **H04: Tail hidden receiver raw-vector indexing out of bounds.** Tail validation now normalizes once and bounds-checks both caller/callee positional vectors before indexing; the zero-explicit-receiver normalization path is covered. A dedicated hidden-receiver tail transfer trace remains future coverage. See [fix execution report][fix-execution].
- [ ] **H05: Unexecuted static paths still reject valid recorded invocations.** Section 6. Direct terminal JMP after early returns is fixed by transfer watchpoints; cold unsupported p-code and unchosen static callee admission still need to move to the executed event stream.
- [ ] **H06: General graph mutation, indexed pointer data, fresh returned objects, and recursive memory excluded.** Section 9 and inventory. Replace static route proof with concrete versioned graph discovery.
- [ ] **H07: Ordinary external-library calls excluded by same-image candidate policy.** Section 8. Add loaded-module normalized boundaries and minimal typed adapters.
- [ ] **H08: Unchosen indirect candidates can reject the chosen invocation.** Section 6. Select destination before ABI/provenance checks.
- [x] **H09: Little-endian `PIECE` construction reversed.** Interpreter now emits low-piece bytes before high-piece bytes and a focused execution test checks the combined address against the canonical high/low values. See [fix execution report][fix-execution]. Broader differential coverage for other opcode semantics remains outstanding.

### Medium

- [ ] **M01: Tail calls remain partly static; indirect tail forms and stack-tail behavior still lack general coverage.** Direct tails now capture dynamic register/stack state at the JMP and accept preceding conditional returns. Indirect tail restrictions and >4-argument tail verification remain open; see Section 8 and [tail-JMP follow-up][tail-fix-execution].
- [x] **M02: Generic edited callback/virtual destination unverified.** The consumer now fails closed when generic dispatch provides no identity; stable identity-aware routing remains supported. RPC integration reimplementation now supplies the concrete table-selected destination and passes the real multi-destination trace regression. Unresolvable generic callbacks are deliberately rejected rather than silently claimed correct. See [fix execution report][fix-execution].
- [x] **M03: Empty recorded mock arguments bypass added actual argument validation.** A known empty recorded argument list now rejects unexpected edited arguments while retaining the existing omitted-edited-arguments tolerance. Consumer regression and full patch SDK tests pass. See [fix execution report][fix-execution].
- [ ] **M04: Indirect self-recursion rejected before replay; recursive/mutual memory not covered.** Section 11. Selected-frame/composite regressions required.
- [ ] **M05: Executed unknown PCs silently skipped.** Section 7. Dynamic decode or explicit incomplete-invocation failure.
- [ ] **M06: Missing semantics and arithmetic/overlay hazards in concrete interpreter.** Section 11. Differential, bounded, instruction-local correctness tests.
- [x] **M07: Focused source filter can report zero-case success.** Focused extension runs now pass `--gtest_fail_if_no_test_selected`; a frontend regression derives a filter from a `#if 0` test and verifies the actual SDK GTest executable exits nonzero. See [frontend report][frontend-fix-execution].
- [ ] **M08: Full scans, stored instruction state, symbolic reproof and broad candidate expansion scale poorly.** Section 12. Benchmark larger traces and remove duplicate proof before raising caps.
- [ ] **M09: Private stack traffic and trace-only dispatch reads fail dynamic route validation.** Section 9. Add private/dispatch event classification and a composite branch + virtual regression.
- [ ] **M10: Dead-path opaque-root promotion changes a scalar invocation argument.** Section 11. Defer promotion to actually used address values.
- [ ] **M11: Callee writes escaping without target readback can be omitted.** Section 9. Capture target-return-visible dependency writes, not only target post-call reads.

### Low

- [ ] **L01: Documentation/status comments lag actual slice.** [analysis README][readme] says memory targets remain single-block; current code runs dynamic branch/loop memory. [proof] module-purpose comment still says “single-block” and [rpc] 424-425 says nested pointers/aggregates remain unsupported although fixed nested graph support exists. [dynamic-plan] mixes completed P01-P09 checkboxes with still-open core coverage checklist. Update precise capabilities and known exclusions, not a broad “dynamic implemented” claim.
- [ ] **L02: Responsibilities are fragmented across admission/proof/interpreter/replay/model/frontend.** Semantic normalization and implicit-receiver handling happen in different places, producing H03/H04 and stale diagnostics. Consolidate canonical ABI/boundary contracts rather than adding another special-case helper.
- [ ] **L03: Exact adjacent object extents are treated as aliases without allocation evidence.** `ensure_object` ([model], 692-705) uses `address - base <= byte_size`, merging a pointer exactly at the current captured end into the same object and extending it. That can mean a legitimate containing array or a separate adjacent allocation; trace addresses alone do not resolve the ambiguity. Preserve independent roots or require additional extent/relationship evidence before merging. No adjacent-allocation failure was reproduced.

### Verified Areas Without Findings

No findings were established in the inspected Windows x64 ordinal/FP register and ordinary stack displacement helper, final return/output comparison copying policy, normalized SDK pointer fixups for valid existing objects, original-target escape blockers, or basic backend-owned path containment. These are bounded inspected strengths, not blanket correctness claims for all source.

## 15. Recommended Next Implementation Plan

This is a recommendation, **not implementation authorization**.

1. **Close false-pass contracts first.** Add immutable synthetic SDK negative regressions for H01/M02/M03 and a production trace fixture where target writes a value then a read-modify-write callee consumes it. Add boundary input memory constraints/version provenance. Do not fix H01 by asserting every overwritten byte unconditionally.
2. **Normalize ABI exactly once.** Support target receiver slot 0; use the same normalized callee slots for direct/indirect/tail effects. Fix H03/H04 with zero/one/many explicit args and mixed FP/stack receiver cases. Add hidden-sret/reference adapters as deliberate subsequent scope.
3. **Move admission to actual dynamic instructions.** Keep architecture/request/prototype checks, but remove rejection of unexecuted p-code/callees/CFG shapes. Decode current PCs from trace bytes with a cache. Reject unknown executed semantics explicitly, never silently skip them.
4. **Use one dynamic boundary model.** Capture concrete destination and register/stack slots at actual CALL/JMP transfer. Normalize any loaded module when possible. Unify direct/indirect/virtual/tail behavior through frame ownership and completion state; avoid all-candidate obligations and entry-prepared tail mocks.
5. **Stream concrete versioned memory/object discovery.** Grow object nodes and pointer edges as executed loads/stores reveal them. Handle local stack nodes crossing calls, pointer-edge changes, indexed pointer arrays, globals/argument aliases, and fresh callee-return objects with relocation-safe identity.
6. **Retain minimal callee observation with sound dependencies.** Collect later caller-observed effects without copying whole allocations. Also retain/verifiably check consumed incoming state; carry input/target-write/external-effect byte versions through loops and consecutive calls.
7. **Validate concrete interpreter independently.** Correct `PIECE`, signed overflow and instruction-local forwarding; add scalar/vector/memory-space tests and original Ghidra semantic comparisons. No speculative symbolic engine is needed.
8. **Prove composite ordinary scenarios through production extraction and generated local runners.** Required matrix: branch + memory + call; loop + calls + aliases; nested loop + dynamic pointer arrays; virtual target method with implicit `this`; transformed direct/indirect tails with five/eight args; global pointer chain mutated by callee; direct/indirect/mutual recursion with memory; target-written pointer edge; imported scalar call; fresh returned object; switch with memory; cold unsupported path not executed. Each gets an intentionally wrong edited implementation that must fail.
9. **Report support honestly and benchmark.** A successful snapshot must state which destination/args/boundary preconditions were checked. Zero tests is not success. Run a realistic analyzed C++ corpus and report invocation acceptance by rejection reason before claiming coverage percentage. Benchmark short and long traces and candidate-rich images; cache generated runner builds where possible.
10. **Remove obsolete static machinery after the dynamic contract replaces it.** Keep proven arena, ABI, context, serialization, comparison, and interference protections. Delete shape-specific proof branches rather than perpetuating two competing extraction models.

### Blunt Final Answer

**Can the current implementation snapshot and test almost any normal C++ function observed in TTD? No.**

It works for a meaningful tested slice, including some branches/loops, fixed pointer graphs, regular stack arguments, known same-image calls, explicit-receiver virtual dispatch, scalar recursion, and direct tail JMPs after early returns with computed arguments. But it still excludes external calls, common switch and indirect-tail shapes, recursive memory, dynamic pointer graphs and mutations, stack-local boundary objects, and fresh returned objects; unrelated unexecuted paths and indirect candidates can still veto an invocation. Its consumer also retains the unresolved callee-precondition gap H01.

The next step is not more static proof special cases. It is to make this principle actually govern admission and state reconstruction:

```text
TTD tells us what happened.
Sleigh tells us what the executed instruction means.
We reconstruct the minimum external state needed to replay that one invocation.
```

## Source and Report References

[execution]: ../../../../../tasks/2026-10-06_10-49-21_ttd-snapshot-deep-review.md
[proof-audit]: ../../../../../tasks/2026-10-06_10-50-31_ttd-snapshot-proof-review.md
[call-audit]: ../../../../../tasks/2026-10-06_10-50-26_ttd-snapshot-call-audit.md
[consumer-audit]: ../../../../../tasks/2026-10-06_10-50-21_snapshot-consumer-review.md
[dynamic-plan]: ../../../../../tasks/2026-10-05_13-55-54_dynamic-ttd-snapshot-coverage-plan.md
[proof]: ../trace_test_snapshot_proof.cppm
[replay]: ../trace_test_snapshot_replay.cppm
[interpreter]: ../trace_test_snapshot_interpreter.cppm
[model]: ../trace_test_snapshot_model.cppm
[abi]: ../trace_test_snapshot_abi.cppm
[extractor]: ../trace_test_snapshot_extractor.cppm
[readme]: ../README.md
[extraction-tests]: ../tests/trace_test_snapshot_extraction_tests.cppm
[fixture]: ../../tests/data/debugger_snapshot_function.cpp
[rpc]: ../../../../../runtime/rpc/backend_service.cppm
[runtime]: ../../../../../sdk/patch/snapshot_test_runtime.cppm
[patch]: ../../../../../sdk/patch/patch_runtime.cppm
[context]: ../../../../../sdk/patch/snapshot_test_context.cppm
[transform]: ../../../../../../re-vscode/extension/src/runtimePatchTransform.ts
[frontend-snapshot]: ../../../../../../re-vscode/extension/src/runtimePatchSnapshot.ts
[extension]: ../../../../../../re-vscode/extension/src/extension.ts

## Implementation Follow-Up (2026-10-06)

The findings marked complete above were addressed in the authorized initial fix batch. The integration and focused unit-test results, failed generic-dispatch experiment and correction, remaining gaps, and exact source changes are recorded in [the implementation execution report][fix-execution] and [the frontend test-selection report][frontend-fix-execution]. The major static whole-body gate and object-graph/boundary redesign findings remain open; this batch does not establish broad ordinary-C++ coverage.

A later follow-up fixed the direct-tail/mixed-exit case reported as `op_90540279-f999-4c7d-91ff-054d8ba4236e`. The analyzer-listed `update_entity_pointer` has an early return followed by a direct JMP; the tail is now mocked from an execute watchpoint on the actually executed JMP, not guessed from entry state. Two RPC regressions pass, including a computed second argument. This is a specific reduction of the H05 static-shape problem, not a resolution of whole-function opcode/callee admission. The raw operation ID could not be queried because no live backend instance or matching Loki log was available. See [tail-JMP fix report][tail-fix-execution].

[fix-execution]: ../../../../../tasks/2026-10-06_11-12-52_start-ttd-snapshot-fixes.md
[frontend-fix-execution]: ../../../../../tasks/2026-10-06_11-13-38_frontend-focused-test-count.md
[tail-fix-execution]: ../../../../../tasks/2026-10-06_12-46-52_fix-tailjmp-snapshot-rejection.md

**Final answer: no. Current static admission, incomplete dynamic object/boundary modeling, and verified consumer blind spots still prevent snapshotting and reliably testing almost any ordinary C++ invocation observed in TTD.**
