# Deep Universality and Correctness Review of TTD Function Snapshots

**Date/start:** 2026-10-07 10:04:25 UTC  
**Reviewer:** Codex  
**Reviewed revision:** `4d7489f` (clean worktree at start)  
**Scope:** TTD invocation discovery/extraction, concrete p-code, normalized JSON, RPC/source generation, patch SDK reconstruction/dispatch/verification, and owning tests.  
**Authorization:** Review and practical validation only; no production fixes.  
**Execution record:** [Task report](../../../../../tasks/2026-10-07_10-04-25_ttd-snapshot-universality-review.md).

## 1. Executive Summary

**No: the current implementation is not yet a reliable almost-any-function snapshot system.** It can isolate useful Windows x64 scalar/object examples, including the recent two-vtable-call `FUN_1400012B0` case. However, extraction remains a hybrid of actual TTD events and a substantial whole-body symbolic proof. Ordinary compiler choices still veto valid concrete invocations. More seriously, an accepted snapshot can pass an incorrect edited function.

The strongest evidence is from the real production path, not a hypothetical unit test:

| Temporary change to the compiled edited function | Observed outcome | Interpretation |
|---|---|---|
| `FUN_140001C80`: replace its object-field calculation with `999` | **Pass** | A mock effect reinstalls the original caller-written `102`, masking the defect. |
| C80: write ID `999` before its callee, restore original ID `22` afterward | **Pass** | The callee consumed ID `22` in the recording, but incoming pointee dependencies are not checked. |
| `FUN_1400012B0`: give its first indirect callee `nullptr, 99` | **Pass** | The recorded callee consumes an object and integer; indirect argument verification is disabled. |
| 12B0: set `*param_1 = 0` immediately before return | **Pass** | The published object's changed vptr is outside the final comparison set. |
| 12B0: increment return / increment final global / choose wrong indirect destination | **Fail / fail / fail** | Scalar/output checks and trampoline destination identity do work for their modeled boundaries. |

These are distinct from the unavoidable fact that one invocation cannot establish equivalence for inputs or branches never recorded. They are failures **on the recorded invocation's own dependencies or externally visible state**.

Highest priorities are sound callee dependencies and output completeness, followed by removing static all-body/candidate vetoes, making the graph and byte ownership evolve with events, and unifying transfer handling. Broad ABI/instruction support is also necessary; simply relaxing existing validation would make the false-pass problem worse.

Evidence labels throughout this report:

- **Demonstrated:** exercised through the real `.run`/RPC/JSON/generated-C++/SDK path during this review.
- **Source-proven:** the current branch or missing operation is directly visible in source; the corresponding machine-code shape was not newly recorded here.
- **Risk:** a concrete concern requiring its own reproducer; it is not presented as a demonstrated defect.

The fixture suite is evidence of specific supported scenarios, not a universality metric. No success percentage is asserted.

### Verified strengths and areas without findings

- The inspected generated adapter invokes the locally compiled edited function; its module/RVA argument is an identity contract. No original-function selection defect was found in that route.
- Original indirect-call syntax survives generation. Relocated executable slots share trampolines by original target identity, and the wrong-target production probe fails.
- The modeled scalar return and selected global-output checks reject the corresponding incorrect production edits. The SDK suites pass, including their isolation-routing checks.
- Repeated target PCs retain distinct execution positions, and supported ordinary calls use positional Windows x64 register/stack slots. These foundations can be retained.
- No new filesystem-containment or atomic-publication safety defect was found in the inspected paths. Existing-name regeneration remains an operational finding, not a reason to remove preservation checks.

These strengths apply to the inspected routes and exercised contracts; they do not establish complete memory, ABI, transfer, or instruction coverage.

## 2. Exact Current Architecture

### 2.1 Scope, assumptions, and source map

The implementation and checked-in tests at the reviewed HEAD were the primary evidence. Historical task/review documents were navigation aids, not accepted as proof. The backend, paired VS Code client, core record, serializer, extraction proof/replay/interpreter, SDK, and owning test sources were inspected. The original Ghidra shift and executor implementations were consulted through `GHIDRA_SOURCE_DIR`.

References below use these source abbreviations; line numbers identify the reviewed revision:

| Key | Source and main responsibilities |
|---|---|
| B | [backend_service.cppm](../../../../../runtime/rpc/backend_service.cppm): `trace_test_snapshot_target` L381, `trace_test_snapshot_rpc` L1178, prototype/type/callee metadata and RPC orchestration. |
| A | [service/runtime_patch.cppm](../../../../../runtime/rpc/service/runtime_patch.cppm): `RuntimePatchArtifactService::edit_function` L70, `create_tests` L130, `transform_function` L417, `render_snapshot_adapter` L492. |
| E | [trace_test_snapshot_extractor.cppm](../trace_test_snapshot_extractor.cppm): asynchronous service worker, cancellation and correlated telemetry. |
| P | [trace_test_snapshot_proof.cppm](../trace_test_snapshot_proof.cppm): `infer_indirect_call_result_use` L36; `analyze_pointer_memory_accesses` L338; normalization L1644; callee ABI L2086; target ABI/body preflight L2364. |
| R | [trace_test_snapshot_replay.cppm](../trace_test_snapshot_replay.cppm): `run_snapshot_extraction` L2891, `resolve_targets` L2735, dynamic instruction callback L2542, target completion L957, mock boundaries L1739/L1826/L2096. |
| M | [trace_test_snapshot_model.cppm](../trace_test_snapshot_model.cppm): plans/active invocation data, memory views L593, snapshot/entry-graph construction L719. |
| I | [trace_test_snapshot_interpreter.cppm](../trace_test_snapshot_interpreter.cppm): scalar evaluation L113, concrete instruction-local evaluation L250, and AMD64 register access L372. |
| ABI | [trace_test_snapshot_abi.cppm](../trace_test_snapshot_abi.cppm): canonical positional locations and implicit receiver normalization. |
| C | [function_test_snapshot.cppm](../../../../../core/domain/function_test_snapshot.cppm): schema vocabulary, `SnapshotMockCall` L250, `FunctionTestSnapshot` L290, structural validation L346. |
| J | [trace_test_snapshot_json.cppm](../trace_test_snapshot_json.cppm): deterministic JSON encoding, `mock_call_json` L227 and checked serialization L315. |
| S | [snapshot_test_runtime.cppm](../../../../../sdk/patch/snapshot_test_runtime.cppm): arenas, path resolution, relocation, dispatch, typed invocation and final comparison. |
| X | [snapshot_test_context.cppm](../../../../../sdk/patch/snapshot_test_context.cppm): thread-local isolation, boxed typed arguments and the machine-frame dispatcher bridge. |
| T | [backend_service_snapshot_tests.cppm](../../../../../runtime/rpc/tests/backend_service_snapshot_tests.cppm): real analyzer snapshot RPC scenarios and selected compiled-runner tests. |
| U | [trace_test_snapshot_extraction_tests.cppm](../tests/trace_test_snapshot_extraction_tests.cppm): interpreter/ABI tests and the large manually described extraction fixture. |
| V | [patch_sdk_runtime_tests.cppm](../../../../../sdk/patch/tests/patch_sdk_runtime_tests.cppm): runtime tests, including hand-authored snapshots and negative cases. |

The paired client is a separate repository: `re-vscode/extension/src/functionSnapshotCommands.ts` L146/L184/L199 sends artifact/extraction RPCs; `extension.ts` L1414 opens the returned editable path. `backendClient.ts` validates response shapes. This review inspected those files but creates no frontend changes.

### 2.2 Actual end-to-end stages

```mermaid
flowchart TD
  UI[VS Code selection / command] --> RPC[Backend RPC: artifact creation / snapshot extraction]
  RPC --> Metadata[Analyzed body + recovered signature + types + candidate callees]
  Metadata --> Gate[Whole-body ABI / opcode / call / memory preflight]
  Gate --> Replay[Ordered TTD call, return, and selected execute events]
  Replay --> Concrete[Concrete Low-p-code memory observations]
  Concrete --> Proof[Symbolic proof over recorded PC sequence]
  Proof --> Entry[Rebuild graph at entry; capture selected call-return effects]
  Entry --> Audit[Second TTD pass: overlapping other-thread writes]
  Audit --> JSON[Validate and atomically publish JSON]
  JSON --> Arena[SDK arena, inputs, object edges, executable trampolines]
  Arena --> Edited[Invoke locally compiled edited function]
  Edited --> Mocks[SDK direct references / indirect trampoline dispatcher]
  Mocks --> Edited
  Edited --> Compare[Recorded call count, expectedReturn, expectedOutputs]
```

| Stage | Input -> output | Assumptions, rejection, and false-pass exposure |
|---|---|---|
| Artifact request | Function ID/style -> editable `.cpp`, adapter `.cppm`, SDK/project files | A derives paths from the active project/backend checkout and preserves existing user files. Direct named functions/globals become SDK references; original indirect syntax remains intact. This does not make arbitrary decompiler C valid C++. |
| Target metadata | Analyzed function -> `TraceTestSnapshotTarget` | B resolves effective signatures/types, obtains decoded body/Low p-code, module/RVA and fingerprint, collects direct callees and possible indirect targets. No independent dynamic decoder replaces missing body instructions. Paths and symlinks are checked. |
| Preflight | Target + loaded module size -> `ScalarAbiPlan` or diagnostic | P validates x64 ABI, every decoded instruction/opcode, static callsite forms, return/tail shape, roots and sometimes the complete memory plan. Cold code can reject before execution. |
| Discovery/replay | Trace/module catalog + selected entries -> active target/mock frames | R uses scheduler-ordered replay with call/return callbacks and execute watchpoints. Entry can also be observed when optimized transfers omit CALL events. Missing/ambiguous module/return boundaries reject. |
| Concrete instruction observation | Callback PC/registers/memory + cached p-code -> ordered LOAD/STORE observations | I evaluates selected target instructions. Repeated PCs at different TTD positions are retained. Unknown PCs are skipped in R rather than decoded/rejected. Interpreter gaps affect address/value trustworthiness. |
| Memory classification | Static or executed p-code sequence -> root/path/byte plans | P still needs symbolic provenance, bounded entry-rooted objects and compatible call candidates. Concrete addresses validate those routes rather than replace them. Effects are selected from subsequent caller reads, not the callee's consumed/read/write set. |
| Normalization | Entry state + plans + saved call-return positions -> portable objects/values | M rebuilds pointer edges from entry memory; R binds mock arguments/results, adds bounded returned objects and executable slot metadata, captures selected inputs/effects/outputs. Mutated/new pointer edges are restricted. |
| Hermeticity | Completed snapshots + captured object extents -> concurrent-mutation decisions | A second full replay checks writes from other threads overlapping entire captured extents during each invocation. This is useful but coarse. It does not prove a complete external-state model. |
| JSON | Structurally valid record -> deterministic file | C validates shape/identities/ranges; J encodes arrays as decimal byte values. R atomically publishes without replacing an existing deterministic name. Structural validity does not establish dependency/output completeness. |
| Materialization | JSON + function identity/fingerprint -> private arena | S validates the runnable header, allocates bounded poison-filled objects, fixes pointer edges, copies inputs, installs cached executable trampolines. No original application is run. |
| Calls | Edited direct `function_reference` or relocated indirect pointer -> next recorded mock | X/S check sequence and known target identity, optionally check boxed ABI values, inject effects, return recorded scalar/object result. Incoming pointee contents are not checked. |
| Comparison | Actual edited return + private arena -> pass/failure | S checks all recorded calls were consumed, `expectedReturn`, and `expectedOutputs`. It does not compare all captured state, input preservation, final pointer topology, or writes outside the selected outputs. |

The adapter calls `run_all_snapshots<&EditedFunction>(..., SnapshotFunctionIdentity{module,RVA}, fingerprint)`. The **function pointer** selects the locally compiled edited implementation. Module/RVA is an identity check; it does not select or execute the original application's function. Snapshot scope intercepts SDK references and disallows original-trampoline escapes.

### 2.3 Current JSON contract

Schema 1.1 contains: version, trace identity, target module/RVA, ABI/fingerprint, invocation/thread/positions/completion/hermeticity, `arguments`, `objects`, `pointerEdges`, `functionPointers`, `inputs`, ordered `mockCalls`, `expectedOutputs`, optional `expectedReturn`, and diagnostics. Each memory value is a portable root/path/offset plus exact bytes. Objects have local IDs, extents, alignment and aliases; pointers are object ID/interior offset or null. Executable slots identify an object/offset and original module/RVA.

`mock_argument` selects **a recorded callee argument** by call ordinal and callee argument index. It can alias the target's argument object; it is not automatically another spelling of the target argument index. Zero-argument source calls currently fall back to that recorded object when applying effects.

`SnapshotMockCall` has arguments/result/effects but **no consumed-input dependency collection, no graph-edge delta and no explicit output-only write set** (C:250). JSON decimal `[85,0,0,0]` means integer 85, hex `0x55`; `[80]` means decimal 80/`0x50`. In the checked 12B0 example, `85 XOR 80 = 5`, and its return is 180. This distinction was preserved in the probes.

Schema declarations allow 32-bit records, TLS and supported exceptions, but the current extractor/standalone runner implement Windows x64 normal-return behavior. A vocabulary entry is not proof of executable support.

## 3. Dynamic Execution Model

The implementation has genuine dynamic elements: copied callback register/stack/position state; per-thread active target/mock frames; concrete call destinations; ordered PC observations; repeated loop PCs; actual results and return-time effect bytes; and a second concurrency pass. Ordinary conditional branches do not require a full static CFG theorem once dynamic memory mode is selected.

It does **not** yet implement the desired single event-driven state machine:

1. `resolve_targets` runs `validate_scalar_abi` before replay (R:2768; P:2363).
2. `requires_dynamic_memory_plan` is selected only for a memory body with a non-tail branch or indirect call (P:2870). Other bodies retain static proof; scalar-only bodies are not fully interpreted.
3. Execute watchpoints use the pre-analyzed body envelope or selected entries/transfers (R:3050). The callback looks up the PC in that map.
4. The callback records concrete accesses, but completion reconstructs an executed instruction list and runs **the symbolic proof again** (R:1000-1082).
5. The object graph is rebuilt from entry memory using the resulting paths (R:1092; M:719), rather than evolved as pointer events occur.

Thus the actual order is often `static gate -> dynamic observations -> symbolic path proof -> entry reconstruction`. TTD is an observer and validator, not yet the authoritative allocator/provenance event stream.

