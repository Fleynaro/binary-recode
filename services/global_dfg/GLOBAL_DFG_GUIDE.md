# Global DFG Service: Architecture, Queries, and API

This guide describes the current standalone Global DFG service as implemented in this repository. It focuses on the
service contract and query semantics: how one function's Low P-code becomes an isolated DFG/CFG, how call boundaries
connect those graphs at query time, and how bounded traversals preserve path and caller context.

The service is a machine-level analysis component. It does not consume decompiler High P-code, infer source-language
types, or merge all functions into one persistent SSA graph. Call edges are a versioned overlay over immutable
function-local graphs. The main implementation is in [the graph builder](src/global_dfg_builder.cppm) and
[the service/query engine](src/global_dfg_service.cppm); their portable public contract is
[core/contracts/global_dfg.cppm](../../core/contracts/global_dfg.cppm).

## Contents

- [Mental model](#mental-model)
- [Inputs and local graph construction](#inputs-and-local-graph-construction)
- [What isolation means](#what-isolation-means)
- [Call boundaries and target discovery](#call-boundaries-and-target-discovery)
- [Resolving values across a call](#resolving-values-across-a-call)
- [Stack, registers, calling conventions, and machine effects](#stack-registers-calling-conventions-and-machine-effects)
- [Memory and globals](#memory-and-globals)
- [Forward and backward traversal](#forward-and-backward-traversal)
- [Input-use and preservation summaries](#input-use-and-preservation-summaries)
- [Other service queries](#other-service-queries)
- [Using the API](#using-the-api)
- [Revisions, concurrency, persistence, and telemetry](#revisions-concurrency-persistence-and-telemetry)
- [Precision boundaries](#precision-boundaries)
- [Integration examples](#integration-examples)
- [Source map](#source-map)

## Mental model

The service has two layers:

1. **Local graph layer.** The builder turns one `GlobalDfgFunctionInput` into one immutable `GlobalDfgLocalGraph`. Its
   operations, SSA values, basic blocks, CFG edges, local memory facts, guards, and IDs belong to that function and
   graph revision.
2. **Interprocedural query layer.** The service keeps candidate call targets and reverse-caller indexes separately.
   A query follows those links, asks each local graph to resolve machine state at the boundary, and returns typed
   cross-function relationships. It never splices a callee's SSA IDs into the caller's local graph.

```mermaid
flowchart LR
    InputA["Low P-code snapshot: function A"] --> BuilderA["Local graph builder"]
    InputB["Low P-code snapshot: function B"] --> BuilderB["Local graph builder"]
    BuilderA --> GraphA["Immutable local graph A"]
    BuilderB --> GraphB["Immutable local graph B"]
    GraphA --> Index["Versioned call-target overlay<br/>and reverse caller index"]
    GraphB --> Index
    Index --> Query["Bounded resolver or slice query"]
    GraphA --> Query
    GraphB --> Query
    Query --> Result["Guarded values, typed edges,<br/>provenance, completeness, revisions"]
```

For a single call, the virtual path can look like this. The `CALL` operation belongs to A, the entry and return
definitions belong to B, and A's call-effect value is created in A only when a later local read demands it.

```mermaid
flowchart LR
    Aarg["A: value in RCX"] -->|call_argument_binding| Bentry["B: entry RCX or virtual entry"]
    Bentry --> Bop["B: Low P-code computation"]
    Bop --> Bret["B: RAX definition at exit"]
    BCall["A: CALL operation"] -. "call target / return relay" .-> Bentry
    BCall --> Aeffect["A: demanded call-effect RAX"]
    Bret -->|call_effect| Aeffect
    Aeffect --> Ause["A: later read of RAX"]
```

The dotted relation means the call operation selects a possible callee. Data binding and returned-state resolution
are query results: they are not prebuilt cross-function SSA use-def links.

## Inputs and local graph construction

### Input contract

`GlobalDfgFunctionInput` contains the stable function identity, decoded instructions carrying their original Low
P-code operations and flow facts, optional recovered local successors, a body revision, a CFG-completeness flag, and
optional machine-effect and ABI profiles. Low P-code and decoded flow are the semantic input. The service does not
read function source, decompiler types, or report sketches. See
[`GlobalDfgFunctionInput`](../../core/contracts/global_dfg.cppm#L91) and
[`GlobalDfgServiceOptions`](../../core/contracts/global_dfg.cppm#L109).

The builder validates and orders the machine snapshot, then performs the following work in order:

1. Build local basic blocks and exact CFG edge occurrences from instruction flow plus `explicit_successors`.
2. Compute reachability, dominators, dominance frontiers, terminating-path post-dominators, and control-dependence
   indexes. Missing targets, divergence, and cycles that invalidate the terminating-path model remain marked as
   incomplete rather than being treated as normal exits.
3. Snapshot original Low P-code operations. It does not append source-prototype operands such as invented `RETURN`
   values.
4. Identify opaque call boundaries, then allocate call-effect barriers only for storage that a reachable later
   local read can observe before a definite overwrite.
5. Create sparse SSA links: constants, demanded local-entry values, operation outputs, edge-indexed PHIs, and
   explicitly profiled register compositions. Entry values are demand driven; there is no eager list of every
   possible register or stack byte.
6. Index LOAD/STORE facts and compact memory predecessors; derive local guards and local input-use summaries; publish
   indexes for queries.

The pipeline is visible in [`LocalGraphBuilder::run`](src/global_dfg_builder.cppm#L123), CFG construction in
[`build_cfg`](src/global_dfg_builder.cppm#L318), call boundary construction in
[`build_call_boundaries`](src/global_dfg_builder.cppm#L834), call effects in
[`add_demanded_call_effects`](src/global_dfg_builder.cppm#L950), sparse SSA in
[`build_ssa_links`](src/global_dfg_builder.cppm#L1245), and memory indexing in
[`build_memory_index`](src/global_dfg_builder.cppm#L1340).

### Local DFG and CFG are related but distinct

- A **DFG value** represents a constant, a Low P-code definition, an entry-origin storage value, a PHI, a register
  composition, a memory result, an unknown, or a demanded call effect. An operation lists the SSA IDs used by its
  original Low P-code inputs and its output, if any.
- A **CFG edge** is one exact control-flow occurrence. Two edges from the same source to the same destination can
  remain distinct and carry different branch polarity or switch-case facts. A PHI keeps an incoming slot per exact
  edge ID, so parallel branch paths do not collapse into one predecessor.
- **Control dependence** is indexed separately from value dependence. A branch predicate can control whether an
  operation executes without supplying the bits consumed by that operation.

```mermaid
flowchart TD
    Cond["branch condition"] -->|CFG: taken| Left["left definition: 0x11"]
    Cond -->|CFG: not taken| Right["right definition: 0x22"]
    Left -->|incoming edge e1| Join["PHI with slot e1"]
    Right -->|incoming edge e2| Join
    Join --> Use["consumer operation"]
    Cond -. "control dependence" .-> Use
```

The corresponding contract records are [`GlobalDfgOperation`](../../core/contracts/global_dfg.cppm#L272),
[`GlobalDfgCfgEdge`](../../core/contracts/global_dfg.cppm#L322),
[`GlobalDfgValue`](../../core/contracts/global_dfg.cppm#L246), and
[`GlobalDfgControlDependency`](../../core/contracts/global_dfg.cppm#L310). The diamond integration case checks exact
PHI edge identity in [`DiamondJoinUsesExactIncomingEdgePhi`](tests/global_dfg_integration_tests.cppm#L1618).

## What isolation means

Isolation is an identity and mutation boundary:

- Every node reference contains a `FunctionKey`, that graph's `graph_version`, a function-local numeric ID, and a
  flag distinguishing operation IDs from value IDs. Numeric ID `17` in A is unrelated to numeric ID `17` in B.
- `GlobalDfgLocalGraph` is published as `shared_ptr<const ...>`. A query can share it safely; a function body update
  builds and publishes a replacement graph revision.
- Building or replacing a function does not graft caller values into callee SSA or callee definitions into caller
  SSA. The caller's call boundary remains opaque locally. Query-time results carry cross-graph provenance instead.
- Target discovery is independently mutable. Publishing a new target set changes the target snapshot and reverse
  caller index but does not rebuild either local graph.
- The same register or stack offset in two functions is only the same *kind of machine storage*. It becomes a data
  relation only if a specific call boundary and state query prove the mapping.

This design allows an analyzer to add an indirect target later, after graphs already exist, and allows one function
to have multiple call contexts without cloning its local graph. It also prevents one caller's guards or argument
values from contaminating another caller's local facts.

```mermaid
flowchart TB
    subgraph A["Function A, graph revision 4"]
        A1["value ID 12"]
        A2["CALL ID 17"]
    end
    subgraph B["Function B, graph revision 9"]
        B1["entry value ID 12"]
        B2["RAX definition ID 17"]
    end
    A2 -. "overlay selects B" .-> B1
    A1 -. "query-proven argument binding" .-> B1
    B2 -. "query-proven return relation" .-> A2
```

The node/version contract is [`GlobalDfgNodeRef`](../../core/contracts/global_dfg.cppm#L210) and the immutable graph
bundle is [`GlobalDfgLocalGraph`](../../core/contracts/global_dfg.cppm#L443). The service publication path replaces a
graph atomically and invalidates overlays tied to the replaced call sites in
[`build_function`](src/global_dfg_service.cppm#L551).

## Call boundaries and target discovery

### Every call remains a local effect boundary

The builder records direct `CALL`, `CALLIND`, and modeled tail-transfer boundaries even if the target is unresolved.
Each boundary stores its owning Low P-code operation, before/after point, transfer kind, static direct target when
present, and a stable call-site ID. Its ID is tied to the caller identity/revision and machine instruction plus
Low-P-code ordinal; clients should obtain it from the installed graph rather than construct it.

Direct constant targets can be connected when their entry address matches a graph in the service. A client can
publish external knowledge for an indirect or otherwise unknown transfer in either of two forms:

- `update_call_targets(call_site, candidate FunctionKey values, residual_unknown_target)` when graph identities are
  already known.
- `update_call_targets_at(caller, transfer instruction address, candidate entry addresses,
  residual_unknown_target)` when an external analysis knows addresses before function bodies are installed.

One transfer can have any number of candidate functions. Address candidates are retained while their graph bodies
are missing and become function candidates when matching graphs are built. `get_call_targets` exposes the current
coherent list, whether it came from an explicit overlay, whether an unknown remainder remains, and its version.

`residual_unknown_target = false` is a strong statement: the candidate set is exhaustive. Keep it `true` if analysis
cannot rule out another target or an unknown effect. A residual target preserves an explicit Unknown alternative in
queries. The address-based integration fixture verifies two candidate functions and their distinct effects in
[`IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth`](tests/global_dfg_integration_tests.cppm#L3555) and its
[generated report](tests/reports/interprocedural/IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth.md).

A terminal indirect branch with no recovered local successors can be classified as a tail transfer, because it
does not create a normal return continuation. A branch with explicit local jump-table successors remains local CFG
flow. See [`GlobalDfgCallKind`](../../core/contracts/global_dfg.cppm#L183) and boundary discovery in
[`build_call_boundaries`](src/global_dfg_builder.cppm#L834).

### Call graph versus data-flow graph

The target overlay answers “which functions may this operation enter?” It does not by itself answer “which argument
value reaches the callee?” or “which value comes back?” The data relation is resolved for a requested storage range,
from a specific call-site pre/post state, against the same target snapshot. That distinction matters for indirect
calls: every candidate gets its own guarded branch and a residual branch may remain.

```mermaid
flowchart LR
    Site["one CALLIND in dispatcher"] -->|target(fast_path)| Fast["fast_path graph"]
    Site -->|target(slow_path)| Slow["slow_path graph"]
    Site -. "residual unknown, if not exhaustive" .-> Unknown["unknown target effect"]
    Arg["caller RCX value"] -->|candidate-specific binding| FastIn["fast_path RCX entry"]
    Arg -->|candidate-specific binding| SlowIn["slow_path RCX entry"]
    FastOut["fast_path RAX result"] -->|target guard| Effect["caller RAX call effect"]
    SlowOut["slow_path RAX result"] -->|target guard| Effect
```

Target overlay operations and snapshots are implemented in [`update_call_targets`](src/global_dfg_service.cppm#L672),
[`update_call_targets_at`](src/global_dfg_service.cppm#L720), and
[`get_call_targets`](src/global_dfg_service.cppm#L800).

## Resolving values across a call

The core boundary queries are:

- `resolve_call_input(call_site, callee_location)` asks what value the callee would observe at entry in the requested
  register, stack slice, or memory-content range. Resolution begins from the **caller's state immediately before**
  that operation.
- `resolve_call_output(call_site, caller_location)` asks what value is present after the call in the requested
  caller storage or memory range. Resolution is target-specific and uses the callee's reachable exits, ABI return
  rules, preservation summaries, and explicit unknown effects as applicable.

Both return guarded alternatives and provenance rather than a single guessed answer. Alternatives may be constants,
graph values, symbolic entry values, memory fragments, or explicit unknowns. A successful `Result` can still contain
`has_unresolved_remainder == true`: that is a sound query result with incomplete knowledge. A failed `Result` means
the requested graph/call/node is invalid or absent. Callers should handle these two cases separately.

Standalone call-boundary snapshots, target queries, and `resolve_call_input`/`resolve_call_output` calls emit one
detailed span by default. A high-volume batch caller may set
`GlobalDfgQueryPolicy::aggregate_call_boundary_query_telemetry` to suppress those per-call spans and nested cold
graph-body reload/body-store spans only when it emits an enclosing batch span and aggregate query/outcome counters;
query behavior, storage behavior, and returned provenance are unchanged. Standalone body-store operations remain
detailed by default.
Class Recovery switches to this mode for builds containing more than 256 call boundaries and reports the selected
mode and pointer-formal query count on its aggregate telemetry.

Each call-output alternative also carries `call_context_guards`, a list of exact call-site IDs and the caller CFG
predicate that selected each invocation. This structured context remains available when the combined display `guard`
must stay `unknown` because a callee effect or alias is unresolved. An incomplete caller CFG records an explicit
unknown invocation predicate and keeps the overall result partial. Consumers can therefore distinguish two calls to
the same static callee without turning an uncertain memory relation into an exact one.

### Input example: RCX through A to B

If A writes `RCX = 7` and calls B, a query of B's entry `RCX` at that call can resolve to A's SSA value (and then to
constant 7 if a value query is made at the defining point). If B reads RCX without a prior local write, its graph
contains a demanded local-entry value. The service binds that entry to A's *pre-call* state. If B merely passes the
same RCX through to C, the binding remains symbolic at B and a later traversal/query can continue through B's call.

```mermaid
flowchart LR
    Adef["A: RCX = 7"] -->|call_argument_binding| Bentry["B: incoming RCX"]
    Bentry -->|call_argument_binding| Centry["C: incoming RCX"]
    Centry --> Cuse["C: multiply/add uses RCX"]
```

No explicit `COPY RCX, RCX` is required in B to make this transit visible. That entry can remain virtual in B's local
graph; the call operation is used as the concrete relay in a slice. The three-function register case documents this
in [`TransitRegisterAcrossThreeFunctions`](tests/global_dfg_integration_tests.cppm#L441) and
[its report](tests/reports/interprocedural/TransitRegisterAcrossThreeFunctions.md).

If the target set is exhaustive, every candidate graph is installed with an ABI profile, and every profile excludes
the requested register as an argument, the resolver does **not** bind an unrelated caller value as a formal
argument. It returns an explicit unknown boundary alternative, because hand-written code can still read non-ABI
machine state. A missing candidate body, a residual target, or a candidate without a profile prevents that global
exclusion proof. Thus “local must read RBX” describes B's own machine operations, while “RBX is not a convention
argument” describes a proven A-to-B boundary mapping; these facts are not contradictory.

### Return example: C computes, B forwards, A reads

If C computes `RAX = input + 1`, B calls C and returns without copying RAX, and A reads RAX after calling B, a
call-output query on A's call to B can resolve the child result through B's exit state. The resolver does not need a
fictional local `COPY RAX, RAX` in B. A traversal can show C's definition, B's call instruction as a concrete relay,
and A's demanded call-effect/consumer. This is covered by
[`TransitiveRaxReturnAcrossThreeFunctions`](tests/global_dfg_integration_tests.cppm#L602) and
[its report](tests/reports/interprocedural/TransitiveRaxReturnAcrossThreeFunctions.md).

For a volatile location that the ABI does not use for return, the service will not label an arbitrary callee write as
a returned value when that convention profile is available. A callee-preserved location instead resolves to the
caller's pre-call value if preservation is proven. If the function has no convention profile, the service retains
the broader machine-state query behavior and may inspect callee exits; this is useful when the calling convention is
unknown, but it creates more possible relations.

### Multiple call sites and multiple target alternatives

The call-site ID is part of query identity. Two calls to the same callee are not interchangeable: each has its own
pre-call values, guards, and continuation. Similarly, each indirect candidate contributes its own target guard.
Unreachable callee exits do not contribute returned values. Missing candidate bodies, residual targets, a partial
CFG, or a depth/state budget add an explicit incomplete reason rather than a fabricated concrete definition.

## Stack, registers, calling conventions, and machine effects

The API separates two kinds of profile because they answer different questions.

| Profile | Contract field | What it describes | Typical use |
|---|---|---|---|
| ABI argument/return map | `calling_convention_profile` | Logical argument positions/classes mapped to exact register slots; return classes/registers; stack argument start, alignment, shadow area, preserved ABI registers | Decide whether RCX/XMM1/RAX/etc. can be an argument or return for this function |
| Machine effect map | `effect_profile` | Stack-pointer storage, return-address width, storage preserved/volatile across calls, and partial-register write-composition rules | Translate raw stack coordinates and explain machine-state effects |

The calling-convention profile can be service-wide through `GlobalDfgServiceOptions` or per function through
`GlobalDfgFunctionInput`; the per-function value wins and is captured in that graph revision. The machine-effect
profile is attached to function input and is required for exact SP-relative stack-boundary mapping. The type
definitions are [`GlobalDfgMachineEffectProfile`](../../core/contracts/global_dfg.cppm#L43) and
[`AbiCallingConventionProfile`](../../core/domain/abi_calling_convention.cppm#L36).

For Microsoft x64, the current factory constructs the resolved convention map from a processor register-storage
resolver. It models positional RCX/RDX/R8/R9 and scalar-float XMM0-XMM3 alternatives, RAX/XMM0 return classes,
32-byte shadow space, first stack argument at callee-entry `RSP + 0x28`, 16-byte vector arguments indirectly, and
the callee-preserved register ranges supplied by the resolver. See
[`make_microsoft_x64_abi_profile`](../../core/domain/abi_calling_convention.cppm#L131) and the six-argument
[integration test](tests/global_dfg_integration_tests.cppm#L1699).

### Stack argument coordinate translation

For an ordinary call, the machine pushes an 8-byte return address before the callee begins. If there is no caller
stack adjustment, the Win64 fifth argument at callee-entry `[RSP + 0x28]` therefore maps to the caller's pre-call
`[RSP + 0x20]`. In the general case the caller's pre-call RSP displacement from its own entry is also included:

```text
caller-entry-relative address
  = caller pre-call RSP delta
  + callee-entry stack offset
  - normal-call return-address width
```

The service derives the caller SP delta from Low P-code at the call site. It accepts only a statically established
profile and supported exact expressions (constant `COPY`, `INT_ADD`, `INT_SUB`, and PHI alternatives that agree).
For tail transfers, it reuses the existing continuation and does not subtract another return-address width. It can
then map a callee stack LOAD to caller STORE content, including raw Low P-code memory accesses. If stack arithmetic,
memory space, alias, or write coverage is ambiguous, it returns Unknown/partial.

```mermaid
flowchart LR
    CallerStore["A: STORE [entry RSP + 0x20] = fifth_arg"] --> Call["CALL: pushes 8-byte return address"]
    Call --> CalleeLoad["B: entry RSP + 0x28 LOAD fifth_arg"]
    CallerStore -. "resolved by call-input stack mapping" .-> CalleeLoad
```

An incoming stack range that falls in local frame space can be resolved through the caller's memory contents at a
negative entry-relative displacement. It is not wrapped into a large unsigned stack offset. Reused RBP frame aliases
and exact SP-relative STORE/LOAD behavior have focused boundary tests. Relevant code is
[`resolve_call_input_locked`](src/global_dfg_service.cppm#L3662),
[`current_stack_delta_locked`](src/global_dfg_service.cppm#L3617), and
[`stack_expression_delta_locked`](src/global_dfg_service.cppm#L3487).

### Register slices and preservation

Storage is byte-addressed, so a query for a four-byte subregister is not silently widened to an eight-byte parent.
If a machine profile supplies an exact write rule, the builder can compose a full register result from written and
preserved bytes (or zero-extended high bytes). Without that rule, partial-register composition stays conservative.
This is especially important for AL/EAX/RAX and XMM lane slices.

Calling-convention preservation and the machine effect profile can suppress impossible call outputs and carry known
preserved caller state across calls. A known convention can also exclude a non-argument register from formal input
binding. It does not make a local read disappear: the local graph still records the raw operation and its entry read.
See [the profile-driven ABI integration case](tests/global_dfg_integration_tests.cppm#L1699), which intentionally
reads RBX in the callee but confirms that it is not bound as an ABI parameter and is not treated as an ABI return.

## Memory and globals

Low P-code `LOAD` and `STORE` operations remain explicit local operations with separate address and content roles.
The memory index keeps each access's byte width, address space, normalized symbolic base/offset when simple pointer
arithmetic is recognized, and compact predecessor links to earlier may-reaching accesses. It does not write one
stored edge for every historical access. A query follows that predecessor chain and checks alias candidates within
its budget.

`GlobalDfgLocation` distinguishes:

- a value held in a register/stack/other storage range (`memory_contents == false`); and
- bytes read at a memory address (`memory_contents == true`), with an address space and either an absolute
  `const`-space address or a symbolic `memory_base` plus signed `memory_offset`.

A call-input query for a global-memory address can resolve a caller STORE into the callee LOAD when the address,
width, and memory space match. A query for a stack argument uses the same memory-content mechanism when raw Low P-code
expresses the argument with STORE/LOAD. A pointer field can be queried as an offset from a symbolic base, but the
service does not infer arbitrary object identity or all aliases.

When recursive memory resolution crosses a loop that contains a known direct call, the resolver may carry an exact
register value through that repeated call if the complete target set agrees that the entire queried slice is
callee-preserved and is not a return slot. This lets an object receiver remain address-bindable across repeated calls
without unrolling the loop. The proof is limited to that register value: the caller's incomplete loop guard and the
call's repeated memory writes remain visible as uncertainty in the memory result.

For call output, exact callee write fragments can be composed with caller pre-call bytes that remain untouched.
Fragments are address ordered and preserve their source `GlobalDfgNodeRef`; they are not reinterpreted as an
endianness-sensitive integer or float by the resolver. Composition is bounded to 4096 bytes. A residual target,
unknown write, dynamic alias, or missing byte keeps an explicit unknown remainder.
The caller's exact CFG condition is retained per call site in `GlobalDfgInvocationGuard`, independently of the memory
map guard. This matters when one helper is called by several guarded paths: its byte fragments stay linked to the
correct invocation, while an Unknown effect remains visibly Unknown.

The exact local record types are [`GlobalDfgMemoryAccess`](../../core/contracts/global_dfg.cppm#L346),
[`GlobalDfgMemoryComponent`](../../core/contracts/global_dfg.cppm#L373), and
[`GlobalDfgLocation`](../../core/contracts/global_dfg.cppm#L515). Memory tests include
[`OverlappingCalleeStoresComposeCallerMemoryBytes`](tests/global_dfg_tests.cppm#L2106),
[`GlobalMemoryInputResolvesFromCallerStore`](tests/global_dfg_tests.cppm#L2756), and
[`PointerChaseResolvesPointerFieldAndPointeeField`](tests/global_dfg_tests.cppm#L2299).

## Forward and backward traversal

### Public operation

`forward_slice(origin, policy)` follows consumers from a value or operation. `backward_slice(origin, policy)` follows
the definitions and machine-state origins that the selected node depends on. The origin carries the owning function,
local ID, value-versus-operation bit, and optionally the graph version. The service returns:

- stable function/revision-scoped nodes;
- typed edges, each with a path guard, proof certainty, and the exact outer-to-inner call-site chain that selected it;
- guarded resolver alternatives and provenance;
- visited-state count, target snapshot version, and an explicit incomplete marker/reason.

An edge always uses **semantic data-flow direction**: `dependency -> dependent`, even when the query is walking
backward. So a backward slice starting at a use returns an edge from its definition to that use; the visited order is
opposite to the arrow shown in Mermaid.

```mermaid
flowchart LR
    Definition["definition: supplies the bits"] -->|semantic value_def_use edge| Consumer["consumer: depends on the bits"]
    Consumer -. "backward_slice visits toward the origin" .-> Definition
    Definition -. "forward_slice visits toward consumers" .-> Consumer
```

Important edge categories include local def-use, exact PHI incoming edge, address dependence, memory contents, control
dependence, call-argument binding, call effects/return continuation, possible or exact alias, and unknown external
relations. Constant-address `LOAD` and `STORE` operations in unrelated functions pass through a shared
`GlobalDfgGlobalMemoryLocation` vertex. Its range groups transitively overlapping accesses, while each incident edge
keeps the exact intersecting bytes and May certainty. A `GlobalDfgSliceOrigin` can name that global-memory vertex
directly: backward traversal reaches possible writers, and forward traversal reaches possible readers. Both preserve
the unknown execution-order frontier because the service does not infer when unrelated functions execute. The public
edge vocabulary is [`GlobalDfgEdgeKind`](../../core/contracts/global_dfg.cppm#L135); slice records are
[`GlobalDfgSliceEdge`](../../core/contracts/global_dfg.cppm#L615) and
[`GlobalDfgSliceResult`](../../core/contracts/global_dfg.cppm#L629).

### State and call-context matching

The traversal is an indexed worklist over normalized states, not a recursive walk that clones function graphs. For
one selected direction, each state carries the function, node or virtual entry storage, path guard, call depth,
matched call frames, and (where needed) a concrete relay anchor. The visited key includes those context dimensions.
That keeps two different callsites, targets, or guarded alternatives separate until their state really matches.
Global-memory states additionally carry their shared byte range and the local function already represented on the
incoming edge, so expansion does not invent same-function memory flow around the local memory resolver.

When a forward slice crosses an argument boundary, the service resolves the callee entry storage using the caller's
pre-call state. It checks that this value is actually the value at the call point, so a definition created after a
call cannot flow backward in time into that call's argument. If the callee input is untouched locally, it can carry a
virtual entry state through another call without allocating a fake SSA copy.

When a backward slice reaches a callee entry, the reverse caller index supplies callers. In a slice that entered via
a particular callsite, the saved frame allows it to unwind only that matching callsite and target. A traversal begun
at an uncontextualized callee entry may report all installed callers. Likewise, when a returned definition flows
back to its caller continuation, the callsite and selected target must match. This prevents a value returned through
one invocation from being connected to another invocation of the same function.

```mermaid
flowchart LR
    C1["caller A: callsite 1"] -->|frame: site 1 / target B| B["shared local graph B"]
    C2["caller A: callsite 2"] -->|frame: site 2 / target B| B
    B -->|return while frame is site 1| R1["resume only at callsite 1"]
    B -->|return while frame is site 2| R2["resume only at callsite 2"]
```

### Virtual entry and transit-only values

Local entry values are created only when the function's Low P-code consumes them. If a function only forwards an
incoming storage slice to a child, there may be no persistent SSA value for that entry. Traversal still crosses it:
the query carries the exact storage symbolically and displays the caller's CALL operation as the concrete relay node.
This preserves the “no artificial self-copy” property while returning graph edges whose endpoints are backed by
real nodes. The result's node list is kept closed over every emitted edge endpoint.

### Branches, loops, guards, and completeness

The traversal explores each indexed use/definition and every mapped target alternative that can carry the selected
storage. PHI branches keep their exact incoming edge and guard. Local operation guards remain separate from
caller-specific guard accumulation. When a loop back-edge is crossed, the path guard is widened to a stable unknown
loop marker so repeated iterations cannot grow a new Boolean expression forever. A missing guard, ambiguous call
context, unresolved target, unknown alias, unsupported relation, or exhausted state/call-depth/alias budget marks
the slice incomplete.

Common incomplete reasons include `visited_state_budget`, `call_depth_budget`, `no_caller_for_implicit_entry`,
`call_context_mismatch`, `unknown_memory_effect`, `residual_call_target`, and `slice_loop_guard`. Incomplete means
“the returned nodes/edges are the explored portion under this policy”; it must not be read as a proof that other
paths do not exist. `maximum_visited_states`, `maximum_call_depth`, and memory alias/pointer budgets are part of
[`GlobalDfgQueryPolicy`](../../core/contracts/global_dfg.cppm#L530).

The public entry points and the indexed state machine are
[`backward_slice`](src/global_dfg_service.cppm#L1360),
[`forward_slice`](src/global_dfg_service.cppm#L1381), and
[`slice_locked`](src/global_dfg_service.cppm#L5047). Reports exercise transit, return, recursion, XMM lane, indirect
multi-target, and stack-argument paths; see the [integration report catalog](tests/README.md#global-dfg-tests).

## Input-use and preservation summaries

`local_may_read_input(function, storage)` asks only whether this function's own reachable Low P-code consumes the
original entry bits for that storage range. It is independent of call targets. `effective_may_read_input` composes
that fact over the current candidate call graph: a wrapper that only forwards RCX can be classified by whether a
reachable child reads RCX, even if the wrapper has no local RCX use node.

`GlobalDfgProofState` means:

| State | Meaning |
|---|---|
| `must` | Under the documented exit policy, every modeled path consumes the input before it exits or diverges while preserving it. |
| `may` | At least one modeled path consumes it, but there is a path that can avoid consuming it. |
| `proven_no` | Complete modeled paths show no consumption. |
| `unknown` | Missing CFG/call/alias facts or a budget prevent a sound yes/no result. |

The exit policy includes reachable return, terminal, incomplete, and divergent paths. Thus an infinite loop that never
reads an input prevents a `must` proof. Effective input propagation uses a finite monotone worklist over call cycles;
missing graph bodies and residual targets remain Unknown. Register preservation uses a finite descending worklist:
a recursive group with no local clobber can converge to “preserves”, while one member's clobber propagates through
the callers. The implementation and revision-keyed cache live in
[`effective_input_locked`](src/global_dfg_service.cppm#L4923) and
[`target_preserves_storage_locked`](src/global_dfg_service.cppm#L3979).

These summaries serve different questions. “Does this function locally read RBX?” can be `must`; “is RBX an argument
under this ABI?” can still be no. “Does some transitive callee read a value passed in RCX?” may be yes even though a
transit wrapper never materializes a local RCX entry node.

## Other service queries

| API | Purpose |
|---|---|
| `get_local_graph` | Obtain an immutable local graph, optionally requiring a specific graph revision. |
| `resolve_value_at` | Resolve register, stack, or memory-content state immediately before/after one operation. |
| `get_local_guard` | Read a function-local path condition without importing caller context. |
| `find_contexts_of_access` | Walk reverse callers for a memory access, retaining caller guards and separately reporting the local access guard and object-binding certainty. |
| `analyze_discriminator` | Return type-free evidence that candidate object storage is compared against tag constants; it does not name a C++ class or hierarchy. |
| `save_portable_snapshot` / `load_portable_snapshot` | Encode raw function snapshots plus target overlays and atomically rebuild them in another service instance. |
| `remove_function` | Remove one graph and update call/reverse-caller indexes. |
| `lease_local_graph` | Acquire a move-only immutable body handle under the configured concurrent explicit-lease limit; scope exit returns the permit. |

`find_contexts_of_access` understands a bounded subset of same-object equality/inequality tag conditions, reports
compatible/incompatible/unknown caller contexts, and does not rewrite the callee's local guard. General Boolean
reasoning is outside its current scope. `analyze_discriminator` is intentionally lower-level evidence. A test-only
[simple class-recovery example](tests/simple_class_recovery/README.md) demonstrates how a client may combine that
evidence with graph queries; it is not part of the Global DFG production API.

## Using the API

The service is created through `make_global_dfg_service` and returned as the backend-independent
`IGlobalDataFlowService` contract. The module also exports the concrete `GlobalDataFlowService` alias for direct
construction in focused tests. Create one service per analysis/project state and give it function snapshots as the
decoder/provider supplies them.

```cpp
import recode.service.global_dfg.function_body_store;

using namespace recode::core::contracts;
using recode::services::global_dfg::make_global_dfg_service;
using recode::services::global_dfg::FileGlobalDfgFunctionBodyStore;

GlobalDfgServiceOptions options;
options.default_calling_convention_profile = resolved_abi_profile; // optional
// body_repository_path is supplied by the owning project/session configuration.
options.function_body_store = std::make_shared<FileGlobalDfgFunctionBodyStore>(body_repository_path); // optional
auto service = make_global_dfg_service(options);

// input_a and input_b contain function identities, decoded instruction flow,
// canonical Low P-code, and any exact machine-effect facts available.
auto graph_a_result = service->build_function(input_a);
auto graph_b_result = service->build_function(input_b);
if (!graph_a_result || !graph_b_result) {
    // Surface the typed diagnostic to the caller; do not publish a partial graph.
}
const auto& graph_a = **graph_a_result;

// Obtain the stable site from the built local graph. It belongs to A's revision.
const auto& call = graph_a.call_boundaries.front();
auto targets = service->update_call_targets(call.id, {input_b.function.key}, false);

// Query B's incoming register at the A -> B boundary. A successful result may
// still have has_unresolved_remainder set if another target/effect is possible.
auto incoming = service->resolve_call_input(
    call.id, GlobalDfgLocation{rcx_storage, false, {}});

// Resolve a selected local operation/value in either direction.
auto local_state = service->resolve_value_at(
    input_b.function.key,
    GlobalDfgProgramPoint{operation_id, GlobalDfgPointPosition::after, graph_b_result.value()->graph_version},
    GlobalDfgLocation{rax_storage, false, {}});

// Start graph traversal at an SSA value. backward_slice follows dependencies;
// forward_slice follows consumers, preserving call context and target guards.
GlobalDfgQueryPolicy policy;
policy.maximum_visited_states = 8192;
policy.maximum_call_depth = 12;
const auto backward = service->backward_slice(
    GlobalDfgSliceOrigin{input_b.function.key, value_id, false, graph_b_result.value()->graph_version}, policy);
const auto forward = service->forward_slice(
    GlobalDfgSliceOrigin{input_b.function.key, value_id, false, graph_b_result.value()->graph_version}, policy);
```

This is an API-shape example; it omits construction of the processor-specific `Instruction` and `PcodeOp` snapshots,
typed error formatting, and validation that the selected operation/call site is the intended one. Production callers
should pin `expected_graph_version` and `expected_target_snapshot_version` when they require a reproducible query
against a previously observed snapshot. Most query methods return `Result<T>` for invalid/missing identities, while
traversal methods return their bounded result directly with `incomplete` and `incomplete_reason`.

When a function-body store is configured, `build_function` and `build_functions` encode the resolved canonical input,
including its digest-only source-byte manifest, and persist it before publishing that graph revision. A failed record
write fails publication so the service never exposes a graph that it cannot later reconstruct from the configured
repository. `load_portable_snapshot` rebuilds the graphs and idempotently writes the same revision records. The
service-level locator directory keeps immutable record identities while a separate body-free function catalog tracks
graph revisions and a byte-budgeted LRU owns only resident graph bodies. A cache miss reloads and validates the exact
canonical input before rebuilding. Store-backed instances do not retain a duplicate Low P-code input catalog; they
keep compact no-return facts and reload source inputs only for dependent caller rebuilds and portable snapshots. A
portable snapshot captures body-free metadata and locators under the graph-state lock, then reads and validates records
after releasing that lock. No-store instances retain canonical inputs for compatibility. Old records are not deleted
by one service because a shared repository may be used by another instance; repository-wide record collection remains
open.

### Service API reference

The authoritative signatures and error behavior are in [`IGlobalDataFlowService`](../../core/contracts/global_dfg.cppm#L837).

| Method | Input and result summary |
|---|---|
| `build_function(input)` | Validate, build, and publish one immutable function graph; returns its shared const handle. |
| `remove_function(function)` | Remove one exact installed function graph and its indexes. |
| `save_portable_snapshot()` | Return versioned JSON containing source snapshots, defaults, and target overlays. |
| `load_portable_snapshot(json)` | Validate and rebuild in temporary state, then atomically swap on success. |
| `get_local_graph(function, expected_version?)` | Return the immutable local graph or a not-found/stale diagnostic. |
| `lease_local_graph(function, expected_version?)` | Return a move-only graph lease or a not-found, stale-revision, or lease-budget diagnostic. |
| `update_call_targets(call_site, candidates, residual_unknown, source_change_sequence?)` | Replace candidate FunctionKeys for one known site; an optional producer sequence makes exact replay idempotent and rejects stale or conflicting deltas. |
| `update_call_targets_at(caller, instruction_address, candidate_entries, residual_unknown, source_change_sequence?)` | Publish one or more externally recovered function entry addresses for an exact transfer instruction, optionally ordered by the producer sequence. |
| `get_call_targets(call_site)` | Read functions, retained addresses, explicit-overlay status, residual uncertainty, and target-set version. |
| `resolve_value_at(function, point, location, policy)` | Resolve local pre/post state, expanding relevant call/memory effects on demand. |
| `resolve_call_input(call_site, callee_location, policy)` | Map caller pre-call state into requested callee-entry storage. |
| `resolve_call_output(call_site, caller_location, policy)` | Map candidate callee exit effects into requested caller post-call state. |
| `local_may_read_input(function, storage, expected_version?)` | Local-only May/Must/ProvenNo/Unknown entry-use fact. |
| `effective_may_read_input(function, storage, policy)` | Input-use fact propagated through current call targets. |
| `get_local_guard(function, operation, expected_version?)` | Function-local guard and its precision/completeness. |
| `backward_slice(origin, policy)` | Bounded dependency-origin traversal. |
| `forward_slice(origin, policy)` | Bounded consumer traversal. |
| `slice_page(request)` | Resumable direction-specific DFG worklist that returns only newly discovered records per bounded page. |
| `release_slice_cursor(cursor)` | Releases an abandoned resumable DFG worklist session. |
| `find_contexts_of_access(function, memory_access, policy)` | Caller contexts and guard compatibility for one access. |
| `analyze_discriminator(candidate, policy)` | Bounded machine evidence for candidate tag/discriminator fields. |

## Revisions, concurrency, persistence, and telemetry

### Revisions and coherent reads

Function graph versions identify immutable node lifetimes. A changed body is built as a new revision; old IDs must not
be reused as current IDs without checking their revision. Replacing a graph removes call-target overlays attached to
the old call boundaries, rebuilds the reverse-caller index, and increments the coherent target snapshot version.
Call-target updates also advance that snapshot. Queries that provide expected graph/target versions fail or return a
stale-reference result when their precondition no longer matches; result structures report the revisions actually
used.

The implementation serializes publication while allowing concurrent readers under a shared lock. A query observes
one coherent installed graph/target state while it resolves candidates. Query caches are bounded and revision-keyed;
changing a transitive graph or target revision invalidates facts that depended on the older closure.

### Portable snapshots

Persistence stores canonical function inputs, optional global ABI default, and external call-target overlays. It does
not persist raw pointers or derived graph/node IDs. Loading validates and rebuilds into a temporary service, and only
replaces live indexes when the whole snapshot succeeds. This lets a failed load leave the previously published
service usable. The contract is [`GlobalDfgPortableSnapshot`](../../core/contracts/global_dfg.cppm#L825); the service
entry points are [`save_portable_snapshot`](src/global_dfg_service.cppm#L858) and
[`load_portable_snapshot`](src/global_dfg_service.cppm#L913), with encoding in
[`global_dfg_snapshot_codec.cppm`](src/global_dfg_snapshot_codec.cppm).

The same codec module exposes `encode_global_dfg_function_input` and `decode_global_dfg_function_input` for one
revision-qualified Low P-code input. Schema-v7 records preserve canonical function-local source facts and
digest-only instruction-byte provenance, and checksum the canonical input object before it can be used for rebuild.
They intentionally contain no call-target overlay or program image inventory. These records are the serialization
primitive for per-function repository reload; whole-program graph-body eviction is still a separate service
capability.

`FileGlobalDfgFunctionBodyStore` is the filesystem implementation of the `IGlobalDfgFunctionBodyStore` capability.
It requires a caller-selected directory, accepts only SHA-256-shaped locators, writes immutable records through a
same-directory temporary file and rename, rejects locator/content conflicts, and caps each read or write at 128 MiB.
Use the codec after reading to validate the record checksum and source facts. The current service has not yet
connected this store to installed-function publication or body eviction.

### Telemetry

Build, service publication, target updates, and public query boundaries emit OpenTelemetry spans and structured logs.
The useful query attributes include graph/target revisions, function identity, alternatives/nodes/edges, visited
states, summary-cache hits, unresolved status, completeness, and stable reason codes. Builder spans cover stages such
as CFG construction, call-effect modeling, sparse SSA, memory indexing, and local guards. Values are bounded and
diagnostics are sanitized; raw Low P-code request payloads are not intended as telemetry fields. Focused telemetry
coverage is in [`GlobalDfgTelemetry` tests](tests/global_dfg_tests.cppm#L4889) and the integration fixtures capture
query/build spans where the scenario depends on them.

## Precision boundaries

Use the explicit uncertainty fields as part of the answer. They are part of the API contract, not exceptional noise.

- The service models only machine facts actually present in decoded flow and Low P-code. An absent target, incomplete
  jump table, unresolved call effect, or unmodeled control operation remains unresolved.
- A convention profile constrains formal ABI argument/return interpretation. Without it, register boundary queries
  remain broader. With it, a read outside the ABI argument map is Unknown as a formal binding, even though the local
  read itself remains visible.
- Exact stack translation needs known SP storage, return-address size for normal calls, and a statically provable
  stack delta. Dynamic alignment, path-dependent SP values, and arbitrary stack arithmetic are not interpreted.
- Memory is not general points-to analysis or full interprocedural MemorySSA. Symbolic pointer chasing supports a
  bounded acyclic subset of constant `COPY`/integer arithmetic; unresolved or overlapping aliases stay conservative.
- Byte fragments preserve byte provenance, but the resolver does not assemble them into an endian-aware scalar.
- Context filtering handles bounded equality/inequality tag comparisons for the same object-field relation; it does
  not solve arbitrary Boolean formulas.
- Input-use and preservation worklists converge for their summarized finite facts. Value-specific recursive output
  and memory-effect queries can still return Unknown at a cycle/depth boundary. A DFG slice pairs call contexts, but
  it is not a universal matched-return solver for every query category.
- A slice is bounded by policy. A complete result means complete under the built graph and modeled relation set;
  it does not prove that missing binary facts could not add a path.

The current module overview also tracks these boundaries in [Behavior and boundaries](README.md#behavior-and-boundaries)
and the [test coverage guide](tests/README.md).

## Integration examples

The tests are executable examples of service use and report their graph/traversal views:

| Scenario | What it demonstrates | Source and report |
|---|---|---|
| Three-function parameter transit | Register input crosses A → B → C without an explicit self-copy in B; slices run in both directions. | [`test`](tests/global_dfg_integration_tests.cppm#L441), [`report`](tests/reports/interprocedural/TransitRegisterAcrossThreeFunctions.md) |
| Three-function return transit | C defines RAX, B forwards it with only CALL/RETURN, A consumes it; the CALL in B is the visible relay. | [`test`](tests/global_dfg_integration_tests.cppm#L602), [`report`](tests/reports/interprocedural/TransitiveRaxReturnAcrossThreeFunctions.md) |
| Indirect call fan-out | One CALLIND has externally supplied candidates; both candidate functions get guarded argument/return relations. | [`test`](tests/global_dfg_integration_tests.cppm#L3555), [`report`](tests/reports/interprocedural/IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth.md) |
| Microsoft x64 arguments | Positional GP/scalar-XMM arguments, fifth/sixth stack arguments, floating second argument, profile exclusions, and XMM0 return. | [`test`](tests/global_dfg_integration_tests.cppm#L1699), [`report`](tests/reports/abi/MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md) |
| XMM lane and 16-byte memory round trip | Load a 16-byte vector, update one four-byte lane, compose remaining bytes, store to another range, and traverse both directions. | [`test`](tests/global_dfg_integration_tests.cppm#L2765), [`report`](tests/reports/simd/XmmSecondFloatLaneMemoryRoundTrip.md) |
| Structure return through caller stack buffer | Hidden result pointer, callee field stores, returned address in RAX, and caller reads of materialized stack object. | [`test`](tests/global_dfg_boundary_integration_tests.cppm#L539), [`report`](tests/reports/abi/FastcallReturnsPedIntoCallerStackBuffer.md) |
| Recursive parameter and return | A → B → C → A with a parameter, a return value, a zero-counter base case, and explicit bounded traversal frontiers. | [`test`](tests/global_dfg_integration_tests.cppm#L1338), [`report`](tests/reports/interprocedural/ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn.md) |

The report generator is [global_dfg_report_generator.cppm](tests/global_dfg_report_generator.cppm). Each ordinary
integration report contains the per-function Low P-code and DFG/CFG views, a call graph, resolver evidence, and
selected forward/backward Mermaid slices. The test-only applied class-recovery example has separate graph and layout
reports under [its report category](tests/simple_class_recovery/reports/class_recovery/).

## Source map

| Concern | Primary source |
|---|---|
| Portable inputs, graph records, query results and interface | [`core/contracts/global_dfg.cppm`](../../core/contracts/global_dfg.cppm) |
| Local CFG/DFG build phases | [`global_dfg_builder.cppm`](src/global_dfg_builder.cppm) |
| Target overlays, revision publication, query API, traversal and summaries | [`global_dfg_service.cppm`](src/global_dfg_service.cppm) |
| Portable snapshot encode/decode | [`global_dfg_snapshot_codec.cppm`](src/global_dfg_snapshot_codec.cppm) |
| ABI positional argument/return profiles | [`abi_calling_convention.cppm`](../../core/domain/abi_calling_convention.cppm) |
| Local service unit tests and telemetry tests | [`global_dfg_tests.cppm`](tests/global_dfg_tests.cppm) |
| Low P-code integration fixtures and reports | [`global_dfg_integration_tests.cppm`](tests/global_dfg_integration_tests.cppm), [`tests/reports`](tests/reports/) |
| Boundary-specific memory, stack, aggregate-return fixtures | [`global_dfg_boundary_integration_tests.cppm`](tests/global_dfg_boundary_integration_tests.cppm) |
| Test inventory and report behavior | [`tests/README.md`](tests/README.md) |

