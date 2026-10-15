# ReCode: Type-Independent Isolated SSA/CFG with a Global Interprocedural Data-Flow View

**Status:** Implementation design / algorithm specification  
**Target:** New C++23 backend service for interprocedural program analysis  
**Primary input:** Machine-code-derived Sleigh Low P-code and instruction metadata  
**Primary output:** Stable function-local SSA/DFG + CFG, lazy interprocedural links and resolvers, contextual guards, and evidence suitable for structural/type recovery  
**Important:** This is a **proposed ReCode design**, not a description of functionality already implemented by Ghidra.

---

## 0. Executive decision

Build **one globally queryable logical DFG**, while storing and analyzing **independent, sparse, type-independent function graphs**.

The global DFG must be a **virtual, context-sensitive graph view**, not a physical union of all functions' nodes and not a collection of copied interprocedural SSA graphs. Its edges across functions are resolved through **stable boundary descriptors**, **call-target relations**, **on-demand reaching definitions**, and **function summaries**.

The central requirement is:

> **Do not create every possible ABI input as a persistent `Entry` node.** Create actual local entry values only when the function's own operations really consume them. Represent potential transit values *implicitly*, and expose a fast `resolveValueAt(callSite, location)` operation for when a downstream callee or global query needs them.

The global system must support:

1. A caller, a callee, both, or neither being known when a graph is built.
2. Direct calls, indirect calls, multiple candidate callees, later target discovery, changes in target sets, and unresolved calls.
3. Transitive forwarding (`A → B → C`): `A` supplies a value that `B` passes unchanged, modifies, forwards via memory, or conditionally forwards to `C`.
4. Actual local reads, conditional *may* reads, must reads, and **unknown** effects, without misrepresenting unobserved inputs as unused.
5. Register pieces, stack slots, memory aliasing, memory side effects, and unknown calling conventions.
6. Explicit CFG block ownership, edge-accurate PHIs, dominance/post-dominance, control dependencies, and lazily resolved guards.
7. Context-specific discriminator evidence: the **same callee** may operate on `vehicle` objects when reached through one caller and `ped` objects through another.
8. Fast forward and backward global traversals without duplicating function graphs or enumerating the Cartesian product of all contexts.
9. Stable local machine semantics, independent of user-supplied C/C++ types, high variables, prototype inference, recovered inheritance, and call-target discovery.
10. Safe degradation: imprecision may yield additional *possible* dependencies; it must not silently delete genuine dependencies.

### Non-goals

- Do not generate user-readable C++ here; existing Ghidra-based decompilation can remain a separate consumer.
- Do not reconstruct formal parameter lists before data-flow analysis.
- Do not merge `Funcdata` objects into one native SSA graph.
- Do not materialize all possible stack offsets or all possible heaps as per-byte SSA variables.
- Do not assume a field guarded by `type == 1` proves C++ inheritance; generate evidence/interpretations, not premature declarations.
- Do not promise exact alias resolution, complete indirect-call target recovery, or decidable path feasibility.

---

## 1. Starting point: what the attached Ghidra implementation actually does

The attached **“How the Decompiler Builds High P-Code, SSA, and CFG”** describes the port in `services/decompiler/src` and is the implementation baseline for this proposal.

| Ghidra component | Observed behavior in supplied guide | ReCode decision |
|---|---|---|
| `PcodeProvider`, `ProviderTranslate` | Per-instruction decoded P-code is emitted into native operations. | Reuse or adapt this decoding boundary, with a single canonical instruction snapshot. |
| `Funcdata::followFlow`, `FlowInfo` | Discover reachable P-code and basic-block CFG; support direct branches and recovered indirect branches. | Reuse flow construction in a separate, type-independent analysis mode. |
| `BlockBasic`, `BlockGraph` | Basic blocks, ordered/possibly parallel edges, dominators and loop information. | Keep exact CFG edge identities and operation-to-block membership. |
| `PcodeOp`, `Varnode`, `VarnodeBank` | Bipartite DFG with ordered uses, SSA definitions, storage/address spaces. | Reuse as an **in-memory builder substrate**, export into independent immutable portable graphs. |
| `Heritage` / `ActionHeritage` | Storage-range SSA, iterated dominance-frontier `MULTIEQUAL`, renaming and entry-input creation. | Reuse core algorithms, after isolating all prototype-dependent call and storage policies. |
| `Heritage::guardCalls` / `FuncCallSpecs` | Call prototypes/effect summaries can influence `INDIRECT`, reads, writes, and renaming. | **Replace for this service** with a prototype-independent abstract call-effect boundary. |
| `Heritage::guardStores`, `guardLoads` | Approximate selected memory aliases, notably address-tied and stack-related accesses. | Retain useful machinery, but add an explicit memory-dependence layer with an unknown-memory fallback. |
| Universal `Action` pipeline | Mixes SSA with type inference, call prototype recovery, rewrites, dead-code removal, high-variable merging and CFG restructuring. | **Do not run universal actions** and call the result type-independent. Construct a dedicated controlled action profile or builder. |
| `HighVariable`, `Symbol`, `SymbolEntry` | Source-level naming/type/mapping assumptions over SSA values. | Explicitly exclude from canonical graph semantics. |
| `PcodeOp` provenance / `HighControlFlow*` | Portable snapshots of native graph, though native create indexes, times and block IDs are per-`Funcdata`/snapshot. | Define independent stable IDs and operation-origin mappings, not persisted native IDs/pointers. |

Key attachment-specific invariants to preserve:

- Low P-code, pre-action raw native P-code, Heritage SSA, and post-action High P-code **are different stages**.
- The native DFG is **bipartite**: `Varnode → PcodeOp → Varnode`.
- `MULTIEQUAL` (PHI) operand positions correspond to **incoming CFG edge slots**, **not merely predecessor block IDs**; parallel edges must be retained.
- `INDIRECT` represents an effect of another operation, not an ordinary arithmetic transformation; resolve `iop` pointers to stable op IDs while native `Funcdata` is alive.
- Ghidra's legacy “guard” functions involved in Heritage are **storage/alias guards**, not the **logical path guards** defined later in this document. Use distinct types and names to prevent confusion.
- `RETURN` and `CALL` may acquire prototype-driven operands in the normal decompiler pipeline. Do **not** interpret those inserted operands as machine-grounded raw P-code arguments.
- The attached code's x86 CALL translation can omit a synthetic return-PC `STORE` in one specific case. The new service must still model the architectural call/return stack transition for stack-address resolution (Section 7); the omitted raw store must not silently eliminate that accounting.

**Concrete source starting points (relative to `services/decompiler`):**

- `src/decompiler_impl.cppm`: provider validation, `ProviderTranslate`, flow invocation, provenance capture.
- `src/interface_runtime.cppm`: `FlowInfo`, `Funcdata`, `Heritage`, `Heritage::heritage`, `guardCalls`, `renameRecurse`, CFG and dominance.
- `src/interface_actions.cppm`: `ActionHeritage`, action pipeline and `universalAction` composition.
- `src/interface_dataflow.cppm`: operations, varnodes, banks, CFG-related flags.
- `src/interface_prototypes.cppm`: `FuncCallSpecs` and prototype-dependent processing to audit and decouple.

**Important feasibility gate:** The supplied attachment establishes **where to investigate**, not that `ActionHeritage` can safely be run unchanged by simply skipping type inference. A native integration spike must prove that a new call policy and dedicated SSA action schedule preserve the invariants before committing to reuse. If not, reuse the *Heritage algorithms* behind a custom builder rather than depending on the full decompiler action framework.

---

## 2. Formal model: an isolated local graph plus virtual global links

Let a function have local representation:

\[
F = (O_F, V_F, E_F^{data}, B_F, E_F^{cfg}, M_F, I_F)
\]

- `O_F`: machine-derived P-code operations plus analysis-only `PHI`/effect operations.
- `V_F`: SSA value versions, constants, locally used entry values and analysis-only values.
- `E_F^data`: internal use/definition edges (also tagged by kind and operand ordinal).
- `B_F`: basic blocks with ordered operation membership.
- `E_F^cfg`: individually identified CFG edges, including parallel edges and polarity.
- `M_F`: memory-access information and index into may-clobber/alias relations.
- `I_F`: function-local indexes for reaching definitions, control predicates and selected accesses.

A project-wide **virtual global graph** is:

\[
G^* = \bigcup_F F\; \oplus\; L_{calls}\; \oplus\; L_{resolvers}\; \oplus\; L_{contexts}
\]

The symbol `⊕` means **query-time logical composition**, **not physical node/graph merging**.

- `L_calls` relates a call-site ID to zero or more candidate target function IDs (with evidence and feasibility status).
- `L_resolvers` answers value/state correspondences between the pre-call caller state, callee entry state, and post-call effects.
- `L_contexts` carries path conditions, call-chain contexts, object identity bindings, and provenance.

**No local graph may require its callers, callees, prototypes or recovered types in order to be constructed.**

### 2.1 Three deliberately separate meanings

A query should never conflate:

1. **Storage/value flow:** “What bit-vector may reach `RCX` at this call?”
2. **Input consumption:** “Does the callee ever consume its incoming `RCX` value?”
3. **Semantic dependence:** “Does a particular result/field access depend on that input, and through what kind of dependence?”

Example: `RCX` may be read for a branch condition but not contribute to the arithmetic result. This is a **control** dependency, not necessarily a direct **value** dependency.

### 2.2 Sparse entry-value policy

Materialize `EntryValue(F, Storage)` **only when a real operation in F uses that incoming storage before any reaching write** (including a PHI branch genuinely needed by a local use).

Do not materialize local `EntryValue(RCX)` solely because:

- The ABI lists RCX as an argument-capable register.
- F contains a `CALL` that *might* read RCX.
- A caller has assigned RCX prior to calling F.
- An external analysis wants to inspect transit RCX.

Instead, expose a **symbolic, non-persistent** `ImplicitEntryRef(F, StorageSlice)` returned by the lazy resolver, with a canonical identity usable in caches and comparisons.

This rule applies to stack storage as well: only real local `LOAD`/effective-address operations materialize the consumed entry, while potential forwarded stack/memory values remain available via query-time memory-state resolution.

A real local `LOAD [RCX + 0x30]` reads RCX as a locally used input even if it does not prove RCX is a formal C++ parameter. A `PUSH RBX`/save to the stack is also a real machine read, but may be ABI housekeeping; retain the machine fact and classify it separately as a likely save/restore when proposing function parameters.

---

## 3. IR ownership, stable identities, and node/index schema

Use stable, **versioned**, address-space-aware identifiers; never expose live native `PcodeOp*`/`Varnode*` or Ghidra snapshot-local create indexes as persistent global identities.