**Unknown executed PCs:** R:2583-2586 simply continues when a PC is absent from the instruction map. The later missing-decoded-instruction check at R:1007 only examines addresses that were already recorded, so it cannot detect these omitted events. Execution outside the static envelope is not watched either. A missing lifted block, thunk or changed code can therefore yield incomplete extraction without that specific incompleteness being diagnosed. Source-proven omission; no new unknown-PC trace was recorded here.

## 4. Static Analysis Still in the Critical Path

The following are separate sources of cold-code or candidate-dependent rejection. All are source-proven; production fixture failures additionally demonstrate some proof/tail restrictions.

| File/function | Current logic | Why a valid concrete invocation can be rejected | Is concrete execution sufficient? / recommended architecture |
|---|---|---|---|
| P:2364 `validate_scalar_abi`, L2571-2605 | Check every instruction's Low p-code against a whitelist. | An unexecuted DIV/userop/missing-pcode block rejects a path that never reaches it. | Yes for the cold veto: fetch/check semantics at executed PC; reject an actually unmodeled operation whose effects cannot be recovered. |
| P:2534-2565, L2839-2847 | Precompute a highest-address terminal transfer and require a static return or recognized tail. | Layout, an extra cold RET, or earlier branch changes tail classification; ordinary switch BRANCHIND is rejected. | Track concrete branch destination/frame completion; reserve ABI proof for the boundary actually crossed. |
| B:522-591 target metadata | Direct callees and terminal-tail candidates are collected from static body; indirect sites enumerate analyzed functions. | Cold unresolved direct callees/prototypes can block preflight. A tail at another terminal block may not be cataloged. | Resolve module/ABI on the observed transfer, optionally using metadata caches. |
| P:2648-2710 direct-call validation | Every static direct callee must have supported same-image ABI; tails must match entry slots/return. | A cold helper with a struct result or external import blocks an unrelated path. | Validate only executed calls; normalize actual transfer-time argument values. |
| P:2470, L224-329 address facts | Whole-body backward storage facts seed opaque pointer interpretation. | Cold dereferences can promote entry integers to pointers; reused varnode keys are not instruction-versioned facts. This can also misclassify supported paths rather than merely reject. | Version address/data facts by executed operation and concrete values. |
| P:2872 `analyze_pointer_memory_accesses` static mode | Straight-line memory paths are proved before replay. | All static memory/call evidence is required even if an earlier transfer delegates the rest or metadata includes irrelevant code. | Run one concrete memory event path for all targets; preflight should not need a separate body proof. |
| P:688-751 dynamic memory proof | At an executed indirect site, iterate all compatible candidates and validate their pointer arguments. | An **unselected** candidate with a typed pointer lacking origin rejects the actual scalar callback at L730. | Yes: select the TTD-resolved target first and validate only its observed ABI/dependencies. |
| P:36 `infer_indirect_call_result_use` | Scan later instructions by numeric PC until another call/return; infer pointer/FP/integer class. | A cold later load/store can dictate class; an executed back-edge/nonmonotonic successor can be missed. A returned value only passed to RET can be treated as ignored. | Infer actual use on the dynamic def-use chain; use recovered ABI where trustworthy. |
| P:1644 normalization | Pair PUSH/POP-shaped saves by sorted instruction address. | Numeric address order is not control-flow/execution order; multiple epilogues/branch-specific saves can pair incorrectly or destroy provenance. | Observe concrete stack slots, lifetime and nonvolatile values per frame. Retain exact CALL/RET plumbing suppression, not all-path save pairing. |
| P:1013/1016/1032/1035, M:1055 | Require fixed entry pointer paths and reject mutation/indexed pointer graphs. | Objects created or linked on the actual path cannot be represented even when their concrete addresses are known. | Event-driven graph nodes/edges and boundary deltas. |

The restrictions cannot be fixed safely by deleting error branches while leaving the same plans. The plans currently carry safety, aliasing and relocation responsibility. Replace their all-path assumptions with dynamic evidence first.

## 5. CFG / Branch / Loop Coverage

| Shape | Current status | Important qualification |
|---|---|---|
| If/else, early return, multiple normal returns | Supported within the ABI/opcode/root subset. | All decoded blocks still pass preflight; an unexecuted unsupported block can veto. |
| Nested branches and joins | Dynamically ordered memory proof can handle supported concrete paths. | No general CFG interpretation is needed, but fixed symbolic routes must still resolve. |
| Loops/back edges/nested loops | Repeated PC events at distinct TTD positions are retained. | One million observed instructions; proof/graph restrictions still apply. |
| Break/continue | No separate construct is necessary for supported direct branches. | Their generated p-code and reachable memory/call shapes determine support. |
| Switch/jump table | **General BRANCHIND is rejected** (P:2839). | A very narrow terminal indirect-tail shape is accepted; it is not switch support. |
| Branch + memory | Dynamic mode rebuilds input/output sets for the selected path. | Concrete observations validate symbolic routes; they do not make arbitrary addresses portable. |
| Branch + mock | Covered by the extraction fixture's branch/mock example. | Cold direct-call ABI checks remain. |
| Loop + repeated mocks | Ordered runtime records can replay repeated calls. | Static call-plan indexes remain in byte ownership; extraction of changing effects needs composite regression coverage. |
| Loop + pointer mutation | **Not general**. | Pointer-edge mutation and nested/indexed pointer table rules reject common list/array traversals. |

`dynamic_instruction_callback` deduplicates only equal PC **and equal TTD position** (R:2604); revisiting a PC on the next iteration remains distinct. This is a verified strength. At completion the instructions are copied in observed order, including repeats.

A remaining ownership hazard is `ByteState::last_target_write_after_call`, which stores a **static plan index** (P:343/L1140). Two dynamic occurrences of the same callsite share that index. For `call(p); *p=1; call(p); read(*p)`, a write after the first occurrence can appear to be after the second too, suppressing the second effect. This is a source-proven identity mismatch and a concrete regression scenario; a newly recorded reproducer was not run.

## 6. Memory and Object Graph Model

### 6.1 What is represented

Portable identity is correctly separated from original process addresses. A root is a target argument/receiver, module+RVA, mock argument or mock return; traversal uses field offsets/dereferences and a terminal range. Object IDs preserve shared aliases and interior offsets. Arenas reconstruct addresses locally. This is necessary architecture, not overengineering.

The current **discovery** remains plan-first. P carries `PointerOrigin`, affine offsets and nested paths through p-code; M queries those paths at entry and allocates bounded objects. R validates each concrete LOAD/STORE against a proved route. It is not enough that TTD reports a readable address.

### 6.2 Detailed coverage

| Case | Current behavior / evidence |
|---|---|
| `p->field`, fixed offsets | Supported if rooted in a normalized argument/global. Negative/overflowing/out-of-bound offsets reject. |
| `root->next->value` | Fixed nested entry paths can be captured; maximum path depth is bounded. Edges must agree with entry bytes throughout execution (R:811/L1157). |
| Linked-list/tree traversal | A bounded concrete traversal whose fixed entry edges are representable may work; growing path lengths and mutable links are not general support. There is no independent dynamic allocation/edge event engine. |
| `items[index]` | Limited affine entry-scalar indexing is modeled. Index variables computed from loads, loop-carried origins and arbitrary runtime expressions are not generally normalized. |
| `root->items[index]->field` | Nested dynamic indexing and indexed pointer tables explicitly reject (P:1013/L1016). |
| Target writes pointer field, then follows it | Explicit rejection at P:1032; writing a slot already used as a graph edge rejects at L1035. |
| Interior aliases | Existing object+offset normalization works when insertion order/extents allow it. |
| Partially overlapping pointers | `ensure_object` (M:752-783) merges only certain later/interior bases, otherwise rejects overlapping allocation descriptions. Reversing root order can change representability. |
| Larger ordinary buffers | Per-object extraction extent is 64 KiB; SDK total arena bound is 256 MiB. This is a current limit, not a semantic requirement of TTD. |
| SIMD copy/store | Proof memory widths are limited to 1..8 bytes (P:970), despite wider concrete byte vectors. A normal 16-byte vector/object copy is blocked. |
| Target stack traffic | RSP-relative implementation-private loads/stores are excluded/treated as local spill ranges. That is correct for private stack layout. |
| Stack-local object passed to callee | A derived RSP address is not promoted to a portable boundary object; callee pointer provenance/normalization rejects (P:862; R:1989). `int temp; helper(&temp)` is an ordinary missing case. |

### 6.3 Entry graph assumption

M:1055-1107 resolves all required pointer field paths using an **entry** memory view. A child set by a preceding callee or caller STORE is therefore either absent at entry or disagrees with the immutable edge check later. The schema has static `pointerEdges` and raw byte effects, not versioned graph deltas.

Executable slots have the same limitation: one slot selecting two different targets during one invocation is rejected (R:222). Aliases are portable allocation identities, but their lifetime/publication changes are not modeled.

Recommended core: allocation interval identity + offset, dynamic edge events, byte versions and per-boundary normalized deltas. Keep original addresses only in ephemeral extraction state; serialize no original stack/RSP locations.

## 7. Byte Provenance Model

`analyze_pointer_memory_accesses` uses byte maps carrying `input`, `output`, `written`, last target write after call, and pointer-edge flags (P:343). It can distinguish a target read-before-write from a local target definition in a supported route. It does **not** capture a complete temporal dependency graph.

| Scenario | Actual current treatment | Correctness consequence |
|---|---|---|
| Read `*p`, write `*p=x+1`, reread | Initial read becomes input; store becomes expected output; edited C++ computes the later read normally. | Good basic contract; fixture `snapshot_store_then_read` exercises it. |
| Target writes 10; callee adds 30; caller reads result | Caller post-call read is assigned to a matching latest-call effect and recorded return-time bytes are injected. | No verification that the callee saw 10; a wrong pre-call state can be masked. |
| Callee changes byte; caller overwrites 123 | Target-owned later definition takes precedence when byte flags establish it after the latest static call plan. | Correct in straightforward single-call cases; repeated-call identity risk described in section 5. |
| Callee changes byte; caller never rereads it | No caller LOAD selects that byte as a mock effect; callee writes are opaque. | Escaping output-only effects can disappear entirely. |
| Callee does not change byte; caller rereads a previous target write | The reread can still become a mock effect. | Demonstrated C80: original caller writes 102; mock injects 102, masking caller's wrong 999. |
| Two consecutive callees; first produces value, second does not touch it; caller reads | Selection is based on the latest matching call plan, not writer provenance. | State can be attributed to the last call regardless of the actual producing dependency. |

R:324 and R:401 recheck original-trace effect/input stability at target exit, excluding modeled superseding writes. This helps detect some unexplained original-trace changes. It **does not validate edited pre-call state** and cannot repair missing dependency information.

The required replacement is an event/version model: first external consumption -> input; caller STORE -> target version; callee read-before-own-write -> boundary dependency; callee write -> boundary effect; later caller STORE -> new target version; externally visible final version -> output. A post-call read alone is not evidence of a callee write.

## 8. Calls and Mock Boundaries

### 8.1 Shared concepts and remaining split paths

All successful mock records eventually use `SnapshotMockCall` and one ordered SDK expectation vector. This is a useful common endpoint. Extraction still has separate logic for direct calls, analyzed indirect candidates, unprototyped indirect calls, highest-address direct tails, and restricted indirect tails. Self-recursion is another special case.

R:1826 captures positional callee-entry ABI values; R:2096 captures the immediate result at the matching dynamic return. Dynamic mode saves call-return positions, then captures only effect ranges discovered by caller proof at target completion (R:578). Direct-reference execution boxes C++ call arguments; trampolines capture an ABI frame and identify a target token.

The desired common boundary does **not** exist in full. Current records lack consumed memory dependencies, graph/lifetime changes and all escaping writes. External modules are not normalized into the same transfer model. Machine shape still determines acceptance.

### 8.2 Demonstrated dependency failure

The original recorded C80 call has ID 22, argument 4, callee return 26, target-written health 102 and target return 128. The direct callee C60 reads ID at offset 8 and adds it to argument 4. In a temporary edited source:

```cpp
// Original health calculation is retained.
*(int4 *)(param_1 + 8) = 999;
iVar1 = FUN_140001C60_();
*(int4 *)(param_1 + 8) = 22;
return iVar1 + *(int4 *)(param_1 + 0x18);
```

The compiled snapshot test **passes**. With the real callee, its return would use 999 rather than 22; restoring ID afterward cannot repair that return dependency. The SDK instead returns recorded 26 without reading the object. This is demonstrated, not an inference about unexecuted inputs.

The second C80 probe replaces the health calculation itself with `999`. It also **passes** because the callee effect injects recorded 102 even though C60 never changes health. In the recording, that 102 was produced by the caller, not by the callee.

Relevant contracts: P:1069-1080 assigns caller reads to effects; C:250 has no dependency member; S:177-194 verifies selected argument values, copies effects and decodes result; S:922-949 compares pointer **identity**, not pointee contents.

### 8.3 Direct argument policy

`verify_call_arguments` returns immediately when the edited source supplies no arguments (S:927), even when `verifyArguments` is true and recorded arguments are nonempty. This preserves decompiler zero-argument calls, but it is also an unchecked ABI erasure path. Nonempty actual vectors receive count/value/normalized pointer checks. This compatibility policy must be explicit and supplemented with the callee's observable consumed dependencies; fabricating or ignoring all values cannot establish equivalence.

## 9. Indirect / Virtual Calls

### 9.1 What the trampoline path gets right

The recorded TTD call supplies the concrete destination. `functionPointers` associates a captured storage slot with original module/RVA. S:463-471 caches one executable trampoline per normalized target, so duplicate slots reuse it. Windows x64 stubs preserve the four GP/four XMM argument positions and entry RSP, attach a target token, enter the shared dispatcher, and return RAX/XMM0 (S:409). The dispatcher checks that token's original target against the next recorded callee (S:218).

The real 12B0 snapshot contains two distinct executable slots at vtable offsets 0 and 8. Original source expressions remain:

```cpp
uVar1 = (**(code **)*param_1)();
pcVar2 = (char *)(**(code **)(*param_1 + 8))(param_1);
```

The generated primitive `code = uint8(...)` permits the legacy unprototyped syntax to compile. There is no source-level indirect-call wrapper in this production path. A deliberate first-call destination change was rejected with `Edited function selected an unexpected indirect callee or changed call order.` Same-result callbacks are therefore not interchangeable when selected through known trampolines.

### 9.2 Remaining blockers and soundness gaps

