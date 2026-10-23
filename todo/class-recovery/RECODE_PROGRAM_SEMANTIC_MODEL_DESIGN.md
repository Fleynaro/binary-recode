# Program Semantic Model over Global DFG

**Status:** implementation in progress; unchecked gates below remain outstanding and must pass before the goal is complete.

**Owning service:** services/class-recovery.

**Design date:** 2026-10-16 UTC.

**Primary input:** a coherent Global DFG program view, including its machine-data capabilities.

**Primary result:** an immutable, compact Program Semantic Model with query indexes.

**Required corpus:** [the supplied stress-fixture specification](RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md).

**Navigation:** [repository gaps](#2-current-repository-foundation-and-concrete-gaps) ·
[result model](#4-result-model-and-client-view) ·
[discovery](#6-automatic-starting-points-and-complete-coverage) ·
[contexts](#7-context-guards-and-temporal-state) ·
[memory and packed fields](#8-addresses-memory-arrays-and-packed-fields) ·
[type inference](#9-type-solving-nested-layouts-and-class-family-projection) ·
[virtual calls](#10-virtual-dispatch-and-the-evolving-call-graph) ·
[fixed point](#11-rule-execution-fixed-points-and-recursion) ·
[compact storage](#14-compact-storage-and-200000-function-scale) ·
[mandatory tests](#17-mandatory-attachment-coverage-matrix) ·
[delivery gates](#20-implementation-milestones-and-acceptance-gates).

## 1. Objective and principal decisions

Build a reusable semantic analysis layer for the binary-lifting pipeline. It must discover values and objects from machine use, connect related occurrences across isolated function DFGs, retain contextual alternatives, recover supported scalar/pointer/layout information, and propagate explicitly assigned semantic tags. Class recovery is one projection of this layer.

Use **Program Semantic Model**, abbreviated **PSM**, for the result. Its persisted lookup structures are the **semantic index**. This distinguishes the analysis result from a single map or a physically merged DFG.

The service must support arbitrary input programs by producing justified information and explicit uncertainty. Perfect recovery of every erased source declaration from every binary is not an achievable correctness contract. Success means preserving the supported observations, proving only justified relations, explaining unresolved parts, and recovering the full observable layouts in the required fixtures.

### 1.1 Decisions

1. Keep Global DFG authoritative for machine operations, SSA/CFG, bit transformations, and matched call/return movement. PSM stores relations and references, not another full machine graph.
2. Discover starting points automatically from a complete paged program inventory. Use deterministic promising seeds, then cover the remaining values. Production analysis must not depend on random selection or caller-provided object candidates.
3. Separate exact value-bit identity, runtime-object relationships, type constraints, and semantic-tag propagation. A single union-find over all connected values would be unsound.
4. Represent context as interned typed predicates, call bindings, object state, and memory/lifetime versions. One static node can have several contextual interpretations.
5. Use a finite worklist of facts and rule dependencies. New types, field slots, points-to facts, and call targets wake affected rules until a fixed point or an explicit budget frontier.
6. Resolve indirect calls inside an **analysis-owned Global DFG query session**. Automatically discovered targets become visible to the authoritative resolver without mutating the shared default target registry.
7. Distinguish may facts from must guarantees. An open target/alias set cannot justify a universal preservation or type claim.
8. Treat field layout as observations and candidate interpretations with byte/bit spans. Preserve overlap, computed support, alternative owners, and source-language ambiguity.
9. Use immutable build generations. Rebuild PSM from scratch after changed inputs; live deletion/retraction machinery is not required for the first implementation.
10. Store dense handles, shared dictionaries, sorted postings, and interned proof structures. Graphs can be leased and evicted independently of the semantic result.

### 1.2 Request-to-design map

| Requirement | Planned mechanism |
|---|---|
| Group related nodes across functions | Contextual value groups, polymorphic boundary bindings, type-relation graph |
| Start from Global DFG alone | Automatic inventory scan and dependency-driven discovery; no family ID or object-root input |
| COPY values | Exact range equivalence plus compatible interpretation constraints |
| Globals assigned from several places | Memory slots, versions, and may transfer relations; no timeless equality of all writers |
| Caller type=1/type=2 joins | Disjunction of subject-bound contexts with separate invocation bindings |
| Constructor discriminator/vptr writes | State transfer through versioned memory and call effects |
| Scalar predicates | Typed bit-vector/float predicates on the same value or object field |
| Nested pointer types | Field-slot type variables and separate dereference paths |
| Base and derived boundaries | Contextual shared views, subobject transforms, and evidence-qualified hierarchy candidates |
| Arrays | Canonical affine address expressions with independent index terms |
| Packed/SIMD fields | Transparent bit-range mappings and logical-use observations |
| Virtual calls that reveal more flow | Session target overlay and repeated dependency solving |
| Semantic tag Ammo | Tag assignment to semantic subjects and policy-defined propagation relations |
| Stable node-to-result lookup | Durable source anchors plus generation-qualified dense lookup tables |
| About 200,000 functions | Paged source manifests, bounded graph leases, spillable fact tables and parametric summaries |
| Rebuilds acceptable | Atomic whole-model rebuilds and fresh-run mutation comparisons |
| Required stress fixture | Complete S1/S2/S3 and M0-M21 traceability in section 17 |

### 1.3 Explicit scope for the first production service

- Standalone C++23 service, Core contracts, deterministic snapshot codec, focused tests, reports, and telemetry.
- No dependence on services/decompiler or the test-only simple_class_recovery analyzer.
- No automatic runtime registration, RPC endpoint, project mutation, or persisted user-event writes in this implementation sequence. Those can consume the completed contracts later.
- Machine profiles, decoded memory image/relocations, and optional explicit external effect contracts are legitimate inputs. Source class names, PDB/DWARF types, source prototypes, fixture labels, and expected owner groups are not analysis inputs.
- A missing machine capability produces Unknown; it is not replaced by a guessed ABI, memory image, constructor, or call edge.

## 2. Current repository foundation and concrete gaps

### 2.1 Inspected foundation

| Area | Current source | Implication |
|---|---|---|
| Graph/query contracts | [core/contracts/global_dfg.cppm](../../core/contracts/global_dfg.cppm) | Local SSA/CFG, memory facts, call boundaries, typed bit-range semantics already exist |
| Query implementation | [global_dfg_service.cppm](../../services/global_dfg/src/global_dfg_service.cppm) | Reuse resolver logic and indexes; avoid an independent boundary engine |
| Canonical graph construction | [global_dfg_builder.cppm](../../services/global_dfg/src/global_dfg_builder.cppm) | Original instruction address and P-code ordinal are available as anchors |
| Portable source snapshot | [global_dfg_snapshot_codec.cppm](../../services/global_dfg/src/global_dfg_snapshot_codec.cppm) | Rebuild input exists; local graph revisions remain process allocated |
| Transparent value flow | [Global DFG README](../../services/global_dfg/README.md) and [bit-range tests](../../services/global_dfg/tests/global_dfg_bit_range_integration_tests.cppm) | Reuse extraction, composition, arithmetic influence, memory fragments, call paths and uncertainty |
| Existing example | [simple_class_recovery](../../services/global_dfg/tests/simple_class_recovery/README.md) | Reuse independent oracles/report scenarios; do not inherit nominated family/root requirements |
| Condition vocabulary | [condition_expression.cppm](../../core/domain/condition_expression.cppm) | Typed comparisons, Boolean DAGs, width and memory observations exist, but current anchoring/imports involve the older high-P-code/hypothesis model |
| Type relations | [type_relations.cppm](../../core/domain/type_relations.cppm) | Existing distinction between value/pointer/pointee interpretation and scoped SameType is valuable |
| Field/aggregate proposals | [struct_field.cppm](../../core/domain/struct_field.cppm), [type_aggregate.cppm](../../core/domain/type_aggregate.cppm) | Preserve observation versus declaration, conditional support and explicit union interpretation |
| Selected type descriptors | [data_type.cppm](../../core/domain/data_type.cppm) | Final descriptors already have bit offsets/sizes; do not use selected descriptors as the inference lattice |
| Machine memory access | [memory_provider.cppm](../../core/contracts/memory_provider.cppm) | Reuse checked byte reads, adding snapshot/region/relocation metadata at the program-view boundary |
| Golden reports | [report_snapshots.cppm](../../tests/report_snapshots.cppm), [Global DFG renderer](../../services/global_dfg/tests/global_dfg_report_generator.cppm) | Reuse VERIFY/REWRITE and canonical graph visualization |

### 2.2 Required Global DFG changes

These are requirements for the implementation, not descriptions of existing APIs.

| ID | Gap observed in current source | Required extension and gate |
|---|---|---|
| G01 | GlobalDfgNodeRef includes process-local graph_version and local IDs; revisions come from an atomic counter | Durable anchor catalog, node-kind-safe reference resolution, content/schema fingerprints; cross-process rebuild tests |
| G02 | Inventory returns a vector of shared_ptr graph handles and the service retains all graphs and source inputs | Paged metadata inventory and bounded graph repository leases; retain compact cross-function directories without pinning bodies |
| G03 | Target updates modify service-wide target sets; snapshots contain no object-conditioned target alternatives | Analysis-owned query session with context-qualified overlay, target provenance and independent epoch |
| G04 | Guards and transition guards are strings; discriminator matcher recognizes a limited rendered equality/inequality subset | Structured guard references with typed comparisons and stable subjects; strings become presentation only |
| G05 | Whole slices return vectors; repeated client traversal can revisit the same dependency cones | Batch roots and result-local parent-linked call contexts are implemented. Bounded `slice_page` resumes the raw DFG worklist with delta pages and exact context IDs. `value_flow_page` now also suspends/resumes the transparent bit-range worklist, preserving ranges, guards, LOAD fragments, witnesses, certainty, and call routes across one-state pages. Both cursor families have LRU/byte bounds, replay and source-revision checks, explicit release, retention frontiers, and focused coverage. Remaining G05 work is broader short-lock/cancellation integration and source-snapshot pinning for other PSM sessions. |
| G06 | Value-specific recursive call/effect queries are bounded; no shared recursive value/memory summary lattice | Iterative boundary solving with matched callsite summaries; raw mode remains available as differential reference |
| G07 | Memory fragments are strongest for exact constant-address cases; no general symbolic points-to analysis | Versioned symbolic memory hooks using PSM abstract addresses/alias results; explicit may clobbers and byte/bit fragment mapping |
| G08 | Static image bytes, section permissions, relocations, TLS and image revision are not in the Global DFG program view | Read-only program-data capability, backed by existing memory provider; absent data stays unknown |
| G09 | Results generally expose a first incomplete_reason | Structured frontier records by node/context/range, with stable reasons and bounded paging; retain first-reason compatibility |
| G10 | Existing control/ABI model cannot prove every exceptional transfer or machine alias rule | Explicit exceptional/noreturn continuation and profile capabilities; unsupported paths remain incomplete |

#### G06 implementation progress — 2026-10-17

The Global DFG service now solves complete no-write recursive call closures with an iterative descending memory-space
summary and resolves exact CALL/RETURN register-relay chains iteratively with one matched frame per call site. A
transit body may use CALL or CALLIND; indirect candidate sets remain pinned to the query snapshot and are expanded by
the general resolver unless one exhaustive candidate itself proves another relay.
The query policy retains a recursive reference mode for differential checks. A 10,000-function relay test verifies
stack-safe return resolution and distinct continuations for two root call sites; an ungrounded relay cycle remains
Unknown. This is a conservative subset, not completion of G06: general value-producing recursive SCCs, post-call and
branch-specific return summaries, general multi-target/open-target indirect summaries, shared value/memory SCC
lattices, certification invalidation, and broader differential coverage remain open. A bounded pre-call branch-diamond
subset is covered by the later P8 continuation below. P8 must not be marked complete until the general cases and the
exception/tail-transfer negatives pass.

The return-relay fast path accepts a structurally exact `CALLIND; RETURN` body but leaves candidate selection to the
pinned target overlay and general resolver. Coverage changes the overlay from one closed candidate to two, then to two
plus a residual unknown target; all return alternatives and their provenance are compared with the recursive
reference, and reports visualize both known routes beside the open frontier. A modeled exceptional CFG edge and a
tail-adjustor `JMP` remain negative cases for the value-only summary; these tests do not close the broader G10
exceptional-transfer or machine-alias requirements.

The explicit-transfer subset also tests a known no-return direct call with a provider-supplied exceptional handler:
the normal continuation is removed, the exceptional and terminal no-return edges remain distinct, and portable reload
reconstructs both. The exception predicate remains unknown and keeps `has_unmodeled_control_flow` set; this does not
infer exception type or claim general language-level unwind semantics.

The recursive memory regression now also combines a grounded zero-case exit with a self-call whose RCX does not
change and a four-byte STORE after the call. `resolve_call_output` retains the exact caller seed `0x77` and the
returning recursive write `0x99` under separate guards, while its envelope remains partial with
`no_dominating_exact_store`; it does not claim those finite alternatives exhaust a potentially unbounded recursion.
The report starts traversal at the shared RAM region and shows both writers and the caller's post-call LOAD, while
preserving the separate unknown global execution-order frontier. This validates conservative mixed alternatives, not
the still-missing general recursive value/memory SCC solver.

The 2026-10-19 exact-range follow-up extends the same bounded recursive memory summary for an exact absolute
constant-space query: a reachable STORE is accepted as preserving only when the shared checked address normalizer
proves its half-open byte interval disjoint from the queried interval. The memory-summary cache now includes the
absolute range, and aggregate span/log fields expose whether the query was exact plus the count of disjoint stores
examined. `RecursiveMemorySummaryPreservesExactDisjointConstantRange` verifies adjacent four-byte intervals,
range-specific cache separation, and the overlapping-write fallback beside the existing grounded recursive writer
case; its categorized report shows both raw memory traversals and labels their `global_memory_order_unknown` frontier.
This remains a constant-address proof, not symbolic points-to analysis or completion of G06's shared recursive
value/memory SCC lattice.

G01-G05 and G08 are architectural prerequisites for a durable whole-program model. G06/G07/G10 must land before the associated advanced fixture gates are declared complete. An initial useful model may precede them but must expose the exact missing capability.

G05 must return contextual flow endpoints, not only bare node IDs: source node/range plus call binding, predicate and memory-state handles. A transition also identifies its destination context and boundary substitution. Otherwise two invocations of one static callee can collide when a client reconstructs paths from the returned node list. Existing materialized results remain available for compatibility.

### 2.3 Baseline bookkeeping

The attachment records an older example baseline of 28 functions, 11 layouts, 47 accesses, 20/20 matched fields, and 82 visited states. The current checked-in [class report](../../services/global_dfg/tests/simple_class_recovery/reports/class_recovery/InterproceduralClassRecovery.md) still reports 11 layouts, 47 accesses and 20/20 fields, but now records 134 visited states and 26 transparent-flow queries. Preserve the current source fixture and full goldens; investigate/report this metric drift during baseline capture rather than silently asserting the old work counter.

The existing [packed example](../../services/global_dfg/tests/simple_class_recovery/reports/class_recovery/PackedStructBitFieldClassRecovery.md) is another regression input. Its source oracle and successful observable ranges must survive, while production discovery must work without its nominated root/family.

Legacy V0 supplies family candidates and uses constructor-like helper relations. Preserve that legacy test unchanged, but do not force the automatic service to prove the same nominal grouping/count from less information. An identity-returning function with no other evidence can also be a generic identity helper. If a shared nested source type is not identifiable from V0 machine evidence, retain its compatible/shared-layout hypothesis and all field observations; author a separate extension with real connecting evidence for a MUST type-equality expectation. Do not leak the old family IDs into the new engine.

## 3. Four relations that must remain distinct

### 3.1 Machine value identity

ExactBits connects equal selected bits under a recorded context. Whole-value group compression requires full-width identity, compatible representation, and the same applicability context. COPY and equal-width transparent identity commonly produce it.

Extraction, composition, sign replication, inversion and literal fill retain explicit mappings. A source slice and its shifted destination are not a whole-value equality class. ComputedDependency records influence only.

The precision enum alone is insufficient to create ExactBits: an exactly modeled inversion or sign replication is still a different transformation. Check semantics, selected ranges, context and representation together. Test these combinations explicitly against the current Global DFG contract.

Equal pointer bits can establish the same addressed location at the same lifetime and subobject origin when both interpretations are proven valid data pointers. This does not equate the pointer representation with the loaded pointee.

### 3.2 Runtime object and address relationships

Track SameObject, MayAlias, Disjoint, SubobjectAt, PointsTo, Contains and lifetime/epoch relations separately. A linked list contains many runtime instances of one possible recursive type. A secondary-base pointer and a complete-object pointer may share an allocation but differ in bits and field-relative origin.

### 3.3 Type constraints

Types belong to **interpretation occurrences**, not directly to unqualified bit-equivalence components. A copied address can be viewed as integer bits, opaque pointer and structured pointer in different uses.

Use a constraint graph with equality only when justified, assignability/subtyping views where justified, unions of alternatives, recursive type variables, pointer targets and field slots. Same layout is similarity evidence. A shared helper creates a common use requirement, not unconditional equality of its callers' concrete types.

### 3.4 Semantic tag relations

Tags identify domain meaning such as Ammo or Distance. They may cross an approved computed operation without claiming equal bits or equal objects. Propagation policy depends on operand role and inferred type interpretation.

| Transfer | ExactBits | Type handling | Tag handling |
|---|---|---|---|
| a = COPY b | Full/slice equality when modeled | Propagate compatible constraints; preserve casts/alternative interpretations | Same semantic subject when valid under context |
| a = integer_add b, 1 | No | Numeric result constraint and arithmetic relation | Ammo may propagate to a; literal 1 is not automatically Ammo |
| a = pointer_add b, 0x10 | No | Subobject/address transform | Owner tag can remain a path annotation; destination is not the same semantic field |
| x = LOAD p | No equality of p and x | p is address use; x is contents with independent type variable | Tags move via the addressed field slot, not through address-role edges |
| PHI(a,b) | Alternative-specific relation | Union/use compatibility; preserve edge occurrence | Conditional alternatives; no unconditional tag leakage |
| global = a; global = b | Store transfers at their epochs | Slot type constraints can accumulate alternatives | Contextual slot tags; no equality between a and b |
| CALL/RETURN | Under exact binding/return evidence | Instantiate function type variables for this invocation | Preserve matched context and operand roles |
| Same shape at two roots | No | Optional shape similarity hypothesis | No automatic tag union |

**Compression rule:** union-find is an internal optimization for proven unconditional ExactBits classes within a compatible context partition. It is never the complete semantic model and never the only representation of provisional SameType.

## 4. Result model and client view

### 4.1 Conceptual architecture

```mermaid
flowchart TD
    A["Paged Global DFG program snapshot"]
    B["Automatic observation extraction"]
    C["Interned facts and proof references"]
    D["Context and memory state"]
    E["Type and object constraints"]
    F["Session call target evidence"]
    G["Worklist and recursive boundary solver"]
    H["Immutable Program Semantic Model"]
    I["Node lookup and contextual group views"]
    J["Type and class layout projection"]
    K["Semantic tag projection"]
    A --> B --> C
    C --> D --> G
    C --> E --> G
    G --> F
    F --> A
    G --> H
    H --> I
    H --> J
    H --> K
```

The A/F feedback edge changes the session's virtual call relations, not the canonical local graphs. Each outer round pins an overlay epoch.

### 4.2 Core records

| Record | Contents and responsibility |
|---|---|
| ProgramManifest | Program identity, target facts, function/data manifests, schemas, solver/rule versions, policy |
| StableNodeRef | Durable local/global identity; see section 5 |
| Occurrence | Node/range/interpretation binding, or a synthetic semantic subject with machine provenance |
| ValueGroup | Exact compatible value-bit component; member postings and relational links |
| SemanticDomain | Policy-qualified meaning projection over related occurrences, including approved computed quantity updates; it does not assert equal bits |
| ContextView | Context-qualified binding of an occurrence/group to abstract objects, type variables and facts |
| TypeVariable | Constraint subject with scalar/pointer/function/aggregate alternatives and explanations |
| AbstractObject | Allocation/entry/global/TLS/stack/subobject origin and lifetime abstraction, without claiming one concrete runtime instance |
| ObjectPath | Interned sequence of address displacement, array selection, subobject rebase and dereference steps |
| FieldSlot | Owner type view, relative address expression, byte span, optional logical bit span and contextual applicability |
| Observation | Immutable reference to an actual access/use/branch/store/call, with width, role and machine guard |
| Relation | ExactBits, type compatibility/equality, points-to, subobject, assignment, computed influence, or conditional alternative |
| StateFact | Known/ranged/tag/vptr value at a memory epoch and program point, separate from historical observations |
| TargetEvidence | Callsite, target address, receiver/table/slot context, exhaustiveness proof and support references |
| Derivation | Rule version, conclusion, canonical AND premises; independent derivations are OR supports |
| Frontier | Unresolved dependency, affected range/context, reason and responsible source refs |
| TagAssignment | Tag, semantic subject, scope/context, authority and propagation policy |

All public persistent records use stable identities or generation-qualified numeric handles, never raw graph pointers. One static Observation is stored once; many contexts reference it through compact binding rows.

### 4.3 What a group query returns

An arbitrary machine node does not always have one unconditional group/type. Provide:

- lookup_node: resolve a durable node to its occurrence handles or return a stale/missing diagnostic.
- get_node_views: paged context/range/interpretation bindings for that node.
- get_group: exact members, relation adjacency, type candidates, contextual fields, tags, frontiers and proof references.
- query_fields/query_layouts: contextual layout candidates with access spans and selected scalar/pointee constraints.
- query_relations/explain: positive support, conflicts, ambiguity and unresolved dependencies.

A convenience get_node_view may return a combined display view, but it must preserve alternatives and say whether a context filter was supplied. Never select an arbitrary caller's group as the callee entry's global meaning.

For the user's a=b+1 quantity example, a and b can participate in one SemanticDomain while remaining different ValueGroups. Node lookup exposes both handles, so an Ammo assignment is shared through the semantic domain without pretending the values or pointers are identical.

“Self-contained group” means its semantic content is queryable from PSM without loading original DFG bodies. Field details, normalized addresses, contexts, candidate types, tags and proof summaries are included. Detailed original operations can be loaded through stable provenance references when needed.

### 4.4 Type-expression vocabulary

Start with UnknownBits(width), IntegerUse(width, signed/unsigned evidence), FloatUse(format), BooleanUse, VectorView(lanes), DataPointer(address space, target), CodePointer(signature constraints), Array(element, stride, bounds evidence), Aggregate(field views), Alternative, and RecursiveRef.

Track machine width independently of source type width. Signed and unsigned uses may coexist. Reinterpretation between integer and float is not numeric conversion. Avoid an unstructured “confidence percentage”; expose exact/may/hypothesis/unknown status and premise kinds.

## 5. Durable identities and reproducible builds

### 5.1 Identity hierarchy

1. ProgramImageId: content-addressed image/module set plus target architecture identity; module-relative addresses survive ASLR.
2. FunctionAnchor: image/module + address space + entry RVA + body ownership discriminator when overlapping entries exist. Names and EntityId strings are not the only identity.
3. FunctionContentId: canonical Low P-code body, decoded control successor occurrences, byte order, ABI/effect profile, architecture/lifter/schema versions.
4. OperationAnchor: function anchor/content + instruction-relative address + original P-code ordinal + original/synthetic kind + canonical operation fingerprint.
5. ValueAnchor: definition operation + output port/slice; entry value = function/storage slice; constant occurrence = use/operand role plus exact bits; PHI = stable block/storage join anchor; call effect = call anchor/location/effect role.
6. EdgeAnchor: source/target anchors plus exact outgoing and incoming occurrence ordinals. Parallel CFG edges remain distinct.
7. GlobalStorageAnchor: module/space/relative interval, or TLS/frame/lifetime-qualified storage identity.

Function content includes target-independent local body facts; inferred target overlay content belongs to the session manifest. Changing only targets must not require a new local DFG.

### 5.2 Hashes and synthetic nodes

- Use a versioned canonical binary encoding with length framing, deterministic operand order and explicit widths/spaces.
- Use a reviewed stable digest implementation already available through project dependencies. Never std::hash or pointer addresses.
- Persist enough canonical identity data to detect/reject a digest collision.
- Do not recursively hash PHI input values into themselves. Use nonrecursive join anchors and keep their incoming-edge manifest as independently validated content.
- Never confuse value ID 18 with operation ID 18. Node kind is mandatory in every key and comparison.
- An ID is stable for the same semantic input generation. It need not survive a body or ABI change; changed inputs must not silently bind old provenance.
- Relocated binaries are compared by a remapping/isomorphism test. Different image content IDs are not required to have identical hashes.

### 5.3 Dense lookup

The persisted per-function identity directory maps local ordinal/kind to stable anchors; PSM maps those ordinals to occurrence/group bindings. Intern function/program digests once. Do not repeat 256-bit hashes and FunctionKey strings in every field or support row.

Generation-qualified handles prevent reuse after reload. Validate function content/schema/policy against the manifest before resolving a provenance reference. Missing bodies can still have unresolved target anchors without fabricated local values.

## 6. Automatic starting points and complete coverage

### 6.1 Deterministic discovery

Scan function metadata and then lease bodies in stable function order. Collect:

1. LOAD/STORE address and content operands, including globals, stack/TLS and wide accesses.
2. CALLIND targets, call boundaries, demanded entry/return locations, pointer-carrying arguments and results.
3. FLOAT operations, integer comparisons, extensions/truncations, vector/lane uses and conversions.
4. Branch predicates and their exact controlled edges.
5. Pointer-like constant/relative address constructions and object-producing memory reads.
6. Remaining SSA definitions and entries to guarantee scalar/isolated-node coverage.

Priority affects time to useful evidence, not final coverage. Do not discard “uninteresting” nodes permanently. A node with no useful facts still has an explicit unknown interpretation and a node lookup result.

### 6.2 Backward dependencies and forward consequences

For a promising use, request unresolved inputs backward. Schedule newly available definitions and then propagate consequences forward. Use a work key containing node/bit demand, interpretation role, context signature, memory state and session epoch, not just a visited node ID.

Visited prevents duplicate work only for unchanged abstract state. If new support, a different context, or a larger type/points-to alternative set reaches the same node, the rule must run again on that delta.

The graph is **not generally a DAG**: loop PHIs, interprocedural recursion, memory relationships and semantic recursive types introduce cycles. Some SCCs have no external root. Build/process SCCs iteratively and seed them with their local machine observations and unknown entry facts; never wait forever for a root.

### 6.3 Coverage accounting

The result records functions enumerated/scanned/unavailable, operations covered, occurrences mapped, frontiers, and reasons for budget skips. There are two independent scopes:

- inventory coverage: all supplied machine graphs, including disconnected functions;
- invocation reachability: which contextual paths are supported from supplied entry/address facts.

Scanning a disconnected function can reveal local field-use requirements. It cannot prove that the function executes or that every caller has its locally imagined concrete type.

## 7. Context, guards, and temporal state

### 7.1 Context representation

Intern a Boolean DAG of typed atoms. An atom references a stable value occurrence or object path plus memory epoch, exact comparison opcode/domain/width, and constant/other observation. Float predicates preserve unordered/NaN semantics; integer predicates preserve bitwidth, signedness and wraparound.

A ContextView contains references to:

- local path guard;
- imported caller guard and call-binding substitution;
- object/field subject mapping;
- current state facts and lifetime epoch;
- exact/widened/unknown precision;
- residual unknown alternatives and external-entry openness.

Hash-cons common formula structure. Never store one rendered guard string or a full copied call chain per node.

### 7.2 Aggregation at a shared callee

For Y calling X under subject.kind@e=1 and Z calling X under subject.kind@e=2:

    X entry view =
        Bind(actual_Y, formal_X, callsite_Y) under kind@e=1
        OR Bind(actual_Z, formal_X, callsite_Z) under kind@e=2

Retain both invocation bindings. A scalar summary may report kind in {1,2} only for these covered calls. An unknown third caller adds an unconstrained alternative. Do not conjoin 1 and 2 or treat the observed set as an exhaustive whole-program type universe.

Local facts and imported facts are conjoined within one invocation; different invocations/PHI incoming edge occurrences are joined by alternatives. Shared static observations are referenced, not duplicated for every caller.

### 7.3 Object relevance

Project a predicate into an object's refined view only if its compared value maps to that object or one of its fields. A guard on q.kind does not refine p.kind without a same-object/path proof.

Keep the full machine reachability guard as provenance when relevant to whether an access occurs. Unrelated predicates are not turned into discriminator facts. Scalar predicates such as x < 5 refine x's own interpretation.

### 7.4 Historical versus current facts

Separate branch history from current memory state:

    load p.kind at epoch0; branch observed==1
    store p.kind=2 at epoch1
    access p.payload

The access may carry history(kind@epoch0=1) and current(kind@epoch1=2). This is feasible. Unknown/may-alias writes and opaque calls invalidate must-current state for affected ranges, while historical access/assignment observations remain.

Model STORE state as an explicit transfer. Strong update needs a singleton abstract location, exact covered bytes and justified execution/lifetime. Otherwise weakly update alternatives. Record partial overlap kills and known bits for bit writes.

### 7.5 Bounds and approximation

Use finite constant sets, intervals/congruences where sound for bit-vectors, and bounded predicate DAGs. When widening joins, replace dropped distinctions with a conservative overapproximation and a frontier reason. Never drop a path and retain an exact flag.

No mandatory SMT dependency in the first implementation. Implement typed constant/equality/range/mask contradiction checks with tests; unsupported predicates remain Unknown. A later optional solver must have bounded queries and differential soundness coverage.

## 8. Addresses, memory, arrays, and packed fields

### 8.1 Canonical address form

Represent:

    base object or region
    + signed constant displacement
    + sum(index term * signed byte stride)
    + optional table-derived symbolic displacement

Each term retains its machine width and overflow/extension evidence. Dereference is a separate ObjectPath step, not another additive term.

Normalize COPY, proven arithmetic identities and strength reductions only under their bit-vector semantics. A wrapped/truncated pointer, tagged pointer, relative pointer and compressed handle have explicit transforms. Do not silently equate them with ordinary pointer bits.

### 8.2 Owner, field slot, contents and pointee

For p->field_0x10->field_0x4:

- parent owns the pointer slot at +0x10;
- the LOAD produces a pointer-valued content occurrence;
- PointsTo leads to a separate abstract object/type variable;
- the nested owner has the +0x4 field.

If another proven compatible parent view uses field_0x10->field_0x8, the nested slot type can accumulate +0x4 and +0x8. The outer +0x10 is not an inner field; do not add the offsets into a fictitious parent +0x14/+0x18 access.

Parent-type equality alone does not prove every value ever stored in its pointer slot has one concrete dynamic type. A polymorphic/void*/union slot retains alternative pointee views and contextual writes.

For p+0x10 without a pointer LOAD, retain SubobjectAt(+0x10), not PointsTo. Rebase callee field offsets reversibly. Embedded-by-value source nesting is a candidate unless stronger evidence distinguishes it from a flat byte region.

### 8.3 Memory dependence

Provide sparse versioned memory-def/use/phi links and alias-aware clobber queries. Reuse Global DFG's existing ordered memory chain and fragment mechanics; extend them through the session memory interface rather than clone every STORE-to-LOAD pair.

Start with region/origin-sensitive points-to sets, field-sensitive constant/affine offsets, escape facts and demand-driven alias queries. Unknown pointer sources share a conservative external region; do not declare them disjoint by different SSA names.

Seed abstract regions from explicit image/TLS/frame/lifetime facts and trusted allocation effects. Entry pointers use symbolic object parameters, not automatically distinct allocations. A pointer LOAD creates a slot-content variable; stores, matched calls/returns and image data add possible pointees. Unmodeled returns add Unknown, rather than a guessed fresh heap object.

Use inclusion constraints for points-to propagation. Alias queries compare possible regions, offsets, spans and epochs: proven disjoint image intervals or exact nonoverlapping ranges can be NoAlias; shared unknown regions are MayAlias. SameType never implies SameObject or NoAlias. Do not apply source-language strict-aliasing assumptions to type-unsafe machine code.

Interprocedural summaries express read/write/escape/return relations over symbolic inputs. Unknown calls retain memory havoc where they may alias. Concurrency, volatile/atomic operations and externally mutable globals require open state; read-only image initialization is not a current value proof for writable memory.

### 8.4 Arrays

Store one canonical field-family expression with independent indices and strides. Preserve exact accessed subspans and index predicates. Distinguish:

- array of structs: element base plus field-relative offset;
- multidimensional arrays: independent row/column terms;
- structure of arrays: separate pointer slots and pointee arrays;
- pool slots: region/lifetime/index objects, not one huge struct.

Stride alone does not prove element size or allocation length. Guards can provide access bounds; source array declaration bounds require stronger evidence. Normalize shifted or strength-reduced index expressions only with valid arithmetic proof.

### 8.5 Transparent bit-range analysis

Use Global DFG forward_value_flow/backward_value_flow and session cursors. Clients consume semantic mappings/roles/precision, not a second recognizer for SUBPIECE, PIECE, masks, shifts or lane P-code.

For each relevant container LOAD/STORE:

1. Keep its physical byte span as an Observation.
2. Demand ranges at meaningful scalar uses, field assignments, comparisons, pointer/call uses and observed slice boundaries; do not rely solely on terminal graph values.
3. Compose source/destination bit maps through exact transitions, separating zero/sign fill and inversion semantics.
4. Carry computed dependencies with conservative support; they can connect a field update to its old contents without proving bit equality.
5. Project value bits onto memory bytes only with explicit byte order and fragment/address mapping.
6. Retain preserved/unknown bits and physical store coverage separately from actual logical modification.
7. Intern range maps and witness references; never allocate a full dataflow node per individual bit.

Example:

    LOAD16 object+0x20
        field A: bits [0,3)
        field B: bits [3,10), crossing a byte boundary
        field C: bits [10,16)
    B := (B + 1) modulo 128
    STORE16 recomposed container

PSM records one physical read/write pair, exact extraction relations, a computed B update, and full-container coverage. It must not report INT_ADD as an exact copy. Merely preserving some bits is machine transfer evidence; it does not prove a separately declared source member.

Mandatory variants include LOAD128/STORE128 structure copy followed by LOAD32, XMM sublanes, scattered recomposition, big-endian mapping, unknown endianness, unaligned byte-packed members, adjacent 3/7-bit fields, cross-byte/word fields, overlapping interpretations, variable selectors, sign extension and partial architectural writes.

Do not modify a fixture by adding artificial self-COPY operations or sinks solely to make a range discoverable. Pure recomposition-only segments remain recorded as range transfers/possible field interpretations, with source-member uncertainty explicit.

## 9. Type solving, nested layouts, and class-family projection

### 9.1 Constraint generation

Use machine operation classes to add type-use constraints: floating arithmetic, integer arithmetic, compare domains, pointer addressing, data/code dereferences and call signatures. Type reconstruction legitimately interprets operation usage; transparent range traversal remains the shared source of bit movement.

Use a subtype/assignability constraint representation with read/write field capabilities and polymorphic function variables. Do not encode every assignment as type equality. Recursive types are regular graphs referencing type variables, not infinitely expanded trees.

Concretely, maintain a type variable's lower alternatives and upper use requirements. A constraint alpha <= beta propagates lower alternatives of alpha toward beta and upper requirements of beta toward alpha. Watchers process only newly added bounds. A conflict is retained as alternative/reinterpretation/unknown evidence; it does not erase raw machine facts.

Generate structured constraints:

- STORE value type <= slot contents interpretation; slot read interpretation <= requirements of its consumers.
- Actual argument <= instantiated formal use requirement; instantiated return interpretation <= call-result use requirement.
- Readonly pointer/read capability is covariant in its target requirement; write capability is contravariant. A mutable field with both capabilities cannot use readonly covariance as an equality proof.
- Aggregate view constraints decompose only on justified corresponding owner slots and compatible contexts/byte spans.
- Numeric operations constrain widths/domains and operand roles; they do not equate nominal types or attach the same semantic tag to every operand.
- PHI alternatives form a union view with edge guards. They do not create equality constraints between the incoming values.

Hash-cons type constructors and solve their recursive SCCs as regular constraint graphs. Canonicalize/factor equal structural expressions without calling them the same source class. Generalize symbolic formal variables in summaries and instantiate use constraints for each call binding; do not copy the callee's complete graph.

This bounded lower/upper constraint solver is the implementation baseline. Evaluate algebraic-subtyping techniques in P5 on the specified polymorphic/read-write/recursive corpus before selecting optimizations; adopting a paper's name is not a substitute for an executable constraint specification.

Scalar width/signedness, semantic tag and exact value identity remain separate dimensions. A union/bit reinterpretation can explain incompatible uses; a conflicting type interpretation does not justify deleting machine observations.

### 9.2 SameType and field propagation

The initial discovery creates independent origin/type variables. Evidence can relate them:

- exact pointer transit preserves a compatible pointer interpretation within its invocation;
- repeated field-slot use in one proven owner type view relates the slot's value-type variable;
- explicit supported type equality permits transporting compatible field constraints;
- independently known constructor/table/subobject relations contribute conditional type-family evidence;
- array element accesses relate element type views while retaining distinct abstract instances.

Do not infer equality from common offsets, a generic helper, one common virtual implementation, or an allocation address reused in another lifetime.

Transported fields retain original supports and applicability. Two independent supporting accesses produce one field candidate with two supports, not two source fields.

Unresolved-owner observations are retained against their symbolic address subject. A new owner/type/slot relation wakes their binding rules and aggregates the old observations under the new justified views; it does not require losing and re-extracting the original LOAD/STORE.

### 9.3 Nested rule example

    SameOwnerTypeView(P1, P2, context C)
    FieldSlot(P1, +0x10, pointer value T1, C)
    FieldSlot(P2, +0x10, pointer value T2, C)
        => compatible slot interpretation for T1/T2
        => combine justified pointee constraints under their alternative contexts
        => discover more nested fields and wake dependent type rules

A stronger exact pointee-type equality is a separate conclusion requiring its own premises. If P1 is Vehicle and P2 is Ped with incompatible slot semantics after the common prefix, this rule cannot fire on an unconditional combined owner view.

Mutable slots impose write/read compatibility in both directions; a readonly shared view may admit covariance. Do not infer source-language pointer covariance or inheritance from a one-way read requirement alone.

### 9.4 Hierarchy and boundary interpretation

Build a projection with:

- common observed layout requirements;
- context-qualified variant views, using discriminator values or table identities;
- subobject-at-offset relationships;
- base/derived construction phase hypotheses;
- multiple/virtual base evidence where machine data resolves it;
- explicit alternative explanations such as tagged union, packet layout or callback table.

“Observed common prefix” is an extent of justified shared accesses. It is not the exact end of a source base class. Unaccessed bytes, padding, dead fields and allocation extent remain unknown. A largest observed offset plus width is only a lower bound on required accessible extent.

Do not label discriminator variants as proven C++ inheritance. Even a vptr/table shape can be implemented by C callback tables. A supported hierarchy candidate must expose the additional construction, adjustment, ABI/RTTI or behavioral evidence and its uncertainty.

### 9.5 Selection versus discovery

PSM retains candidates and constraints. A materializer may produce an auditable selected type/layout projection for clients, including generic names when original names are unavailable. Selection must not erase conflicts, alternative byte interpretations, unknown size, or provenance from the underlying model.

The fixture scorer compares machine-supported fields/types/relations, not whether a generated ID happens to contain Vehicle or Entity.

### 9.6 Evidence threshold for joining type views

Use three distinct outcomes:

1. **Proven compatible identity interpretation:** the same defined machine value is carried through exact compatible uses, or an explicit supported SameType premise applies in this context. Field constraints can be transported with the proof.
2. **Shared structural requirement:** the same callee/template/slot operation can accept several actual types. Factor its requirements once and instantiate them for each binding; do not equate concrete caller types.
3. **Possible common source type:** matching layouts, repeated constructor-shaped behavior or related tables suggest a hypothesis. It remains a relation with uncertainty, not an irreversible group union.

A function body, unique code address, repeated vtable slot or same allocation site alone is not a source-type equality certificate. One allocator can serve many types, one constructor implementation can be folded, and one abstract allocation site represents many runtime instances.

The inference engine must show which threshold justified every transported field. Unknown user-visible names or exact C++ class boundaries do not prevent the PSM from exposing a useful generic recursive aggregate with conditional variants.

## 10. Virtual dispatch and the evolving call graph

### 10.1 Machine evidence needed

Recognize the relational shape:

    object address
      -> LOAD vfptr or callback-table pointer
      -> table address plus slot displacement
      -> LOAD code pointer
      -> CALLIND using that target and a bound receiver

Use current object state and read-only image bytes/relocations to evaluate possible table contents. The two LOADs have different owners: instance versus table. A table slot never becomes a receiver field at the slot's displacement.

A DFG-only interface cannot recover unrepresented static table bytes. Therefore the Global DFG read view must expose checked machine-data reads. The analyzer still receives one Global DFG program view; source names or externally nominated vtable lists are not required. If bytes/relocations are missing, report possible dispatch with an unknown target.

### 10.2 Analysis-owned target overlay

Open a query session with:

- pinned source-graph/data/ABI manifest;
- base caller/callee relationships and externally supplied target evidence;
- analysis target rows indexed by durable call anchor;
- context/receiver/table/state-qualified target alternatives;
- reverse caller links for the active session epoch;
- explicit residual-target/external-effect alternatives;
- rule/support references and independent target completeness proofs.

Discovery automatically submits TargetEvidence to the session. Traversal through that session sees the new relation immediately in the next stable epoch. Public users do not need to call update_call_targets manually.

Refactor the existing resolver to read a query environment for targets and machine facts. Do not temporarily mutate/restore the default GlobalDataFlowService, clone all local graphs, or implement CALL/RETURN traversal again in class-recovery.

The union of a callsite's possible targets is useful for scheduling. Actual transfer relations remain context-qualified: VT_A under receiver/context A must not indiscriminately use a target justified only by VT_B under context B.

### 10.3 Completeness and pending bodies

An exact closed target set requires a proof that all possible target-expression values are covered under that context, table bytes are valid at that state, and no unmodeled alias/store/external path remains.

- Known candidate plus residual unknown is open.
- Missing target body is a pending address and an unknown effect, even if the code address is known.
- Budget overflow is open, not a silently truncated exhaustive list.
- A writable table is interpreted through its current memory version, not frozen initial image bytes.
- A candidate target can remain May when an abstract path is spurious; it cannot support a Must conclusion by itself.
- BRANCHIND with modeled local CFG successors is not CALLIND. Tail calls reuse the caller continuation instead of pushing a false return frame.
- Callback/event/registry edges require an explicit supported environment relation; opaque registration does not create an immediate ordinary call.

Observing discriminator=1 and VT_A together in one constructor does not establish a universal discriminator-to-vtable law. That correlation can guide a candidate hypothesis, but other objects, later writes or external construction remain possible. Exact dispatch requires same-subject/current-state evidence or a separately supported invariant; a type-family guess cannot close an unknown target set.

### 10.4 Construction, destruction, and ABI details

Retain table assignment chronology and lifecycle phase. A constructor installing Base then Derived tables is not evidence of two simultaneous live classes. Destruction/deallocation terminates current state; address reuse starts a new lifetime abstraction.

Support multiple vfptrs and reversible receiver adjustments. For secondary_this=complete+0x10, a thunk subtracting 0x10 reaches the complete object; its field +0x20 is secondary-relative +0x10. These are SubobjectAt/AddressTransform relations, never ExactBits.

For the mandatory virtual diamond:

    left vbptr location  = complete + 0x08
    right vbptr location = complete + 0x20
    left table delta     = signed +0x38
    right table delta    = signed +0x20
    both shared bases    = complete + 0x40
    shared base field    = complete + 0x48

Use actual signed table contents and explicit origin conventions. Unknown/negative/swapped displacements remain supported symbolic cases. ABI recognition is a plug-in over machine evidence with separate MSVC-like and Itanium schemas; it must not hard-code one layout into the generic engine.

Covariant return adjustments use matched caller continuations and preserve null-guard behavior. RTTI can strengthen a hypothesis when schema-validated; it is optional evidence, not an assumed field at every table[-1].

## 11. Rule execution, fixed points, and recursion

### 11.1 Fact engine

Use a typed rule engine with interned relation tables and indexed watchers. A rule declares input relation kinds, output kinds, interpretation domain, precision effect and stable version. Evaluate only new tuples or changed abstract states.

Illustrative rules:

| Rule | Premises | Conclusion |
|---|---|---|
| Exact transfer | Proven full-range identity, compatible occurrence context | ExactBits relation and compatible type-use transfer |
| Address use | Memory access plus normalized address | DataPointer use and owner-relative AccessObservation |
| Contents use | LOAD/STORE content occurrence | Field-slot read/write type constraints |
| Range use | Transparent mapping plus selected payload use | Logical range observation and field interpretation candidate |
| Guard refinement | Same subject/path/epoch plus typed predicate | Conditional value/object view |
| State store | Exact/weak write, alias and path facts | New current-state alternatives |
| Pointee propagation | Supported slot interpretation plus dereference | Nested type constraints without flattening owners |
| Call binding | Target alternative plus authoritative boundary resolution | Contextual formal/actual and return bindings |
| Table dispatch | Table value, slot mapping, memory contents and target use | Session TargetEvidence |
| Shared layout | Compatible owner views plus supported fields | Common observed requirements and variant alternatives |
| Tag transfer | Tag assignment plus approved typed relation | Derived contextual tag annotation |

Store canonical AND-premise derivations. Independent derivations are OR alternatives. Observations are grounded in machine facts; derived facts need a finite proof path back to grounded facts. A cycle alone cannot justify a new type/target.

When the last external support for a propagated SCC fact disappears across a fresh build, only that unsupported consequence disappears. Raw local access observations inside still-installed functions remain; lack of invocation reachability does not erase the machine instructions.

### 11.2 Solver strata and the may/must trap

New targets or alias alternatives can invalidate a previous universal preservation claim. A naïve “facts only grow, so all conclusions are permanent” implementation is wrong.

Use these strata:

1. **Ground facts:** immutable machine observations, explicit profile facts, checked image bytes and supported user constraints.
2. **May closure:** possible flow, abstract addresses/points-to, candidate targets, escapes and read/write effects. Unknown remains an alternative where the candidate universe is open.
3. **Certification:** recompute must-current state, preservation, exact bindings and exhaustiveness against the complete may snapshot of this epoch.
4. **Interpretation:** solve contextual type/layout/tag consequences using the appropriate precision.

When a new target or may effect appears, advance the session epoch, invalidate dependent certifications, and recompute their strata. Do not put provisional must claims into irreversible union-find components.

May evidence can conservatively retain extra possibilities. A narrowing optimization must not become proof by silently removing unsupported alternatives. If it removes possibilities, its certificate and dependencies must be explicit and the affected certification stratum rerun.

Only publish after the strata agree on a fixed point, or publish an explicitly partial immutable model if policy allows budget exhaustion. A timeout/cancel does not expose half-built state.

### 11.3 Worklist outline

    acquire coherent program view
    enumerate functions and ground observations in stable order
    create type/occurrence subjects from use, not oracle families
    enqueue ground fact deltas
    repeat:
        solve may relations and pending boundary demands
        submit newly justified target evidence to session
        if may closure or target epoch changed:
            invalidate dependent certifications
            certify state and boundary guarantees conservatively
        propagate type, field, context and tag constraints
        enqueue consequences and newly enabled machine demands
    until no eligible delta remains
    verify proof grounding, reference closure and conservative frontiers
    canonicalize dense handles, serialize and atomically publish

Maintain explicit pending dependencies so “not yet analyzed” is distinct from “proved absent”. Missing data never becomes a negative type fact.

### 11.4 Recursion and summaries

Use iterative SCC processing for call/memory/value dependencies. Do not recurse on the host stack along a 10,000-function chain.

First implement a raw traversal/reference mode for small fixtures. Then derive **FunctionTransferSummary** templates from Global DFG:

- symbolic demanded entry ports, return ports and memory paths;
- exact/possible transfer maps and typed constraints;
- guards parameterized by subject bindings;
- callsite-matched continuation relations;
- read/write/escape and unknown effects;
- source witness references and dependency fingerprints.

Summaries are generated accelerators, not prerequisites supplied by another analysis or a second semantic DFG. Raw and accelerated analysis must produce the same canonical evidence on complete small cases.

Instantiate type variables and object bindings at call contexts without cloning every callee-local value. Generic identity/utility functions remain polymorphic. Repeated calls to the same static callee do not merge actual arguments or return along each other's continuations.

Context abstraction bounds explicit call strings and object paths. Matched summary edges preserve caller/return pairing after recursive depth is abstracted. Widening adds Unknown where distinctions are lost.

### 11.5 Termination argument

The configured abstract domain must be finite:

- finite input node/edge/byte anchors;
- bounded context equivalence classes and pointer-path vocabulary;
- finite candidate addresses from the manifest, with Unknown for unbounded dynamic computation;
- finite selected bit intervals/affine terms under policy;
- bounded type constructors with recursive references;
- bounded state constant sets/interval partitions and predicate DAGs.

Each may round inserts a new canonical tuple or advances an abstract state; duplicate insertion is a no-op. Certifications are recomputed only when their declared input version changes. Widening order is deterministic. At the configured bound, stop with a scoped frontier instead of spinning or pretending convergence.

Parallel extraction, when added, merges facts in canonical batches. Arrival order must not decide which contexts survive widening or which type becomes a representative.

## 12. Semantic tags

### 12.1 Assignment scope

Support explicit assignments to a type subject, field slot, exact value group, scalar semantic domain, or contextual occurrence. The API must distinguish these scopes.

Example:

    assign Ammo to the quantity read from weapon.ammo
    exact copies and matched returns inherit Ammo
    integer quantity + literal 1 inherits Ammo under NumericQuantity policy
    the literal, comparison Boolean and address operands do not inherit Ammo

For a 128-bit load containing several fields, tagging one selected 7-bit occurrence must not tag unrelated lanes or the full container.

### 12.2 Propagation policies

Provide reviewed policies, not an unconditional traversal:

- ExactValue: exact whole/slice movement with compatible interpretation.
- NumericQuantity: approved same-domain arithmetic operands/results, with units and role checks.
- TypeWide: attach to compatible type views and their occurrences.
- FieldRole: attach to accesses of one contextual slot.
- ExplicitOnly: stop at transformations unless another assignment is given.

Addition of two independently tagged quantities requires domain compatibility. Multiplication/division can change units; two unrelated integer operands are not automatically one semantic domain. Pointer arithmetic and dereferences preserve their explicit address/slot/contents roles.

Derived tags retain source assignments and relation proofs. Conflicting tags can coexist under disjoint contexts; overlapping conflicts are queryable diagnostics, not silent last-writer-wins.

### 12.3 Model and tag overlay

Keep immutable machine/type PSM separate from an immutable TagOverlay derived from assignments. Tags can be added to a completed model without rebuilding Global DFG. Tag closure may be cached/materialized with model, assignment and policy fingerprints.

SemanticDomain membership can be a factored/paged projection of approved meaning relations. It is derived under a declared policy and type/context constraints, rather than globally merging every numeric dependency. Uncertain domain links produce conditional/may tags and remain distinguishable from unconditional membership.

An ordinary node query joins its context views with the chosen tag overlay. It does not write a tag into every original P-code node or append millions of project events.

## 13. Contracts, modules, and dependency ownership

### 13.1 Public API shape

Names below are planned, not current symbols:

| Contract | Required behavior |
|---|---|
| IClassRecoveryService::build | Input Global DFG program view plus policy and optional explicit constraints; no candidate roots/family IDs |
| BuildPolicy | Budgets, interpretation capabilities, deterministic scheduling, partial-result policy and cancellation |
| ProgramSemanticSnapshot | Immutable model ID, source manifest, statistics, completeness and compact model handle |
| find_node_views | StableNodeRef, optional context/range filter, paging; returns every supported interpretation |
| get_group/get_type/query_fields | Immutable view with supports, context alternatives and unknown frontiers |
| query_dispatch | Contextual targets, table/slot evidence, pending bodies and residual completeness |
| explain | Bounded proof paths and unmet prerequisites for a requested relation/field/tag |
| build_tag_overlay | Explicit assignments and reviewed propagation policy over one model generation |
| encode/decode_snapshot | Versioned durable semantic arrays; reject stale/corrupt references |
| ISemanticArtifactStore | Injected checked staging/spill/page I/O with cancellation and byte limits; separate from project events/SQLite |

Build returns typed errors for malformed input, stale snapshots, unsupported mandatory capabilities, I/O/resource exhaustion and cancellation. Unsupported local semantics can yield an incomplete model when policy explicitly permits it. Count/offset arithmetic and serialized bounds must be checked.

### 13.2 Proposed file layout

Create the service only during implementation. This documentation task does not create placeholder code.

    core/contracts/class_recovery.cppm              public aggregate interface
    core/contracts/class_recovery/README.md
    core/contracts/class_recovery/semantic_identity.cppm
    core/contracts/class_recovery/semantic_model.cppm
    core/contracts/class_recovery/semantic_query.cppm
    core/contracts/class_recovery/semantic_policy.cppm
    core/contracts/class_recovery/semantic_storage.cppm
    services/class-recovery/README.md
    services/class-recovery/CMakeLists.txt
    services/class-recovery/build.bat
    services/class-recovery/src/README.md
    services/class-recovery/src/class_recovery_service.cppm
    services/class-recovery/src/program_semantic_model.cppm
    services/class-recovery/src/source_graph_adapter.cppm
    services/class-recovery/src/semantic_fact_store.cppm
    services/class-recovery/src/semantic_rule_engine.cppm
    services/class-recovery/src/semantic_context_store.cppm
    services/class-recovery/src/semantic_memory_analysis.cppm
    services/class-recovery/src/type_constraint_solver.cppm
    services/class-recovery/src/field_layout_analysis.cppm
    services/class-recovery/src/virtual_dispatch_analysis.cppm
    services/class-recovery/src/semantic_tag_projection.cppm
    services/class-recovery/src/semantic_snapshot_codec.cppm
    services/class-recovery/tests/README.md
    services/class-recovery/tests/CMakeLists.txt
    services/class-recovery/tests/fixtures/README.md
    services/class-recovery/tests/reports/README.md
    services/class-recovery/tests/... separate unit/integration modules

Keep each primary class in its own cppm module. Contracts contain DTOs/handles and interfaces, not graph pointers or runtime storage dependencies. Use module names with class_recovery even though the requested directory uses class-recovery.

Add ReCode::ClassRecovery and a focused build.bat class_recovery mode. Use existing vcpkg dependencies first. Do not introduce a new SAT/SMT, graph or database dependency without a measured need and a separate dependency review.

### 13.3 Existing Core vocabulary

Reuse stable SubjectRef, type-level distinctions and canonical condition concepts. Extract/adapt the type-independent Boolean vocabulary so Global DFG/PSM do not import decompiler-owned graph semantics through an existing condition module.

Existing StructField proposals express nonnegative byte ranges; PSM must additionally retain signed subobject offsets, affine arrays, bit ranges, memory epochs and alternate interpretations. A later projection into Core hypotheses needs a versioned extension/adapter, not truncation of this information.

Do not persist every raw PSM observation as a heavyweight hypothesis/event JSON object. Services return data/proposals; runtime remains responsible for storage and commit ordering. A future project adapter can export selected type/field/tag conclusions with stable supports.

Spill files and large array pages use an injected artifact-store capability. The standalone tests can supply a filesystem implementation; the service must not hard-code project paths, write events.log, or own SQLite commit ordering. Its codec and immutable publication protocol remain usable independently of runtime integration.

### 13.4 Source coherence and publication

Pin graph/data/base-target manifests for a build. Session overlays are isolated from external mutation. If a source cannot be pinned, detect revision drift and reject/restart the build with a typed diagnostic; do not combine two binary revisions.

Write a staging model and validate its references/checksums before publication. Cancellation, disk-full and serialization failure leave the previous published generation available. PSM rebuilds do not overwrite source graph provenance or user assignments.

## 14. Compact storage and 200,000-function scale

### 14.1 Source-graph repository

Replace all-bodies-pinned semantic enumeration with:

- paged function manifest containing identity, body digest, call/memory summary directories and repository locator;
- scoped GraphLease for bounded resident body access;
- canonical input/body storage independent of the PSM generation;
- LRU or clock cache with an explicit byte budget;
- compact callsite/entry/global-interval directories using stable refs, not shared_ptr ownership;
- cursor cancellation and short lock scopes so long analysis does not hold the service publication lock.

Eviction unloads data, not a function from the program. It must not call remove_function, destroy call targets, or change the snapshot identity. get_local_graph compatibility can use a lease-backed shared handle, but whole-program inventory must not pin every body.

### 14.2 Semantic representation

- Dense 32-bit handles where counts fit; checked segmented/64-bit representation when they do not.
- Separate tables for strings, function identities, ranges, affine expressions, predicate nodes, contexts and proof recipes.
- Columnar/sorted relation tables and CSR-style adjacency; compressed postings for node/group membership.
- One static observation per source operation/range/role, with separate contextual bindings.
- Shared proof DAGs/recipes; do not copy full provenance paths into every row.
- Context templates and argument substitutions; do not materialize the Cartesian product of callers, guards and type alternatives.
- Store only explicit type constraints and recursive references, not repeatedly expanded type trees.
- Spill sorted fact batches and indexes to temporary files under a configurable working-memory budget.
- Read groups/types/fields without loading DFG bodies. Load source operations only for detailed provenance rendering.

Do not over-deduplicate: two distinct LOAD instructions are independent supports even if all offsets and widths match. Deduplicate their field shape, context formula and normalization data while retaining both source anchors.

### 14.3 Sizing example, not a performance claim

200,000 functions at 500 relevant value occurrences each imply 100 million occurrences. A 4-byte node-to-group column alone is about 400 MB; an 8-byte binding is about 800 MB. Another 16-32 bytes per occurrence would add 1.6-3.2 GB before contexts, fields and proofs.

Therefore “compact groups” alone do not solve the memory requirement. The implementation needs disk-backed lookup/arrays, sparse split-range/context rows, bounded active working sets, and realistic measurements of fact/context density. Function count is not a sufficient size metric.

Track separate resident memory budgets for graph cache, active solver state, output pages, and transient serialization. Disk growth has its own limit. Exhaustion yields a scoped partial result or an error; it cannot be reported as a completed complete model.

### 14.4 Query cost and adversarial behavior

Node lookup should be a per-function dense-directory lookup plus paged binding access. Group/field/tag queries should pay for the requested result page and needed proof expansion, rather than rescan functions.

No claim of unconditional linear time: alias sets, subtype constraints, recursive contexts and indirect targets can explode. Avoid pairwise all-types shape comparison and STORE-to-every-LOAD materialization. Bound difficult domains with explicit Unknown and report the exact approximation.

Measure source bytes, model bytes, bytes per occurrence/observation/context, peak RSS, graph leases/cache misses, spill volume, relation insertions, duplicate hits and worklist revisits. Keep machine-dependent durations and RSS out of golden Markdown.

### 14.5 Persistence and reload

Use a versioned binary/array format for large PSM snapshots, with a small manifest and optional diagnostic JSON export. Store offsets/lengths/checksums, schemas, source content hashes, rule/policy versions and table dependencies.

Validate before publication: out-of-range handles, truncated arrays, duplicate conflicting IDs, invalid bit spans, noncanonical guards, unexpected cycles and stale function/data fingerprints must fail cleanly. mmap is an optimization, not a correctness requirement.

Stable semantic IDs are generated from canonical subject/meaning/context keys; numeric array handles are generation-local. Equivalent input order produces the same canonical content. Old references cannot bind to recycled numeric handles after reload.

## 15. Rebuild policy and attachment interpretation

The user's request authorizes implementation against this plan and accepts rebuilding the semantic model from scratch. The attachment supplies mandatory acceptance coverage and is not an optional or deferred fixture.

| Attachment item | Binding interpretation for this plan |
|---|---|
| S1, S2, S3, canonical mini-fixtures and required variants | All remain required; no family is silently dropped |
| Original baseline preservation | Preserve current source/oracle/goldens and explicitly reconcile historical counters |
| Incremental live split/retraction and affected-only PSM recomputation | Deferred optimization; every changed input may trigger a new complete PSM build |
| M0-M21 outcomes and disappearing support | Required on fresh builds; stale target/field/context/tag support must disappear from the new model |
| Zero local SSA rebuilds for a target-only change | Required for unchanged Global DFG bodies, even when PSM is fully rebuilt |
| Mutation-order and cold-build equivalence | Required canonical final-content checks; two runs alone do not replace an independent semantic oracle |
| Manually installed target stages | Permitted for isolated DFG-boundary tests; production automatic-dispatch fixtures must derive targets from dataflow/table bytes |
| No FunctionSummary prerequisite | Raw traversal path lands first; internally derived summaries later require differential equality |
| Illustrative MULTIEQUAL and post-call placeholders in section 11 | Author actual Low P-code and decoded CFG; let the builder create SSA PHIs/call effects. Do not inject oracle SSA or a fake post-call opcode |
| Example update-report flag | Use the repository's shared VERIFY/REWRITE CMake mode, not a second snapshot system |

Full rebuild simplifies source deletion and group splitting between generations. It does not remove the need for call/alias certification invalidation within one build as new facts are discovered.

## 16. Test strategy beyond the attached fixture

### 16.1 Unit contracts

| Suite | Meaningful assertions |
|---|---|
| StableReference | Same inputs across process/reload/order map identically; op/value ID collision; PHI cycle anchors; body/ABI/data changes reject stale references; checked hash collision |
| FactStore | Exact tuple dedup, independent supports retained, canonical serialization, handle overflow, spill/reload equivalence |
| ExactValueGroups | COPY full/slice identity; casts and subrange mappings retain interpretations; computed relation never unions groups |
| TypeConstraints | Scalar domains, pointer/data/code distinction, read/write variance, polymorphic helper instantiation, recursive types, ambiguity and conflicts |
| ContextStore | OR across callers, AND within a path, exact PHI edge occurrence, unrelated subject rejection, unknown third caller |
| PredicateSemantics | Signed/unsigned widths, float unordered/NaN, truncation, masks, contradictory same-epoch predicates, feasible different-epoch predicates |
| MemoryState | Strong/weak updates, byte overlap, unknown call havoc, no-alias preservation, loop joins, volatile/atomic/open external state |
| AddressPaths | Signed constant/affine normalization, multi-index terms, pointer LOAD versus subobject addition, symbolic virtual-base deltas |
| RangeEvidence | Bit maps, endianness, sign/zero fill, inversion, computed influence, preserve versus update, multiple consumers and nonterminal uses |
| DispatchSession | Independent sessions, contextual target filters, residual Unknown, pending body, target/data fingerprint, default service unchanged |
| Worklist | New state at visited node is processed; duplicate delta is not; rootless SCC; external support required for cyclic proof |
| SemanticTags | Ammo through approved arithmetic/returns; no literal/Boolean/address contamination; disjoint contexts; conflicting tags; field bit-slice scope |
| SnapshotCodec | Corrupt/truncated/out-of-range data, canonical order, schema migration/rejection, cancellation and atomic publication |
| PagingAndEviction | Group queries without graph bodies, provenance reload, lease lifetime, deterministic paged inventory, cold cache equivalence |

### 16.2 Additional integration tests specific to the requested model

1. **DiscoversAllSubjectsWithoutCandidates:** only Global DFG program input; first machine input is scalar, receiver is later/stack input, hidden sret uses RCX, and unrelated/disconnected functions exist. Assert coverage and correct owners.
2. **CopiesDoNotEraseInterpretation:** one bit pattern used as integer, data pointer and float reinterpretation; exact movement does not force one selected source type.
3. **GlobalAssignmentsKeepWriterAlternatives:** two functions write different pointer/scalar sources to a global; a third reads it. The slot view aggregates types/tags while writers remain distinct values and lifetimes.
4. **GenericHelperPreservesIndependentInstances:** two unrelated same-shaped objects pass through one return relay; fields remain context-specific and no object/type union follows from the helper alone.
5. **CallerContextsJoinWithoutCrossProduct:** type=1/type=2 plus unknown caller; later nested branches must preserve predicate correlation instead of inventing every combination.
6. **NestedSlotTypeReachesClosure:** two related owner views reveal +0x4 and +0x8 on the same compatible pointer-slot type; conflicting discriminator variant of that slot remains separate.
7. **PackedFieldsSurviveRealConsumers:** 3/7/6-bit fields feed arithmetic, branch, call, and recomposition uses without artificial self-COPY or terminal sinks. Observe extraction ranges even when intermediate values have consumers.
8. **PreservedBitsAreNotDeclaredFields:** a mask only preserves bits during a wide store; retain transfer/coverage evidence without a Must source-member declaration.
9. **WideStructCopyConnectsNarrowField:** LOAD128/STORE128 and 8-byte copies followed by four-byte reads; exact field source maps and computed lane modifications remain distinct, including an interprocedural copy.
10. **TagAmmoAcrossProgram:** tag one quantity; verify exact copies, two matched return callsites, global-slot use and approved +1 update. Pointer offsets, control results, constants and other packed fields must remain untagged.
11. **VtableDiscoveryUnlocksMoreDiscovery:** constructor state resolves CALLIND A; A stores a nested pointer/table that resolves CALLIND B; B reveals a new field/type relation. Assert multiple productive rounds and no manual target updates.
12. **NewMayTargetInvalidatesGuarantee:** begin with a preserving candidate and then discover a mutating candidate; final state must not retain the earlier must-tag/vptr preservation certificate.
13. **RepeatedReturnContextsStayDistinct:** identity and scalar x+1 helper called twice with different actuals and discriminators; assert separate returns and tags, including recursion/tail relay.
14. **DataOnlyRevisionChangesDispatch:** table bytes/relocations change with code fixed; fresh PSM changes targets/adjustments and unchanged local DFG content IDs remain unchanged.
15. **NodeLookupExplainsEveryOccurrence:** query interior register/unique/const nodes, virtual transit ports and selected bit ranges; return multiple contextual views where needed and explicit unknown for uninferred scalars.
16. **EvictedSourceGraphsRetainSemanticQueries:** serialize model, evict all nonleased bodies, query fields/types/tags, then resolve provenance by reloading exact content.
17. **BudgetAndCancelRemainHonest:** force independent context/alias/range/type/target budgets and cancellation; every lost distinction has a frontier, previous published model remains valid.

### 16.3 Independent correctness checks

- Machine preconditions precede recovery assertions: raw operations/widths, CFG/PHI slots, decoded call boundaries, profile rules, and table bytes.
- Compare exact observed accesses and owner/path/epoch/context/bit maps, not only layout count.
- MUST observations/relations must be present with adequate precision; MUST NOT relations must be absent as proven claims. MAY source interpretations are scored and explained.
- A slow bounded reference evaluator for small synthetic inputs checks call matching, memory fragments, guard projection and range composition independently of optimized summary tables.
- Verify raw versus accelerated canonical evidence when neither mode hits a budget. When one is partial, compare common sound facts and report the limit instead of declaring equality after deleting uncertainty.
- Metamorphic tests rename oracle labels, reorder installation, relocate addresses with updated relocs, duplicate code at another address, vary extraction order and disable debug-type inputs.
- Running the same analyzer twice proves determinism, not semantic correctness. Retain independent expected machine manifests and negative oracles.

## 17. Mandatory attachment coverage matrix

The detailed source declarations, bodies and variants remain in [the original specification](RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md). This matrix assigns implementation obligations. Every named family's required variants are included, even where a row summarizes them.

### 17.1 S1: static flow, memory and scalar types

| Case | Required positive result | Required negative/uncertainty result |
|---|---|---|
| S1.1 | Exact pointer return relay and separate +0x10/+0x18/+0x08 access provenance | No source prototype dependency; no return-address-as-value inference |
| S1.2 | Two calls share callee code but keep their argument/return bindings; scalar x+1 variant | No cross-callsite returns or a==b union |
| S1.3 | PHI/SELECT alternatives, duplicate incoming edge occurrences and loop fixed point | No object union; bounded cycle handling |
| S1.4 | Pointer slot and separate child owner; conditional return alternatives | No parent/child flattening or unconditional identity |
| S1.5 | kind=1/kind=2/unknown caller contexts at one static access | No conjunction of exclusive tags or closed-world type set |
| S1.6 | Constructor state across blocks, conditional overwrite and no-clobber call contracts | Unknown/may-alias calls remove current-state proof |
| S1.7 | Inequalities, signed/unsigned/range/mask predicates and subject identity | No !=1 as variant1, unrelated q guard, or infeasible same-epoch access |
| S1.8 | Conditional packet/tagged-union layout candidates | No unsupported C++ inheritance/vptr declaration |
| S1.9 | Reversible embedded subobject offset and separate pointer dereference path | No equal pointer bits or forced source nesting from addition alone |
| S1.10 | Two/three-level pointer paths, null alternatives, recursive link type | No one runtime object for a list; bounded depth and cycles |
| S1.11 | AoS, 2D grid and SOA equations, strength-reduced indices and guard bounds | No SOA/AoS merge, invented bounds or parent-relative inner-field mistake |
| S1.12 | Unaligned packed byte spans, overlapping reads, bitfields and alternative views | Wide access cannot erase small fields or prove a source union |
| S1.13 | Integer/float/vector/pointer use constraints and downstream pointee fields | No every-64-bit-load pointer, fixed signed declaration or invented vec4 |
| S1.14 | Partial register profiles, XMM, fifth stack input and hidden sret variants | No high-bit preservation on EAX zero extension; no RCX-is-this assumption |
| S1.15 | Distinct global/TLS/stack origins, stack lifetimes, spills and escaping addresses | No merge by shape or stack spills as heap fields |
| S1.16 | Distinct same-shaped Account/Car source origins and generic helper bindings | No proved SameType from shape, helper or PHI |

S1.15's dedicated lifetime fixture is in [class_recovery_lifetime_integration_tests.cppm](../../services/class-recovery/tests/class_recovery_lifetime_integration_tests.cppm).
It complements the existing RAM/TLS/dynamic-realignment coverage with an unknown-effect stack-slot reuse boundary,
a stack address published through a global pointer slot and consumed from another function, and a receiver pointer
spilled to an RSP-relative slot. The generated paired reports are
[S1_15StackEscapePointerSlotReuse](../../services/class-recovery/tests/reports/semantic_model/S1_15StackEscapePointerSlotReuse.md)
and its raw [Global DFG traversal report](../../services/class-recovery/tests/reports/global_dfg/memory/S1_15StackEscapePointerSlotReuse.md).

### 17.2 S2: virtual dispatch and inheritance mechanisms

| Case | Required positive result | Required negative/uncertainty result |
|---|---|---|
| S2.1 | Independent source oracle and explicit canonical object/table images | Oracle names/types are excluded from analyzer input |
| S2.2 | Base→derived vfptr chronology; slot loads; automatically resolved update targets | No exhaustive target set before proof or simultaneous base/derived live type |
| S2.3 | Returned pointer reaches vfptr/CALLIND through two correctly matched calls | No cross-receiver or cross-return contamination |
| S2.4 | Function-pointer table candidate and dispatch evidence | Callback table is not proven compiler C++ vtable |
| S2.5 | Separate table/slot/function identities with shared implementation | Shared code does not merge source types/tables |
| S2.6 | Primary/secondary vfptrs, this-0x10 thunk and complete-object health+0x20 | Subobject transform is not ExactBits or a separate allocation |
| S2.7 | Covariant adjusted return to the correct caller; null-preserving thunk | No wrong origin or unconditional arithmetic on null |
| S2.8 | Shared virtual-base address via signed vbtable data; all declared order/offset/unknown variants | No duplicated shared base or hard-coded universal ABI |
| S2.9 | Virtual destructor evidence, ordered vptr changes and lifetime end | No live type after destruction/deallocation or stale address-reuse state |
| S2.10 | Table[-1] metadata provenance and distinct optional MSVC/Itanium schemas | No arbitrary data treated as RTTI; RTTI absence remains open |
| S2.11 | Equivalent field observations from direct/indirect/inlined lowering | No invented virtual call for an inlined body; dead fields not demanded |

S2.1's independent source oracle and canonical object/table image fixture are implemented in
[class_recovery_virtual_family_integration_tests.cppm](../../services/class-recovery/tests/class_recovery_virtual_family_integration_tests.cppm).
The paired [semantic-model report](../../services/class-recovery/tests/reports/semantic_model/S2_1CanonicalVirtualFamilyImageOracle.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/control_flow/S2_1CanonicalVirtualFamilyImageOracle.md)
show the oracle-only Entity/Vehicle/Ped declarations, exact 0x20-byte base and derived field offsets, three-slot table
images, both vptr relocations, and separate `+0x08` update-slot CALLIND routes. The fixture verifies that analyzer
inputs contain only generic machine labels and image/relocation facts. This closes the S2.1 fixture gate; all remaining
S2 and S3 rows remain required.

S2.2 is covered by the extended
[vptr phase integration case](../../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm):
an Entity-table query dispatches after the base vptr STORE and before the Vehicle vptr STORE, then a Vehicle-table
query dispatches after the derived STORE. Exact reaching-STORE and table-slot provenance is checked at both sites;
each site retains a residual unknown target, and its single listed candidate is phase-specific rather than a claim
that base and derived targets are simultaneously live or that the target set is exhaustive. The paired
[semantic report](../../services/class-recovery/tests/reports/semantic_model/VptrTransitionsFollowConstructionAndDestructionPhases.md)
and [Global DFG report](../../services/class-recovery/tests/reports/global_dfg/interprocedural/VptrTransitionsFollowConstructionAndDestructionPhases.md)
show this chronology alongside destruction and address reuse. This closes the S2.2 fixture gate.

S2.3 is covered by
[ReturnedPointersReachTheirMatchedVirtualDispatches](../../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm):
two caller sites pass distinct object pointers through one identity-return bridge, and each returned pointer resolves
only its matching object's vptr, slot and CALLIND candidate. The test checks exact per-call RAX and RCX bindings,
reports separate transparent traversal routes, and keeps residual unknown targets visible. Its paired
[semantic-model report](../../services/class-recovery/tests/reports/semantic_model/ReturnedPointersReachTheirMatchedVirtualDispatches.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/memory/ReturnedPointersReachTheirMatchedVirtualDispatches.md)
show the two callsite-specific return paths. This closes the S2.3 fixture gate.

S2.4 is covered by
[FunctionPointerTableDispatchDoesNotProveCxxVtable](../../services/class-recovery/tests/class_recovery_virtual_family_integration_tests.cppm).
The fixture reads an opaque registry's pointer field and a selected function-pointer slot from read-only image data;
the relocation resolves one installed callback body while the unselected slot is excluded and residual unknown remains.
The source sketch is report-only, and assertions reject SameType/subobject promotion for the callback target. Raw
value-flow traversal explicitly stops at the image LOAD boundary, while the separate semantic static-dispatch path
retains the relocation provenance. The paired
[semantic-model report](../../services/class-recovery/tests/reports/semantic_model/S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/memory/S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable.md)
show both views and their different memory boundaries. This closes the S2.4 fixture gate; S2.5 and later remain required.

S2.5 is covered by
[MultipleTablesMayShareOneImplementation](../../services/class-recovery/tests/class_recovery_virtual_family_integration_tests.cppm).
Two separate object image slots reference different three-entry table images; each selected `+0x08` slot has its own
absolute address, but both relocations point to the same installed Low-P-code implementation. The test requires two
separate CALLIND facts and two distinct image-read routes while requiring one shared function identity. It also rejects
a SameType or subobject relation between the two table-pointer views based solely on that shared target. The paired
[semantic-model report](../../services/class-recovery/tests/reports/semantic_model/S2_5MultipleTablesShareOneImplementation.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/control_flow/S2_5MultipleTablesShareOneImplementation.md)
show the separate callsite routes and their shared image target. Focused snapshot rewrite and full Class Recovery
verification both passed, including Mermaid parsing. This closes the S2.5 fixture gate; S2.6 and later remain required.

S2.6 is covered by
[RebasesSecondaryReceiverToCompleteObjectBeforeFieldAccess](../../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm).
The driver stores separate primary and secondary vfptrs at complete-object offsets `+0x00` and `+0x10`; each
indirect call retains its own reaching STORE, immutable table-slot relocation, and residual unknown target. The
secondary route passes the `+0x10` view to a thunk that computes `this - 0x10` before calling the health method.
The model records `SubobjectAt(+0x10)` and the signed inverse address expression without an `ExactBits` relation or a
separate-allocation claim. The health LOAD remains canonically at complete-object `+0x20`; its caller-relative
secondary-view row is explicitly a may-strength call-context projection with delta `-0x10`, not an unconditional
field declaration on another type. The paired [semantic-model report](../../services/class-recovery/tests/reports/semantic_model/S2_6SecondaryVfptrAdjustsToCompleteObject.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/control_flow/S2_6SecondaryVfptrAdjustsToCompleteObject.md)
show the target routes, adjustment, field evidence, and traversal. Focused REWRITE and full Class Recovery VERIFY
both passed, including Mermaid parsing. This closes the S2.6 fixture gate.

S2.7 is covered by the already-present
[PreservesNullOnCovariantSecondaryBaseReturn](../../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm)
fixture. Its Low P-code thunk branches on the implementation's RAX result: the zero branch reaches RETURN without
changing RAX, while only the nonzero branch adds `+0x10`, copies that value to RAX, and rejoins. The return resolver
is queried at the exact caller/thunk callsite and must retain two complete guarded alternatives; assertions match
the unchanged implementation result to `== 0`, the adjusted COPY result to `!= 0`, and the local typed guard on
the adjustment. The caller then reads the Base field at `+0x08` from the returned RAX value, and a negative check
rejects rebasing it as complete-object `+0x18`. The computed pointer has a conditional `SubobjectAt(+0x10)` relation
and no ExactBits identity. The paired [semantic-model report](../../services/class-recovery/tests/reports/semantic_model/CovariantPointerReturnPreservesNullBeforeSecondaryBaseAdjustment.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/memory/CovariantPointerReturnPreservesNullBeforeSecondaryBaseAdjustment.md)
show the guarded branch, matched return route, caller read, and backward/forward traversal. Focused VERIFY and full
Class Recovery VERIFY pass, including Mermaid parsing. This closes the S2.7 fixture gate; S2.8 and later remain
required.

S2.8's signed-table core now has both the noncanonical negative-displacement route and the canonical positive
layout. The existing `ResolvesTwoVbtableRoutesToOneVirtualBaseView` fixture reads `+0x38` and sign-extended `-0x18`
from independently relocated vbtable images, merges only the resolved shared address, preserves the right intermediate
base, resolves a virtual call from the shared base, and rebuilds after changing only the right entry. Its paired
[semantic-model report](../../services/class-recovery/tests/reports/semantic_model/VbtableRoutesResolveOneSharedVirtualBase.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/control_flow/VbtableRoutesResolveOneSharedVirtualBase.md)
show the original route; the [mutation report](../../services/class-recovery/tests/reports/semantic_model/VbtableDataMutationRetractsSharedVirtualBase.md)
and [unmapped-entry report](../../services/class-recovery/tests/reports/semantic_model/UnmappedVbtableEntryRemainsUnresolved.md)
show retraction and the unresolved external-table boundary. The new
`ResolvesCanonicalPositiveVbtableRoutesInReverseOrder` fixture puts the right subobject at `+0x18`, its vbptr at
`+0x20`, and processes that route before the left route. Exact signed entries `+0x20` and `+0x38` both resolve to
complete-object `+0x40`; assertions require two must-strength SubobjectAt relations supported by their distinct table
LOADs, the shared field owner at `+0x08`, and a separate `+0x18` intermediate base. The paired
[semantic-model report](../../services/class-recovery/tests/reports/semantic_model/VbtableCanonicalPositiveRoutesConverge.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/control_flow/VbtableCanonicalPositiveRoutesConverge.md)
include backward/forward Mermaid traversals and exact image evidence. The backward raw traversal is partial at its
unmodeled image-memory dependency; the semantic model itself is complete with no frontiers, and the report explains
that these are separate boundaries. The focused three-case REWRITE/VERIFY checks and the full Class Recovery VERIFY
pass, including Mermaid validation.

`CallsThroughEachDiamondViewKeepDistinctReceivers` now exercises three `CALLIND` operations that use one common
method target through receiver addresses complete-object `+0x00`, right-base `+0x18`, and table-resolved virtual-base
`+0x40`. It computes all three targets from the image before invoking any callee, verifies all three candidate sets
retain the same method entry and an explicit unknown alternative, and checks three distinct RCX actuals map to the
same method formal only as MAY call-argument relations. The `+0x40` SubobjectAt fact must cite the exact signed
vbtable-entry LOAD, while `+0x18` remains a separate intermediate view. Its paired
[semantic-model report](../../services/class-recovery/tests/reports/semantic_model/DiamondDispatchKeepsThreeReceiverViewsDistinct.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/control_flow/DiamondDispatchKeepsThreeReceiverViewsDistinct.md)
show the relocation-backed targets and every receiver traversal. The raw backward traversal through the virtual-base
address remains explicitly partial at an image-backed LOAD dependency because the local SSA traversal does not
materialize external image bytes as an input node; the semantic model separately records the byte-supported view
relation. Raw forward traversals also retain a frontier after exposing each conditional call-input edge. These
limits are shown in the report rather than presented as complete walks.

`TracksVbptrTableSelectionAcrossConstructionPhases` closes the construction-phase vbptr-write variant. The Low
P-code overwrites one object's vbptr slot with the base-constructor table, resolves its signed `+0x40` entry, installs
the corresponding shared-base vptr, and dispatches through its relocated method. It then overwrites the same vbptr
slot with a distinct derived-constructor table and verifies the second entry, vptr, and candidate method independently.
The first route has an exact `SubobjectAt(+0x40)` relation supported by its table-entry LOAD. The second route follows
an earlier `CALLIND`; its target remains a known candidate with a residual unknown alternative, while the unresolved
memory-effect frontier prevents the model from claiming a second MUST layout relation. The test also verifies the
RCX-to-method-formal transfer, the four-byte `+0x08` payload observation in both methods, telemetry capture, and
backward/forward traversal reports. The paired [semantic-model report](../../services/class-recovery/tests/reports/semantic_model/VbptrConstructionPhaseTableSelection.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/control_flow/VbptrConstructionPhaseTableSelection.md)
show the chronological stores, both distinct vbtable byte ranges and vtable relocations, target provenance, and the
separate raw-traversal and semantic-model frontiers. The selected REWRITE and full Class Recovery VERIFY pass,
including Mermaid validation; this closes the S2.8 fixture gate. At that checkpoint, S2.9 and later remained required.

S2.9 is covered by
[`SeparatesVptrPhasesAcrossDestructionAndAddressReuse`](../../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm).
The fixture verifies five ordered indirect dispatches across base construction, derived operation, derived and base
destructor phases, and a later Ped view at the reused numeric address. Every selected target is tied to its exact
reaching vptr STORE/LOAD and immutable table-slot relocation; residual unknown targets remain open, and later target
expressions remain incomplete across earlier unresolved calls. It also sends the object through two direct-call
wrappers to an unresolved external deallocator, checks the ABI-resolved receiver input, and requires the pre- and
post-boundary `+0x20` field observations to occupy distinct object groups with an explicit possible-lifetime frontier.
The test deliberately treats slot-zero functions as destructor candidates only and the external deallocation as a
possible lifetime end, not as universal ABI or closed-world proof. Paired [semantic-model report](../../services/class-recovery/tests/reports/semantic_model/VptrTransitionsFollowConstructionAndDestructionPhases.md)
and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/interprocedural/VptrTransitionsFollowConstructionAndDestructionPhases.md)
show machine chronology, evidence, unresolved boundaries, and both-direction traversals. The focused lifecycle tests
and Mermaid validation pass; this closes the S2.9 fixture gate.

S2.10 is covered by
[`ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown`](../../services/class-recovery/tests/class_recovery_virtual_family_integration_tests.cppm).
The fixture derives each table address point from the exact object-vptr relocation and checks that the selected
CALLIND slot is a pointer-sized offset from that address point before it probes table[-1]. A structural Itanium
`type_info` record and MSVC x64 Complete Object Locator chain validate with digest-only byte/relocation provenance;
a mapped arbitrary slot remains explicitly unresolved, and an unmapped slot supplies no evidence that RTTI is absent.
The case checks schema-v24 round-trip, v23 migration, explanation-page access, bounded span/log output, and paired
[semantic-model](../../services/class-recovery/tests/reports/semantic_model/S2_10OptionalVtableMetadataSchemas.md) and
[raw Global DFG](../../services/class-recovery/tests/reports/global_dfg/control_flow/S2_10OptionalVtableMetadataSchemas.md)
reports. The focused Class Recovery suite and Mermaid validation pass in both snapshot rewrite and verify modes; this
closes the S2.10 fixture gate. S2.11 and S3 remain required.

S2.11 is covered by
[`EquivalentFieldEvidenceSurvivesDirectIndirectAndInlineLowering`](../../services/class-recovery/tests/class_recovery_virtual_family_integration_tests.cppm).
One caller performs a direct call and a real vptr-backed `CALLIND`, then reads the same `+0x10` field through an
inline-expanded address calculation and `LOAD`. The direct callee, indirect callee, and inline body each retain an
independent must-strength 8-byte field observation; the two actual calls remain the only call boundaries, and the
declared but unread `+0x18` field is absent from the model. The report keeps the inline object's view independent and
does not infer same-type or same-allocation facts from equal offsets. Paired
[semantic-model](../../services/class-recovery/tests/reports/semantic_model/S2_11DirectIndirectInlineFieldEquivalence.md)
and [raw Global DFG](../../services/class-recovery/tests/reports/global_dfg/control_flow/S2_11DirectIndirectInlineFieldEquivalence.md)
reports include all three backward/forward field-value traversals and the exact indirect target route. The focused
Class Recovery suite and Mermaid report validation pass in REWRITE and VERIFY modes; this closes the S2.11 fixture
gate. All S3 gates and the later mandatory stress-program and scale/release gates remain required.

### 17.3 S3: adversarial paths

| Case | Required positive result | Required negative/uncertainty result |
|---|---|---|
| S3.1 | T0-T6 target changes on fixed local graphs; fresh model reflects each stage | No stale target-only support; open residual cannot prove must current tag |
| S3.2 | Shared handler implementation with distinct callback and table-slot receiver paths | No Task/Entity union or scalar callback-as-vfptr proof |
| S3.3 | Unknown opaque registry; explicit supported callback relation when supplied | No immediate callback execution or every-context binding |
| S3.4 | Pool index/lifetime epochs and competing vptr interpretations | Reused address does not prove Vehicle==Ped |
| S3.5 | Tagged, relative and compressed pointer transforms with roles | No raw tagged bits as ordinary pointer or huge false field offset |
| S3.6 | Data-table pointer, code slot and instance base distinguished | No vtable slot offset as instance field |
| S3.7 | BRANCHIND local CFG versus CALLIND; matched tail continuation | No jump-table-as-vtable or false tail return frame |
| S3.8 | Explicit normal/exceptional/noreturn paths and unsupported-transfer frontier | No post-noreturn reachability or stale opaque-unwind guard |
| S3.9 | Conditional aliases and 1/2/4-byte overlap kills; volatile/atomic variants | No unjustified known last tag under may alias |
| S3.10 | Non-first self, hidden sret and explicit ABI port usage | Result-buffer fields cannot be assigned to self |
| S3.11 | Known table plus external/corrupt alternative | No exhaustive Vehicle target set after unknown overwrite |
| S3.12 | Branch history epoch0 and current field epoch1 | No impossible same-epoch conjunction or rejected valid path |
| S3.13 | Externally constructed dispatch shape with unknown table | No invented constructor/table or no-virtual-type conclusion |
| S3.14 | Separate clone/inlined/wrapper provenance; connected field-shape dedup | No source-method or runtime-object equality from code similarity |

### 17.4 Canonical Low P-code gates

Author real inputs for all release-gate cases, not only source sketches:

- section 11.1: two actual LOADs and CALLIND, declared receiver/return profile, initially unresolved target;
- section 11.2: signed secondary receiver adjustment and correct complete-object field;
- section 11.3: LOAD32 signed displacement, INT_SEXT, correct vbptr-location origin;
- section 11.4: raw branch definitions and real builder-generated PHI with edge occurrences;
- section 11.5: exact STORE chronology and opaque-call clobber;
- section 11.6: addresses, P-code ordinals, widths/spaces, call effects, profiles and independent machine oracles for every scenario.

### 17.5 M0-M21 under the full-rebuild policy

Each stage builds a fresh PSM and compares it with independent expected facts plus a repeat fresh build. Keep the unchanged source graph repository reusable. “Remove” below describes absence of support in the next generation; it does not require live deletion from a published model.

| Stage | Input change | Required new-generation result |
|---|---|---|
| M0 | Baseline program | Preserved observable baseline and original goldens |
| M1 | Virtual family and table data | New machine/table/field observations without oracle leakage |
| M2 | Unresolved dispatcher | Shape and unknown target frontier |
| M3 | Vehicle only plus residual | Conditional Vehicle facts; still open |
| M4 | Add Ped | Both contextual targets; zero unchanged local SSA rebuilds |
| M5 | Remove Vehicle | Unique Vehicle route/support absent; independent raw facts retained |
| M6 | Restore from different callsite | Correct new continuation/context; old site not reused |
| M7 | Add second receiver | Separate objects and invocation bindings |
| M8 | Add kind=3 caller | Added context alternative and shared-callee view |
| M9 | ==1 becomes !=1 | Correct negation; obsolete refinement absent |
| M10 | Insert unknown call | Branch history remains; current tag proof weakens |
| M11 | Replace field +0x20 with +0x38 | Removed unique support and new range; independent +0x20 survives |
| M12 | Remove one supporting LOAD | Remaining support keeps the candidate; exact support set updated |
| M13 | Remove final grounded SCC source | No cyclic self-supported phantom conclusion |
| M14 | Thunk delta -0x10 becomes -0x18 | Rebased owner fields and provenance change |
| M15 | Data-only vbtable change | New symbolic/shared-base result; unchanged bodies retained |
| M16 | Remove destructor target | Weaker destructor/hierarchy evidence |
| M17 | Install/remove pending body | Pending edge resolves/reopens without stale node handles |
| M18 | Add/remove explicit user type/field constraint | Rebuilt projections reflect active inputs; no source-graph mutation |
| M19 | Cancel staging build | Previous complete generation remains queryable |
| M20 | Serialize/reload | Same canonical facts; stale/corrupt references rejected |
| M21 | Different valid mutation/installation order | Same final canonical model, guards, supports and unknown status |

Live incremental-versus-cold comparison becomes a future optimization test if incremental PSM maintenance is implemented. It is not an initial release gate. All semantic support deletion and uncertainty outcomes above are release gates.

### 17.6 Scale and compiler lanes

| Case | Required workload/check |
|---|---|
| L1 | 10k-function relay chain; no host recursion overflow; matched outputs |
| L2 | 100k callsites into one polymorphic helper; no graph-per-invocation clone |
| L3 | 10k virtual targets; bounded/paged targets and explicit residual on overflow |
| L4 | 5k functions with three targets and unknown residual; conservative bounded propagation |
| L5 | 2k mutually recursive functions; convergence and removal of final grounded input across rebuild |
| L6 | 100k independent same-shaped types; no global false union or pairwise shape explosion |
| L7 | 1M repeated accesses; shared shapes with distinct compact operation provenance |
| L8 | Pointer depth 1..100 and cycles; explicit path budget/frontier |
| L9 | 1k guards with 2..64 discriminator alternatives; interned formulas and widening |
| L10 | Hot callsite mutation with 99% unchanged source graphs; zero unchanged DFG rebuilds; full PSM rescan is allowed |
| L11 | At least 200k function manifests with measured representative occurrence/access density, bounded graph residency and model query/reload checks |

Use small analogues in normal CI and full workloads in an explicit release/nightly lane. Large tests must be run before declaring scale support; synthetic function count without realistic node/fact counts is insufficient.

**Completed gate evidence (2026-10-16):** L1 batch-publishes 10,000 Low P-code graphs, scans the complete relay in one semantic-model generation, asserts all 9,999 adjacent ABI-matched pointer transfers, verifies leaf-to-root pointer typing and the leaf's exact `+0x10`/four-byte observation, and checks the root resolver returns the caller's exact RCX `local_entry`. A separate full-depth Global DFG forward slice reaches the leaf LOAD in 40,005 visited states, preserves 30,003 edges and 9,999 interned route contexts, and reconstructs the exact 9,999-call route without materializing a repeated compatibility vector. The slice correctly remains partial because a separate caller-saved return-state summary reaches the stack-safe recursive-summary cap; the report states this limitation rather than claiming full-result completeness. The test emits paired semantic and raw Global DFG reports, and the semantic report samples large detail sections while preserving complete model counts and full-model assertions.

Supplement canonical tests with real MSVC x64 /Od and /O2, then /GL, RTTI/exception variants and clang-cl where available. Add ELF/Itanium Clang/GCC lanes on the corresponding CI, with x86-32/ARM64 portability lanes separately scoped. Compiler/debug data may create the scoring oracle but must not be passed into recovery.

Assert surviving machine semantics rather than identical P-code sequences. Sample 1-3 suitable open-source complex C++ binaries after synthetic gates pass, scoring field/owner precision, false type merges, dispatch coverage, memory and unresolved reasons. Do not require proprietary binaries for CI.

## 18. Fixture harness and Markdown reporting

### 18.1 Test organization

Keep independent fixture families and a composed mega-fixture. Proposed modules:

- semantic_identity_tests.cppm;
- semantic_rule_engine_tests.cppm;
- semantic_context_tests.cppm;
- semantic_memory_tests.cppm;
- type_constraint_tests.cppm;
- semantic_tag_tests.cppm;
- class_recovery_static_integration_tests.cppm;
- class_recovery_packed_integration_tests.cppm;
- class_recovery_virtual_integration_tests.cppm;
- class_recovery_inheritance_integration_tests.cppm;
- class_recovery_negative_integration_tests.cppm;
- class_recovery_snapshot_sequence_tests.cppm;
- class_recovery_mega_integration_tests.cppm;
- class_recovery_scale_tests.cppm.

The mega test assembles all required mechanisms into one program, with no nominated candidate roots. It must show that target discovery and field/type consequences feed one another, then compare the result with the independent machine oracle. Isolation tests remain authoritative for failure localization.

The harness owns canonical Low P-code, explicit decoded CFG/profiles, image bytes/relocations, baseline target facts, mutation snapshots and independent expectations. It must never pass expected class families, source labels or field declarations to the analyzer.

### 18.2 Two views per integration scenario

1. **Machine report:** reuse global_dfg_report_generator.cppm for actual input Low P-code, per-function CFG/DFG, call relations, and selected forward/backward transparent traversals.
2. **Semantic report:** new thin renderer over PSM queries for groups/views, field/type evidence, guards/state epochs, dispatch rounds, hierarchy candidates, tags and oracle comparisons.

Use semantic categories under services/class-recovery/tests/reports:

    baseline/  values/  contexts/  memory/  packed/
    virtual/   inheritance/  tags/  negative/  snapshots/  mega/

Generate corresponding build-tree artifacts through the shared snapshot utility. VERIFY is default; REWRITE is deliberate after review. Do not edit generated goldens by hand to conceal a logic error.

### 18.3 Required report content

- Full readable source-oracle structs/function bodies, explicitly excluded from analysis.
- Target ABI, pointer width, byte order, capability/unknown summary and scenario ID.
- Actual source P-code and image bytes/relocations used by each scenario.
- Exact source operation/edge/call anchors and graph/data/session revisions.
- Physical accesses, normalized owner paths/affine terms, widths and selected logical bit spans.
- Context alternatives, predicate subject and memory epoch; historical and current state shown separately.
- Compact group/type relations with distinct labels/styles for ExactBits, SubobjectAt, PointsTo, type compatibility and computed support.
- Vptr/table/slot chains, pending and known targets, residual unknown, and productive analysis rounds.
- MUST/MAY/MUST NOT oracle results with wrong-owner exclusions and source support.
- Byte/bit layout with overlap, unknown gaps, inferred scalar/pointee types and evidence-qualified hierarchy diagrams.
- Semantic tag assignments and propagation routes, with stopping/conflict reasons.
- Snapshot-sequence support/target/context changes and cold-build comparison.
- Frontiers attached to the affected values/ranges/contexts; never only one unexplained global partial flag.
- Algorithm counts in deterministic goldens; timings/RSS/cache measurements linked from separate build artifacts.

Put DFG/transparent traversal diagrams in a dedicated section at the **end** of the reports. Draw every returned branch for the bounded selection; show omitted scope/frontiers explicitly. Do not add a separate inventory table of traversal nodes. Tables for actual accesses, type fields and oracle comparisons are still useful.

### 18.4 Rendering correctness

Centralize Mermaid label/ID escaping and numeric bit-interval formatting. Use exact mappings as solid edges and computed/conservative/unknown relations as dotted edges. Direction must match the selected traversal while bit coordinates remain labelled source-to-destination.

Add parser/render validation for generated Mermaid blocks with a pinned test-tool version, in addition to existing unsafe-label checks. A string assertion that the file lacks the words “Parse error” is not a parser test.

A mega report is a navigable index with bounded per-mechanism diagrams and links to complete family reports. Do not render a 100k-node graph as one unreadable diagram or hide excluded branches without a marker.

Review each scenario against machine inputs before approving REWRITE. In particular verify nested owner offsets, vbptr origin, endian bit coordinates, STORE coverage versus actual modification, call-return matching and predicate epochs.

## 19. Observability and explanation

### 19.1 Spans

Use existing shared telemetry at meaningful boundaries:

    class_recovery.build
    class_recovery.inventory
    class_recovery.extract_batch
    class_recovery.solve_epoch
    class_recovery.solve_scc
    class_recovery.memory
    class_recovery.type_constraints
    class_recovery.dispatch
    class_recovery.range_analysis
    class_recovery.project_layouts
    class_recovery.project_tags
    class_recovery.compact
    class_recovery.serialize
    class_recovery.publish
    class_recovery.query
    class_recovery.explain

Record bounded counts/categories: graph and data snapshot IDs in trace attributes, rule version, functions/occurrences/facts, newly inserted/duplicate tuples, contexts widened, targets known/open/pending, invalidated certifications, SCC revisits, alias/range frontier counts, lease/cache/spill counters and outcome.

Do not create a span or indexed log label for every node/edge/guard. Detailed source IDs can be sampled log fields or returned by explain, without high-cardinality indexing. No raw binary contents or full requests in telemetry.

### 19.2 Logs and diagnostic queries

INFO: build start, stage transitions, productive fixed-point rounds, publication summary.

DEBUG/TRACE: bounded sampled rule outcomes and specific frontier/certificate explanations.

WARN: requested coverage lost to a budget or unsupported mandatory precision.

ERROR: stale/corrupt snapshot, invalid input, serialization/I/O failure.

Explain must answer “why was this field not recovered?” using recorded unmet prerequisites/frontiers: unknown owner, unresolved call, alias kill, unsupported mapping, unrelated predicate subject, missing bytes, dead/unreachable path, ambiguous interpretation or exhausted budget.

Test span presence, bounded attributes, operation/trace correlation, cancellation/error outcomes and the consistency of explain reasons with model completeness. Log volume at scale is a tested budget.

## 20. Implementation milestones and acceptance gates

Each milestone is a reviewable implementation unit with comments, in-place README updates, focused build/tests and reviewed golden reports. These checkboxes are live acceptance gates: unchecked work remains outstanding, and implementation code alone does not mark a gate complete.

### P0 — Freeze inputs and build the independent harness

- [x] Preserve current baseline and packed example inputs/goldens; reconcile historical counters explicitly.
- [x] Import the mandatory S1/S2/S3/M/L manifest and define typed expected accesses/relations/frontiers.
- [x] Author machine-only fixture helpers with actual CFG/profile/image data and no leaked candidate groups.
- [x] Establish independent prerequisite checks and an initial raw-mode oracle.

**Gate:** existing baseline passes unchanged; harness can prove raw virtual dispatcher, PHI occurrence and signed-vbtable examples independently of recovery.

2026-10-18 progress: both preserved simple-class baseline/golden tests pass unchanged. Independent raw checks now prove the PHI input-to-CFG-edge occurrence mapping, the vtable LOAD-to-CALLIND path from image relocation bytes, and signed vbtable bytes plus `LOAD -> INT_SEXT -> address calculation`. The broader mandatory S1/S2/S3/M/L coverage catalog and typed expectations for every listed case remain open.

2026-10-18 P0 completion: the test oracle now imports all 73 mandatory cases (S1.1-S1.16, S2.1-S2.11, S3.1-S3.14, M0-M21, and L1-L10) into a machine-checked typed coverage catalog. Each row declares required raw-access/call/CFG/image, semantic field/positive/negative relation/frontier, mutation-delta, or scale-counter dimensions. Plan-bound manifests validate that their required typed access, call, field, relation, and frontier anchors are present before the model is checked. The nested-return relay, loop-PHI, canonical virtual-image dispatcher, and signed-vbtable fixtures are bound to S1.1, S1.3, S2.1, and S2.8 respectively; their actual Low P-code graphs, ABI profiles, CFG/image facts, and no-source-oracle leakage assertions remain the source of truth. A catalog test locks the 73-row family counts and representative typed obligations. This closes P0's harness/catalog gate only; subsequent model implementation and scale acceptance gates remain open.

2026-10-18 continuation: S1.3 now also has typed raw and semantic oracles for the loop-carried pointer PHI and duplicate parallel CFG edge occurrences. The loop case pins the +0x08/4 Low P-code LOAD, requires both PHI alternatives and the conservative field/frontier outcome, and rejects a false SameObject relation between the PHI and stride-advanced pointer. The parallel-edge case pins the same raw access, requires its MUST field and MAY PHI-alternative relation, while the existing assertions retain both incoming edge identities and their distinct semantic contexts. The full mandatory matrix is still open.

2026-10-18 continuation: The shared oracle now consumes only `(FunctionKey, immutable Global DFG graph)` records and can validate exact direct/indirect call-boundary kinds and targets. The main report-test module can import it without a module cycle. S1.1 now checks all three exact relay accesses, the three direct call targets, and the caller-side return effect's MAY SameObject route; S1.2 checks two scalar direct calls, two distinct semantic argument/return bindings, and rejects an object-unification claim between actual arguments. The pointer-valued S1.2 case additionally checks its +0x10/4 read and both callsite-specific argument/return routes. These targeted checks pass; the mandatory S1/S2/S3/M/L matrix remains incomplete.

2026-10-18 continuation: S1.5 now independently pins the shared reader's exact +0x18 access, the Vehicle/Ped +0x08 discriminator reads, their +0x50/+0x58 subtype reads, and all three direct call targets. Semantic assertions map each guarded call-context predicate back to the exact raw discriminator LOAD, equality operation, and constant (1 or 2); they also require the caller RCX entry and callee RCX formal to be the endpoints of that invocation's call-argument relation. The third caller must remain unguarded. The full 87-case Class Recovery executable and all-report Mermaid validation pass in VERIFY mode; the P0/S1 matrix and later implementation gates remain open.

2026-10-18 continuation: S1.6 now checks a raw Low P-code constructor path that initializes a tag to 1, conditionally overwrites it with 2, and reads three payload fields after direct no-write calls. An established Microsoft x64 effect profile preserves the object base in RSI across both calls. Raw memory resolution and discriminator analysis preserve separate complete exact STORE routes for values {1,2}; the shared +0x30 access has complete current-state facts, and the semantic model completes with zero frontiers. A second caller uses unresolved CALLINDs and must retain unknown memory alternatives, incomplete discriminator state, and explicit stale-current-state frontiers. The no-write target defines its RAX result so the independent whole-model completeness assertion is not weakened by an unrelated undefined return register.

The S1.6 work also corrected two Global DFG precision issues exposed by these oracles. Local reaching-definition deduplication now keys on the CFG point, accumulated guard, and call depth; revisiting an identical state after an acyclic join no longer manufactures `loop_reaching_definition_cycle`, while distinct guarded routes are still explored. Register and memory queries crossing exceptional CFG predecessors now retain their known normal-route facts alongside an explicit Unknown state and `exceptional_control_transfer` frontier. The exceptional-return and irreducible-loop reports were reviewed and their expected snapshots updated. The full 173-case Global DFG executable and the full Class Recovery executable plus Mermaid validation pass in VERIFY mode. S1.7 and all later S1/S2/S3/M/L and P0/P2-P11 gates remain open.

2026-10-18 continuation: S1.7 now preserves normalized equality, inequality, signed/unsigned range and constant-mask predicates with the exact SSA LOAD that supplies each compared object-relative field. Route feasibility is evaluated against one same-epoch LOAD identity; impossible conjunctions are excluded, while `kind != 1` and guards over a different object remain non-identifying evidence. Only full-value equality can establish a concrete discriminator variant. Cross-call compatibility remains conservative for ranges and partial masks because the current call-boundary model cannot prove a shared memory epoch. Added bounded `infeasible_discriminator_accesses` telemetry and categorized raw Global DFG/semantic-model snapshots. Focused cases and the complete Global DFG and Class Recovery VERIFY suites pass, including Mermaid validation. S1.8 and the remaining program-model matrix are still open.

2026-10-18 continuation: S1.8 now exercises one packet parser with a two-byte opcode read at +0x02 and overlapping four- and eight-byte payload reads at +0x04 under opcode values 5 and 6. The public object-group query retains the two payload rows' separate exact guard contexts, while raw Global DFG discriminator evidence maps each constant to its specific access. The aggregate observed shape is explicitly described in the report as an evidence envelope; packet variants, a tagged union and a network-buffer parser remain compatible explanations, and the test rejects SameType between the payload contents and any virtual-call evidence. Paired reports are categorized under `global_dfg/control_flow` and `semantic_model`. The full 90-test Class Recovery suite passes and Mermaid validation parses 2,361 diagrams across 375 reports. The matrix's later S1/S2/S3/M/L scenarios and the standalone type/layout projection gates remain open.

2026-10-18 continuation: S1.9 now distinguishes an inline address chain resolving to owner `+0x1c`, a pointer slot at owner `+0x28` whose loaded child is read at child `+0x14`, and a direct-call receiver view adjusted by `+0x08`. Assertions pin the raw access ranges, separate owner and pointee groups, reject flattening to owner `+0x3c`, resolve the post-COPY RCX actual through Global DFG, and require the callee `+0x10` observation to project as owner `+0x18` only in that call context. Both traversal origins expose backward and forward routes. Paired categorized reports pass snapshot VERIFY and Mermaid validation. The illustrative C sketches were corrected to describe the actual Low P-code operations. S1.11 onward and all later PSM gates remain open.

2026-10-18 continuation: S1.10 now builds a nullable World-to-Link path with exact `head/+0x00`, `last/+0x08`, `next/+0x00`, and scalar `value/+0x10` observations. A `next != nullptr` branch guards an explicit `next->value` LOAD, so the index proves a separate child pointee view instead of relying on a pointer value that is only carried into a PHI. The bounded 64-step loop has a real back-edge PHI, the splice helper writes reciprocal links, and a wrapper calls it with two SSA-visible copies of one pointer. Assertions keep slot owner, pointee view, and static loop identity distinct, retain the callsite's exact actual-value relation, and check finite object-group/depth bounds. The semantic-model and raw Global DFG reports include backward/forward traversal routes and pass Mermaid parsing. S1.11 and later gates remain open.

2026-10-18 continuation: S1.11 now combines a bounded AoS `ParticleBatch`, a strength-reduced 20-byte record, a wrapping-shift negative case, a two-dimensional grid, and three count-guarded SOA lanes in the automatic fixture. The AoS path lowers its unsigned 32-bit index with explicit zero-extension and `INT_LEFT 4`; normalization accepts stride 16 only when the widened output can represent every source index without dropping bits. A second expression, `((i << 2) + i) * 4`, is collapsed to the original 32-bit index times 20 only after checking each arithmetic result width. A 32-bit `i << 4` followed by zero-extension is deliberately kept opaque because the shift can discard source bits. Tests pin count at `+0x00`, AoS `z` at `+0x18`, flags read/write at `+0x1c`, same-index stride terms, both `i < count` and `i < 32` on one complete route, independent grid strides 128/16, separate SOA owners, and each SOA lane's exact loaded-count guard. Paired semantic-model and raw Global DFG reports show source sketches, operation/CFG detail, and traversals from exact, wrapped, and strength-reduced values, the grid address, and SOA scale; Mermaid validation passes. Logical flags bit-flow rows remain machine projections and are explicitly not treated as source-level C bitfields. S1.12 and later gates remain open.

2026-10-18 continuation: S1.12 now combines unaligned packed-wire and conditional-overlap evidence in `PackedUnalignedOverlapRetainsByteSpans`, alongside the existing three-lane unaligned bitfield and wide-copy/SUBPIECE fixtures. The little-endian wire function preserves physical reads at `+0/1B`, `+1/2B` (unaligned), `+3/1B`, `+4/4B`, and overlapping `+0/8B`. A flags use maps bits `[2,5)` through right shift, constant mask, and zero extension; assertions distinguish the broader exact shift map `[2,8) -> [0,6)` from the mask's exact identity lane `[0,3)`. A second function branches on one selector and reads either `+0/8B` as a floating use or `+0/4B` and `+4/4B` as integer uses. The field rows retain different complete typed predicate contexts, while the model makes no SameType/union declaration from overlap or branch choice. Five selected value-flow origins and the paired semantic/raw reports expose the physical routes and logic. The snapshots pass the pinned Mermaid parser.

2026-10-18 continuation: S1.13 adds signed and unsigned comparisons over one integer field, f32/f64 arithmetic uses, and a guarded pointer dereference that creates a separate child view. The 128-bit load keeps its exact 16-byte physical span and exposes distinct `[0,32)` floating and `[32,64)` integer SUBPIECE lanes; an unrelated 16-byte load remains untyped. The Windows x64 ABI profile models vector return in XMM0 (ordinary fast-call vector arguments are indirect), so the fixture returns the unchanged 128-bit value across a direct call and consumes its lanes in the caller. Class Recovery now adds vector-value evidence only when the callee's explicit vector-class return slot, resolved source, and caller call effect match the complete range; the evidence is attached to both endpoints with the call context and provenance. The semantic and raw Global DFG snapshots show the call-return relation and forward/backward routes, including the unresolved memory-content frontier at the pointer-backed input. Focused snapshot REWRITE passed and both Mermaid-validated CTest entries succeeded. S1.14 and later gates remain open.

2026-10-18 continuation: S1.14 exercises AL preservation, explicit EAX zero-extension, the no-rule unknown-high-bits case, and a truncated-then-widened pointer whose field view remains distinct from the original pointer. Win64 stack input evidence now has a dedicated paired report showing caller entry `RSP+0x20` STORE mapped to callee entry `RSP+0x28` LOAD. A fixture-specific profile adds exact direct vector-class XMM0 argument slots; production binds vector-value evidence only when caller and callee profiles agree on the slot and the resolved actual/formal ranges cover its complete width. Hidden result-buffer RCX and explicit receiver RDX remain separate fields, while reading preserved R12 alone does not invent a formal argument. The build span and required structured completion log expose the vector-argument binding count. Focused REWRITE and full Class Recovery VERIFY passed, including Mermaid validation; S1.14 is saved as a commit and the remaining matrix continues.

2026-10-18 continuation: S1.16 now has a dedicated decoy integration module with independent Account and Car field-reader bodies, a common untyped reader, two direct helper callsites, and a separate real two-edge PHI caller. Three exact machine LOADs observe the same `+0x10/8B` slot; their owner groups remain distinct while the semantic index deduplicates their compatible measured shape and retains all three support rows. The independent oracle rejects `SameType` and `SameObject` across typed formals, pair-dispatch roots, and PHI inputs. `resolve_call_input` verifies each actual, and forward slices from both origins plus each PHI predecessor reach the correct typed or generic LOAD with its matched call context. Paired categorized reports pass the focused snapshot REWRITE and complete Class Recovery VERIFY, including parsing every report's Mermaid diagrams. This completes the S1.16 fixture gate only; P5 and the broader S1/S2/S3/M/L and P0-P12 implementation gates remain open.

### P1 — Contracts and durable source identities

- [x] Add the base Core PSM model, query, and build-policy contracts and register the service and its tests.
- [x] Provide deterministic function/content digests and node-kind-qualified lookup for the current content-qualified local-node references (G01 baseline).
- [x] Complete the durable anchor hierarchy with module/image-relative function anchors, explicit operation/value/PHI/edge/global-storage anchors, and retained collision-verification material (schema v20).
- [x] Persist deterministic build limits and query modes with a validated policy digest in schema v16; omit cancellation callbacks and process-local revision preconditions.
- [x] Persist a stable digest for each successful static-image read, including returned chunk bytes and relocation metadata, without storing raw image bytes (schema v17).
- [x] Persist independently inspectable per-function ABI argument/return slots, machine-effect/register-write rules, and known memory byte order in schema v18.
- [x] Accept and persist provider-supplied target architecture, image-set content ID, and validated non-overlapping module mappings; derive module-relative function anchors and record each mapped function RVA (schema v19).
- [x] Persist content-addressed operation/value anchors, CFG-edge anchors, and module-relative or absolute static-memory range identities; rebuild stable lookup postings on snapshot reload (schema v20).
- [x] Capture digest-only decoded instruction-byte coverage in Global DFG and persist complete-body digests plus exact contiguous code ranges, mapped to module RVAs where possible; missing or partial encodings remain explicit (schema v21).
- [x] Expose a revision-pinned digest-only Global DFG machine-data inventory with exact and relocation-normalized region digests plus complete relocation records; do not return raw image bytes to PSM.
- [x] Map source-data ranges and relocation endpoints to module RVAs where possible, retain absolute fallbacks, and derive a whole-module ID only after exact byte coverage proves there are no gaps (schema v22); schema v23 additionally withholds normalized IDs when any relocation formula or target is unstable.
- [x] Derive a deterministic architecture-qualified whole-image-set identity from complete, relocation-stable module identities; exercise absolute cross-module, place-relative, and image-relative formulas across rebasing, and keep unknown or unmapped equations unresolved (schema v23).
- [x] Normalize unmapped constant `BRANCH`/`CBRANCH` operands to function-relative control targets only when the target is an instruction in that local graph; preserve absolute identity for external branches, calls, and static memory addresses (function fingerprint v5).
- [x] Require providers to attest that the mapped module inventory is exhaustive before deriving a whole-image-set identity; hash modules by stable identity rather than load-address order (schema v26, data manifest v3).
- [ ] Prove whole-program image identities through every supported loader ingestion path and relocation form, and establish stable Low P-code identities outside the currently modeled mapped-region inventory.
- [x] Define and test cancellation and typed build/query error outcomes without publishing a cancelled staging generation.

**Gate:** existing tests prove identity across independent service instances, install order, and portable snapshot reload; reject stale content and distinguish overlapping node namespaces; and resolve a stable PHI reference after hashing a cyclic value flow. Mapped function and source-range anchors survive load-base changes, and durable operation/value/PHI/edge/global-storage anchor directories retain collision-verification material. Derived source-data identities distinguish exact loaded bytes from relocation-normalized bytes, incomplete mappings never claim full-image coverage, and whole-image-set identity survives rebasing only when the provider attests an exhaustive inventory and architecture, complete module bytes, relocation formulas, and mapped endpoints are stable. Schema-v25 migration cannot invent that attestation and withdraws an unproven derived image-set ID. The strict gate remains open until image identity is proven through every supported loader ingestion path and full relocated-image node identity is addressed for Low P-code addresses that cannot be normalized from current mappings.

### P2 — Coherent Global DFG sessions and program access

- [x] Provide paged function metadata, version-qualified graph acquisition, revision-pinned machine-data reads, and bounded raw/value-flow cursors for G02/G05/G08; reject foreign inventory continuations even when service-local revisions match.
- [x] Isolate context-qualified target overlays with independent epochs and residual uncertainty for G03; keep shared default target behavior unchanged.
- [x] Add an explicit move-only graph-body lease with a configurable concurrent-holder limit, revision validation, RAII release, and telemetry coverage. Also add a revision-qualified Global DFG body directory with body-free metadata, a configurable approximate byte-budgeted LRU, coalesced reloads, exact function/revision/source-manifest checks, and zero-budget/eviction tests. Compatibility shared pointers and snapshots remain outside the directory LRU but exported body pins now obey service-wide owner-count and deduplicated unique-byte budgets; retained source inputs remain outside the graph-body budgets.
- [x] Persist checksummed canonical function inputs before Global DFG graph publication when a body store is configured; track opaque per-function locators and reuse records on portable snapshot reload.
- [x] In store-backed Global DFG services, release duplicate `source_inputs_` Low P-code after publication, preserve compact per-function returnability facts, and reload exact revision-checked inputs from immutable records for dependent caller rebuilds and portable snapshots. The no-store compatibility path still retains inputs.
- [x] Publish an explicit query target-environment contract and bind PSM whole-build queries to its service, graph/call, machine-data, and immutable-overlay revisions.
- [x] Verify stale/foreign target environments are rejected and a cancellation callback can re-enter a bounded Global DFG inventory query without inheriting a source lock.
- [ ] Complete bounded PSM whole-build residency. Class Recovery now acquires one Global DFG body through a short move-only lease and detaches the canonical operation/value/memory/call/CFG facts needed by later stages into `FunctionWork`; paged metadata revalidation no longer pins whole inventories. This is an intermediate projection that still retains core records proportional to the corpus. Store-backed Global DFG no longer retains duplicate canonical inputs and reconstructs dependent callers and portable snapshots from exact immutable records; no-store compatibility services still retain inputs. Root body acquisition for `resolve_value_at`, `resolve_call_input`, `resolve_call_output`, and the public `effective_may_read_input` query now happens before taking the service state lock, using exact graph/call-site owner revisions and revalidation after lock acquisition. Public effective-input traversal releases the lock around cold transit-callee reloads, revalidates graph and target revisions, and retries from a fresh target epoch up to a fixed bound. Call-output queries prefetch one exact exhaustive target body outside the lock, retaining at most one body and retrying target selection against publication changes; resident/pinned targets avoid any unlock/relock gap. The recursive call-component index uses body-free function identities and published entry-reachability facts, with sorted sparse call operation IDs only for functions that have call sites. Materialized and paged slices, transparent value flow, nested memory and call-output resolution, tail-stack callers, contextual-access roots and reverse callers, discriminator stale-memory/provenance/context routes, grounded recursive-return SCC proof members, return-relay fallback leaves, and positive reverse-summary cache seeding now use lock-releasing exact-revision acquisition or body-free catalog metadata on the covered paths. Grounded multi-function recursive-return proofs now preflight the aggregate estimated bytes of cold peer bodies against a configurable 128 MiB default and recheck decoded body estimates as members are acquired; the over-budget preflight returns to conservative resolution without loading peer bodies. Compatibility inventory snapshots are bounded to 256 graph bodies and 128 MiB estimated bytes per result by default; publication-time body-free estimates reject over-budget inventories before body loads, with an actual-estimate check after reload for decoder capacity variation. Either limit returns an empty incomplete snapshot. Snapshot handles remain owner-block/byte-accounted in telemetry, and all returned graph handles share hard service-wide owner-count and unique-byte caps; individual inventory results also retain their stricter per-result bounds. These close the covered cold-root, transit-callee, nested-memory, context-search, slice/value-flow, discriminator-context, summary-seeding, recursive-return proof, and compatibility-snapshot paths only; standalone compatibility shared handles now obey service-wide owner-count and unique-byte caps, and a zero-cache regression verifies that a multi-target memory-effect query unlocks for its second cold candidate; other multi-target/effect routes and summary entry points without an active public query lock still need audit. Further compress cross-stage facts, remove reload waits from every remaining locked query path, provide scoped streaming to reduce peak ownership for callers that exceed the configured pin caps, and add broader cancellation/short-lock coverage. The directory budget does not bound all client-held facts or total service memory.
2026-10-21 continuation: the stack-frame affine resolver now propagates the active query-lock handoff through its pre-CALL stack-pointer lookup and recursive COPY/PHI/arithmetic evaluation. `StackArgumentCalleeReloadDoesNotHoldQueryLock` uses an established profile that marks RSP preserved, then resolves a stack input across an earlier cold direct call while an unrelated publication runs. The query rejects the changed target epoch, and the reload span proves the service lock was released. This closes one more covered nested resolver path; summary paths without an active public lock, multi-target/effect paths, detached PSM projection scaling, no-store input retention, and repository-wide immutable-record collection remain open, so P2 is incomplete.

2026-10-21 continuation: Added `MultiTargetMemoryEffectReloadRunsOutsideServiceLock`, which installs two exhaustive writer targets behind one direct CALL, lets the first cold body load complete, blocks the second candidate reload, and proves unrelated publication can proceed while that later candidate is cold. The query rejects the changed target epoch; a fresh memory query retains separate target guards and exact STORE provenance from both candidates, while a call-output query retains each candidate's exact RAX return with its own guard. The focused regression and complete Global DFG VERIFY pass. This covers one multi-target memory-effect path; other nested call/effect routes and summary entry points without an active query lock still need audit. Detached PSM projection scaling, no-store source-input retention, and immutable body-record collection also remain open, so P2 and the full PSM goal are incomplete.

2026-10-21 continuation: `FunctionWork` now stores operation/value occurrence handles and durable local-ID anchors in contiguous one-based slots rather than per-entry `std::map` nodes. The durable-identity span exposes `identity_dense_index_slot_bytes`, and `OverlappingOperationAndValueIdsRemainKindQualified` checks both kind-qualified lookups and the metric. This reduces index-node and allocation overhead but does not bound the detached operation/value/memory/CFG projection or include anchor-string payloads in that slot-only metric; P2, P10, and the full PSM goal remain open.

2026-10-21 continuation: Identity-index construction now materializes each operation digest and `SemanticNodeIndexEntry` in one pass, then resolves an output value's defining operation through its dense occurrence ID into the append-order node index. This removes the duplicate operation-identity pass, operation-anchor/stability slot arrays, and an unused value-anchor array. The durable slot-byte metric now covers only the two occurrence maps. Detached operation/value/memory/CFG fact storage and remaining Global DFG body query/ownership paths remain corpus-sized or incompletely audited; P2, P10, and the full PSM goal remain open.

2026-10-21 continuation: Replaced the two remaining per-node optional-slot occurrence maps with fixed base/count descriptors. This arithmetic mapping is valid only for the canonical Global DFG builder's one-based append-order operation and SSA-value IDs, so Class Recovery verifies every ID maps to the next expected model occurrence and rejects malformed ordering or duplicates. The identity span reports fixed descriptor bytes through `class_recovery.identity_occurrence_index_descriptor_bytes`; the kind-qualified identity test now checks exact operation/value occurrence order and the two-descriptor footprint. This removes per-node occurrence-index storage but does not compress detached operation/value/memory/CFG facts or close remaining Global DFG ownership/query paths; P2, P10, and the full PSM goal remain open pending validation.

2026-10-21 continuation: `FunctionWork` now releases the copied `GlobalDfgBlock` vector and its nested instruction/operation/edge-membership buffers after the final CFG lifetime-epoch consumer. Later field, memory-state, and transparent-flow stages retain only their required operation/value/edge projections. `class_recovery.release_consumed_cfg_blocks` records released row counts and a capacity-based byte estimate, while `class_recovery.memory_state_projection` reports the number of remaining block rows at its entry. `ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` checks both lifecycle metrics. This bounds one staging phase's lifetime overlap only; core operation/value/memory/CFG-edge facts, contexts, proof tables, and unscoped Global DFG residency paths remain open, so P2/P10 and the complete PSM goal remain incomplete pending focused verification.
2026-10-22 continuation: After memory-state, use-role, and abstract-memory passes finish consuming raw accesses, Class Recovery releases each detached `GlobalDfgMemoryAccess` row and nested may-reach vector. The `class_recovery.release_consumed_memory_accesses` span reports row/predecessor counts, a vector-capacity-only byte estimate, and zero remaining rows. `ConsumedMemoryAccessesAreReleasedBeforeFieldProjection` checks exact counts from a three-LOAD machine fixture, nonzero released storage, and the zero residual. A first full VERIFY attempt exposed why release must follow the later role/points-to consumers: moving it earlier changed every model identity and caused 119 report-backed tests to fail. This ordering is corrected; operation/value/CFG-edge projections, contexts, and proofs remain retained, so P2/P10 and the full PSM goal remain open.
2026-10-22 continuation: After normalizing every public guard with its function's alpha-renaming map, Class Recovery now destroys `FunctionWork`, its detached graph vectors, and the temporary pointer directories before constructing the semantic query index. The `class_recovery.release_consumed_detached_projections` span reports operation/value/use/CFG/call row counts, selected nested vector capacity, and the zero remaining function-work count. `DetachedGraphProjectionsAreReleasedBeforeModelIndexing` checks exact scan counts against one real Global DFG graph and confirms final model scan statistics survive this lifetime boundary. This avoids overlapping the raw graph projection with the secondary model query index, but the final model itself and the corpus-wide build worklist are still materialized; it is not spillable storage or a complete P2/P10 solution.

- [x] Add resumable raw Global DFG slice-worklist pages with exact per-page route-table deltas, replay/snapshot checks, release, LRU/byte bounds, explicit frontiers, and telemetry.
- [x] Add a transparent bit-range value-flow cursor that suspends and resumes transformation work instead of caching a completed result.
- [x] Add typed guard output G04 without breaking existing text-report compatibility; typed guards remain authoritative while rendered strings remain presentation-compatible.
- [x] Add bounded structured traversal frontiers with node, bit-range, guard, call-route, certainty, stable reason, pagination, and legacy-reason compatibility (G09).
- [x] Keep shared default query behavior unchanged; separate overlay epoch and residual completeness.

**Gate:** two analysis sessions can disagree on contextual targets without changing source SSA/default registry; raw traversal yields correct matched bindings and checked table reads. Existing overlay-isolation, cursor, typed-guard, and machine-data tests pass. Global DFG's service-owned graph-body cache now enforces its approximate budget and reconstructs exact revisions. Store-backed services release duplicated canonical inputs; no-store compatibility and PSM projections can still retain per-function data. Compatibility handles and snapshots are observable through deduplicated pin accounting. Inventory snapshots have per-result graph-count/byte bounds and reject from body-free estimates; standalone get_local_graph and graph-build handles now share configurable service-wide owner-count and unique-byte caps. The P2 gate remains open until query-triggered reload no longer prolongs the graph-state lock, detached PSM fact scale and repository-wide body-record collection are bounded or replaced with scoped/spillable storage, and broader cancellation/short-lock coverage passes.

2026-10-18 continuation: Global DFG function-inventory continuations now carry a process-local service identity in addition to target and machine-data revisions. A regression test creates matching inventories in two service instances and verifies the foreign cursor is rejected even when revision counters and continuation keys match. A move-only `lease_local_graph` API now validates graph revisions and bounds explicit concurrent lease holders, with RAII release and telemetry coverage. This is not graph eviction: compatibility handles bypass the cap and the service continues to own every installed graph. The P2 gate remains open for the explicit target-environment contract, Class Recovery streaming/short-lived lease integration, and broader build cancellation/short-lock coverage.

2026-10-19 continuation: inventory snapshots/pages now expose their process-local service identity, and `GlobalDfgQueryTargetEnvironment` binds that identity to target/call and machine-data revisions plus immutable target/memory overlays. Global DFG rejects foreign, stale, or compatibility-field-diverged environments. Class Recovery creates a content-addressed environment per CALLIND feedback epoch and binds every whole-build value, slice, call, and discriminator query to it. Cancellation coverage now re-enters a one-row inventory query from the caller-provided cancellation callback. The graph-residency item is still open: `FunctionWork` retains shared graph handles throughout the build, and swapping those for leases alone would retain the same bodies while exceeding the bounded active-lease budget at scale. A compact stage handoff is still required before claiming bounded whole-build residency.

2026-10-19 continuation: the durable node-identity scan now polls caller cancellation every 256 operation/value records in addition to its function-boundary checks. A large single-function regression cancels during that scan and re-enters the metadata inventory from the callback, while the existing between-function cancellation case still verifies typed failure and immutable prior-model behavior. This improves responsiveness but does not close graph residency: a source-revision-pinned compact handoff and repository body-release contract are still required.

2026-10-21 continuation: semantic use-role extraction now polls cancellation every 256 operation, field, and relation rows and reports scan counts plus the exact cancellation stage on its dedicated span. `LargeFunctionCancellationIsPolledInsideValueUseScan` computes a deterministic callback checkpoint from the graph's identity-scan size, cancels at the first use-role operation batch, re-enters the paged inventory API, and proves the prior semantic snapshot is unchanged. It does not close bounded graph residency: `FunctionWork` still retains source graph handles across stages, and repository body eviction/reacquisition remains required for the P2 gate.

2026-10-21 continuation: opaque callback work descriptors now retain dense source-function indexes and stable call-site, operation, and local-entry IDs instead of raw pointers into graph-owned boundary/value vectors. The consuming stage re-resolves and validates those local records before emitting relations. This removes one cross-stage pointer family as a prerequisite for body release, but `FunctionWork` still pins every source graph and Global DFG still owns every installed body; bounded body residency remains open.

2026-10-21 continuation: paged function-metadata copying now polls caller cancellation every 256 rows and before continuing from a shorter page. The `class_recovery.read_function_inventory` span reports pages and rows scanned and the exact cancellation stage. `InventoryMetadataCancellationIsPolledWithinPage` installs 257 small functions, cancels at row 256, re-enters the inventory API from the callback, and proves the prior semantic snapshot remains unchanged. This improves cancellation latency and lock-boundary coverage; it does not close graph-body residency.

2026-10-21 continuation: the core Global DFG contract now defines an immutable function-body record-store capability, and `FileGlobalDfgFunctionBodyStore` implements bounded per-record file I/O, idempotent same-locator writes, conflict rejection, path-safe locator validation, and lifecycle spans. Schema-v7 standalone function records are checksummed and the store test verifies reload after store recreation. This is the source-record persistence substrate only: Global DFG publication does not yet use it, installed graph bodies remain resident, and PSM `FunctionWork` still pins graphs. P2 and whole-program bounded residency remain open.

2026-10-21 continuation: `GlobalDfgServiceOptions::function_body_store` is now connected to single and batch graph publication, no-return-driven dependent rebuilds, removal, and portable snapshot reload. Publication persists the resolved per-function input and digest-only source-byte manifest before exposing the graph; a store failure leaves that graph unpublished. Tests decode the stored revision, verify source manifest and graph version, reload it through a second service, check immutable replacement records, and exercise the storage-failure path. Records are not automatically erased because an injected repository may be shared by multiple service instances; repository-wide garbage collection remains open. This still does not evict any installed graph body, reduce `source_inputs_`, or remove PSM `FunctionWork` graph ownership, so bounded residency and P2 remain open.

2026-10-21 continuation: Global DFG now separates its ordered function catalog from resident graph bodies. Metadata pages and catalog membership checks do not load bodies; body lookups use a per-revision coalesced reload, validate the canonical record checksum plus function identity, graph revision, and source-byte manifest, then admit the rebuilt body only if it fits the approximate configured byte budget after unpinned LRU eviction. A zero budget leaves bodies transient, and telemetry records reload source, cache admission, evictions, and resident-byte counters. Focused tests verify metadata-only paging, exact ID/revision reconstruction through handles and leases, and an older body's eviction/reload under a calibrated one-body budget. The retained `source_inputs_` compatibility catalog, external graph handles, whole-inventory snapshots, PSM `FunctionWork` graph handles, reload under the service shared lock, and repository-wide record collection remain open; the P2 gate is not complete.

2026-10-21 continuation: Class Recovery now acquires each function graph through a one-at-a-time move-only lease and stores a detached per-function projection of the canonical operations, values, memory facts, call boundaries, CFG, guards, and ABI data used by later stages. The full Global DFG graph body is no longer retained by `FunctionWork`; value widths and unique ABI argument ordinals are materialized as dense occurrence facts only for the use-observation stage, so the detached projection does not keep the Global DFG value-position hash index. `create_memory_region_overlay` now validates its source before and after work through one-row metadata pages rather than whole-graph snapshots. `UsesCompactGraphHandoffWithZeroBodyCacheBudget` verifies exact field evidence survives after the builder handle is released and checks that the source is transiently reloaded with zero service-owned resident bytes. The full Class Recovery VERIFY passes after the final use-stage compression. This reduces full-body pinning but does not yet bound all PSM working memory: projected core records still scale with the corpus, Global DFG retains canonical `source_inputs_`, compatibility snapshot APIs pin bodies, and reload/rebuild still occurs under the Global DFG shared graph-state lock.

2026-10-21 continuation: Store-backed Global DFG services now release each published canonical `GlobalDfgFunctionInput` from `source_inputs_`; compact `FunctionReturnabilityFact` rows continue to drive alias-safe no-return reasoning. When a target's returnability changes, single, batch, and removal paths load only the affected caller inputs from immutable records, validate identity/revision/source manifest, and rebuild them. `save_portable_snapshot` similarly captures locators and body-free graph metadata under the graph-state lock and reads the records after releasing it; the no-store compatibility path uses retained inputs and the metadata manifest without acquiring bodies. The body-store tests now assert that reload does not use a retained-input fallback and exercise no-return caller rebuild with a zero body-cache budget. Focused store/no-return tests and the complete Global DFG VERIFY pass. Query-triggered body reload still runs while its caller holds the graph-state shared lock, so the P2 gate remains open.

2026-10-21 continuation: cold root graph acquisition for `resolve_value_at`, `resolve_call_input`, and `resolve_call_output` now precedes the service-state read lock. Call resolver roots use compact call-site owner/revision facts to acquire the body, then validate the same owner revision and boundary under the query snapshot lock. `BodyFreeCallSiteQueriesAndUpdatesDoNotReloadEvictedOwners` blocks a root `resolve_value_at` reload while concurrent `resolve_call_input`, `resolve_call_output`, local summaries, call-site queries/updates, inventory, and graph publication run; the resolver roots share the in-flight body read and publication completes before the store barrier is released.

2026-10-21 continuation: call-output resolution now checks whether its sole exhaustive target body is already resident/pinned while holding a short query snapshot lock. A resident target keeps that same coherent lock through resolution, preserving atomic target-update behavior without unnecessary unlock/relock races. A cold exact target is acquired after releasing the lock, then the target epoch is checked; concurrent publications trigger bounded reselection while retaining at most one prefetched body. `ExactReturnTargetReloadDoesNotHoldQueryLock` blocks a cold direct callee reload, verifies unrelated publication finishes before I/O release, checks epoch reselection telemetry, and confirms the result still references the exact callee SSA output. `GlobalDfgIncremental.SnapshotConsistency` validates that resident-target queries remain atomic amid repeated target updates. The focused residency/concurrency checks and complete Global DFG VERIFY pass. Nested relay targets, multi-target effects, and slice/memory summary traversals may still reload bodies under a service query lock, so P2 remains open.

2026-10-21 continuation: recursive call-component construction now uses the body-free function catalog and published call-site facts, storing component labels by canonical function key rather than raw graph-body pointer. Entry-reachable call-operation IDs are computed once when each graph revision publishes, so the SCC index does not reload every cold body or retain stale cache-address identities. The snapshot stores those operation IDs in sparse sorted vectors only for functions with call sites. The recursive input solver resolves component relations by stable key; the grounded recursive return solver acquires only the bounded SCC members it actually inspects and holds their graph handles for the proof. `CallComponentIndexDoesNotReloadUnrelatedBodies` uses a zero-byte body cache plus an unrelated mutual-recursion cycle to verify that querying one root reads only that root while the structural index still reports all three functions, both cycle edges, and two components. Existing large input SCC and grounded mutual-return regressions pass. The cold SCC proof-member acquisitions and other multi-function slice/memory traversals can still perform storage reads under the service query lock, so P2 remains open.

2026-10-21 continuation: `effective_may_read_input` now acquires its exact root graph before taking the service query lock, revalidates the installed revision and caller-supplied target snapshot after locking, then passes the same pinned body into the input solver to avoid a second root read. `EffectiveInputRootReloadDoesNotHoldQueryLock` blocks a cold root read and verifies unrelated publication finishes before the read is released, then checks the summary revision, proof category, read count, and span attribute. Focused input/SCC tests and full Global DFG VERIFY pass. The summary still acquires callee bodies while traversing under the query lock; nested inputs and other multi-function paths remain P2 work.

2026-10-21 continuation: Materialized and paged Global DFG slices now probe body residency under the graph-state lock and release that lock before loading exact cold graph bodies. Slice input-summary roots reuse the already pinned target body; transit-summary callees use the effective-input solver's out-of-lock reload path. After I/O the slice revalidates its pinned target epoch and overlay, and a concurrent publication stops the traversal with a partial `stale_target_snapshot` frontier plus one warning log instead of mixing graph revisions. `SliceRootReloadDoesNotHoldQueryLock` blocks a zero-cache root read, proves another graph can publish before release, checks the stale stop and the fresh entry-to-copy edge, then exhausts a zero-cache resumable slice across pages while verifying the cold-acquisition span attributes. `GlobalMemoryOriginDoesNotLoadSyntheticHostBody` verifies absolute global-memory roots do not select or reload an arbitrary catalog body for their synthetic state. The focused Global DFG VERIFY test passes. Cold body loads in resolver helpers nested under slices, value-flow and memory queries, selected recursive-return SCC proof bodies, detached whole-program facts, compatibility pins, and record collection remain open; P2 and the overall PSM goal are still incomplete.

2026-10-21 continuation: Added `acquire_query_graph_body_locked` as a shared exact-revision handoff for public queries that already hold the service snapshot lock. It probes residency without I/O, drops the lock for a cold immutable-record load, and revalidates the target epoch, overlay, and body revision before returning a pinned handle. Public `resolve_value_at`, `resolve_call_input`, and `resolve_call_output` now propagate this handoff through recursive memory-preservation and storage-preservation worklists, call memory effects, return relays, and exit-state resolution. `MemoryEffectCalleeReloadRunsOutsideServiceLock` reads a constant STORE through a cold direct callee, checks callee provenance, blocks a repeated reload while an unrelated graph publishes, and requires a conflict rather than a mixed-snapshot result. The focused regression and complete Global DFG VERIFY pass. Value-flow-originated memory paths, recursive-return SCC proof-member acquisition, other resolver entry points without an active query lock, compatibility pins, and record collection remain open; P2 remains incomplete.

2026-10-21 continuation: Transparent value-flow now passes its active snapshot lock through all nested slice call-input, memory, and exit resolvers, its per-LOAD memory resolver, and its preserved-input resolver. Those paths reuse the shared exact-revision handoff and stop on a changed query epoch instead of performing body-backed resolution while still holding the service lock. `ValueFlowMemoryConsumersReloadNestedWritersOutsideServiceLock` starts at an unrelated returned value in a function with an incoming caller whose LOAD reads memory written by a nested callee; a blocked cold writer reload must allow publication and yield a stale-snapshot result. The first regression run exposed a remaining lock-held reload in nested `slice_locked` resolvers; propagating the query lock through the LOAD, stack-input, caller, relay-exit, tail-call, and local-exit resolver calls fixed it, and the focused test passes. Recursive-return SCC proof-member acquisition and summary entry points without a public lock remain open; P2 remains incomplete.

The final Global DFG VERIFY initially caught a page-continuation regression in value-flow. Graph lookup now keeps the acquired handle alive through iterator construction so a zero-budget cache cannot evict and reload the same body under the lock, and it preserves the cursor contract: an already resident referenced revision can continue across unrelated target publication, while a cold body cannot be introduced into the older cursor snapshot. The filtered page/value-flow tests and complete Global DFG VERIFY pass after this correction. Recursive-return SCC proof-member acquisition and summary entry points without a public lock remain open; P2 remains incomplete.

2026-10-21 continuation: `solve_grounded_recursive_return_component_locked` now receives the active query lock and loads each selected SCC proof-member body through `acquire_query_graph_body_locked`. A cold peer reload releases the service snapshot lock, then revalidates the target epoch, overlay, and exact member revision before the fixed-point solver consumes it; the returned owning handle remains alive for the member proof. `RecursiveReturnProofMemberReloadDoesNotHoldQueryLock` first proves its two-member grounded fixture reaches the SCC solver, then pins the queried root, blocks the cold peer read, and checks concurrent publication completes before release. The interrupted query returns a typed `conflict` for its changed target snapshot instead of mixing proof rows, and reload telemetry reports the unlocked service state. A follow-up audit found that iterative return-relay fallback omitted this same active lock when invoking the general leaf resolver. That handoff is now forwarded, and `ReturnRelayLeafReloadDoesNotHoldQueryLock` blocks the fallback's second cold read after relay recognition has released its first leaf handle; publication completes while blocked and the query rejects the changed epoch. Both focused regressions and complete Global DFG VERIFY pass. Resolver helpers called without an active public query lock, compatibility-handle accounting, detached PSM fact scaling, and immutable-record collection remain open; P2 and the PSM goal are incomplete.

2026-10-21 continuation: Positive reverse-summary cache seeding inside `slice_locked` now reads function identity and graph revision from the body-free catalog instead of calling a body-acquiring graph lookup for every reachable caller. `SlicePositiveSummaryCacheSeedingUsesBodyFreeCallerFacts` creates a selected caller and an unrelated caller of the same local-input consumer under a zero-byte cache, then slices only the selected route. The test store maps opaque locators back to their owning functions and proves the unrelated caller body is never loaded; every observed graph-body reload also reports the service lock released. The three latest residency regressions pass focused VERIFY. This removes one remaining locked body lookup in slice-owned summary work only; other summary entry points without an active public-query lock, multi-target/effect paths, compatibility pin accounting, detached PSM fact scaling, and immutable-record collection remain open, so P2 and the full PSM goal are incomplete.

2026-10-21 continuation: `find_contexts_of_access` now acquires its exact root graph before taking the service snapshot lock and routes reverse-indexed caller lookups through the exact-revision lock-release helper. It snapshots caller site identities before a potentially unlocked reload so a concurrent publication cannot invalidate an active reverse-index iterator. The query revalidates target/overlay and caller revision after each body read, returning a typed conflict if publication changed the epoch. `ContextualAccessRootAndCallerReloadOutsideServiceLock` blocks both the cold root and cold caller reads in separate phases, verifies unrelated publication completes before releasing either barrier, checks unlocked reload spans, and confirms a fresh query still returns the expected call context. Focused context/discriminator tests pass. This closes contextual-access body loading only; remaining summary entry points and multi-target/effect routes still need audit, so P2 and the full PSM goal remain incomplete.

2026-10-21 continuation: `analyze_discriminator` now forwards the active query-lock handoff through stale-tag memory resolution, cross-function STORE provenance validation, nested call-route checks, and reverse-caller guard matching. It snapshots caller site identities before the first possible unlock and stops with `target_snapshot_changed_during_body_reload` if publication invalidates the evidence epoch. `DiscriminatorCallerReloadRunsOutsideServiceLock` holds the target graph resident, blocks a cold guarded caller read, verifies independent publication finishes while blocked, checks reload spans, and then confirms a fresh query still recovers the same-object tag evidence. Focused discriminator and residency tests pass; full VERIFY passed. Remaining body reads in unscoped summary entry points and multi-target/effect paths still require audit, so P2 and the full PSM goal remain incomplete.

2026-10-21 continuation: Public graph handles and compatibility inventory snapshots now use shared external-pin accounting that reports active owner blocks and unique estimated body bytes in service spans. `get_function_inventory_snapshot` copies only the body-free function manifest while holding the service lock, acquires exact body revisions after releasing it, validates the target/machine/function revisions, and retries up to three times; a changing or unavailable snapshot returns a typed partial contract rather than mixing revisions. `InventorySnapshotReloadIsUnlockedAndExternalPinsAreAccounted` blocks a reload, proves concurrent publication completes, requires one retry into a coherent inventory, and checks pin counts/bytes drop after snapshot release. Focused residency/context/discriminator coverage and full Global DFG VERIFY pass. External compatibility handles are measured but not capped; detached PSM projection scaling, no-store source inputs, unscoped resolver reloads, and immutable-record collection remain open, so P2 and the full PSM goal remain incomplete.

2026-10-21 continuation: Slice cursor retention failure now emits a frontier from stable, already captured node identity instead of performing a graph-directory lookup while service and cursor-cache locks are held. Implicit ABI-entry worklist states remember their exact local-entry reference when the graph is pinned; transit-only entries retain the visible call relay, and ordinary pending nodes use body-free catalog metadata for revision qualification. `DisabledCursorFrontierDoesNotReloadImplicitEntryBody` blocks a potential third cold read, verifies that only origin validation and worklist expansion read the body, and proves an unrelated graph publishes before the diagnostic completes. `DisabledCursorFrontierUsesPinnedCallerEntryIdentity` checks exact caller-entry identity after backward interprocedural expansion. Full Global DFG VERIFY passes. This closes cursor-fallback frontier rendering only; P2 remains open for remaining unscoped/multi-target query paths, compatibility ownership limits, detached projection scaling, no-store source inputs, and immutable-record collection.

2026-10-21 continuation: `effective_input_locked` now forwards its active query lock into local CALL-boundary state resolution. A consecutive-call fixture makes the second boundary resolve the first callee's RAX return while an effective-input query holds its snapshot; exact body reload now drops the lock, allows concurrent publication, and converts the changed epoch into the existing bounded summary retry contract. `EffectiveInputBoundaryResolverReloadDoesNotHoldQueryLock` verifies the returned summary is revision-coherent and the body-reload span records the unlocked state. Other unscoped resolver and multi-target/effect paths, detached PSM-fact scaling, and immutable-record collection remain open; P2 and the PSM goal remain incomplete.

2026-10-22 continuation: The multi-target residency fixture now adds a separate blocked `resolve_call_output` pass after the memory-effect pass. It lets the first return target reload, blocks the second, proves unrelated publication completes while the body-store read waits, and rejects the result after the target snapshot changes. A fresh query must still retain both candidate-specific RAX routes. This closes the missing focused return-effect lock-release regression only; P2 remains open for bounded detached PSM fact residency, repository-wide body-record collection, all remaining nested-query/cancellation paths, and scale validation.

### P3 — Automatic observations and value relations

- [x] Scan every operation and SSA value in deterministic order, with priority observations followed by fallback coverage.
- [x] Persist canonical fact rows for exact range/whole-value relations, computed dependencies, and explicit machine-use roles.
- [x] Expose stable paged node lookup for known, unknown, and interior value occurrences.
- [x] Add an explicit resumable pending-dependency worklist whose keys include bit demand, role, context, memory epoch,
  and session; serialize source memberships and resume bounded deltas without graph-body leases.
- [x] Bound retained pointer-inclusion work by keeping one deterministic outgoing-relation cursor per source membership,
  while preserving one-edge-at-a-time work accounting and snapshot identity.
- [x] Extend resumable work beyond pointer inclusion to other dependency families that can be safely reconstructed.
- [x] Qualify mutable-memory continuation with an explicit whole-program memory-state epoch identity.

**Gate:** no nominated candidates; COPY/CAST/PHI/global negative tests and op/value ID collision tests pass. The
role contract, same-width CAST exact-bit relation, schema-v27 persistence, bounded resumable pointer worklist,
whole-program memory-state epoch contract, and value-owned relation-use continuation pass focused Class Recovery tests
and Mermaid report validation. Further queue families should be added only when their inputs can be reconstructed
without graph-body leases and their continuation state remains bounded.

2026-10-18 continuation: Added `SemanticUseRole` and durable `SemanticUseObservation` rows for local operands,
LOAD/STORE address and contents, call targets, control-flow operands, and relation-backed call arguments, returns,
PHI alternatives, and explicit callback bindings. Rows preserve source ranges, call/guard context, certainty, and
relation-table provenance, are available through paged node views and `query_use_observations`, and participate in the
model identity. Schema v27 persists the role table; older snapshots load it as empty rather than fabricating facts.
Focused coverage distinguishes the LOAD address from the returned content, CBRANCH target from predicate, direct
call target from ABI argument, and call argument/return relations. This is a P3 progress savepoint; unresolved-frontier
diagnostics are still not an actionable pending-dependency worklist.

2026-10-18 continuation: Added a machine-only COPY -> same-width CAST -> INT_ADD case. The semantic index now joins
the COPY and CAST occurrences into the exact-bit component and records the CAST's full-width exact relation, while
keeping type interpretations on their individual occurrences and excluding CAST from automatic semantic-domain
merging. The arithmetic result remains outside that component and has computed-dependency evidence. The focused test
and Mermaid validator pass. Full VERIFY then passed all 127 Class Recovery GoogleTests across 30 suites and parsed all
3,825 Mermaid diagrams in the 528 checked-in reports; no report baselines changed for this correction.

2026-10-19 continuation: Abstract pointer propagation now uses a deterministic in-build delta queue for contextual
source-fact/relation pairs. Each queued record carries its source and destination, demanded bit range, semantic use
role, call context, memory-access provenance occurrence, and pinned Global DFG query-session identity. New points-to
facts enqueue their outgoing relations once; queue retention is bounded by the configured work limit, and omitted or
unprocessed dependencies produce a partial frontier, warning log, and span counters. The mega integration fixture
asserts the session marker, scheduled work, and fixed-point drain under its normal budget. Focused VERIFY passed for
the mega composed-object and pointer-lifetime cases, including Mermaid validation. P3 remains open: the queue is
scoped to one build and cannot be serialized/resumed after budget exhaustion, it covers pointer inclusion rather than
all semantic dependency families, and the stored memory-access occurrence is not a whole-program memory-state epoch.

2026-10-20 continuation: Schema v41 now persists compact pointer-inclusion dependency rows with source membership,
relation/destination, bit demand, semantic role, context, optional memory-state fact handle, and pinned query-session
identity. `resume_pending_dependencies` validates the immutable generation and every queued handle, processes a caller-
bounded delta, adds newly discovered outgoing dependencies, rebuilds query postings, and returns a new model generation.
The v41 snapshot round-trip and a 24-step pointer-adjustment integration test cover repeated resumes, zero-budget and
stale-digest rejection, completeness restoration, and resume-span counters. Snapshot and identity compatibility tests,
all 161 Class Recovery GoogleTests, and Mermaid report validation pass in VERIFY mode. At that checkpoint the processing
budget did not cap queue storage; schema v42 and the cursor continuation below address that scale gap.

2026-10-21 continuation: Schema v42 persists an optional deterministic transfer ordinal in each pending dependency.
New builds and resumed generations retain one cursor per source points-to membership; each bounded work item consumes
one context-compatible relation and advances that cursor, so high fan-out no longer retains one pending row per edge.
Non-empty schema-v41 queues decode as legacy edge rows and retain their v24 identity contract; new cursor queues use
identity v25. Cursor ordinals are checked against the reconstructed deterministic adjacency before any relation is
dereferenced. A 48-branch COPY/LOAD integration fixture checks high fan-out, unique cursor membership, snapshot
round-trip, bounded fixed-point draining, and points-to propagation to every branch; the 24-step chain regression
continues to check stale/zero-budget failures, completeness restoration, and telemetry. The focused two-test filter and
Mermaid validation pass. At that checkpoint P3 remained open for resumable dependency families beyond pointer inclusion
and an explicit whole-program memory-state epoch identity.

2026-10-21 continuation: Schema v43 makes the epoch explicit as a domain-separated label over the immutable semantic
model ID. The model ID already content-addresses the complete memory-state fact table, source provenance, and pending
dependency rows, so this gives every fact handle and cursor one persisted owning generation without copying a long
epoch string into every bounded work item or comparing process-local Global DFG revision counters. This generation
label may advance for non-memory semantic changes and is not a cross-build memory-table equivalence digest. Resume
validates the epoch label before dereferencing relation and memory-fact handles, then refreshes it with the newly
published model ID.
Snapshots from schemas v2 through v42 migrate the field from their persisted model ID; schema v43 requires and validates it. The
dependency-resume integration test checks current snapshot round-trip, stale epoch rejection, schema-v42 cursor-queue
migration, and epoch refresh over repeated resumes. P3 remains open for resumable dependency families beyond pointer
inclusion.

2026-10-21 continuation: Schema v44 adds a compact cursor over canonical `SemanticRelationFact` rows for deferred
call-argument, call-return, PHI-alternative, and callback-use observations. The cursor advances by bounded relation
rows, survives a value-only snapshot round-trip, contributes to model identity, and resumes through the existing
dependency API after pointer work is absent or drained. It preserves relation provenance, exact selected bit ranges,
context, and evidence strength. Full storage width and ABI slot refinements remain unknown on body-free continuation
because those values are not currently retained in the relation facts. Schemas v2-v43 load with an empty relation-use
cursor. Focused coverage verifies schema-v43 migration, one-row progress, immutability of the prior model generation,
drainage, and telemetry. The field-projection queue remains intentionally non-resumable until affine receiver
summaries and its recursive route state have a safe durable representation.
### P4 — Context and symbolic memory

- [x] Implement object paths, affine expressions, abstract regions and points-to/escape constraints.
- [ ] Add typed guard projection, epoch/lifetime state, strong/weak update and clobber logic G07.
- [ ] Cover nested versus inline objects, arrays, globals/TLS/stack and unknown calls.

**Gate:** S1.3-S1.12/S1.15 and S3.4/S3.9/S3.12 positive/negative machine contracts pass with explicit uncertainty where required.

2026-10-18 continuation: P4 now interns origin-qualified abstract regions separately from object views and emits queryable
PointsTo/Escape rows with source provenance, context, certainty, and open-target state. Exact address-expression edges
propagate signed byte coordinates from entry-SP/global/TLS region roots; overflow removes the coordinate and records a
frontier, while unknown external targets keep a shared open region and no invented offset. S1.15 asserts that its
published local pointer targets the publisher activation at entry-RSP-0x20, that the global pointer slot is a distinct
absolute region, and that escape/snapshot round-trips preserve the target coordinate. Schema 29 persists region
coordinates; schema 28 migrates them as explicitly unknown. This closes only the explicit region/points-to/escape
contract item. `query_memory_alias` now compares two field observations using same-view, shared-stack-root, or exact
absolute/TLS coordinates. It distinguishes exact-range alias, proven partial overlap, proven disjointness, possible
alias, and unresolved addresses; exact overlap returns byte-to-bit mappings in both access containers. Tests cover
overlapping/disjoint static intervals and ensure different unresolved pointer roots are not treated as disjoint.
The first G07 memory-session overlay now connects the model to Global DFG resolution: it keys semantic coordinates by
function body revision and access identity, and a query can compose exact byte fragments across different SSA pointer
bases. The exporter currently publishes only unambiguous must-strength absolute-storage observations; exact closed
regions can prove overlap/disjointness, while open target sets remain may-clobbers. Focused Global DFG tests cover
composition, disjointness, open targets, stale snapshots, malformed widths, overlay telemetry, exact partial strong
updates, weak may-alias alternatives that preserve the older value, a guarded diamond join with separate path values,
and interprocedural fragment composition across a direct CALL. The Class Recovery stress test proves that global
bindings are produced, consumed by Global DFG to resolve the stored value through a synthetic query location, and that
TLS/stack bindings remain omitted. This is a partial G07 hook, not a complete memory-state solver: byte/bit-aware
reaching-def/use traversal across CFG branches, interprocedural guard-qualified alternatives, volatile/atomic and
opaque-call clobber coverage, and broader P4 fixture coverage remain open.

2026-10-19 continuation: Reaching memory alternatives now retain a typed, durable source-context handle for the STORE
path, separate from the context of the later access. Schema 33 serializes the handle; schemas through 32 still decode
with an explicitly unavailable source context, while invalid handles and contexts from another function are rejected.
The memory-epoch stress fixture checks that the STORE alternative retains the historical `kind == 1` branch guard,
that access and source contexts remain independently inspectable in the report, and that the aggregate build span
counts contextual STORE alternatives without exposing high-cardinality IDs. Existing reports that include the model
fingerprint or residual CALLIND frontier were regenerated after review; the dispatch report now attaches the known
ped target and residual unknown alternative to the exact second CALLIND. This advances typed STORE provenance only:
it does not yet project guards through interprocedural call bindings, implement general byte/bit epoch and lifetime
state, prove strong updates, or cover opaque-call clobbers. G07 and the P4 gate remain open.

2026-10-19 continuation: A complete local memory walk with exactly one concrete reaching alternative now marks that
alternative `must`; joins with distinct branch stores retain `may` on each route, and any unresolved remainder blocks
promotion. `ExactDominatingStoreResolvesLoadContents` and `DiamondJoinRetainsBothGuardedStores` check both sides, while
`KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate` verifies that Class Recovery keeps the singleton STORE
certainty in its durable state row. `resolve_value_at` spans now report bounded must/may memory-alternative counts.
The two affected memory-epoch report snapshots were reviewed and refreshed. This closes only the singleton
strong-update certainty case; it does not establish general byte/bit memory epochs, interprocedural guard
substitution, loop/join proof completeness, or unknown-call clobber coverage. P4/G07 remains open.

2026-10-19 continuation: Global DFG call-output alternatives now retain a typed `GlobalDfgInvocationGuard` for each
exact call-site ID. Caller CFG predicates remain distinct across separate calls to one shared callee; exact byte-map
composition carries nested invocation records, and an unknown callee/effect continues to expose an unknown combined
guard without erasing the exact caller predicate. Missing caller path conditions remain explicit and partial. An
unconditional entry-block tail transfer is not downgraded merely because its outgoing target edge was unresolved;
target uncertainty remains handled by the call resolver. Focused tests cover two guarded callers, unresolved callee
bodies, existing call-boundary behavior, and Class Recovery memory epochs; call-output spans record bounded context
counts. This closes invocation-guard retention at the Global DFG call-output boundary only. Typed argument/guard
substitution, general memory epochs/lifetime, alias-driven strong/weak updates, and opaque clobber coverage remain open;
P4/G07 is not complete.

2026-10-19 continuation: The semantic query index now builds a sorted, derived context-to-relation posting for primary
`call_argument` and `call_return` rows. `query_context_call_bindings` returns the bounded exact substitutions associated
with one typed invocation context without scanning the full relation table; the context's predicate facts and the
boundary relation's actual/formal occurrences stay independently represented. Snapshot loading rebuilds this posting
from canonical relations, so the durable schema and model identity are unchanged. The mega integration verifies exact
guarded RCX-to-formal binding, exclusion of unrelated relation kinds, invalid context/page rejection, terminal posting
range behavior, identical results after snapshot round-trip, and aggregate OpenTelemetry attributes. Reviewed and
refreshed semantic and raw Global DFG reports now show the complete fifth Win64 stack-argument route. This makes
typed context-to-binding projection directly queryable; it does not automatically propagate caller predicates into
callee body facts, and does not close
general memory epochs, alias-driven strong/weak updates, lifetime, or opaque-call clobbers. P4/G07 remains open.

2026-10-19 continuation: `create_memory_region_overlay` now exports must-strength exact coordinates for explicit
TLS-template fields as well as process-global fields. TLS bindings retain the address-space-qualified template region
identity and remain distinct from RAM at an equal numeric address; activation-local and dynamically aligned stack
bindings are still excluded. `SeparatesStaticTlsAndStackStorageOrigins` adds a direct same-thread call that writes
the TLS template before the caller reads it. Its synthetic TLS-region query resolves the callee STORE value through
Global DFG and retains the exact STORE operation as provenance; the paired raw-DFG and semantic-model snapshots show
the additional function and call route. The test also checks exact/must coordinates, RAM/TLS identity separation,
stack exclusion, aggregate overlay/query telemetry, and rendered reports. This is an explicit template-coordinate
contract, not a concrete per-thread identity guarantee or a general TLS lifetime model. Existing S1.6 tests already
cover direct opaque-call invalidation, residual indirect-target invalidation, and a body-proven no-write call, so this
slice did not duplicate those cases. P4/G07 remains open for general memory epochs, alias-driven strong/weak updates,
guarded alternatives, stack-region export, and concurrency semantics.

2026-10-19 continuation: Stack-region export is not safe through the current memory-coordinate contract. A Class
Recovery stack region is interned from function anchor plus an inferred static lifetime epoch, while each Global DFG
overlay row is keyed only by static function body/access and carries region identity plus byte range. The resolver's
exact/disjoint comparison has no dynamic invocation coordinate, so repeated calls to one helper or recursive
activations would share one nominal stack region and could be falsely merged. The implementation therefore continues
to omit stack bindings; source-contract comments now state explicitly that these identities are abstract frame classes,
not runtime activation handles, and `SeparatesStaticTlsAndStackStorageOrigins` checks the omitted-binding boundary.
Safe stack effects require context-qualified per-access bindings plus resolver-side activation matching (including
recursive depth and escaped stack arguments). This is a prerequisite to positive stack-overlay coverage, not evidence
that stack-region export has been implemented. P4/G07 remains open.

### P5 — Scalar, pointer and recursive type constraints

- [ ] Implement type-use lattice/constraints, read/write capabilities, alternatives and regular recursive types.
- [ ] Add polymorphic call bindings and conditional field-slot propagation.
- [ ] Preserve compatible views without unifying all shared-helper callers.

**Gate:** scalar/float/code/data pointer, same-shape decoy and nested closure tests pass; no false equality through PHI or generic functions.

2026-10-18 continuation: The bounded type-flow pass now distinguishes lower alternatives from upper use
requirements. Lower facts follow directed complete-range transfers, while upper requirements move backward to their
producers; context, certainty, PHI weakening, and the exclusions for computed dependencies and partial lanes remain
intact. Schema v30 persists this polarity, and schemas v2-v29 reload with the prior symmetric interpretation rather
than fabricated direction. `KeepsScalarAlternativesContextualAcrossSharedHelper` sends integer and floating-point
alternatives into one helper that also has an integer-use requirement. It checks forward lower-bound propagation,
backward upper-bound propagation to both actuals, retention of the conflicting floating alternative, separation of
caller contexts, absence of `SameType`, and schema-v29 compatibility. The service module reports direction-specific
propagation counts. This remains a P5 increment only: read/write capability variance, regular recursive types,
polymorphic field-slot projection, and the remaining P5 gate are still open.

2026-10-18 continuation: Low P-code LOAD/STORE address operands now seed upper-bound data-pointer evidence with
`read_pointee` or `write_pointee` capability, operation provenance, width, certainty, and the field's local context
when available. The capability flows backward across exact address calculations and matched call bindings; the same
actual passed to separate readers and writers retains separate invocation contexts. Capability absence remains
unknown rather than a negative effect proof. Schema v31 persists this new enum, while schema v30 retains directional
lower/upper bounds with capabilities defaulted to none and schema v29 migrates to historical symmetric evidence.
`PropagatesReadAndWriteRequirementsThroughMatchedCalls` validates the two directions, context isolation, OTel aggregate
metrics/logging, schema migration, and paired semantic/raw-DFG reports. This supplies explicit read/write effect facts,
but full capability-variance compatibility solving, regular recursive types, polymorphic field-slot projection, and
the P5 gate remain open.

2026-10-18 continuation: Exact constant-address projections now compose across bounded call chains, including a
simple path through recursive call-graph components; every projected row retains an immediate-parent link to its
source machine field, and snapshot validation checks the complete ancestry chain. Regular type-graph queries attach
source-value type-use facts only when their complete typed guard route matches that source context; sibling CFG edges
with identical display text remain excluded. A further bounded extension normalizes exact affine receiver addresses
such as `base + index * stride` from Low P-code address expressions and carries the index occurrence and byte stride
into the caller's projected field slot. `ProjectsGuardedSharedHelperFieldsWithSeparateContexts`,
`ProjectsFieldsTransitivelyAndStopsInsideRecursiveComponents`, the 10,000-function relay, and
`ProjectsFieldThroughAffineCallReceiverWithIndexProvenance` cover independent callers, guarded context separation,
transitive provenance, recursive cycle bounds, long relay depth, and affine array-element projection. Computed
addresses remain coordinate evidence and do not imply ExactBits or SameObject. The implementation is still bounded:
unknown/opaque receiver expressions are explicit unresolved frontiers, while cross-view polymorphic field-slot
unification, general virtual-dispatch feedback, full capability-variance/recursive constraint solving, and the P5 gate
remain open.

### P6 — Packed/SIMD logical fields

- [x] Integrate transparent range cursors and multi-consumer demand propagation.
- [x] Preserve byte overlap, endian projection, logical-use evidence, computed updates and store coverage.
- [x] Add packed and wide-copy semantic reports.

**Gate (passed 2026-10-19):** exercised packed layouts preserve source/use ranges, byte overlap, endian projection, and
physical read/write coverage; computed dependencies remain non-exact; no synthetic sink is required; and independent
lanes and overlapping interpretations remain separate.

2026-10-18 continuation: packed-read selection now discovers range-sensitive consumer demand across a whole local graph,
then propagates it backward through only width-preserving COPY/CAST and source-preserving zero/sign extensions before
issuing transparent Global DFG queries. This closes a concrete false negative for `LOAD -> COPY -> SUBPIECE` while
leaving arithmetic as a computed-dependency boundary. The new paired report
[`PackedDemandAcrossExactCopyBeforeSubpiece`](../../services/class-recovery/tests/reports/semantic_model/PackedDemandAcrossExactCopyBeforeSubpiece.md)
shows one physical eight-byte LOAD, an exact full-width COPY, independent low/high lane maps, and floating/integer
consumer evidence; the raw report is under
[`global_dfg/bitfields/`](../../services/class-recovery/tests/reports/global_dfg/bitfields/PackedDemandAcrossExactCopyBeforeSubpiece.md).
The focused fixture also checks shared multi-consumer demand, demand-state budget exhaustion, stage telemetry, and
transparent traversal. This is an incremental demand-discovery fix, not completion of P6: wide STORE coverage,
comprehensive overlap variants, arithmetic update composition, and the no-artificial-sink acceptance gate remain open.

2026-10-19 continuation: partial-range layout projection now consumes optional byte-order metadata rather than
defaulting missing metadata to little-endian. Complete-container mappings remain valid without byte order; explicit
big-endian byte lanes reverse byte positions while preserving bit positions within each byte. A range whose byte
reversal is discontiguous cannot be flattened into the current single-interval field contract, so the raw transparent
relations remain and a frontier records the withheld layout interpretation. The paired packed integration report
[`PackedBigEndianAndUnknownEndianProjection`](../../services/class-recovery/tests/reports/semantic_model/PackedBigEndianAndUnknownEndianProjection.md)
locks down byte-lane and `value[0,3) -> memory[9,12)` behavior (from source word bits `[1,4)`) alongside unknown-endian
uncertainty. This closes only one part of the endian gate. Comprehensive discontiguous scatter/gather mappings, endian-aware STORE coverage, overlap variants,
arithmetic update composition, and artificial-sink independence still require acceptance coverage.

2026-10-19 continuation: schema v32 adds canonical value-to-memory mappings whenever a packed lane's known big-endian
projection changes coordinates, whether the result is one interval or crosses byte boundaries. The range projector
splits at source-byte boundaries, reverses byte positions while preserving intra-byte offsets, and never flattens
discontiguous pieces into a false physical interval. Both LOAD projection and reverse INSERT/STORE projection use the
same contract; identity, observed-layout shape, snapshot validation, and report rendering include both coordinate
spaces. The paired
[`PackedBigEndianScatteredReadAndWriteRanges`](../../services/class-recovery/tests/reports/semantic_model/PackedBigEndianScatteredReadAndWriteRanges.md)
fixture extracts value bits `[4,12)`, increments them as computed influence, reinserts them, and checks matching
physical segments on read and write. Its raw report traverses backward through `INT_RIGHT`/`INT_AND` to LOAD and
forward through `INT_ADD`/`INSERT` to STORE. Schema-v31 migration drops only unavailable segment facts and derived
shape summaries; it does not invent a contiguous range. Full-Class-Recovery REWRITE and VERIFY plus the Mermaid
validator passed. This closes endian scatter coverage for the exercised read-modify-write path, not comprehensive
overlap/store-coverage or no-artificial-sink acceptance; the P6 gate remains open.

2026-10-19 continuation: the final P6 acceptance cases now include a pure `LOAD -> SUBPIECE x2 -> PIECE -> STORE`
copy with no data arithmetic or synthetic consumer, a runtime-selected `INT_RIGHT` whose payload and selector edges
remain conservative and distinct, and a signed one-byte field whose consumed replicated high bits project back only
to source bit `[7,8)`. The sign-extension projector requires a real downstream payload range use before recording the
source bit; the raw `INT_SEXT` relation stays `sign_replication / conservative_support` and is never upgraded to exact
copy. A span/log counter records these source-bit projections. Existing S1.14 ABI cases cover explicit AL/EAX
partial-register write rules; the packed matrix separately covers scatter/recomposition, byte overlap and
alternative interpretations, computed read-modify-write, and endian-aware STORE coverage. The paired semantic/raw
reports live under `tests/reports/semantic_model/` and `tests/reports/global_dfg/bitfields/`. Full
`build.bat class_recovery --test --snapshot-mode=rewrite` and
`build.bat class_recovery --test --snapshot-mode=verify` passed 142 GoogleTests and Mermaid validation of 4,148
diagrams across 578 reports. The P6 gate is closed; continue with P7.

### P7 — Dispatch feedback and hierarchy evidence

- [x] Implement table/slot target discovery, context-qualified target proofs and productive overlay rounds.
- [x] Add construction/destruction lifecycle and multiple/virtual base/covariant-return relations.
- [x] Implement ABI-specific optional table metadata schemas; preserve callback/union alternatives.

**Gate (passed 2026-10-19):** S2 and relevant S3 virtual-dispatch cases pass, including automatic two-step target
discovery, context-qualified MAY/MUST invalidation, and a table-only vbtable revision with unchanged Low P-code.

2026-10-19 verification: the focused `class_recovery` filter passed for automatic target discovery and later target
mutation, construction/destruction vfptr phases, covariant secondary-base return, signed/shared virtual-base routes,
data-only vbtable mutation, returned receiver matching, optional Itanium/MSVC table metadata, callback-table decoys,
shared implementation identities, and table-slot/instance-field separation. The full 142-case Class Recovery suite and
all 4,148 Mermaid diagrams across 578 reports had already passed P6 VERIFY. P7 closes without additional code changes:
the implementation and scenario fixtures were already present, and this continuation supplied focused revalidation.
Relevant test anchors include `VtableDiscoveryUnlocksMoreDiscovery`, `NewMayTargetInvalidatesGuarantee`,
`ResolvesTwoVbtableRoutesToOneVirtualBaseView`, `TracksVbptrTableSelectionAcrossConstructionPhases`,
`SeparatesVptrPhasesAcrossDestructionAndAddressReuse`, `PreservesNullOnCovariantSecondaryBaseReturn`,
`ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown`, and
`FunctionPointerTableDispatchDoesNotProveCxxVtable`.

### P8 — Recursive boundary solver and acceleration

- [ ] Implement G06 iterative call/value/memory SCC solving and matched continuation summaries.
- [ ] Differential-test raw versus generated summaries.
- [ ] Add deterministic widening/certification invalidation and no cyclic self-support.
- [x] Derive alias-safe no-return CFG routes for direct `CALL` and exact constant-target `CALLIND`; computed indirect targets and open target sets remain conservative.
- [x] Add explicit exceptional/noreturn capability G10 and conservative unsupported transfers for the modeled transfer subset.

2026-10-19 P8/G10 capability checkpoint: the bounded transfer contract is covered across Global DFG and semantic-model
fixtures. Provider-supplied exceptional successors retain an explicit `exceptional` edge beside a normal call
continuation; installed exact no-return targets suppress only normal returns and produce typed terminal edges; direct
and exact constant-target indirect updates rebuild dependent callers; computed targets and conflicting aliases retain
fallthrough. Unsupported terminal operations remain open CFG frontiers, and relay summaries decline exceptional/tail
transfer shapes. Aggregate-only batch and dependent-rebuild spans now retain exceptional/no-return edge counts without
per-function stage-span fan-out. Focused Global DFG tests and S3.8 semantic report tests pass in VERIFY mode. This
closes only the explicit capability and conservative-frontier subitem: language-specific unwind reasoning, unknown
handler predicates, and general machine-alias transfer profiles remain unsupported and must stay conservative.

2026-10-19 P8 progress: the existing exact relay accelerator now also recognizes unguarded, full-width `COPY` reads into
unique temporaries after the sole nested call. It admits only two-block CALL/RETURN bodies with no additional blocks,
and rejects copies whose destination overlaps any RETURN operand, whose guard is not proven true, or whose output is
not unique space. This keeps register state, return-target selection, and control flow unchanged. A new three-function
fixture compares the accelerated route and provenance against `recursive_reference`, asserts the accepted-copy count
on the summary span, and generates a paired graph/traversal report. Focused Global DFG REWRITE and VERIFY passed the
relay-summary suite plus loop-memory and tail-adjustor regressions; the standalone Mermaid parser accepted all 428
diagrams in 47 Global DFG reports. This narrows one common relay-shape exclusion but does not implement the shared
recursive value/memory SCC lattice, general recursive-value fixed point, widening, or certification invalidation;
P8 and its gate remain open.

2026-10-19 P8 continuation: the relay acceptance boundary now has a complementary negative fixture. It compares
partial-width COPY, `INT_ADD`-derived temporary, and local RAX-write results with `recursive_reference`, and asserts
that none emits the iterative relay-summary span. Its report starts from each real caller call-effect so the diagrams
show the returned values and the fallback route. The P8 shared recursive value/memory SCC solver and remaining gate
are still open.

2026-10-19 P8 continuation: `ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition` now verifies source-graph
revision invalidation for the return-relay proof. It first queries a wrapper with a harmless full-width COPY into
unique space, then republishes the same function identity with an RAX write. The unchanged caller resolves the new
revision's exact RAX producer through the general resolver, emits no relay-summary span, and matches the
`recursive_reference` result. The paired
[`ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition`](../../services/global_dfg/tests/reports/interprocedural/ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition.md)
report renders the post-replacement DFG and both traversal directions. This adds direct graph-revision invalidation
coverage alongside existing call-target-overlay invalidation; it does not implement general recursive value/memory
SCC solving or widening, so P8 remains open.

2026-10-19 P8 continuation: the recursive memory-preservation cache now has a complementary source-revision
invalidation regression. A two-function no-write SCC first proves that caller bytes survive under a shallow call-depth
policy and reuses its completed cache entry. The test then republishes one SCC member at the same function identity
with a reachable STORE, verifies that the dependency signature causes a fresh non-cache-hit solve, and requires an
explicit Unknown memory effect instead of the previous exact preservation answer. The existing target-overlay
mutation assertion remains after this source-body mutation, so both sources of SCC dependency change are covered.
This validates invalidation of the current boolean memory-preservation certificate; it does not implement the
missing shared recursive value/memory output lattice or general recursive-value fixed point.

2026-10-19 P8 continuation: `ReturnRelayHonorsBudgetsAndDoesNotCachePartialResults` queries an exact three-relay
chain first with insufficient call depth, then with insufficient visited states. Each result stays within the
configured budget, reports its precise incomplete reason on both the result and iterative-summary span, and remains
partial. A subsequent default-policy query on the same caller reaches the exact leaf RAX definition, proving the
bounded frontiers did not poison reusable complete summaries. Its paired
[`ReturnRelayHonorsBudgetsAndDoesNotCachePartialResults`](../../services/global_dfg/tests/reports/interprocedural/ReturnRelayHonorsBudgetsAndDoesNotCachePartialResults.md)
report visualizes the complete call chain and the two-way traversal route. This closes one return-relay budget
regression only; general recursive value/memory SCC solving, widening, and the P8 gate remain open.

2026-10-19 P8 continuation: `IndirectMutualRecursionPreservesGroundedReturnAndUpdatedParameter` now installs two
distinct functions before adding exact closed target overlays for A -> B and B -> A CALLIND sites. A decrements its
single RCX parameter and has a guarded constant RAX base return; B remains a transit-only indirect return relay. The
fixture checks both target sets, the exact A-to-B parameter value and B's implicit RCX entry, the grounded base return
beside the conservative recursive frontier, and agreement with recursive-reference mode. Its report renders both
local CFGs, the dynamic call cycle, the parameter route, and both RAX traversal directions. This exercises the
cross-function indirect-recursion boundary but does not add a general recursive value/memory SCC solver; P8 remains
open. The follow-up report review also renamed the relay-cycle frontier to `return_relay_cycle`: a cyclic relay
subroute can be incomplete while another branch of the same enclosing query still contributes a grounded value.
The follow-up frontier refinement preserves the recursive Unknown's stopping CALLIND operation in provenance and
renders a revision-qualified `return_relay_cycle` frontier at `mutual_indirect_A / O5` in the backward RAX traversal.
The guarded constant base return remains a separate grounded path in the same report. The forward query still has a
`call_depth_or_cycle` frontier at the provenance-backed recursive CALLIND; its public call context is populated only
when each provenance hop matches the pinned target set. The guarded constant base return remains a separate grounded
path in the same report. These frontier diagnostics do not implement the shared recursive value/memory SCC solver
or close P8.
The A/B fixture now repeats the return query after expanding A's target overlay from a closed B-only set to B plus
a residual candidate. The expanded fixture now also lists independent leaf C, which returns `0x66`. Grounded `0x55`
from A and `0x66` from C remain beside recursive and residual Unknown alternatives in both iterative and
recursive-reference modes. Backward and forward return traversal anchor the residual target to A's `O5 CALLIND`, and
the report call graph distinguishes B and C's listed edges from the residual edge. This is multi-target recursive
coverage and snapshot invalidation evidence; it does not implement the shared SCC output lattice.

2026-10-19 P8 continuation: the iterative return-relay proof now accepts a small acyclic pre-call branch diamond when
all blocks are reachable from one synthetic entry, every entry-to-return route necessarily executes the same single
call, all routes converge at the sole RETURN, and all other operations are branch control or full-width copies into
unique space. Its proof rejects cycles, unresolved/external/exceptional edges, post-call branches, alternative return
sites, architecture-visible writes, and memory effects. The per-function structural scan is limited to 256 combined
block/edge/operation rows, while the relay route remains separately bounded by query-state and call-depth policies;
summary spans/logs expose the branch and proof-row counts.
`PreservesGuardedBranchReturnsThroughTransitRelay` differentially checks that only the exhaustive pre-call guard is
eliminated while the child's two guarded RAX values and matched provenance remain intact. Its reviewed report renders
the relay CFG diamond and both leaf-return routes. `PreservesPostCallDiamondGuardsOnReferencePath` is the negative
companion: it requires the post-call branch predicates and exact recursive-reference alternatives to remain on the
general resolver path. This adds a narrow nonrecursive branch-summary case; it does not implement branch-specific
returns, the shared recursive value/memory SCC lattice, widening, or certification invalidation, so P8 remains open.

2026-10-19 P8 continuation: the bounded return-relay proof now also handles acyclic post-call routing and multiple
terminal RETURN sites when the requested return slice is not read by any post-call branch condition. It enumerates
the exact local CFG suffix after the unique nested call, rejects unresolved edges and route-budget overflow, and
retains the OR of every returning route's edge guards on the returned value. All relay effects remain restricted to
branch operations and full-width writes to unique space; an SSA dependency from a post-call condition to this call's
return value declines the summary and preserves the recursive-reference path. The focused fixtures differentially
check one reconvergent post-call diamond, two guarded RETURN sites, the result-dependent negative, exact leaf identity,
matched provenance, and span route counters. The multi-return case generates a dedicated local/interprocedural
report. This is still a bounded acyclic relay optimization, not G06's shared recursive value/memory SCC solver,
widening, or certification invalidation; P8 remains open. This supersedes the preceding note's reference-only
post-call-diamond boundary: independent post-call predicates are now summarized exactly, while a branch that reads
the requested returned register remains on the general resolver path. The multi-return fixture snapshots RCX to a
unique temporary before CALL so its two terminal guards are demonstrably independent of the child result.

2026-10-19 P8 continuation: Global DFG now recognizes one narrow grounded self-recursive return equation. The
candidate must have exactly one closed direct self-call, at least one independent literal or exact full-width
COPY-from-constant RETURN, a complete
acyclic local CFG, and a recursive route that returns the requested register unchanged. The iterative query resolves
terminal exits with that self-edge cut, verifies every removed Unknown belongs to the exact recursive boundary, and
rejects any terminal value whose SSA dependency closure reaches the recursive call effect. It then computes the least
fixed point of terminal values, widens activation-local base guards to `true` with May certainty, and records the
recursive edge once in provenance. `GroundedRecursiveReturnFixedPointUsesTerminalValue` compares the sole retained
producer with `recursive_reference`; the latter intentionally retains an Unknown frontier for non-returning recursion.
The paired `RecursiveReturnValueTransformRejectsGroundedRelayFixedPoint` report proves a post-call `INT_ADD` stays
on the ordinary symbolic path, while the existing pure-cycle test still returns only Unknown. The focused proof scan
is capped at 256 local rows, and span/log attributes report proof and query work, grounded alternatives, recursive
frontiers, and fallback outcomes. This only solves `R = terminal_values union R` for a direct self-recursive
identity-return shape; multi-function output SCCs, transformed recurrence equations, widening/certification
invalidation, and a shared recursive value/memory lattice remain open, so the P8 gate is not complete.

2026-10-19 P8 continuation: grounded return solving now also accepts a simple multi-function direct-call SCC. The
versioned call-component snapshot retains members only for multi-function cycles, so ordinary acyclic singleton
queries do not rescan or allocate per-component member lists. Each accepted member has exactly one reachable,
closed direct call to the next SCC member; its complete local CFG is acyclic, and its recursive continuation contains
only branch/RETURN routing after the CALL while relaying the requested register unchanged. Pre-call argument
preparation remains part of the local body. The solver cuts all component call boundaries
together, enumerates each member's local exits under the same bounded query budget, rejects every Unknown not
provenance-linked to an exact SCC edge, and requires at least one independent literal or exact full-width
COPY-from-constant terminal producer. The resulting finite union carries May certainty, widens activation-local
guards, and records only the finite call path from each producer to the requested member. A three-member A -> B -> C
-> A report verifies all three producers against `recursive_reference` and shows backward traversal from the caller's
RAX effect to every member plus forward traversal to a local consumer. A two-member ungrounded cycle confirms the
solver returns only Unknown. The component proof is capped at 256 aggregate proof-work items; transformed calls,
multi-call SCC members, open/indirect targets, and the shared recursive value/MemorySSA lattice remain unsupported,
so this does not close G06 or P8.

2026-10-19 P8 continuation: the grounded identity-return solver now supports multi-function SCCs with branching
recursive-call topology. Each member's reachable direct call sites must target exactly one member of the same pinned
SCC, and every call must have an acyclic post-call continuation consisting only of branch routing and RETURN. These
continuations may converge: the local exit resolver walks backward over every incoming CFG edge separately, so an
identity-only join is a union of path alternatives rather than an unmodeled computed PHI. Grounding is proven by a
separate entry-to-return walk that avoids every recursive-call block, so a base constant may share the final RETURN
block with recursive results without falsely appearing cyclic. A deterministic bounded BFS finds one
root-to-terminal-member witness path for provenance; all internal recursive call edges are cut simultaneously during
exit enumeration and checked as possible cycle frontiers. The positive A -> B/C -> A fixture verifies four exact
recursive edges and all three independently grounded base producers against `recursive_reference`; a second positive
fixture joins sibling call results and a base value at one RETURN, verifying the complete summary and bounded traversal.
Computed operations after a recursive call still decline the structural proof; the existing transform fallback and
ungrounded cycle fixtures cover those conservative cases. MSVC `/bigobj` is enabled for the Global DFG library and its aggregate tests after this
growth crossed the default COFF section limit. This remains a constant-base identity equation, not the shared recursive
value/MemorySSA lattice, computed recursive equations, widening, or certification invalidation; G06 and P8 remain open.

2026-10-19 P8 continuation: `ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer` exercises invalidation
after a completed multi-function return summary. The test queries an A <-> B SCC, republishes B's body at the same
function identity with a different constant base, and checks that the next fixed point uses the new B graph revision
and retains A's unchanged base. The summary span must still report a complete two-edge component; the
`recursive_reference` result and caller-rooted backward/forward traversals must agree with the installed revision, and
no old B producer may appear in the result or traversal. The report renders the post-replacement graph and paths.
This verifies graph-revision/index refresh for this bounded constant-base solver, not general may-fact epochs or
certification invalidation when new target/alias alternatives appear; deterministic widening and full G06 remain open.

2026-10-19 P8 continuation: the grounded constant-base component proof now accepts indirect recursive edges only
when the pinned Global DFG target view contains one closed in-component candidate. ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent
first queries an open A -> B -> C chain, then atomically replaces analysis-owned target facts to close C -> A without
changing any local graph revision. The rebuilt three-member SCC fixed point returns the same concrete producers as
recursive_reference while discharging only its explicit cycle frontier. UngroundedIndirectRecursiveReturnComponentRemainsUnknown
is the negative companion: exact A <-> B CALLIND edges whose call effects overwrite pre-call constants have no
independent terminal value, so the solver returns Unknown. Both tests validate telemetry and publish categorized
call-graph, local DFG/CFG, and traversal reports; the Mermaid validator accepts the reports. This closes only exact
closed indirect edges for constant-base identity equations. Open/multiple target sets, computed return transforms,
recursive MemorySSA outputs, deterministic widening, and general certification invalidation remain open; G06 and P8
are not complete.

2026-10-21 P8 continuation: recursive call-output guards now retain activation scope. For an exact same-function
operation output, Global DFG uses a bounded, complete local-CFG reachability proof in both directions before
separating a recursive return-arm guard from the caller's call-site guard; post-call RETURN-route disjunctions remain
on the value. A proven relay may keep an irrelevant pre-call reconvergence predicate in its typed invocation context
without making it a value predicate. Regression coverage checks implicit A -> B -> C -> A, direct self recursion,
grounded recursive target overlays, post-call route guards, and invocation-context retention. The recursive raw oracle
now compares unique terminal producer identities when one static producer is visited at multiple activation depths.
Global DFG VERIFY passes 209 tests, and the directly dependent Class Recovery suite plus Mermaid validation passes.
This fixes guard conflation and the finite-producer comparison only; shared recursive value/MemorySSA solving,
computed return equations, deterministic widening, and general certification invalidation remain open, so G06 and P8
are not complete.

**Gate:** 10k relay, repeated return callsites, indirect recursion and exception/tail negatives pass without host stack growth or context contamination.

### P9 — Layout and semantic tag projections

- [x] Produce field/type/hierarchy candidate views with complete supports and unknown extents.
- [x] Add scoped semantic assignments and reviewed arithmetic/tag policies.
- [x] Implement explain for included and missing results.

**Gate:** Ammo and nested/variant tag tests pass; hierarchy assertions have evidence tiers rather than source-name matching.

2026-10-19 P9 continuation: The quantity-policy regression now assigns an explicit `Ammo` tag and requires it to
cross an integer increment only as hypothesis-strength semantic-quantity evidence; the existing default-policy check
still rejects treating the arithmetic result as exact bits. A scoped Vehicle/Ped overlay test places a shared callee
value under two distinct MUST contexts, follows the Vehicle branch into a nested helper, and rejects cross-variant
bindings. `explain` now has direct coverage for a present node (including its use facts and snapshot reload) and a
syntactically valid stale stable reference, which returns `source_present == false`, empty evidence pages, and a
`recode.result=source_missing` span attribute. These tests close the scoped-tag and included/missing-explain items.
2026-10-19 P9 candidate-view continuation: object-group and observed-layout-shape queries now include a
page-independent static physical-access envelope, dynamic-index presence, and an explicit unknown exact object extent.
The group query keeps full page counts for contextual fields, type-use facts, and relation evidence; shape queries
retain the complete supporting field-index sequence through bounded paging. End-to-end tests verify that a selected
page does not shrink the envelope, array index terms remain flagged without pretending to know the array length, and
an adjusted subobject candidate carries the same evidence tier and operation supports as its machine address relation.
The query does not convert adjusted views or matching layouts into C++ inheritance or nominal type equality. Together
with the preceding scoped Ammo, nested variant, and included/missing explanation tests, this closes P9's projection
gate for the current evidence vocabulary; broader type materialization and hierarchy-selection remain future client
work and do not change the underlying machine facts.

### P10 — Compact persistence and graph eviction

- [ ] Spill authoritative fact/context/proof tables under a bounded application-controlled page-working-set policy.
- [x] Spill deterministic rebuildable query postings into a model-owned temporary mapping under per-model and process byte limits.
- [x] Qualify stable node lookup by function content generation and node kind.
- [x] Rebuild deterministic sorted query postings after build and snapshot reload.
- [ ] Compact complete generations into a durable table format and release full staging rows before publication.
- [x] Serialize/reload model independently of source-body residency; implement atomic publication.
- [x] Validate malformed/stale inputs and memory/disk budget outcomes.

**Gate:** same semantic queries after all idle graph bodies are evicted; exact provenance reload works; cancellation/disk errors preserve previous generation.

2026-10-23 P10 checkpoint: snapshot serialization and atomic content-addressed publication are covered independently of
graph construction. A new three-function test builds portable source graphs, loads them into a fresh Global DFG with a
zero-byte resident-body budget, releases each graph lease, then queries a decoded semantic snapshot and resolves the
same content-qualified provenance references. It also requires canonical encode/decode/encode bytes to match. Existing
store tests cover malformed locators/payload corruption, per-record and aggregate disk quotas, migration and crash
recovery, and cancellation before atomic publication while preserving the prior generation; codec tests cover malformed
documents, stale handles, conservative row/nesting memory estimates, and bounded cancellation. The P10 phase remains
open because spillable durable fact/context/proof tables and compact generation publication are not yet implemented.
Build telemetry now records a constant-time lower bound for fixed-capacity top-level semantic and query-index vectors,
including the occurrence and durable-node directories, without claiming to account for nested payloads. This provides
row-width/capacity evidence for the future layout work; it is not a peak-RSS measurement. The parser's row limit is an
estimated staging guard, not a measured RSS guarantee. Rebuilt query postings and the fixed-layout canonical type-use
table now use `SemanticRowTable` and share one temporary file-backed mapping after 64 MiB of combined per-model resident
vector capacity; one model may spill at most 2 GiB, and all live semantic-table mappings within one process share a
4 GiB reservation. Snapshot reload rebuilds postings and maps the canonical type-use and use-role rows using the same policy. The
OS manages mapped-page residency, so this bounds ordinary vector allocations and temporary disk
bytes but is not a hard RSS or mapped-page working-set cap. Other authoritative facts and nested context/proof payloads
remain resident, and compact generation publication remains open.

2026-10-23 continuation: `SemanticTypeEvidence` is now stored as a fixed-layout canonical fact table and shares the
same bounded temporary mapping as sorted query postings. The 64 MiB resident threshold applies to their combined
vector capacity, while the existing per-model/process mapped-byte limits and cancellation-before-bind behavior still
apply. Snapshot encoding reads the canonical type-use row order independent of backing; decoding appends bounded
row batches without retaining a duplicate resident batch, then rebuilds postings and applies the same mapping policy.
Focused tests cover budget rejection and cancellation without replacing any resident source, mapped row values,
copy-on-write, mapping cleanup, query equivalence, and snapshot byte equivalence after reload. This currently covers
two high-volume fixed-layout fact families only: field, relation, memory, points-to, context, guard, and proof payload
tables remain resident, and the mapping is temporary rather than a durable compact generation. P10 remains incomplete.

2026-10-23 continuation: `SemanticUseObservation` now uses the same fixed-layout row abstraction and shares the
bounded mapping with canonical type evidence and derived postings. These rows retain operation-operand, memory,
control-flow, PHI, call-boundary, and callback roles plus occurrence, range, context, strength, and relation handles;
they are semantic facts used by clients, not expendable query accelerators. Snapshot decoding moves resident batches
into the row table and reapplies the mapping policy after rebuilding use-role postings. Spill tests cover
budget/cancellation atomicity, row equality and cleanup, copy-on-write, storage-independent queries, and snapshot reload.
This remains partial P10: nested-payload facts, context/proof tables, generation-aware durable compact storage,
source-body eviction equivalence, and large-baseline RAM/disk/throughput measurements remain open.

2026-10-23 continuation: `SemanticPendingDependency` is now the third fixed-layout authoritative fact family backed by
the same bounded row mapping. The rows preserve source membership, transfer relation/destination, demanded bit range,
use role, context, memory epoch handle, and outgoing-transfer cursor so a partial fixed point can resume from the exact
serialized work state. Snapshot assembly moves resident batches into `SemanticRowTable`; build and reload apply the
same storage policy. The pointer-resume integration fixture forces zero ordinary-table capacity, confirms pending rows
are backed after build and reload, then drains the mapped queue without changing its source generation. Resume telemetry
now distinguishes resident capacity from mapped row bytes instead of labeling both as vector capacity. This adds
bounded storage for one continuation/proof family, but nested-payload facts, contexts, durable compact generations,
source-body eviction equivalence, and baseline-scale resource measurements remain open.

### P11 — Complete mandatory stress program and snapshot sequence

- [ ] Finish every S1/S2/S3 variant, all canonical mini-fixtures, M0-M21 outcomes and composed mega program.
- [ ] Generate both reports for each scenario with source oracles, actual P-code and all required route checks.
- [ ] Add real MSVC compiler-lowering track and configured cross-platform ABI lanes.

**Gate:** MUST/MUST NOT contracts pass for all supported machine cases; intrinsically ambiguous cases return specified MAY/Unknown. All goldens and Mermaid blocks verify.

### P12 — Scale and release audit

- [ ] Run full L1-L11 workloads and the 200k-function tier with measured representative density.
- [ ] Record working set, model size, worklist growth, query latency and bounded conservative degradation.
- [ ] Run the real-program smoke/scoring tier and audit false object/type merges.
- [ ] Review all reports against independent machine expectations and document remaining unsupported capabilities.

**Gate:** no graph cloning per invocation, no target-only SSA rebuilds, no silent budget loss, reproducible model content and verified scoped partial results. Scale claims include measured node/fact counts and machine profile, not only function count.

2026-10-19 P12 continuation: Global DFG batch publication now keeps detailed CFG/SSA/memory builder spans and
per-function DEBUG/INFO lifecycle logs disabled beneath its aggregate `build_functions` boundary. Single-function
builds retain their stage detail. Both the two-function batch contract and the existing 10,000-function relay stress
case capture spans and assert that per-function stage spans are absent while the aggregate batch span remains. This
is a focused telemetry-volume guard, not the required working-set measurement or 200,000-function scale gate.

### 20.1 Validation workflow during implementation

Use the new focused wrapper mode and GoogleTest filters for the changed feature. Run directly affected Global DFG tests when its contracts/resolver change. Do not use build.bat all as an iteration loop.

Golden workflow:

    build.bat class_recovery --test --gtest_filter=<affected cases>
    inspect generated-vs-golden differences and machine oracle
    build.bat class_recovery --test --gtest_filter=<affected cases> --snapshot-mode=rewrite
    build.bat class_recovery --test --gtest_filter=<affected cases> --snapshot-mode=verify

The `class_recovery` build mode and service test target are registered. Each implementation milestone must run the focused cases it adds; the full gate still requires all mandatory fixture scenarios and dependent Global DFG checks.

At release, run the complete service suite, directly dependent Global DFG cases, required compiler lane, large scale tier and report parser validation. Builds/tests receive finite timeouts/cancellation support and recorded durations.

## 21. Risks, limits, and explicit non-shortcuts

| Risk | Design response and required evidence |
|---|---|
| Source type information was erased | Preserve compatible interpretations and evidence tiers; no universal perfect-recovery promise |
| Object identity confused with type equality | Separate relations, lifetimes and context views; repeated-call/linked-list/decoy negatives |
| Single helper merges unrelated types | Polymorphic summaries and invocation bindings |
| Growing targets break must facts | May closure/certification strata with explicit dependency epochs |
| Alias analysis misses a mutation | Unknown external regions, weak updates, byte overlap and explicit effect limits |
| Context explosion | Factored templates, bounded predicate/context domains and scoped Unknown |
| Whole-model compactness still consumes GB | Byte-accounted memory/disk budgets, spillable tables and realistic 100M-occurrence sizing |
| Runtime graph eviction breaks provenance | Durable anchor directories and separate immutable body repository |
| Packed fields collapse into whole-word types | Physical-span/logical-range distinction and use-driven transparent flow |
| Same shape or vtable code is treated as inheritance | Distinct table/function/type identities and independent hierarchy evidence |
| Circular rules fabricate proof | Grounded support closure and SCC no-self-support validation |
| Same engine twice appears to prove correctness | Independent machine oracles and small reference evaluators |
| Report looks plausible but routes are wrong | Exact anchor/range/context assertions, real Mermaid parsing and report review |
| Concurrent/mutable/self-modifying code | Model capabilities and epochs; preserve external unknown rather than static closed-world claims |

No fixture-specific addresses, names, offsets, discriminator literals or class-count recipes in production rules. No decompiler source AST/type oracle as an input. No timeless merge of every writer to a global. No pointer/contents conflation. No target count interpreted as target exhaustiveness. No complete source layout inferred from unobserved gaps.

## 22. Research basis and decision rationale

The following are supporting primary sources, not dependencies or promises to port another analyzer.

- The realizable-path formulation in [Reps, Sagiv and Horwitz, Interprocedural Dataflow Analysis via Graph Reachability](https://research.cs.wisc.edu/wpis/papers/diku-tr94-14.pdf) motivates preserving matched calls and returns. Its finite/distributive assumptions are restrictive; the full PSM with alias/type/context reasoning is not claimed to be one IFDS problem or to inherit its polynomial bound.
- [Noonan, Loginov and Cok, Polymorphic Type Inference for Machine Code](https://arxiv.org/abs/1603.05495) motivates recursive types, polymorphism and subtyping for erased binary types. This plan uses those requirements to reject global type unification through generic helpers.
- [Smith, BinSub](https://arxiv.org/abs/2409.01841) motivates evaluating algebraic subtype constraints as the type-solver foundation. The proposed implementation must demonstrate its own correctness and scale; the paper's benchmark results are not predictions for this repository.
- [LLVM MemorySSA](https://www.llvm.org/docs/MemorySSA.html) motivates sparse versioned memory dependencies and alias-aware clobber walking. LLVM's documented MemorySSA is intraprocedural; the session-based interprocedural memory/context integration here is a separate project design.

The recommended implementation is a typed evidence/constraint model with context-sensitive views and sparse relational fixed points. It satisfies the requested “groups” use case while preserving the distinctions needed for trustworthy class recovery, scalar types and semantic tags.

2026-10-18 continuation: S3.3 now has an explicit opaque-callback contract in the public build policy. The contract pins one exact registration CALL, callback code-pointer ABI slice, captured-context slice, one later opaque dispatch CALL, event slice, and the callback's context/event entry slices. The model verifies that the selected registration input resolves to the declared callback body, then emits separate hypothesis-strength context-capture and event-binding relations with exact full-width bit ranges and both boundary callsites as provenance. The two registrations of the same callback remain independent; no synchronous call edge or closed-world effect guarantee is inferred. Schema v25 persists relation contract IDs and reads schemas v2-v24 without fabricating callback facts. The new integration test verifies unknown-default behavior, one-registration scoping, event-guard continuity into a callback field access, telemetry, schema round-trip, paired semantic/raw reports, and Mermaid parsing. Focused callback and metadata compatibility tests pass.

2026-10-18 continuation: S3.4 now has a dedicated canonical Low P-code case in [`class_recovery_pool_lifetime_integration_tests.cppm`](../../services/class-recovery/tests/class_recovery_pool_lifetime_integration_tests.cppm). A 32-bit ABI index selects a pool slot through `PTRADD` with stride 0x20; the slot receives a Vehicle vptr and CALLIND, crosses an unresolved possible-lifetime-ending call, then receives a Ped vptr and a second CALLIND. The model retains exact table-slot relocation provenance and both targets while preserving residual target uncertainty; the +0x18 Vehicle and +0x1c Ped observations keep their `index * 0x20` term in distinct lifetime-qualified object groups. Assertions forbid direct SameObject/SameType relations between the two method receiver entries and reject address-reuse-based object-group links. Paired [semantic](../../services/class-recovery/tests/reports/semantic_model/PoolPointerVptrLifetimeEpochs.md) and [raw Global DFG](../../services/class-recovery/tests/reports/global_dfg/memory/PoolPointerVptrLifetimeEpochs.md) reports include exact STORE-to-LOAD routes and bounded traversals. Focused and complete Class Recovery validation plus Mermaid parsing passed; the full S3 adversarial matrix remains open and S3.5 is next.

2026-10-18 continuation: S3.5 now explicitly checks three pointer-representation roles using the existing tagged-mask, signed-relative, and compressed-pool fixtures. A compressed handle and its zero-extended/scaled index remain non-pointer scalar values; only combining the scaled offset with the pool base gives the pool-slot address a data-pointer role, which the payload address preserves. The tests also retain the existing negative guarantees: raw tagged bits are not a data pointer or exact identity with the masked value, relative displacement bits remain scalar until address formation, and the pool stride plus child field displacement do not become a giant owner offset. The paired semantic and raw memory reports remain snapshot-verified. Focused S3.5 cases, the full 112-test Class Recovery suite, and Mermaid parsing passed; S3.6 is next.

2026-10-18 continuation: S3.6 adds `ClassRecoveryVirtualFamilyIntegration.KeepsVtableSlotOffsetOutOfInstanceFieldOwner`. The immutable instance image relocates its +0x00 vptr to a separate table, whose +0x20 code slot resolves one method body; that method independently reads the instance payload at +0x20. The test checks both accesses share the same numeric displacement but retain different owner groups, the table pointer and method receiver have data-pointer roles, and the selected slot contents have a code-pointer role. Machine-read provenance names the instance relocation and exact table-slot relocation, while residual target uncertainty remains open. Paired [semantic-model](../../services/class-recovery/tests/reports/semantic_model/S3_6VtableSlotOffsetDoesNotBecomeInstanceField.md) and [raw Global DFG](../../services/class-recovery/tests/reports/global_dfg/control_flow/S3_6VtableSlotOffsetDoesNotBecomeInstanceField.md) reports show the distinct address routes and traversals. Focused and complete Class Recovery VERIFY checks passed: 113 tests, with 3,611 Mermaid diagrams parsed across 492 reports. No production algorithm change was needed. S3.7 follows.

2026-10-18 continuation: S3.7 adds `ClassRecoveryControlTransferIntegration.BranchindSwitchEdgesStaySeparateFromCallindDispatch` and `TailAdjustorKeepsOneReturnFrameAndFifthStackArgument`. The BRANCHIND fixture pins two local switch successors and separate branch/call target SSA values, while an unresolved CALLIND remains a call boundary with no invented candidate row. The tail fixture stages the fifth stack argument beside a decoy, adjusts RCX in a thunk, and tail-branches to a method that reads receiver and fifth-argument fields before returning RAX. Both forward and backward transparent traversals preserve exact RAX bit mapping with MAY confidence; the caller's later `+1` remains a computed dependency. This test exposed and fixes backward-slice handling that had skipped terminal tail blocks because their CFG successor points outside the function: call-effect queries now resolve the tail target's requested return register under the existing caller continuation. Paired [semantic](../../services/class-recovery/tests/reports/semantic_model/S3_7TailAdjustorKeepsOneReturnFrameAndFifthStackArgument.md), [tail-interprocedural graph](../../services/class-recovery/tests/reports/global_dfg/interprocedural/S3_7TailAdjustorKeepsOneReturnFrameAndFifthStackArgument.md), and [BRANCHIND/CALLIND graph](../../services/class-recovery/tests/reports/global_dfg/control_flow/S3_7BranchindSwitchEdgesStaySeparateFromCallindDispatch.md) reports are snapshot-verified. Focused S3.7 validation and complete Class Recovery VERIFY pass: 115 tests and 3,667 Mermaid diagrams across 500 reports. S3.8 follows.

2026-10-18 continuation: S3.8 strengthens `ExceptionalAndNoReturnTransfersKeepPathsSeparate` to check that an unknown exceptional-handler predicate remains scoped to the handler and does not taint the known `call_normal_return` continuation. The new `UnsupportedTerminalTransferRemainsAnOpenFrontier` fixture marks a CALLOTHER instruction terminal while leaving its machine transfer kind unsupported, then places another decoded field read after it. The Global DFG builder now records `unknown_terminal_transfer`, marks the CFG incomplete, exposes a bounded transfer-count span attribute and aggregate debug log, and uses `unknown(cfg_path)` for disconnected decoded blocks under an incomplete CFG instead of claiming they are unreachable. The +0x08 read before the transfer remains MUST; the later +0x10 read remains unknown. Paired [semantic](../../services/class-recovery/tests/reports/semantic_model/S3_8UnsupportedTerminalTransferRemainsAnOpenFrontier.md) and [raw CFG/traversal](../../services/class-recovery/tests/reports/global_dfg/control_flow/S3_8UnsupportedTerminalTransferRemainsAnOpenFrontier.md) reports are generated and Mermaid-validated. This closes the S3.8 transfer-path subset; it does not claim to complete the broader G10 machine-alias or general unwind-semantics work.

2026-10-18 continuation: S3.9 adds a three-width matrix for unaligned writes at tag byte +1 and verifies that none becomes a must-current four-byte discriminator, while the earlier `kind == 1` guard and independent payload reads remain indexed. It also introduces an explicit atomic-access bit on Low P-code and Global DFG memory-access records, persists it in schema v6 with v1-v5 compatibility, and treats atomic accesses as conservative memory-state barriers with their own resolver reason. The paired reports show physical overlap widths and distinguish `[volatile]` from `[atomic]`; the Global DFG persistence test verifies schema-v6 round-trip and v5's default `false`. Focused checks and complete Class Recovery/Global DFG VERIFY suites passed; the full report Mermaid validator also passed. This closes the S3.9 gate; S3.10 follows.

2026-10-18 continuation: S3.10 is covered by `NonFirstAbiPointerArgumentOwnsItsFieldView`, `HiddenSretAndExplicitReceiverKeepAbiPortsSeparate`, and `XmmFifthStackAndHiddenSretPortsRequireExplicitProfiles`. The tests pin ABI ports from the explicit Microsoft x64 profile: scalar RCX plus non-first `self` in RDX, then hidden-sret RCX plus explicit receiver RDX. They verify field ownership from the actual argument port, exact matching call bindings, MUST-NOT crossed bindings, distinct result/receiver object groups, and caller stack-buffer projection. Reports retain the profile, raw memory accesses, and bidirectional traversals; focused VERIFY and Mermaid parsing pass. No duplicate fixture or production change was needed. This closes S3.10; S3.11 follows.

2026-10-18 continuation: S3.11 adds `KnownTableAndExternalVptrAlternativeRemainOpen`: two branch-local stores join at one vptr load and CALLIND, with one route resolving through a read-only absolute relocation and the other reaching an unmapped external table slot. The semantic assertions retain exactly the known installed method, both image-read traces, the method's own +0x20/8 field, and an explicit residual-unknown frontier; the build span reports one candidate. Paired semantic/raw reports are generated and Mermaid-validated. Report review also found that the static-target Mermaid renderer chained alternative image reads in iteration order and attached the last one to the candidate without a supporting relation; the renderer now draws each read only to its LOAD and links candidates independently to CALLIND. S3.11 is closed after full Class Recovery snapshot rewrite and VERIFY.

2026-10-18 continuation: S3.12 is complete. `KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate` keeps the pre-STORE `kind == 1` guard attached to its original LOAD while exact reaching-STORE facts establish current `kind = 2` at both later field-access points; a second tag LOAD supplies the nested `kind == 2` guard. The test checks that no contradictory value pair is conjoined on one occurrence, that the current-state fact survives query/group APIs and schema-v14 snapshot round-trip, and that the report displays STORE provenance and per-route certainty. Direct Global DFG tests cover exact STORE replacement, unknown STORE input, and reassigned object-base rejection. The paired reports and Mermaid diagrams passed the full Class Recovery VERIFY, and the three direct discriminator tests passed the focused Global DFG VERIFY. This closes S3.12; S3.13 is next.

2026-10-18 continuation: S3.13 adds `ClassRecoveryStaticDispatchIntegration.ExternalObjectDispatchShapeRemainsUnknown`. The fixture contains only an externally supplied receiver, `LOAD [p+0]`, `LOAD [vfptr+8]`, and `CALLIND`; it installs no constructor, static table bytes, relocations, or candidate bodies. The model retains the exact +0x00 and +0x08 field observations, code-pointer use, an unresolved call-target frontier, and Global DFG's open residual target set. It does not invent an image-backed target, table schema, constructor, or non-virtual conclusion. Paired semantic/raw reports show the two runtime reads and backward/forward traversals from both values; focused and full Class Recovery validation plus Mermaid parsing passed. This closes S3.13; S3.14 is next.

2026-10-18 continuation: S3.14 adds `ClassRecoveryCloneProvenanceIntegration.ClonesWrapperAndInlineLoweringKeepDistinctEvidence` plus `ClassRecoveryScale.LongCopyAddChainRetainsFieldRoute`. Two machine functions have identical four-operation Low-P-code bodies at different code and temporary addresses; a wrapper calls one clone, while a dispatcher calls both clones and contains an inline-equivalent +0x10/8-byte LOAD. All three LOADs remain separate evidence rows and owner views while the normalized observed shape has one candidate with three supporting rows. Independent RCX/RDX roots retain no must SameType or SameObject relation. The paired [semantic report](../../services/class-recovery/tests/reports/semantic_model/S3_14CloneInlineWrapperProvenance.md) and [raw Global DFG report](../../services/class-recovery/tests/reports/global_dfg/control_flow/S3_14CloneInlineWrapperProvenance.md) include all four call edges and bidirectional traversals; they identify the caller's unknown-memory-effect boundary and possible external callers explicitly. A separate 1,024-operation alternating COPY/ADD-zero route reaches its exact +0x10 field LOAD, and the aggregate build span reports the expected operation count without adding hot-loop telemetry. This closes the S3.14 fixture gate; later P4 and other plan gates remain open.

2026-10-19 continuation: Global DFG now has a bounded backward CFG path probe for exact memory byte fragments.
It selects the incoming edge before scanning each block, carries a separate latest-writer map and path guard per route,
and keeps exact source STORE/value identities with address-ordered byte ranges. Exhaustive paths with different
compositions remain guarded MAY alternatives; identical complete compositions across every route collapse to one MUST
result. Partial caller-state bytes, unresolved path guards, cycles, and exhausted work budgets remain explicit
Unknowns; calls, volatile/atomic accesses, possible aliases, and incomplete CFGs still use the conservative resolver.
DiamondPathsComposeComplementaryByteFragments checks both complete branch maps, guards, provenance and telemetry;
DiamondPathsKeepUncoveredByteFragmentsUnknown checks that complementary fragments from mutually exclusive paths
are never combined; a one-state query budget checks explicit exhaustion. The full Global DFG memory test filter and
targeted packed/bitfield/discriminator Class Recovery tests pass in VERIFY, including Mermaid validation. This closes
only local CFG byte-fragment composition. Interprocedural guard substitution, general memory epochs/lifetimes,
call-clobber coverage, and broader alias/TLS/stack cases remain open; P4/G07 is still incomplete.

2026-10-20 continuation: `find_node_views` now returns bounded, ordered call-argument routes for object views, so a
guarded caller can be traced through an unchanged relay into a shared field reader. Each callsite route is a separate
view; complete full-range bit mappings may be either MUST or MAY, and the weakest route strength remains attached
without upgrading MAY evidence. Contexts from sibling callers are removed before one route is projected. A computed
receiver adjustment, partial mapping, recursion cycle, or route-search bound leaves explicit incomplete provenance
and does not project an outer guard. The mega machine-only fixture checks an exact Vehicle A -> B -> C relay, a
computed Ped receiver adjustment negative, sibling/direct caller separation, report output, and query telemetry;
the semantic and raw Global DFG snapshots pass VERIFY and Mermaid validation. This adds route provenance at the node
query layer, not general interprocedural guard substitution for memory epochs: call/return memory state, aliases,
activation identity, and opaque-call effects remain open, so P4/G07 remains incomplete.

2026-10-20 continuation: Exact current-state discriminator alternatives now carry Global DFG's individual caller
invocation guards with the reaching STORE provenance. Class Recovery reverses the resolver's unwind order into an
access-to-STORE route. Each hop retains the exact caller/callee memory-base storage pair proven by the resolver;
ordinary `call_argument` relation rows are supplemental provenance and do not by themselves prove that the same
memory object crosses the call. This storage pair covers a transit-only function whose implicit ABI input has no
local SSA value or relation row; the pointer is selected only by exact full-width identity, and ambiguous mappings
remain incomplete frontiers. Missing call occurrences or substitutions are never converted to unconditional
bindings. Schema 34 persists the call occurrence, normalized guard, relation indexes, storage pair, and
route-completeness state, while schemas through 33 still decode without fabricated invocation routes.
`RetainsGuardedCalleeStoreInvocationRoute` follows a guarded caller through an SSA-silent relay into a writer callee,
checks the caller `RDI -> RCX` and relay `RCX -> RCX` substitutions, both call guards, snapshot round-trip and aggregate
telemetry, and generates a semantic route table plus the raw Global DFG report. This closes only the exact guarded
invocation-provenance link for resolved current discriminator STOREs;
general memory epochs/lifetimes, alias-driven strong/weak updates, activation identity, volatile/atomic and opaque-call
clobbers, and open/unmapped call routes remain P4/G07 work.

2026-10-19 continuation: Class Recovery schema v35 now persists selected packed bit intervals for local current-memory
facts, plus exact STORE-source-to-memory bit maps. Before a subrange or partial-mask LOAD, the service uses Global DFG
to retain each reaching local STORE as its own guarded alternative when exact STORE provenance and bit coverage are
proven. Adjacent exact source intervals may jointly cover a selected field; computed, ambiguous, uncovered, or
otherwise unresolved routes remain explicit frontiers. Ordinary whole-container loads and normal function-entry
memory without local STOREs do not become false packed frontiers. A no-write direct leaf callee may preserve the
memory route only when its unique direct target and lack of writes are proven. The CFG fixture covers two guarded
STORE branches, a joined packed read-modify-write of bits `[3,6)`, traversal, telemetry/log assertions, and schema
validation; paired semantic and raw Global DFG reports are snapshot-verified, including Mermaid parsing. Full
Class Recovery VERIFY passes (147 cases and both CTest entries). This closes only the tested local CFG packed
current-memory projection subset; general interprocedural fragment composition, alias-driven strong/weak updates,
lifetime/activation state, opaque-call effects, and broader P4/G07 work remain open.

2026-10-20 continuation: The Global DFG call-output resolver now rebases an exact caller memory query onto the
callee's passed pointer when both addresses reduce to one root plus a checked signed displacement through full-width
COPY and constant INT_ADD/INT_SUB chains. A post-call stack-pointer alias is accepted only when the prior direct
targets are complete and their ABI profiles prove that register is preserved; its pre-call value must also resolve
uniquely within the remaining query budget. Two callsites passing `RSP+0x100` and `RSP+0x200` to the same writer,
which stores at `RCX+4`, independently resolve reads at `RSP+0x104` and `RSP+0x204` to that callee range. Each
invocation guard carries the callsite plus caller/callee storage and offsets. Class Recovery schema v36 persists both
displacements, requires both offsets alongside the exact full-width base pair before marking a memory route complete,
and leaves schemas through v35 with no fabricated offsets. The focused raw-DFG report renders the two call inputs,
local graphs, and traversals; the Class Recovery paired report checks the persisted route and aggregate span counters.
This is a static root-relative address translation only: dynamic arithmetic, PHIs, ambiguous roots, incomplete target
sets, nested/open mappings, and recursive activation ambiguity remain unresolved. It provides no runtime stack-frame
identity, so it advances one exact P4/G07 boundary without closing the gate or the stack-region export/lifetime work.

2026-10-19 continuation: `CallsiteNestedStackAddressTranslationComposesRelayAdjustments` extends exact memory query
rebasing through a transit-only relay with a pointer adjustment. The route maps caller `RSP+0x104` to relay `RCX+4`,
then to writer `RDX-0x0c`; both call hops, exact stored value, argument queries, traversal, and rebase span counts are
asserted in a three-function report. This exposed a false ambiguity in leaf writers: adding every ABI pointer slot
alongside a concrete normalized STORE base let an unused aliased register compete at another displacement. The Global
DFG resolver now uses concrete access bases for leaf bodies and falls back to ABI ports for transit calls or when no
normalized access base exists. Focused Global DFG REWRITE passed. The nested route remains static and root-relative;
general points-to/alias alternatives, recursive activation identity, dynamic pointers, and memory lifetimes remain
open, so P4/G07 is still incomplete.

2026-10-20 continuation: `CallsiteNestedStackAddressTranslationComposesPartialByteFragments` combines the exact
two-hop stack query route with partial interprocedural byte composition. The caller stores four bytes at `RSP+0x104`,
a relay forwards the pointer after adding `0x10`, and the leaf writes two bytes at `RDX-0xb`. The resolver carries the
leaf's sparse entry-reaching map through the relay, then overlays it on the caller's exact pre-call bytes. The result
retains caller STORE provenance for destination bytes `[0,1)` and `[3,4)`, writer STORE provenance for `[1,3)`, and
the inner/outer address bindings in call order. A wider five-byte query remains incomplete and includes an explicit
Unknown for the uncovered byte; it does not promote a partial map to an exact scalar. The categorized report records
the observed byte map and its two-hop DFG traversal. This supports only exact, known call routes and checked constant
offsets; a residual-target follow-up retains Unknown beside the known fragment route. Ambiguous aliases, dynamic
pointers, path-dependent stores, and runtime frame identity remain unresolved. P4/G07 and interprocedural memory-state
modeling remain open.

2026-10-20 continuation: `analyze_discriminator` now preserves an exact known STORE route when its call target set
contains that listed callee plus a residual unknown target. Previously, the current-state walk required the entire
memory result and every call-target set to be complete before emitting any STORE evidence, discarding the known route
with the unknown remainder. The resolver now validates the listed target independently, retains its STORE provenance
as MAY evidence, and reports the joined state as incomplete with the residual frontier intact. Class Recovery now
persists those known partial state facts instead of dropping them when `state_alternatives_complete` is false.
`KeepsResidualTargetUnknownBesideKnownStoreRoutes` checks both guarded callsites, the shared writer STORE, MAY and
incomplete certainty, the explicit frontier, snapshot round-trip, and aggregate telemetry. Paired semantic and raw
Global DFG reports show the dotted residual edge beside both exact caller-to-relay-to-writer routes and pass Mermaid
validation. This closes only the known-plus-residual route retention boundary; P4/G07 still needs general byte/bit
epochs, alias-driven updates, activation-qualified stack regions, and broader call-effect/lifetime coverage.

The same memory-state evidence path now carries the resolver's specific open-state cause into discriminator results
and semantic frontiers. Partial-byte coverage, volatile and atomic barriers, may-alias writes, and unknown call or
memory history remain distinguishable instead of being flattened to one stale-state label. Tests and snapshots check
those causes and verify that known partial alternatives remain MAY and incomplete where available. This is diagnostic
and provenance precision; it does not make any of those open memory paths complete.

2026-10-20 continuation: Semantic memory invocation routes now bind each call hop to the typed local CFG context of
its exact caller operation, even when pointer-input resolution produced no `call_argument` relation. The handle exposes
caller-side SSA predicate operands and CFG-edge identity while remaining separate from the Global DFG invocation
guard, callee STORE context, and later access context. A guarded route without a durable callsite context retains its
text and emits an explicit frontier. Schema v37 persists the optional handle, and the shared-callee route report
renders the typed context beside each guard. This closes callsite-context lookup for retained memory routes only; it
does not substitute caller predicates into callee-local facts or implement general memory epochs, alias updates,
lifetimes, activation-qualified stack regions, or opaque-call clobbers.

2026-10-20 continuation: Class Recovery schema v38 now marks stack-frame object views whose functions belong to a
statically proven recursive call-graph component. The service uses iterative Kosaraju passes over known direct calls,
so self recursion and mutual recursion are found without host recursion. Recursive frame coordinates remain useful
for field/layout evidence, but `query_memory_alias` returns MAY with no overlap map whenever exact function-relative
coordinates could otherwise be mistaken for one physical dynamic activation. This also blocks candidate-relative
NoAlias across different offsets, because separate recursive frames may have distinct absolute bases. An explicit
frontier and aggregate OpenTelemetry span/log counters expose the ambiguity; public group views and durable snapshots
retain the marker. `RecursiveStackFramesKeepAliasCertaintyOpen` checks self recursion, a two-function SCC, and an
acyclic control with same-slot and adjacent-slot queries; paired semantic and raw Global DFG reports pass VERIFY and
Mermaid validation. Snapshot migration fixtures now remove the v38 marker before rewriting the root schema, then
re-find the shifted schema position after the property deletion. This closes only static recursion detection for known
direct calls; indirect recursion, runtime activation tokens, cross-thread stack identity, general lifetime effects,
and broader P4/G07 memory modeling remain open.

2026-10-20 continuation: Rule set v23 adds ordinary whole-byte field reads to the current-memory index. When a local
STORE may share the LOAD's address space, Class Recovery issues a bounded `resolve_value_at` query immediately before
the read and retains each exact local STORE/value occurrence, branch guard, source context, certainty, and full
source-value-to-memory bit mapping. Distinct CFG branches remain separate even when they write different computed
values. A byte fact is complete only when the fact-level must result accounts for all modeled paths through exact
mapped alternatives or a proved common constant; its alternatives do not imply that the stored arithmetic itself was
a copy. Snapshot validation now accepts a complete nonconstant byte fact only when every listed alternative covers
the entire memory container with source mappings. Reports spell those mappings inline and clarify that completeness
is path coverage rather than value equality. The aggregate `class_recovery.memory_state_projection` span and log
include ordinary and packed candidates, queries, facts, entry-memory reads, and unresolved routes, all subject to the
existing `maximum_value_flow_queries` budget.

The branch fixture also exposed address PHIs at CFG joins: their inputs can all be the same affine address while a
load's PHI storage name differs from the STORE's normalized base. Global DFG now folds a PHI into a symbolic base and
displacement only when every incoming value independently normalizes to the same pair. Address cycles, differing
alternatives, and opaque arithmetic remain unresolved. `OrdinaryFieldReadRetainsExactComputedStoreSource` checks a
two-way branch with distinct INT_ADD STORE operands, the address PHI normalization, two complete memory alternatives,
full-width mappings, snapshot validation, telemetry/log assertions, and paired semantic/raw DFG reports. Focused
Class Recovery report generation and Mermaid parsing pass. This implements an exact whole-byte source-index subset;
alias-driven strong/weak updates, call clobbers, volatile/atomic epochs, stack activation identity, lifetime effects,
and broader P4/G07 work remain open.

2026-10-20 continuation: Rule set v24 extends current-memory projection across installed call routes. Class Recovery
builds a bounded may-write summary from Global DFG target snapshots and propagates it to callers using a reverse
worklist. Residual, unavailable, out-of-inventory, and summary-budget-exhausted targets remain possible writers.
Eligible field loads query the existing Global DFG memory resolver; full-container source alternatives can name
cross-function STORE/value occurrences only when both nodes belong to the exact staged graph revisions and the writer
and reader have matching known byte order. Each invocation guard is converted into a durable route from access toward
source, then rebound to the call occurrence and typed caller CFG context. A query with an unresolved remainder retains
its known STORE rows at MAY strength and does not claim a complete current-state fact. The direct-call fixture checks
the exact +0x10 dword route, full 32-bit source-to-memory map, call binding/context, snapshot round-trip, and telemetry;
the residual-target companion keeps a known writer beside an explicit unknown frontier. This advances only exact
full-width interprocedural routes; byte/bit fragment composition across calls, interprocedural guard substitution into
callee-local facts, general alias-driven strong/weak updates, activation and lifetime epochs, volatile/atomic effects,
and broader P4/G07 work remain open.

2026-10-20 continuation: `ProjectsOrdinaryFieldStoreAcrossTransitiveCalls` adds a full-width ordinary field route from
a caller LOAD through a forwarding relay to a leaf STORE. It checks both receiver-relative +0x10 substitutions, route
ordering from reader callsite to relay callsite, each typed caller context, MUST/full-coverage certainty, all 32 source
and destination bits, and durable snapshot reload. Paired semantic and raw Global DFG reports show the three local
graphs, call graph, exact source value, and both route hops. The focused test and Mermaid validation pass. This verifies
the transitive route shape for a single exact dword source; fragmented byte/bit composition across calls, path-varying
transitive writes, and the broader P4/G07 memory and lifetime gates remain open.

2026-10-20 continuation: Rule set v25 extends exact current-memory routes when one Global DFG memory component covers
the complete queried LOAD but represents only a byte fragment of a wider STORE operand. Class Recovery maps the
component's address-order byte interval back to the original STORE value-bit interval, preserves byte order, and can
reconstruct a LOAD constant only when the original source value is constant and the component covers the whole query.
It keeps the existing memory and packed-field ranges separate so transparent value-flow traversal can intersect the
selected packed bits with the source fragment without calling the computed extraction a copy. The little-endian fixture
maps qword bits [32,64) to dword container bits [0,32), while the big-endian fixture retains four individual reverse-
significance byte mappings and selects physical bits [27,32). Both fixtures retain the exact direct call route and
generate paired semantic and raw DFG reports; the little-endian fact also round-trips through the snapshot codec.
Single-component fragment projection is covered by the original byte and packed fixtures. Rule set v28 and snapshot
schema v40 now also compose multiple disjoint STORE components into one current-memory alternative, including caller
and nested-callee writes; the paired `InterproceduralMemoryFragmentsComposeOneRead` reports show the raw three-byte-
component result and the semantic two-source composition with exact mappings and routes. This closes that specific
multi-component projection gap, while alias-driven strong/weak updates, call clobbers, and full memory epoch/lifetime
solving remain open.

2026-10-20 continuation: Rule set v26 links a caller guard operand to a field only when its field owner contains a caller object root whose exact Global DFG storage equals the resolver's caller memory base for that invocation hop. The route retains the caller CFG context and predicate in the caller's function scope; it does not rewrite the callee's local context or equate caller/callee SSA values. Exact full-width argument relation rows are retained only when their callee storage is the routed memory base, and are optional corroboration because transit-only Low P-code may preserve an exact memory-base substitution without materializing a separate `call_argument` relation. Schema v39 persists the guard route, predicate operand, field, object root, and optional ABI proof; stable model identity, structural decoder checks, aggregate OTel counters, route-table reporting, and a guarded shared-callee fixture cover the new contract. The fixture also carries an unrelated scalar STORE so its argument cannot be mistaken for the routed object base. This closes only the scoped caller-guard-to-object proof on exact current-memory routes; it does not close G07 byte/bit epoch solving, alias-driven strong/weak updates, opaque/volatile/atomic clobbers, or full guard transfer into arbitrary callee-local facts.

2026-10-20 continuation: Rule set v27 prevents caller-contextual guarded-load comparisons from overwriting a shared callee's unconditional local field row. `ImportsDistinctCallerGuardsIntoOneSharedCalleeView` builds two exact callers guarded by `type == 1` and `type == 2`, then queries the same callee field through both call routes. It requires the source field to retain its local `true` guard, the two caller-relative projected views and object groups to remain separate, and each call context to retain only its caller's predicate. Paired raw Global DFG and semantic-model reports make the alternatives visible; Mermaid validation, aggregate span counters, and a bounded lifecycle log cover the output. Rule set v26 remains readable with its original identity domain; v27 uses a new model-identity domain without changing snapshot schema v39. This closes the shared-callee guard-overwrite bug only; full guard substitution, general memory epochs, alias-driven strong/weak updates, activation/lifetime state, and opaque-call clobbers remain open, so P4/G07 is incomplete.

2026-10-20 continuation: Rule set v28 replaces the singular source operation/value on a memory-state path with a deduplicated ordered collection of source fragments. One path can now combine non-overlapping fragments from multiple STOREs while preserving per-source operation/value provenance, source and memory bit ranges, contexts, and invocation routes. Projection rejects holes, conflicting overlaps, incomplete source endpoints, or inconsistent call routes; constants are combined only from complete exact constant mappings. The fixture sends an object pointer through a relay into a nested leaf: the relay writes a dword, the leaf overwrites its middle two bytes, and the caller reads the full dword. Global DFG reports the three byte components; the semantic report shows one MUST alternative with two STORE source rows and value `0x55aabb88`. Schema v40 persists the source collection and reads prior schemas, and the paired snapshot test round-trips the exact routes and mappings. This closes multi-STORE fragment composition for proven exact ranges; broad alias-driven updates, call clobbers, activation-aware stack-memory solving, and complete memory epochs remain open, so P4/G07 is not complete.

2026-10-20 continuation: A caller may itself seed part of the queried range before entering a relay whose local STORE covers only one byte and whose nested leaf covers two more. Global DFG's sparse current-memory map is accompanied by a caller-entry `Unknown` describing the bytes outside the map; the nested composer now recognizes and removes only that matching boundary marker before merging the known fragments. It still preserves independent Unknown alternatives for residual targets, call clobbers, and other unresolved effects, and emits a new incomplete remainder if the final range remains uncovered. The three-function fixture covers bytes `[0,8)`, `[8,24)`, and `[24,32)` from leaf, relay, and caller respectively, reconstructs `0x11aabb88`, keeps both call hops, and round-trips provenance in schema v40. Paired [semantic](../../services/class-recovery/tests/reports/semantic_model/InterproceduralCallerRelayLeafFragmentsComposeOneRead.md) and [raw Global DFG](../../services/class-recovery/tests/reports/global_dfg/control_flow/InterproceduralCallerRelayLeafFragmentsComposeOneRead.md) reports expose the route. This closes only the paired-entry-remainder composition boundary; general symbolic aliasing, path-sensitive epochs, strong/weak updates, lifetime, opaque effects, and the P4/G07 gate remain open.

2026-10-20 continuation: A caller-seeded dword now composes with either of two mutually exclusive one-byte STOREs in a callee CFG. The call-output resolver retains the distinct branch guards, pairs each path-aware uncovered-entry marker only with a sparse fragment map under the same normalized guard, and does not flatten the two branch values into one path. The fixture proves two complete alternatives (`0x11223388` and `0x11993344`), exact non-overlapping source-to-memory bit ranges, the caller seed plus one reaching callee STORE per alternative, the direct invocation route, and aggregate resolver-span outcome/counts. The paired semantic report adds a byte-source Mermaid graph, while the raw report contains both local CFGs and selected forward/backward traversals. The report renderer also summarizes a complete multi-value fact as alternatives instead of incorrectly promoting its first branch to a unique `must value`. This closes the interprocedural branch-local partial-write boundary only; memory-aware traversal edges across call boundaries, general alias-driven updates, path-sensitive epochs, lifetime, opaque effects, and the broader P4/G07 gate remain open.

2026-10-21 continuation: Memory-state route binding now attaches the exact local caller-CFG context before accepting a body-proven no-write hop. This preserves the branch alternatives surrounding a call even when no callee memory-base substitution is needed; missing nontrivial typed contexts remain explicit incomplete frontiers. `ConstructorStateSurvivesNoWriteCallAndWidensForUnknownTarget` checks two distinct guarded callsites, each with its own caller context and typed predicates, and its semantic/raw reports expose those context handles. This fixes the no-write route's context-loss shortcut only; general typed guard substitution, symbolic alias-driven updates, path-sensitive epochs, activation/lifetime, and full G07 solving remain open.

2026-10-21 continuation: `InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState` adds machine-backed coverage for a caller that seeds `p+0x20` with 10, calls a direct writer with a separate unresolved pointer `q`, then reads through `p`. Global DFG retains the caller seed beside an unresolved call-memory remainder; Class Recovery records the old value and STORE provenance only as a MAY alternative, keeps the field state incomplete, and publishes an alias/memory-history frontier. The test also checks the aggregate memory-projection span and paired categorized reports. No general alias identity is inferred between `p` and `q`, and the callee's literal 42 is not attached to `p` without an address proof. This closes the tested unknown-pointer call boundary only; symbolic may-alias transfer, byte/bit strong and weak update completeness, loop epochs, stack activations, and opaque side-effect summaries remain open, so P4/G07 is incomplete.

2026-10-21 continuation: `LoopCarriedCalleeWriteKeepsZeroAndRepeatedUpdatesOpen` adds a counted loop where a caller seeds `record+0x10`, conditionally invokes one direct increment helper for each iteration, and reloads the field after exit. The test verifies that the zero-iteration value is retained only as a MAY source, the repeated history is incomplete, the writer remains a machine-backed field observation, and aggregate memory-projection telemetry records the unresolved state. The semantic report shows that the current route cannot prove a complete caller-to-callee memory binding under the loop context; the raw report includes the actual back edge and callee STORE. This is regression coverage for conservative loop handling, not a loop summary implementation: path-sensitive memory epochs, exact repeated-store composition, and complete call binding across loop contexts remain open under P4/G07.

2026-10-21 continuation: `query_memory_alias` now distinguishes a TLS template coordinate from a concrete per-thread instance. Two distinct overlapping TLS observations downgrade to `may_alias` with no guaranteed bit-overlap mapping when the query has no thread binding; provably disjoint template offsets remain disjoint, and exact process-global overlap remains must. `SeparatesStaticTlsAndStackStorageOrigins` checks this TLS/global contrast. This closes one TLS alias-certainty hole only; same-thread proof contexts, general TLS epochs, stack activation identity, symbolic alias updates, and the broader P4/G07 gate remain open.

2026-10-21 continuation: A caller-seeded field followed by a direct volatile or atomic callee STORE now has machine-backed route coverage. The caller LOAD remains unresolved, the stored constant is never promoted to a must-current value, the exact caller CALL remains in result provenance, and telemetry/frontiers retain the specific `volatile_memory_access` or `atomic_memory_access` reason. The resolver previously replaced those callee-specific reasons with `unknown_call_or_memory_history`; it now preserves those two memory-model barriers while keeping the generic reason for residual or otherwise unexplained call effects. The paired [semantic-model](../../services/class-recovery/tests/reports/semantic_model/InterproceduralVolatileAndAtomicMemoryBarriers.md) and [raw Global DFG](../../services/class-recovery/tests/reports/global_dfg/memory/InterproceduralVolatileAndAtomicMemoryBarriers.md) reports show both routes. This closes specific reason propagation and regression coverage only; it does not model volatile environment changes, atomic ordering, general call clobbers, alias-driven strong/weak updates, or full P4/G07 epochs.

2026-10-21 continuation: `GlobalDfgQueryAnalysisMemoryOverlay` now carries a bounded set of exact direct-call targets proven not to write memory for one query epoch. A matching absent-body CALL is skipped only by memory-state queries; indirect/unlisted targets remain open, and an installed callee body takes precedence over the overlay fact. Global DFG slice completeness now consults the exact point query before retaining the graph's coarse `has_unknown_effect` marker, while volatile and atomic LOADs remain explicit barriers. `ExactExternalNoWriteContractPreservesMemoryHistory` covers default Unknown behavior, exact MUST preservation of a prior `0x42` STORE and its backward traversal, malformed target rejection, installed-body precedence, graph immutability, and OTel overlay attributes; its categorized report shows the route. This adds a Global DFG query capability for later PSM/provider integration; it does not yet define or persist a PSM external-memory contract, general write-range summaries, or close alias-driven epoch/clobber analysis. P4/G07 remains incomplete.

2026-10-21 continuation: Program Semantic Model now accepts `ClassRecoveryBuildPolicy::external_memory_no_write_contracts` as versioned provider input, validates unique bounded contract IDs and target addresses, composes the exact direct targets into a private Global DFG query environment, persists the canonical contract set in schema v45, and includes nonempty contracts in the semantic model identity. The same facts are exported by `create_memory_region_overlay` for downstream Global DFG queries. `ExternalMemoryNoWriteContractPreservesAndExportsCurrentState` verifies an uncontracted direct call stays unresolved, the contracted field LOAD resolves to the earlier exact STORE as one complete MUST fact, schema-v45 round-trip and schema-v44 migration, overlay query behavior, and OTel span/log counters. Paired reports are available at [semantic model](../../services/class-recovery/tests/reports/semantic_model/ExternalMemoryNoWriteContractPreservesCurrentState.md) and [raw Global DFG](../../services/class-recovery/tests/reports/global_dfg/memory/ExternalMemoryNoWriteContractPreservesCurrentState.md). This closes the narrow provider-contract handoff only. It does not implement read-only ranges, write-range summaries, general alias-aware updates, external register/return/exception/lifetime effects, or complete P4/G07 memory epochs; P4/G07 remains incomplete.

2026-10-22 continuation: The temporary per-function association between Global DFG memory-access IDs and initial semantic field rows is now a sorted flat pair vector with binary-search lookup. This removes one ordered-tree node allocation per observed field; a deterministic field-row tie break preserves the prior map's first-insertion result if malformed duplicate access IDs occur, and duplicates now produce an explicit incomplete frontier plus span/log diagnostics. `ClassRecoveryResidencyTest.FieldAccessIndexUsesCompactRowsAndPreservesObservations` confirms all three exact-address field observations remain present and checks row-count, capacity, and duplicate metrics. Focused VERIFY and full Class Recovery VERIFY pass with Mermaid validation. This is a bounded temporary-index compaction only; it does not close the retained semantic-model/query-index scaling or Global DFG body residency gates, so P2/P10 and the overall PSM goal remain incomplete.

2026-10-22 continuation: `FunctionWork` now keeps function-local unique-space alpha-renaming entries in a sorted flat vector rather than an ordered map. A transient per-function map still assigns first-use ordinals during the ordered Low P-code scan, then is discarded before the projection joins whole-program state. Durable operation/value identity generation performs exact binary-search lookup; guard normalization scans the compact deterministic rows. Aggregate graph-handoff telemetry reports row count and vector capacity, and projection-release telemetry includes the vector's rows and bytes. The module-relocation test compares the measured count with actual distinct P-code ranges and continues to require identical function/operation/value/PHI/CFG-edge identities across load bases. Focused and complete Class Recovery VERIFY pass. This reduces one per-function retained tree index only and leaves other `FunctionWork` lookup maps, full graph fact vectors, immutable Global DFG body routes, and P10 spill/persistence work open; P2/P10 remain incomplete.

2026-10-22 continuation: The per-function `work_by_anchor` tree, which duplicated each function anchor string and retained one map node per staged graph, has been removed. `FunctionWork` is already immutable and sorted by `(function_anchor, content_id)`, so `find_work_by_anchor` now uses exact binary search over that projection. Equal anchors keep the same first content-sorted owner selected by the former `map::emplace`; revision checks still occur for revision-qualified values and node references. The graph-handoff span/log records `sorted_function_work_binary_search`, and the module relocation test asserts the strategy while retaining full identity equality checks. The focused test and complete Class Recovery VERIFY pass, including interprocedural integration reports. This removes one duplicate whole-program lookup directory only; body facts, other temporary maps/sets, P2 scaling and P10 spill/persistence remain open.

2026-10-22 continuation: Removed the unused `value_occurrence_by_key` ordered map, which was populated once per SSA value and had no read sites. The dense per-function occurrence descriptor remains canonical. A follow-up removed the temporary whole-program `all_value_occurrences` vector as well: exact-value and semantic-domain grouping now iterates the sorted function work rows and each dense local-value range directly, preserving the former function/value ordering without allocating a duplicate 32-bit index per SSA value. The `class_recovery.group_value_occurrences` span and aggregate log report occurrence rows, avoided row-payload bytes, group counts, and the strategy. `ClassRecoveryStress.UsesCompactGraphHandoffWithZeroBodyCacheBudget` checks this telemetry alongside retained field evidence; focused and complete Class Recovery VERIFY remain required. This lowers one transient peak-memory component only; model-owned occurrence rows, union-find arrays, final semantic facts, broader P2 bounded residency, and P10 spill/persistence remain open.

2026-10-22 continuation: The pointer-formal discovery pass and the address/quantity classification pass now borrow `DenseGraphRecordPointerIndex` views over each immutable function graph's operation/value vectors instead of constructing transient `unordered_map<GlobalDfgId, pointer>` tables. Lookup remains O(1) and verifies `row.id == requested_id` so sparse/malformed IDs are not aliased to a neighboring row, even for functions beyond the durable occurrence budget. `class_recovery.group_value_occurrences` reports exact value/operation map rows avoided across the scans, and `ClassRecoveryStress.UsesCompactGraphHandoffWithZeroBodyCacheBudget` checks these row counts against both fixture passes while retaining field evidence. The complete Class Recovery VERIFY and Mermaid validation remain required. This removes temporary hash-table rows from two prepasses only; static-dispatch maps, other indexes, whole-build graph projections/facts, bounded active-state enforcement, and P10 spill/reload remain open.

2026-10-22 continuation: The same checked borrowed lookup replaced per-function operation/value pointer maps in local memory-address projection, packed-flow projection, local operation-relation construction, caller-binding analysis, and return-only pointer-adjustment analysis. The main build span and aggregate log now report value/operation rows avoided across all seven converted passes; the value-grouping span closes immediately after its own two-pass contribution rather than timing the remaining build. The zero-cache handoff stress test checks both the first-stage counters and exact whole-build row totals while preserving the `+0x20` field observation. Focused and full Class Recovery VERIFY plus Mermaid validation remain required. Query-local static-dispatch and recursive callee tables, maps with algorithm state or composite keys, retained full graph projections, bounded active-state storage and P10 persistence remain open.

2026-10-22 continuation: Detached operation/value/call/CFG graph projections are now destroyed immediately after the last graph-backed evidence consumer and observed-layout derivation, before guard-text normalization. The compact per-function unique-space alpha maps remain in `FunctionWork` through normalization, then the work rows are destroyed before secondary query-index construction. Three explicit spans (`release_consumed_graph_projections`, `normalize_guard_text`, `release_consumed_function_work`) expose row counts and verify this lifetime order; `ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` checks span order, exact operation/value counts, zero surviving graph projections, retained alpha-map owners during normalization, zero remaining work after normalization, and preserved field/statistics output. The existing local map/pointer allocations inside `FunctionWork` are not all included in vector-capacity estimates, and whole-build residency/P2/P10 remain incomplete.

2026-10-22 continuation: Static-dispatch expression evaluation no longer builds value, operation, or memory-access pointer hash maps for each target expression, nor value/operation maps for each recursively leased return graph. It now uses `DenseGraphRecordPointerIndex` checked one-based lookup views and carries saturating avoided-row counters through recursive evaluation. The build span, completion log, and `ClassRecoveryStaticDispatchIntegration.DiscoversAndRetractsRelocationBackedVirtualTargets` cover all three row types on image-backed CALLINDs. Memoization, active-cycle state, entry substitutions, and target maps remain because they are recursive or multi-key analysis state. Other independent pointer directories (including the use-observation memory-access lookup) remain candidates for their own last-use and lookup-semantics audit.

2026-10-22 continuation: Use-observation extraction now resolves each LOAD/STORE's memory-access ID through `DenseGraphRecordPointerIndex` instead of a temporary per-function pointer map. The checked one-based lookup is valid because Global DFG assigns access IDs in vector append order; use-observation span, build span, and completion log report the exact rows avoided. The zero-body-cache handoff regression asserts the one-access fixture's exact count and retained role evidence. The call-boundary-by-operation directory is deliberately retained because it is a sparse operation-to-boundary relation rather than an ID-aligned memory-access vector. This converts the last currently identified graph-row pointer map in Class Recovery; other local value/operation maps that carry semantic join state, retained model storage, bounded active-state enforcement and P10 spill/reload remain open.

2026-10-22 continuation: A source audit confirmed operation IDs are assigned in append order and call-boundary rows are created by filtering the same operation vector without reordering. Use-observation extraction now performs a monotonic streaming join over those vectors, removing the sparse `call_boundary_by_operation` pointer hash map without changing tail-call target attribution. `ClassRecoveryUseObservationIntegration.StreamsMultipleOrderedTailCallBoundaries` verifies two external tail targets each keep both call-target and branch-target roles, and exact joined-row counters are asserted on the stage span, build span, and completion log. Retained semantic join maps, output facts, whole-build P2 residency, and P10 spill/reload remain open.

2026-10-22 continuation: Guard normalization now uses the frozen sorted `FunctionWork` position directly instead of allocating a whole-program `vector<const FunctionWork*>` lookup directory. This is safe because model functions and their work rows share the same dense function index; the lookup validates that index before using the corresponding alpha map. The guard-normalization span and aggregate build span/log report the exact pointer-directory entries avoided and the checked positional strategy. `ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` asserts the strategy and exact count while preserving normalized facts and the zero-graph-projection lifetime boundary. This removes one additional O(function count) pointer allocation; the model's semantic facts, retained indexes, bounded whole-build P2 residency, and P10 persistence remain open.

2026-10-22 continuation: The memory-state may-write fixed-point pass now keeps only reverse caller adjacency instead of retaining both `vector<set<callee>>` and `vector<vector<caller>>`. A dense last-caller stamp table suppresses repeated callsite candidates immediately; unique edges are appended in ascending caller order, preserving the previous reverse-row ordering and uniqueness without a second sort. The span and completion log report candidate rows, unique edge rows, duplicate target candidates, avoided forward membership rows, and marker-table capacity. `RetainsGuardedCalleeStoreInvocationRoute` checks the exact two edges in its caller/relay/leaf chain and marker telemetry. `KeepsSiblingCallRoutesToSharedStoreDistinct` forces two caller-to-relay candidates, requires a positive duplicate count, and checks the exact unique-edge count and stage-log telemetry while retaining its full invocation-route and snapshot assertions. This removes the corpus-sized forward set objects and one tree node per unique edge in favor of a temporary dense marker; model-owned facts, other stage maps, global work corpus limits, reload paths, and P10 spill/persistence remain open.

2026-10-22 continuation: The memory-state call-effect pass now reuses the call-lifetime pass's existing address-to-function directory instead of constructing a second map with one string key and tree node per unique function entry. The shared directory retains all collision rows in ascending function-index order; memory-effect resolution selects its first row, exactly matching the old first-inserted `try_emplace` behavior, while lifetime analysis continues to reject ambiguous entries. It is released after its final memory-state lookup and before field-query facts grow. `KeepsSiblingCallRoutesToSharedStoreDistinct` verifies the three-entry directory reuse strategy and release marker through both the memory-state span and structured stage log. This removes a duplicate whole-program directory at the memory-state peak; other retained indexes, model facts, global residency limits, and P10 spill/persistence remain open.

2026-10-22 continuation: Memory invocation-route callsite translation now uses one stable-sorted flat vector of borrowed Global DFG call IDs and durable operation-occurrence indexes instead of a `map<string, occurrence>` with a separately allocated node and copied string key for every call. Stable sort plus adjacent unique preserves the first staged callsite row selected by `try_emplace`; binary search keeps lookup logarithmic. The vector is released after route translation and before later semantic projections. The sibling-route integration test checks exact index rows, strategy, release telemetry, and structured-log parity; `ComposesNestedCalleeStoreFragmentsAcrossRoute` exercises the resolver-produced path and asserts both nested callsite hits, zero misses, exact durable route endpoints, and matching log counts. This only compacts the temporary callsite directory; retained semantic evidence, whole-build residency, and P10 persistence remain open.

2026-10-22 continuation: Original STORE contexts are indexed in one flat sequence of `(operation occurrence, context ID)` pairs instead of `map<operation, vector<context>>`. Sorting by both durable integer IDs reproduces the former map's operation ordering and each per-STORE ascending, unique context list; binary range lookup preserves both discriminator-evidence alternatives and generic current-memory source contexts. The index is released after its two consumers. `ComposesNestedCalleeStoreFragmentsAcrossRoute` compares source-fragment context IDs against an independently rebuilt field-row oracle and checks exact candidate/pair/map-node counts, lookup outcomes, release telemetry, and completion-log parity. Other retained semantic evidence, whole-build residency limits, and P10 persistence remain open.

2026-10-22 continuation: Field projection's exact-bit and address-expression incoming maps now use sorted flat `(destination occurrence, relation-row index)` vectors. The original relation index is an explicit tie-break, so each destination range visits every matching fact in precisely the old append order; exact relations still run before address relations, and no relation is deduplicated. The projection span and one lifecycle log report candidate rows, distinct destination ranges/map nodes avoided, lookup hits/misses and visited rows, pre-release vector capacity, and release/order status. `ClassRecoveryRegularTypeGraph.CompactIncomingIndexesPreserveCopyAndAdjustorTraversal` follows an RCX receiver backward through an exact COPY and a contextual `+0x08` adjustment, checks the projected callee field at caller offset `+0x10`, rejects fabricated object identity, and validates both range lookups and telemetry. This removes temporary per-destination maps and nested pointer vectors only; retained semantic evidence, whole-build residency limits, and P10 persistence remain open.

2026-10-22 continuation: The field-projection pointer-width directory now stores sorted `(formal occurrence, type-evidence row)` handles rather than one ordered-map node per pointer formal. Sorting the evidence-row ordinal second and retaining the first formal row reproduces `try_emplace` semantics even when several nonzero pointer widths are present. Binary lookup still qualifies caller bindings and exact-copy predecessors against that selected width; the value-owned evidence table remains stable throughout projection. The compact index is released alongside the receiver ranges after the worklist's final consumer. Span/log telemetry and `ClassRecoveryRegularTypeGraph.CompactIncomingIndexesPreserveCopyAndAdjustorTraversal` cover candidate/unique/duplicate counts, hit/miss parity, the matched receiver width, capacity, and release. This removes one build-only formal lookup directory; persistent model evidence, broader whole-build P2 bounds, and P10 persistence remain open.

2026-10-22 continuation: The interprocedural field-projection seed and binding maps now use two sorted `(formal occurrence, field or relation row)` vectors. Formal and row ordering preserves map-key iteration and every former per-formal insertion sequence, so exact worklist scheduling and budget frontiers remain stable; duplicates are retained, with the existing scheduled-pair set continuing to suppress repeated work. The eligible-field index is released after initial queue seeding, while binding ranges remain until transitive scheduling ends. The exact-copy/constant-adjustor Low P-code regression checks the expected `+0x10` projected field, row/group and lookup counters, both separate release boundaries, and structured-log parity. This removes two temporary map-of-vector directories only; retained evidence, broader P2 bounds, and P10 persistence remain open.

2026-10-22 continuation: Class Recovery's detached CFG block projection no longer copies each block's predecessor/successor edge-ID vectors. The builder already retains the canonical `cfg_edges` rows and constructs both directions of lifetime-pass adjacency from them, so the block-local arrays duplicated the same edge memberships without serving another consumer. The graph handoff span and lifecycle log report omitted incoming/outgoing link counts and source vector-capacity bytes avoided; `ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` uses a guarded branch to verify exact skipped rows, all CFG edge identities, the guarded +0x10 payload field, and the later release of the remaining block vectors. This removes only the nested adjacency buffers from detached graph copies; block instruction/operation memberships, the full staged operation/value projections, final model memory, broader P2 residency, and P10 spill/persistence remain open.

2026-10-22 continuation: The same detached CFG projection now keeps only each block's first instruction address and (if different) the function-entry address when it belongs to that block. Consumer audit found these are sufficient for block-head durable identities, phi-join identities, direct branch-target validation, and lifetime reachability; operation order and loop-header status remain intact. All other block instruction addresses were copied into Class Recovery's private projection but had no later consumer. Handoff span/log counters report original, retained, and omitted address rows plus the omitted address-row payload estimate. `ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` independently derives those counts from a guarded multi-block Low P-code fixture and still checks every CFG edge identity and the guarded +0x10 observation. The block predecessor/successor omission described above remains in effect; full graph projections, model-owned facts, broader P2 bounds, and P10 persistence remain open.

2026-10-22 continuation: Detached block operation membership is now compacted only after a bounded structural verification proves dense canonical operation IDs, matching parent blocks, exact ordered per-block subsequences, and valid call-boundary operation/block pairs. Verified projections keep a block's final operation for CFG-frontier provenance, while lifetime dataflow derives sparse call-boundary transfer bits and each operation's epoch from canonical operation order. Failed verification retains the original full block lists and is separately counted. `ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` places an opaque call between two guarded reads of the same receiver field and checks both lifetime epochs, preserved CFG identities, exact omitted operation rows/bytes, and span/log parity. This removes duplicate per-block operation-ID payload on canonical graphs only; block records remain staged until lifetime analysis and full operation/value/memory/edge projections, broader P2 bounds, and P10 persistence remain open.

2026-10-22 continuation: After `FunctionWork` is sorted and function manifests are materialized, the anchor preimage, function-content digest, and optional module identity no longer need a build-side copy. Manifest construction now moves those string payloads into the durable function rows; the function anchor remains in staging because later provenance and call-context passes use it. `ClassRecoveryIdentityTest.MovesIdentityPayloadIntoFunctionManifestWithoutDuplicateStringStorage` verifies the unmapped case retains exactly the anchor preimage and content digest and checks exact moved-character counts against span and log telemetry. This removes duplicate string ownership at manifest construction only; the frequently used function-anchor copy and all larger graph/model payloads remain in the P2 residency audit, and P10 persistence remains open.

2026-10-22 continuation: The sorted per-function access-ID-to-field-row directory now ends its lifetime immediately after the contextual discriminator pass, which is its last consumer. It is swapped out before current-memory projection while durable field rows and group postings remain available to later stages. `FieldAccessIndexUsesCompactRowsAndPreservesObservations` verifies the three fixture associations survive into the final model, checks that the exact same three compact rows and their capacity estimate are released before the memory-state span, and validates zero remaining rows plus lifecycle-log parity. The release estimate covers only the vector's pair-buffer capacity; model-owned fields and group indexes remain, as do wider P2 residency bounds and P10 spill/persistence.

2026-10-22 continuation: The stable per-function anchor is no longer duplicated in both `FunctionWork` and the durable function manifest during later evidence passes. The work row remains the sole owner while operation, value, and CFG-edge identities consume the anchor; ownership then moves into the matching function-manifest row, and later context/provenance construction reads that row by its stable sorted position. Rows omitted from the manifest by the occurrence budget retain their staged anchor for fallback handling. `MovesIdentityPayloadIntoFunctionManifestWithoutDuplicateStringStorage` now includes the stable anchor in exact move-count/character-byte checks, and the existing full Class Recovery VERIFY validates unchanged model identities, snapshots, fields, and reports. This closes duplicate anchor ownership only after identity indexing; remaining staging payloads, model facts, broader P2 bounds, and P10 persistence remain open.

2026-10-22 continuation: The sparse ABI-preserved stack-pointer call-effect predecessor map now ends at its last address-expression consumer, pointer-adjustment candidate discovery. Address, memory, call-binding, and pointer-adjustment stages first materialize their semantic facts; then each per-function map is swapped out before later relation and memory-state projections. The release span/log expose nonempty function count, exact rows, a bounded bucket-pointer-plus-key/value-payload estimate (excluding hash-node and allocator overhead), last-consumer stage, and a zero-row remainder. `ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate` retains its exact 64-bit MAY relation while asserting the map's release timing and telemetry parity. This removes only a build-temporary lookup map; final semantic relations, full P2 staging memory, and P10 spill/persistence remain open.

2026-10-22 continuation: Address-expression membership is now one set per dense sorted function slot rather than a tree map keyed by function index. Each discovery pass writes into that set directly, so the previous handoff copy of every set and its one-per-function map-node allocation are gone. The directory's two final consumers (operation type evidence and computed-dependency transformation selection) finish before the local operation/PHI relation scan closes; the complete vector is then swapped out before indirect-target discovery and memory-state expansion. The release span/log record exact function and address-value rows, avoided map rows, zero remainder, and a scoped outer-vector/ID-payload estimate that excludes set-node links and allocator metadata. `ClassRecoveryStress.RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate` asserts the address-calculation dependency and pointer role survive directory release. Full P2 staging memory and P10 spill/persistence remain open.

2026-10-22 continuation: The pointer-formal prepass call-input cache now remains live only through the final ABI argument-binding lookup. The binding loop borrows cached `GlobalDfgResolutionResult` rows instead of copying their guarded alternatives and provenance payload, then swaps the cache out before callback binding and memory-state projection. `class_recovery.release_consumed_pointer_call_input_cache` reports entries, alternatives, cache hits, zero remaining entries, and a capacity estimate explicitly excluding nested alternative payloads and allocator/node overhead. The adjustor-call integration regression verifies the projected caller field route remains intact, observes a real cache hit and nonempty alternatives, and checks span/log lifecycle telemetry. Other prepass directories and broader P2 residency bounds remain under audit; P10 spill/persistence is still open.

2026-10-22 continuation: The direct-call pointer-register-formal directory is now swapped out after its last use populates the pointer call-input cache. Interprocedural address roots are transferred into each owning function's active address worklist and their map/vector storage is erased immediately, instead of surviving the full function scan. Aggregate release spans/logs count formal rows, root rows, transferred roots, scoped capacity estimates, and zero remaining/unclaimed rows. `ClassRecoveryAddressExpressionIntegration.ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute` checks both release points and proves every root in the fixture transfers before the later address-value-directory release. These are staging-directory lifetime reductions only; semantic facts, final group/index storage, broader P2 bounds, and P10 spill/persistence remain open.

2026-10-22 continuation: Exact-value and semantic-domain grouping now releases both occurrence-sized union-find parent arrays immediately after ordered member partitions are formed. Durable groups take ownership of the existing ordered member vectors by move, preserving group IDs, member order, occurrence back-references, and exact-versus-computed semantics without duplicating the row buffers. The temporary exact/domain maps and domain-rule map are then released after group rows and rule strings have been materialized. `ClassRecoveryValueIntegration.DiscoversExactAndComputedRelationsWithoutASelectedRoot` checks exact COPY membership, quantity-domain membership, distinct identities for computed results, release ordering, transferred rows/capacities, structured-log parity, and zero remaining staging rows. Reported byte estimates are scoped to vector/map-value and string payloads and exclude tree-node allocator overhead. This lowers the grouping peak only; durable semantic groups and broader P2 residency bounds remain, and P10 spill/persistence is still open.

2026-10-22 continuation: The machine-data read interning map now ends after static-dispatch feedback has attached durable read-row IDs to target facts. Its tuple key (operation occurrence, address, width) and row-index payload are no longer retained through virtual-table metadata probing; `class_recovery.release_consumed_machine_read_fact_index` reports the number of interned reads, a scoped map-value/address-space-string payload estimate, its last consumer, and a zero-entry remainder. `ClassRecoveryDispatchIntegration.VtableDiscoveryUnlocksMoreDiscovery` checks the count against the durable model read rows, verifies release precedes metadata probing, and checks structured-log parity while preserving the image-relocation and feedback-discovered target assertions. Map tree-node allocator overhead is excluded; durable machine-read facts and per-target row IDs remain. Broader P2 residency bounds and P10 spill/persistence remain open.

2026-10-22 continuation: Lifetime analysis now releases its DFS visited/finish-order scratch immediately after recursive call-graph components have been labeled, then releases both direct-call adjacency vectors and the drained propagation deque as soon as the transitive may-end effect fixed point is complete. The durable recursion flags and per-function may-end summary remain for object-view classification and local CFG epoch assignment; operation epochs and ambiguity rows are still emitted unchanged. `ClassRecoveryLifetimeIntegration.RecursiveStackFramesKeepAliasCertaintyOpen` asserts four SCC traversal rows, four function slots, all three forward/reverse recursive call edges, both zero-residual boundaries, their order before lifetime epoch rows, and lifecycle-log coverage while preserving recursive MAY-alias results and acyclic exact alias behavior. Scoped vector-buffer estimates exclude allocator metadata and deque blocks. Wider build residency bounds and P10 spill/persistence remain open.

2026-10-22 continuation: After address-root object groups and exact table-backed subobject links are materialized, Class Recovery now releases the temporary static/resolved SameObject deduplication sets, pending SubobjectAt deduplication keys, and moved-from subobject-fact vector before type-evidence construction. Durable relation rows and symmetric related-object-group membership remain unchanged. `class_recovery.release_consumed_object_relation_staging` reports each container's entry count, a scoped set-key/vector-buffer estimate, its final consumer, and zero remaining rows; tree-node allocator metadata and nested fact payloads moved into the model are excluded. `ClassRecoveryDispatchIntegration.TracksVbptrTableSelectionAcrossConstructionPhases` verifies the exact +0x40 MUST relation survives while the pending key/fact rows are released. This shortens the relation-discovery peak only; other object-root indexes, final model relations, broader P2 residency bounds, and P10 spill/persistence remain open.

2026-10-22 continuation: After normalized memory-access projection has finished consuming address support for SameObject materialization and emitted lifetime-history/recursive-activation frontiers, the build now releases `resolved_runtime_address_supports_by_root`, `lifetime_history_ambiguous_operations`, and the three frontier-deduplication sets before compact field-index sorting. The new `class_recovery.release_consumed_object_view_staging` span/log reports support roots and occurrences, ambiguity/frontier keys, recursive activation groups, a scoped map-value/vector/set-key payload estimate, and a zero-row remainder. `ClassRecoveryDispatchIntegration.JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder` checks nonzero ambiguity input and emitted frontier counts plus durable frontier evidence and release order. `ClassRecoveryDispatchIntegration.ResolvesCanonicalPositiveVbtableRoutesInReverseOrder` proves nonzero address-support rows were released while retaining the MUST SameObject relation and both vbtable LOAD supports. Allocator/node overhead is excluded, and relation/frontier rows remain model-owned; other build staging, broader P2 residency bounds, and P10 spill/persistence remain open.

2026-10-22 continuation: The final address-to-object-group lookup maps now share the object-view staging release boundary: `absolute_storage_groups_by_root`, `absolute_storage_groups_by_lifetime`, and `resolved_runtime_address_groups` have no consumers after normalized memory-access projection has materialized durable object-group roots/origins and SameObject relations. They are swapped out before compact field-index sorting; `object_groups_by_root` remains live because later relation and dispatch projections still consume it. The lifecycle span/log reports each map's populated entry count and includes its map-value and address-space-name text payload in the scoped estimate, with zero residual rows. `SeparatesStaticTlsAndStackStorageOrigins` covers populated process-wide RAM/TLS keys, `ReleasesAbsoluteStorageLifetimeIndexAfterProjection` covers an unknown-call epoch key and preserves its absolute-storage owner, and `ResolvesCanonicalPositiveVbtableRoutesInReverseOrder` covers runtime-address keys while retaining exact SameObject evidence. Tree-node allocator overhead is excluded. This shortens only build staging; final object groups/relations, broader P2 bounds, and P10 spill/persistence remain open.

2026-10-22 continuation: The first-root epoch directory, `first_root_lifetime_epoch`, is now released at the same memory-projection boundary. Its only reader records the first lifetime epoch for each function/root pair so later accesses in the same projection can materialize a lifetime-change frontier; no later stage needs the lookup. Its entry count contributes to the scoped map-value estimate and zero-residual metric. `ClassRecoveryDispatchIntegration.JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder` confirms the map is populated for a receiver read on both sides of a CFG-joined unknown call, the span/log counts agree, and the durable ambiguity frontier survives. This releases one additional build-only directory without changing the frontier, object view, or later call projection; wider residency and P10 persistence remain open.

2026-10-22 continuation: Once `bind_memory_state_invocation_routes` has copied typed callsite-context IDs into durable invocation-route rows, the temporary `callsite_contexts` map is now released before use-observation indexing. The span/log report the entry count, scoped map-value-record payload estimate, last consumer, and zero remainder; `SemanticContext` rows and each route's context handle remain durable. `ClassRecoveryMemoryStateIntegration.ComposesNestedCalleeStoreFragmentsAcrossRoute` proves both hops retain their typed contexts and complete memory-source route after the two-entry map is released, checks exact span/log count parity, and verifies release precedes the next role-index stage. Other build staging, broader P2 residency limits, and P10 spill/persistence remain open.

2026-10-22 continuation: Pointer-adjustment staging now has two explicit last-consumer boundaries. Candidate-scan deduplication keys are released immediately after their compact fixpoint-input vector is complete. After the pointer-adjustment fixpoint, the occurrence-to-pointer-state map, candidate vector, emitted-relation key set, local/combined context caches, and reverse-seed set are released before the second type and object-view propagation passes. Their lifecycle spans/logs report populated rows, zero residual rows, last-consumer names, and scoped key/value/vector estimates excluding tree-node and allocator overhead. `ClassRecoveryAddressExpressionIntegration.ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute` verifies both boundaries and their ordering while preserving the caller's +0x10 rebased field route and durable interprocedural address/type evidence. Work-budget frontiers and deterministic fact materialization remain produced by the same fixpoint; this reduces only temporary propagation overlap. Broader P2 residency bounds and P10 spill/persistence remain open.

2026-10-22 continuation: The packed/global flow relation key set is now released after its final consumer, cross-function absolute-memory transfer indexing. Packed projection and global-memory transfer rows are already durable in `model->relations`; later local operation relations append independently and never consult the dedup set. The release span/log expose the key count, a scoped key plus guard-string payload estimate, last consumer, and zero residual rows, excluding tree-node and allocator overhead. `ClassRecoveryStress.GlobalSlotWriterAlternativesRemainMayAndSeparate` verifies both independent writer-to-reader `memory_load` routes remain present at MAY certainty after release and checks span/log parity and stage order. This removes a dedup-only set before local-relation, memory-state, and later semantic-index construction; broader P2 bounds and P10 spill/persistence remain open.

2026-10-22 continuation: The virtual-table metadata probe's `relocations_by_place` lookup map is now released after the last target/image-read lookup. Its values are non-owning pointers into the pinned manifest relocation vector, which stays alive; metadata candidate facts, schema-validation results, unresolved decoy facts, and digest-only read provenance are already materialized in the model. The release span/log report distinct indexed addresses, source relocation rows, a map-value/address-space-name estimate, last consumer, and zero remainder while excluding tree-node and allocator overhead. `ClassRecoveryVirtualFamilyIntegration.ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown` confirms Itanium/MSVC facts and the unresolved decoy remain intact, snapshot round-trips still match, and the map release precedes memory-state projection. This shortens only the probe lookup lifetime; wider P2 bounds and P10 spill/persistence remain open.

2026-10-22 continuation: `metadata_rows_by_identity` now releases after the optional metadata CALLIND loop has completed all deduplication, provenance merges, and identity-conflict checks. Every published row remains in the durable `virtual_table_metadata` vector for query, explain, and snapshot projection. The lifecycle span/log report dedup map rows, durable fact count, scoped key/value/address-space-name payload estimate, last consumer, and zero remainder. `ClassRecoveryVirtualFamilyIntegration.ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown` checks a one-to-one map-row/fact-row count before release and preserves the Itanium/MSVC/decoy facts and snapshot across both metadata index releases. Tree-node and allocator overhead remain excluded; wider P2 bounds and P10 spill/persistence remain open.

2026-10-22 continuation: The call-binding `receiver_addresses_by_binding` map now ends after the transitive interprocedural field-projection worklist performs its final affine-route lookup. Caller-relative roots and index terms have already been copied into durable projected field rows, including snapshot provenance. The release span/log report route rows, nested address-term counts, a scoped map-value/vector-capacity estimate, the last consumer, and zero residual rows/terms; map-node and allocator overhead are excluded. `ClassRecoveryRegularTypeGraph.ProjectsFieldThroughAffineCallReceiverWithIndexProvenance` requires a populated one-route/one-term map and verifies that the caller's `+0x08` field with stride `0x20` remains available in both the model and snapshot after release. Other build staging, broader P2 residency bounds, and P10 spill/persistence remain open.

2026-10-22 continuation: The interprocedural field-projection `projection_worklist` and `scheduled_projection_work` dedup set are now released after the bounded projection loop exits. The queue preserves its deterministic work order and the set still suppresses duplicate pairs throughout scheduling; on a budget-truncated exit, the existing partial frontier is already materialized before any unprocessed staging entries are reclaimed. A lifecycle span/log reports queued items, dedup-key count, queue/set parity, budget status, a scoped vector-capacity/set-key estimate, and zero residual entries. `ClassRecoveryRegularTypeGraph.ProjectsFieldThroughAffineCallReceiverWithIndexProvenance` verifies nonempty matching work and key rows, an unexhausted budget, zero remainder, and unchanged affine field/snapshot coordinates. Tree-node and allocator overhead are excluded; other build staging, broader P2 bounds, and P10 spill/persistence remain open.

2026-10-22 continuation: The three parallel projection bookkeeping vectors, `projection_hops_by_field`, `projection_scc_hops_by_field`, and `original_field_by_projection`, are now released after the bounded field-projection loop. Their row ordinals are used only to enforce transitive depth, recursive-component path bounds, and original guard/source lookup while creating projected rows. Published `SemanticFieldObservation` records already retain the source-field and callsite provenance. A lifecycle span/log reports each vector's row count, compares all three with the durable field count, reports their combined vector-capacity estimate, and records zero residual rows. `ClassRecoveryRegularTypeGraph.ProjectsFieldThroughAffineCallReceiverWithIndexProvenance` checks the row parity, release telemetry, projected caller field, and snapshot coordinates. This reduces build-only overlap; broader P2 residency limits and P10 spill/persistence remain open.

2026-10-22 continuation: `resume_pending_dependencies` now frees the copied model's pending-cursor vector immediately after initializing the private deque that owns the resume work. This avoids retaining duplicate vector capacity while relation indexes and bounded propagation state are rebuilt. The caller's immutable snapshot is not modified; if the delta budget leaves work, the remaining deque rows are materialized back into the new model. The lifecycle span/log report the vector/deque row parity, scoped vector-capacity payload estimate, and zero residual vector rows/capacity. `ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist` verifies the release and confirms the source snapshot's pending rows remain intact. This reduces only resume-staging overlap; broader P2 residency bounds and P10 spill/persistence remain open.

2026-10-22 continuation: After the pointer-delta resume loop, the temporary points-to membership index, transfer adjacency map (including nested edge vectors), memory-role directory, visited-state set, and overflow-relation deduplication set are now released before escape widening and query-index rebuilding. Any budget remainder remains in the independent value-owned deque and is persisted afterward; no later stage reads these temporary indexes. `ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist` checks populated source/edge/index/state counts, the scoped inline-payload estimate, zero residual rows, matching span/log telemetry, and unchanged fixed-point propagation. Tree-node and allocator overhead are excluded; broader P2 residency bounds and P10 spill/persistence remain open.


2026-10-22 continuation: The pending-cursor uniqueness set has an earlier last-consumer boundary than the other resume indexes: it is released immediately after cursor validation, before the propagation loop begins. Its span/log report the validated membership count, scoped key-payload estimate, and zero residual rows. The resume test exercises this populated set and verifies release telemetry before it checks the post-loop index release.

2026-10-22 continuation: After a bounded resume pass publishes any unprocessed dependency suffix into the new immutable model's durable vector, the private deque is now released before canonical sorting and query-index rebuilding. A drained deque is also released at this boundary. The lifecycle span/log compare the deque's live row count with the published frontier, report a row-payload estimate (standard deque block/map slack is not observable through its API), and require zero residual rows. `ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist` checks a nonempty budget remainder is fully published before release and that repeated snapshots still reach the same fixed point.

2026-10-22 continuation: The copy of preexisting escape facts used to safely widen `escape_facts` during vector growth is released immediately after the widening loop. The original rows and appended alternatives are already durable on the private model, and no later stage reads the copy. A lifecycle span/log reports snapshot rows, vector-capacity payload estimate, and zero residual storage. `ProgramSemanticModelDependencyResume.EscapeSnapshotIsReleasedAfterWidening` creates real global-pointer escape facts alongside a pending pointer queue, verifies every original escape alternative remains after fixed-point resume, and checks the nonempty snapshot release telemetry.

2026-10-22 continuation: Added the value-only `ISemanticSnapshotStore` contract and `FileSemanticSnapshotStore`, a content-addressed repository for exact encoded PSM generations. SHA-256 locators distinguish byte-level generations even when semantic `model_id` is shared by models with different build provenance. The file store bounds per-snapshot and aggregate repository bytes, writes into a same-directory staging tree, and atomically renames only a complete generation into visibility; reload re-hashes bytes before returning them to the semantic codec. Focused tests cover fresh-instance reload, idempotent publication, path-safe locators, tamper detection, byte-budget failure preserving earlier generations, erasure, concurrent identical writers, and OTel outcomes. This advances artifact persistence only: snapshots are still the existing JSON representation rather than spillable columnar arrays, there is no staged codec cancellation path or runtime integration, and aggregate disk-budget synchronization is scoped to the current process. P10 and the full PSM goal remain open until spillable tables, cross-process quota policy, cancellation-safe publication, and eviction/provenance reload gates are addressed.

2026-10-22 continuation: `ISemanticSnapshotStore::publish_snapshot` now accepts the same optional nonblocking `std::function<bool()>` cancellation probe used by Class Recovery build policy. Publication checks it before repository mutation, after acquiring the shared in-process lock, every 256 entries during aggregate quota enumeration, and after the staged file is closed immediately before atomic directory rename. Cancellation or callback failure before commit removes the staging directory; a focused fixture cancels by observing the completed temporary file and verifies the previous generation still reloads, the cancelled locator remains unavailable through the store API, and telemetry records `cancelled_before_atomic_publish` plus the actual staging-cleanup result. A 256-entry fixture covers cancellation during quota scanning, while preflight cancellation and callback exceptions leave the root untouched. This makes single-process artifact publication cancellation-safe but does not cancel codec serialization itself, coordinate quotas across processes, or spill PSM tables; P10 and the full PSM goal remain open.

2026-10-23 continuation: `IClassRecoveryService::encode_snapshot` and `decode_snapshot` now accept optional nonblocking cancellation probes. The codec polls every 256 model/JSON rows, every 256 parser events, and every 64 KiB emitted during strict compact JSON output. The output stream writes directly into the one bounded 256 MiB result string rather than first materializing another complete serialized string; a cancelled or size-limited stream never returns partial bytes. Codec and service spans record stage, byte, row/event and probe counters and emit sanitized typed cancellation/callback-failure logs. Tests exercise a 640-operation Low P-code model, cancellation in validation and JSON parsing, deterministic byte equality across uncancelled encodes, normal reload, and throwing callback handling. This closes cancellation responsiveness for the current JSON codec but does not change its JSON/DOM memory scaling; binary columnar tables, spill/reload and 200,000-function memory validation remain open P10 work.

2026-10-23 continuation: `FileSemanticSnapshotStore` now holds a Windows kernel-managed byte-range lock for the full publish/load/erase filesystem transition, in addition to its process-local mutex. The operating system releases ownership if a process exits, and waiters use bounded retries, a 30-second ceiling, and cancellation polling; lifecycle spans report acquisition attempts, wait duration, and whether the cross-process lock was acquired. A parent/child-process integration test deliberately pauses one publisher after lock acquisition and proves a second process cannot make its quota decision until the first commits; exactly one snapshot fits the shared limit. This closes the cross-process time-of-check/time-of-use quota race for cooperating store clients on one repository path. Quota measurement still enumerates retained files for each new publication, so cost remains O(retained repository entries); a persistent indexed quota ledger and portable non-Windows locking remain open.

2026-10-23 continuation: Replaced repeated repository walks with `SemanticSnapshotQuotaLedger`, a per-repository SQLite projection storing a singleton aggregate byte total, one locator/size/state row per generation, and one durable publish-or-erase journal row. The first use streams the legacy tree into SQLite with O(1) per-entry RAM; subsequent quota decisions and locator checks use indexed queries and steady-state loads keep their shared lock path. Publish reserves quota before writing its journal-named deterministic staging directory, then atomically renames and commits the ledger row. Erase journals intent before unlinking and releases bytes only after deletion; a later locked operation completes or refunds a pending transition after process death. Load upgrades from a shared lock only for first migration or journal recovery. Tests cover legacy generation and untracked-file accounting, repeated O(1) decisions, cancellation during migration, abandoned staging cleanup, promotion after rename, erase recovery after unlink, and telemetry action labels. SQLite's per-connection page cache is capped at 2 MiB with file-backed temporary storage and DELETE/FULL durability; at the planning baseline of 200,000 generations, the metadata and primary-key pages are expected to use tens of megabytes on disk, while the migration rollback journal can grow linearly on disk but not in RAM. The user-configured aggregate limit covers snapshot payload and legacy-untracked payload bytes, excluding SQLite metadata and transient rollback-journal files. This closes indexed quota and journaled file transition requirements for the current file store, but portable non-Windows locking, spillable columnar PSM snapshots, runtime integration, and broader 200,000-function end-to-end memory validation remain open P10 work.

2026-10-23 continuation: The schema-v45 JSON encoder now writes each top-level fact table row directly to the bounded final snapshot stream instead of constructing one JSON DOM containing every semantic table. One temporary row (plus its nested row-local vectors) is serialized and released before the next row; the final output remains the existing deterministic schema representation and is byte-limited to 256 MiB. Encode spans and a bounded DEBUG log report table count, row count, and largest encoded table payload. `ClassRecoverySnapshotCodec.CancelsAtBoundedValidationAndParserIntervalsWithoutChangingCanonicalBytes` verifies repeated-output equality, round-trip decoding, table/row telemetry, and cancellation. This removes the extra corpus-wide encode DOM, but the input `ProgramSemanticModel`, final encoded string, nested payloads in one row, data-manifest staging, and the full JSON decode DOM still consume memory. The binary/columnar codec, spillable build/query fact tables, portable store locking, and 200,000-function end-to-end memory measurements remain open P10 work.

2026-10-23 continuation: `FileSemanticSnapshotStore::CrossProcessRepositoryLock` now has a Unix `flock` backend alongside the existing Windows `LockFileEx` implementation. Both expose shared-reader/exclusive-writer locks, kernel-managed release when the lock-owning descriptors close, a 30-second wait ceiling, 5 ms retry cadence, cancellation probes, and aggregate backend/wait/retry telemetry. Unix lock paths use `O_NOFOLLOW` when available and verify the opened regular file still matches the path's `lstat` identity, preventing repository links from silently redirecting the lock. Snapshot-store tests compile without the Windows process API and check that successful store operations report the selected lock backend; the existing Windows child-process quota race remains intact. The current Windows worktree cannot compile or run the Unix branch, so native Unix behavior still requires a Unix build/runtime run before the portability gate is certified. Binary/columnar storage, streaming decode, spillable semantic fact tables, and baseline-scale measurements remain open.

2026-10-23 continuation: Snapshot decode now makes a first syntax-only pass that retains schema metadata and empty table arrays, then a second pass that materializes one fact row at a time and converts bounded batches through the existing typed schema decoder. Batches stop at 8,192 rows or a conservative 4 MiB estimated JSON-DOM payload; a batch exceeds 4 MiB only when its single row is larger than the batch target. An individual row is limited to a conservative 64 MiB estimate, JSON nesting is limited to 512, and final cross-table handle validation runs after all rows are assembled. Duplicate known root properties and recognized manifest/table properties with the wrong JSON type are rejected; unknown extension properties remain skippable. Decode spans/logs expose pass, table, row, batch, split-table, and largest-row/batch estimate counters. Estimates include flat row keys and values as well as nested payloads, but are not an exact RSS guarantee; the input byte string and final typed model remain resident, and repeated header/model setup costs CPU per batch. Tests verify deterministic encode/decode round trips, actual multi-batch table splitting, malformed/duplicate input rejection, cancellation during parser scans, and telemetry. The 10,000-operation fixture uses independent COPYs so it tests codec batch limits without invoking the Global DFG builder's recursive-origin stack path. Focused Class Recovery validation ran 197 GoogleTests across 41 suites: 196 passed and the process-quota worker was intentionally skipped. Mermaid validation parsed 4,835 diagrams in 674 reports. This removes the full JSON DOM from the decode path but does not complete P10: spillable fact/context/proof tables, binary/columnar persistence, source-body-eviction query equivalence, large-baseline RSS/throughput measurements, and native Unix lock validation remain open.

2026-10-23 P10 continuation: Added explicit resource-boundary assertions for both sides of the decoder's batch/row policy. A valid function row receives a 3 MiB ignored extension (over 4 MiB after the conservative estimate), is decoded as an allowed oversized single-row batch, and re-encodes to the original canonical snapshot because the extension is not a semantic field. A 33 MiB extension is rejected once its estimated row exceeds 64 MiB, and a 600-level nested row extension returns the typed resource-limit diagnostic before model publication. The focused boundary test and full Class Recovery suite exercise these limits; they validate estimator/cap behavior, not process RSS.

2026-10-23 P10 continuation: `SemanticEscapeFact` is now a fixed-layout canonical row table alongside type evidence, use-role observations, and resumable pointer cursors. It records the escaped region, publishing pointer, sink and boundary, context, certainty, open-target state, and signed region displacement; the rows are authoritative facts rather than data reconstructed from occurrence postings. Escape rows occupy their own segment in the bounded model mapping, are emitted/read in the existing canonical snapshot table, and remap after decode. Resume can read backed escape rows and widens them through copy-on-write before resorting/deduplication; an unchanged backed table stays immutable and sorted. The spill test checks budget rejection and cancellation without source mutation, mapped bytes and row equality, and copy-on-write isolation. The resume fixture forces zero resident capacity, checks escape-row mapping after build and snapshot reload, then verifies occurrence-filtered public queries and preservation of prior alternatives while the dependency queue drains. Focused checks passed twice (CTest 2/2 each); the full Class Recovery suite passed (CTest 2/2; GoogleTest executable 61.74 s, Mermaid validation 36.89 s). This adds one more flat fact family only. Nested points-to support routes, fields, memory alternatives, relations, contexts/guards/proofs, durable compact publication, source-body-eviction equivalence, and measured 200,000-function resource bounds remain open, so P10 and the full PSM goal remain incomplete.

2026-10-23 P10 continuation: Points-to memberships now use fixed-layout `SemanticPointsToFactRow` records and a separate flat `uint32_t` support-occurrence arena. The row retains pointer occurrence, region and optional target view, context, evidence strength, open-target state, signed region displacement, and arena offset/count; its support handles are sorted and deduplicated local provenance, with parent rows retained as the route to earlier evidence. The service spills both aligned tables under the same resident/mapped-byte limits. Snapshot encoding keeps the existing `supports` array representation; decode, batch assembly, resume, identity hashing, query postings, and public query materialization all traverse the flat range, while public queries still return owning `SemanticPointsToFact` values. Validation rejects out-of-bounds, gapped, overlapping, unsorted, duplicate, and unreferenced support rows. `SemanticRowTable::reserve_for_append` uses geometric growth so points-to construction does not reallocate on every fact. A 4,097-row test checks growth bounds, support ordering, and bulk range rebasing; the zero-resident escape/resume fixture now checks mapped support survival across snapshot reload, public occurrence queries, and resumed widening. Focused checks passed (CTest 2/2; GoogleTest process 0.11 s, Mermaid 49.32 s); the full Class Recovery suite passed (CTest 2/2; GoogleTest process 47.37 s, Mermaid 21.25 s). This adds points-to and support-arena storage to partial P10 coverage only. Field, relation, memory-state, nested context/guard/proof payloads, durable compact publication, source-body eviction equivalence, and measured 200,000-function resource bounds remain open.

2026-10-23 P10 continuation: Exact full-width identity groups now use fixed `(id, member_offset, member_count)` rows plus one flat occurrence-member arena. Construction sorts group members, counts the final rows, and reserves both destination tables once before packing; model identity hashing and tag propagation read member ranges directly. Snapshot JSON remains `{id, members}`, while batch decoding rebases flat member offsets and requires IDs already be dense in the destination generation. Snapshot validation rejects singleton/empty groups, unsorted or duplicate members, invalid occurrence back-references, and unreferenced arena entries. Both tables share the bounded file mapping with separate aligned slots; spill/cancellation and copy-on-write are tested. A 4,097-group test checks geometric append growth, member order, owner materialization, and streamed-batch offset rebasing; conflicting generation IDs are rejected before mutation. Grouping span/log records expose exact reserved counts and actual table capacity. Focused and final full Class Recovery checks passed (CTest 2/2 each, including Mermaid validation; final suite 204 passed and one process-quota worker was skipped; Mermaid parsed 4,835 diagrams across 674 reports). On the 10-million-value upper-bound case with all values in two-member groups, fixed row payload is estimated to fall from 160 MB to 120 MB, with 40 MB of member handles unchanged and pre-reserved; if the combined spill threshold is crossed, the rows contribute about 160 MB of temporary mapped payload, not durable storage. This is a logical payload estimate, not measured RSS or a planning-baseline benchmark. The one-time flat copy and temporary build staging remain. This is another partial P10 storage family only; other authoritative fields, relations, memory alternatives, contexts/guards/proofs, durable compact-generation publication, source-body-eviction equivalence, and planning-baseline resource measurements remain open.

2026-10-23 P10 continuation: Semantic quantity domains now use fixed `(id, member_offset, member_count, rule_offset, rule_count)` rows with flat occurrence-member and typed-rule arenas. The three built-in policy codes preserve their existing canonical snapshot strings; JSON stays `{id, members, rules}`. Group construction pre-counts/reserves all three tables, moves each staging member vector into a bounded flat append, and stores rule codes without per-domain strings. Identity hashing, tag traversal, snapshot validation/streamed batch rebasing, the shared temporary spill mapping, and memory telemetry now consume/report these ranges. Tests cover all three rule mappings, 4,097-row geometric growth, owner materialization, batch rebasing and generation mismatch, snapshot round-trip, and spill budget/cancellation/backing/copy-on-write. Full Class Recovery validation passed (205 GoogleTests passed; one process-quota worker intentionally skipped; Mermaid parsed 4,835 diagrams across 674 reports); a follow-up focused storage-test run and Mermaid validation also passed. This is an additional compact fact family, not completion of P10: other nested provenance/context/proof data, durable compact-generation publication, strict mapped-page working-set bounds, source-body-eviction equivalence, and large-baseline resource measurements remain open.

2026-10-23 P10 continuation: Interprocedural `SemanticRelationFact` rows now use a compact fixed-layout row plus flat support-occurrence and shared UTF-8 arenas for guard, client-hypothesis, and environment-contract text. The table retains exact source/destination bit intervals, call/PHI/memory boundary, invocation context, certainty, transformation, signed displacement, and provenance while exposing allocation-free views to service scans and owning values at public query boundaries. Relation canonicalization groups by the full interpretation identity, unions and sorts duplicate support handles, then emits groups in first-seen order. Guard alpha-normalization updates only the changed text range; snapshot JSON remains unchanged, and streamed decode rebases all three relation segments. The shared bounded spill mapping now includes relation row/support/text segments; its spans record their counts and backing state. Tests populate subobject and callback relations to cover optional coordinates, support, guard, hypothesis, displacement, environment contract, failed budget/cancellation atomicity, successful backing, and copy-on-write. Full validation command `./build.bat class_recovery --test` passed (CTest 2/2; Class Recovery test executable and Mermaid validation). This removes nested owning support/string allocations from authoritative relation storage, but does not establish measured RSS or 200,000-function scalability; memory-state alternatives, context/guard/proof arenas, durable compact generation publication, source-body-eviction equivalence, and planning-baseline measurements remain open.

2026-10-23 P10 continuation: Current-memory observations now use `SemanticMemoryStateFactTable`, with fixed rows and a contiguous process-local payload arena for logical bit ranges, extracted-to-memory mappings, alternative guards/constants/strength, multiple STORE fragments and source-bit mappings, call-route storage bindings, guard-field bindings, and completeness. The public fact type and versioned JSON snapshot shape remain unchanged; snapshot batches append/rebase through the owning table. The shared bounded model mapping now includes aligned memory-state rows and payload bytes as separate slots, and spill telemetry reports fact count, nested payload bytes, and final backing state. A dedicated spill test covers over-budget and cancellation atomicity, successful backing, exact nested fact round-trip, row/payload byte counts, and copy-on-write isolation; iterator dereference now retains its materialized owner until cursor advancement so nested references do not dangle. This compacts one authoritative fact family, but its payload is process-local rather than the durable snapshot format, materialized public query results still allocate owning vectors/strings, and 200,000-function RSS/throughput are unmeasured. Context/guard/proof indexes, durable compact publication, source-body-eviction equivalence, and the remaining P10 gates stay open.

2026-10-23 P10 continuation: Context facts now use fixed identity/scope rows plus flat arenas for UTF-8 predicate text, disjunctive caller-context IDs, typed predicate atoms, DNF route descriptors, and route-conjunctive atoms. Caller alternatives remain separate from path formulas so OR across callers cannot be confused with AND within one guard route. Internal `SemanticContextFactView` reads use string/span views; snapshot validation, caller guard-field binding, and regular type-graph context matching no longer materialize every nested vector. Owning `SemanticContextFact` values remain the public compatibility shape where a caller needs to compose or return a complete fact. The shared bounded spill mapping includes all six segments; JSON snapshot schema stays unchanged and decode batches rebase every arena. Tests cover route conjunction/disjunction semantics, range rebasing, cursor lifetime, row replacement, backing, exact mapped bytes, copy-on-write, quota rejection, cancellation atomicity, and spill telemetry. This closes only resident context/guard flattening. Shared proof-recipe storage, durable compact publication, strict mapped-page working-set bounds, source-body-eviction equivalence, and 200,000-function resource measurements remain open.

2026-10-23 P10 continuation: `SemanticRelationFact` now preserves producer-grouped support provenance in addition to the legacy flat support union. Each bundle records the source occurrence handles emitted together for one original relation producer; canonical coalescing retains and deduplicates those groups without assigning them AND/OR proof meaning. Fixed-layout relation rows point into flat bundle-descriptor and occurrence arenas, included in range rebasing, copy-on-write, byte accounting, and the shared bounded spill mapping. Snapshot schema v46 serializes both grouped supports and whether group coverage is complete; older schemas retain the flat support union but explicitly mark grouping unknown. When an old schema omits grouping, decoding recomputes the model digest under the legacy identity contract, so persisted memory epochs follow that migrated identity. Stable model identities include grouping only when grouped rows exist. The relation-support storage test covers overlapping producer groups, flat union compatibility, append rebasing, view materialization, legacy uncertainty, and bounds; spill and snapshot tests cover mapping, copy-on-write, round trip, malformed-current-schema rejection, and v45 migration. All Class Recovery CTest targets pass in verify mode, including the full test executable and Mermaid report validation. This is only lossless producer grouping: rule-aware proof recipes/DAG nodes, premise-combination semantics, shared child-proof deduplication, durable compact publication, source-body eviction equivalence, strict mapped working-set bounds, and 200,000-function measurements remain open.