```cpp
using FunctionId   = StrongId<struct FunctionTag>;
using GraphVersion  = uint64_t;
using BlockId      = StrongId<struct BlockTag>;
using CfgEdgeId    = StrongId<struct EdgeTag>;
using OpId         = StrongId<struct OpTag>;
using ValueId      = StrongId<struct ValueTag>;
using CallSiteId   = StrongId<struct CallSiteTag>;
using PredicateId  = StrongId<struct PredicateTag>;
using MemoryAccessId = StrongId<struct MemoryTag>;

struct GraphNodeRef {
    FunctionId function;
    GraphVersion version;
    std::variant<OpId, ValueId> local_id;
};

struct StorageSlice {
    AddressSpaceId space;       // register/stack/ram/unique/etc.
    BitOffset bit_offset;       // byte or sub-register piece location
    uint32_t bit_width;
};

struct NativeOrigin {
    AddressSpaceId code_space;
    uint64_t instruction_address;
    uint32_t pcode_ordinal;
    uint32_t synthetic_subordinal;
};
```

Use `NativeOrigin` and graph-revision maps to preserve provenance across builds; it is not automatically a permanent unique identifier if instructions are rediscovered, transformed or analyzed within different function boundaries. Allocate deterministic IDs within each immutable `GraphVersion`, with migration/remapping tables when rebuilding.

Minimal portable records:

```cpp
struct LocalValue {
    ValueId id;
    ValueKind kind;             // Constant, SSA, LocalEntry, Phi,
                                // MemoryResult, CallEffectResult, Unknown
    StorageSlice storage;       // when applicable; not a source type
    std::optional<OpId> defined_by;
    std::vector<UseRef> uses;   // ordered input-slot links
};

struct LocalOperation {
    OpId id;
    PcodeOpcode opcode;
    BlockId parent_block;
    NativeOrigin origin;
    std::vector<ValueId> inputs;
    std::optional<ValueId> output;
    std::optional<MemoryAccessId> memory_access;
};

struct CfgEdge {
    CfgEdgeId id;
    BlockId source;
    uint32_t outgoing_ordinal;
    BlockId destination;
    uint32_t incoming_ordinal;
    EdgePredicate predicate;    // true/false/case/default/unconditional/unknown
    bool is_back_edge;
};
```

The exact C++ definitions are illustrative contracts, not mandatory source code. Preserve processor-specific widths and address spaces; no C++ `DataType` or `HighVariable` should be needed for these structures.

**Call-site records exist even with zero resolved targets and zero inferred arguments.**

```cpp
struct CallBoundary {
    CallSiteId id;
    OpId call_op;
    BlockId block;
    CallKind kind;                 // Direct, Indirect, Tail, Unknown
    ValueExpr target_expression;   // optional constant or SSA target
    MachineStatePoint before_call;
    MachineStatePoint after_call;
    StackFrameTransform frame_transform;
    EffectBarrierId effect_barrier;
};
```

`MachineStatePoint` is an indexed program position, **not** an array of all register/stack values. Resolving one particular storage location is demand-driven.

### 3.1 Indexes that must exist

| Index | Required operation |
|---|---|
| `FunctionId → LocalGraph` | Constant-time local graph lookup. |
| `CallSiteId → CallBoundary` | Direct call boundary lookup even when target unknown. |
| `FunctionId → IncomingCallSiteIds` | Reverse caller discovery without scanning the binary. |
| `CallSiteId → CandidateTargetIds` | Direct or later indirect target lookup. |
| `TargetId → IncomingCallSiteIds` | Quick callee-to-callers contextual analysis. |
| `(FunctionId, ProgramPoint, StorageSlice) → DefinitionResult` | Cached demand-driven reaching-value resolution. |
| `(FunctionId, StorageSlice) → LocalUseRecords` | Enumerate only actual local input reads. |
| `(FunctionId, base-expression, offset-range) → MemoryAccessIds` | Find structural field access evidence. |
| `OpId → BlockId`, `BlockId → CFG edges` | Fast data-to-control navigation. |
| `PredicateAtom → matching guard/evidence records` | Fast discriminator queries. |
| `GraphVersion/TargetSetVersion/SummaryVersion → dependent caches` | Targeted invalidation on late discoveries. |

Prefer compact IDs, contiguous operation/value arrays, adjacency lists, interned expressions, interval indexes for storage ranges, and compressed bitmap sets for large sets of block/op IDs.

---

## 4. Constructing a function-local type-independent SSA/CFG

### 4.1 Pipeline

```text
Instruction provider / Sleigh Low P-code
    │
    ▼
Canonical decode snapshot, exact ranges and instruction origins
    │
    ▼
FlowInfo-compatible reachability + basic CFG (with unknown exits)
    │
    ▼
CALL/CALLIND/RETURN boundary normalization and abstract effect barriers
    │
    ▼
Prototype-independent Heritage SSA (registers / tracked storage slices)
    │
    ├──> Parallel memory-access/effect index
    ├──> PHI by dominance frontiers and exact incoming-edge slots
    └──> Sparse materialized local Entry values
    │
    ▼
Freeze portable local DFG + CFG + provenance + indexes
    │
    ├──> Control dependence / lazy guard infrastructure
    └──> Global call registry (targets optional)
```

### 4.2 Reuse plan for native Ghidra code

**Stage A — decoding and flow**

1. Use the existing `PcodeProvider` → `ProviderTranslate` path where feasible.
2. Maintain exactly one canonical decoded-record snapshot per build, or assert replay equivalence if native flow must re-decode. The supplied guide states the present predecode and `FlowInfo` passes are separate.
3. Use `followFlow`/`FlowInfo::generateBlocks` or their adapted equivalents to build CFG from raw P-code, **not** from the structured source-level `BlockIf`/`BlockSwitch` tree.
4. Keep disjoint function-body ranges, relative in-instruction P-code branch targets, synthetic missing blocks, unresolved `BRANCHIND` targets, nonreturning uncertainty, and error/limit diagnostics.
5. Preserve all distinct CFG edges with the incoming/outgoing ordinal correspondence.
6. Represent unknown successor sets explicitly; never claim complete guards when flow is unresolved.

**Stage B — effects before Heritage**

1. Record every `CALL`, `CALLIND`, return/tailcall transition as a permanent `CallBoundary`.
2. Ignore **inferred** CALL argument lists and RETURN result operands. Use raw operations and machine semantics only.
3. Replace call-specific prototype inference/`FuncCallSpecs`-dependent effects with an **architecture-parameterized conservative barrier**, explained in Section 6.
4. Ensure a call is not silently treated as preserving an input simply because no call argument was materialized.
5. Retain the exact P-code target operand and pointer-address computations for indirect calls.

**Stage C — SSA**

1. Run a dedicated Heritage profile or adapted SSA implementation over real local storage uses and defs.
2. Keep Ghidra's range normalization, PHI placement by iterated dominance frontier and dominator-tree renaming, including special ordering of `INDIRECT` effects.
3. Materialize `EntryValue` only when an actual local operation needs an incoming definition.
4. For a machine register read after a call, allow a **stable symbolic `CallEffectResult`**, whose precise may-clobber semantics may later be refined by global target knowledge. Do not make the underlying local def-use links target-dependent.
5. Restrict or exclude dead-code elimination that would destroy machine-grounded evidence. If lossless lifting is required, retain the original P-code operation/provenance view alongside a separate optimized analysis view.
6. Do not run type inference, source-variable merges, casts, prototype parameter recovery, source structuring, or assumptions that make returned graph shapes dependent on user types.

**Stage D — output**

Freeze a portable, immutable, function-local graph. Changes in callee discovery should **not rebuild it**. Changes to machine bytes, CFG reachability, function bodies, architecture/specification, or the local-SSA algorithm **may** require a new graph version; manage this explicitly rather than promising impossible immutability.

### 4.3 Acceptance tests for Ghidra reuse

Compile exactly the same bytes twice, with deliberately contradictory user typedefs/structs/function prototypes supplied to the normal decompiler providers. The canonical graph must be byte-for-byte logically equivalent (ignoring harmless ID allocation order). Repeat with:

- Every external callee unknown, then known with 0/2/6 parameters.
- No prototype, a wrong prototype, and a correct prototype.
- Direct CALL, CALLIND, different call candidates.
- Different return-type metadata (`void`, integer, FP, struct-return).
- Different symbolic names / recovered high variables.

**If changing any of these changes canonical nodes, SSA uses, CFG edges or local guards, the integration still leaks the regular decompiler pipeline.**

---

## 5. Entry values, local reads, effective reads, and hidden transit

### 5.1 Four distinct queries

For a storage slice `s` of function `F`:

```text
LocalMayReadInput(F, s)
LocalMustReadInput(F, s, ExitPolicy)
EffectiveMayReadInput(F, s, Context/TargetPolicy)
ResolveEntryToCallValue(F, callSite, s)
```

- `LocalMayReadInput`: there is a feasible-or-conservatively-possible local path on which a **real local instruction** consumes the incoming bits of `s` before those bits are overwritten.
- `LocalMustReadInput`: incoming bits are consumed on **all considered paths**, under an explicit exit/termination policy. Do not confuse this with reading *some later definition of the same register*.
- `EffectiveMayReadInput`: a query-time, summary-mediated possibility that the incoming value is ultimately consumed locally **or through one or more calls**. This is **not** a reason to permanently add an entry node.
- `ResolveEntryToCallValue`: a machine-state reaching-definition query, even when no local use or entry node was materialized.

A function may therefore have:

```text
LocalMayReadInput(B, RCX) = false
EffectiveMayReadInput(B, RCX) = possible  // after C is linked
Materialized Entry.RCX in B = absent
```

These are not contradictory.

### 5.2 May/Must/Unknown logic and termination scope

Represent guarantees with more than a single Boolean:

```cpp
enum class ProofState { ProvenNo, May, Must, Unknown };
```

Here `Unknown` means **insufficient knowledge to classify precisely**; for conservative traversal, it behaves as *may be used* until discharged. `ProvenNo` is allowed only if all relevant paths/effects are covered. A computed `Must` requires a sound must-analysis, not merely a dominant syntactic read.

Analysis sketch (per location/bit-range):

- Forward data-flow: track whether each incoming bit can remain live/unoverwritten at each point.
- On a local READ, mark incoming-bit consumption for any live bits.
- On a complete WRITE, kill those bits from the original-input live set; on a partial write, kill only the overwritten bits.
- At CFG joins, use union for *may still be original* and intersection for *must still be original*.
- Compute may-read by existential path reachability to a read of live original bits.
- Compute must-read by a separate all-path analysis under a documented path/termination policy; infinite loops, traps, exceptions, early exits and unresolved edges are important.

This separates `ReadBeforeWrite` from merely seeing a register on both sides of some operation.