- **Unrelated candidates still matter:** P:688-751 validates candidate argument origins before selecting the observed destination.
- **A pointer-sized prior LOAD is mandatory:** `observed_executable_pointer_slot` R:94-119 scans recent observations whose numeric PC is at most the callsite and within 64 bytes. It matches the loaded **value**, not a complete def-use chain. A callback passed in a register, loaded far earlier, or selected across a nonmonotonic CFG can fail. Register-indirect and memory-indirect are not equally general.
- **Potential wrong slot:** two loads containing the same target may cause value-only matching to select an unrelated slot. That risk needs a dedicated reproducer.
- **Slot mutation is forbidden:** R:222 rejects a slot changing target within an invocation. Different invocations can have different target identities because each has its own snapshot.
- **Return class is inferred statically:** P:36 scans following numeric PCs, which is not the dynamic value-use path. Unknown targets are handled only inside the same image.
- **Indirect arguments are disabled wholesale:** ordinary CALLIND plans set `verify_arguments=false` (P:2768). S:222 then does not decode/check actual arguments; effects fall back to recorded roots. This is broader than tolerating only the genuinely unavailable argument positions.

In the real 12B0 probe, the first indirect call was changed to `(**(code **)*param_1)(nullptr, 99)`. The selected real callee's generated body reads its object at offset `0x20` and consumes its integer parameter. Nevertheless the edited test passed with recorded result 180. The separate second-call `nullptr` probe also passed, but that callee returns a fixed kind string and does not use the receiver; **that second probe alone is not a behavioral counterexample**.

The stub ABI machinery is a good basis. It needs reliable executed def-use/source-slot capture, target/slot lifecycle modeling, and dependency-directed argument verification. It should not be discarded in favor of rewriting source calls.

## 10. Tail Calls

Direct tails now capture argument state at the actual JMP instruction, which supports transformations such as `helper(x+1)` in the tested shape. The earlier assumption that entry register **values** must remain unchanged has been improved. Important static assumptions remain:

- Only the highest-address unconditional terminal direct JMP is selected (P:2534-2565; B:522).
- A direct tail's callee argument count must not exceed the target entry count; each positional storage/class/width must match (P:2686-2702). Introducing arguments, adapting integer/FP class or using general stack slots is rejected.
- Direct self-tail recursion is rejected (P:2682).
- Return ABI must match the target (P:2710).
- Indirect tail selection requires no ordinary RET and no earlier control transfer, then a same-image compatible candidate with at most four arguments, no pointer arguments and no pointer return (P:2561/L2790-2833).
- An indirect tail to another selected target can take the selected-target replacement path rather than ordinary mock routing (R:2311/L2420), making batch selection a residual behavior risk.

Consequences: `return helper(a,...,h)` is not established by the ordinary eight-argument CALL test; `return next->virtual_method(x)` is blocked by indirect-tail pointer rules; `if(x) return foo(x); else return bar(x);` can depend on layout and which terminal JMP is numerically last.

A general dynamic boundary should capture current ABI values and the delegated frame's completion, regardless of CALL versus JMP. Only the return/frame mechanics differ. Source-proven restrictions; the focused suite also produced an actual tail-argument rejection in `SnapshotCreationCapturesObjectAndCalleeResultWithRegisterSavePair`.

## 11. External-Module Calls

Same-image-only support is a major ordinary-program coverage blocker. `resolve_targets` resolves analyzed callees only under the target's module identity (R:2800). Direct preflight requires an analyzed same-image callee (P:2663). Unprototyped indirect fallback also limits the destination to the selected module (R:1739); unsupported transfer handling reports the absent same-image identity (R:2031).

The SDK's module-qualified identity/reference vocabulary is wider than extraction. A CRT scalar helper, `memcpy`, a Win32 function filling a plain output structure, or a helper in another engine DLL is **not fundamentally unsnapshotable**. TTD can establish module/RVA, ABI values, consumed memory and writes. Those calls should use the same boundary with module metadata loaded on demand.

Distinct difficult cases remain: native handles with later operations, allocator/free lifetime, synchronization, I/O/kernel state, asynchronous completion and exceptions. They require resource/lifetime adapters or explicit unsupported diagnostics. They do not justify rejecting every external scalar/memory call.

## 12. ABI / Stack Args / `this`

### 12.1 Extraction

The strongest current ABI feature is canonical Windows x64 positional location calculation: slot 0..3 selects RCX/RDX/R8/R9 or XMM0..3 according to parameter position, not an independent floating-point counter. Later arguments use stack slots; pre-call and callee-entry offsets differ by the return-address slot (ABI:103-142). Eight-argument and pointer stack-argument tests exist. There is no arbitrary four-argument cap on ordinary CALLs.

| Value/shape | Extraction | Generated typed adapter / SDK |
|---|---|---|
| Integer/bool/enum/unknown 1..8 bytes | Supported with normalized positional metadata. | Scalar boxing/unboxing and exact bytes. |
| Float/double | XMM positional input and return support. | Typed values supported; indirect decoding uses a **`type.float` fingerprint-prefix heuristic** (S:242/L364), which is not a general ABI-class tag. Custom typedef identities are a risk. |
| Pointer / integer-encoded address | Resolved typed pointers or p-code-proven opaque register roots. | Object+offset relocation; integer-width target arguments can receive arena address bits. |
| Unknown pointer pointee / `void*` / function pointer parameter | Typed pointer descriptors generally reject unknown/void/function pointees (P:2400/L2144). | Typed function-pointer target parameters have a static assertion (S:662); the trampoline slot path does not fix parameter adapters. |
| Stack pointer parameters / register-stack aliases | Supported in tested fixed-root cases. | Typed expansion reconstructs aliases through arena objects. |
| References | Usually lowered to address ABI values if metadata permits; not a full source reference model. | Function reference returns and tested reference-return adapters are not supported. |
| Aggregate by value, hidden sret, small ABI structs | Not canonicalized as supported scalar slots. | `FunctionTraits`/materialization cannot reproduce arbitrary aggregate lowering. |
| Variadic prototypes | Explicitly rejected. | Generated `code(...)` syntax is an unprototyped-call escape hatch, not full typed variadic ABI support. |
| Other architecture/convention | Extractor supports little-endian Windows x64 only. | Runner likewise restricts its ABI/header. |

Small structs, sret and vector types are common in optimized C++ math/game code; these are normal ABI adapter gaps, not exotic functions. Unknown decompiler metadata should be treated as uncertainty at the relevant ABI positions, not as permission to accept an unverified boundary.

### 12.2 Hidden receiver

`normalize_windows_x64_implicit_this` (ABI:60-97) inserts a synthetic slot 0 pointer where needed, renumbers explicit parameters and normalizes convention. This is preferable to separate hidden indexing in every caller. It is applied both in callee inference and validation; clearing `this_call` makes the second normalization normally idempotent.

The heuristic considers an existing first pointer already explicit if it is named `this` **or stored in RCX**. A first explicit pointer parameter incorrectly assigned RCX by incomplete metadata can therefore suppress the missing receiver. The prototype fingerprint in B is computed before this normalization, while extraction operates on normalized slots. Current helper tests cover simple implicit/explicit receivers, not member+mixed-stack parameters+alias effects end to end.

Recommended contract: one versioned normalized ABI signature with explicit receiver/sret/parameter roles, class, width and location. Use it consistently for extraction, JSON, fingerprints, trampoline decoding and generated typed adapters.

## 13. Recursion

Normal nested mock completion uses both matching return address and a nested-call depth counter (R:2048/L2096); a repeated static return PC alone does not finish the outer frame. This addresses the prior mutual-recursion wrong-result issue. The supplied alpha/beta example is also checked in T:1532 and the additional-example matcher.

Direct self-recursion is treated differently: it is excluded from mock plans and the edited function recurses locally. Scalar recursive fixture coverage exists. A memory-bearing self-recursive target explicitly rejects at P:804 because private recursive state cannot be separated by the current memory proof. General recursive object mutation, recursive local boundary objects, and recursive virtual/tail variants are therefore not established.

Mutual recursion normally becomes an opaque callee boundary for the target's direct dependency; the callee's own nested execution is counted for correct completion but not replayed as edited code. This is compatible with isolation **if** boundary dependencies/effects are complete, which currently they are not. Snapshotting each recursive entry separately and selecting several related targets must not change boundary semantics; the selected-target tail path needs regression coverage.

No newly recorded recursive-memory trace was created in this review. The existing focused test expecting the symbol name `mutual_alpha` failed against a function named `FUN_140001180`; that assertion failure does not itself show dynamic frame correlation is broken.

## 14. Fresh Objects / Pointer Mutation

R:477 can normalize a previously unseen mock pointer result into a new bounded arena object, even without an entry alias; R:735 grows it for flat caller-observed bytes. The real 12B0 case returns an interior pointer into the already captured vtable object and correctly injects byte 80 through `mock_return`.

This is useful partial support, not a general allocator/graph model:

- Ordinary **direct** mock proof clears volatile origins after the call but does not install a returned-pointer RAX origin (P:874-899). `p=factory(); return p->value;` can fail before the later return-object capture is useful. The indirect path has a separate returned-pointer rule (P:760-792).
- A nested pointer under a mock return explicitly rejects (P:1463); flat returned-object bytes are the supported case.
- Target return pointers must resolve inside captured objects (R:1252). A target-produced fresh pointer without a modeled boundary/root rejects.
- Publishing `object->child=factory()` and following or returning it requires an output pointer-edge delta, which the current graph does not have.
- Pointer-valued STOREs not recognized as existing graph edges can remain raw scalar bytes. Module/vtable addresses can then be persisted with ASLR-loaded values rather than normalized identities; constructors are a reproducible shape to add, not something to solve by comparing preferred/raw addresses.
- SDK materializes all objects before invocation, including objects conceptually created later. Allocation availability/free/reuse and ownership are not modeled.

The required portable representation is fresh object ID + allocation/lifetime event + edge/byte effects at the producing boundary. Original address equality alone is insufficient if memory is freed/reused during the invocation.

## 15. Globals / TLS

Direct same-image module globals are well represented as module+RVA, privately allocated through aliases and resolved by `data_reference`. Global inputs and target STORE outputs are checked; the 12B0 85/80/5 experiment confirms global effects and target XOR execution work in the modeled route.

Global pointer chains are supported only insofar as fixed entry paths resolve through the same symbolic graph. They are not equivalent to support for arbitrary mutated/global-indexed pointer graphs. Global/argument aliases can merge where object extents and root ordering permit it; ambiguous partial overlap rejects.

Callee global effects are selected from caller reads. The demonstrated C80 snapshot does **not** include C60's escaping write to `DAT_14000302c`, because C80 never reads that global. 12B0's first callee also writes another global (`DAT_140003030`) that is absent from its snapshot. These omissions are actual captured-record evidence of the output-only policy.

TLS exists in schema vocabulary but S:820 rejects its resolution. The interpreter does not map a general FS/GS/TEB model. Ordinary C++ `thread_local`, CRT per-thread state and engine TLS therefore remain unsupported without explicit modeling. TLS and cross-module globals need stable module/thread-relative identities; copying original process addresses is not an acceptable substitute.

## 16. Sleigh/P-code Interpreter Correctness

### 16.1 Implemented subset

The concrete interpreter is instruction-local, with fresh callback state at every target instruction. This avoids propagating stale register values across different TTD instructions. Within an instruction it stores exact varnode keys and evaluates bounded little-endian bytes. Supported scalar operations include copy/cast, sign/zero extension, add/subtract/multiply, pointer arithmetic, bitwise operations, shifts within its accepted range, integer comparisons and boolean operations. PIECE concatenates low then high bytes correctly; SUBPIECE selects a byte range. Focused tests verify scaled address calculation, iteration recomputation, PIECE order and unresolved-address diagnostics.

The register reader covers AMD64 GPR slices, RIP, raw flags and XMM registers up to 16 bytes. It is not an AVX/YMM/ZMM/segment/TLS interpreter.

### 16.2 Correctness gaps

| Issue | Current evidence | Consequence / required change |
|---|---|---|
| Instruction-local control flow ignored | I:322 skips operations without outputs except explicitly handled LOAD/STORE; BRANCH/CBRANCH do not update a p-code operation PC. | Semantics containing internal conditional branches are traversed linearly. Both arms can be observed/evaluated. Implement internal p-code execution flow, distinct from following TTD's machine-instruction CFG. |
| No instruction-local STORE-to-LOAD forwarding | I:315 appends a STORE observation but does not update a memory overlay; later LOAD calls the original callback reader. | A same-instruction read of just-written bytes sees pre-instruction memory. Use an overlay with partial-byte writes and ordered reads. |
| Exact-key register cache, not overlapping byte storage | I:73/L254/L269 keys `(space,offset,size)` and `read_input` falls back to callback state for different slices. | A write to a slice followed by a wider/overlapping read can see old bits. Model byte-addressable register storage, including zero-extension semantics encoded by p-code. |
| Whitelist and evaluator differ | P:1572 accepts carry/overflow/popcount and several FLOAT operations; I:113 does not implement them. | Unknown results are tolerated only until a relevant LOAD/STORE value/address consumes them; branch+FP store and flag-dependent addresses fail. A static whitelist does not establish semantics. |
| DIV/REM, FLOAT_DIV/SQRT, userops | Missing in whitelist and/or evaluator. | Ordinary arithmetic, intrinsic, SIMD and REP/userop code can veto a whole function. Add effect-aware semantics or recover observed values safely; never silently ignore memory/control effects. |
| Overshifts reject instead of p-code result | I:176 returns unavailable for count >= width. | Original Ghidra `OpBehaviorIntLeft.evaluateBinary` returns zero; `OpBehaviorIntSRight` returns sign fill/zero. This is a semantic mismatch even though x86 instruction masks often constrain their immediate generated shift counts. |
| Wide memory differs between layers | I accepts broader byte payloads, but P's memory proof accepts only 1..8-byte accesses. | Normal vector stores/copies remain unsupported; widening only the interpreter is insufficient. |

Original comparison sources (paths relative to `GHIDRA_SOURCE_DIR`): `Ghidra/Framework/Emulation/src/main/java/ghidra/pcode/opbehavior/OpBehaviorIntLeft.java`, `OpBehaviorIntSRight.java`, and `ghidra/pcode/exec/PcodeExecutor.java` (`stepOp` L225, LOAD/STORE handlers L368/L419, branch handler L529). Ghidra dispatches branch operations through a p-code frame and writes STORE data into execution state. This review inspected those original files; it did not claim a complete emulator compatibility audit.

These semantics gaps are source-proven. No temporary production fixes or new checked-in interpreter tests were added. Add same-instruction conditional, overlapping-slice, partial STORE/LOAD, overshift and wide-copy differential tests before broadening acceptance.

## 17. Concurrency / Hermeticity