**Parameter recovery is a later interpretation:** even definite local machine reads may be prologue spills, register-save conventions, canaries, frame manipulation, or exceptional/unwind machinery; only the machine-level read fact is canonical.

---

## 6. Calls: prototype-independent boundaries and sound symbolic effects

### 6.1 The central constraint

Raw Ghidra `CALL`/`CALLIND` encode a call target, **not a complete list of source-language parameters**. Call data inputs and output operands appended by later Ghidra passes must not become foundational graph edges.

Represent each call as an **opaque state boundary**:

```text
StateBeforeCall = { register file, SP/stack, address-space memory, flags, ... }
CALL(target-expression, StateBeforeCall)
StateAfterCall  = EffectBoundary(CallSiteId, StateBeforeCall)
```

This is a *symbolic state relation*, not eager enumeration of state-vector elements. Real P-code side effects (such as explicit stack/address calculations) remain in the local graph; do not double-count effects already represented.

### 6.2 ABI is a constraint, not a generated node list

For a normally conforming Windows x64 call:

- Integer/pointer register **argument candidates**: `RCX`, `RDX`, `R8`, `R9`.
- Floating/vector argument positions depend on type and ordinal, frequently `XMM0..XMM3` (the same positional slots as GP arguments, not an extra independent eight-register parameter list).
- Outgoing stack arguments beyond the first four positions; mandatory 32-byte register home/shadow region.
- Volatile registers and known-preserved registers from that ABI.
- Memory reachable through register/stack/global/TLS pointers, and unknown external side effects when justified.

**Do not infer these are actual arguments.** The ABI constrains an unknown call *only when adherence to that ABI is sufficiently established*. Custom calling conventions, compiler intrinsics, trampolines, JIT code, assembly and unusual return conventions may require a broader architecture-level fallback.

In every mode, avoid allocating nodes for all candidate registers or stack offsets. Use bounded *domain descriptors* such as `PossibleRegisterReads`, `PossibleStackReadRegion`, `UnknownExternalMemory`.

### 6.3 A symbolic `CallEffectResult` is required

Consider:

```asm
mov rcx, 100
call unknown
mov rax, rcx
```

The post-call `RCX` cannot be connected unconditionally to constant 100. The caller graph must contain a stable abstract value usable by the final `MOV`:

```text
rcx_pre = 100
rcx_post = CallEffectResult(callSite, RCX, prior = rcx_pre)
rax = rcx_post
```

When a candidate callee is known to preserve RCX on all relevant executions under the chosen semantics, the **resolver** may simplify `rcx_post` to `rcx_pre` *in the resolved view*. If it may overwrite RCX, return a guarded set or conservative abstract value including the clobber effect. When candidates conflict, **join their effects**; do not arbitrarily pick one.

`CallEffectResult` is an internal stable effect placeholder, **not** a claim that RCX is a function parameter. Create concrete effect values only for demanded storages/local post-call uses; use an abstract barrier for all other unknown locations.

For an unresolved indirect target, keep the conservative effect envelope active. When a later target set becomes known, refine its resolver result and invalidate dependent summaries/caches; the local graph remains the same.

**A provenance/soundness rule:** target discovery usually *narrows* uncertainty, but a later newly discovered candidate target can *widen* it. Version target sets and do not assume refinement is always monotonic.

### 6.4 Input and output directions

At each call, support these independent operations:

```text
resolveCallInput(callSite, storage)   // pre-call machine value
resolveCallOutput(callSite, storage)  // post-call machine value/effect
resolveCallMemoryBefore(callSite, memory-location)
resolveCallMemoryAfter(callSite, memory-location)
```

For output resolution, distinguish:

1. Value known to be preserved.
2. Value known to be definitely overwritten.
3. Value possibly overwritten (old-or-new depending on path/target).
4. Unknown/unmodeled effect.

The actual data dependence of a post-call output on particular pre-call inputs is provided by a callee **summary** when available; it cannot safely be guessed from ABI argument lists.

Also model no-return possibilities and exceptional exits. An unresolved call cannot automatically be assumed to return normally; scope path/guard claims to the selected exit model.

### 6.5 Indirect calls and target sets

```cpp
struct CallTargetRelation {
    CallSiteId call_site;
    std::vector<TargetCandidate> candidates;
    bool residual_unknown_target;    // TRUE unless completeness is established
    uint64_t target_set_version;
};
```

Examples:

- `CALLIND RAX`: `candidates = {}`, `residual_unknown_target = true`.
- Later pointer analysis identifies `C1`, `C2`: `candidates = {C1,C2}`, **residual still true unless completeness proven**.
- Complete switch/dispatch/vtable resolution proves exactly `C1,C2`: `residual_unknown_target = false`.

Each target gets a link with target condition/provenance; result queries are joins of candidate results plus any residual unknown effect. A discovered target is not a valid reason to remove the residual unknown path until completeness is evidenced.

### 6.6 Tailcalls, indirect jumps, and nonstandard flows

Recognize a tailcall when warranted by evidence; a `BRANCH`/`BRANCHIND` may be a jump-table or intra-function transfer rather than a call. Tailcall boundaries can pass the incoming machine state and outgoing state without normal caller return continuation. Do not use a normal CALL stack transform for a tail jump.

Callbacks, continuations, exception handlers, setjmp/longjmp, asynchronous signals and unusual ABI transitions require explicit uncertainty or specialized models; do not silently force normal call/return behavior.

---

## 7. Fast lazy value resolution: registers, PHIs, stack and memory

### 7.1 Primary API

```cpp
ResolutionResult resolveValueAt(
    FunctionId function,
    ProgramPoint point,               // BEFORE or AFTER exact operation
    StorageOrMemoryLocation location,
    QueryPolicy policy);

ResolutionResult resolveCallInput(CallSiteId call, StorageOrMemoryLocation loc,
                                  QueryPolicy policy);
```

The return value is a *symbolic value expression* or **set of guarded alternatives**, not necessarily one `ValueId`:

```cpp
struct ResolutionAlternative {
    SymbolicValue value;
    PredicateId path_condition;
    Certainty certainty;         // proven / possible / unknown
    Evidence provenance;
};
struct ResolutionResult {
    std::vector<ResolutionAlternative> alternatives;
    bool has_unresolved_remainder;
};
```

A single local SSA definition is an `SSAValueRef`; an untouched incoming register is `ImplicitEntryRef`; a join may be `PhiRef` with edge-specific alternatives; a call may produce `EffectRef`; unknown aliasing gives `UnknownOrMayAliasRef`.

### 7.2 Register definition lookup

For each function, cache:

- Definition and use positions by `(address-space, storage bit-interval)`.
- Block-entry reaching definitions, lazily or by a compact per-block summary.
- Dominator tree and edge-indexed PHIs.
- Op position within its block (pre-/post-instruction semantics).

Algorithm:

```text
resolveRegisterAt(F, point, slice):
  if memoized(F, graphVersion, point, slice, policy): return memo

  search the latest overlapping full/partial definition BEFORE point in its block
  if found:
      compose overwritten/retained bit pieces as needed
      if definition is a CALL effect:
          return symbolic EffectRef(callSite, slice, prior-definition)
      else:
          return SSAValueRef(definition)

  if at block entry:
      inspect individually identified predecessor CFG edges
      if entry block and no reaching definition:
          return ImplicitEntryRef(F, slice)    // no persistent DFG node
      otherwise:
          resolve predecessor end states
          return edge-keyed symbolic PHI or common value

  memoize/canonicalize result; terminate cycles via memoized recursive
  placeholders, loop PHI/fixed-point handling
```

Prefer O(1) or O(log n) indexed definition search on simple paths; a first PHI/loop query may be more expensive. Never describe the general solution as worst-case O(1).

### 7.3 Partial registers and overlapping slices

Use **bit-accurate** slices and the target ISA rules. For x86-64:

- `AL`, `AH`, `AX`, `EAX`, `RAX` overlap.
- Writing `EAX` also clears the upper 32 bits of `RAX`.
- Writing `AL` preserves other bits; do not treat that as a full-register kill.
- Vector registers may have architectural write/upper-lane zeroing subtleties, depending on instruction encoding.

Resolver output may be a concatenation/`SUBPIECE`/bit-update expression. This does **not** require C/C++ types, but does require fixed machine bit-widths.

### 7.4 Stack correspondence: frame transform, not raw offset equality

Physical stack memory is ordinary addressable memory with an **SP-relative symbolic coordinate system**. Keep distinct:

- `F.EntrySP` — stack pointer **on entry**, after the CALL return address was pushed by the architecture.
- `CallSite.PreCallSP` — caller stack pointer just before executing CALL.
- `Callee.EntrySP` — stack pointer as seen on entry to the callee.

For a standard x86-64 CALL, abstractly:

```text
Callee.EntrySP = Caller.PreCallSP - 8
Callee.EntryMemory[Callee.EntrySP + 0] = return address
```

In Windows x64 ABI, the fifth 8-byte stack argument is typically at `Callee.EntrySP + 0x28`, equivalently `Caller.PreCallSP + 0x20`. The home/shadow area is at the intervening offsets. These statements describe the **normal ABI** and must not be forced on tailcalls or nonstandard transitions.

**Algorithm for `resolveCallInput(call, StackSlice)`**:

1. Interpret the callee's requested symbolic stack location relative to its entry SP.
2. Apply the call-boundary stack transform to obtain an **effective address expression in the caller's pre-call state**.
3. Query the caller's memory-reaching definition for that effective address at the call operation.
4. Return concrete local store value, caller memory-entry reference, phi of stores, pointer-alias possibilities, or a guarded unknown as appropriate.
5. Cache the address-expression normalization and mapping, keyed by call-site and requested slice.

**Do not enumerate all stack args** to make this possible. Demand-driven address-expression lookup handles `+0x28`, `+0x30`, etc. individually.

Note: passing an argument from `A` via `B`'s fifth-argument slot generally involves **different addresses** at the `A→B` and `B→C` boundaries. The resolver must track `B`'s actual loads/stores/SP adjustments or a proven alias/same-address relationship. One must never assume stack argument slot N is implicitly forwarded through a normal intervening CALL merely because both ABIs use a fifth-argument slot. A tail jump is different.

### 7.5 Memory resolution and aliasing

Ghidra's `Heritage::guardLoads/guardStores` is **not a complete heap MemorySSA**. Add an explicit memory-access/effect overlay that preserves the raw `LOAD`/`STORE` address expressions and address spaces.

For a memory location `L` at point `p`, query:

```text
resolveMemoryAt(F, p, L)
  → most recent must-alias store if provable
  → guarded join of possible may-alias stores + prior memory state
  → CALL effect(s) where target might write L
  → EntryMemory(F, L) when the address came from before F
  → UnknownExternalMemory if alias/value cannot be bounded
```

A practical first version can use **one conservative memory version chain per function**, optionally with stack-local fast paths and demand-driven alias filtering. Do not prepartition the heap into thousands of falsely nonaliasing SSA variables. Over time, refine with symbolic base+offset normalization, points-to sets, allocation-site objects, globals, TLS, stack-lifetime objects and field-sensitive access ranges.

A memory `LOAD` has at least two different input relations:

- **Address dependence:** which SSA values compute its address.
- **Content dependence:** which memory states/stores may supply the loaded bytes.

Store additionally has a value source, address source, and memory-state effect. Keeping these separate is essential for semantic-tag propagation and discriminator analysis.

**External memory cannot always be enumerated**. Use a top/unknown region with sufficient may-read/write semantics. A query may be conservative, but must not invent an exact field-to-field edge when all it knows is a broad memory alias possibility.

### 7.6 Cache and invalidation

A cache entry depends on:

```text
(LocalGraphVersion,
 CFGVersion,
 Storage/MemoryAliasRevision,
 CallTargetSetRevision(s) actually consulted,
 CalleeSummaryRevision(s) actually consulted,
 QueryPolicy/Context abstraction)
```

Use fine-grained dependency tracking. A newly discovered indirect target should invalidate only results dependent on that call or its affected summaries, not every function's local SSA and CFG.

---

## 8. Fast interprocedural composition, without graph merging

### 8.1 Boundary-link semantics

An interprocedural link is a **relation**, not a copied DFG edge:

```cpp
struct CallLink {
    CallSiteId site;
    FunctionId callee;
    PredicateId target_guard;
    TargetEvidence evidence;
    bool is_proven_target;
};
```

For each `Callee.EntryStorage` actually demanded by a query, compute:

```text
callee Entry(s)
       ↕ boundary mapping (ABI / stack / memory expression)
caller resolveCallInput(callSite, s)
```

For a return/output, map the callee's exit/effects into the caller's post-call `EffectRef` **through the chosen machine ABI and actual exit states**. Do not infer a return merely from the presence of an RAX write; it may be scratch code or a clobber. A symbolic output can still be tracked without calling it a source-level return value.

### 8.2 Concrete A → B → C example

```asm
A:
    mov rcx, 0x1234
    mov rdx, 10
    call B

B:
    add rdx, 5
    call C
    ret

C:
    mov rax, [rcx]
    add rax, rdx
    ret
```

`B`'s **materialized local** DFG needs `Entry.RDX`, the `ADD`, and whatever effect operations its local later uses require. `B` does **not** materialize `Entry.RCX` just for the call.

Query `C`'s local use of `Entry.RCX`:

```text
C.LocalEntry.RCX
  → incoming link (B.call_C)
  → resolveCallInput(B.call_C, RCX)
  → ImplicitEntry(B, RCX)                // ephemeral, not a B DFG node
  → incoming link (A.call_B)
  → resolveCallInput(A.call_B, RCX)
  → constant 0x1234
```

For `RDX`:

```text
C.LocalEntry.RDX
  → B.call_C.RDX
  → ADD( B.LocalEntry.RDX, 5 )
  → A.call_B.RDX
  → constant 10
```

**Correct result:** RCX flows through B untouched; RDX is transformed by B. No local graphs were rebuilt, and no synthetic ABI-wide entry set was allocated.

### 8.3 Unknown links first, connected later

At creation:

```text
B.call_indirect_0
    target = SSA expression
    candidates = {}
    residual unknown target = true
```

Later analysis adds candidates:

```text
B.call_indirect_0 → C   under (vtable_slot == 4)
B.call_indirect_0 → D   under (vtable_slot == 5)
residual unknown target = true/false according to proof
```

Nothing changes in B's local DFG, including original `CALLIND` target expression. Only the target registry, the global virtual links, and relevant caches/summaries change.

### 8.4 Directional global traversal

Offer both:

- **Backward slice:** from a field `LOAD`, guard, call output, etc., find all potential upstream value/memory origins through callers, including indirect-call candidates.
- **Forward slice:** from an input/value/field write, find possible downstream consumers through call-sites and functions.

Preserve **matched call/return context** where relevant. A naive global reachability graph can wrongly let a value enter via `Y→X` and return via `X→Z` as if the call-sites formed one valid execution. Traversal state must carry at least the current call-site/continuation relation, using a bounded call string, pushdown/summary technique or equivalent context-sensitive mechanism.

Suggested query state:

```cpp
struct GlobalQueryState {
    GraphNodeRef local_ref;
    ContextHandle context;            // call-site identity / call-string / summary
    PredicateId guard;
    ObjectBindingEnv object_bindings;
    Certainty certainty;
};
```

Use memoization of normalized states and demand-driven summary composition to avoid exponential recursion; bounded context sensitivity must be labeled as an approximation.

### 8.5 Complexity targets, not false guarantees

- Known call-site → known target registration: expected O(1) indexed relation insertion, plus inverse-index maintenance and invalidation bookkeeping.
- Mapping **k requested** simple GP storage slices through a known ABI boundary: approximately O(k), excluding lazy resolver cache misses and guard/alias computation.
- Register reaching definition on simple indexed local paths: commonly O(1)/O(log n); loops, partial-register composition and conditional PHIs can cost more.
- Global reachability: approximately proportional to **visited relevant states/links**, not to the whole program when indexes and summaries hit; worst-case can still be exponential with path/context predicates or involve large fixed points.
- Guard and memory queries: potentially expensive; budget, cache and report `Unknown`/`Truncated`, never silently claim completeness.


---

## 9. CFG, control dependence, and guards as a first-class query layer

The CFG and DFG **share operation/block identities**; neither needs to physically contain the other. Build a **Program Dependence Graph (PDG) view** over local SSA and control dependencies, but store it as specialized indexed relations:

```text
SSA value --data-use--> PcodeOp --belongs-to--> BasicBlock
                                            |
                                            +--> incoming/outgoing CFG edges
                                            +--> control dependency predicates
                                            +--> lazy guard expression
```

### 9.1 Guard vocabulary

Do not call the native `Heritage::guard()` storage/alias mechanism a path predicate. Define explicitly:

```cpp
using GuardExpr = PredicateId; // interned boolean expression (DAG)

struct LocalControlGuard {
    BlockId block;
    PredicateId condition;
    GuardPrecision precision;     // ExactUnderCFG, Conservative, Unknown
};

struct ContextualGuard {
    PredicateId caller_path_condition;
    PredicateId call_target_condition;
    PredicateId callee_local_condition;
    PredicateId optional_data_invariant;
    ObjectBindingEnv bindings;
};
```

Distinguish:

1. **Control dependence:** the execution of this operation/block depends on taking a branch edge.
2. **Reachability/path condition:** a (possibly overapproximated) formula sufficient/necessary according to its precision metadata for reaching the block from entry.
3. **Call context precondition:** the caller-side condition holding at the time it makes this particular call.
4. **Object discriminator evidence:** a predicate whose SSA operands can be traced to particular object fields, not just an arbitrary conditional branch.

A control-dependence edge is **not** by itself a complete execution guard. Multiple paths can merge, loops can reenter blocks, a branch may be infeasible, and an unmodeled indirect jump may have unknown successors.

### 9.2 CFG analysis

Per immutable `LocalGraph` compute/cache:

- Dominator tree and dominance intervals / fast `dominates(A,B)` checks.
- Post-dominators under an explicit exit model, with virtual exit when appropriate.
- Control Dependence Graph (CDG) from CFG edges and post-dominance relationships.
- Back edges, strongly connected components and natural/irreducible loop markers.
- Edge-associated SSA branch conditions, **preserving edge ordinal and polarity**.
- Per-block optional cached symbolic path predicate, with `Unknown` for unresolved flow.

For a conditional branch, derive **edge semantics from the original condition operand and actual target/fallthrough/polarity metadata**; do not assume outgoing slot 0 means false. The supplied Ghidra guide explicitly warns that Boolean flip and fallthrough polarity are distinct. For switch/jump tables, record value-to-case target evidence and a default/unknown residual; do not conjure exact guards for unrecovered `BRANCHIND` targets.

### 9.3 Guard representation

Use a **hash-consed boolean-expression DAG** (AIG/BDD-like sharing where appropriate) rather than copying text formulas to every node. Canonical atoms reference SSA expressions:

```text
Eq(Load(Address(base, +0x04), width=4), Constant(1))
Ne(SSAValue(v12), Constant(0))
Eq(BitExtract(Load(base + 0x04), 5, 2), Constant(3))
Range(SSAValue(v7), [1, 4])
UnknownBranch(EdgeId)
```

Boolean operators: `AND`, `OR`, `NOT`, plus interning and constant folding. Optional SMT reasoning for guard satisfiability, implication/equivalence and contradiction detection, under a time budget. Bit-vector semantics must respect overflow and signed/unsigned comparisons.

**Avoid exponential eager DNF expansion.** Intern predicates, memoize by `(block, CFGVersion, analysisMode)`, return a compact shared expression with an explicit completeness flag. Apply abstract interpretation/path widening on loops as needed.

### 9.4 Per-block guards and PHI guards

For most operations, `getLocalGuard(op)` begins with the guard of its containing basic block. A PHI input is special:

```text
phi(input_0 from edge e0, input_1 from edge e1)
```

`input_0` is enabled on **e0**, `input_1` on **e1**; this is not necessarily captured by the common block-level guard. Its alternative must carry:

```text
Guard(phi_input_i) = Guard(incoming edge_i)
```

A `STORE` effect and `LOAD` address/value dependence may have additional memory/path refinements. Keep conditions on alternatives, not just nodes.

### 9.5 Example: discriminator-controlled fields

Untyped input:

```text
BB0:
    tag = LOAD(RCX + 0x04, 4)
    cond1 = INT_EQUAL(tag, 1)
    CBRANCH BB_VEHICLE, cond1

BB_OTHER:
    cond2 = INT_EQUAL(tag, 2)
    CBRANCH BB_PED, cond2

BB_VEHICLE:
    vehicle_value = LOAD(RCX + 0x30, 8)

BB_PED:
    ped_value = LOAD(RCX + 0x48, 8)
```

Expected local observations:

```text
LOAD(RCX + 0x04):    guard TRUE (entry-reachable, under this example)
LOAD(RCX + 0x30):    guard (tag == 1)
LOAD(RCX + 0x48):    guard (tag != 1) && (tag == 2)
```

Normalize `(tag != 1) && (tag == 2)` to `(tag == 2)` only when expression equivalence is established. For unresolved branches or incomplete CFG, return weaker/unknown guards rather than invented exact predicates.

### 9.6 Fast APIs