`run_snapshot_extraction` replays segments sequentially in scheduler order, then performs a second full replay with merged write watchpoints. Each accepted invocation stores entry/completion positions, owner thread, and the **entire allocated object extents** (R:1432-1454). `concurrent_memory_write_callback` compares other-thread writes against those intervals/ranges (R:1657).

Verified strengths: cross-thread writes are checked by time interval, not solely by reconstructing a writer's call stack; duplicate static PCs do not identify invocations; process-wide historical memory queries use `GloballyConservative` instead of assuming a callback's thread-local view contains all writes.

Limitations:

- A write to an unused byte/hole inside a captured object rejects the invocation. The range can include unused prefixes, alignment gaps, vtable storage and bytes needed only after the interference. This is over-conservative compared with live consumed bytes.
- A write that is overwritten before any relevant read can still reject. No byte-version liveness resolves its relevance.
- Conversely, **uncaptured** callee-consumed memory/output-only effects are outside the audit range. The existing audit cannot certify dependencies that extraction never discovered.
- Same-thread asynchronous/kernel/resource state is not covered by an other-thread RAM watchpoint policy. The hermetic flag describes the implemented model, not a universal environment proof.
- A newly returned object is watched over the whole invocation interval even if it became relevant only later; allocation lifetime is absent.

Recommended granularity is relevant byte ranges and consumption/publication intervals, plus explicit environment/resource boundaries. Keep fail-closed handling for unexplained changes to consumed state; avoid rejecting unrelated writes simply because a broad object extent contains them.

### Historical memory-view correctness

`SnapshotCallbackMemoryView::query_buffer` positions a **shared** memory cursor only on its first query (M:627). In `complete_invocation`, an entry view is queried while rebuilding the graph (R:1092), then `capture_dynamic_mock_effects` repositions that same cursor to saved callee-return positions (R:1136), after which pointer-edge validation reuses the entry view (R:1157). Its local `positioned=true` does not establish that the shared cursor is still at entry. This is a source-proven historical-query contract bug; a dedicated trace showing the resulting wrong bytes was not recorded here. Use an owner-controlled cursor position cache keyed by thread/position, a scoped seek guard, or independent cursors/views with enforced ownership.

## 18. Output Completeness

Current `expectedOutputs` is primarily the final values of byte ranges flagged by **target STOREs** during proof (P:1140; R:1262-1424). It is not a complete external visibility policy. Mock effects are a different collection and normally contain only bytes later read by the target. SDK completion compares the expected output collection alone (S:984-991).

| Example | Current outcome |
|---|---|
| `void f(P* p) { p->health=10; }` | Supported fixed rooted STORE becomes a final output even without a reread. |
| `void f(P* p) { helper(p); }`, helper sets health | The opaque callee STORE is not discovered from target LOAD/STORE proof. Health can be absent from both effects and outputs. |
| Caller writes health; helper does not touch it; caller reads health | Health can appear as a spurious mock effect, hiding wrong caller writes (demonstrated C80). |
| `p->child=factory()` | Missing pointer publication/edge-delta support; not generally a portable output. |
| Edited implementation adds a write to an input-only/pointer field | No edited memory-access tracking or preservation comparison catches it unless a selected output/return later differs (demonstrated vptr clearing). |

C80's successful production JSON includes target health output 102 but omits its callee's global write. 12B0's JSON includes the caller's global XOR output but not the first callee's other global/object mutations. These records demonstrate the current selection policy directly.

Do not fix this by serializing every stack write or every byte of a large object. Define external allocation identity/lifetime and visibility: final changed/live bytes reachable through entry external roots, published return/edge roots and globals, including relevant callee-produced versions. Serialize final pointer topology as normalized object/executable identities. For already captured external bytes/edges not expected to change, preserve a comparison contract or a bounded edited-write monitor so an extra observable write cannot silently pass.

## 19. False-Positive Risks

### 19.1 Real production-path experiment record

The existing real-ready extension backend was live in the required worktree and was selected explicitly through discovery. No new worktree or UI E2E tests were used. The original generated implementation and JSON were backed up; temporary incorrect source edits were restored after every workflow invocation. The temporary probe runner used `subprocess.run(..., timeout=120)` and recorded child exit status and duration.

Reproduction commands (workspace/instance variables are the values returned by local discovery; no bearer token is stored here):

```powershell
.\runtime\rpc\rpc-agent.bat discover
$instanceId = 'op_4998f2165775459855c2c4101bffab10'
$params = @{ functionId = 'function-5368713904'; tracePath = $tracePath } |
    ConvertTo-Json -Compress
$payload = [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($params))
.\runtime\rpc\rpc-agent.bat call-base64 $instanceId traceTestSnapshot/create $payload

# For C80, create the actual backend-owned editable file and adapter first.
$params = @{ functionId = 'function-5368716416' } | ConvertTo-Json -Compress
$payload = [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($params))
.\runtime\rpc\rpc-agent.bat call-base64 $instanceId runtimePatch/createTests $payload
# Then traceTestSnapshot/create with the same trace and C80 function ID.

# Run from the generated project's recode/build directory after each temporary edit.
cmake --workflow --preset recode-runtime-patch-tests
```

12B0 regeneration created one complete schema-1.1 snapshot, zero unsupported invocations (backend 45 ms). Operation `op_2a2bf9ab9d164a01b4fefda4c0d7f9ca`, trace `c7dbb6fbd6a2b638f1c57944ca1a0437`. C80 artifact creation and extraction also succeeded; extraction reported 40 ms, one complete snapshot. Operation `op_af9d3004ea6e4395bdc7cea2467af80d`, trace `e655f4f99e73bc427a0a46c58734fb23`.

The initial attempt to regenerate an existing 12B0 deterministic filename failed as designed with an I/O diagnostic, before the backup/regeneration step. Failed operation `op_712893c954a64dfda2b600e62e82bfde`, trace `875c6e310434ad1790f1ee72f961f28e`. This was not an extraction semantic failure.

| Probe | Exact edit to generated body | Workflow result | Duration, seconds |
|---|---|---|---:|
| P0 | Original 12B0 | Pass | 7.375 |
| P1 | First call: `(**(code **)*param_1)(nullptr, 99)` | **False pass** | 6.656 |
| P2 | Insert `*param_1=0;` before return | **False pass** | 5.907 |
| P3 | Return `(uVar3 & 0xffffffff)+1` | Expected failure: return differs | 6.359 |
| P4 | Global XOR result `+1` | Expected failure: normalized output differs | 5.797 |
| P5 | First call uses slot `*param_1+8`, then returns 0 | Expected failure: unexpected indirect callee/order | 5.766 |
| P6 | Original C80, compiled beside 12B0 | Pass | 19.562 |
| P7 | C80 health assignment RHS becomes `999` | **False pass** | 7.609 |
| P8 | C80 sets ID 999 before C60, restores 22 afterward | **False pass** | 6.922 |
| P9 | Second 12B0 call uses `nullptr` receiver | Pass; **not counted as semantic false pass**, because that callee ignores its receiver | 7.016 |

All reported pass/failure outcomes came from compiled GTest execution. Negative probes P3/P4/P5 returned workflow exit 8; positive and false-pass probes returned 0. The runner's own successful completion must not be confused with its recorded child's test exit.

P5 returns early deliberately so a mismatched pointer-returning mock cannot be dereferenced after the bridge defers its error. This tests identity failure; it does not claim the runtime safely contains all erroneous native accesses.

### 19.2 Additional audited false-pass classes

| Class | Assessment |
|---|---|
| Wrong pre-call pointee state | **Demonstrated P8**, and no dependency field exists. |
| Wrong indirect destination / wrong callback with same return | Known relocated target identity is checked; P5 fails. No false pass demonstrated for that route. Register-only/unrelocated escapes are an unsupported gap, not an accepted known-target route. |
| Missing/extra arguments | Indirect checks disabled; P1 passes. Direct zero actual arguments bypass count/value checks; nonempty mismatches are checked. |
| Wrong alias relationship | Typed nonempty pointer arguments compare object ID/offset. Empty direct vectors and all disabled indirect vectors bypass it. No additional alias-specific trace was recorded. |
| Wrong pointer edge / extra final write | **Demonstrated P2**. Final pointer topology/preservation is not compared. |
| Missing output-only callee write | **Demonstrated record omission** in C80/12B0; no final output check exists for those absent bytes. |
| Wrong branch with same scalar return | Can pass if differences lie only in unselected state; existing wrong-damage-branch test catches its selected health output. A branch changing neither observable state nor boundaries is not a defect. |
| Wrong fresh object identity | Typed normalized returned pointer identity is checked. Publication topology/lifetime and unchecked indirect argument aliases remain gaps; no new fresh-allocation counterexample claimed. |
| Skipped executed instruction | Source-proven silent omission at R:2583. Whether a particular omitted instruction produces a false pass depends on its effects; no new machine trace was recorded. |
| Added native writes outside arena | SDK does not instrument ordinary C++ stores. There is no general memory-write contract/fault sandbox; do not describe isolation as containing arbitrary invalid edited code. |

Single-input testing naturally allows unrelated implementations that happen to match all observed behavior for that input. The findings above concern behavior the snapshot ought to observe for that same input, so they are not excused by that limitation.

## 20. False-Negative / Over-Rejection Risks

Most common rejection families are cataloged exhaustively by rule in section 23. High-impact examples are:

```cpp
int f(int x) { if (x == 0) return 1; return x / expensive_divisor; }
// Invocation with x==0 can still fail the whole-body opcode gate.

int f(Node* n, unsigned i) { return n->items[i]->value; }
// Nested dynamic pointer table is rejected despite a concrete TTD address.

int f() { int temp=5; helper(&temp); return temp; }
// Escaping local has no normalized boundary object.

Node* f(Node* n) { n->next=factory(); n->next->value=1; return n->next; }
// Fresh pointer publication and edge mutation are not modeled.

int f(int k, P* p) { switch(k) { /* jump table, memory, call */ } }
// Ordinary BRANCHIND is outside the supported terminal-tail exception.
```

Other ordinary blockers: same-image prototype dependence, CRT/DLL calls, aggregate/sret/variadic ABI, scalar-only recursion distinction when memory is added, SIMD transfers, dynamically changing callbacks, non-entry affine indexes, general tail stack arguments and unusual epilogue layouts.

Actual focused-suite rejection: `SnapshotCreationResolvesIndirectCallbackDestinationPerInvocation` reported `P-code INT_ADD at instruction 0x14000129C consumes a proven pointer root but has no supported execution-carried provenance rule.` This is the pointer-proof layer rejecting a normal indexed callback dispatch, not missing evidence that TTD executed it.

Necessity distinctions matter. Unreadable trace bytes, actual unresolved effects, ambiguous allocation/ABI facts and unmodeled resource dependencies should reject. Cold instructions, unused target candidates, static highest-PC layout and immutable entry-path rules are not fundamental constraints of a recorded invocation. Resource/time limits are reasonable protections, but diagnostics should identify them as configurable/practical limits rather than impossible function shapes.

## 21. Test Coverage and Missing Composite Tests

### 21.1 What existing tests establish

| Layer | Existing evidence | What it does not establish |
|---|---|---|
| Core schema | [function_test_snapshot_tests.cppm](../../../../../core/tests/function_test_snapshot_tests.cppm): versions, IDs, pointer edges, mock ordering, roots, array strides, exceptions and diagnostics. | Semantic completeness of dependencies/effects/output visibility. |
| JSON | [trace_test_snapshot_json_tests.cppm](../tests/trace_test_snapshot_json_tests.cppm): deterministic text and stable identity distinct from callsite address. | Correct extraction of an arbitrary real instruction/path. |
| Interpreter/ABI | U:24-297: 5 interpreter and 6 ABI helpers. | Internal p-code branches, memory forwarding, register overlap, carry/div/FP/wide operations, member+stack composite ABI. |
| Extraction fixture | U:2851: one large test with many manually described p-code targets over a real debugger fixture. Includes branches, loops/nested loops, indexed bytes, nested pointers, stack pointers, scalar recursion, virtual/indirect calls, global concurrency, call effects and tails. | Manual semantic descriptions do not replace testing production decoding for every shape. No full dynamic mutable graph or consumed-callee dependency model. The test skips without its required trace/program environment. |
| Real analyzer RPC | T:446-2130: callbacks, tails, eight args, mutation branch, pointer/unknown types, recursion, callee results, supplied function examples including 12B0. | General compiler layout and test order independence. Some cases hard-code old RVAs/names. |
| Compiled generated runner | T:835/T:1136 compile source and assert positive/negative runs. Additional example invokes a compiled local implementation through the SDK. Artifact integration test checks original indirect syntax and primitive `code` type. | Wrong pre-call memory, omitted output-only writes, wrong final pointer graph, absent ABI args. |
| SDK | V:966 onward: inputs/outputs, aliases, nested paths, six/eight args/mixed slots, cached identity trampolines, repeated calls/order, zero-argument fallback, bad return/output/header, pointer return, symlink rejection. | Hand-authored JSON repeated calls do not prove extraction assigns per-iteration provenance correctly. Existing tests actually accept zero-argument fallback. |

### 21.2 Validation performed in this review

1. `ctest --test-dir build -N -R 'snapshot|rpc|patch|win_ttd_analysis'`: registered SDK, RPC and analysis entries. The analysis executable was not built in the preserved build; its tests were **not claimed as run**.
2. SDK focused CTest: both entries passed, 0.669 s. `build.bat patch --test` then confirmed the preserved SDK build and passed both entries again (7.594 s total, 0.52 s CTest).
3. With `TTD_TEST_TRACE` set to the real-ready analyzer recording and `GTEST_FILTER=BackendServiceIntegrationTest.Snapshot*`, RPC CTest ran 11 cases: **5 passed, 6 failed**, 135.798 s.
4. The additional analyzer example case **passed alone** in a fresh test process, 29.454 s. Its failure in the preceding eleven-case run therefore exhibits an order/shared-state dependency, not simply an unsupported 12B0 recording. The fixture service and analyzed project are shared for the suite (`backend_service_integration_tests.cppm` L563/L662).
5. Real generated-project probe workflows are listed in section 19; they independently establish current production execution and false passes.
6. Broader RPC CTest, with `GTEST_FILTER` removed and the same analyzer trace: **110 tests across 17 suites, 102 passed, 8 failed**, plus a suite-teardown failure. Wall time was 583.989 s (CTest 583.84 s); the 600 s per-test timeout was not reached. The six snapshot failures recur. The two additional failures are classified below rather than attributed to the snapshot algorithm without evidence.

The six failures in the eleven-case run were:

| Case suffix | Observed failure / assessment |
|---|---|
| `SnapshotCreationResolvesIndirectCallbackDestinationPerInvocation` | Unhandled pointer-root `INT_ADD` at `0x14000129C`; actual extraction rejection. |
| `SnapshotCreationCapturesUnknownPointerObjectFields` | No analyzed function entry `0x1400018B0`; legacy address assumption. |
| `SnapshotCreationPairsMutualRecursionReturnWithItsDynamicFrame` | Expected name `mutual_alpha`, actual `FUN_140001180`; legacy name assumption, not proof of frame-pairing regression. |
| `SnapshotCreationCapturesObjectAndCalleeResultWithRegisterSavePair` | Old B60 entry resolves a tail shape that rejects callee arguments; test still names the old layout. |
| `SnapshotCreationCapturesUnknownScalarReturnFromZeroArgumentCallee` | Old B00 entry produced a constructor-like void snapshot with no mock; expected one call. |
| `SnapshotCreationCapturesAdditionalAnalyzerFunctionExamples` | 12B0 value/shape predicate failed after prior cases; **passed alone**. Shared metadata/prototype mutations need isolation/reproduction. |

The source analyzer PE and copied RPC PE had identical SHA-256 values. No fixture-copy mismatch was found. This review does not silently rewrite baselines, change tests or repair shared metadata. Passing individual scenarios while the group fails is not a green suite.

Additional broader-run failures:

| Case / stage | Exact symptom | Assessment |
|---|---|---|
| `GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi` | MSVC C1083: cannot open standard header `cstddef`; compiler child exit 2, test 28.357 s. | Compiler-environment setup failure in the standalone type-layout compile. The generated snapshot CMake workflows and the SDK build wrapper succeeded. No aggregate-layout logic conclusion is drawn from this failure. |
| `RecordedTraceRpcStepOverAndOutStayAtCallerBoundaries` | `TTD symbol was not found: compute_value`; test 0.051 s. | The supplied analyzer trace does not satisfy that test's symbol contract. It is not evidence of a newly observed step-over/frame regression. |
| `BackendServiceIntegrationTest::TearDownTestSuite` | `Unable to clean integration project root: The directory is not empty.` at integration test L615. | Cleanup failure is reported separately; the remaining file/handle owner was not established. |

Validation commands used the preserved worktree build and were each run once unless specified: SDK focused CTest once, SDK wrapper once, eleven-case RPC filter once, additional-example-only RPC filter once, and broad RPC CTest once. No broad rerun or unrelated full-project build was warranted for a review without production edits. The focused analysis executable was absent, so its source-level coverage is explicitly distinguished from tests actually executed.

After the probes, both edited generated source files were restored and the two-function workflow passed (6.797 s). The review-created C80 build directory was moved out of the live generated project into the temporary review artifacts, and the original one-function workflow passed again (7.422 s). The regenerated 12B0 JSON is byte-identical to its saved original. In total, twelve generated workflow invocations took 93.188 s; none required source fixes.

### 21.3 Required missing composites

| New regression | Positive/negative contract |
|---|---|
| Nested branch + loop + virtual call + pointer mutation | Concrete path captures changing links and per-call state; wrong updated edge fails. |
| Loop + repeated indirect calls + register/stack aliases | Per-occurrence ordinal/version, correct alias identity; changing one callback argument/effect fails. |
| Member + implicit this + mixed FP and fifth/eighth pointer args | One canonical slot map across extraction/dispatcher/typed adapter. |
| Conditional tail virtual call + transformed/stack args | All actual exit transfers supported regardless of numeric block order. |
| Recursive object graph mutation + repeated return PCs | Frame identity and versions stay distinct; wrong ancestor effect fails. |
| Switch + object read/write + mock | BRANCHIND follows the recorded destination without all-candidate proof. |
| External DLL scalar/memory call + output-only object write | Stable cross-module identity; incoming dependencies and escaping effects survive. |
| Callee reads target-written memory then mutates it | Wrong pre-call byte fails before effect injection. Include the demonstrated C80 wrong-store/changed-ID cases. |
| Factory result + nested child publication + caller dereference | New nodes/edge versions/lifetimes normalized and compared. |
| Global pointer chain + consecutive callees + output-only effect | Attribute bytes to actual producer/consumer, retain final escaping writes. |
| Cold unsupported block / unused incompatible candidate | Unexecuted code cannot veto an otherwise modeled invocation. |
| Unknown executed PC / internal p-code branch / STORE-LOAD forwarding | Decode or fail closed; interpreter matches original semantics. |

These should use actual compiled fixture bytes/TTD and the production decoder/RPC/runner where possible, with manually described unit semantics used for precise interpreter isolation. Test names should identify the invariant, not a transient preferred RVA.

## 22. Performance / Scalability

The current implementation prioritizes safety through bounded objects/instruction counts, but has unnecessary repeated work:

- Every target preflight scans its whole body; indirect sites enumerate a potentially broad analyzed-function candidate set (B:568; P:2751). This tends toward sites × candidates, with repeated ABI checks.
- Dynamic completion copies the full executed instruction sequence, including loop repeats, and runs symbolic proof again. Up to one million instruction records plus vectorized memory bytes are retained per invocation.
- Byte provenance is held in ordered byte maps, producing per-byte tree overhead before ranges are coalesced. Large buffers multiply allocation/comparison costs.
- Completed snapshots/observations stay in memory until the trace/audit/publication phases; `limit=0` is unlimited. The first pass still traverses the full trace after selected limits are reached.
- Concurrency adds a second full replay. Merged broad object ranges reduce watchpoint count but amplify irrelevant write hits. The callback scans observations for interval/range matches (R:1657), so many invocations and writes can multiply work.
- Historical memory capture seeks one shared cursor across entry/call-return/exit positions, with the ownership bug noted in section 17. Correct caching needs an explicit owner, not private view flags.
- SDK allocates one executable page per unique target trampoline, not a compact slab. Cache reuse within a runtime is good; thousands of unique callbacks cost thousands of pages/protection transitions.
- SDK path/object normalization often scans arena allocations/aliases linearly; object indexing would help when the graph grows.

Measured on this fixture, semantic extraction itself reported 40-45 ms for one target. CLI/RPC wall time was about 4 s on the 12B0 regeneration. Generated workflow iterations were mostly 5.8-7.6 s; the new second adapter first compile took 19.6 s. The eleven-case RPC run took 135.8 s, dominated by initial analysis and generated-project builds, not enough evidence for large-game throughput claims.

Recommended performance work follows correctness architecture: cache decoded semantics per code identity/PC; keep execution events small; interval-index allocations; sparse versioned ranges; actual target ABI cache; dependency-directed callee tracing; interval-index audit observations; early stop when requested completed limits permit; and bounded/streamed completed snapshots. A universal extractor need not emulate all arithmetic if TTD already gives subsequent machine state, but it must correctly identify every relevant memory/control effect and instruction-local effective address.

## 23. Complete Unsupported/Rejection Table

This inventory covers current extraction/preflight/normalization rejection rules and separately the structural/runtime gates that can prevent a produced snapshot from running. Repeated diagnostic branches implementing the same rule are grouped, with their source locations listed; they are not omitted just because the wording differs. Batch setup/I/O failures are distinguished from unsupported invocation semantics. Source keys/functions are defined in section 2. Rows are ordered by ordinary-program impact within those groups, not by source order.

**Necessity** includes the requested category. A check can be necessary **under the current incomplete representation** while the restriction itself is removable with a dynamic replacement. “Fundamental” below means insufficient evidence/identity cannot be accepted soundly; it does not mean the machine-code form can never be supported. Safety bounds are temporary resource policies, not fundamental TTD semantics.

### 23.1 Ordinary semantic/architecture blockers

| ID | Rejection | File/function | Trigger | Common real-world example | Necessary? | Severity | Recommended fix |
|---|---|---|---|---|---|---|---|
| R001 | Any decoded unsupported opcode, including cold code | P `validate_scalar_abi`:2597; whitelist:1572 | Opcode outside static set anywhere in body | Cold division, intrinsic, vector/userop block | Architecture leftover; no cold veto needed | high | Validate effects only on executed semantics; add missing executed semantics. |
| R002 | General indirect branch | P:2839; memory proof:682 | BRANCHIND outside the narrow terminal-tail case | Optimized switch/jump table | Unnecessary conservative restriction | high | Follow actual TTD branch destination and frame ownership. |
| R003 | Direct callee lacks same-image analyzed prototype | P:2663/819; R:2031 | Missing, external or unvalidated callee identity/ABI | CRT/engine DLL helper or import | Architecture leftover | high | Resolve actual destination/module and normalized boundary ABI/dependencies. |
| R004 | Unused indirect candidate cannot prove pointer argument | P memory proof:706/730/753 | Any compatible candidate lacks metadata/origin | Callback site with mixed possible signatures | Unnecessary conservative restriction | high | Validate the actually selected target, not every candidate. |
| R005 | Unrooted LOAD/STORE | P:990/904; R:1193 | Effective address not in a symbolic argument/global/mock route | Pointer derived from a loaded index/object | Architecture leftover; replacement portable binding required | high | Discover allocation/byte state from concrete access and bind its external root. |
| R006 | Target mutates an entry pointer edge | P:1032/1035; R:1159 | Write then load pointer, write used slot, or observed edge differs from entry | Linked-list update, object child replacement | Architecture leftover | high | Version and serialize normalized edge changes. |
| R007 | Indexed pointer table | P:1016 | Dynamic index accesses a pointer-producing slot | `items[i]->field` | Architecture leftover | high | Normalize concrete slot/object identity for this event. |
| R008 | Nested dynamic index | P:1013 | Dynamic displacement below a dereferenced pointer | `obj->items[i]` | Architecture leftover | high | Dynamic object + interior-offset events. |
| R009 | Unsupported pointer-root operation/join/displacement | P:1234/1254/1293/1335 | Multiple pointer roots, non-affine address op, overflowing/negative bound | Masked callback index, pointer difference, loop-carried index | Architecture leftover; real overflow still needs handling | high | Executed versioned provenance and concrete address normalization. |
| R010 | Memory-bearing self recursion | P:804 | Target calls its own entry while memory proof is active | Recursive tree walk/update | Architecture leftover | high | Per-frame allocation/byte versions and unified recursion boundary policy. |
| R011 | Local/other pointer passed to mock not normalized | P:862; R:1989 | Callee pointer is outside modeled argument/global graph | `helper(&local)` | Architecture leftover | high | Portable temporary boundary object with local lifetime. |
| R012 | Mock-return nested pointer route | P:1023/1463 | Returned pointer followed through another pointer edge or wrong occurrence | `factory()->child->x` | Architecture leftover | high | Dynamic fresh graph and per-boundary result identity. |
| R013 | Direct factory pointer loses proof origin | P:874-899, later:990/1335 | Direct CALL clears RAX origin; later dereference is unrooted | `p=factory(); return p->x;` | Likely bug / inconsistent call paths | high | Install observed normalized return origin for every call form. |
| R014 | Memory access width/space unresolved or outside scalar proof | P:904/970 | Non-RAM, unresolved operands, or width >8 | 16-byte SIMD load/store, structure copy | Reasonable temporary gap | high | Byte-range/wide semantics; explicit address spaces. |
| R015 | ABI parameter class/width/pointee not supported | P target:2400-2448; callee:2144 | Aggregate, hidden indirect value, void/unknown/function pointee, no fingerprint, size not bounded | Struct/sret, `void*`, callback parameter | Reasonable temporary gap | high | Canonical lowered ABI and dynamic pointer roots; typed adapters. |
| R016 | ABI return class/storage unsupported | P:2518/2185 | Aggregate/sret/unresolved unknown return or incompatible RAX/XMM storage | Vector/struct result, ambiguous decompiler return | Reasonable temporary gap | high | Explicit return ABI roles/classes and adapters. |
| R017 | Variadic or no-return prototype | P:2384/2103 | Prototype flags outside supported normal ABI | Logging/format helper; fatal handler | Reasonable temporary gap | high | Variadic position/dependency model; explicit non-return completion handling. |
| R018 | Tail callee requires more/different entry slots | P:2686/2691/2701 | More args or storage/class/width differs from target entry | Tail helper gets constants/new args or stack args | Unnecessary conservative restriction | high | Capture actual transfer-time ABI, independent of entry signature. |
| R019 | Indirect tail has no permitted scalar candidate | P:2833 | >4 args, pointer arg/result, mismatched return, unknown/external target | Virtual/member tail dispatch | Architecture leftover | high | Unified actual transfer and frame delegation. |
| R020 | Tail/normal return layout is not recognized | P:2534-2565/2847; B:522 | Tail not highest PC, earlier branch/RET excludes indirect tail, no static return | Conditional tails, reordered cold blocks | Unnecessary conservative restriction | high | Delimit actual completion dynamically. |
| R021 | Executable source slot not found | R:1802/1916, helper:94 | No matching prior 8-byte LOAD within numeric-PC window | Register callback argument, pointer loaded far earlier | Architecture leftover | high | Executed def-use/source-slot or explicit ABI executable root. |
| R022 | Executable slot changes destination | R:222 | Same stored slot has two targets in one invocation | Callback/vtable mutation in loop | Architecture leftover | high | Executable edge versions and boundary relocation events. |
| R023 | Indirect result class not inferred | P:2744; R:1760 | Static caller-side scan cannot classify use | Return forwarded through branch/back edge | Architecture leftover | high | Actual use/ABI evidence, not ascending-PC scan. |
| R024 | Post-call caller read lacks latest-call alias | P:1126 | Fresh read after call without proved argument/global effect route | Unrelated helper followed by unchanged object input read | Unnecessary conservative restriction | high | Byte producer/consumer provenance; retain original input when unchanged. |
| R025 | Mock pointer argument loses graph on rebuild | R:1114/1979/622/2212 | Rebuilt graph excludes pointer or relevant pointer is null | Dynamic object passed through callee | Architecture leftover; actual null dereference must reject | high | Event graph and boundary normalization. |
| R026 | Required entry pointer path null/unreadable | M:1071/1098/1122/1151 | A planned field path cannot be traversed at entry | Callee creates/links child later | Architecture leftover for later-created path; missing actual bytes fundamental | high | Resolve/version path at its consumption event. |
| R027 | Partial overlapping objects cannot be merged | M `ensure_object`:769/778/783 | Different bases/overlap not recognized as one allocation | Interior argument precedes allocation-base alias | Unnecessary conservative restriction | medium | Canonical interval identity/merge independent of insertion order. |
| R028 | Target pointer return outside captured objects | R:1252 | Non-null result lacks normalized allocation identity | Freshly allocated/published object | Reasonable temporary gap | high | Discover returned allocation/lifetime and visible closure. |
| R029 | New mock result cannot be captured/rebound | R:1124/2167/729/1389 | Extent/identity unavailable or lost during rebuild | Allocator/factory result | Architecture leftover | medium | Retain dynamic node identity and extent independently of entry rebuild. |
| R030 | TLS root cannot execute | S `resolve_path`:820; I register mapping:372 | TLS data needed | `thread_local` engine/CRT state | Reasonable temporary gap | high | Stable TLS/thread identity and adapter. |