```cpp
BlockId getBlock(GraphNodeRef op);
std::span<const CfgEdge> successors(FunctionId f, BlockId block);
std::span<const CfgEdge> predecessors(FunctionId f, BlockId block);
PredicateId getLocalGuard(FunctionId f, OpId op, GuardQueryPolicy policy);
PredicateId getEdgeGuard(FunctionId f, CfgEdgeId edge);
std::span<const ControlDependency> getControlDependencies(FunctionId f, BlockId);
std::span<const OpId> getOperationsControlledBy(FunctionId f, PredicateAtom atom);
bool dominates(FunctionId f, BlockId a, BlockId b);
```

Control-dependence indexes and interned predicate atoms allow finding relevant field accesses without scanning all graph paths.

---

## 10. Guards across function calls: contextual, multi-target, and transit-aware

This is an essential design goal, **not** an optional follow-up.

A callee has one local SSA/CFG, but **many call contexts**. Therefore:

> **A guard in a caller is never written back as the callee's unique local guard.** It is stored as per-call-site/per-context evidence, and lifted into the callee only within a contextual query or a carefully labeled summarized disjunction.

### 10.1 Composition rule

For call-site `q` in caller `Y`, known candidate callee `X`, and operation `o` in `X`:

```text
EffectiveGuard(o, via q) =
    GuardAtCall(Y, q)
    AND TargetCondition(q, X)
    AND BindInputs(GuardLocal(X, o), Y, q)
    AND ProvenStateInvariantConstraints
```

`BindInputs(...)` is **lazy SSA substitution**. It replaces demanded callee entry values with the symbolic expressions returned by `resolveCallInput(q, ...)` and maps stack/memory locations according to the boundary frame transform. It does **not** clone `X`'s SSA graph into `Y`.

`ProvenStateInvariantConstraints` are optional, never guessed: a tag read in Y may be altered before X reads it (or inside X). The fact `Y` checked a tag before calling X is a **call-entry precondition**; it is **not automatically a claim that the tag still has the same value at every subsequent LOAD in X**.

On multiple incoming call-sites, **do not conjoin** their conditions. Keep separate contexts or take a disjunction **with provenance**:

```text
EffectiveGuard(X.o, contexts {q1,q2}) =
    Guard(X.o, via q1) OR Guard(X.o, via q2)
```

Only when the supplied contexts are exhaustive, all dispatch alternatives complete, and object/guard translation is valid may that disjunction be described as covering *all executions* of `X.o`. Otherwise it describes **observed or statically discovered contexts**, not a universal program fact.

### 10.2 The user's X / Y / Z discriminator example

```cpp
// Illustrative source-like view. Only machine bits and offsets are known.
void Y(void* x) {
    if (*(uint32_t*)((byte*)x + 0x04) == 1) // VEHICLE
        X(x);
}
void Z(void* x) {
    if (*(uint32_t*)((byte*)x + 0x04) == 2) // PED
        X(x);
}
void X(void* x) {
    use(*(uint64_t*)((byte*)x + 0x20));
}
```

Local, isolated `X` graph:

```text
X.Entry.RCX → LOAD(RCX + 0x20)
LocalGuard(X.LOAD) = TRUE
```

Caller `Y`:

```text
Y.CallToX:
    Input.RCX = Y's object pointer
    CallGuard = (LOAD(object + 0x04) == 1)
```

Caller `Z`:

```text
Z.CallToX:
    Input.RCX = Z's object pointer
    CallGuard = (LOAD(object + 0x04) == 2)
```

Global contextual evidence, *without adding any nodes to X*:

| Site/context | X field access | Caller precondition | Candidate variant |
|---|---|---|---|
| `Y → X` | `(object + 0x20)` | `type@+0x04 == 1` | `Vehicle` |
| `Z → X` | `(object + 0x20)` | `type@+0x04 == 2` | `Ped` |

A *summary of observed contexts* may read:

```text
X is reached with object tag ∈ {1, 2}
X reads offset +0x20 in both observed contexts
```

**What this does NOT prove:** that X's argument has an actual C++ base type named `Entity`, or that no other kinds call X. The justified interpretation is that `+0x20` is **shared or compatible across the two observed object variants**; candidate shared header/common role/common base should be ranked with confidence and corroborated by other evidence.

If X also internally tests the discriminator and accesses different offsets in each branch, combine the caller context and X's local guard to associate each field with its **feasible** variant.

### 10.3 Object binding is mandatory

The caller guard must refer to the **same logical object** as the callee's field access before combining them into a discriminator interpretation.

Check relationships such as:

```text
Y: tag = LOAD( Y.RCX + 0x04 )
Y: X(Y.RCX)
X: field = LOAD( X.Entry.RCX + 0x20 )
```

Under the binding `X.Entry.RCX := Y.CallSite.RCX`, a common base pointer is proved (or conditionally established). If Y checks `entityA.type` but calls `X(entityB)`, propagating the guard to X's object would be a serious false positive.

Handle pointer copies, affine arithmetic, PHI alternatives, alias evidence, object-subobject offsets and pointer loads. Require different confidence/precision for `must-alias`, `may-alias` and `unknown` bindings. Do not merge objects solely because some pointer values look similar.

### 10.4 The mutable discriminator trap

```asm
Y:
    cmp dword ptr [rcx+4], 1
    jne skip
    call change_type          ; may modify [rcx+4]
    call X
skip:
```

`GuardAtCall` contains the **historical path fact** that the comparison succeeded. It does not by itself prove that the memory location still equals 1 when `X` is called. Perform memory-clobber/alias checks between predicate-read, target call, and X's relevant access. If mutation is possible, label the field-value invariant as `MayStale/Unknown`, and preserve the path predicate only as historical control-flow evidence.

This is especially important for recoveries based on mutable `type`, unions, or mode-dependent layouts.

### 10.5 Multi-target CALLIND guards

For:

```text
q: CALLIND target
  candidate X when (vtable_index == 0)
  candidate W when (vtable_index == 1)
  residual unknown target possible
```

Maintain alternative contexts:

```text
q → X: GuardAtCall && (vtable_index == 0)
q → W: GuardAtCall && (vtable_index == 1)
q → ?: GuardAtCall && ResidualUnknownTarget
```

If target conditions are unavailable, all candidate links remain **may** alternatives. Combining downstream facts as if all candidates ran sequentially is incorrect.

### 10.6 Transitive guard propagation

`A → B → C` works exactly like value transit, but with a **context environment**:

```text
(A.call_B guard)
  AND (B.call_C guard, translated through A→B input bindings)
  AND (C.localAccess guard, translated through B→C bindings)
```

Context state carries both symbolic argument bindings and predicate DAGs. A value may pass through B as an `ImplicitEntryRef`, with **no materialized B Entry node**.

Where calls are recursively nested, use call/return context-sensitive summaries and fixed-point reasoning, not unbounded textual predicate substitution. Keep separate alternatives if path objects or predicates differ; join only under an explicit abstraction/budget policy.

### 10.7 Efficient reverse contextual queries

The important API for interpretation generation is:

```cpp
std::vector<ContextualAccess> findContextsOfAccess(
    FunctionId function,
    MemoryAccessId access,
    ContextSearchPolicy policy);
```

Procedure:

1. Start at local access, acquire its local guard and symbolic object/base expression.
2. Determine which entry values the address and local predicates depend on.
3. Enumerate **incoming call-sites through the reverse index** (without scanning other graphs).
4. Resolve **only the demanded input storages** at each caller call-site.
5. Translate object bindings, call-site guards, candidate-target conditions and memory effects.
6. Repeat through callers as requested, recording each context/provenance chain.
7. Stop at a defined root, recursion/context budget, unknown caller, or proven concrete origin.
8. Return a finite set of guarded contexts **plus explicit residual unknown/truncation**, not a fabricated exhaustive list.

Cache results by `(access, boundary-context signature, target revision, guard/alias revision)` and intern common substitutions.

---

## 11. Field-access detection and discriminator interpretation generation

Create a dedicated analytical consumer on top of the global virtual DFG; keep the **interpretation layer** separate from canonical machine facts.

### 11.1 Find object field accesses without types

Inspect every `LOAD` and `STORE` in each local graph. Recover a candidate location form:

```text
ObjectAddress(base SSA expression, signed constant offset, byte width)
```

Normalize address arithmetic across `INT_ADD`, constant-scaled operations, `PTRADD`/`PTRSUB` when machine-grounded, `SUBPIECE`, copies, PHIs, stack-relative expressions, and bit-vector simplifications. Recognize a layout-relative address only if the offset relation is justified.

Examples:

```text
LOAD(RCX + 0x04, 4)       → field candidate +0x04
STORE(RCX + 0x30, v, 8)   → write candidate +0x30
LOAD(LOAD(RCX + 0x20)+8) → pointer field +0x20, then field +8
```

The third example **does not** mean direct field `RCX + 0x28`; retain the pointer-dereference boundary.

Record `Read/Write`, width in bits, address-space, normalized base identity, offset interval, guard, machine origin and confidence/completeness of address normalization.

### 11.2 Detect comparison-based discriminators

Search guard atoms (including conditions translated from callers) for comparisons, switches or range tests over values deriving from object fields:

```text
LOAD(base + offset) == constant
LOAD(base + offset) != constant
LOAD(base + offset) ∈ constant-set/range
((LOAD(base + offset) & mask) >> shift) == constant
SWITCH(LOAD(base + offset)) with case values
```

Also recognize branches whose flags originated in `CMP`/`TEST` or arithmetic rather than a high-level source operator. Analyze P-code comparisons and condition code transformations; **do not require a recovered struct or enum type**.

Candidate discriminator key:

```cpp
struct DiscriminatorKey {
    AbstractObjectId object_family;
    int64_t offset;
    uint32_t bit_width;
    std::optional<BitMask> extracted_bits;
    AddressSpaceId address_space;
};
```

For each key, accumulate values and conditional memory accesses:

```text
TagCandidate(+0x04, width=4):
  case 1:
    access +0x30 read, ...
  case 2:
    access +0x48 read, ...
  default/unknown:
    unresolved access groups
```

Take care: a flag/mode discriminator, vtable comparison, tagged pointer, length check, error-code guard or bounds check can look similar. Rank and test **why** a discriminator interpretation is warranted.

### 11.3 Evidence model

Persist/view each observation as:

```cpp
struct GuardedFieldEvidence {
    MemoryAccessId access;
    FunctionId local_owner;
    AbstractObjectExpr base;
    OffsetExpr offset;
    uint32_t bit_width;
    AccessKind kind;                   // Read / Write / RMW
    PredicateId local_guard;
    PredicateId contextual_guard;
    std::vector<CallSiteId> context_provenance;
    PredicateId object_binding_guard;
    Certainty alias_certainty;
    Certainty memory_invariant_certainty;
    Completeness context_completeness;
};
```

Group **logically compatible** observations across all functions according to object family evidence, field offsets/widths and guards. Do not group by offset alone: `[A+0x30]` and `[B+0x30]` may be entirely unrelated types.

### 11.4 Shared vs variant-specific fields

For each candidate discriminator value, form a **may-access set** of `(offset,width,accessKind,guard-context)`.

Then estimate:

- **Shared field candidates:** accessed under multiple distinct tag values and supported by compatible object identity/layout.
- **Variant-specific field candidates:** only observed under one or subset of tag values, with sufficiently broad evidence; absence of an access in another branch does not prove impossibility.
- **Overlaid/union fields:** same offset with incompatible guarded interpretations, bit widths or access patterns.
- **Nested variants:** discriminator inside a subobject, or a second tag combined with a parent tag.
- **Hierarchy interpretations:** common structural prefix and behavior across tag variants; possibly composition, tagged unions, inheritance or merely common handling.

Keep explicit **observed** versus **proven exhaustive** distinctions.

### 11.5 Recover the Y/Z/X case correctly

With two callers:

```text
Y: if object.type == 1 → X(object)
Z: if object.type == 2 → X(object)
X: read object.+0x20
```

Report:

```text
Discriminator candidate: offset +0x04
Observed tags at X entry: {1, 2}
Shared behavior candidate: access +0x20
Candidate family: object header common to Vehicle/Ped contexts
Alternatives: Entity-like base, PhysicsObject-like base, tagged union,
              unrelated layouts with coincident offsets, etc.
Evidence: separate Y→X and Z→X context paths and pointer bindings
Residual unknown call contexts: yes/no/unknown
```

Never automatically assign the callee a single type `Entity` as a canonical fact. A ranking/scoring/interpretation engine can propose that interpretation using multiple independent structural and behavioral signals.

### 11.6 Interaction with semantic tags and ReCode interpretation engine

A semantic tag like `ammo` attached to a field/value should flow through **justified data dependencies**, optionally through reversible/value-preserving transformations. `MayDepend`, `MustDepend`, address dependence, control dependence and purely possible alias edges should remain distinct to prevent arbitrary semantic contamination.

A `DiscriminatorInterpretation` can refer to canonical `MemoryAccessId`/`PredicateId` and related `GuardedFieldEvidence` records. Adjusting a interpretation or assigning a C++ class name must **not mutate machine-grounded SSA nodes or local CFG**; it updates interpretation projections and downstream C++ decompilation/presentation only.

---

## 12. Function summaries and fixed-point interprocedural analysis

An efficient global graph should not recursively re-traverse the full callee body on every query. Build **versioned, query-oriented function summaries**, especially for call cycles.

### 12.1 Separate locally known facts from resolved effective facts

```cpp
struct LocalFunctionFacts {
    StorageSliceSet local_may_read_input;  // only real local uses
    StorageSliceSet local_must_read_input; // under explicit exit policy
    StorageSliceSet local_writes;
    EffectEnvelope opaque_call_boundaries;
    MemoryAccessIndex memory_accesses;
    GuardIndex guards;
};

struct EffectiveFunctionSummary {
    MayReadDescriptor effective_input_reads;
    MayWriteDescriptor effective_effects;
    SymbolicRelation inputs_to_outputs;
    SymbolicRelation inputs_to_memory_writes;
    ControlEffectSummary control_conditions;
    ExitBehavior normal_exceptional_nonreturning;
    Completeness completeness;
    uint64_t revision;
};
```

For scalability, do **not** eagerly create an `EffectiveMayRead` entry for every register/stack address. Represent effective input read sets as compact bitsets (for finite registers) plus symbolic regions/transfer functions (for stack and memory) and an explicit `Unknown` envelope.

### 12.2 Summary construction

For each function F:

```text
Summary(F) = LocalMachineFacts(F)
             JOIN effects of all reachable CALL boundaries in F
             COMPOSED through lazy value/storage mappings at each boundary
```

For `MayReadInput(F, s)` in particular:

```text
MayReadInput(F, s) =
    LocalMayReadInput(F, s)
    OR exists reachable call q in F and callee-target c of q such that
       c may read input t AND
       resolveCallInput(q,t) may depend on F.Entry(s)
    OR unresolved call/residual target could consume F.Entry(s)
```

This is a **semantic rule**, not an instruction to create every `F.Entry(s)` node or to enumerate infinite memory locations.

For `MustReadInput`, much stronger conditions are required: all feasible relevant paths must reach consuming operations, all feasible call targets must read the mapped value, and no path may overwrite/mask the original bits before consumption. Do not derive Must by taking the union of known callees' Must sets.

### 12.3 Recursion and mutual recursion

The call graph may contain strongly connected components:

```text
A → B → C → B
```

Use SCC-aware fixed-point analysis on **finite abstract domains** (register slices, symbolic memory regions, bounded dependency relations, unknown/top). For recursive symbolic expressions use widening/summary abstraction to prevent unbounded expression growth. Nested call contexts should be bounded or summarized in a well-defined way.

A simple orchestrator:

```text
on LocalGraphBuilt(F) or CallTargetSetChanged(q):
    invalidate summaries that directly depend on F/q
    collect reverse dependency closure using IncomingCallSite index
    schedule affected SCCs in appropriate dependency order
    for each SCC:
        iterate abstract summary transfer functions to a fixed point
        widen/mark incomplete on budgets or nonconvergence
    publish new immutable summary revision
```

Use a sound initial approximation for unknown callees (residual unknown effects), not a default “callee reads nothing.” If more precise targets are discovered, new summaries may narrow. If candidate sets or CFG grow, they may widen. Ensure cache invalidation handles **both** cases.

### 12.4 Avoid context explosion

Adopt a two-tier strategy:

1. **Context-insensitive, conservative summaries** for cheap discovery and broad indexing.
2. **On-demand context-sensitive symbolic traversal** for queries involving discriminators, object identity, exact guards and call/return matching.

Optional implementation optimizations: memoized summary templates, bounded call strings (`k`-CFA-like abstraction), target-conditioned summaries, interned guard DAGs, equivalence classes of object bindings, and selective splitting at candidate discriminator predicates.

Whenever merging contexts loses precision, return `JoinedContexts` and preserve representative provenance rather than pretending a single exact incoming path exists.

---

## 13. Query APIs, traversal engine, and result semantics

### 13.1 Recommended public service contract

```cpp
class IGlobalDataFlowService {
public:
    virtual GraphHandle getLocalGraph(FunctionId id) const = 0;
    virtual CallBoundary getCallBoundary(CallSiteId id) const = 0;

    virtual ResolutionResult resolveValueAt(
        FunctionId, ProgramPoint, StorageOrMemoryLocation,
        QueryPolicy) const = 0;

    virtual ResolutionResult resolveCallInput(
        CallSiteId, StorageOrMemoryLocation, QueryPolicy) const = 0;

    virtual ResolutionResult resolveCallOutput(
        CallSiteId, StorageOrMemoryLocation, QueryPolicy) const = 0;

    virtual GuardResult getLocalGuard(
        FunctionId, OpId, GuardQueryPolicy) const = 0;

    virtual GlobalSliceResult backwardSlice(
        GlobalQueryOrigin, GlobalQueryPolicy) const = 0;

    virtual GlobalSliceResult forwardSlice(
        GlobalQueryOrigin, GlobalQueryPolicy) const = 0;

    virtual std::vector<ContextualAccess> findContextsOfAccess(
        FunctionId, MemoryAccessId, ContextSearchPolicy) const = 0;

    virtual DiscriminatorEvidenceResult analyzeDiscriminator(
        ObjectFamilyCandidate, DiscriminatorSearchPolicy) const = 0;
};
```

Changes in call-target sets should enter through a **separate project analysis/mutation interface** (or authoritative projection), not by mutating immutable local graph handles.

### 13.2 Query direction and dependency classification

Use first-class edge kinds:

| Kind | Example | Propagation use |
|---|---|---|
| `ValueDefUse` | SSA input to arithmetic | Direct value origin/traversal |
| `PhiIncoming(edgeId)` | CFG-specific PHI choice | Guarded alternative |
| `AddressDependence` | Pointer used by LOAD | Object location/alias reasoning |
| `MemoryContent` | STORE may supply LOAD | Guarded memory value provenance |
| `ControlDependence` | Branch controls field access | Conditional layout evidence |
| `CallArgumentBinding` | Callee entry to caller pre-call value | Lazy cross-boundary mapping |
| `CallEffect` | Callee output to caller post-call value | Clobber/return state |
| `ReturnContinuation` | Return to matching call-site | Context-safe interprocedural slicing |
| `MayAlias` / `MustAlias` | Dynamic memory aliases | Soundness/precision classification |
| `UnknownExternal` | Incomplete target/memory | Explicit incomplete result |

Do not use a generic unqualified `depends_on` edge for all of them. In particular, the address of a LOAD, its loaded contents, and a branch controlling its execution are analytically different.

### 13.3 Global traversal pseudocode

```text
queryGlobal(origin, direction, policy):
    worklist ← [ initialState(origin, TRUE, emptyContext) ]
    visited  ← map of abstract states (interned keys)
    result   ← evidence/result accumulator

    while worklist not empty:
        state ← pop(worklist)
        if budget exceeded:
            result.addTruncation(state)
            continue
        if subsumedBy(visited, state): continue
        visited.insert(state)

        localEdges ← demandLocalDFGAndControlEdges(state.node, direction)
        for edge in localEdges:
            next ← applyEdgeWithGuardsAndAliases(state, edge)
            if satisfiableOrUnknown(next.guard): push(next)

        if state touches a local Entry or a CallEffect/Exit boundary:
            links ← queryIndexedIncomingOrOutgoingCallRelations(state)
            for link in links:
                mapped ← resolveRequiredStorageOrMemoryAtBoundary(state, link)
                guard  ← composeContextGuards(state, link, mapped)
                push(validCallReturnMatchedStates(mapped, guard))

        if unknown call/alias/target remainder exists:
            result.addUnknownRemainderWithProvenance(state)

    return compactResultsByOriginAndGuard(result)
```

Budget policy includes maximum visited states, max call-depth abstraction, max predicate nodes, maximum alias candidates, solver timeouts, max alternative states, and memory cap. **Each budget hit must be reported** as incomplete.

### 13.4 Common important queries

```text
// Where did the RCX value consumed by this LOAD originate?
backwardSlice(C.fieldLoad.RCX)

// Given an X memory access, which calling contexts restrict its object tag?
findContextsOfAccess(X, accessId, depth=3)

// Which guarded LOAD/STORE operations access +0x30 of the same object family?
findFieldAccesses(baseFamily, offset=0x30, includesContexts=true)

// What gets passed to an indirect call at this location before its target is known?
resolveCallInput(callId, RDX)

// After indirect target is resolved, what field evidence was added?
diffInterpretationEvidence(summaryVersionOld, summaryVersionNew)
```