### 23.2 ABI, proof, bounds and snapshot graph gates

| ID | Rejection | File/function | Trigger | Common real-world example | Necessary? | Severity | Recommended fix |
|---|---|---|---|---|---|---|---|
| R031 | Missing/inconsistent signature or parameter types | P:2378/2386/2394/2103; B:414 | No prototype or mismatched normalized type vector | Partially recovered function/member | Fundamental until ABI evidence exists | high | Recover/canonicalize observed ABI; retain actionable uncertainty. |
| R032 | Unsupported architecture/byte order/convention | P:2382/2392/2101/2106 | Not little-endian verified Windows x64 | x86/ARM/vectorcall/custom convention | Reasonable temporary gap | high | Add explicit architecture/convention adapters. |
| R033 | Parameter storage not one positional location | P:2430-2448/398/553/2144 | Wrong register/slice/width, indirect flag, unresolved opaque stack root | Split aggregate, opaque pointer fifth arg | Reasonable temporary gap | medium | Canonical lowering; dynamic roots for stack/address-valued parameters. |
| R034 | Void descriptor conflicts with return storage | P:2482/2158 | Void has nonzero bytes/register | Bad recovered prototype | Fundamental metadata conflict | medium | Repair ABI metadata; do not guess return silently. |
| R035 | Unknown callee return lacks immediate integer-use proof | P:2185, helper:1923-2011 | Unknown type not consumed by accepted next-op rule | Returned bits copied/branched before use | Architecture leftover | medium | Dynamic use/ABI class with bounded unknown bytes. |
| R036 | No decoded instruction/p-code body | P:2530 | Body metadata empty | Analysis omitted a function/block | Reasonable temporary gap | high | Decode executed bytes on demand. |
| R037 | Decoded instruction has empty p-code | P:2585 | Any instruction lacks Low p-code, even cold | Unsupported decoder result in cold block | Architecture leftover for cold code; gap if executed | high | Check executed semantics; explicit incomplete fallback. |
| R038 | Direct RAM COPY cannot normalize | P:2583; normalizer:1643 | RAM-to-RAM/unrecognized COPY shape | Lifted direct memory move form | Reasonable temporary gap | medium | Normalize complete read/write effects with byte semantics. |
| R039 | Entry/image-relative identity invalid | P:2532/432; R:2944 | Entry below RVA/base or invalid arithmetic | Stale image metadata | Fundamental identity mismatch | medium | Validate/refresh code identity. |
| R040 | Direct call/tail p-code shape conflicts | P:2648/2654/2656/2672/2679 | Missing/multiple normalized op, bad target space/RVA/length/fallthrough | Decoder mismatch, unusual transfer | Reasonable temporary gap | medium | Detect actual transfer and verify decoded mechanics. |
| R041 | Direct self tail call | P:2682 | Terminal JMP back to selected entry | Tail-recursive loop optimization | Architecture leftover | medium | Dynamic same-frame iteration/delegation model. |
| R042 | Tail return class differs | P:2710 | Callee and target return width/class mismatch | Tail ABI adapter/thunk | Reasonable temporary gap | medium | Explicit result adaptation at actual boundary. |
| R043 | Indirect call/tail shape or extent malformed | P:2733/2736/2739/2800/2803/2806 | Multiple/absent op, conflicting flow, target/length out of image | Stale decoded body | Fundamental missing/inconsistent evidence | medium | Validate executed transfer with current bytes/PC. |
| R044 | Unobserved branch/unresolved direct boundary in memory proof | P:682/687/800/811/819/824/836 | Dynamic ordering/call plan absent or ABI inconsistent | Indirect/internal flow not recognized by plan | Architecture leftover | high | Common dynamic boundary/event ownership. |
| R045 | Incoming stack arg not read in complete ABI slot | P:912 | Partial/unsupported load of incoming positional arg | Compiler reads subfield/low byte of stack arg | Unnecessary conservative restriction | medium | Slice-aware ABI value consumption. |
| R046 | Affine indexed range invalid | M:816/852/1116/1145; R:634/745/1278/1324/1380/2221/2270 | Negative, overflow or >64 KiB displacement/extent | Large array, interior pointer with negative index | Reasonable temporary gap; true overflow unsafe | medium | Signed/interior offsets and configurable sparse allocation bounds. |
| R047 | Object extent/address bound exceeded | P:998; M:759; R:128/745/1380 | >64 KiB or uint64 overflow | Large buffer/array | Reasonable temporary resource limit | medium | Sparse ranges, configurable budget; retain arithmetic checks. |
| R048 | Global root/range outside loaded image | P:1002; M:1041; R:668/1313/2259 | Bad module/RVA/range | Cross-module pointer/global or stale identity | Architecture leftover for cross-module; actual mismatch fundamental | medium | Module-qualified dynamic allocation/range lookup. |
| R049 | Provenance sequence/depth cannot represent path | P:623/1213 | Sequence overflow or nested-origin depth limit | Long traversal/very deep graph | Reasonable temporary resource limit | medium | Explicit bounded dynamic event/graph budgets. |
| R050 | Mock-return range has no occurrence/result | P:1459/1463; R:717/1361/1370 | Missing ordered call or non-null normalized result | Pointer-producing call not correlated | Fundamental until identity resolved | medium | Dynamic boundary ordinal/result ownership. |
| R051 | Tail pointer effect dynamic displacement unsupported | P:1543 | Effect root cannot normalize tail-transformed offset | Interior pointer passed in tail | Architecture leftover | medium | Normalize actual transfer pointer/offset. |
| R052 | Conflicting entry pointer slots or overflowing pointer field | M:883/898 | Same slot different object, slot/address overflow | Aliased mutable/cyclic graph | Fundamental conflict for static graph; architecture leftover for temporal change | medium | Version edges, check actual bounded slots. |
| R053 | ABI entry bytes cannot be read / null required root | M:977/1012 | Stack/parameter capture fails or actual planned dereference is null | Incomplete trace; invalid pointer invocation | Fundamental missing evidence | medium | Read actual ABI state; diagnose exact slot/position. |
| R054 | Required pointer/input bytes unreadable | M:903/1128/1157 | Entry pointer or input range partially absent | Trace gap/uncommitted page | Fundamental without complete bytes | medium | Reject precise consumed range; resolve at actual event rather than unnecessarily at entry. |
| R055 | Executable slot outside captured object/target module | R:180 | No portable storage owner | Heap/global callback root omitted from plan | Architecture leftover | medium | Discover/bind slot owner dynamically. |

### 23.3 Dynamic replay, boundary and hermeticity gates

| ID | Rejection | File/function | Trigger | Common real-world example | Necessary? | Severity | Recommended fix |
|---|---|---|---|---|---|---|---|
| R056 | Entry return boundary absent | R `begin_target_invocation`:1501 | No readable nonzero CALL/tail return PC | Incomplete trace, nonstandard trampoline | Fundamental until completion is identifiable | high | Dynamic frame/unwind/delegation evidence; explicit incomplete result. |
| R057 | Nested target/mock interval not complete | R:970/1219; end-of-trace cleanup | Nested frame survives enclosing return or trace ends | Exception/non-return/trace truncation | Fundamental under normal-return contract | high | Supported completion adapters or reject precisely. |
| R058 | No observed instruction path | R:987 | Dynamic target produced zero watched instructions | Missing event delivery/static envelope mismatch | Fundamental observation gap | high | Coverage accounting and on-demand decode/watch. |
| R059 | Recorded PC/observation mismatch | R:1009/1041 | Recorded address missing map, observation count/op count inconsistent | Stale semantics, callback mismatch | Fundamental inconsistent evidence | high | Verify actual effect stream; count executed internal p-code operations correctly. |
| R060 | Concrete LOAD shape/address/bytes invalid | I:282/286/289; R:1073 | Bad RAM operands, unavailable address or incomplete read | Unknown instruction/userop/register mapping | Reasonable temporary semantics gap or fundamental unreadable bytes | high | Effect semantics, correct instruction-local state, exact diagnostic. |
| R061 | Concrete STORE shape/address/value invalid | I:304/312; R:1073 | Bad operands or value/address unavailable | FP/SIMD/flag-based store | Reasonable temporary semantics gap | high | Byte semantics/TTD observed-value recovery with full effect coverage. |
| R062 | Dynamic effect has no saved return/call plan | R:581/590/598/610/2191 | Ordinal, callee/site or pending-return record mismatch | Repeated/mutual calls, missing callback | Fundamental unresolved boundary; plan dependence removable | high | Unified dynamic boundary identity and completion. |
| R063 | Missing independent memory cursor during dynamic effects | R:1141 | Historical query resource unavailable | Replay API setup failure | Fundamental missing resource | medium | Fail clearly; enforce cursor lifetime/ownership. |
| R064 | Mock call fallthrough/site not unique | R:1841/1862/1897 | No fallthrough, prepared tail mismatch, ambiguous plan selection | Tail/optimized callsite ambiguity | Architecture leftover where concrete frame identifies call | high | Actual boundary frame/position instead of static fallback matching. |
| R065 | Positional mock argument unreadable | R:1942 | ABI register/stack bytes absent | Stack argument trace gap | Fundamental missing consumed ABI evidence | medium | Exact location/position diagnostics; don't invent arguments. |
| R066 | Mock effect/return range cannot resolve/bind | R:622/634/683/717/729/745/2212/2221/2229/2259/2270 | Null root, invalid index/address, lost result object | Fresh/local/mutated object effect | Architecture leftover for modeled objects; invalid actual access fundamental | high | Dynamic object identity and actual boundary ranges. |
| R067 | Mock effect bytes unreadable at boundary | R:645/694/758/2239/2280 | Partial pointer/global/returned-object read | Trace lacks relevant memory | Fundamental missing evidence | medium | Capture actual relevant effect version, reject unreadable bytes. |
| R068 | Modeled effect cannot be rechecked at target exit | R:335/343/354 | Path/bytes unavailable or address overflow | Mutated link or missing final memory | Architecture leftover for temporal path; missing bytes fundamental | medium | Versioned object+offset, not re-traversing stale paths. |
| R069 | Modeled effect changed without recognized superseding write | R:382 | Final trace bytes differ from saved effect | Consecutive call, missed writer, external mutation | Fundamental unexplained effect under current evidence | high | Capture producer/version and all relevant boundaries. |
| R070 | Entry input cannot be rechecked or changed unexplained | R:412/423/441 | Path missing/unreadable or changed outside modeled output/effect | Mutable graph, unmodeled writer | Fundamental unexplained consumed-state change; entry-only path policy removable | high | Consumption/version events and final visibility contract. |
| R071 | Output root/path/index/bytes invalid | R:1270/1278/1287/1296/1313/1324/1332/1341/1361/1370/1380/1389/1405/1414 | Target/global/mock-return output loses identity, exceeds bound or is unreadable | Fresh pointer publication, missing final page | Fundamental without portable final identity/bytes | high | Dynamic normalized final output set. |
| R072 | Nested depth counter overflow | R:2057/2077 | Counter cannot represent nesting | Pathological recursion | Reasonable temporary resource limit | low | Explicit bounded frame IDs/depth diagnostic. |
| R073 | Indirect tail replaces target without modeled boundary | R:2320 | Selected-target/transfer routing cannot delegate completion | Tail to another selected function | Architecture leftover | high | Batch-invariant dynamic frame delegation. |
| R074 | Indirect-tail target/ABI not permitted or return PC unreadable | R:2451/2480/2499 | Destination outside candidate set/mismatched ABI/no caller return | Virtual tail, external tail, stack args | Architecture leftover; missing return evidence fundamental | high | Actual destination/ABI plus frame completion. |
| R075 | One-million-instruction dynamic limit | R:2617 | Recorded target path too long | Long loop/process-buffer routine | Reasonable temporary resource limit | medium | Streaming/budget options; bounded diagnostics. |
| R076 | Direct tail destination outside module | R:2659 | Same-image bound violated | Cross-module tail thunk | Architecture leftover | high | Module-qualified transfer identity. |
| R077 | Another thread writes a captured range in invocation window | R:1657/3225 | Any overlapping other-thread write, even unused byte | Shared object counter unrelated to consumed fields | Unnecessary conservative restriction for non-live bytes; true interference must reject/model | high | Relevant byte/version/lifetime audit. |
| R078 | Target module absent/ambiguous/RVA out of range | R `resolve_targets`:2752 | Zero/multiple matching basenames or invalid entry | DLL reload/multiple images, wrong trace | Fundamental unresolved identity | high | Stable module load/build identity rather than basename alone. |
| R079 | Duplicate requested target entry | R:2828 | Two request targets map to same trace PC | Aliased catalog/batch duplication | Reasonable input restriction | low | Deduplicate compatible identities or reject clearly. |

### 23.4 Batch setup, replay and publication failures

These are often returned as batch errors/failed targets rather than `unsupported` invocations; callers must not describe all of them as “no execution in trace.”

| ID | Rejection | File/function | Trigger | Common real-world example | Necessary? | Severity | Recommended fix |
|---|---|---|---|---|---|---|---|
| R080 | Trace/test folder/project metadata validation | B:340/381; RPC create handling | Missing/unregistered/non-`.run` path, missing tests, unsafe symlink/escape, missing query/function identity | Wrong trace selection or source tree | Fundamental safety/input contract | medium | Preserve containment; actionable stage/path diagnostics. |
| R081 | TTD unavailable or cannot initialize | E worker; R:2895-2937 | Missing API/runtime, nonexistent trace, open error, missing replay/memory cursor | Dependency/install/trace integrity issue | Fundamental runtime resource | medium | Explicit setup/integrity remediation. |
| R082 | Execute/write watchpoint registration fails | R setup:3050-3093/3188 | Provider refuses required watchpoint/batch size | Large graph/batch | Reasonable provider/resource gap | medium | Bound/split batches, alternate complete observation strategy. |
| R083 | Replay/audit interrupted, errored, or callback throws | R:3096-3137/3204-3220 | StopReason error/interruption, callback failure | Trace/runtime failure | Fundamental incomplete evidence | high | Do not publish as complete; retain correlated diagnostic. |
| R084 | Cancellation requested | E worker; R replay/audit checks | User/operation cancellation before/during work | Cancel long extraction | Fundamental requested lifecycle | low | Preserve cancellation category and clean temporary state. |
| R085 | Structural validation or JSON encoding fails | R:3261/3269; C:346; J:315 | Invalid record invariant/serialization exception | Extraction bug/malformed normalized graph | Fundamental; cannot run invalid record | high | Fix producer invariant, preserve precise validation category. |
| R086 | Snapshot directory/temp/write/commit failure | R atomic writer:2837-2888/3281 | Permissions, symlink/non-directory, unsafe path, unreadable disk/write/flush/rename | Disk/full/read-only/generated folder | Fundamental I/O/safety | medium | Preserve atomic publication/containment; report exact stage. |
| R087 | Deterministic snapshot name already exists | R:2882 | Same trace-token/invocation file present | Re-click Create Snapshot | Reasonable preservation policy; weak workflow | low | Explicit replace/versioned batch policy; keep backups/user work. |
| R088 | No observed selected invocation | R final status:3290 | No discovered entry under current observation/limit/trace | Wrong recording, omitted entry event | Fundamental absent evidence; observation bugs separate | medium | Distinguish real no execution from preflight/coverage failure. |