### 13.5 Storage and project consistency

ReCode currently separates `core` values/contracts/events, `services` analysis, and `runtime` projects, event log, projection and workers (per `PROJECT_OVERVIEW.md`). Follow that boundary:

- `core`: portable IDs, graph values, query result DTOs, and read-only service contracts (no native decompiler pointers).
- `services`: builder, local SSA/CFG, global link engine, summaries, guards, field/discriminator analysis.
- `runtime`: graph cache lifecycle, worker scheduling, revision coherence, project events/projections and result publication.
- `runtime/rpc`: thin query endpoints, pagination and bounded result serialization; no DFG algorithms in the frontend.

**Suggested location:** `services/interprocedural_dataflow/`, with subpackages `builder/`, `graph/`, `resolver/`, `calls/`, `memory/`, `guards/`, `summaries/`, `traversal/`, `recovery/`, `tests/`. Exact naming should follow the actual repository module conventions.

Raw machine facts/immutable binary inputs and authoritative discovered call-target mutations follow the project's existing event/projection model. **Derived graphs, caches, fixed-point summaries, context reports and visualizations are rebuildable analysis artifacts**, not necessarily an event for every temporary SSA node. Maintain provenance and version/invalidations, and only persist durable facts/interpretations when that matches existing project rules.

---

## 14. Incremental lifecycle and dependency tracking

### 14.1 Events and invalidation matrix

| Update | Local SSA/CFG rebuild? | Global links/summaries? | Guard/type evidence? |
|---|---|---|---|
| Add/resolve indirect callee target | **No** | Refresh target relation and affected summaries | Reevaluate affected contextual queries |
| Remove/disprove candidate target | **No** | Refresh target set, join/residual completeness | Reevaluate affected contexts |
| Discover caller of a known function | **No** | Add inverse-index link; invalidate affected contextual summaries | New contextual evidence |
| Change known prototype/C++ type | **No** | None, unless an analysis provides independently justified machine facts | Update presentation/interpretations only |
| Change compiler ABI assumption | Usually no local machine ops; **may** change boundary policy/effect envelope and dependent artifacts | Recompute affected resolvers and summaries | Reevaluate contexts |
| New alias/points-to evidence | **No** if memory overlay designed correctly | Update alias-dependent resolvers/summaries | Refresh object/discriminator evidence |
| New recovered CFG successor or function boundary | **Yes**, new local graph version | Invalidate links and summaries that reference old version | Recompute affected guards |
| Machine bytes/Sleigh spec/processor context change | **Yes** | Dependent invalidation | Recompute local and contextual evidence |
| New tag/class/discriminator interpretation | **No** | No machine-state effect | Update interpretation layer; optional prioritized re-analysis |

### 14.2 Immutable revisions and snapshots

A query spanning multiple functions must see a consistent snapshot of:

```text
binary identity / architecture spec revision
local graph revision per function
call-target relation revision
ABI/machine-effect policy revision
alias-memory model revision
summary revision
interpretation revision (if requested)
```

Do not let half of a global traversal use old targets and the other half use new targets without explicitly declaring mixed revision behavior. Snapshot/RCU-style readers or immutable revisioned views are appropriate; writers can publish changes atomically after validating dependency revisions.

### 14.3 Maintain reverse dependencies

Keep reverse dependency keys:

```text
CallSiteId → which summaries/queries use this call
CalleeSummaryRevision → which caller summaries depend on it
MemoryAliasFact → which cached memory/guard resolutions depend on it
PredicateId → which discriminator evidence groups depend on it
LocalGraphVersion → all exported nodes and snapshots tied to it
```

A changed link should induce **invalidation proportional to the affected dependency cone**, not a project-wide SSA rebuild.

---

## 15. Implementation plan and acceptance gates

**Phase 0 — semantics and oracle fixtures**

- Inventory Ghidra action dependencies (`ActionStart`, `ActionHeritage`, `FuncCallSpecs`, `Heritage::guardCalls`, stack analysis).
- Capture raw P-code/CFG and reference SSA for chosen fixtures; document deviations and type-sensitive behavior.
- Define precise register bit slicing, stack entry semantics, CALL return-address handling and unknown-effect policy.
- Write invariants and implementation acceptance tests before a large native refactor.

**Gate:** A proof-of-concept builds register SSA under a raw CALL and does not change with contradictory prototype/type providers.

**Phase 1 — isolated local graph service**

- Add standalone builder over Low P-code, `FlowInfo`-compatible CFG, a dedicated Heritage SSA profile and portable snapshots.
- Preserve PHI slots, stable graph-version IDs, local entry-only-on-use, effects for actual post-call register reads.
- Build `Op→Block`, `Block→Edges`, register definition indexes.

**Gate:** deterministic local SSA, no ABI-wide entry allocation, no type/prototype dependence.

**Phase 2 — lazy register and stack resolver**

- Implement `resolveValueAt`, `resolveCallInput`, symbolic entry refs, PHI and loop handling, x86 partial registers.
- Add SP-relative frame transforms and demand-driven stack MemorySSA/must-alias fast path.
- Introduce unresolved-call abstract effects.

**Gate:** A → B → C transit resolves without materializing unused B entry nodes; negative alias tests remain unknown instead of inventing exact sources.

**Phase 3 — global virtual links and incremental target registry**

- Direct and indirect calls, multiple candidate targets, residual unknowns, reverse caller index.
- Versioned resolvers and targeted cache invalidation.
- Matched call/return contexts on cross-function slice queries.

**Gate:** adding C to an unknown `CALLIND` updates results without modifying B's stored node/edge IDs.

**Phase 4 — memory effects, guards, and path constraints**

- Memory access indexes / conservative global memory chain, alias filters, function-call may-clobber.
- Dominators/post-dominators, control-dependence graph, edge-specific guards, switch-case predicates.
- Interned guard DAG and budgeted optional SMT.

**Gate:** conditional LOAD/STORE returns correct guarded alternatives across diamond CFG, loops, parallel CFG edges and multi-target indirect branches.

**Phase 5 — contextual X/Y/Z discriminator engine**

- Per-call-site guard translation, object binding, memory-stability checks.
- Field access normalization, discriminator candidate indexing, contextual evidence aggregation.
- Evidence-to-interpretation interfaces with separate confidence/provenance.

**Gate:** the X/Y/Z example yields both tag values `{1,2}` as distinct contexts and a tentative shared-field interpretation; it does **not** assert proven `Entity` C++ inheritance.

**Phase 6 — scale, reliability, and production integration**

- SCC-based effective summaries, query budgets, reverse-dependency invalidation.
- Indexed graph storage/cache and worker scheduling, RPC, profile/trace instrumentation.
- Large binary regression suite, deterministic outputs and failure-path tests.

**Gate:** measured lookup/traversal performance, deterministic incremental changes, bounded memory use, and transparent incomplete-result reporting.

Do not combine phases by making type recovery a prerequisite for the local SSA engine.

---

## 16. Mandatory GoogleTest test matrix

Use **isolated, hand-authored Low P-code fixtures** with controlled CFGs and precise expected graph values, plus real compiler-generated integration fixtures. Tests should assert stable facts, not printer formatting alone. Reuse the project's existing snapshot Markdown report infrastructure where suitable, with explicit update flags for intentional golden-file changes.

### 16.1 Local SSA and type independence

| Case | Setup | Must assert |
|---|---|---|
| `LocalEntryOnlyOnUse` | Function reads RDX, forwards untouched RCX through a CALL | Persistent entry RDX exists; RCX does not. |
| `TypeMetadataInvariant` | Same bytes with conflicting struct/param/return providers | Identical canonical local CFG/DFG. |
| `RegisterPartialOverwrite` | `mov al, 1` then read RAX | Resolver composes old bits + updated AL. |
| `EaxZeroExtends` | `mov eax, 1` then read RAX | Upper 32 bits are zero, not implicit entry. |
| `PhiByEdgeSlot` | Same predecessor block has two edges into one PHI block | PHI inputs retain distinct incoming edge IDs/slots. |
| `LoopPhi` | Loop body overwrites a local register | Fixed point/PHI correct; no infinite resolver recursion. |
| `ReadAfterWriteVsReadBeforeWrite` | One CFG arm initializes RCX before reading it | Correct MayReadInput and MustReadInput distinction. |
| `ReturnNotPrototypeDriven` | Different recovered return prototypes | Machine output/effect graph unchanged. |
| `UnknownCFGEdge` | Unrecovered BRANCHIND target | Explicit incomplete CFG; no fake exact guards. |

### 16.2 Call boundaries and transit

| Case | Setup | Must assert |
|---|---|---|
| `TransitRCX_A_B_C` | A defines RCX, B never reads/writes it locally, C reads it | Backward slice returns A's definition; B has **no** persistent RCX entry. |
| `MixedTransitAndTransform` | A defines RCX/RDX; B changes RDX; C reads both | Correct separate origins and ADD. |
| `CallClobberCannotLeakOldValue` | `rcx=100; call unknown; read rcx` | Value includes an unresolved call effect; cannot simply resolve to 100. |
| `KnownPreservingTargetRefinesEffect` | Resolve prior unknown CALL to proven RCX-preserving callee | Global query refines; local graph and IDs unchanged. |
| `MultipleTargetsJoin` | CALLIND with callee1 preserves RCX, callee2 overwrites | Guarded union/unknown output, not single target choice. |
| `ResidualIndirectTarget` | Two known candidates, target set not exhaustive | Residual unknown effect remains. |
| `TargetSetChangesBothWays` | Add and remove callee target | Version/caches update and widen/narrow correctly. |
| `TailcallStackSemantics` | JMP to callee, no pushed return PC | Tailcall mapping differs from normal CALL. |
| `SameCallsiteMultipleContexts` | Call under two mutually exclusive branches | Distinct guarded alternatives preserved. |
| `CrossReturnMismatch` | Two callers invoke same function | No impossible pairing of caller A's input with caller B's return continuation. |
| `MutualRecursionFixedPoint` | A↔B call cycle with one base effect | Terminates under summary domain and preserves effect. |
| `UnknownABIConservative` | Function uses nonstandard register inputs | Analysis does not incorrectly mark them unused due solely to Win64 fastcall heuristic. |

### 16.3 Stack and memory

| Case | Setup | Must assert |
|---|---|---|
| `Win64FifthArg` | Caller stores fifth arg at pre-call `RSP+0x20`; callee reads entry `RSP+0x28` | Maps same concrete bytes through CALL SP transform. |
| `StackFrameAdjustment` | B subtracts/recovers RSP, moves incoming slot to outgoing slot | Chained stack value resolves through actual moves. |
| `StackTransitNotAutomatic` | B does **not** copy A→B slot into B→C outgoing slot | Must **not** invent an implicit stack-argument forwarding edge. |
| `StackUnknownSP` | Stack pointer is computed dynamically | Resolver returns symbolic/unknown address, no made-up constant offset. |
| `AliasMayVsMust` | Two pointer expressions may alias | Memory read has conservative guarded candidates, not falsely exact store. |
| `CallMayWriteMemory` | Unknown CALL between STORE and LOAD | Memory read accounts for call effect. |
| `PointerChase` | `LOAD(LOAD(base+0x20)+8)` | Distinguishes pointer field +0x20 from pointee field +8. |
| `OverlappingFieldWrites` | Write 4 bytes then 2 overlapping bytes | Byte/bit slices and may-clobber state correct. |

### 16.4 Guards, discriminator recovery and contextual analysis

| Case | Setup | Must assert |
|---|---|---|
| `IfVehicleThenField` | `type==1` guards `LOAD(base+0x30)` | Exact guard and same-base evidence. |
| `IfPedElseIf` | `type==1`, else `type==2` | Proper edge polarity, conjunction and simplification. |
| `PhiConditionalValue` | Different field offsets/values by PHI edge | PHI alternative guard uses actual incoming CFG edge. |
| `SwitchDiscriminator` | Integer tag used by switch; indirect target table complete | Case guards preserved and default accounted for. |
| `IncompleteJumpTableGuard` | Some BRANCHIND targets unknown | Guard completeness is false/unknown. |
| `XZTwoCallerGuards` | Y calls X under `type==1`; Z calls X under `type==2` | X local guard stays TRUE; contextual evidence has both tags and distinct provenance. |
| `GuardWrongObject` | Y checks A.type but calls X(B) | Does not attach A's tag to B's field. |
| `GuardModifiedBeforeCall` | Unknown mutating call after tag check | Historical guard retained, current tag-value invariant unknown. |
| `GuardModifiedInsideCallee` | X writes `type` before field access | Does not assume call-entry type value persists as current memory. |
| `ContextSpecificXFields` | X branches internally on type, Y/Z constrain type differently | Compatible contexts filter internal alternatives without graph cloning. |
| `NestedTagHierarchy` | Two-level type/flags discriminator | Distinct nested guard predicates and field sets. |
| `CommonFieldNotInheritanceProof` | X accesses common offset under two tags | Emits shared-layout interpretation, **not** a proven class hierarchy. |
| `CallContextCycles` | Recursive X/Y graph | Bounded, memoized context processing with completeness marker. |

### 16.5 Incremental, persistence and scalability

| Case | Setup | Must assert |
|---|---|---|
| `IndirectResolveNoRebuild` | Add a new resolved target after graphs frozen | All local node/CFG/PHI IDs unchanged. |
| `SelectiveInvalidation` | Alter an unrelated call target | Unrelated cached queries and summaries stay valid. |
| `SnapshotConsistency` | Interleave target-revision publication and query | Query observes one coherent revision snapshot. |
| `PersistenceReload` | Save/load portable graphs and target registry | No native pointers, same logical results and deterministic IDs. |
| `UnknownNeverBecomesProvenNo` | Incomplete alias/callee/CFG analysis | Query never falsely reports definite absence. |
| `MillionNodeIndexedQueries` | Synthetic program with large number of functions/calls | Benchmark resolution and indexed traversal; record wall time, visited states, cache hit rates. |
| `QueryBudgetReportsIncomplete` | Exponential guard alternatives | Terminates with explicit truncation/unknown, no silent loss. |
| `BytecodeMutationRebuild` | Change body/branch target | New graph revision with correct invalidation and provenance remapping. |

### 16.6 Report generation

Each generated Markdown test report should include:

1. Input assembly or Low P-code and explicit CFG/ABI assumptions.
2. Full local materialized entries, operation/value IDs and PHI edge-slot mapping.
3. Call boundary tables and later target-link updates.
4. Selected `resolveValueAt`/memory query traces (including implicit entries).
5. Local vs effective `MayRead/MustRead/Unknown`, with termination policy.
6. Local and contextual guards with object bindings, alias certainty and provenance.
7. Expected and actual discriminator/field evidence, including alternative interpretations.
8. Completeness/budget diagnostics, cache invalidations, and measured query costs where relevant.
9. A diff against the previous golden report when explicitly updating snapshots.

Real compiled regression fixtures should exercise MSVC optimization levels, intrinsics, exception paths, switch lowering, stack realignment, tailcalls, inline assembly, indirect vtable calls and intentionally bad/unusual calling conventions.

---

## 17. Formal correctness and failure-mode checklist

**Separation and stability**

- [ ] Local SSA and CFG do not depend on user data types, source variable names or inferred prototypes.
- [ ] A newly discovered call target changes only interprocedural overlays/summaries, unless actual local CFG/machine evidence changed.
- [ ] Transit-only entry values are not materialized in local DFG.
- [ ] Implicit entries still have stable query-time semantic identities.
- [ ] No native pointer/create-index identity is persisted as a global graph ID.

**Machine-state soundness**

- [ ] Unknown calls cannot incorrectly preserve potentially clobbered values.
- [ ] Preserved vs maybe-changed vs definitely-changed registers are separate states.
- [ ] Partial-register writes have correct ISA-specific semantics.
- [ ] Normal CALL vs tailcall stack transforms are distinct.
- [ ] Unknown stack locations and pointer aliases remain conservative and explicit.
- [ ] A stack argument slot cannot magically pass through a normal intervening frame without a real data/memory relation.

**CFG/guard soundness**

- [ ] PHI operands correspond to unique CFG incoming edge occurrences and ordinals.
- [ ] Branch polarity comes from real edge/predicate semantics, not guessed slot positions.
- [ ] Unresolved CFG edges and unknown control effects degrade guard precision.
- [ ] Context disjunction is not misreported as a universal callee invariant.
- [ ] Historical tag checks are not mistaken for unchanged memory field values.
- [ ] The checked object's SSA/base identity is proven or explicitly uncertain relative to the callee object.

**Interprocedural correctness and speed**

- [ ] Indirect target sets can start empty, grow, shrink and retain residual unknown cases.
- [ ] Return edges match their originating call-site/continuation.
- [ ] Summary recursion terminates by finite-domain fixed point/widening.
- [ ] Global queries visit indexed relevant graphs, not every function by default.
- [ ] Query budgets explicitly signal incomplete results.
- [ ] Cache invalidation is versioned and reverse-dependency-aware.

**Interpretation quality**

- [ ] Shared guarded field access generates evidence for possible shared layout, not proof of inheritance.
- [ ] `MayDepend`, direct value dependence, control dependence and may-alias are distinguished.
- [ ] Multiple object layouts with coincident numeric offsets are not merged without object-binding evidence.
- [ ] Every recovered tag/field/class interpretation links to stable instruction, SSA, guard, context and call-chain provenance.

---

## 18. Architectural decisions that should not be compromised

1. **Local DFG = real local uses/defs; no eager universe of ABI entries.** Transit is a resolver capability, not a forest of dead nodes.
2. **One logical global graph = a virtual indexed view.** Independent local graphs are never physically pasted into one giant SSA graph.
3. **Unknown CALL = stable machine-effect barrier.** Discovering a prototype or callee never silently repairs a graph that had assumed the call was pure.
4. **Every machine-storage query is demand-driven.** Registers, stack bytes and abstract memory use the same general `resolveValueAt` concept, with specialized fast paths.
5. **CFG and DFG remain separately stored but jointly queryable.** Branch edges, PHIs and guards share immutable identities.
6. **Local guard ≠ contextual guard.** X can be locally unconditional yet only observed under `vehicle` and `ped` caller contexts.
7. **Contextual guards require object binding and memory-stability reasoning.** A tag checked on a different or mutated object must not become a class discriminator fact.
8. **Candidate CALLIND targets never imply completeness by default.** Keep residual unknown effects until exhaustiveness is demonstrated.
9. **May/unknown/negative certainty must be explicit.** Never mistake “not materialized in SSA” for “proven unused.”
10. **Evidence first, type interpretation later.** Recovered `Entity`, `Vehicle`, `Ped`, `PhysicsObject` and class hierarchy labels are interpretations, not inputs to the canonical IR.

The most important deliverable is the following behavior:

```text
1. Build X, Y and Z independently from machine code.
2. X has only entries its own machine operations use.
3. Y and Z have CALL boundaries; their targets may be unknown initially.
4. Resolve both boundaries as calls to X at any later point.
5. Query a LOAD/STORE in X.
6. Use incoming-call indexes to find Y and Z.
7. Resolve exactly the required X input values from Y/Z on demand.
8. Translate Y/Z's call-site guards into X's object context.
9. Discover `type == 1` and `type == 2` as distinct contextual evidence.
10. Group same-object compatible accesses to propose shared/variant layout.
11. Do not rebuild X/Y/Z's canonical SSA or CFG.
12. Traverse the virtual global DFG efficiently in either direction.
```

---

## 19. References and provenance

### Supplied repository materials (primary implementation basis)

- **“How the Decompiler Builds High P-Code, SSA, and CFG”** — attached document. Its sections on `FlowInfo`, `Heritage::heritage`, `guardCalls`, PHI incoming-slot mappings, `INDIRECT`, and post-action transformations are the concrete basis for the Ghidra adaptation decisions above.
- **`PROJECT_OVERVIEW.md`** — supplied ReCode backend overview. Used for proposed placement across `core`, `services`, `runtime`, event/projection and RPC layers; not evidence that the new interprocedural service already exists.

### External semantic references (supporting, not descriptions of ReCode implementation)

- Ghidra, **P-Code Operation Reference** — especially raw `CALL`/`CALLIND`/`RETURN` behavior and later logical argument annotations: https://ghidra.re/ghidra_docs/languages/html/pcodedescription.html
- Ghidra, **Additional P-CODE Operations** — `MULTIEQUAL` and `INDIRECT`: https://ghidra.re/ghidra_docs/languages/html/additionalpcode.html
- Ghidra, **P-Code Reference Manual**: https://ghidra.re/ghidra_docs/languages/html/pcoderef.html
- Microsoft, **x64 Calling Convention** — register positions, shadow space, stack arguments and volatile registers: https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention
- LLVM, **MemorySSA** — example of a conservative memory-version/alias-query analysis, and its limitations: https://llvm.org/docs/MemorySSA.html

### How to interpret this design

- The attached Ghidra guide establishes existing port mechanics; this document's service structure, resolver interfaces, summary lattice, guard propagation, evidence model and test gates are **new design proposals**.
- The design intentionally describes precision limits as `may`, `unknown`, alias uncertainty, target residuals and guard completeness rather than claiming perfect static knowledge.
- If a Ghidra native hook cannot be cleanly extracted from the universal pipeline, **prioritize the independent semantics** over superficial code reuse.