### 23.5 Core record and SDK execution gates

These rules reject malformed/unrunnable records or mismatching edited implementations. Most are desirable; they do not compensate for missing dependencies/outputs. The core validator is structural, and the SDK has additional bounded execution checks.

| ID | Rejection | File/function | Trigger | Common real-world example | Necessary? | Severity | Recommended fix |
|---|---|---|---|---|---|---|---|
| R089 | Incompatible/missing schema and header identity | C:349-369; S:506-532 | Major !=1, missing trace/target/ABI/fingerprint/thread; runner module/RVA/fingerprint mismatch | Stale/mixed generated artifacts | Fundamental compatibility | high | Keep checks; explicit minor/capability negotiation. |
| R090 | Unsupported pointer width/order/ABI | C:359; S header | Core width not 32/64; runner not little-endian x64 Windows | Different target architecture | Reasonable temporary adapter gap | high | Architecture adapters; do not infer support from schema alone. |
| R091 | Invalid completion/hermetic diagnostics | C:373-386/450-458; S:511-514 | Reversed interval, exception missing type, unsupported termination, inconsistent hermeticity, any diagnostic/non-normal runner completion | Exception/non-return/malformed record | Fundamental under current runner contract | high | Explicit completion adapters and diagnostics. |
| R092 | Invalid object identity/size/alignment/budget | C:394; S:565-590 | Zero/duplicate IDs/extents, non-power-of-two alignment, arena >256 MiB | Malformed/large snapshot | Fundamental bounds; budget temporary | high | Preserve validation; sparse configurable budgets. |
| R093 | Invalid path index/stride/range/root | C:399/468-524; S:741/840/888 | Zero stride, overflow, empty bytes, missing global/TLS key, nonpointer/missing target/call root, path escapes arena | Malformed generated range | Fundamental portable safety | high | Keep bounds and valid-root checks; extend supported root kinds deliberately. |
| R094 | Invalid object-pointer/scalar/null payload | C:525-551; S value decoding | Missing type/ID, offset beyond object, conflicting bytes/object, empty scalar or null payload bytes | Corrupt snapshot | Fundamental structural safety | high | Reject before allocation/dispatch. |
| R095 | Invalid pointer/executable slot relocation | C:418-444; S:449/903 | Source/target missing/out of bounds, duplicate/conflicting slot or empty executable identity | Corrupt graph/vtable record | Fundamental relocation safety | high | Preserve normalized identity/slot validation; version temporal updates. |
| R096 | Duplicate/unordered/incomplete mock metadata | C:446-465; S dispatch | Invalid callee/ordinal/order or unsupported completion/result | Corrupt/partial boundary list | Fundamental boundary contract | high | Dynamic ordinal identity and checked results. |
| R097 | Source/adapter type cannot be materialized | S `FunctionTraits`:101, argument:651-677, invocation:686; X:255 | Unsupported function-pointer/reference/aggregate type or size/kind/argument mismatch | Reference return, callable/member/aggregate adapter | Reasonable temporary adapter gap | high | Typed adapters driven by canonical lowered ABI. |
| R098 | Unsafe/unavailable JSON file or empty directory | S `open`/`run_all_snapshots`:1087 | Symlink/nonregular/unreadable/invalid JSON; directory empty or enumeration error | Missing snapshots, wrong filesystem artifact | Fundamental input/safety | medium | Preserve checks and actionable diagnostics. |
| R099 | Extra/missing/wrong callee/order | S:177/218/984 | Unexpected reference/trampoline target, too many/few calls | Edited wrong helper or callback | Fundamental behavioral mismatch | high | Keep checks; P5 confirms target identity failure. |
| R100 | Nonempty verified actual argument mismatch | S:922-949 | Count, scalar bytes, pointer ID/offset/null differs | Edited wrong direct argument | Fundamental behavioral mismatch | high | Keep and extend to explicit consumed dependencies/meaningful indirect positions. |
| R101 | Mock result cannot match requested return type | S `decode_mock_result`:959 onward; X result unboxing | Missing/nonvoid/void conflict, unsupported pointer/scalar conversion/width | Bad recovered callee result | Fundamental ABI consistency; adapter gaps separate | high | Canonical return class/adapter; fail before native continuation where possible. |
| R102 | Edited scalar/pointer return differs | S `compare_return`:999 | Kind, width, bytes, null or object ID/offset mismatch | Wrong arithmetic/returned object | Fundamental oracle mismatch | high | Preserve checks; P3 confirms. |
| R103 | Selected normalized output differs | S `compare_memory_values`:1041 | Expected byte path mismatch | Wrong target global/field write | Fundamental oracle mismatch | high | Preserve checks and complete output/edge coverage; P4 confirms. |
| R104 | Reference conversion/original-call/context escape | X scoped context; SDK reference modules; routing tests | Native conversion, original trampoline, unbound worker while isolation active | Edited bypass of mocks | Fundamental isolation contract | high | Preserve fail-closed routing and dependency context. |

**Not a rejection, and therefore especially important:** unknown target-owned PCs can currently be skipped; unused incoming pointee state, disabled indirect arguments, extra edited writes and omitted output-only effects can be **accepted**. These must not be mistaken for successfully handled cases merely because they are absent from this rejection table.

## 24. Overengineering / Simplification Opportunities

The largest avoidable complexity is the coexistence of `ScalarAbiPlan` static memory ranges, whole-body opaque address facts, separate dynamic symbolic replay, entry graph reconstruction, callsite-specific effect inference, post-hoc rebinding and concrete route auditing. Much of it compensates for proving a path that TTD already recorded.

| Current machinery | Simplification enabled by dynamic evidence |
|---|---|
| Whole-body opcode/callee gate | Fetch semantics and validate actual effects at executed PC/transfer. |
| Broad indirect candidate enumeration + candidate memory-origin validation | Resolve one concrete destination; normalize its ABI/dependencies. |
| Highest-address direct/indirect tail recognizers | Common external transfer with frame delegation/completion mechanics. |
| Scalar-only/static/dynamic-memory extraction modes | One event-driven target state model; optional fast paths preserve the same contract. |
| Fixed entry pointer paths plus output/pointer mutation vetoes | Allocation identity and versioned pointer edges discovered from observed memory values. |
| Latest-call/read-based effect inference | Boundary consumed-read and escaping-write sets with explicit provenance. |
| Static plan index as temporal ownership | Dynamic boundary ordinal/version identity. |
| Per-view historical cursor position flags | One explicit cursor-position owner/cache with scoped historical reads. |

Keep ABI decoding, stable module/object identity, executable relocation/trampolines, portability/bounds validation, dependency checks, concurrency checks, output comparison and context escape protection. They solve real isolation contracts. The simpler target is fewer competing representations, not fewer correctness checks.

## 25. Prioritized Findings

All findings were **unresolved at the initial review**; that review authorized inspection only. The checkboxes below show the current implementation status, and the Implementation Follow-up records the later fixes.

### Critical

- [ ] **C01 — Mock effects can erase incorrect caller behavior, and consumed incoming memory is never verified.**
  - **Evidence/source:** P:`analyze_pointer_memory_accesses` L1069-1080; C:`SnapshotMockCall` L250; S:`invoke_function` L177-194 and `verify_call_arguments` L922. Demonstrated P7/P8 on real C80.
  - **Expected/actual:** Wrong caller store or wrong callee-consumed ID must fail; both compiled tests pass after unconditional recorded effect/result injection.
  - **Impact/reproduction:** Replace health calculation with 999; separately set ID to 999 around C60, restoring it afterward. Recorded return remains 128. With the real callee/state these are incorrect executions.
  - **Root cause:** Caller rereads are treated as callee effects, regardless of producer; mocks have no consumed-byte dependencies.
  - **Recommended fix:** Capture boundary reads before callee-owned definitions, validate incoming normalized bytes/edges before dispatch, and inject only actual relevant effects. Keep caller-owned definitions as caller responsibility.
  - **Regression risks/validation:** Consecutive/repeated calls, aliases, partial writes and output-only effects; add positive/negative production regressions for P7/P8 before loosening extraction gates.

### High

- [x] **H01 — Final observable state is incomplete, including pointer topology and output-only callee writes.**
  - **Source:** P:L1140/L1513; R:`complete_invocation` L1262-1424; S:`finish_and_compare` L984-991. C80/12B0 records omit escaping callee globals; P2 clears the object's vptr and passes.
  - **Expected/actual:** Published object edges and relevant callee outputs must match; only selected target STORE ranges/return are compared.
  - **Impact:** Wrong edited memory mutations can pass; successful snapshots are not complete isolated behavioral oracles.
  - **Fix:** Visibility/lifetime-driven final byte and normalized edge contracts, including preserved captured external state and output-only boundary effects.
  - **Risk/validation:** Avoid serializing private stack/unobserved object padding; test pointer changes, preserved input writes, callee-only globals and published fresh objects.

- [x] **H02 — Indirect ABI values are unchecked, and empty direct argument vectors bypass checks.**
  - **Source:** P:L2768; S:`invoke_trampoline` L222, `verify_call_arguments` L927; `resolve_path` fallback L784. Demonstrated P1.
  - **Expected/actual:** Null/wrong object and wrong consumed integer at a known target must fail; recorded effects/result are returned regardless.
  - **Root cause:** Unprototyped source compatibility disables an entire boundary's argument checks rather than tracking which positions/dependencies are meaningful.
  - **Fix:** Per-position ABI observability and explicit consumed-dependency verification; retain original source syntax and trampolines. Preserve intentional zero-argument decompiler compatibility only under a documented checked dependency contract.
  - **Validation/risk:** Known/unknown prototypes, implicit receiver, mixed FP/stack positions, empty/extra arguments and aliases. Do not compare arbitrary stale unused registers as if they were genuine arguments.

- [x] **H03 — Whole-body and unused-candidate proofs still veto valid recorded paths.**
  - **Source:** P:`validate_scalar_abi` L2571-2605/L2663/L2839; dynamic `analyze_pointer_memory_accesses` L688-751; B:L522-591.
  - **Expected/actual:** Cold unsupported instructions and unselected callees should not matter; preflight/candidate validation can reject them.
  - **Impact:** Common switch/cold helper/SIMD/DIV/indirect dispatch shapes remain non-universal. Focused callback test also rejects an actual supported-looking indexed shape at `0x14000129C`.
  - **Fix:** Executed-PC semantics cache and actual-transfer ABI selection; remove whole-body semantic vetoes after equivalent dynamic safety checks exist.
  - **Risk/validation:** Unknown executed code must reject/decode rather than disappear; add cold-block and incompatible-unselected-candidate traces with positive concrete paths.

- [x] **H04 — The object graph is still entry-rooted and effectively immutable.**
  - **Source:** P:L1013/L1016/L1032/L1035/L1463; M:`make_invocation_snapshot` L720, entry graph L1055; R:L1157; direct-return provenance P:L874-899.
  - **Expected/actual:** Linked traversal, dynamic pointer arrays, fresh publication and local objects crossing a call boundary should grow/change normalized state; ordinary cases reject or lack portable edge outputs.
  - **Root cause:** Fixed symbolic paths and entry reconstruction own object discovery; observed addresses are only checked against them.
  - **Fix:** Dynamic allocation intervals, edge versions, temporary local objects at boundaries, and normalized pointer-producing results/stores.
  - **Validation/risk:** Alias/interior/overlap order, allocation reuse, cycles, graph growth, returned nested pointers and ASLR executable/data pointer values.

- [x] **H05 — Unknown executed instructions are silently omitted.**
  - **Source:** R:`dynamic_instruction_callback` L2583-2586; watchpoint envelope L3050; completion check L1007 only inspects recorded PCs.
  - **Expected/actual:** Decode current bytes or mark the invocation incomplete; missing map entries simply continue.
  - **Impact:** Incomplete memory/control observations can still reach normalization. This is source-proven; a resulting false pass was not newly reproduced.
  - **Fix:** On-demand Sleigh decode keyed by current code identity/version, with explicit unsupported/incomplete fallback and coverage accounting.
  - **Validation/risk:** Noncontiguous/cold omitted blocks, thunks, code changes and unexpected exits; distinguish opaque callee PCs from target-owned PCs.

- [x] **H06 — Concrete p-code is not a complete instruction-local execution model.**
  - **Source:** I:L73/L254/L263/L277/L313/L322; evaluator L113/L176; P whitelist L1572. Original Ghidra comparison in section 16.
  - **Expected/actual:** Internal branches, overlapping storage and STORE/LOAD sequencing should match p-code; current flat/exact-key/pre-memory evaluation can differ.
  - **Impact:** Addresses/values/observations can be wrong or ordinary instructions rejected. Missing FP/carry/div/userop/wide behavior further limits ordinary optimized code.
  - **Fix:** Correct internal p-code PC, byte-addressed state/overlay and explicit supported effect semantics; use TTD to avoid unnecessary cross-instruction arithmetic emulation.
  - **Validation/risk:** Differential original-semantics probes, REP/userops, flags, partial writes, byte order and wide registers. No accepted unknown memory/control effects.

- [x] **H07 — Ordinary cross-module calls and general tail transfers are outside the boundary model.**
  - **Source:** P:L2663/L2686-2710/L2790-2833; R:`resolve_targets` L2800, unprototyped fallback L1739 and unsupported transfer L2031.
  - **Expected/actual:** Simple DLL scalar/memory calls and delegated completion should be normalized dynamically; same-image/static tail shape rules reject them.
  - **Impact:** Normal optimized application/game code is blocked by compiler layout and module boundaries.
  - **Fix:** One concrete external transfer record with module identity/ABI/dependencies and dynamic frame delegation. Add resource adapters separately where needed.
  - **Validation/risk:** Conditional tails, new/transformed/stack arguments, virtual tails, imports/thunks and external output buffers; selected-target batch semantics must remain invariant.

### Medium

- [ ] **M01 — Historical memory views cache a position they do not own.**
  - **Source:** M:`SnapshotCallbackMemoryView::query_buffer` L625; R:L1092/L1136/L1157.
  - **Expected/actual:** Reusing an entry view must query entry state; another view can seek the shared cursor after its first read.
  - **Impact:** Wrong historical edge/input/effect validation or over-rejection. Source-proven ownership violation; not newly demonstrated with a distinct trace.
  - **Fix/validation:** Central position ownership or scoped independent views; alternate entry/two-call/exit reads with changing pointer bytes and assert exact queried positions.

- [ ] **M02 — ABI normalization/adapters do not cover common C++ value forms.**
  - **Source:** ABI:`normalize_windows_x64_implicit_this` L60; P:L2400/L2518; S:`FunctionTraits` L101, function-pointer argument assertion L662 and FP fingerprint routing L242/L364.
  - **Expected/actual:** Receiver/sret/aggregate/class metadata should be canonical; current support is scalar/resolved-pointer Windows x64 with heuristic receiver/FP handling.
  - **Impact:** Normal math structs, reference returns, variadics and member composites reject or risk wrong adapter class.
  - **Fix/validation:** Explicit normalized ABI roles/classes independent of type-name strings; aggregate/sret adapters, member+stack+alias end-to-end cases. Do not infer aggregate layout solely from byte count.

- [ ] **M03 — Concurrency ranges and retention limits are coarse and can scale poorly.**
  - **Source:** R:L1432-1454/L1657/L3050/L3175; P per-byte maps and 64 KiB bounds; S:L409 one page per trampoline.
  - **Expected/actual:** Check relevant live consumed/output ranges; currently whole-object extents over full invocation windows reject unrelated writes and retain broad history.
  - **Fix/validation:** Sparse ranges/version lifetimes, interval-indexed audit, bounded streaming, compact trampoline allocation; benchmark long loops/many invocations without weakening hermeticity.

- [ ] **M04 — Snapshot regression suite has stale fixture assumptions and shared-state/order sensitivity.**
  - **Source:** T:L1435/L1545/L1650/L1718/L2115; shared service/project in `backend_service_integration_tests.cppm` L563/L662.
  - **Evidence:** Eleven-case run: 5 pass/6 fail. Additional-example case fails in the group and passes alone. The broader RPC suite repeats those six failures and finishes 102/110, with two additional environment/trace-contract failures and a cleanup error. PE fixture copies are identical.
  - **Impact:** Green targeted tests do not establish a green production snapshot suite; failures mix logic, fixture naming/layout and state contamination.
  - **Fix/validation:** Stable export/function-shape lookup where possible; explicit fixture-version contracts; isolate/reset prototype/analysis mutations; run cases individually, grouped and shuffled. Exact contaminating predecessor is not established here.

### Low

- [ ] **L01 — Trace identity and regeneration diagnostics are operationally weaker than record identity suggests.**
  - **Source:** M:`trace_identity` L60 hashes normalized path, R atomic publication L2860/L3281 and status selection L3290.
  - **Evidence:** Regenerating the same invocation fails on existing deterministic name; the first review RPC attempt returned I/O failure. Relocating a trace changes its token; replacing bytes at the same path need not.
  - **Impact:** Stale/colliding artifacts and confusing retry workflows; not itself a demonstrated semantic false pass because function/header checks still apply.
  - **Fix/validation:** Stable trace/build content identity or provider identity, explicit replace/versioned batch policy and actionable diagnostics that distinguish no execution, unsupported extraction and existing-file failure. Preserve safe atomic publication and user work.

No additional critical/high/medium/low findings are claimed beyond the IDs above. Trampoline unwind/CFG/CET behavior and process fault containment remain residual risks, described below, rather than silently escalated without validation.

## 26. Recommended Next Architecture

```mermaid
flowchart LR
  Event[TTD executed event] --> Decode[Cached / on-demand Sleigh semantics]
  Decode --> State[InvocationState]
  State --> Frame[Dynamic frame identity]
  State --> Graph[Allocation identities + edge versions]
  State --> Bytes[Sparse byte versions + provenance]
  State --> Calls[Unified external boundaries]
  Calls --> Dependencies[Consumed incoming bytes / ABI values]
  Calls --> Effects[Escaping byte / pointer / lifetime effects]
  State --> Final[Normalize inputs, boundaries, final outputs]
  Final --> Runner[SDK: validate dependencies, apply effects, compare outputs]
```

The desired `InvocationState` should own:

- A dynamic frame ID, thread, actual stack boundary/delegation and return/completion identity.
- One canonical ABI signature/root model, including receiver/sret and actual transfer values.
- An allocation interval index mapping concrete addresses to object IDs/interior offsets, with temporary stack and fresh object lifetimes.
- Sparse byte versions and normalized pointer/executable edge versions.
- Executed instruction/effect coverage accounting; unknown target-owned effects cannot disappear.
- Ordered external boundaries identified by actual destination module/RVA, dynamic ordinal and frame relationship, with consumed incoming dependencies, results and escaping effects.

For each executed target instruction: fetch/decode semantics, evaluate instruction-local memory/control effects against current TTD state, classify object identity, update byte/edge provenance. Cross-instruction machine arithmetic can use fresh TTD register state; this reduces emulator scope while retaining trustworthy effective-address/effect semantics.

For a callee: capture destination/ABI state, identify the relevant incoming reads and effects while treating its internal logic as opaque **to the edited target**, correlate actual completion, normalize result/effects and dependencies. Callee instrumentation is needed to discover dependencies and output-only writes; it does not mean reimplementing or executing that callee in the isolated test. Recursion and tail calls use the same frame/boundary concepts.

At target exit: select externally visible live bytes and pointer identities, propagate relevant callee-only state, exclude private dead stack, normalize allocations/edges, check relevant interference and emit JSON. The SDK validates boundary dependencies **before** injecting effects and compares complete declared external results afterward.

What currently prevents this model: plans rather than observations own graph discovery; ABI/results are partly inferred from static numeric-PC scans; byte state lacks versioned boundary dependencies; selected output policy excludes opaque-callee writes; tail/module cases use separate static recognizers; and decoder/interpreter coverage is incomplete.

## 27. Concrete Next Implementation Plan

This is a proposed follow-up backlog, **not implementation authorization for this review**.

1. **Freeze the demonstrated correctness regressions first.** Add real generated-project negative tests for P1/P2/P7/P8 and output-only callee/global effects. They must initially expose current failures; fix suite state/fixture identification so grouped runs are meaningful.
2. **Introduce a dependency/effect schema revision.** Add boundary consumed byte/edge dependencies, explicit ABI observability/classes, actual byte/edge effects and final visibility/preservation contracts. Keep schema compatibility explicit; do not interpret old sparse records as complete new contracts.
3. **Make dispatcher validation sound.** Check normalized consumed state and meaningful ABI positions before effects; remove broad empty-vector/indirect bypass under the new contract. Separate caller-produced bytes from real callee writes. Retain trampolines/original indirect syntax.
4. **Introduce dynamic byte/edge/allocation state behind the existing extraction interface.** Move one case at a time from root plans to actual address events; handle aliases/interiors, temporary local boundary objects and fresh returned nodes. Use per-occurrence IDs instead of static plan indexes.
5. **Unify external transfers.** Direct/indirect/virtual/import/tail transfers share actual destination/ABI/dependency/effect capture; only frame mechanics differ. Remove highest-address/candidate-only rules after replacement tests pass.
6. **Move all target effects to executed-PC processing.** Add on-demand decode or explicit incomplete failure, remove cold code/candidate vetoes, and make switches/loops ordinary path events. Cache semantics; retain bounded safety limits with precise diagnostics.
7. **Correct and extend the instruction-local interpreter.** Internal control flow, overlapping storage, ordered memory overlay, defined shifts, required integer/FP/wide/userop effects. Differential tests against original semantics and real compiler output.
8. **Expand canonical ABI/environment adapters.** Member+stack/mixed slots, sret/aggregates/reference forms, external module metadata, TLS and supported resource/lifetime cases. Explicitly unsupported kernel/I/O/exception cases remain fail-closed.
9. **Refine hermeticity and performance.** Relevant byte lifetimes/interval audit, streaming/caps, cursor ownership, candidate removal, indexed graph lookup and compact trampoline cache.
10. **Validate combinations and production rollout.** Required composites in section 21, grouped/shuffled RPC suites, real-ready RPC-generated builds, wrong-edit negatives, and a varied optimized C++ corpus. Report actual support categories rather than an invented coverage percentage.

Acceptance gate for removing an old rejection: the dynamic replacement must provide the same portability/identity/bounds protection **and** the newly required dependency/output contract. A snapshot-creation success alone is not completion.

## 28. Final Verdict

### A. Can the current system correctly snapshot almost any ordinary invocation from TTD?

**No.** It supports a useful but constrained subset of returning Windows x64 functions and selected composite examples. A random optimized C++ game/application function commonly contains unsupported switches, vector/aggregate ABI, external calls, mutable pointer graphs, local boundary objects, allocation/lifetime behavior or ordinary instruction semantics. Some accepted snapshots also fail to detect incorrect edited behavior.

### B. Top architectural blockers

1. Missing callee-consumed dependencies and incorrect attribution/injection of caller-written bytes.
2. Incomplete externally visible outputs/pointer topology, especially output-only callee writes.
3. Static whole-body/candidate/tail gates still control concrete invocation acceptance.
4. Entry-rooted immutable graph and non-versioned temporal byte ownership.
5. Incomplete executed-PC coverage, instruction-local semantics, canonical ABI and cross-module environment modeling.

### C. What categories dominate remaining failures?

**All four requested categories are present.** Unnecessary static-proof restrictions are a major removable source of rejections. Object/environment modeling and boundary soundness are the largest correctness gaps. Instruction semantics and ABI adapters are real coverage gaps that cannot be bypassed safely. Removing static checks alone will not make the system correct or universal.

### D. Can incorrect edited implementations pass?

**Yes, demonstrated through the real generated test pipeline:** wrong caller-owned field write, wrong callee-consumed pointee state restored after the call, wrong consumed indirect arguments, and an extra published pointer-edge mutation. Recorded return/global/known indirect target mismatches are caught where the model includes them.

### E. Largest coverage gain with least additional complexity

Replace competing static memory/call proofs with one actual-event state model: normalized allocation/edge identities, versioned bytes and one external boundary abstraction. Capture consumed dependencies and escaping effects, process only executed semantics, and resolve only the actual callee. This both removes fragile shape-specific machinery and supplies the missing correctness contract. Keep the existing stable identities, relocation/trampoline dispatcher, safety checks and output comparison as foundations.

**Initial review limits and residual risks:** at the time of the review, no fixes, checked-in test edits, new worktrees or UI E2E runs had been made. No large optimized game corpus, external-resource trace, aggregate ABI trace, mutable-graph trace, unknown-PC trace or recursive-memory trace was recorded during that review. Native trampoline exception-unwind metadata, CFG/CET compatibility, AVX ABI, process crash containment and allocation reuse still need dedicated validation. The later H01–H07 implementation adds focused mutable-graph, unknown-PC, API and nested-control-flow cases, but does not resolve those residual risks or C01.

## Implementation Follow-up — 2026-10-09

The main checkout now addresses H01–H07; C01 remains intentionally unchecked and unchanged. The original review scope and evidence above are preserved. The fixes add bounded support with explicit fail-closed behavior, so completion of these findings does not mean arbitrary ABI, instruction, allocation, or DLL support.

- **H01:** [`function_test_snapshot.cppm`](../../../../../core/domain/function_test_snapshot.cppm), [`trace_test_snapshot_replay.cppm`](../trace_test_snapshot_replay.cppm), and [`snapshot_test_runtime.cppm`](../../../../../sdk/patch/snapshot_test_runtime.cppm) carry preserved captured input bytes, output-only modeled callee writes, and final normalized pointer edges into the post-run oracle. Regression coverage checks unchanged inputs, pointer retargeting, callee-global writes, and the final edge between two fresh `LocalAlloc` objects.
- **H02:** Snapshot schema 1.3 records one verification result per callee ABI position. Core validation and the SDK reject disabled or incomplete argument checks, and SDK regressions cover wrong arity, scalar values, pointer identities, and unverified positions.
- **H03:** Whole-body tail and call candidates no longer reject a concrete path merely because a cold candidate is malformed or unresolved. The observed transfer selects the boundary ABI; selected unsupported semantics still fail closed. Extraction tests include later-addressed and unresolved cold tail candidates.
- **H04:** Dynamic bounded `LocalAlloc` results become distinct object identities. Proven pointer stores extend their graph edges, subsequent loads recover the stored object origin, and final output edges/bytes are compared. RPC coverage traverses the newly written `root->next` edge. Unrooted general allocations, ordinary stack locals crossing mock boundaries, and dynamic indexes beneath nested pointer fields remain unsupported.
- **H05:** An executed target-owned PC absent from the analyzed instruction map marks extraction unsupported with a diagnostic; it is no longer silently skipped. Opaque nested-callee execution remains distinct from target-owned PCs. The coverage helper has positive and negative tests.
- **H06:** The concrete interpreter's instruction-local p-code path uses ordered byte-addressed storage overlays and internal branch execution, while replay supplies the observed machine state. Unsupported executed operations reject the invocation. Owning extraction/interpreter tests cover partial-register aliases, overlapping accesses, branches, and ordered stores/loads.
- **H07:** Direct and indirect terminal transfers are planned at each actual decoded boundary, and TTD-observed register/stack arguments identify the selected callee. Kernel32/KernelBase adapters cover scalar APIs, `GetSystemTimeAsFileTime`, and bounded `LocalAlloc`; unallowlisted external APIs, arbitrary resource effects, and unsupported aggregate ABIs remain fail-closed.

Validation completed on 2026-10-09 in the main checkout: the filtered `SnapshotCreationCapturesAdditionalAnalyzerFunctionExamples` RPC test passed; `build.bat all --test` passed all 59 CTest targets. The full-suite log is [`final-backend-all-tests-after-h01-h07.log`](../../../../../build/final-backend-all-tests-after-h01-h07.log), and the task execution report is [`2026-10-08_21-11-26_merge-conflict-backend-tests.md`](../../../../../tasks/2026-10-08_21-11-26_merge-conflict-backend-tests.md).
