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

The recursive memory regression combines a grounded zero-case exit with a self-call whose RCX does not change and a
four-byte STORE after the call. It retains the exact caller seed `0x77` and the returning recursive write `0x99` under
separate guards, plus an explicit Unknown frontier for potentially unbounded recursion. The report starts traversal at
the shared RAM region and shows both writers and the caller's post-call LOAD, while preserving the separate unknown
global execution-order frontier. This initially validated conservative mixed alternatives, not a recursive fixed
point.

The 2026-10-19 exact-range follow-up extends the same bounded recursive memory summary for an exact absolute
constant-space query: a reachable STORE is accepted as preserving only when the shared checked address normalizer
proves its half-open byte interval disjoint from the queried interval. The memory-summary cache now includes the
absolute range, and aggregate span/log fields expose whether the query was exact plus the count of disjoint stores
examined. `RecursiveMemorySummaryPreservesExactDisjointConstantRange` verifies adjacent four-byte intervals,
range-specific cache separation, and the overlapping-write fallback beside the existing grounded recursive writer
case; its categorized report shows both raw memory traversals and labels their `global_memory_order_unknown` frontier.
This remains a constant-address proof, not symbolic points-to analysis or completion of G06's shared recursive
value/memory SCC lattice.

2026-10-26 G06 grounded recursive-memory continuation: `solve_grounded_recursive_memory_overwrite_locked` now solves
one deliberately narrow exact-memory equation: a complete acyclic local CFG, one exhaustive direct self-call, an
independently reachable effect-free base return, and one exact constant STORE followed by RETURN on the recursive
continuation. The finite approximation starts only from the base entry-memory fact and stabilizes after deriving the
post-call constant; it cannot self-ground. At the outer call boundary, the callee entry-memory marker is composed with
the caller's pre-call memory state, preserving the seed STORE and call provenance. An explicit Unknown alternative and
recursive activation guard remain because the unchanged recursion has no termination proof. The direct target is
accepted only after the query's target snapshot proves the singleton self-edge; the graph-local residual flag is not
treated as authoritative. `RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` checks the `0x77`/`0x99`
alternatives, separate guards, caller and recursive provenance, recursive call contexts, two fixed-point iterations,
the cycle frontier, and the span. Its categorized report was regenerated and its Mermaid diagrams parsed. This closes
only exact constant-overwrite recursive cycles with one recursive call and a guarded base route per member; branched
memory SCCs, symbolic addresses, variable stores, multiple recursive edges, local loops, more general memory transfers,
shared value/MemorySSA lattices, widening, and general summary-certification invalidation remain open. G06 and P8 are
incomplete.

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

During model construction, exact duplicate/collision validation should sort dense 32-bit occurrence handles by the authoritative stable-anchor bytes already owned by that directory. Do not retain a second per-node map of owning anchor and collision-preimage strings. Compare complete anchor bytes, then distinguish a true duplicate from a digest collision using the source function anchor, node kind, and canonical node material; digest equality alone is never sufficient. Release this scratch handle vector after graph-node and synthetic-port directories have been merged and validated. At 10 million operations, a handle per operation/value identity costs four payload bytes per indexed occurrence before vector capacity slack; sorting is `O(N log N)` comparisons and temporary storage is `O(N)` handles. Track wall time and peak process memory on dense fixtures because the sort can trade CPU for much lower transient string/map residency.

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

The `L` in L1-L11 means **lane**: each identifier names one independent scale or compiler release-gate workload. These are traceability labels, not implementation phases, priority levels, or CPU cache levels. A resource-guarded test skip does not close its gate.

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

**L2 hundred-thousand-callsite gate evidence (2026-10-28):** `ClassRecoveryScale.HundredThousandCallerSitesFeedSharedHandler` publishes 100,000 direct calls from 1,000 caller functions into one shared handler. The current VERIFY run completed in 41.18 seconds with a complete model: 1,001 functions, 202,005 operations, 104,008 values, 301,007 relations, 100,000 call-input queries, and no frontiers. Assertions require exactly 100,000 incoming call-argument relations with 100,000 distinct call-boundary occurrences and 100,000 distinct invocation contexts at the one static callee RCX entry; that entry has exactly one local occurrence and the model has only 1,001 functions, so callsites do not clone the callee DFG. A bounded tail query returns the final 16 rows from the complete fan-in posting. OTel and structured-log checks require aggregate progress batches and prohibit per-call query spans. The semantic report is 565,182 bytes; the raw Global DFG report is 13,186 bytes and intentionally renders only the shared handler-local graph. The semantic details are sampled, while full-model assertions cover all callsites. The paired snapshots pass VERIFY, and the repository Mermaid validation passes. L2 is closed; the L10/L11 status is tracked by their dedicated entries below.

Use small analogues in normal CI and full workloads in an explicit release/nightly lane. Large tests must be run before declaring scale support; synthetic function count without realistic node/fact counts is insufficient.

**Completed gate evidence (2026-10-16):** L1 batch-publishes 10,000 Low P-code graphs, scans the complete relay in one semantic-model generation, asserts all 9,999 adjacent ABI-matched pointer transfers, verifies leaf-to-root pointer typing and the leaf's exact `+0x10`/four-byte observation, and checks the root resolver returns the caller's exact RCX `local_entry`. A separate full-depth Global DFG forward slice reaches the leaf LOAD in 40,005 visited states, preserves 30,003 edges and 9,999 interned route contexts, and reconstructs the exact 9,999-call route without materializing a repeated compatibility vector. The slice correctly remains partial because a separate caller-saved return-state summary reaches the stack-safe recursive-summary cap; the report states this limitation rather than claiming full-result completeness. The test emits paired semantic and raw Global DFG reports, and the semantic report samples large detail sections while preserving complete model counts and full-model assertions.

**L3 bounded-target gate evidence (2026-10-27):** `ClassRecoveryScale.TenThousandVirtualTargetsKeepBoundedCandidatesAndResidual` publishes one dispatcher and 10,000 ABI-profiled target graphs, then supplies one extra unmapped candidate address. The build accepts a separately bounded initial overlay (65,536 entries maximum), retains at most 10,000 candidate entries per callsite, and records omitted candidates as a residual-unknown fact plus `initial_call_target_candidate_budget` frontier. The test forces the semantic query index to use a zero-byte resident budget and verifies that target-entry rows are page-backed with at most two cache pages; it also checks complete retained function identity coverage, bounded `explain` output, aggregate OTel span attributes, and the structured warning log. Paired semantic-model and raw Global DFG reports are generated and verified; the semantic details and Mermaid graph sample 16 alternatives while preserving full model counts. This closes the synthetic 10k target-count/paging/overflow case only; broader target fan-out, recursive target scale, and the L11 representative-density release workload remain separate gates.

**L4 three-way open-target gate evidence (2026-10-27):** `ClassRecoveryScale.FiveThousandCallsitesKeepThreeMayTargetsAndResidual` publishes 5,003 local graphs: 5,000 distinct callers and three shared ABI-compatible forwarding targets. Each caller passes RCX through CALLIND, receives each candidate's return through RAX, and has an analysis-owned target fact containing exactly the three target functions/entries plus `residual_unknown=true`. Assertions cover all 5,000 target facts and frontiers, 15,000 MAY argument relations, and 15,000 MAY return relations; no known candidate transfer is promoted to MUST. The generated semantic manifest reports 5,003 functions, 20,006 operations, 25,006 values, 70,003 relations, 5,000 call-input queries, and 15,000 total frontiers (including non-target residual call-flow reasons). Both reports show bounded samples: the semantic report contains 16 CALLIND sites/residual nodes and is about 51 KB; the raw call graph is under `reports/global_dfg/interprocedural/` and samples three caller sites. REWRITE and VERIFY pass. Individual test durations varied from 158.71 to 251.24 seconds across four successful runs; one sampled working set was approximately 244 MiB, so this test verifies semantics and a bounded fixture shape but does not establish acceptable large-program throughput or peak-memory bounds. Broader optimization and L11 remain open.

**L5 recursive-input gate evidence (2026-10-28):** `ClassRecoveryScale.TwoThousandMutuallyRecursiveFunctionsConvergeAndRetractFinalGroundedInput` publishes 2,001 functions: one external RCX source and a closed ring of 2,000 direct-call members. The complete initial model has 2,001 functions, 14,003 relations, no fields, and no frontiers; assertions require all 2,000 internal call-argument edges to remain full-width `[0,64)` MAY transfers, the outside seed edge to retain its exact full-width ranges, and no cross-function MUST same-object relation. Removing the only external caller and rebuilding produces a complete 2,000-function model with all 2,000 internal ring edges intact, no residual source relation, no false MUST identity, and an unchanged prior immutable generation. The paired semantic and raw Global DFG reports sample four functions and show the wraparound edge; each report is 29–37 KB. REWRITE and VERIFY pass, and Mermaid validation passes. A preliminary variant added a `+0x20` field LOAD in every ring member: recursive projection emitted 4,002,000 field rows, semantic report generation took 1,375 seconds, and the CTest process hit its 1,500-second timeout before the second report finished. That access was removed so L5 isolates the required recursive call-input/retraction behavior; recursive field-projection fan-out remains a separate scale risk and is not claimed as closed by this gate.

**L6 same-shape isolation gate evidence (2026-10-28):** `ClassRecoveryScale.DISABLED_HundredThousandIndependentSameShapedTypesRemainSeparate` publishes 100,000 independent four-operation readers in batches of 256. The complete model contains 100,000 functions and exact `+0x20`/four-byte field observations, 200,000 function-local object groups, and one deduplicated observed-layout shape. Assertions verify every group is distinct and belongs to exactly one function, every field has its own owner, the candidate contains all 100,000 groups and field indexes, and no semantic relation crosses function boundaries. The model has no unresolved frontiers. The semantic report is 1,617,025 bytes and samples 16 of each large row family; its extra diagram shows the first, middle, and last independent groups connected only to the shared shape candidate. The paired raw Global DFG report is 29,509 bytes and samples those same three functions. The 100k REWRITE run passed in 234.10 seconds (graph publication 72.38 seconds; model build 147.43 seconds), the 100k VERIFY run passed in 439.08 seconds (semantic build 355.77 seconds), and the repository-wide Mermaid validator parsed all reports in 41.11 seconds. The test runner recorded 208,100 OpenTelemetry SDK warning occurrences during VERIFY, beginning with an OTLP HTTP client error; the warning messages are intentionally not retained, so their individual causes are unknown. The first attempt reached a complete model but failed because the test span buffer intentionally caps retained records at 4,096 and omitted the outer build span; the fixture now checks build/index metrics on its 1k companion and verifies the bounded capture behavior at 100k. This gate verifies semantic separation and linear model shape, not representative-density whole-build memory or throughput. L7-L11 remain open.

**L6 report refresh (2026-10-28):** After bounding nested shape-member lists in the semantic renderer, the 1k, 10k relay, and 100k same-shape reports were regenerated. The 100k semantic report is now 39,570 bytes (previously 1,617,025 bytes) and summarizes the full group/support counts with 16 sampled IDs; the L1 relay shape row is capped at 128 configured samples. The 1k and 100k same-shape tests passed, and the 100k model again reported no cross-function relations or completeness frontiers.

**L7 one-million-access gate evidence (2026-10-28):** `ClassRecoveryScale.DISABLED_OneMillionRepeatedSameShapeLoadsKeepDistinctProvenance` publishes 100,000 functions / 2.4 million Low P-code operations and passed its full-inventory checks in 2,676.17 seconds. The model contains 1,000,000 exact four-byte `+0x20` LOAD observations, 2,000,000 independent object groups, 8,300,000 relations, one deduplicated shape, and zero frontiers. Assertions require each LOAD to retain a unique operation occurrence and owner group, every function to have ten reads/groups, all relations to remain function-local, and the first/middle/last shape pages to return exact support indexes. The three sampled raw DFG origins are the first, middle, and last LOADs; backward routes reach each pointer-register local entry and stop with the explicit `no_caller_for_implicit_entry` frontier, while forward routes reach the corresponding COPY consumer completely. The Mermaid validator parses 5,640 diagrams across 795 Markdown reports, including the regenerated L1/L6 and L7 artifacts.

The first successful full run exposed an unbounded report-only list: all one million group IDs and support-field IDs were rendered into one Markdown row (17,820,489-byte semantic report). The renderer now samples nested group, support-row, and slot lists evenly at the caller's report limit and keeps the full count in the row. The test asserts both million-count/sample markers and a maximum 4 MiB semantic report. The final semantic report is 43,066 bytes, the raw Global DFG report is 58,439 bytes, and the build-tree performance report is 1,600 bytes. Phase metrics are: semantic model build 2,010.29 seconds, full-model invariants/indexed-page checks 310.29 seconds, and report/traversal generation 25.12 seconds. Sampled semantic-build high-water memory was 14.85 GB private / 12.25 GB working set. The bounded spill policy remains 5 GiB per model/process and 64 MiB aggregate resident fact-page payload. L8-L11 remain open.

**L8 pointer-depth gate evidence (2026-10-28):** `ClassRecoveryScale.PointerTransferDepthOneHundredHonorsPathBudget` builds one function with 100 consecutive full-width pointer COPY transfers and a final four-byte LOAD at `+0x20`. A transfer budget of 128 propagates pointer evidence across the entire chain with no pointer-depth frontier; a budget of 16 stops at depth 16, records a `pointer_transfer_depth` frontier, and preserves the exact leaf access. Captured `class_recovery.type_constraints` spans assert each configured budget and its frontier count. The paired reports are generated under `reports/semantic_model/` and `reports/global_dfg/memory/`; the forward slice from the first copied value reaches the final LOAD in 203 states / 202 edges. The backward slice is explicitly partial at the implicit function entry, and the semantic model remains partial for its separate `opaque_address_root` uncertainty; neither is mislabeled complete. `ClassRecoveryStress.PointerPropagationDepthLimitProducesFrontier` covers the one-hop boundary, while `ClassRecoveryStress.LinkedNodeCycleKeepsPointerViewsSeparateAndTerminates` verifies PHI-cycle convergence below 32 transfer levels without merging distinct object identities. All three focused tests and the Mermaid report validator passed. L8 is closed for the specified depth range, cycle termination, and bounded-frontier behavior.

**L9 typed-guard scale gate evidence (2026-10-28):** `ClassRecoveryScale.OneThousandGuardedReadsInternTypedPathAlternativesAndWiden` builds 1,000 independent two-way guarded functions, a separate function with 1,000 payload reads under one interned 64-route typed DNF, and a separate 65-route function that exceeds Global DFG's 64-alternative cap. The complete 64-route case retains one equality-selected CFG edge per alternative, and `analyze_discriminator` recovers exactly the same-object values 0 through 63 at offset `+0x04`, even though the legacy display string is `unknown(join_budget)`. The 1,000 repeated field reads share one context; the 1,000 independent formulas remain distinct. The 65th route stays incomplete and produces the expected two semantic frontiers. Global DFG build spans expose the route cap, widened-block count, incomplete-block count and maximum alternative/predicate counts. The semantic and raw CFG reports are about 254 KB and 820 KB; the semantic report includes a Mermaid fan-in view of all 64 exact values plus a separate dotted incomplete residual for the 65-way case. Focused REWRITE and VERIFY runs pass, and `class_recovery_mermaid_validation` passes after manually confirming all 64 route nodes and the closing Markdown fence. This closes L9's specified formula interning and widening boundary; it does not close L10-L11 or representative release-scale/resource validation.

**L10 hot-callsite mutation gate evidence (2026-10-28):** `ClassRecoveryScale.RepeatedTargetMutationAtHotCallsiteReusesUnchangedGraphs` installs one static indirect dispatcher, three candidate bodies, and 96 cold helpers (100 local graph revisions total), then replaces one producer-owned CALLIND row through six snapshots: A closed, B closed, A+B open, C closed, empty/open, and A restored/closed. Each epoch rebuilds the whole 100-function PSM and verifies the pinned service target revision, exact function identities/residual flag, argument relations to only current candidates, telemetry for imported rows, and zero `global_dfg.build_local_graph` / `global_dfg.service.build_function` spans. All 100 graph revisions remain unchanged throughout. Importing the current service-wide target row into the PSM's immutable query overlay fixes a real loss-of-targets bug caused by query-local overlays suppressing shared producer rows; closed imported rows also close the unresolved raw-register CALLIND frontier, while residual rows keep the model partial. The semantic report shows all six replacement epochs and finishes complete with zero frontiers; the raw interprocedural report shows the final restored A target and unchanged local graphs. Focused REWRITE and VERIFY pass, and Mermaid validation parses the report. This closes the synthetic L10 mutation/reuse criterion, not representative full-program throughput/resource validation or L11.

**Scale-gate status after L2/L10 verification (2026-10-28):** L2 and L8-L10 are complete with the evidence above; L11 remains open.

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
- [x] Prove image identities through every currently supported executable-image loader path and supported relocation formula; establish stable Low P-code identities for module RVAs omitted from the exact machine-data region inventory, while preserving explicit absolute fallback for addresses outside every supplied module mapping.
- [x] Define and test cancellation and typed build/query error outcomes without publishing a cancelled staging generation.

**Gate:** existing tests prove identity across independent service instances, install order, and portable snapshot reload; reject stale content and distinguish overlapping node namespaces; and resolve a stable PHI reference after hashing a cyclic value flow. Mapped function and source-range anchors survive load-base changes, and durable operation/value/PHI/edge/global-storage anchor directories retain collision-verification material. Derived source-data identities distinguish exact loaded bytes from relocation-normalized bytes, incomplete mappings never claim full-image coverage, and whole-image-set identity survives rebasing only when the provider attests an exhaustive inventory and architecture, complete module bytes, relocation formulas, and mapped endpoints are stable. Schema-v25 migration cannot invent that attestation and withdraws an unproven derived image-set ID. The current executable-image path is the PE loader adapter; its HIGHLOW/DIR64 formulas are checked at the preferred base and under upward/downward rebasing, and module-relative function plus every node anchor are checked for an RVA gap without an exact byte-region row. Addresses outside every supplied mapping remain address-qualified absolute fallbacks and are tested not to rebind falsely. Runtime registration/project integration is explicitly outside this standalone service's scope (section 1.3); a future loader adapter must add equivalent conformance coverage before being treated as supported.

2026-10-26 continuation: Added a bounded PE loader-memory bridge that transfers exact immutable mapped bytes, read/write/execute permissions, byte order, and relocation records into Global DFG machine-data storage. HIGHLOW/DIR64 effective targets use loader-width modular `stored_value + image_base_delta`; unsupported formulas remain unknown, and unknown-width relocation extents withhold the affected region suffix. The adapter caps materialized bytes at 256 MiB (64 KiB reads), modules at 4,096, regions at 65,536 per module / 262,144 total, and relocations at 1,000,000. Global DFG machine-data reads now preserve readable permission and are incomplete over mapped but unreadable bytes; snapshot decoding defaults the additive permission to readable for legacy snapshots. Focused machine-data, snapshot-compatibility and PE loader identity tests pass. This closes a concrete PE-to-Global-DFG data path only; it does not establish automatic project/runtime ingestion, other future loader paths, provider-backed image storage, or stable node identity beyond the current mapped module anchors. P1 remains open.

2026-10-26 P1 identity audit: The unmapped fallback remains intentionally absolute. A body-content hash cannot replace a source coordinate because identical bodies and opaque/unstable entity labels do not uniquely identify a function instance across rebasing. Extended `CapturesMappedSourceBodyBytesAndCoverage` to prove mapped function and node references survive rebase, while the same unmapped input changes its function anchor and complete node reference rather than falsely rebinding; the function content digest correctly remains equal because the Low P-code body is unchanged. The regression passes. Stable identity for code outside the module map still requires the loader/provider to supply an independently validated stable source coordinate; P1 remains open until that source evidence is available through every supported ingestion path.

2026-10-26 P1 relocation-form regression: The loader inventory confirms `IPELoader`/PE is the only current executable-image loader contract, and the runtime primary-binary loader uses that PE service. Added a focused integration case that places synthetic known-width HIGHLOW (type 3) and DIR64 (type 10) records over exact fixture bytes and checks loader-width modular targets at the preferred base, an upward rebase, and a downward rebase. The existing real-image case also checks every HIGHLOW/DIR64 record actually present in its fixture; known-width unsupported formulas remain unresolved and unknown-width places still quarantine the affected suffix. `class_recovery_loader_identity` passes all six cases. This does not yet prove automatic PSM source-manifest ingestion from the runtime/project path, nor provide a stable source coordinate for functions outside every module mapping; P1 remains open.

2026-10-26 P1 acceptance closure: Reconciled the previous open note against section 1.3, which explicitly excludes runtime registration/project integration from this standalone service. The plan's P1 requirement is met by the only supported executable-image adapter (PE), exact supported relocation formulas, stable identities for code RVAs outside the exact byte-region inventory, and a tested non-rebinding absolute fallback when a function has no provider mapping. Strengthened the PE integration case to compare every node anchor, not only one selected occurrence, across both mapped-entry and RVA-gap rebases. The filtered Class Recovery identity run passed both relevant CTest targets; the PE loader-identity target passed all six cases. Future loader implementations require their own equivalent conformance tests.

### P2 — Coherent Global DFG sessions and program access

- [x] Provide paged function metadata, version-qualified graph acquisition, revision-pinned machine-data reads, and bounded raw/value-flow cursors for G02/G05/G08; reject foreign inventory continuations even when service-local revisions match.
- [x] Isolate context-qualified target overlays with independent epochs and residual uncertainty for G03; keep shared default target behavior unchanged.
- [x] Add an explicit move-only graph-body lease with a configurable concurrent-holder limit, revision validation, RAII release, and telemetry coverage. Also add a revision-qualified Global DFG body directory with body-free metadata, a configurable approximate byte-budgeted LRU, coalesced reloads, exact function/revision/source-manifest checks, and zero-budget/eviction tests. Compatibility shared pointers and snapshots remain outside the directory LRU but exported body pins now obey service-wide owner-count and deduplicated unique-byte budgets; retained source inputs remain outside the graph-body budgets.
- [x] Persist checksummed canonical function inputs before Global DFG graph publication when a body store is configured; track opaque per-function locators and reuse records on portable snapshot reload.
- [x] In store-backed Global DFG services, release duplicate `source_inputs_` Low P-code after publication, preserve compact per-function returnability facts, and reload exact revision-checked inputs from immutable records for dependent caller rebuilds and portable snapshots. The no-store compatibility path still retains inputs.
- [x] Publish an explicit query target-environment contract and bind PSM whole-build queries to its service, graph/call, machine-data, and immutable-overlay revisions.
- [x] Verify stale/foreign target environments are rejected and a cancellation callback can re-enter a bounded Global DFG inventory query without inheriting a source lock.
- [ ] Complete bounded PSM whole-build residency. Class Recovery now acquires one Global DFG body through a short move-only lease and detaches the canonical operation/value/memory/call/CFG facts needed by later stages into `FunctionWork`; paged metadata revalidation no longer pins whole inventories. This is an intermediate projection that still retains core records proportional to the corpus. Store-backed Global DFG no longer retains duplicate canonical inputs and reconstructs dependent callers and portable snapshots from exact immutable records; no-store compatibility services still retain inputs. Root body acquisition for `resolve_value_at`, `resolve_call_input`, `resolve_call_output`, and the public `effective_may_read_input` query now happens before taking the service state lock, using exact graph/call-site owner revisions and revalidation after lock acquisition. Public effective-input traversal releases the lock around cold transit-callee reloads, revalidates graph and target revisions, and retries from a fresh target epoch up to a fixed bound. Call-output queries prefetch one exact exhaustive target body outside the lock, retaining at most one body and retrying target selection against publication changes; resident/pinned targets avoid any unlock/relock gap. The recursive call-component index uses body-free function identities and published entry-reachability facts, with sorted sparse call operation IDs only for functions that have call sites. Materialized and paged slices, transparent value flow, nested memory and call-output resolution, tail-stack callers, contextual-access roots and reverse callers, discriminator stale-memory/provenance/context routes, grounded recursive-return SCC proof members, return-relay fallback leaves, and positive reverse-summary cache seeding now use lock-releasing exact-revision acquisition or body-free catalog metadata on the covered paths. Grounded multi-function recursive-return proofs now preflight the aggregate estimated bytes of cold peer bodies against a configurable 128 MiB default and recheck decoded body estimates as members are acquired; the over-budget preflight returns to conservative resolution without loading peer bodies. Compatibility inventory snapshots are bounded to 256 graph bodies and 128 MiB estimated bytes per result by default; publication-time body-free estimates reject over-budget inventories before body loads, with an actual-estimate check after reload for decoder capacity variation. Either limit returns an empty incomplete snapshot. Snapshot handles remain owner-block/byte-accounted in telemetry, and all returned graph handles share hard service-wide owner-count and unique-byte caps; individual inventory results also retain their stricter per-result bounds. These close the covered cold-root, transit-callee, nested-memory, context-search, slice/value-flow, discriminator-context, summary-seeding, recursive-return proof, and compatibility-snapshot paths only; standalone compatibility shared handles now obey service-wide owner-count and unique-byte caps, and a zero-cache regression verifies that a multi-target memory-effect query unlocks for its second cold candidate; other multi-target/effect routes and summary entry points without an active public query lock still need audit. Further compress cross-stage facts, remove reload waits from every remaining locked query path, provide scoped streaming to reduce peak ownership for callers that exceed the configured pin caps, and add broader cancellation/short-lock coverage. The directory budget does not bound all client-held facts or total service memory.
2026-10-28 P2 cancellation follow-up: All cancellation checks made directly by the whole-program build, including probes delegated to semantic-use extraction and spill, now pass through one counted callback. The optional virtual-table metadata scan checks cancellation at target, slot-read, and address-point boundaries and returns a typed error (`cancelled_during_virtual_table_metadata_probe`) instead of silently breaking its loop. Its child/build spans report poll counts and the stage. The Itanium/MSVC/decoy integration fixture cancels once at the first metadata-scan checkpoint and verifies the error and both spans. Focused VERIFY passed, all 14 cancellation-named Class Recovery tests passed, and full Class Recovery VERIFY passed (291 tests: 290 passed, one intentional skip; 5,746 Mermaid diagrams parsed). This closes one cancellation correctness gap only; it does not bound total build memory or close P2.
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

2026-11-02 P2/P10 identity-audit lifetime reduction: The collision sort now captures only a 32-bit lexical prefix per graph node, and after exact duplicate-anchor validation the build releases that prefix array while retaining sorted 32-bit occurrence handles for the later graph-to-symbolic-entry merge. This halves scan-time prefix storage and frees another approximately 76 MiB after the scan for 20 million graph nodes. A focused index test and 10k density telemetry assertions cover exact comparisons, scratch release, and retained ordering/bytes. The first 32 digest bits are only a sort key; exact full-anchor comparison remains authoritative. P2/P10 and L11 remain open pending full stress validation.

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
- [x] Export bounded exact owner-bound stack-frame coordinates for accesses owned by the frame's function, including recursive static layouts; keep the owner in the Global DFG contract and restrict root-local use to the owning activation.
- [x] Add dynamic invocation-qualified stack bindings for escaped stack arguments and recursive activations.

2026-11-04 continuation: Global DFG now creates a query-local `GlobalDfgStackActivationBinding` only after proving an
owner-bound root coordinate, exact call-target closure, graph revisions, established stack-pointer profiles, and the
caller stack delta. Each binding step retains caller/callee function keys, graph revisions, and the call-site identity;
normal CALL translation includes the ABI return-address width, while tail transfer does not. Public query entry points
discard supplied bindings, so callers cannot forge activation provenance. A two-hop A-to-B-to-C test verifies the
composed entry-SP coordinates (`A:-0x20` -> `B:+0x28` -> `C:+0x60`), value provenance, and telemetry. The recursive
same-function test verifies the first exact frame transform and proves that an unclosed recursive memory history
remains partial instead of promoting a nested frame's same-offset STORE. Existing passed-stack-object tests continue
to cover direct, relay, closed-indirect, recursive, and mutual-recursive pointer-argument routes. This closes the
bounded activation-binding item only; it does not provide runtime frame handles or complete recursive/opaque memory
effects, and the broader P4/G07 gate remains open.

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

2026-10-28 P4/G07 route-index scalability follow-up: `bind_memory_state_invocation_routes` previously scanned the
complete canonical relation table once for every stored memory invocation route while looking for arguments at that
callsite. It now makes one additional relation-table pass to build a compact sorted pair index over only call-argument
relations with valid boundary occurrences, then uses binary-searched callsite ranges. The bounded route work is now
that index pass plus sorting and `O(log C + A)` per route (`C` indexed call arguments, `A` arguments at that callsite), rather than
`O(route_count * relation_count)`. An aggregate `class_recovery.memory_state_invocation_binding` span and structured
log report indexed rows, route lookups, candidate rows examined, temporary payload capacity, and strategy. The
`KeepsSiblingCallRoutesToSharedStoreDistinct` regression independently recomputes these counts from the built model
and checks they match, while retaining both guarded call routes and report snapshot verification. Focused VERIFY passed
both registered CTest entries. The index reduces rebinding work but does not complete G07's byte/bit epoch solver,
dynamic stack activation identity, broader lifetime/alias updates, or whole-program resource gate; P4/G07 remains open.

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

2026-10-24 P5 continuation: shared-field-slot type constraints now accept packed observations only when the
complete logical-value-to-physical-memory map is canonical, in-bounds, and identical. The matcher partitions lanes by
their full map and logical value width, so adjacent bitfields inside one access remain separate; it rejects malformed
or unsupported maps, constants, affine arrays, unknown widths, and context-incompatible observations. STORE-to-LOAD
pairs produce directed type-assignability constraints, while same-direction observations remain MAY compatibility;
the pass never creates ExactBits or SameType. Mapping inspection has a deterministic 2,000,000-row cap, separate from
the existing field, candidate, and relation budgets; exhausting it publishes a field_slot_type_constraint_budget
frontier and marks the model incomplete. The PropagatesTypeUseAcrossMatchingPackedFieldCoordinates regression checks
lower-alternative flow to the read, upper-requirement flow back to the stored value, adjacent-lane separation, the
mapping-work frontier, and OTel metrics/logging. Ruleset v33 changes matching behavior without changing schema v51.
The focused type-capability suite and full Class Recovery suite pass, including report snapshot and Mermaid validation.
This closes the packed-coordinate subcase only; pointer-capability variance, polymorphic field-view closure, and general
recursive constraint solving remain open, so P5 is not complete.

2026-10-24 P5 continuation: CarriesPointeeRequirementsAcrossFieldAssignability now checks pointer-effect
constraints over the shared field-slot relation. A stored data-pointer alternative flows forward to the loaded pointer,
while independent read_pointee and write_pointee upper requirements flow backward to the stored value and retain
their capability labels. The test also rejects ExactBits/SameType fabrication and checks aggregate span/log telemetry.
This closes a missing cross-field propagation regression only; pointer-target covariance/contravariance, recursive
constraint solving, polymorphic nested-field closure, and the P5 gate remain open.

2026-10-26 P5 continuation: guarded field-slot type constraints now cross two exact call-projected field hops when
intermediate source rows are unguarded. Every hop must retain an exact receiver-root binding, and relation support
records each call operation, actual, and formal; the outer caller's DNF guard remains on the resulting MAY
 assignability. Guarded intermediate source rows remain unsupported because cross-function guard composition is not
 modeled. `PropagatesGuardedFieldConstraintsThroughTwoCallProjectionHops` checks this route, its provenance, absence of
 ExactBits/SameType, telemetry, and paired reports. The 2026-10-26 follow-up adds bounded reverse demand discovery for
 direct-call ABI register formals and an implicit-entry-port fact when a relay only forwards the formal. The regression
 `DiscoversImplicitAbiFormalForCallOnlyRelay` checks the two call bindings, field projection, telemetry, and paired
 reports. Rule set v39 records this derivation change. Indirect-call relays and unbounded whole-program demand are not
 covered; P5 and its complete gate remain open.

2026-10-27 P5 guarded intermediate projection frontier: the type-slot solver now emits
`guarded_interprocedural_field_slot_type_constraint_unsupported` when an exact projected field ancestry contains a
function-local guard and the complete call-chain guard cannot be composed. The frontier marks the result partial and
preserves field/call provenance without claiming compatibility, `SameType`, or `ExactBits`.
`ReportsGuardedIntermediateFieldSlotProjectionFrontier` covers a guarded writer → guarded relay → reader with paired
reports and telemetry; the focused 17-case regular-type suite and Mermaid validation pass in VERIFY mode. This
identifies and tests the unsupported boundary only; cross-function guard composition and the P5 gate remain open.

2026-10-27 P5 guarded-ancestry soundness: field-slot candidate classification now checks every exact projection
ancestor before admitting a projected row, even when the outer callsite itself is unguarded. A guarded or incomplete
source context can no longer be dropped to create an unconditional STORE/LOAD type relation; the row stays in the
field and regular-type views while a partial `guarded_interprocedural_field_slot_type_constraint_unsupported`
frontier records the missing composition. `RejectsUnconditionalTypeConstraintThroughGuardedIntermediateRelay`
reproduces the prior false relation, and `ProjectsGuardedSharedHelperFieldsWithSeparateContexts` now asserts the
explicit frontier while preserving both caller views. Paired reports were reviewed and updated; all 18 regular-type
graph tests passed in VERIFY and Mermaid validation passed. This closes the unsound-unconditional-projection case,
not general cross-function guard composition or the P5 gate.

2026-10-27 P5 bounded interprocedural guard composition: the field-slot type pass now walks each exact projected
field ancestry and normalizes complete typed DNF routes in the corresponding owner view. Guard atoms compare the
predicate and widths/masks, owner-relative fixed byte coordinates and packed bit mappings, and canonical constants;
non-field symbolic operands remain function-local. A caller route must imply a source route at every guarded hop
before a contextual MAY constraint is emitted. An unguarded, mismatched, unsupported, or incomplete route keeps the
explicit partial frontier, so field evidence remains queryable without inventing compatibility. The regression now
covers `type == 1` writer → `type == 1` relay → reader and a second `type == 2` writer through that relay; only the
matching writer receives directed MAY assignability, both exact call hops are retained, and the mismatch has no
field-slot relation. Paired Global DFG and semantic-model reports visualize both paths. During validation, a sorted
node-directory access bug was found and fixed: stable occurrence handles must use the occurrence-to-row permutation
(`operator[]`), not sorted-row `view()` positions, when reading canonical identities. Focused VERIFY and all 18
`ClassRecoveryRegularTypeGraph.*` cases passed; Mermaid validation is recorded in the execution report. This closes
the exact guarded-field projection case only; affine/array guard operands, unsupported predicate forms, broader
recursive context composition, and other P5 requirements remain open.

2026-10-27 P5 contravariant nested-provenance correction: the regular type graph now normalizes dependency field-row
handles in the same direction as its points-to facts and content occurrences. A focused regression found that nested
write capability constraints correctly reversed pointee nodes, but their `constraint_dependencies` still named the
physical source/destination fields in covariance order. The query now reverses those field handles for write
contravariance and includes the normalized pair in dependency deduplication. The regression checks the parent read
constraint, nested write direction, both normalized field handles and occurrences, capability evidence, telemetry,
and the absence of `SameType`/`ExactBits`. This fixes provenance consistency for represented nested write constraints;
it does not implement the remaining lower/upper structural compatibility solver or complete P5.

2026-10-27 P5 affine scalar-argument field projection: interprocedural field projection now substitutes a callee-local
affine index occurrence only through one exact full-width call-argument relation with the same static callsite,
invocation context, and guard. Distinct callsites therefore retain distinct caller-local indexes even when they share
one callee field observation. Missing or competing mappings withhold the projected field and add a frontier rather than
publishing a foreign function-local occurrence. A sorted relation-handle index is built during the existing call
binding scan, capped at 4,000,000 rows (64 MiB row payload at the cap), instrumented, and released after the projection
worklist. The new two-call Low P-code regression checks the source field, each actual-to-formal mapping, both projected
strides/offsets, no false exact-bits relation, and index release telemetry. This closes the direct-formal scalar-index
projection case only; computed callee-local indexes, multi-route scalar mappings, guard composition, and the P5 gate
remain open.

2026-11-04 P5 guarded affine projection continuation: the bounded guard solver now walks function-neutral AND
contexts by selecting the exact caller-local invocation child for each projected call hop, while retaining and
validating callee-local guard atoms in their own function namespace. A discriminator LOAD may precede the branch
that qualifies the guarded field, so guard-field rebasing matches exact source/call/actual/owner provenance and
canonical byte/bit geometry without claiming loaded-value equality. Affine array guard indexes are substituted at
each hop only through a unique exact full-width scalar ABI binding; missing, ambiguous, mismatched, or unsupported
paths retain an explicit frontier. `ComposesGuardedFieldSlotContextAcrossIntermediateRelay`, the two-hop guarded
projection tests, the unconditional-writer negative case, and the one-/two-hop affine-array guard tests verify
matching constraints, discriminator mismatch isolation, and no cross-index leakage. Six focused tests pass in
both snapshot REWRITE and VERIFY modes; paired report snapshots show the AND-context edges and Mermaid validation
passes. Aggregate solver spans/logs now include bounded counts for locally scoped conjunctions and unsupported
conjunctions, and unresolved field-slot frontiers explain the first normalization failure. This closes the exercised
exact and affine guard-composition cases through two call hops only; broader recursive conjunction shapes,
unsupported predicates, non-exact scalar bindings, general memory-state semantics, and the P5 gate remain open.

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

2026-10-24 G06 transformed-return increment: `GlobalDfgLowPcodeReports.MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes`
now exercises a restricted symbolic equation summary for a two-member A <-> B Low P-code SCC. A member is eligible
only when its CFG is complete and acyclic, every internal recursive continuation consists of one full-width
`INT_ADD` or `INT_SUB` of that exact call's RAX effect and a same-width literal, and each recursive edge has at least
one independent full-width literal `COPY` return after all recursive call blocks are cut. The component solver uses
a bounded monotone grounding fixed point, returns each root member's actual base and transform operation-output
alternatives, and preserves the arithmetic nodes, local guards, certainty, graph revision, and exact recursive-call
provenance. It never folds an expression to a constant or labels it as an exact copy. OTel exposes summary kind,
transform count, fixed-point iterations, grounded-member count, and the bounded outcome. The test compares returned
producer/context sets with `recursive_reference`, checks the component spans, and renders backward/forward traversals.

`MutualRecursiveComputedReturnsWithoutBaseRemainUngrounded` is the negative pair: A returns B's result plus 7 and B
returns A's result plus 11 with no independent return. It exposed a fallback hole where the generic resolver could
present a local arithmetic output as a complete result after the component solver correctly rejected grounding.
The proven closed SCC now returns an explicit partial Unknown with a stable reason before generic fallback, and the
test rejects any fabricated constant or complete transform summary. Both categorized reports pass Mermaid parsing.
The subset remains deliberately narrow: mixed identity/computed routes, general arithmetic, looped/incomplete local
CFGs, open or residual targets, recursive memory equations, shared recursive value/MemorySSA summaries, widening, and
general certificate invalidation remain open; G06 and P8 are not complete.

2026-10-24 G06 transform-chain continuation: the same bounded recursive-return equation proof now accepts an ordered
straight-line sequence of full-width literal `INT_ADD`/`INT_SUB` operations after an exact recursive RAX call effect.
The proof checks the first input against that call's effect, each later input against the immediately preceding SSA
output, and every transform's output slice/definition before accepting the route. Only one continuation block ending
directly in RETURN is supported, so branch merges and local loops remain outside the shortcut. The positive A <-> B
fixture now performs `INT_ADD` followed by `INT_SUB` in both members; queries preserve the final expression producer,
all transform operation references, and the matched callsite, while the recursive-reference oracle agrees on the
producer/context set. The arithmetic nodes are neither folded nor rewritten as copies. The ungrounded arithmetic-only
negative case remains partial Unknown. G06 still lacks mixed identity/computed routes, broader expression operators,
looped/branching equations, recursive memory summaries, a shared value/MemorySSA lattice, widening, and general
certificate invalidation.

2026-10-24 G06 mixed-return continuation: Added a bounded mixed SCC subset where an exact unchanged recursive-return
edge can coexist with the already supported full-width literal ADD/SUB return equations. The solver retains identity
call routes and their complete caller-local predicates separately from each terminal producer's own guard; it does not
conjoin register predicates across recursive activations. A root-to-producer walk enumerates bounded simple identity
paths and emits a partial Unknown at a cycle-closing edge; it caps enqueued path states before allocating more pending
route vectors. The
grounded A <-> B fixture keeps A's base and computed output producers plus B's base and computed producers reached
through A's identity edge, with exact call provenance and MAY certainty on transferred alternatives. The paired
no-base fixture remains partial Unknown. Both tests assert summary telemetry and emit interprocedural reports.
Complete invocation-context widening for identity-only recursive SCCs, incomplete call guards, branching/looped
arithmetic chains, wider operators, recursive memory effects, general value/MemorySSA equations, and certificate
invalidation remain unsupported; G06 and P8 remain open.

2026-10-24 G06 mixed identity-cycle continuation: The mixed return summary no longer abandons every component whose
identity-only subgraph contains a cycle. It enumerates bounded simple root-to-member paths, keeps concrete grounded
base/computed producers reached on those paths, and emits an Unknown at each edge that revisits a member. Each such
frontier retains the exact cycle-closing call provenance and separate invocation guards in resolver order. The query
is explicitly partial with reason `identity_route_cycle_context_widening_required`; it does not imply that finitely
many guards represent all recursive activation depths. An OTel counter records emitted identity-cycle frontiers.
`MixedRecursiveIdentityCycleReturnKeepsGroundedProducersAndFrontier` checks distinct A/B guards, both call references,
producer identities, partial status, and telemetry; its interprocedural report is Mermaid-validated. This remains a
bounded return-query behavior, not a general recursive value or MemorySSA fixed point; G06 and P8 remain open.

2026-10-24 G06 singleton branch-computed continuation: The body-free call SCC index now retains a singleton only
when the pinned call-target snapshot proves an actual self-edge. The component return solver accepts that one-member
SCC and can process multiple mutually exclusive recursive call sites instead of falling back to the one-edge self
solver. GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard has one grounded literal base and two
branch-selected recursive calls whose straight-line RAX suffixes are INT_ADD +3 and INT_SUB -2. It verifies all
three SSA producers, pairwise distinct local branch guards, exact recursive-call and transform provenance, a one-member/
two-edge summary span, and producer/guard agreement with recursive-reference mode. The report traversal is
presentation-capped at three call frames and 512 states; the direct resolver query uses the default policy.
This closes only the bounded singleton branch-call subset. Branching inside a computed post-call expression, local
loops, open/multi-target calls, recursive memory effects, and general recursive value/MemorySSA solving remain open;
G06 and P8 are not complete.

2026-10-26 G06 bit-vector transform continuation: the bounded recursive return equation proof now also accepts
full-width `INT_MULT`, `INT_XOR`, `INT_AND`, and `INT_OR` operations with one same-width literal operand, in addition
to the existing `INT_ADD`/`INT_SUB` forms. It still requires the first value operand to be the exact call-site return
effect, each later operation to consume the immediately preceding SSA output, one acyclic straight-line continuation
ending at RETURN, and an independent literal base for grounding. No arithmetic is folded: resolver alternatives,
traversal, and provenance retain the actual operation nodes. A guarded self-recursive fixture checks two different
transform chains, all intermediate operation/call provenance, distinct branch guards, optimized-versus-reference
producer/guard parity, telemetry, and both traversal directions. Its presentation-only traversal is capped at one
recursive call frame to keep the cycle frontier visible and the report readable. This extends only a proved pure
bit-vector subset; general symbolic expressions, branch-dependent expressions, local loops, open targets, recursive
memory equations, shared value/MemorySSA lattices, widening, and broad certificate invalidation remain unresolved.
G06 and P8 remain incomplete.

2026-10-26 G06 singleton one-call computed return: A singleton recursive component with exactly one self-call site
may now enter the symbolic recursive-return equation solver when the bounded local proof confirms an exact
call-result-to-RETURN transform chain and a separately reachable literal base. Identity-only one-call relays keep
using their existing resolver. `RecursiveReturnValueTransformRejectsGroundedRelayFixedPoint` now verifies the
computed operation and base remain distinct producers, the summary emits its symbolic-equation span, and both
producer identities and guards agree with `recursive_reference`. The report shows the recursive frontier beside
the two finite routes and caps report-only traversal at one call frame to avoid expanding the recurrence. This closes
only the proved straight-line, single-self-call, literal-base subset. A paired no-base fixture verifies that the
optimized query retains an Unknown frontier, the raw reference does not produce a constant, and no complete
symbolic equation is emitted. General
recursive value and MemorySSA solving, arbitrary expressions, open call targets, and loop equations remain open.
G06 and P8 remain incomplete.

2026-10-26 G06 shift-transform continuation: The bounded recursive return equation proof now preserves `INT_LEFT`,
`INT_RIGHT`, and `INT_SRIGHT` as explicit symbolic operations. Their shift-count input may be a narrower constant
than the returned register width, while the value input must remain operand zero and each result must feed the next
operation in the same straight-line continuation. `GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance`
now exercises all three shifts across two guarded recursive routes with 32-bit shift-count constants on 64-bit RAX.
Assertions retain each transform and recursive call in provenance, compare optimized results against the recursive
reference, and traverse through every intermediate output; its report is regenerated by the integration test. This
adds exact shift-expression coverage only: recursive memory equations, wider/branching expressions, loops, and the
shared recursive value/MemorySSA lattice remain open, so G06 and P8 are still incomplete at that milestone.

2026-10-26 G06 recursive-memory continuation: A separate bounded equation solver now covers one exact absolute-range
singleton self-recursion shape with an independent base return and an exact constant overwrite after the recursive
call. It composes the base entry-memory marker with the caller's pre-call state, retains recursive-store provenance,
and keeps a guarded Unknown frontier for recursion without a termination proof. The categorized report and focused
integration assertions verify the seed/overwrite alternatives, call contexts, fixed-point iteration count, and span.
This does not provide branched multi-member memory SCCs, symbolic ranges, variable stores, local loops, general
MemorySSA, widening, or general certification invalidation; G06 and P8 remain incomplete.

2026-10-27 G06 mutual recursive-memory increment: `solve_grounded_recursive_memory_cycle_overwrite_locked` now
recognizes a bounded direct-call cycle of two through 16 members over an exact absolute memory range. Every member
must have a complete acyclic local CFG, one exact singleton call to the next cycle member, an independent guarded
base return, and an exact constant STORE followed immediately by RETURN on the recursive continuation. The root
summary composes its caller-entry route and its own final overwrite, excludes downstream intermediate overwrites,
and retains an Unknown frontier with every cycle call site as provenance. The two-member regression and its new
three-member `A -> B -> C -> A` sibling verify these alternatives and span counts. The latter's [categorized report]
(../../services/global_dfg/tests/reports/memory/ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation.md)
renders all four local DFG/CFGs and the complete call cycle. The component's body-free SCC membership is preflighted
against the configurable `maximum_recursive_memory_component_peer_body_bytes` budget (128 MiB by default); decoded
peer estimates are checked again during acquisition. An over-budget component returns to conservative resolution
before pinning any peer body, with the preflight span/log exposing the estimate, actual bytes, budget, and acquisition
count. Cycle order then follows the already acquired member bodies and exact singleton call edges, without additional
body reloads. This bounded exact-overwrite equation is not a shared
recursive MemorySSA lattice: branched SCCs, symbolic locations, variable or partial stores, local loops, general
widening, and certification invalidation remain open. G06 and P8 remain incomplete.

2026-11-02 G06 branch-selected recursive-memory continuation: the multi-member exact-overwrite solver now also
accepts one post-call CBRANCH when it has exactly two distinct terminal leaves and each leaf stores one exact constant
to the queried absolute range immediately before RETURN. The solver preserves each leaf's complete MAY guard and
adds the branch condition, branch operation, and leaf STORE to the returned alternative's provenance. A new
`A -> B -> A` integration fixture checks two distinct guarded root writes, exclusion of B's overwritten intermediate
write, the remaining unbounded recursion frontier, overwrite/member counters, and logical guard/value parity against
the bounded raw resolver. The raw path retains MUST certainty for an exact terminal store under its complete guard;
the recursive summary deliberately weakens the finite result to MAY while preserving the separate cycle frontier.
Its [categorized report](../../services/global_dfg/tests/reports/memory/BranchingRecursiveMemoryCycleKeepsGuardedOverwriteAlternatives.md)
renders the full three-function call cycle and each local graph. A paired negative fixture has one memory-preserving
branch leaf; it requires the proof preflight to reject SCC acceleration, retains B's 0xB2 store with operation
provenance, and keeps the recursive frontier. Its [fallback report](../../services/global_dfg/tests/reports/memory/BranchingRecursiveMemoryCyclePreservesMemoryOnOneLeaf.md)
shows the same call cycle and the untouched child write. Mermaid validation parses both reports. The solver remains
limited to a straight-line exact overwrite or two exact terminal overwrite leaves: nested branches, joins, and
memory-preserving leaves stay on raw fallback;
symbolic or partial writes, multiple recursive edges, loops, shared recursive MemorySSA, and general summary
certification remain open, so G06 and P8 remain incomplete.

2026-10-27 G06 return-certificate widening regression: `ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent`
now queries its grounded A -> B -> C -> A component after changing C's target set from one closed recursive edge to
that same edge plus a residual unknown alternative. The fresh query advances to the widened target snapshot, restores
an explicit Unknown alternative, preserves all three grounded finite producers, and agrees with
`recursive_reference` on the distinct producer identities. The original report remains a closed-SCC snapshot; a
separate [widened-target report](../../services/global_dfg/tests/reports/interprocedural/WidenedTargetOverlayInvalidatesGroundedRecursiveReturnComponent.md)
shows the retained C -> A candidate and residual-unknown call edge. Focused REWRITE and VERIFY pass, and Mermaid parsing
accepts all 440 diagrams in the 46 interprocedural reports. No resolver fix was needed. This covers only one bounded
return SCC target-epoch invalidation case; general widening, mixed/open recursive equations, and the shared value/
MemorySSA lattice remain open, so G06 and P8 are incomplete.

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

- [x] Spill authoritative fact/context/proof tables under a bounded application-controlled page-working-set policy.
- [x] Spill deterministic rebuildable query postings into a model-owned temporary mapping under per-model and process byte limits.
- [x] Qualify stable node lookup by function content generation and node kind.
- [x] Rebuild deterministic sorted query postings after build and snapshot reload.
- [x] Compact complete generations into a durable table format and release full staging rows before publication. Schema-v49 CBOR table generations now stream into bounded store-owned scratch files; this does not imply columnar row encoding or a hard mapped-page working-set bound.
- [x] Serialize/reload model independently of source-body residency; implement atomic publication.
- [x] Validate malformed/stale inputs and memory/disk budget outcomes.

**Gate:** same semantic queries after all idle graph bodies are evicted; exact provenance reload works; cancellation/disk errors preserve previous generation.

2026-10-24 P10 contract groundwork: Core now defines `ISemanticRowPageStore` and `SemanticPagedRowView<Row>` as the
safe access boundary needed before mapped semantic rows can become evictable. Page leases carry one pinned page,
providers expose configured/current/peak frame counts and cache events, and typed row reads copy values so references do
not escape an evictable frame; rows crossing page boundaries are assembled under the same bounded frame count. Four
Core tests cover the hard capacity, rejection while all frames are pinned, eviction after release, multi-page rows, and
invalid extents. This is API groundwork only: Class Recovery still binds contiguous mmap spans through
`SemanticRowTable`, so no part of the P10 spill gate is checked by this change.

2026-10-24 P10 row-table bridge: `SemanticRowTable<Row>` can retain a checked `SemanticPagedRowView<Row>` and read
individual rows by value. Copy-on-write mutation materializes page-backed rows into an independent vector. Its forward
iterator owns a copy of the current row for each iterator position, preserving multipass algorithms without exposing
an evictable page reference; contiguous `data()`, indexing, and stable-reference access remain unavailable for paged
rows. Core tests exercise dense indexes, boundary-crossing rows, range traversal, binary search, bounded page capacity,
and COW detachment.

2026-10-24 P10 file-page increment: Class Recovery can now optionally place the canonical `SemanticTypeEvidence`
table in a separate temporary file, flush and unmap the writer view, then serve typed row reads from an LRU page cache.
The focused spill integration test uses 16-byte pages and a one-page model cache, reads rows that cross pages, checks
eviction and exact row values, verifies COW and cleanup, and asserts page-policy span attributes. The provider caps
payload residency at 4 MiB per model by default and 64 MiB across concurrently live providers; it rejects pin admission
when it cannot evict a leased frame or reserve process capacity. This is a tested opt-in path for type evidence, not
the general spill policy: other fact/context/proof tables still use contiguous OS-managed mappings, the source row
table's storage option remains disabled by default, and there is no 200,000-function RSS/throughput validation. P10
remains unchecked.

2026-10-24 P10 cross-provider cache follow-up: Page-backed spill files now register weak-owner eviction callbacks in a
process-wide coordinator. When a provider cannot reserve a page frame under the 64 MiB aggregate cap, a rotating
provider scan asks other live stores to evict their least-recently-used unpinned frames; the registry lock is never
held during callbacks, and providers use a nonblocking cache lock to avoid cross-miss deadlocks. Pinned frames remain
ineligible, and the requester still applies its own per-model LRU fallback. The integration regression fills the
64 MiB budget with four 16 MiB pages, admits a fifth provider by evicting another provider's frame, then reloads the
evicted fact and checks cache statistics, spill spans, and file cleanup. This closes the cross-provider admission
failure for reclaimable unpinned frames; pinned-only pressure still returns a bounded resource error. Only the
opt-in `SemanticTypeEvidence` family uses the page store, the temporary build copy can overlap source storage, and
the representative 200,000-function RSS/throughput gate remains outstanding. P10 remains unchecked.

2026-10-24 P10 use-observation page follow-up: `SemanticUseObservation` can now opt into the same typed page store as
type evidence. Both row ranges are aligned into one immutable fact-page file and share one per-model LRU and the
process-wide reservation; enabling a second fact family does not multiply its cache allowance. Query/context/explain
consumers use checked row-copy reads, and snapshot encode/decode keeps its canonical row order and wire format. The
storage-equivalence integration test builds resident and paged models from one graph, compares node views and use-role
queries, round-trips the snapshot, exercises decoded row reads, and checks paging telemetry. This migration covers two
flat fact tables; contexts, proof payloads, other authoritative tables, build-time overlap, and the representative
200,000-function RSS/throughput gate remain open. P10 remains unchecked.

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

2026-10-23 continuation: The generation's dense `SemanticOccurrence` directory now uses the fixed-width
`SemanticRowTable` contract and participates in the combined temporary mapping when the resident threshold is exceeded.
The snapshot JSON remains unchanged, so occurrence IDs, model identity, provenance lookup, and reload compatibility keep
their existing semantics. Copy-on-write edits detach a backed occurrence table, and the storage-equivalence test checks
the row bytes, query behavior, snapshot reload, and that editing a copied directory leaves the published model intact.
This removes one corpus-sized ordinary vector from the model's resident set, but the mapping still delegates page
residency to the OS; hard application-controlled working-set pages, durable compact generations, nested proof/context
payloads, source-body-eviction equivalence, and representative 200,000-function resource measurements remain open.

2026-10-23 continuation: unresolved `SemanticFrontier` facts now use fixed rows plus a shared reason/explanation text
arena in `SemanticFrontierTable`. Occurrence, object-group, context, and half-open bit-range coordinates use explicit
presence markers, preserving valid zero-valued handles and distinguishing an absent range from a malformed one.
The table joins the shared per-model/process temporary mapping during initial build, resume, and query projection;
snapshot decode rebases text ranges as bounded row batches are assembled. Resume can remove one completed worklist's
frontier through copy-on-write without mutating the published generation. Focused validation covers budget rejection,
cancellation atomicity, exact row/text backing bytes, view and occurrence lookup, batch rebasing, snapshot compatibility,
copy-on-write, and bounded OTel count/text-size attributes. This converts the frontier vector and its per-row string
owners, but does not close P10: the mapping remains OS-paged rather than a hard application-controlled working set,
and object/layout, manifest, and nested proof payloads remain outside the spillable tables.

2026-10-23 P10 continuation: `SemanticIndirectCallTargetFactTable` replaces the nested-vector CALLIND target bundle in
`ProgramSemanticModel`. One fixed row retains each call occurrence and flags, with flat ranges for image-read indexes,
operation-level value-flow edges, matched function indexes, and candidate addresses. Candidate addresses store a fixed
offset plus an interned address-space ID, avoiding repeated address-space strings. Every row and payload segment joins
the shared bounded spill mapping, and build, resume, projection, reload, and query-index paths pass the authoritative
table through that policy. Snapshot JSON/CBOR remains compatible with the existing owning fact shape; decoded batches
rebase payload ranges and merge their address-space dictionaries. The spill regression covers exact mapped bytes,
interning, copy-on-write, append rebasing, quota/cancellation atomicity, and view/materialization parity. The
CALLIND integration fixture round-trips candidate entries and the exact local STORE-to-LOAD target route. Focused
storage plus CALLIND tests and full Class Recovery VERIFY pass. This removes indirect-target bundles from the remaining
vector-backed fact families, but does not close P10: object/layout/manifest projections, some nested proof payloads,
hard application-controlled mapped-page residency, source-body-eviction equivalence, and 200,000-function resource
measurements remain open.

2026-10-23 P10 continuation: `ProgramSemanticModel::abstract_regions` now uses `SemanticAbstractRegionTable`, storing
fixed region rows plus one shared text arena for stable identities and interned address-space names. Rows preserve the
region kind, exact optional address, optional function scope, lifetime epoch, and open-world marker; they remain the
authoritative region facts referenced by points-to and escape rows. Build, resume, query projection, snapshot batch
assembly, identity validation, and spill accounting use the compact table while JSON/CBOR snapshots retain the
existing owning region shape. Spill telemetry exposes only bounded row/dictionary/text counts and mapped bytes. The
storage regression covers exact mapped bytes, interning, views, copy-on-write, append rebasing, budget/cancellation
atomicity, and telemetry; a stack-escape integration test now explicitly compares both stack-frame and absolute
global-region rows across snapshot reload. Focused storage and full Class Recovery VERIFY passed, followed by a focused
integration wrapper with Mermaid validation after adding the explicit round-trip assertion. P10 remains open:
object/layout/manifest projections, nested proof payloads, hard application-controlled mapped-page residency,
source-body-eviction equivalence, and 200,000-function resource measurements are not covered by this table.

2026-10-25 P10 continuation: `SemanticFrontierTable` now pages both its fixed unresolved-boundary rows and its shared
reason/explanation bytes through the same per-model/process bounded cache. `get()` and range iteration copy the
selected text into an owning value; the non-owning `view()` rejects page-backed storage so no string view can outlive
an evictable page lease. Telemetry identifies page-backed frontier bytes, and an isolated one-page-cache regression
forces eviction across rows and text while checking zero-valued optional handles, bit ranges, iteration, and file
cleanup. The full spill-family filter passed all eight tests after updating an older assertion that expected a
contiguous view; 21 snapshot-codec/store/publication tests passed and one process-worker-only case was skipped by its
own guard. This only closes frontier paging: the whole-build peak-memory, remaining nested/manifest payloads,
source-body eviction equivalence, durable compact-generation, and 200,000-function RSS/throughput gates remain open.

2026-10-27 P10 query-posting working-set increment: the 17 derived occurrence, caller-context, owner-group, and
stable-identity posting tables now use the shared model/process bounded page cache by default rather than the primary
OS-managed mapping. A `page_back_query_postings` policy keeps an explicit compatibility opt-out. Occurrence and
context lookups now use indexed binary search over checked row reads and return lazy `SemanticRowRangeView` selections;
this avoids linear iterator advancement and prevents result ranges from retaining evictable page frames. Spill span
telemetry reports whether postings are page-backed and the structured event reports their payload bytes. The new
`DerivedQueryPostingsUseBoundedSharedPages` test loads all 17 posting families through a one-frame cache, verifies
exact row values after eviction, and checks cache residency; the public-query storage-equivalence test verifies
binary-search node views and snapshot rebuild. The focused three-test filter passed, including the old explicit
primary-mapping opt-out. This removes query postings from the default primary mapping, but opt-out tables, graph-body
and build staging, disk cache residency, and remaining P10 lifecycle/resource gates are still open; P10 and the overall
Program Semantic Model objective remain incomplete.

2026-10-27 P10 build-residency increment: detached `local_input_reads` are now released immediately after their last
consumer seeds ABI formal demands, rather than remaining in every `FunctionWorkGraphProjection` until final graph
teardown. A lifecycle span/log records source function count, row count, inline vector-capacity bytes, and zero remaining
rows. `ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` now uses a machine-backed entry
read fixture and verifies exact release count, nonzero reclaimed capacity, release ordering, and preservation of field
evidence and scan statistics. The focused seven-case residency suite passes. This is a bounded cross-stage lifetime
improvement; other detached graph families and the representative 200,000-function memory/throughput gates remain open.

2026-11-02 P10 authoritative-table gate closure: Audited every `ProgramSemanticModel` row/arena family against the
default-on page policy and its owning copy-out/lazy-range tests. Fixed rows and variable proof/context/provenance payloads
for occurrences, query postings, type/use facts, relation indexes, fields, memory state, contexts, frontiers, call-target
facts, regions, layouts, object groups, manifests, machine reads, CFG/global identities, tags, and external contracts
all use the shared model/process-bounded page cache after the configured resident threshold. The only directly owned
image-source inventory has explicit limits of 4,096 modules and 256-byte architecture/image/module/address-space
identities; scalar generation metadata is constant-sized per model. Added a regression rejecting an overlong module
address-space identity before it is copied into canonical keys and corrected stale README claims that source-range
text, observed-layout payloads, object-group memberships, or other fact/proof tables still remain in contiguous
mappings. The full Class Recovery VERIFY immediately before this boundary change passed 3/3 CTest targets and 5,894
Mermaid diagrams. Final focused validation passed 18/18 GoogleTests in the main Class Recovery binary and 6/6 in the
separate spill binary (all corresponding CTest targets passed). A direct `cmake --build` attempt outside the repository
wrapper failed because MSVC/vcpkg include environment was not initialized; the documented `build.bat class_recovery_spill`
workflow then built and passed the isolated target. This closes P10's bounded table-working-set gate, not the separate
P2 whole-build residency work or P12 large-baseline RSS/throughput gate.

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

2026-10-23 P10 continuation: Context facts now use fixed identity/scope rows plus flat arenas for UTF-8 predicate text, disjunctive caller-context IDs, typed predicate atoms, DNF route descriptors, and route-conjunctive atoms. Caller alternatives remain separate from path formulas so OR across callers cannot be confused with AND within one guard route. Internal `SemanticContextFactView` reads use string/span views for contiguous storage; snapshot validation, caller guard-field binding, and regular type-graph context matching no longer materialize every nested vector. Owning `SemanticContextFact` values remain the public compatibility shape where a caller needs to compose or return a complete fact. JSON snapshot schema stays unchanged and decode batches rebase every arena. This completed the resident flattening and typed view work; at that point only the fixed descriptor rows were page-backed.

2026-10-24 P10 continuation: Added independent `page_back_context_payloads` policy and moved all five flat context payload segments (predicate text, caller alternatives, typed predicates, route descriptors, and route predicates) into the shared bounded fact-page store by default. `SemanticContextFactTable::view` now copies only the selected ranges when any payload segment is evictable; route descriptors are rebased into the selected predicate interval, and both context and standalone route views retain the copy owner. The contiguous path remains zero-copy. Focused spill coverage checks all six segments are page-backed, payload byte telemetry is exact, owning compatibility reads preserve data, and a returned route survives subsequent cache eviction with a one-page cache. This bounds the context page-cache working set, but OS-managed mapping residency is not a hard process RSS limit. Shared proof-recipe storage, durable compact publication, source-body-eviction equivalence, and 200,000-function resource measurements remain open.

2026-10-23 P10 continuation: `SemanticRelationFact` now preserves producer-grouped support provenance in addition to the legacy flat support union. Each bundle records the source occurrence handles emitted together for one original relation producer; canonical coalescing retains and deduplicates those groups without assigning them AND/OR proof meaning. Fixed-layout relation rows point into flat bundle-descriptor and occurrence arenas, included in range rebasing, copy-on-write, byte accounting, and the shared bounded spill mapping. Snapshot schema v46 serializes both grouped supports and whether group coverage is complete; older schemas retain the flat support union but explicitly mark grouping unknown. When an old schema omits grouping, decoding recomputes the model digest under the legacy identity contract, so persisted memory epochs follow that migrated identity. Stable model identities include grouping only when grouped rows exist. The relation-support storage test covers overlapping producer groups, flat union compatibility, append rebasing, view materialization, legacy uncertainty, and bounds; spill and snapshot tests cover mapping, copy-on-write, round trip, malformed-current-schema rejection, and v45 migration. All Class Recovery CTest targets pass in verify mode, including the full test executable and Mermaid report validation. This is only lossless producer grouping: rule-aware proof recipes/DAG nodes, premise-combination semantics, shared child-proof deduplication, durable compact publication, source-body eviction equivalence, strict mapped working-set bounds, and 200,000-function measurements remain open.

2026-10-23 P10 continuation: Relation derivations now carry stable rule IDs and versions, separate provenance anchors from explicit logical premises, and record premise composition only where the producer supplies an audited premise list. Distinct derivation bundles for the same relation remain OR alternatives; `all_of` applies only within one bundle's explicit premise range. Rule-aware alternatives and premise ranges share the existing flat relation arena and bounded spill mapping, with fixed-width descriptors, range rebasing, copy-on-write, identity hashing, canonicalization, and public non-owning views. Snapshot schema v48 persists rule metadata, provenance, and premises independently. Schema v47's previous implication that provenance anchors were premises is downgraded to unknown; schemas v46 and earlier migrate as unclassified/unknown. Tests cover bundle preservation through canonicalization and spill, premise/provenance distinction, malformed v48 input, conservative v47/v46/v45 migration, snapshot identity, and derivation telemetry. This is a rule-aware recipe layer, not yet a shared recursive proof DAG: premises currently reference grounded occurrence facts, producer coverage is incomplete and unaudited rules remain unknown, and repeated child-proof subgraphs are not deduplicated. Durable compact-generation publication, source-body eviction equivalence, strict mapped working-set bounds, and planning-baseline measurements remain open.

2026-10-23 P10 continuation: The stable operation/value node directory now stores a fixed-width `SemanticNodeIndexRow` per source node and one shared text arena for its digest label and canonical collision-verification material. The directory preserves its existing `(function content generation, node kind, local ID)` lookup key and JSON snapshot shape; internal consumers read short-lived `string_view` rows, while compatibility and codec boundaries can materialize owning values. Row and text segments participate in the existing combined resident threshold, per-model mapping quota, process mapping reservation, cancellation, and copy-on-write path. Focused tests cover deterministic ordering, bounded decoder-batch append, snapshot collision validation, backed lookup, exact payload accounting, cancellation/budget failures, and independent mutation of a copied backed directory. This removes per-node string objects and allocator blocks, but does not implement compact durable generation publication, a hard mapped-page working-set cap, spillable nested proof/context payloads, or the 200,000-function resource gate; P10 remains open.

2026-10-23 P10 continuation: The stable node directory now owns the dense occurrence facts as well as their identity keys. Each row carries function/kind/local-ID identity, dense occurrence ordinal, exact-value/domain memberships, and ranges into the shared digest/collision-material arena; a 32-bit occurrence-to-row permutation preserves constant-time lookup in the original append order after sorting the identity directory. This removes the former separate 24-byte `SemanticOccurrence` row and avoids repeating the identity fields in two fixed rows. The row, text, and reverse-map segments participate in the same bounded spill mapping, with per-segment telemetry and copy-on-write. Snapshot schema v49 stores memberships on canonical node rows and omits the duplicate top-level occurrence array; schemas v20-v48 still decode by joining their legacy occurrence rows to the node directory. Tests cover the row-order permutation, membership edits, mapped bytes, backing and detached reads, v49 round trips, and a reconstructed v48 snapshot migration. This is a storage-layout reduction, not a compact on-disk columnar generation format or a hard RSS cap; nested payload ownership, durable compact publication, source-body eviction equivalence, and the 200,000-function resource gate remain open.

2026-10-23 P10 continuation: Added `encode_compact_snapshot` as a durable schema-v49 CBOR table-container path while retaining JSON for diagnostic/canonical compatibility. The binary container has a fixed format/schema header and a checksummed directory of root-array offsets, lengths, per-table CRC-32 values, and a bounded generation-local dictionary for map keys; its decoder validates directory structure/ranges before the bounded two-pass SAX reconstruction, expands short map-key tokens in each bounded row batch before typed decoding, then validates the embedded semantic schema and exact table-name set. `FileSemanticSnapshotStore` accepts these bytes unchanged and continues to provide whole-artifact SHA-256 identity plus atomic publication. The focused codec integration test compares deterministic bytes, JSON-relative size for a numeric fixture, decode/re-encode equality, corrupted table rejection, fresh-store reload, and semantic model identity after reload. This is table-framed CBOR with compact repeated keys, not columnar row storage: facts remain schema-shaped maps, and serialization returns one bounded complete string. The key dictionary is capped at 4,096 entries, 256 bytes per key, and 1 MiB total; this bounds added encoder/decoder working memory independently of the corpus. Per occurrence, a repeated key costs a 3-6 byte CBOR text token instead of its full CBOR text key; exact end-to-end size and throughput savings at 200,000 functions remain unmeasured. Spillable durable nested fact/context/proof segments, application-controlled mapped-page residency, automatic build-to-store orchestration, source-body-eviction query equivalence, and baseline-scale RAM/throughput measurements remain open P10 gates.

2026-10-23 P10 continuation: Added `IClassRecoveryService::build_and_publish_snapshot` to compose the pinned whole-program build, compact snapshot encoding, and injected `ISemanticSnapshotStore` atomic publication. The result retains only the stable model ID, content locator, completeness flag, function/occurrence counts, and encoded byte count; the model is released before store-side byte verification/publication. The end-to-end test rebuilds from Low P-code, publishes, reloads with a fresh store instance, decodes without graph bodies, and compares model identity, counts, and completeness while checking service/codec/store spans. This closes the explicit build-to-store orchestration path only. The model and complete encoded byte string still overlap during encoding, and the 256 MiB byte cap, map-shaped table rows, durable page access, source-body eviction equivalence, and baseline-scale resource measurements remain open P10 gates.

2026-10-23 P10 continuation: Added an append/patch `ISemanticSnapshotOutput` contract and a streaming compact-CBOR codec entry point. The file store writes one repository-local scratch artifact under its cross-process writer lock, verifies and hashes it in 64 KiB chunks, reserves the exact committed payload size, moves it into a journaled staging generation, and publishes only with the existing atomic directory rename. The codec retains one fixed 64 KiB RAM window, updates table and directory CRC-32 incrementally, and patches its fixed header without rereading the output. `build_and_publish_snapshot` now uses this route, captures the emitted byte count, and drops the model after encoding but before the store hashes/commits the scratch file; the compatibility `encode_compact_snapshot` and `publish_snapshot` APIs remain available. Focused tests compare the streamed bytes and content locator with the compatibility path, verify end-to-end reload and span names, and cover producer failure plus cancellation after staging: the old generation remains readable and the cancelled one is not published. Resource tradeoff: the scratch file may temporarily add at most one configured generation (hard maximum 256 MiB) beyond committed payload quota, and the exclusive repository lock is held through model encoding, file hashing, and commit. Hashing rereads the new file once; byte-for-byte collision verification rereads both files only when a locator already exists. This removes the prior complete encoded string from build-to-publish live memory but adds bounded disk I/O; throughput and peak RSS at 200,000 functions are not yet measured. Row-map encoding, remaining vector-backed manifest/projection facts, application-controlled mapped-page residency, source-body eviction equivalence, and the large-baseline resource gate remain open P10 work.

2026-10-23 P10 continuation: `SemanticMachineDataReadFactTable` now stores static-image read evidence as fixed address/width/permission/relocation/resolution rows and one shared UTF-8 arena for address-space names and optional image-content digests. This avoids a separately allocated `AddressSpaceId` and digest string for every fact and joins its fixed rows and text arena to the same resident/spill mapping used by canonical facts. Build, resume, projection, snapshot reload, deterministic identity, query-posting construction, and snapshot batch append use the table; internal view and occurrence access avoid allocating strings during index and identity scans, while public compatibility reads still return owning facts. OTel exposes row count, text bytes, backed state, and backing bytes without recording image bytes or digest values. The regression covers over-budget/cancelled spill atomicity, exact mapped-byte counts, zero-copy views, append-range rebasing, public fact parity, and copy-on-write isolation. This closes one additional authoritative image-provenance table only; machine-image reads are a bounded evidence family, and vector-backed manifests/targets/object projections/frontiers, application-controlled page residency, source-body eviction equivalence, and the 200,000-function resource gate remain open P10 work.

2026-10-23 P10 continuation: Global static-storage identity facts now use `SemanticGlobalStorageIdentityTable` instead of one owning string/vector object per range. Each canonical row records the stable anchor and collision-verification identity, address space, optional mapped-module identity and RVA, current absolute address, byte extent, relocation stability, and exact source-operation occurrence handles that accessed it. Address-space/module labels are interned, identity text shares a flat UTF-8 arena, and provenance handles share a flat 32-bit segment. Build/resume/projection, query-index spill, stable-reference resolution, snapshot encoding/decoding, identity hashing, and batch append use the table; public boundaries still materialize owning facts and the portable snapshot schema is unchanged. Spill telemetry reports only bounded counts and compact payload bytes, never digest strings or binary contents. Tests cover exact row/dictionary/text/provenance bytes, relocation-stable anchors, complete snapshot row equality, decoded-batch range rebasing, and mixed backing/copy-on-write behavior. This accounts for canonical global-storage identity/provenance facts only; object groups, observed layouts, manifests, some nested proof/context payloads, hard mapped-page residency control, source-body eviction equivalence, and baseline-scale measurements remain open P10 gates.

Resource estimate for this table: at the planning baseline's 500,000 references, unique static-range identities cannot exceed 500,000. On the current x64 layout, a compact row is approximately 72 bytes versus a 200-byte owning compatibility object, an estimated reduction of about 64 MiB in row objects at that worst-case count. Variable anchor and collision-verification bytes remain present; access handles are four bytes each, and repeated address-space/module labels are shared. This estimate excludes string/vector allocator overhead, model-wide text lengths, and peak RSS, none of which have been benchmarked. Internal view scans avoid materializing per-row strings/vectors, but `intern()` currently scans the low-cardinality dictionary linearly, so throughput at high module-label cardinality must be measured. When spilled, temporary mapping bytes equal the compact table segments and are subject to the existing per-model mapping limit; snapshot schema and durable disk size do not grow from this in-memory layout change.

2026-10-23 P10 continuation: Durable CFG-edge identities now use `SemanticCfgEdgeIdentityTable`: a fixed row stores the owning function index, function-local edge ID, stability, and two compact text ranges for the stable anchor and canonical collision-verification descriptor. Stable-reference construction, lookup-index sorting, fallback resolution, snapshot validation, and encoding consume views instead of copying both strings per edge. Decode batches rebase edge text; the existing portable snapshot row shape and digest rules are unchanged. Both row and text segments participate in all five model spill paths and report bounded counts/bytes in OTel. Tests check canonical and fallback rows, exact mapped bytes, budget/cancellation atomicity, append rebasing, copy-on-write, stable-reference relocation, and full edge-value equality after snapshot reload. Focused coverage and the full Class Recovery VERIFY suite passed, including the complete Mermaid report validator. This compacts one more high-cardinality identity family only; the strict mapped-page working-set cap, remaining manifest/object/layout and nested-proof payloads, source-body-eviction equivalence, and 200,000-function performance/resource measurements remain open P10 gates.

2026-10-23 P10 continuation: Client semantic-tag assignments now use `SemanticTagAssignmentTable`: each fixed row stores the semantic-domain ordinal, context scope, evidence strength, and interned tag-name index; distinct tag labels and their UTF-8 bytes live in one generation-local dictionary/text arena. This is an authoritative annotation fact family—the labels are explicitly supplied by clients and scoped to analyzed semantic domains, rather than reconstructed from machine instructions—and its dense row ordinals remain stable for snapshot and API compatibility. All three segments join the five model spill paths, cancellation/budget accounting, copy-on-write, and bounded OTel reporting. Snapshot encoding and decoding use views/batched append but keep the portable `tag_assignments` row shape. Tests verify repeated-label interning, fixed row/name/text mapped bytes, cancellation and budget atomicity, COW detachment, and two distinct-strength assignments surviving a snapshot round trip with one stored label. The focused cases and full Class Recovery `--snapshot-mode=verify` passed, including all registered tests and Mermaid report validation. The interning dictionary currently uses a linear search; typical tag vocabularies are expected to be small but high-cardinality lookup cost is unmeasured. This closes the client-tag storage family only; remaining vector-backed manifest/object/layout projections, nested proof/context payloads, strict application-controlled mapped-page residency, source-body-eviction equivalence, and 200,000-function resource measurements remain open P10 gates.

2026-10-23 P10 continuation: Deduplicated observed-layout shapes now use `SemanticObservedLayoutShapeTable`: fixed shape and slot rows refer to flat object-group memberships, supporting field-row handles, packed bit mappings, affine array strides, and observed machine-use kinds. This removes per-shape/per-slot nested vector objects from the persisted in-memory model while preserving the exact owning shape and snapshot/API representation. Build derivation may still use one staging vector and releases each staged shape as it is compacted; snapshot encoding, model identity, bounded query pages, validation, decode-batch append, and all build/resume/projection/decode spill routes use compact views or rebased segments. Seven segments share the configured mapping and are accounted in bounded telemetry. The focused spill regression checks all seven segment byte counts, packed ranges, strides, kinds, memberships, payload equality, budget/cancellation atomicity, batch rebasing, and copy-on-write; the mega integration snapshot test compares the entire observed shape before and after reload. Full `services/class-recovery/build.bat --test --snapshot-mode=verify` passed 2/2 CTest targets after the final exact-segment and snapshot-equality assertions; the full test executable took 57.47 seconds and Mermaid validation took 28.30 seconds. On x64, the owning field descriptor includes three vector headers, while its fixed compact row stores scalar coordinates and three offset/count pairs; the estimated fixed-row reduction is roughly 56 bytes per slot before allocator overhead, plus about 48 bytes per shape header. This is a layout estimate only; shape counts, transient staging peak, mapped-page residency, source-body-eviction equivalence, and the 200,000-function resource gate remain unmeasured. P10 remains open for vector-backed manifests/object projections, nested proof payloads, a hard mapped-page working-set cap, and baseline-scale validation.

2026-10-23 P10 continuation: `ProgramSemanticModel::object_groups` now uses `SemanticObjectGroupTable`: one fixed row per candidate view plus flat root-occurrence, field, related-view, and current-memory memberships, with exact storage origins encoded through an interned address-space dictionary/text arena. The build staging vector is discarded at `compact()`; indexed reads expose scalar facts and spans, while explicit `get()`/range compatibility paths can materialize owning values. `edit()` thaws a private copy before changing a compact or mapped generation. The shared spill transaction includes all seven segments and uses 85 aligned table slots; it rejects a non-compacted supplied group table before starting a transaction. Snapshot encoding, validation, and decode-batch append preserve the existing portable object-group shape and rebase row memberships. Focused tests cover all segment byte totals, repeated origin-label interning, staged and compact batch append (including nonzero generation-global IDs in a local decode batch), mapped reads, budget/cancellation atomicity, COW isolation, telemetry, and full object-group snapshot equality. The focused spill and static-dispatch regressions pass; the full `services/class-recovery/build.bat --test --snapshot-mode=verify` run passed 2/2 CTest targets after these fixes. The full executable ran 216 cases: 215 passed and one process-quota worker was intentionally skipped; Mermaid validation parsed 4,835 diagrams across 674 Markdown reports. During validation, a local-ordinal check was removed because compact decode batches intentionally preserve generation-global IDs, a test helper was changed to retain an owning group instead of returning a pointer into an iterator cache, and a service scan now collects nested-view links before editing the group table so spans cannot outlive the table generation they reference. P10 remains open for vector-backed function/source projections and remaining nested proof/context payloads, a strict app-controlled mapped-page working-set bound, source-body-eviction equivalence, and 200,000-function resource evidence. Compact rows reduce repeated vector objects and heap blocks, but the corpus-level byte, peak-RSS, and throughput benefit has not yet been measured.

2026-10-23 P10 continuation: Per-function exact source-byte ranges now live in `SemanticSourceBodyRangeTable` rather than nested owning range vectors. One fixed segment row exists for every represented function, including functions with zero exact ranges; fixed range rows retain absolute/RVA coordinates, widths, instruction counts, stability, and offsets into a shared address-space/module/digest arena. Model identity, snapshot validation and encoding, decode batches, telemetry, and all five build/resume/projection spill routes use this table; portable JSON/CBOR source-body rows retain their existing per-function `source_body_ranges` arrays and schemas. Three aligned spill slots (85-87) bring the shared mapping to 88 slots. Tests cover mapped and absolute ranges, empty function segments, decoded-batch rebasing, view/materialization parity, all three backed segments, exact payload telemetry, cancellation/budget atomicity, COW behavior, snapshot reload, and rejecting an RVA inconsistent with the mapped address. The focused spill/provenance wrapper passed 2/2 CTest targets (filtered test executable 0.11 seconds; Mermaid validation 43.71 seconds; wrapper about 196 seconds with dependent rebuild). A subsequent full `services/class-recovery/build.bat --test --snapshot-mode=verify` also passed 2/2 CTest targets: 216 GoogleTests ran, 215 passed and the process-quota worker was intentionally skipped; Mermaid validation parsed 4,835 diagrams across 674 reports. The full CTest time was 58.97 seconds and wrapper wall time was approximately 232 seconds including compilation. This removes one nested-vector/per-range-string allocation family, not the function-manifest vector or its other strings. P10 remains open for the complete function/source manifests, virtual-table/object projections and nested proofs, hard mapped-page residency, source-body-eviction equivalence, and measured 200,000-function resource gates.

2026-10-24 P10 follow-up: Stable model identity now hashes each compact source-body range through its borrowed address-space view and numeric start offset, using the shared mapped-versus-absolute address routine. This avoids constructing a temporary owning `AddressSpaceId` for every range during deterministic identity scans while preserving the canonical framed bytes. The full `services/class-recovery/build.bat --test --snapshot-mode=verify` passed again: 2/2 CTest targets, 216 tests from 50 suites (215 passed, one process-quota worker intentionally skipped), and all 4,835 Mermaid diagrams across 674 reports validated. This is an allocation cleanup around the source-range table; P10's remaining manifest/projection payloads, hard mapped-page working set, source-body eviction equivalence, and 200,000-function measurements remain open.

2026-10-24 P2/P10 follow-up: Replaced repeated linear scans over the staged whole-program function work rows with `FunctionWorkLookupIndex`, a sorted ordinal directory keyed by borrowed address-space/entry/entity identity. Exact function lookup still validates the pinned graph revision, and direct entry lookup returns no body when the address is ambiguous. This reduces each cross-function lookup from O(N) to O(log N) after O(N log N) index construction; at 200,000 functions the x64 ordinal payload is about 1.53 MiB (1.6 MB) before vector capacity/allocator overhead. The existing 10,000-function relay regression now checks aggregate index counts and bounds binary comparisons to 32 per lookup. The full Class Recovery `services/class-recovery/build.bat --test --snapshot-mode=verify` passed 2/2 CTest targets after the change. This is an accelerator only: the whole-inventory `FunctionWork` and revision-guard vectors still accumulate, so P2/L11 bounded working-set requirements, representative 200,000-function RSS/query/reload measurements, and remaining P10 compact projections are still open.

2026-10-24 P2/P10 follow-up: `FunctionWork` now lazily allocates the preserved-stack-pointer call-effect lookup map only when an exact pre-call candidate is observed. Empty functions retain one nullable pointer instead of an inline hash-map object; candidates retain the same `GlobalDfgId` key, input value, and certainty and are released after their last address-expression consumer. Lifecycle telemetry reports populated/empty owners, estimated inline container bytes avoided, allocated map payload, and zero remaining map owners/rows. The 10,000-function relay checks that call-free functions do not allocate maps, and the hidden-sret/RSP fixture checks that a populated map still yields the same MAY exact-bit relation. `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionRelayUsesIterativePointerTransfer:ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate` passed both CTest targets: selected tests in 19.58 seconds and Mermaid validation in 26.52 seconds (46.14 seconds total). This reduces one per-function staging overhead but does not bound the total `FunctionWork` or solve P2/L11; representative-density 200,000-function RSS/query/reload validation and the remaining P10 storage families remain open.

2026-10-24 P2/P10 follow-up: Replaced one `std::vector` allocation per populated function in the temporary access-to-field join with a single append-only `FieldIndexEntry` array. Each `FunctionWork` stores only a base/count pair, and its disjoint range is sorted and searched independently; malformed ranges disable only that function's joins and produce an explicit frontier. The shared array is released after the same final discriminator consumer as before. Compact/release telemetry reports shared row capacity, descriptor bytes, populated slices, per-function vector-header bytes avoided, and zero remaining rows. `ClassRecoveryResidencyTest.FieldAccessIndexUsesCompactRowsAndPreservesObservations` now creates two readers that reuse local access IDs plus a third reader with no memory rows, and verifies both readers' machine operation provenance and the empty slice. The expected x64 inline-row saving is eight bytes per function before allocator-block/fragmentation savings; the flat payload remains proportional to observed rows and vector growth is proportional to that bounded evidence. The focused case is included in the full Class Recovery VERIFY below. This compacts a temporary lookup directory only; P2 whole-program residency, hard P10 mapped-page bounds, and representative 200,000-function RSS/query/reload gates remain open.

2026-10-24 P10 follow-up: `ProgramSemanticModel::virtual_table_metadata` now uses `SemanticVirtualTableMetadataFactTable` instead of one owning vector with nested CALLIND and metadata-read vectors. Fixed fact rows retain ABI schema/result and numeric address coordinates; flat segments hold call-occurrence support, digest-only reads, and address/name/reason bytes. Probe deduplication replaces rows, then compacts superseded payload before publication. The Core contract vocabulary lives in `semantic_virtual_table_metadata.cppm`, re-exported through the existing class-recovery contract, and preserves enum ordinals and the owning JSON/CBOR wire shape. Snapshot decode appends bounded compact batches; all five build/resume/projection/reload spill routes include four new mapping slots (88-91 of 92), bounded telemetry, and copy-on-write behavior. `VirtualTableMetadataFactTableCompactsMergedProvenance` checks merge replacement and payload reclamation; the shared spill regression checks all segments, byte accounting, budget/cancellation atomicity, reads after backing, and COW. Full Class Recovery VERIFY passed 2/2 CTest targets: 217 tests ran, 216 passed, one isolated worker was intentionally skipped, and Mermaid validation parsed 4,835 diagrams across 674 reports. This closes only ABI virtual-table metadata storage; function manifests, remaining nested proofs, strict mapped-page control, source-body eviction equivalence, and the 200,000-function resource gate remain open.

2026-10-24 P2 continuation: The whole-build revision guard no longer retains one owning `FunctionKey` per installed function. Each fixed row stores the exact entry offset and graph revision plus an address-space dictionary ID and an entity-string range into one contiguous arena; final validation compares the full address-space and entity bytes against the revision-pinned reread, so no hash-only identity or collision risk is introduced. The temporary interning map is destroyed before semantic analysis continues. Telemetry now distinguishes fixed-row capacity, retained text/dictionary capacity, source nested-string capacity released, unique address-space count, and the zero dynamic payload after guard release. `ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation` checks exact identity retention and complete release; the 10,000-function relay verifies all entity bytes, one shared address-space name, and that compact rows plus shared text use less estimated capacity than even the minimum source descriptor rows plus their dynamic string buffers. The first focused run exposed a 15-byte small-string-optimization buffer incorrectly counted as a live allocation after `std::string` swap; the release metric now excludes inline capacity. Final focused validation passed both identity and 10,000-function tests together, then passed the scale test again after adding the capacity-saving assertion. This removes one duplicate whole-inventory string/object family only; P2 bounded whole-build residency and P12's representative 200,000-function RSS/query/reload gate remain open.

2026-10-24 P2 continuation: Added a compact-revision-guard identity regression with two functions sharing numeric entry offset `0x730000` in different address spaces (`ram` and `code`). It verifies that the dictionary-backed row identity remains exact, that both address-space labels and shared entity text are accounted for, and that all dynamic payload is released after the guard's final consumer. The multi-space case, module-relative relocation case, and 10,000-function relay passed together (selected CTest target 22.05 seconds). This protects a correctness boundary of the compact identity key; it does not bound the remaining whole-build `FunctionWork` corpus or satisfy the 200,000-function P12 gate.

2026-10-24 P2 continuation: Reworked Class Recovery inventory ingestion so each Global DFG page is compacted as it arrives: exact fixed rows retain entry offset, graph revision, address-space dictionary ordinal, and entity-arena range. The service constructs a temporary `FunctionKey` per row to acquire its graph lease, then releases the source page before proceeding; it no longer materializes the whole `GlobalDfgFunctionInventoryEntry` corpus before graph work. Final source-coherence validation streams a new page at a time and compares exact entity bytes, address-space name, entry offset, and graph revision against the original compact rows, without allocating a second corpus-sized inventory vector. OTel spans/logs distinguish compact capture from exact page validation and expose page peak capacity, compact capacities, source string estimates, row parity, and comparison mode. The 10,000-function relay now checks that source metadata capacity is bounded by one 4,096-row page, that the full source descriptor vector is absent after ingestion, and that compact identity payload stays below the conservative minimum descriptor-row plus observed dynamic-string estimate. The focused relocation/multi-space/10k selection passed, then full `services/class-recovery/build.bat --test --snapshot-mode=verify` passed both CTest targets (Class Recovery tests 57.55 seconds; Mermaid snapshot validation 41.71 seconds; CTest 99.29 seconds). This removes one duplicate corpus-sized metadata representation and the final revalidation vector; it does not bound the still-retained `FunctionWork` projections, the per-function compact guard itself, or the required representative-density 200,000-function RSS/query/reload gate. No disk storage was added, and no throughput or full-build RSS improvement is claimed without a dedicated large-baseline measurement.

2026-10-24 P2 continuation: Unique-space alpha-renaming slots now use one build-local flat arena instead of one retained vector per function. `FunctionWork` stores checked begin/count slices; identity construction and guard normalization resolve only the owning function's slice, preserving isolation when graph-local unique offsets repeat. After graph projections are released, only fixed function-index/slice rows remain; both those rows and the shared arena are freed after guard normalization. Handoff, compaction, and release spans/logs report the storage strategy, slot and capacity totals, positional parity, and zero residual rows/capacity. `ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` checks arena capacity and final release. The focused relocation/10,000-function run and full Class Recovery `--snapshot-mode=verify` passed (2/2 CTest targets; 48.13-second Class Recovery suite and 22.39-second Mermaid validation). This removes per-function slot-vector headers and allocations but does not bound whole-program `FunctionWork`, close P2, or satisfy P12's 200,000-function resource gate.

2026-10-24 P2 validation follow-up: Added `ClassRecoveryIdentityTest.FunctionLocalUniqueSlotsRemainIsolatedInSharedArena`. Its two machine-only Low P-code functions reuse exact `unique` offsets but reverse first-use order; the regression compares stable per-node identities and function content IDs from isolated builds with their identities in a combined build. This verifies the shared arena's function slices preserve the former per-function alpha-renaming semantics. The first test compile incorrectly read stable digests from the dense occurrence value instead of `SemanticNodeIndexTable::view`; corrected it to use the owning compact identity view. Focused identity/residency tests passed, and the complete Class Recovery VERIFY passed 2/2 CTest targets (47.18 seconds tests, 21.60 seconds Mermaid validation). P2/P12 scale gates remain open.

2026-10-24 P2 continuation: Detached Class Recovery graph projections now copy canonical SSA-value fields explicitly and leave `GlobalDfgValue::uses` empty. A repository-wide source audit found no Class Recovery consumer of this Global DFG reverse-use accelerator; local semantic dependencies are read from forward operation/value inputs and PHI relations. This avoids retaining and copying nested reverse-adjacency allocations while preserving the vector member required by the shared contract. Handoff telemetry records the exact source use-reference count and vector-capacity bytes omitted; release telemetry and structured logs report zero retained references/capacity. `ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` compares those counts to the leased source body and confirms field evidence and scan statistics survive. The focused residency test passed, followed by the complete Class Recovery `--snapshot-mode=verify` (2/2 CTest targets; 46.89-second test executable and 21.28-second Mermaid validation). These figures are payload-capacity accounting, not RSS measurements; vector headers, allocator metadata, and overall whole-program `FunctionWork` residency remain. P2 and P12 are still open.

2026-10-24 S1.3 continuation: Added `ClassRecoveryStress.MultipleBackedgePointerPhiPreservesEveryEdgeAlternative` to cover one receiver PHI with an initial entry input and two distinct back-edge input slots. The machine-only fixture checks the loop exit before the field LOAD, then routes the loop body through two pointer updates with different `+0x10` and `+0x20` strides. The test validates each PHI slot against its exact CFG edge, pins the `+0x08` four-byte read, checks conservative field certainty and rejects a must-same-object relation for either computed pointer. Its paired Global DFG and semantic-model reports include backward and forward traversal from the PHI. This adds one previously missing multi-backedge shape; it does not close S1.3's wider PHI/SELECT, duplicate-edge, and fixed-point matrix or the overall mandatory stress plan. Full Class Recovery VERIFY passed after report regeneration: both CTest targets succeeded, including Mermaid validation of generated diagrams.

2026-10-24 P5 continuation: Exact full-width same-function STORE-to-LOAD current-memory alternatives now emit provenance-backed `exact_bits` relations using the `memory_reaching_definition` rule. The projection requires one source fragment, matching 0..N source/memory/load ranges, matching local access context, known route certainty, and no interprocedural hop; unresolved facts weaken accepted edges to MAY. The existing lower/upper type-use solver reruns after these facts exist, allowing a downstream FLOAT_MULT requirement to flow backward through an exact memory round trip. The focused test asserts source/destination ranges, STORE and LOAD supports, propagated f32 upper use, span/log attributes, and paired semantic/raw reports. This is a narrow P5 transfer case only: partial packed ranges, multi-fragment type constraints, cross-function memory-route type transfer, full watcher-based constraint solving, and the rest of the P5 corpus remain open.

2026-10-24 P5 continuation: Added a bounded cross-function type-compatibility pass for exact, full-width, unguarded observations of the same caller-owned field slot. A float-reading helper's upper f32 use now reaches a separate helper's stored value through a provenance-backed MAY `compatible_type` relation; it does not imply that the two runtime values have equal bits or nominal types. The pass uses a deterministic 250,000-candidate cap and 100,000-relation cap, and marks the semantic model incomplete with a dedicated frontier when either limit is reached. Packed/affine fields, constants, unknown widths, and typed guard contexts are excluded. The model rule vocabulary advances to v29; snapshot schema v50 records the new relation rule, preserves v49 decoding, and rejects v50-only rule IDs under a v49 marker. The focused test checks propagated type evidence, absence of exact/same-type claims, schema round-trip/rejection, telemetry, and paired reports. This is a narrow P5 increment, not a full type solver: guarded field polymorphism, read/write capability variance, recursive algebraic constraints, incremental watchers, and the broader P5 corpus remain open.

2026-10-24 P5 bound follow-up: The shared field-slot pass now also caps inspected rows at 2,000,000 (or the lower configured whole-build work limit), counting unsupported/rejected rows as work. This closes a scan-bound gap where candidate and relation caps could still inspect an arbitrarily large rejected suffix. The 250,000 candidate rows are statically fixed at 40 bytes each (10,000,000 payload bytes before vector/allocator overhead), and a one-row synthetic budget test asserts the partial frontier and scan telemetry. After the bound was added, the focused shared-field-slot integration test passed and the complete Class Recovery VERIFY passed both the GoogleTest and Mermaid-validation targets. This bounded field-slot rule remains only one P5 increment; guarded polymorphism, recursive constraints, capability variance, packed/multi-fragment propagation, and the P5 test gate remain open.

2026-10-24 P5 continuation: Complete typed guard contexts now support local exact field-slot type compatibility when at least two distinct values observe the same full-width, un-packed owner-relative slot in the same function and the same complete DNF route, provided the context has no projected caller alternatives. The resulting relation is context-scoped and MAY, and its display guard retains the context predicate; a sibling `type == 2` route cannot receive the `type == 1` route's f32 upper use. Incomplete, malformed, or cross-function typed contexts are rejected; unguarded cross-function behavior and all scan/candidate/relation limits remain unchanged. `KeepsGuardedFieldSlotTypeUseWithinTheExactContext` constructs canonical fact rows to test the matching-route and distinct-route boundary; it is a helper-level test without a Low P-code report fixture. Because this extends derivation semantics under the existing relation rule, the model rule set advances from v29 to v30 while the snapshot storage schema remains v50. The Class Recovery report REWRITE and VERIFY both passed 2/2 CTest targets after the version and derived-fact changes. This is still only conservative local conditional propagation; interprocedural guarded polymorphism and the broader P5 gate remain open.

2026-10-24 P5 continuation: Indirect-call targets retain an intentionally unspecified semantic width (`code_pointer`, width 0), but the type-use solver previously discarded them before exact transfers because it reused that semantic width as the transfer-range width. The solver now carries those two coordinates separately: a known value storage width may validate a complete exact transfer, while every propagated code-pointer evidence row remains unsized. Lower alternatives still move forward, upper requirements move backward, zero-width data pointers remain unresolved, and computed dependencies remain excluded. `PropagatesUnsizedCodePointerEvidenceAcrossExactTransfers` checks both polarities, the negative data-pointer and computed-dependency cases, the absence of nominal equality, and the OTel counter. Rule set v31 records the changed derived-fact behavior; snapshot schema remains v50 because no row encoding changed. This does not implement pointer-target covariance/contravariance, recursive constraint solving, polymorphic nested field constraints, or the complete P5 gate.

2026-10-24 P5 continuation: Exact shared field-slot constraints now distinguish write-to-read assignability from same-kind compatibility. A STORE-side value is the source and a LOAD-side value is the destination of the distinct `type_assignability` relation; lower alternatives propagate only forward and upper requirements only backward. Read/read and write/write observations retain symmetric `compatible_type` constraints because they constrain a shared interpretation without establishing a runtime value transfer. Both relation forms remain MAY type constraints with producer provenance and do not create exact-bit or nominal-type identity. Schema v51 persists the directed relation kind and proof rule, and rule set v32 records the changed inference semantics. A synthetic polarity test and the cross-function memory-slot integration case cover direction and snapshot compatibility. Pointer-target covariance/contravariance, recursive constraint solving, interprocedural guarded polymorphic nested-field closure, and the complete P5 test gate remain open.


2026-10-24 P5 continuation: Added certainty-aware deduplication to the lower/upper type-use worklist. A three-node directed assignability SCC exposed that a MAY edge could return to a MUST-seeded node and create a redundant MAY copy of the same interpretation, context, bound, and capability. The worklist now keys semantic state independently of certainty, retains the strongest known strength, ignores stale weaker queue entries, and reprocesses only when a stronger route arrives. Aggregate OTel span/log metrics expose processed states, candidate transitions, deduplicated cycle transitions, stale queued states, and depth frontiers. `ConvergesDirectionalBoundsAcrossRecursiveAssignabilityCycle` proves lower bounds flow forward, upper requirements flow backward, the cycle closes without weaker duplicates, and an unseeded disconnected SCC creates no evidence; `ReportsFrontierWhenRecursiveConstraintPathExceedsBound` verifies honest incompleteness at the configured depth cap. This validates one finite cyclic transfer case; it does not implement pointer-target covariance/contravariance, regular recursive type constructors, polymorphic nested-field closure, or the complete P5 gate.

2026-10-25 P5 continuation: Repeated unguarded observations of an exact owner-relative field slot now participate in type compatibility even when every observation comes from one function. Previously the shared-slot pass required an unguarded slot to have contributors from multiple functions, leaving two separate local LOADs of one field disconnected when current-memory value flow did not join them. The pass now emits a MAY `compatible_type` constraint over the distinct values, keeps both access operations as support, and propagates lower alternatives and upper requirements while preserving their separate certainty and provenance. It does not infer ExactBits or SameType. `RelatesRepeatedUnguardedFieldReadsWithinOneFunction` checks both polarities, the local-slot telemetry, and the negative identity assertions. Rules v35 records the changed derivation behavior; snapshot schema v52 is unchanged. This closes one local slot-constraint gap only; pointer-target variance, recursive constructor constraints, interprocedural guarded polymorphic nested-field closure, and the full P5 gate remain open.

2026-10-25 P5 continuation: Regular type-graph queries now expose bounded pointee-shape constraints when a `type_assignability` field-slot relation connects represented pointer targets. An upper read-pointee requirement on the loaded value creates a stored-target-to-loaded-target covariant edge; a write-pointee requirement reverses that direction, and mixed mutable use emits both. Each query result retains the relation, both points-to fact indexes, capability evidence, compatible context, weakest certainty, and open-target flags. These query-local constraints do not claim runtime pointer value flow, exact bits, or nominal type equality, and they are not persisted as new model facts; snapshot schema and inference rule set therefore remain unchanged. A dedicated bounded budget caps relation-posting scans, candidate combinations, and returned constraints. Synthetic coverage checks both variance directions, mixed requirements, open-target weakening, sibling-context rejection, upper-bound/capability filtering, telemetry, and budget rejection/truncation. The focused graph tests and full Class Recovery plus Mermaid validation passed (2/2 CTest targets). This exposes one useful recursive-shape constraint layer; it does not solve recursive structural constraints to a fixed point, infer guarded polymorphic nested-field closure, or complete the P5 gate.

2026-10-25 P5 continuation: Regular type-graph queries now identify strongly connected components in the directed pointee-shape constraint graph separately from recursive field-layout components. Opposing read/write requirements label one constraint knot, while a one-way covariance route remains acyclic; neither case fabricates a recursive object-layout edge. The query exposes a distinct per-node component handle and aggregate count, and the span and structured summary log report that count. The SCC pass is iterative and bounded by the already bounded query-local node and constraint counts. This makes recursive constraint regions explicit for a later solver, but does not yet iterate constraints to a semantic fixed point or close polymorphic nested fields. Rule set and snapshot schema remain unchanged because this is a query result derived from existing facts. Focused and full service verification results are recorded in the task execution report.

2026-10-25 P5 continuation: The regular type-graph query now computes a bounded monotone closure of nested pointer-shape equations. It decomposes an existing root pointee constraint only across corresponding field routes with identical owner-relative byte offsets, access widths, logical lanes, and fully equal validated value-to-memory bit maps; affine-indexed slots and malformed maps are excluded. Child constraints retain their root relation plus parent constraint, matched source/destination field rows, normalized points-to memberships, capability evidence, content occurrences, context, and weakest support certainty. Query-local regular variables deduplicate recursive shapes while a separate dependency graph retains every distinct field/support route and an iterative SCC marks recursive equations. Default-query closure work is capped at four times the selected type-constraint budget; packed-map inspection is capped at 1,048,576 rows (16 MiB payload), and budget exhaustion returns an explicit partial reason. Synthetic coverage checks a nested self-pointer equation, full provenance, no invented SameType/ExactBits, rejection of mismatched packed lanes, and a high-fanout work-budget frontier. This closes bounded recursive pointer-shape closure in the graph query, not the general scalar/polymorphic type solver: guarded interprocedural generic instantiation, aggregate non-pointer constraints, affine nested-field closure, and the full P5 gate remain open. Focused and full service validation is recorded in the task execution report.

2026-10-25 P5 work-bound continuation: The lower/upper type-use solver now independently caps relation rows scanned (2,000,000), eligible adjacency relations (500,000), seed evidence rows scanned (2,000,000), distinct certainty-independent states (250,000), and adjacency visits (1,000,000). Each exhausted dimension emits a named frontier at its first omitted occurrence, retains the completed prefix, and marks the model incomplete; spans and one aggregate lifecycle log report the bounds and observed counts. The copied adjacency is capped at 1,000,000 32-bit handles (4 MiB payload), while container/allocator overhead remains implementation-dependent and is not claimed as an RSS limit. Synthetic tests force every cap independently and check prefix retention, frontier identity, and telemetry. This bounds the current type-use propagation phase only; it does not close the wider P5 solver, guarded polymorphic field instantiation, or P10 whole-build residency and measurement gates. Validation is recorded in the continuation task report.

2026-10-25 P5 continuation: A directly projected field read from an unguarded shared helper may now participate in a guarded field-slot type constraint with a caller-local STORE when both have the same complete typed DNF guard, the same caller-owned object view, and an exact full-width receiver `call_argument` relation at that callsite. The emitted STORE-to-LOAD edge remains MAY `type_assignability`, keeps the callsite and actual/formal binding as provenance, and never claims `ExactBits` or `SameType`; sibling callers with different discriminator values remain separate. Guard-formula keys are canonicalized only within the caller function and retain predicate occurrence/edge identity. Transitive guarded projections, guarded source fields in the helper, partial or width-mismatched bindings, and nonmatching formulas remain excluded. The pass bounds its temporary call-binding lookup to 2,000,000 relation rows and 1,000,000 tuples (16 MiB tuple payload), and guard canonicalization to 1,000,000 64-bit tokens (8 MiB token payload); allocator/container overhead is additional, and budget exhaustion marks the model incomplete. `PropagatesGuardedFieldConstraintsThroughASharedCalleeByCallsite` covers two distinct caller guards and reports the explicit call-binding and MAY type-constraint routes. This closes one direct shared-helper case only; generalized guarded instantiation, recursive constraint solving, pointer variance, and the complete P5 gate remain open.

2026-10-24 P10 continuation: `SemanticUseObservation` now supports the same opt-in bounded page store as `SemanticTypeEvidence`. Both fixed-layout fact tables occupy aligned ranges in one temporary fact-page file and share one per-model page-cache allowance plus the existing process-wide cache cap; enabling the second family does not multiply either limit. Class Recovery service queries and node views read paged rows through checked value-returning access, while immutable iteration, COW, query result ordering, and the existing snapshot wire representation remain equivalent. The focused regression compares resident and page-backed role queries, node-view indexes, and encoded snapshots, then decodes and compares both fact families. The first run caught that the new late-added byte counters were omitted by the bounded 128-attribute test capture; reserving the telemetry keys at span start fixed the test-capture visibility while preserving final last-write-wins values. `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent:ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` passed (1/1 CTest target; two selected GoogleTests). This closes page backing only for type-evidence and use-observation rows; remaining authoritative fact families, a strict total mapped-page residency policy across all model payloads, source-body-eviction equivalence, and the 200,000-function resource/throughput gate remain open, so P10 is not complete.

2026-10-24 P10 continuation: `SemanticPendingDependency` cursor rows can now opt into the same shared fact-page file and cache as type evidence and use observations. The source table is copied in bounded cancellable chunks, sealed before readers attach, and then read through copied row values; it does not expose page-backed references to the resume worklist. The focused spill contract test checks a cursor row crossing 16-byte pages, exact row equality, COW behavior, and bounded telemetry. `ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist` enables cursor paging, persists and reloads the partial model, then resumes until the queue drains and completeness is restored. This extends bounded page backing to a third canonical family but leaves other authoritative facts, nested contexts/proofs, build-time source/destination overlap, source-body-eviction equivalence, and baseline-scale resource measurements open. P10 remains unchecked.

2026-10-24 P10 continuation: Added optional bounded page backing for fixed-layout `SemanticPointsToFactRow` memberships. The rows share the existing fact-page file and both cache limits with type evidence, use observations, and pending dependency cursors; their flat support-occurrence arena remains in ordinary mapped storage because materializing a public owning points-to fact needs a contiguous support slice. Service node views, object-group queries, points-to queries, and regular-type graph expansion now use checked row reads and report provider failures through their spans. The focused spill test verifies row equality, common-cache statistics, and telemetry, while the dependency-resume snapshot test checks paged reads after decode and through resumed generations. This closes page backing for one more canonical family, not every authoritative row or nested context/proof payload; source-body-eviction equivalence and 200,000-function resource/throughput measurements also remain open, so P10 stays unchecked.

2026-10-24 P10 continuation: `SemanticEscapeFact` rows now opt into the same aligned fact-page file and shared cache as type evidence, use observations, pending dependency cursors, and points-to memberships. The contract query-index rebuild and public node-view, object-group, and escape-query consumers use checked value reads, preserving page-store diagnostics rather than reaching through paged storage. The low-level spill test checks exact row equality, common-cache statistics, and telemetry; the stack-escape integration fixture forces the option on, queries the global-store escape, reloads a snapshot through the configured page policy, and compares the reloaded query rows. This pages only the fixed escape row family: nested contexts/proofs, other authoritative rows, strict whole-model mapped-page control, source-body-eviction equivalence, and measured 200,000-function resource/throughput remain open; P10 and the overall goal remain incomplete.

2026-10-24 P10 continuation: The five implemented fixed-layout families (`SemanticTypeEvidence`, `SemanticUseObservation`, `SemanticPendingDependency`, `SemanticPointsToFactRow`, and `SemanticEscapeFact`) now use bounded page backing by default after the resident spill threshold; callers can still opt a family out explicitly. Query-index rebuilds and the affected tests use checked row reads, so page eviction cannot leave escaped row references. Aggregate backing telemetry now reports the final category on both the span and lifecycle log, including escape-only paging. The focused `class_recovery` build/test selection passed all four spill, escape, lifetime, and resume cases. This changes the default policy for the five supported families only: other authoritative/nested data, full working-set accounting, body-eviction equivalence, and baseline-scale measurements remain open, so P10 and the overall goal remain incomplete.

2026-10-24 P10 continuation: Fixed `SemanticFieldObservationRow` records now opt into the same aligned temporary fact-page file and shared per-model/process page cache as those five families. Checked field-row reads preserve owning query behavior and COW still materializes an independently mutable resident copy. The low-level spill test checks exact field values, a one-page cache with 16-byte pages, and that bit-map, affine-term, and text payload arenas remain outside the page cache; two guarded-field service integrations assert the field rows are page-backed. This does not bound field payload arenas or the whole model, and other authoritative fact/context/proof families, source-body-eviction equivalence, and the representative 200,000-function resource/throughput gate remain open. P10 remains unchecked.

2026-10-24 P10 continuation: Fixed `SemanticRelationFactRow` records now opt into the same aligned fact-page file and shared per-model/process cache as type evidence, use observations, dependency cursors, points-to memberships, escape rows, and field rows. Contract row views return checked copies so no reference can outlive a page lease; copy-on-write guard replacement materializes an independent row and preserves the source generation. The focused tests cover exact relation-row reads and COW, page-backing opt-out, equivalent resident/paged query identities and representative relation views, and snapshot decode/re-encode equivalence. Relation support occurrences, proof bundle descriptors/premises, and guard/hypothesis/environment strings remain in the primary mapping; this increment therefore bounds only the fixed relation row segment, not its payload arenas or the entire model. Other context/proof families, source-body-eviction equivalence, strict total mapped-page accounting, and the 200,000-function resource/throughput gate remain open. P10 remains unchecked.

2026-10-24 P10 continuation: The durable `SemanticNodeIndexRow` directory and its dense 32-bit occurrence-to-sorted-row permutation can now share the bounded fact-page file/cache. Both lookup coordinates are read by value, so identity views do not retain evictable pages; stable digest and collision-verification text stays in the primary mapping. The resident-versus-paged integration compares every identity row, exercises occurrence lookup and copy-on-write mutation, verifies a per-family opt-out, compares model identity, reloads a snapshot, and checks the new page-byte span attribute. This targets the potentially largest per-node fixed table, but identity text and other context/proof/memory-state payloads remain in the primary mapping, build-time source/destination overlap and whole-model RSS are still not bounded, and the 200,000-function resource/throughput gate remains open. P10 is still unchecked.

2026-10-24 P10 continuation: `SemanticMemoryStateFactTable` now pages both fixed observation rows and its encoded nested payload arena through the shared bounded fact-page file/cache. Its owning `get()` path copies a checked payload range while pinning one page at a time, then decodes the same versioned process-local representation; the public fact and portable JSON snapshot shape do not change. `SemanticPagedRowView` and `SemanticRowTable` now support checked contiguous-range copy-out reads, which also bound temporary copy chunks when a previously paged table must be re-homed. The spill integration checks that both segments are paged, nested alternatives/provenance decode identically, and table COW remains independent; core page tests cover a range crossing multiple pages and reject escaping extents. This bounds the published encoded memory-state arena under the page-cache policy, but decoding still materializes one requested owning fact and allocator/vector overhead remains outside the page payload budget. Context/proof arenas, body-eviction equivalence, end-to-end peak RSS, and 200,000-function throughput/resource measurements remain open; P10 and the overall objective remain incomplete.

2026-10-24 P10 continuation: Fixed `SemanticContextFactRow` descriptors now share the bounded fact-page file/cache and use checked value reads inside `SemanticContextFactTable::view()`. The five referenced predicate/caller/typed-guard/route arenas stay in the primary spill mapping, preserving zero-copy spans into stable generation-owned storage; mutations still detach all segments before editing. The existing authoritative-spill integration verifies page-backed descriptors, mapped nested text, owning `get()`/`view()` behavior, telemetry, and copy-on-write isolation. This pages descriptor rows only; nested context/proof arenas, complete graph-body eviction equivalence, end-to-end peak RSS, and representative 200,000-function throughput/resource measurements remain outstanding, so P10 and the overall objective remain incomplete.

2026-10-24 P10 continuation: `SemanticMachineDataReadFactTable` now pages its fixed image-read descriptors through the shared bounded fact-page file/cache. Checked row copies feed `view()` and the occurrence-only accessor, while the address-space/digest arena remains in primary storage so returned string views retain their existing lifetime. The spill integration checks descriptor paging, text residency, telemetry, owning fact parity, and opt-out to the primary mapping; snapshot encoding remains unchanged. This pages descriptors only: digest/text bytes, manifests, CALLIND bundles, other remaining proof/fact arenas, whole-model working-set bounds, source-body-eviction equivalence, and the 200,000-function resource/throughput gate remain open. P10 and the overall objective remain incomplete.

2026-10-24 P10 continuation: `SemanticIndirectCallTargetFactTable` now pages its fixed CALLIND rows and numeric proof payloads (image-read indexes, value-flow edges, matched function indexes, candidate address coordinates, and address-space dictionary rows) through the same bounded fact-page file/cache. Address-space text remains in the stable primary mapping. Checked views copy only the selected numeric ranges into shared view-owned storage so their spans survive cache eviction without pinning frames; owning `get()` and snapshot values remain storage-independent. The spill integration verifies every numeric segment is page-backed, text stays mapped, copied-view lifetime and exact fact parity, telemetry, and opt-out mapping behavior. This still leaves other authoritative/proof payload families, strict whole-model working-set accounting, body-eviction equivalence, and the representative 200,000-function resource/throughput gate open; P10 and the overall objective remain incomplete.

2026-10-24 P10 whole-gate audit: P10's first requirement remains unchecked: bounded application-controlled residency currently covers twelve selected canonical row/payload families, not every authoritative fact/context/proof segment. The primary mmap still carries field bit/affine/text payloads, relation support and proof bundles, context alternatives/guard atoms, identity and machine-read text, frontiers, abstract/global storage identities, CFG identities, semantic tags, observed-layout/object-group segments, source-body ranges, and virtual-table metadata. `spill_semantic_model_tables` is invoked after semantic facts, model identity, and postings have been built; its 64 MiB threshold therefore controls migration of completed vectors, not peak build staging. The primary mapping is OS-managed, while only selected secondary fact-file segments obey the shared 4 MiB/model and 64 MiB/process page-payload cache. The per-model mapping cap is 2 GiB and the process mapping cap is 4 GiB; the plan's illustrative 200,000-function payload columns alone can total roughly 2.8-4.4 GiB before contexts, fields, and proofs, so actual density and cap suitability require measurement rather than assumption. Existing tests cover page-cache eviction, storage-independent snapshot queries, and a three-function zero-body-cache field/provenance reload; they do not establish representative 200,000-function working set or complete coverage of all semantic query families after eviction. Treat P10 next as a whole-program bounded-fact-store milestone: measure stage and table density; stream or stage all authoritative and nested segments without a corpus-sized duplicate peak; use one explicit build, active-solver, page-cache, and disk budget; and validate cross-family query/provenance equivalence, graph eviction, snapshot reload, cancellation, and disk-limit rollback. Do not mark P10 complete from further isolated row-family paging. P2 whole-build residency and the wider S1/S2/S3/M0-M21 stress gates remain separately open.

2026-10-24 P10 continuation: Field observations now page their fixed rows, packed-bit mappings, and affine address terms together. Semantic relations now page their fixed rows, support-occurrence union, rule-aware producer-bundle directory, and flattened premise/provenance occurrences together. Guard/hypothesis/environment text stays in the primary mapping so existing generation-stable string views remain valid. Paged field/relation views copy only the selected numeric ranges into shared view-owned vectors; they do not pin source frames, and relation views retain an explicit absolute arena base for proof bundle ranges. The focused spill regression verifies exact packed and proof payload values, view lifetime across single-frame cache reuse, page telemetry, text residency, and opt-out parity. `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` passed (1/1 CTest target). This corrects the preceding inventory for these numeric field/relation segments only. Context guard arenas, identity and machine-read text, frontiers, abstract/global storage identities, CFG identities, semantic tags, observed-layout/object-group segments, source-body ranges, virtual-table metadata, build-time duplicate staging, graph-body eviction, and representative 200,000-function resource/throughput measurements remain open. P10 and the overall objective remain incomplete.

2026-10-24 P10 continuation: `maximum_occurrences` is now checked in `compact_graph_handoff` before detaching the next whole-function `FunctionWork` projection. Strict mode fails at the boundary; partial mode retains the prior complete-function prefix and records an `occurrence_budget` frontier. Handoff telemetry reports accepted occurrences, the rejected graph's occurrence count, and whether its projection copy was avoided. This closes a concrete staging over-retention path but does not establish a byte-accurate peak or whole-model residency bound: nested capacities, source body/cache residency, solver workspaces, all fact/proof arenas, graph reload equivalence, and baseline-scale measurements remain open. P10 and the overall objective remain incomplete.

2026-10-24 P10 continuation: Graph-projection release telemetry now reconstructs a tracked staging-capacity subtotal from its disjoint CFG-block, memory-access, and remaining graph-vector estimates, then adds the still-resident `FunctionWork` descriptor capacity and shared unique-storage alpha-slot arena. The release span/log expose each term and the aggregate; the focused residency regression checks the arithmetic. This is diagnostic capacity accounting only: it excludes dynamic strings, allocator metadata, shared guard-route payloads, Global DFG source-body/cache residency, and semantic-model tables, and therefore is neither a configured byte limit nor an RSS bound. Peak staging enforcement, complete fact/payload coverage, source-body-eviction equivalence, and representative 200,000-function resource/throughput measurements remain open. P10 and the overall objective remain incomplete.

2026-10-24 P10 continuation: Build policy now carries a persisted `maximum_estimated_graph_projection_bytes` field (4 GiB default). Before copying each source graph into `FunctionWork`, Class Recovery estimates fixed graph rows, nested vector elements, and copied string contents retained by that projection, then checks the whole-build running subtotal. Strict mode fails at the boundary; partial mode keeps only the prior complete-function prefix and records `graph_projection_budget`. The span/log report accepted payload and text subtotals, the rejected candidate estimate, the configured cap, and the projection copy avoided. Snapshot schema v52 and policy digest v2 include a nonzero cap; setting the field to zero explicitly disables this individual cap and keeps the v1-compatible policy digest, matching manifests produced before the field existed. This is an enforceable cap on the estimate's tracked payload, not on allocator slack, shared typed-guard alternatives, source-body residency, active solver memory, or process RSS. The 4 GiB default is an initial guardrail whose effect on the representative 200,000-function fixture is not measured. Full P10 table/page coverage, end-to-end working-set enforcement, source-body-eviction equivalence, cancellation/disk rollback integration, and baseline-scale resource/throughput validation remain open.

2026-10-24 P10 estimate correction: The pre-copy detached-graph estimate now includes copied string contents from function/source identity, address-space names, guard expressions, call-site IDs, machine profiles, and source-body range digests, in addition to fixed rows and nested-vector elements. A separate string-payload subtotal is exposed on handoff spans and warning/lifecycle logs. `ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy` uses a long custom address-space name to ensure string-bearing storage rows contribute to the estimate. The estimate still excludes allocator slack and shared immutable typed-guard alternatives and remains a tracked-payload guardrail, not whole-process residency enforcement. Whole-model page coverage, staging/model peak overlap, body-eviction equivalence, and baseline-scale resource/throughput measurements remain open.

2026-10-24 P10 early-release increment: `FunctionWorkLookupIndex` now releases its sorted ordinal vector and non-owning work span immediately after `bind_memory_state_invocation_routes`, its final semantic lookup. It preserves the indexed-function count and lookup/comparison counters for final build telemetry. `GraphProjectionsAreReleasedBeforeGuardNormalization` checks the release occurs before later graph teardown, accounts for nonzero ordinal capacity, confirms no rows remain, and verifies final indexed-function telemetry remains available. At the planning baseline this vector is about 1.53 MiB (1.6 MB) on 64-bit builds, excluding allocator overhead. This is a bounded last-consumer improvement and does not close whole-model fact staging, spill working-set, or baseline measurement gates; P10 and the overall objective remain incomplete.

2026-10-25 P10 continuation: Added `page_back_value_relation_indexes` as a bounded spill family for points-to support occurrences, exact-value group headers/members, and semantic-domain headers/members/rule codes. These six fixed/numeric segments now share the model's fact-page file and the existing per-model/process page-cache budgets; a family opt-out keeps all six in the primary mapping. Added `SemanticRowRangeView` so resident/contiguous ranges remain zero-copy while page-backed ranges retain the source descriptor and copy at most the currently traversed row into each iterator. This avoids an unbounded range-sized temporary when one exact group or semantic domain contains many members; it does not pin an evictable page frame. Snapshot validation now reads page-backed group/domain headers through checked `read()` results, and tag-overlay construction follows the same rule. The bounded span capture reserves late virtual-table metadata and the `spilled` marker up front so final values remain observable under the 128-attribute test cap. `ClassRecoveryQueryIndexSpillTest.*` passed (7 GoogleTests, 1 CTest target) after a first run exposed the displaced `spilled` test attribute; `CoreSemanticPageAccessTest.SemanticRowRangeViewKeepsPageCopiesAliveWithoutPinningFrames` passed after the final lazy-view implementation. C++ module-interface rebuilds took several minutes because consumers were invalidated; the initial lazy implementation also required qualifying the imported `SemanticPagedRowView` type before Core compiled. This adds a thirteenth selected page-backed family, not a whole-model memory bound: the OS-managed mapping can still become resident, row-by-row traversal cost has not been benchmarked, build-time source/destination overlap remains, and other manifest/context/proof payloads still reside outside the bounded cache. Snapshot/source-body-eviction equivalence and the 200,000-function RAM, disk, and throughput gates remain open; P10 and the overall objective remain incomplete.

2026-10-25 P10 source-body range paging: `SemanticSourceBodyRangeTable` now pages its fixed per-function membership rows and exact range-coordinate rows through the shared bounded fact-page file/cache by default. Its address-space/module/digest text arena remains in the primary mapping, preserving `source_body_range()` string-view lifetime. `page_back_source_body_ranges=false` retains the rows in primary mapped storage. `ClassRecoveryQueryIndexSpillTest.SourceBodyRangeRowsUseBoundedPageCache` covers multi-range functions, an explicit empty function range, page eviction/reload, stable text views, exact owning values, policy telemetry, opt-out storage, and file cleanup. The focused Class Recovery build passed, and all nine `ClassRecoveryQueryIndexSpillTest.*` cases passed. This extends paging to a fifteenth selected fixed-row/payload family; it does not close P10, whose remaining whole-model build/staging budget, additional manifest and proof families, graph-body eviction equivalence, disk/cancellation integration, and 200,000-function resource/throughput gates still require evidence.

2026-10-25 P10 continuation: `SemanticAbstractRegionTable` now page-backs fixed region rows and address-space descriptors; `SemanticCfgEdgeIdentityTable` page-backs fixed edge identity rows; and `SemanticTagAssignmentTable` page-backs assignment rows and interned-name descriptors. Their text arenas remain in the primary mapping to preserve stable string-view lifetimes. Checked row reads now handle page eviction in the three contract tables, including semantic-tag lookup during copy-on-write append and abstract-region address-space interning/rebasing. The combined spill regression is extended to assert page-vs-text storage, exact row values, failed budget/cancellation atomicity, and telemetry-ready family state. This advances the selected page-backed count from fifteen to eighteen; it does not complete P10 or the overall Program Semantic Model goal. Build/test and the remaining whole-model residency, snapshot/reload, graph-body-eviction, and 200,000-function gates are pending.

2026-10-26 P10 continuation: `SemanticFieldObservationTable` now pages guard and client-hypothesis text with its fixed rows, packed-bit mappings, and affine terms; `SemanticRelationFactTable` pages guard, hypothesis, and environment-contract text with its relation/proof segments. The aggregate `is_backed()`/`is_paged_backed()` contracts account for every populated segment, preventing spill from treating a row-only mapping as a complete fact family. Paged `view()` results copy only the selected strings into their shared view owner, so returned string views remain valid through shared-cache eviction; resident and contiguous-mapping reads stay zero-copy. The spill span reports complete page-backed family state and structured logs include the text-byte totals without expanding the bounded span-key set. Tests force text eviction with a one-page cache and separately verify the non-paged opt-out mapping preserves field guard/hypothesis and relation guard/hypothesis/environment strings. The focused `class_recovery` wrapper passed both registered test executables, and the two direct spill regressions passed 2/2 after fixing a missing opt-out text binding found on the first direct run. Snapshot payload shape is unchanged. This closes field/relation text residency only; whole-model P10 residency, all planned snapshot/reload/failure gates, graph-body eviction equivalence, and representative 200,000-function resource/throughput validation remain open, so P10 and the overall PSM objective remain incomplete.

2026-10-25 P10 continuation: `SemanticGlobalStorageIdentityTable` now page-backs fixed range rows, interned address-space/module descriptors, and flat access-operation occurrence handles through the shared bounded fact-page cache; stable anchor, canonical collision-preimage, and label text remains in the primary mapping. A returned page-backed identity view owns a copy of only its access-handle range, so subsequent page faults cannot invalidate its provenance span. `AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` checks the page-vs-text policy, exact value equality, COW after spill, retention across later page reads, family telemetry, and failed budget/cancellation atomicity. The sibling CFG/tag test only checks the families it actually supplies; its earlier global-storage assertion was corrected after its spill helper was found to pass a null global-storage table. The bounded page-family summary slot is now reserved at span creation, before its expanding per-family attributes. The focused wrapper passed both affected tests, all nine `ClassRecoveryQueryIndexSpillTest.*` cases passed, and `git diff --check` passed. This advances selected page-backed fixed-row/payload families from eighteen to nineteen. It still does not provide a whole-model RSS bound: text, several remaining object/layout/ABI fact arenas, build-time staging overlap, graph-body reload equivalence, disk-failure transaction tests, and measured 200,000-function resource/throughput gates remain open, so P10 and the overall objective are incomplete.

2026-10-25 P10 continuation: `SemanticObservedLayoutShapeTable` and `SemanticObjectGroupTable` now page-back their fixed scalar/header rows by default, with independent opt-out flags. Their flat layout slots, bit mappings, strides, value-kind rows, membership ranges, origin dictionary/text, and other view-backed payloads remain in the stable primary mapping so returned spans and strings keep their established lifetime. The combined spill regression verifies exact owning and view values after eviction, header-vs-payload placement, page-family telemetry, and stable spans after subsequent row reads. A separate two-configuration test disables each flag independently and verifies the sibling table remains page-backed while both preserve exact values. The first default-path run exposed that the page offsets were reserved but the row-copy phase omitted these two segments; dedicated copy stages were added. Both focused tests and all ten `ClassRecoveryQueryIndexSpillTest.*` cases pass. The selected page-backed family count is now twenty-one. This remains incremental storage coverage, not a whole-model RSS bound; nested payloads, broader manifest/proof tables, build-time staging overlap, graph-body eviction equivalence, disk-failure rollback, and measured 200,000-function RAM/disk/throughput gates remain open. P10 and the overall objective remain incomplete.

2026-10-25 P10 continuation: ABI virtual-table metadata now uses bounded page backing for its fixed candidate rows, CALLIND support ordinals, and image-read provenance rows. ABI names, unresolved explanations, address-space labels, and digest strings remain in the stable mapped text arena; `SemanticVirtualTableMetadataFactTable::get()` performs checked page copy-out and materializes an owning fact. The default-on `page_back_virtual_table_metadata` option can be disabled independently. Spill tests verify page-vs-text placement, exact values after backing, failed-budget and cancellation atomicity, the family telemetry summary, and the opt-out while layout/object-group paging remains enabled. The focused two-case CTest passed and all ten `ClassRecoveryQueryIndexSpillTest.*` cases passed directly. This raises the selected fixed-row/payload family count to twenty-two; whole-model RSS and the remaining P10 scale/snapshot/eviction gates remain open.
2026-10-25 P10 continuation: `SemanticObjectGroupTable` now also pages its four flat numeric membership arenas (root occurrences, field indexes, related object-group IDs, and memory-state fact IDs) alongside the already paged headers. `SemanticObjectGroupStorageView` exposes these ranges through `SemanticRowRangeView`: contiguous generations remain zero-copy, while page-backed queries fetch one membership value at a time without retaining cache frames or materializing an entire potentially large membership list. Origin address-space and text segments remain mapped for stable string views. The independent `page_back_object_group_memberships` option, exact payload telemetry, eviction-safe retained views, and opt-out parity are covered by the spill regression. This extends an existing one of the twenty-two selected table families; it does not increase the family count or close P10's whole-model RSS, snapshot/eviction, disk-failure, and 200,000-function scale gates.
2026-10-25 P10 continuation: observed-layout shape headers and all six flat numeric payload arenas (field rows, object-group memberships, supporting-field memberships, packed-bit mappings, affine strides, and value kinds) now use a default-on bounded page policy independent of the header policy. `SemanticObservedLayoutShapeFactView` and nested field facts use lazy `SemanticRowRangeView` selections, so previously returned ranges retain page-source descriptors but never pin frames or allocate a range-sized copy; contiguous storage remains zero-copy. Spill integration checks exact payload bytes and owning values after eviction, retained packed/stride/kind ranges, and independent header-versus-payload opt-outs. The payload segments remain part of the same observed-layout family, so the selected family count stays twenty-two. Whole-model residency, graph-body eviction equivalence, disk-failure rollback, snapshot matrix, and 200,000-function resource/throughput measurements remain open.
2026-10-25 P10 observed-layout payload validation: a serial Core build and `SemanticRowRangeViewKeepsPageCopiesAliveWithoutPinningFrames` passed; all ten `ClassRecoveryQueryIndexSpillTest.*` cases passed; and all six snapshot codec/publication tests passed, including the compact binary directory and end-to-end generation publication cases. The build exposed and fixed two consumers that still required `span`: snapshot bit-mapping encoding and semantic model identity hashing now iterate immutable ranges directly. This proves the changed contract compiles through its snapshot and identity consumers and preserves these focused checks, but it is not the full snapshot/reload matrix or whole-model scale gate. Whole-build staging/peak memory, remaining unpaged payloads, graph-body eviction equivalence, disk-failure rollback, and 200,000-function resource/throughput measurements remain open; P10 and the overall goal remain incomplete.
2026-10-25 P10 spill-copy working-set increment: page-cache fact files now use bounded positioned file writes instead of mapping the entire file writable during migration. Resident source rows are written directly in chunks capped at 1 MiB; if a source segment is already page-backed, one bounded row-range copy is tracked separately. A child span records required/copied bytes, writer mapping bytes, chunk limit, and explicit copy-buffer peak. Disk payload limits and the later per-model/process page-cache limits are unchanged; OS file-cache residency and earlier semantic-model staging remain outside the hard application-controlled budget. At the planning baseline, if page-backed payload is near the plan's 2.8–4.4 GiB estimate, the design removes that much writable process mapping during this stage and issues roughly 2,900–4,500 1-MiB writes, while leaving disk bytes unchanged; this is an estimate, and sequential I/O may be slower than mapped memcpy. The focused spill test asserts zero whole-file writer mapping and the telemetry values. Measured RSS/throughput, full peak-build budget enforcement, remaining text/proof families, graph-body eviction, disk-failure rollback, and the 200,000-function baseline are still required; P10 remains open.
2026-10-25 P10 spill-copy writer validation: the serial Class Recovery build passed the focused observed-layout/global-storage spill test, and all ten `ClassRecoveryQueryIndexSpillTest.*` cases passed. The new copy-stage span reports the actual writable mapping size (zero for the streamed fact page), the 1 MiB chunk limit, copied bytes, and explicit read-range buffer peak. The direct writer keeps all file-backed reads, LRU eviction, copy-on-write, cancellation and snapshot reload tests green. This is focused behavioral evidence only; it is not a measured process RSS, file-cache, or throughput result, and does not close the end-to-end P10 gate.

2026-10-25 P10 spill-copy boundary validation: `ReclaimsPageFramesAcrossLiveProviders` now reads values at and beyond the 1 MiB raw-write boundary and the final row of a 16 MiB fact segment, checking a row-specific provenance ordinal so incorrect chunk offsets cannot pass by preserving only the first row. It also confirms copy telemetry reports the multi-chunk byte volume. The serial focused CTest and all ten spill tests pass. This validates data integrity across chunk offsets plus bounded page eviction/reload, but does not measure file-cache/RSS or throughput, and leaves the full P10 gate open.

2026-10-25 P10 fan-in/report scale increment: the 100,000-callsite shared-handler stress test is now an ordinary CTest case and its paired Global DFG/semantic-model reports render through checked page-backed row reads. The semantic report remains sampled and the raw graph shows the handler's local graph rather than expanding all callsites; assertions still cover every callsite's argument relation and invocation context. The snapshots were reviewed and updated only for the current model identity and rules-v36 version. VERIFY passed the selected test in 15.52 seconds. A separate live-process measurement sampled a 1,349.9 MiB peak working set over 550 samples for this fixture. This workload has 100,000 calls spread across 1,000 caller functions, not 200,000 functions; it is useful fan-in evidence and cannot satisfy or be extrapolated as the representative whole-program baseline. P10 remains open pending whole-model staging/residency bounds, durable graph-body eviction equivalence, transaction failure coverage, and measured 200,000-function RAM/disk/throughput gates.

2026-10-25 P10 continuation: `SemanticImplicitEntryPortFact` now has an independent default-on bounded fact-page policy, is included in all five production spill/reindex/resume paths, and is restored under the current service policy after snapshot decode. Its stable address-space dictionary remains in the ordinary mapping. A direct spill regression checks exact bytes, vector-capacity release, eviction/reload, family-summary telemetry, and the primary-mapping opt-out. The symbolic untouched-register integration test now forces a real spill before checking the round-trip, and the 200,000-function low-density fixture asserts all 199,999 caller ports are page-backed. The first broad regression run exposed a bounded-span attribute displacement; the two per-port span keys were removed in favor of the pre-reserved aggregate family summary, while structured logs retain the byte counters. The corrected spill/snapshot/publication/integration filter passed 18/18 and the 200k test passed VERIFY in 170.76 seconds. This brings the selected page-backed family count to twenty-three, but it is not a representative-density peak-RSS or throughput measurement. Remaining unpaged manifests/text/proof payloads, whole-build staging budgets, graph-body eviction equivalence, disk-failure generation preservation, the snapshot matrix, and the representative 200,000-function resource gate keep P10 and the overall goal open.

2026-10-25 P10 profile-overlap reduction: detached graph-backed passes previously coexisted with a second deep copy of each function's ABI/effect profile in `SemanticFunctionManifest`. Profile ownership now transfers to the dense manifest row only at graph-projection release, after the final graph-backed consumer. The release checks matching function identity and reports transferred nested vector capacity; the 200,000-function fixture asserts exact ABI profile preservation for sampled rows and checks aggregate transfer counters. VERIFY passed for the 200k fixture in 412.62 seconds and for the inspectable ABI/effect-profile snapshot test in 0.16 seconds. The 200k fixture counted 305,600,000 bytes of duplicate nested profile vector capacity avoided; measured peak was still about 5.84 GB working set, with no controlled before/after RSS attribution. The final model still stores profiles per function. This trims transient overlap only and does not close whole-model memory, remaining unpaged manifest/proof payloads, build staging, disk/cancellation rollback, source-body eviction equivalence, snapshot matrix, or representative RAM/disk/throughput gates. P10 and the overall objective remain incomplete.
2026-10-25 P10 manifest-profile interning: `SemanticFunctionManifest` now retains ABI and machine-effect payloads through optional-like copy-on-write shared references. Build projection release and snapshot decode use model-local content interners, bounded to 64 exact-hash candidate comparisons and confirmed by full profile equality; the lookup indexes are released after attachment. The portable snapshot representation and profile value comparisons are unchanged. The 200,000-function VERIFY fixture carries one repeated ABI profile and no machine-effect profile: input nested profile-vector capacity was 305,600,000 bytes, unique retained capacity 1,528 bytes, and duplicate capacity avoided 305,598,472 bytes across 199,999 reuses. Focused profile/copy-on-write/collision and profile snapshot tests passed; the 200k test passed in 435.54 seconds. Peak semantic-build memory still measured 6,027,763,712 private bytes and 5,781,000,192 working-set bytes, without controlled RSS attribution to this optimization. High-diversity profiles, complete bounded fact coverage, overall build/solver residency, source-body eviction equivalence, transaction rollback and whole-program RAM/disk/throughput gates remain open; P10 and the overall goal remain incomplete.

2026-10-26 P10 machine-data aggregation increment: `semantic_module_for_address` now binary-searches the canonical address-space/load-base order, and digest-only machine-data rows are grouped into module index ranges in linear passes instead of rescanning every region and relocation for every module. Temporary storage is bounded by O(M) module descriptors/ranges, where M is capped at 4,096; the fixed arrays plus identity-view hash index are estimated below 0.5 MiB at that limit on 64-bit builds before allocator overhead. No per-row payload is duplicated, no persistent RAM or disk footprint is added, and the published `SemanticProgramDataManifest` vectors are still resident. At M=4,096 and up to one million rows in each inventory family, the former module aggregation alone could inspect about 8.2 billion row/module pairs; the replacement inspects each row once for association plus the required digest pass. Address mapping changes from O(N*M) scans to O(N log M). The maximum-module regression validates ownership, counts, unresolved coverage, boundaries, and telemetry across 4,096 mappings. Focused `class_recovery_loader_identity --test` passed all registered cases. This reduces repeated work but does not page or compact the machine-data manifest itself and does not close P10's whole-build residency, snapshot/failure, source-body eviction, or 200,000-function resource gates.

2026-10-26 P10 machine-data manifest storage increment: region digests, relocation equations, and per-module coverage identities now use `SemanticProgramDataRecordTable` fixed rows plus one flat text arena per family. The shared spill path pages all six row/text segments by default, accounts them against the existing per-model/process page-cache and spill limits, checks cancellation during bounded 1 MiB copy chunks, and supports a `page_back_program_data_manifest=false` primary-mapping policy. Public reads, validation, identity hashing, and snapshot encoding materialize the same owning facts; the portable snapshot schema and model identity are unchanged. Builder assignment releases each staging fact's variable strings after copying them into the canonical arena, reducing duplicate string residency during conversion, but the sorted staging vectors, compact row tables, and growing text arenas still overlap; this is not a hard whole-build memory bound. A direct spill regression checks exact facts after eviction and verifies failed/cancelled spill leaves facts resident; the relocation-normalization integration test checks page-backed versus primary-mapped identity parity and snapshot round-trip. One initial focused run exposed stale report snapshots for the current Global DFG inventory digest version and one displaced span attribute; snapshots now differ only at the current digest field, and detailed byte counts moved to the structured spill log while the bounded span keeps the family flag/summary. Clean `build.bat class_recovery --clean` passed; the focused filter passed on the corrected rerun and after the final staging-release edit. Remaining staging high-water/RSS measurements, source-manifest/proof payload coverage, source-body eviction equivalence, disk-failure generation rollback, snapshot matrix, and the representative 200,000-function resource gate keep P10 and the overall objective incomplete.

2026-10-26 P10 snapshot rollback fault validation: `FileSemanticSnapshotStore::TestFaultPoint` adds deterministic ENOSPC injection at staging-directory creation, streamed scratch promotion, and final generation rename; the seam is compiled only in test-enabled builds; its neutral state is `none`, and production builds omit the enum, overload, and injected branches. `DiskIoFailuresRollbackStagingAndPreservePriorGeneration` verifies every failed publication returns `resource_unavailable`, the prior immutable generation remains readable, the failed locator stays unavailable, quota accounting returns to the prior payload size, scratch/staging artifacts are removed, failure-stage telemetry is recorded, and a clean retry publishes the exact same bytes. The final focused Class Recovery command passed both registered CTest entries (0.42 seconds total); an earlier run exposed and fixed a zero-initialized fault point. The no-test production `build.bat class_recovery` build also passed with `BUILD_TESTING=0`. This proves the production rollback branches for those three pre-commit storage boundaries; it does not simulate a physically full device or inject stream flush/close and post-rename SQLite commit failures. Those narrower boundaries and P10 whole-build residency, source-body eviction equivalence, snapshot matrix, and representative 200,000-function resource gates remain open; the overall PSM objective remains incomplete.

2026-10-26 P10 streamed-scratch finish failure validation: test-enabled `FileSemanticSnapshotOutput` can deterministically report ENOSPC immediately after scratch flush or after the native close succeeds; production builds omit the injected switches. Close failures now produce the distinct `close_stream_scratch` telemetry stage. `DiskIoFailuresRollbackStagingAndPreservePriorGeneration` covers five pre-commit boundaries (flush, close, staging creation, scratch promotion, final generation rename) and for each checks the old generation, failed-locator absence, unchanged quota, scratch cleanup, stage telemetry, and successful retry. The focused test build passed both registered CTest entries (0.86 seconds total), and `build.bat class_recovery` passed after reconfiguring to `BUILD_TESTING=0`. This validates deterministic ENOSPC handling but not physical device exhaustion. Post-rename SQLite commit failure, source-body eviction equivalence, the complete snapshot matrix, whole-build residency, and representative 200,000-function resource/throughput measurements remain open; the PSM objective remains incomplete.

2026-10-26 P10 post-rename quota-finalization validation: `RecoversAfterQuotaCommitFailureFollowingAtomicRename` starts a separate SQLite read transaction from the publication cancellation probe after the staging payload exists. The reader's shared lock allows the quota reservation but prevents SQLite from acquiring the exclusive rollback-journal lock required by `COMMIT`; the generation rename succeeds, then `commit_publish` receives `SQLITE_BUSY` at its actual transaction commit. The transaction rolls back, leaving the newly visible locator plus its durable publish journal and reserved quota. A later load, after releasing the reader, verifies the payload digest/read, commits the same reservation exactly once, clears the journal, preserves and reloads the prior generation, and reports `complete_published_generation`; repeated reads keep the aggregate byte total unchanged. The initial trigger-based test passed first but was replaced because its `SQLITE_CONSTRAINT` occurred before the `COMMIT` statement. The final focused build/test command passed both registered CTest entries (5.63 seconds total), and the named GoogleTest passed directly in 5.228 seconds. This deterministically tests SQLite's real busy failure at the post-rename `COMMIT` boundary; physical-device `SQLITE_IOERR`, source-body eviction equivalence, the complete snapshot matrix, whole-build residency, and representative 200,000-function resource/throughput measurements remain open. The PSM objective remains incomplete.

2026-10-26 P10 function-profile payload paging: `SemanticFunctionManifestTable` now encodes ABI calling-convention and Global DFG machine-effect profiles into deduplicated byte ranges in the existing function-manifest text arena. Fixed manifest rows carry the profile ranges, so both identity metadata and profile payloads use the established bounded page cache; `get()` decodes independent owning values, and the temporary content index is released at spill. Hashes only narrow candidates and byte-for-byte comparison preserves exact deduplication. Core tests round-trip all profile fields, equal-but-separately-allocated values, post-finalization append/compaction, and reads through one-frame eviction; focused class-recovery spill and snapshot-profile tests pass. This is a compact/pageable representation of supporting function metadata, not the authoritative semantic evidence index. The profile range columns increase each fixed manifest row relative to the former two 32-bit ordinals, and profile bytes remain resident in the build arena until the existing spill stage; no 200,000-function high-diversity or peak-RSS result was collected. Whole-build residency, complete semantic fact coverage, source-body eviction equivalence, the snapshot matrix, and representative resource/throughput gates remain open, so P10 and the overall PSM objective remain incomplete.

2026-10-26 P10 source-body text paging: `SemanticSourceBodyRangeTable` now places its address-space, optional module-identity, and digest text arena in the same bounded fact-page cache as its function-membership and fixed range rows. Paged range views copy one selected contiguous text bundle into a view-owned buffer; this keeps existing string-view access valid after page eviction without pinning a cache frame, and resident/ordinary-mapping reads remain zero-copy. Spill telemetry reports the text page bytes through structured logs while retaining the bounded span key set. The spill regression now forces text-page evictions, verifies a retained view after later reads, checks all three paged segments and exact owning values, and checks the opt-out path. `build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.SourceBodyRangeRowsUseBoundedPageCache` passed both registered CTest executables; the direct source-body case passed 1/1, the direct spill group passed 11/11, and identity/snapshot/codec regressions passed 33/33. This closes the source-body range text residency gap only; source-manifest strings, other remaining authoritative payload families, whole-build staging overlap, graph-body eviction equivalence, complete snapshot/failure coverage, and representative 200,000-function resource/throughput tests still keep P10 and the overall objective open.

2026-10-26 P10 machine-read text paging and validation repair: `SemanticMachineDataReadFactTable` now stores both its fixed address/width descriptors and its address-space/content-digest text in the shared bounded page file/cache. A page-backed `view()` owns only the selected address-space and digest strings, preserving view lifetime through later cache eviction; disabling `page_back_machine_data_read_rows` keeps both segments in the primary mapping, and snapshot payload shape remains unchanged. The spill integration now verifies text-page evictions, exact copied strings, opt-out parity, backed-byte telemetry, and the capture-visible page-backed flag. The spill span also reserves the memory-state, context, relation-bundle, and machine-read aggregate telemetry keys before broad row metrics reach the 128-attribute test-capture limit. The compact snapshot round-trip test and malformed-input validation were separated into their own test modules after MSVC C1001 blocked the previous codec module; all checks were preserved, including duplicate-key, wrong-table-type, and truncated-input rejection. `build.bat class_recovery --test` focused on the page families passed both registered CTest entries; the direct compact and spill filter passed 3/3 GoogleTests; the restored malformed-input filter passed both CTest entries. This closes the machine-read identity-text residency gap only. Whole-model build/solver residency, remaining source-manifest and proof payloads, source-body eviction equivalence, the complete snapshot matrix, and measured 200,000-function RAM/disk/throughput gates remain open; P10 and the overall PSM objective remain incomplete.

2026-10-26 P10 sparse 200,000-function validation: the optimized `ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` test passes after splitting two service-build calls into a small test helper module to avoid MSVC 14.51 C1001 in large test translation units. The fixture covers exactly 200,000 functions, 400,000 Low P-code operations, 399,999 direct-call relations, 199,999 distinct invocation contexts, and 199,999 page-backed implicit entry ports; it uses only two operations per function and does not represent the planned 10-million-instruction density. The measured whole-process private-byte high-water was 2,499,354,624 bytes during graph publication and 6,218,436,608 bytes during semantic-model construction (5,820,776,448 working-set bytes); report generation peaked at 4,245,651,456 private bytes. The durable graph-body file occupied 712,866,681 bytes and the tracked detached-graph projection estimate was 1,171,466,253 bytes. The sampled peak occurs before final table spill/release, so this validates the sparse 200k count/fan-in path but leaves whole-build residency and representative-density resource/throughput gates open; P10 remains unchecked.

2026-10-26 P10 early profile interning at graph handoff: the same sparse 200,000-function fixture showed 305,600,000 bytes of per-function ABI/effect profile vector capacity in detached graph projections, despite all functions sharing one ABI profile. Profile payloads are now interned as each graph is handed to the work model, and `FunctionWork` retains bounded shared profile references until the durable function manifests receive the canonical payload. The Release test run confirms 200,000 transfers, one unique ABI profile, 199,999 reuses, and 305,598,472 bytes of duplicate vector capacity avoided (the unique retained vector capacity is 1,528 bytes). The sampled semantic-build private high-water was 5,852,061,696 bytes, 366,374,912 bytes below the earlier run; this is encouraging same-fixture evidence, not allocator-exact attribution or a multi-run benchmark. The existing conservative pre-intern projection estimate deliberately continues to assume unique per-function profiles. The 200k fixture is still sparse, so representative 10-million-instruction density and whole-build residency remain open and P10 remains unchecked.

2026-10-26 P10 full-suite report identity refresh: the first post-fix full Class Recovery run executed 251 GoogleTests (228 passed, one skipped, 22 failed) and three CTest entries (the Mermaid validator passed). All 22 test failures came from 25 report comparisons whose only differing line was the Global DFG machine-data identity label changing from `gdf-machine-data-inventory-sha256-v2-...` to the service's current v3 label; exact generated reports otherwise matched their snapshots. Updated only those 25 snapshots from the generated artifacts, then reran the affected integration suites and the complete Release suite. The filtered CTest run passed 2/2 entries in 0.93 seconds, and the full run passed 3/3 CTest entries with 250 GoogleTests passing and one intentionally skipped (`ClassRecoverySnapshotStore.ProcessQuotaWorker`). This closes the stale identity snapshot issue. The Debug-only iterator assertion and P10's representative-density and whole-build residency gates remain open; P10 and the overall objective remain incomplete.

2026-10-26 P10 compact detached graph header: Class Recovery now projects each leased public `GlobalDfgLocalGraph` into private `FunctionWorkGraphProjection`, omitting per-function Global DFG query indexes, dominance maps, input summaries, and profile optionals that the semantic pipeline does not consume. ABI and effect profiles remain interned separately and are accessed through the `FunctionWork` owner. On the 200k sparse fixture, the tracked per-function graph-header payload fell from 1,544 to 464 bytes, reducing the conservative pre-intern detached-projection estimate from 1,171,466,253 to 955,466,253 bytes. Its sampled semantic-build private high-water fell from 5,852,061,696 to 5,088,718,848 bytes (763,342,848 bytes lower); this is process-level, machine-dependent evidence rather than a direct allocation attribution. The full Release Class Recovery suite passed 250 tests, skipped `ClassRecoverySnapshotStore.ProcessQuotaWorker`, and passed all three CTest entries. The fixture still has only two operations per function and the 5.09 GB peak remains high; representative-density, whole-build resource bounds, and other unchecked P10 requirements remain open.

2026-10-26 P12 representative-density sample: `ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` now publishes 10,000 independent graphs in batches of 256, each with 49 ordered COPYs and one RETURN (500,000 Low P-code operations total). The complete semantic model reports 1,000,000 occurrences and 490,000 exact relations. The paired reports show the first, middle, and last local graphs; semantic detail sections are capped at 128 sampled rows so the relation diagram stays below Mermaid's 500-edge parser limit. Release validation passed the focused snapshot-VERIFY case and all 5,069 Mermaid diagrams. The final generated performance artifact records a 35.565-second semantic build, a 1,782,923,264-byte private-process high-water during model construction, a 1,722,720,256-byte working-set high-water, and 226,226,674 encoded body-store bytes. An initial uncapped report hit Mermaid's 500-edge limit and produced a 121,511,279-byte snapshot; reducing the semantic detail cap yielded a 253,640-byte readable snapshot and the validator passed. This bounded density sample informs extrapolation but does not fulfill the required 200,000-function/10-million-operation run, full L1-L11 suite, or whole-build memory-bound gate; P10/P12 remain open.

2026-10-26 P10 identity-audit compaction and post-change regression: exact stable-anchor collision validation now sorts 32-bit occurrence handles against the canonical node directory instead of retaining a second map of owned anchor and collision-preimage strings. The direct identity suite passes all three cases (row reorder, long-prefix near-collision, invalid-handle release), and the complete Release Class Recovery suite passes 254 GoogleTests with one intentional skip plus all three CTest entries; Mermaid validation parsed 5,069 diagrams across 714 reports. The same 10k × 50 density test passes after this change. Its latest full-suite artifact measures a 37.444-second semantic build, a 1,401,274,368-byte private peak, and a 1,348,644,864-byte working-set peak for 1,000,000 occurrences and 490,000 relations. The sparse 200k artifact from the same full run records 4,710,408,192 private / 4,428,976,128 working-set bytes during semantic build. These are single-run, machine-dependent samples, not enforced bounds; the 200k representative-density run, hard whole-build residency limits, broader L1-L11 work, and complete plan audit are still open.
2026-10-26 P10 global-storage identity text pages: `SemanticGlobalStorageIdentityTable` now pages its stable-anchor, collision-preimage, and interned-label byte arena with the fixed rows, dictionary descriptors, and access occurrences. A page-backed view copies only its selected strings into an owner carried by the view, preserving existing `string_view` lifetime after cache eviction; the existing `page_back_global_storage_identities` option remains the default-on family switch, and snapshot shape is unchanged. The regression verifies 16-byte pages, a one-page cache, eviction, exact strings after later reads, and vector-capacity release. This closes the remaining global-storage text segment only; CFG/abstract-region/tag/object-group/virtual-table text, whole-build staging residency, and the complete P10/P12 gates remain open.
2026-10-26 P10 abstract-region text pages: `SemanticAbstractRegionTable` now pages its stable identity and interned address-space text with its fixed rows and dictionary descriptors. Paged views copy only the selected identity/label into a view owner, and dictionary lookup uses checked page reads; the existing `page_back_abstract_regions` switch and owning snapshot shape remain unchanged. The shared-spill regression checks exact bytes, eviction-safe view text, and the mapped-storage opt-out. CFG-edge/tag/object-group/virtual-table and other remaining text payloads, whole-build staging residency, and the full P10/P12 gates remain open.

2026-10-27 P10 CFG-edge identity text pages: `SemanticCfgEdgeIdentityTable` now pages its stable-anchor and canonical collision-verification text together with its fixed rows by default. Page-backed identity views copy only the selected two strings into an owner carried by the view, so `string_view` data remains valid after later reads evict cache pages; contiguous/mapped reads remain zero-copy, the independent `page_back_cfg_edge_identities` opt-out keeps both segments mapped, and snapshot identity payloads are unchanged. The spill regression verifies 16-byte pages with a one-page cache, exact strings after eviction, copy-on-write append, and the opt-out. This closes only the CFG-edge identity text gap; semantic-tag/object-group/virtual-table residual text, whole-build staging residency, graph-body eviction equivalence, complete snapshot/failure coverage, and representative 200,000-function resource gates remain open, so P10/P12 and the overall objective remain incomplete.

2026-10-27 P10 semantic-tag text pages: `SemanticTagAssignmentTable` now pages canonical UTF-8 tag labels alongside its assignment rows and interned-name descriptors under the existing `page_back_semantic_tag_assignments` switch. Page-backed views own only the selected label, while intern deduplication performs checked page reads and keeps a byte-length fast reject; opt-out reads remain mapped, and the owning snapshot shape is unchanged. Spill accounting, the additional-family summary, and structured log fields report tag-text backing and bytes. The regression forces 16-byte labels through a one-page cache, checks view survival after eviction, duplicate-label interning, exact backed-byte totals, copy-on-write, opt-out, telemetry family summary, and snapshot reload. An initial full spill run found that adding two span keys displaced existing authoritative-count attributes in the bounded capture; detailed text metrics remain in structured logs and the family summary span to preserve existing high-priority span fields. The final focused VERIFY passed, and all 15 `ClassRecoveryQueryIndexSpillTest.*` cases passed. This closes the semantic-tag label text gap only; object-group and virtual-table residual text, whole-build residency, the complete P10/P12 requirements, and the overall Program Semantic Model goal remain open.

2026-10-27 P10 object-group origin-text pages: `SemanticObjectGroupTable` now pages interned origin address-space descriptors and UTF-8 labels under the independent default-on `page_back_object_group_origin_text` policy, alongside its separately controlled fixed rows and memberships. Address-space lookup uses checked row/range reads when paged; `SemanticObjectGroupStorageView::origin` owns the selected address-space name so retained origins survive eviction without changing the snapshot representation. The focused regression forces long labels through a 16-byte page and one-page cache, verifies duplicate interning, exact backed bytes, eviction-safe view values, copy-on-write generation isolation, and the mapped opt-out. The filtered build completed with registered CTest 2/2 passing; direct execution passed the focused case and all 16 `ClassRecoveryQueryIndexSpillTest.*` cases. This closes one object-group text segment only; virtual-table metadata text, whole-build residency, the complete P10/P12 requirements, and the overall Program Semantic Model goal remain open.

2026-10-27 P2 bounded-prefix reservation and query-lock source audit: Class Recovery now reserves `FunctionWork` descriptors up to `min(inventory_rows, maximum_functions)`, so a partial-prefix build does not allocate descriptor capacity for unselected functions. The graph-handoff span and lifecycle log report actual descriptor capacity; `FunctionBudgetBoundsWorkDescriptorReservation` checks a two-function inventory under a one-function limit. A source audit of direct graph-body acquisitions found public root reads before the service lock and nested cold reads routed through lock-release/revalidation helpers; optional no-lock resolver paths perform resident-only lookups. No additional direct cold body reload under the Global DFG state lock was found. The targeted VERIFY build passed 2/2 CTest entries and the exact new GoogleTest passed 1/1. This closes only avoidable prefix-reservation overhead and the current direct-acquisition audit; whole-build `FunctionWork` projections remain corpus-sized, cross-stage fact residency and broader multi-target/cancellation regression coverage remain open, and P2/P10/P12 and the overall objective remain incomplete.

2026-10-27 P12 200,000-function high-fan-in measurement: `ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` passed under snapshot VERIFY (CTest 2/2; main stress case 456.63 seconds). The report and assertions agree on 200,000 functions, 400,000 operations/values, 199,999 call bindings and contexts, 399,999 relations, and complete model status. Sampled semantic-build high-water was 4,757,807,104 private bytes and 4,472,975,360 working-set bytes; the detached projection estimate was 955,466,253 bytes, and the immutable body store held 712,866,681 encoded bytes. This remains a two-operation-per-function fan-in sample, not the 10-million-operation representative-density gate. The disabled dense tier was invoked through its exact filter and correctly skipped before allocation because available system commit was 23,210,442,752 bytes, below its 24 GiB precondition. The dense workload and P12 remain open.

2026-10-27 P10 virtual-table metadata text pages: `SemanticVirtualTableMetadataFactTable` now places its ABI label, explanation, address-space, and digest arena in the shared bounded fact-page store by default, independently controlled by `page_back_virtual_table_metadata_text`. The owning `get()` path copies checked text ranges, so returned metadata strings remain valid after eviction without changing snapshot encoding or the fact-table API shape. Spill telemetry's bounded family summary and structured event now identify the text segment and its byte count. A 16-byte-page/one-frame test reads two candidates containing long distinct strings, forces repeated evictions, checks exact owning results and cache bounds, and verifies file cleanup; the sibling policy test checks that text paging can be disabled independently from fixed rows. Focused VERIFY passed CTest 2/2 and direct GoogleTest 3/3. This closes one ABI metadata text arena only; residual build-stage residency, graph-body eviction equivalence, complete snapshot/failure coverage, and representative-density 200,000-function resource gates remain open, so P10/P12 and the overall objective remain incomplete.

2026-10-27 P12 durable-node identity-sort measurement correction: the collision audit now captures a compact lexical key while each node anchor is still resident: the first 64 digest bits for current `psm-node-sha256-v1-` anchors, or the first eight lexical bytes for other uniform formats. Sorting uses those keys and reads full anchor strings only for key ties; mixed anchor formats take the exact full-string fallback. This preserves the exact lexical ordering required by the later graph/entry-port merge and retains exact duplicate comparison. The scratch is 12 bytes per graph node on 64-bit builds (4-byte handle plus 8-byte key). The 200,000-function sparse test measured 800,000 keys, 6,400,000 bytes of key capacity, zero exact prefix-tie comparisons, and 136.011 ms for the sort-plus-duplicate-check span. Earlier 171-192 second values were invalid: the span object stayed alive through the remainder of the model-builder function; narrowing its lifetime corrected the measurement, so those values are not comparable sort timings. Focused identity CTest passed 2/2 targets, and the 200,000-function filtered CTest passed 2/2 targets in 371.61 seconds. This remains a sparse two-operation-per-function scale sample; the planned representative-density 10-million-operation gate, full resource bounds, P10, P12, and overall objective remain open.

2026-10-27 P12 scoped-stage and no-LOAD scale correction: the 200k sparse VERIFY profile exposed model-stage spans that stayed alive past their actual completion. Explicitly closed the ABI-demand, recursion-SCC, compact-field-index, packed-value, virtual-metadata, memory-call-index, memory-source, memory-state, and interprocedural field-projection spans; the 200k test now requires thirteen captured stage spans to remain within explicit time bounds. It also revealed that memory-effect projection queried call targets for every callsite even when the model had no read fields. The service now skips this effect scan only when no non-write field exists; with any LOAD field, the original conservative target-resolution path remains active. The regression asserts the skip reason and zero memory target queries for the no-LOAD fixture. Two consecutive VERIFY runs measured memory-state projection at 82,561.4 ms before the gate and 435.726 ms after it; the filtered test fell from 327.30 to 231.15 seconds on this machine, with the same 200,000 functions, 999,999 occurrences, 399,999 relations, and 199,999 contexts. A first build of the query gate failed after 10.7 seconds due to an extra brace; the corrected build and 200k VERIFY passed. This is a narrow sparse no-LOAD optimization and scoped telemetry correction, not the representative-density 10-million-operation resource gate. P2/P4/P5/P8/P10/P11/P12 and the overall objective remain open.

2026-10-27 P12 no-LOAD gate focused validation: `ClassRecoveryScale.EntryOnlyCallInputProofSurvivesCfgReleaseAndRejectsNonEntryCalls` now checks the no-LOAD skip with two real direct-call boundaries in a small fixture, so that semantic guard does not require rerunning the 200k case. Focused VERIFY passed CTest 2/2; direct execution passed 1/1. The complementary `ClassRecoveryMemoryStateIntegration.*` filter passed CTest 2/2 and direct execution passed all fourteen tests, covering ordinary and packed LOADs, direct/transitive stores, residual targets, volatile/atomic writes, loops, and guarded routes. The original call-target query path therefore remains exercised whenever memory LOAD fields exist. These checks validate the narrow optimization only; the full mandatory program matrix and large representative-density gate remain open.

2026-10-27 P5 affine field-slot type views: the bounded shared-slot solver now accepts canonical affine array observations and groups element type views by owner, base offset, value width, packed mapping, and sorted byte-stride shape. Index occurrences remain distinct runtime values and are retained in relation support; equal shape emits only MAY type compatibility/assignability and never ExactBits, SameType, or SameObject. The independent stride arena scans at most 1,000,000 64-bit terms (8 MiB payload); fixed candidate rows are 48 bytes and remain capped at 250,000 (12 MB payload). In-place sorting avoids a per-field temporary vector. The 1D/2D synthetic constraints test checks same-stride aggregation, different-stride separation, permuted multidimensional stride order, index provenance, type-bound propagation, and a forced budget frontier. `RelatesTwoDimensionalArrayElementTypesAcrossIndices` exercises real Low P-code `PTRADD` chains with swapped row/column values and publishes paired semantic/raw-DFG Markdown reports. The wider 14-case type-capability filter and 19-case regular-type graph filter pass; the Mermaid report validator passes. Corrected exact projection validation to allow a call actual that is a COPY alias of the caller object-group root while still requiring the materialized projection provenance and exact full-width call-argument edge to a source-owner root. Affine array fields used as guard operands are still rejected by guard normalization; exact dynamic-index rebasing through calls and guard-specific array element contexts remain open. P5 and the full PSM plan remain incomplete.

2026-10-27 P5 rule-set version follow-up: The affine element-slot inference and exact multi-hop guard-composition changes alter derived semantic facts, so the default rule vocabulary advances to `program-semantic-model.rules.v40`. The snapshot schema stays unchanged because no serialized row layout changed; the codec continues accepting older rule versions and recognizes v40 wherever current implicit-entry and fragmented-memory contracts apply. Reports are regenerated because both semantic model identities and the model IDs embedded in raw Global DFG reports depend on the rule vocabulary. The 100,000-callsite telemetry test now asserts that memory call-target resolution is skipped when the fixture has no LOAD fields, matching the service's existing no-LOAD optimization. Full Class Recovery VERIFY exposed two stale reports whose prior type-compatibility links crossed unrelated function-local scalar guards; after exact rebasing failed to prove those guards equivalent, the new result conservatively retains an explicit frontier instead of a speculative type relation. Reviewed rewritten reports, all snapshot migration tests, and the full Class Recovery VERIFY now pass (273 test cases: 272 passed, one process-isolated case skipped; 5,233 Mermaid diagrams parsed across 738 reports). P5 and the complete plan remain open.

2026-10-27 P5 affine array guard contexts: Local typed-guard field reads now retain a canonical affine element path in guard formula keys. Dynamic index terms compare by function-scoped occurrence identity and signed stride; canonical constants compare by durable value identity; repeated terms for one index combine with checked signed arithmetic. Guard operands are accepted only when their rebased owner and exact normalized index path select the same array element as the field use, so equal stride alone cannot qualify another element. A complete typed guard route remains usable when its enclosing context is marked unknown; per-route completeness and must/may predicate strength are still required, and emitted type relations remain MAY. The default rule vocabulary advances to v41 while snapshot row schema remains unchanged, and the codec keeps v40 and older contracts readable. Synthetic coverage combines a packed discriminator subrange with affine index identity and a same-stride different-index decoy. The synthetic fixture constructs the owning packed field before appending it to `SemanticFieldObservationTable`; `back()` materializes a copy and must not be used to mutate nested packed payloads. `GuardsOnlyTheSelectedAffineArrayElement` exercises real Low P-code `PTRADD`, `LOAD`, `INT_EQUAL`, and `CBRANCH`: same-index payload loads receive a guard-qualified MAY relation, while a second index does not. The paired semantic and raw-DFG reports are under the categorized test report directories. Cross-function scalar-index substitution without an exact projected proof and the broader P5 gate remain open.

2026-10-27 P5 computed scalar-index projection: affine index normalization now retains one source value, positive coefficient, and nonnegative constant when each unsigned P-code operation is proven not to wrap or truncate. `PTRADD` and byte-address `INT_ADD` fold the constant contribution into the field displacement and preserve the source occurrence for exact call-argument rebasing. `RebasesComputedScalarIndexArgumentForAffineFieldProjectionPerCallsite` checks a 32-bit formal explicitly zero-extended before `index + 1` in 64 bits, two exact callsites with distinct actuals, the resulting +0x20 element displacement plus +0x08 member offset, and paired DFG/semantic traversal reports. Same-width `index + 1` remains unnormalized because it wraps for the maximum input; mixed-source and negative-coefficient equations remain opaque. Rule set advances to v43; the snapshot row schema is unchanged. This closes the single-source nonwrapping affine expression case only; multi-route scalar mappings, computed guard-array contexts, pointer-capability variance, regular recursive type closure, and the P5 gate remain open.

2026-10-27 P5 transitive computed scalar-index projection: Rule set v44 extends the nonwrapping affine-index rule across successive direct-call field-projection hops. When an intermediate callee forms `index + constant` (with exact width-preserving or zero-extension wrappers), projection composes the coefficient into the element stride and the constant into the byte displacement, then resolves the underlying formal using the exact callsite/context/guard binding index. The Low P-code A→B→C fixture verifies `base + 0x28 + caller_index * 0x20`, including both projection-parent links, telemetry, and forward/backward DFG traversal reports. Unsafe arithmetic or missing local provenance remains an explicit frontier. Focused CTest passes; full v44 REWRITE and VERIFY pass 3/3 each, and the Mermaid validator parses 5,349 diagrams across 758 reports. This closes the transitive computed-index relay case only; the P5 gate and overall PSM plan remain open.

2026-10-27 P10 indirect-call provenance text paging: The bounded `page_back_indirect_call_targets` family now pages its interned address-space UTF-8 arena together with CALLIND rows, proof edges, candidate functions, candidate addresses, and address-space descriptors. A selected fact view copies and rebases only the names referenced by that fact into view-owned storage, so cache eviction cannot invalidate candidate-address strings; owning snapshot shape is unchanged. `ClassRecoveryQueryIndexSpillTest.IndirectCallAddressSpaceTextUsesBoundedFactPages` forces long shared and distinct labels through a one-page cache, checks held-view validity after eviction, the mapped opt-out, spill telemetry, and temporary-file cleanup. One focused CTest initially exposed an outdated assertion that expected the text arena to remain mapped; updating that expectation aligned the existing all-families test with the new family policy. Focused build/CTest passed 2/2 registered targets, direct execution passed the single new case and all 19 query-index spill tests, and `git diff --check` passed. P10 still has whole-build peak-residency, body-eviction equivalence, cancellation/disk rollback, and representative-density validation open; the overall PSM goal remains incomplete.

2026-10-27 P10 bounded-cache validation follow-up: Moved the existing 64 MiB cross-provider page-reclamation regression out of the aggregate test module into the isolated spill executable, keeping behavior and assertions intact. The test retains five simultaneously live 16 MiB providers, checks the four-frame process bound, requires eviction on the fifth admission, reloads the exact earlier fact, and verifies provider/file cleanup. The isolated build completed and CTest passed; direct execution passed both the indirect-call text-page test and this cross-provider test. Ninja emitted CMake module-location disagreement diagnostics during dependency scanning, but compilation/linking completed and both tests exited successfully. This strengthens final-state P10 cache evidence without closing the whole-build residency, graph-body equivalence, rollback, or representative-scale gates.

2026-10-27 P10 graph-body eviction equivalence: Added `IClassRecoveryService::resolve_source_node` to reload a durable local operation/value identity through one scoped Global DFG lease, verify the complete source function content ID against the immutable semantic model, and return only a graph-version-qualified `GlobalDfgNodeRef`. The lease is released before returning, so the API does not retain source graph bodies. The focused test snapshots both graph and model, loads the Global DFG with a zero-byte resident-body budget, queries field/type evidence and a client tag overlay from the decoded model, resolves the original LOAD and a local value after decode, replaces the function body at the same entry with a different field offset, verifies stale resolution fails with `conflict`, and confirms the prior model still answers its stored field query. The test also checks success/failure spans and the content-verification attribute. `build.bat class_recovery_source_node --test --gtest_filter=ClassRecoverySourceNodeTest.*` passes. This closes the exact-source-node reload assertion and field/type/tag query checks for one function plus one operation/value pair; broad graph-body equivalence across every fact family, cancellation/disk rollback, and representative-scale resource measurements remain open, so P10 and the overall objective remain incomplete.

2026-10-27 P10 page-cache family selection audit: Centralized the page-backing option predicate used for input validation, spill-file creation, and cross-provider eviction telemetry. The audit found the file-creation predicate omitted the late-added source-body, abstract-region, global-storage, CFG-edge, tag, observed-layout, object-group, and virtual-table policies. A regression enables only `page_back_global_storage_identities`, disables every other family, and verifies the global-storage rows/dictionary/text/access segments use the requested 16-byte pages and one-frame cache, round-trip their owning fact, and clean up the temporary file. Focused spill CTest passes and direct GoogleTest passes all three isolated paging cases. This closes an option-wiring defect for the shared cache setup; it does not prove that every authoritative table payload is covered or that total build/model RSS is bounded, so P10 and the overall objective remain incomplete.

2026-10-27 P10 implicit-entry address-space paging: Replaced the standalone `vector<string>` behind symbolic implicit-entry port facts with a fixed range/text table whose UTF-8 arena shares the port family's page-store policy. The build retains canonical sorted address-space indices; snapshot JSON remains the same address-space string array, while snapshot parsing, chunk append, identity hashing, and port-storage resolution read through owning table values. The spill path now pages both table descriptors and text bytes, includes their bytes in telemetry and residency accounting, and keeps the existing primary-mapping opt-out. `ClassRecoveryQueryIndexSpillTest.ImplicitEntryAddressSpaceDictionaryUsesBoundedFactPages` verifies a sole-family one-frame policy, eviction/reload, exact register/stack storage ranges, telemetry, and opt-out cleanup. `ClassRecoveryInterproceduralInputs.SymbolicUntouchedRegisterGetsStableSemanticPort` verifies the production build and snapshot encode/decode paths, and all isolated spill tests pass. This closes the implicit-entry dictionary payload gap only; P10's complete authoritative-family audit, whole-build residency/cancellation gates, and large-corpus measurements remain open.

2026-10-27 P10 whole-model scale measurement: `ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` passed for 200,000 functions in 317.50 seconds. Its generated build artifact reports 712,866,681 encoded body bytes, 4,696,207,360 peak private bytes, and 4,375,195,648 peak working-set bytes during semantic-model build; after spill, every reported semantic-table payload has zero resident capacity and its bytes are on backing storage. This captures a multi-gigabyte transient build peak and validates bounded page-backed final payload for this fan-in workload, but does not enforce a hard end-to-end process budget or cover representative operation density (the latter stress case remains disabled). The artifact is `build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md`; P10 remains open pending the remaining whole-build residency, graph-body equivalence, cancellation/disk rollback, and representative-density gates.

2026-10-27 P10 spill telemetry regression: The aggregate spill test had begun checking late points-to row/support counters, but the test-only `SpanCaptureScope` silently retained only the first 128 span attributes. The production SDK provider uses `SpanLimits::NoLimits()`, so export was not truncated; only in-memory assertions were. Increased the fixed test capture limit to 256 and added a runtime regression that preserves 192 service-summary counters. The failing aggregate spill test and all 17 Class Recovery spill tests now pass; the focused snapshot-store rollback/cancellation cases and source-node-after-eviction test also pass. This repairs observability validation only and does not close P10's remaining whole-build peak, complete fact-family equivalence, cancellation/store, or representative-density gates.

2026-10-27 P10 zero-cache query equivalence: Strengthened `PublicQueriesAndSnapshotReloadRemainStorageIndependent` to publish its fixture through a file-backed Global DFG body store with `maximum_resident_graph_body_bytes = 0`, release the builder handle, explicitly reload the body transiently, and release that handle before constructing resident/paged/contiguous PSM variants. The test confirms the raw reload result, zero resident/cache budget, equivalent stable identity and query postings, matching snapshot bytes, and equivalent decoded queries. The focused CTest passes, all 17 spill integration cases pass, the runtime 192-attribute capture regression passes, snapshot rollback/cancellation cases pass, and source-node reload passes. This demonstrates storage-independent PSM query behavior after idle source-body eviction for the covered fixture; it does not complete the fact-family matrix, enforce a whole-build memory ceiling, or provide representative operation-density measurements, so P10 and the overall PSM objective remain open.

2026-10-27 P10 representative-density sample: The routine 10,000-function density fixture passed with 50 Low P-code operations per function (500,000 total), 1,000,000 semantic occurrences, and 490,000 relations. The generated build artifact records 62.884 seconds for model construction, a 934,977,536-byte semantic-build private-memory increase, and a 876,535,808-byte working-set increase; Global DFG publication added about 434 MB private and the paired reports about 1.4 MB. The test command completed both CTest targets in 82.02 seconds with no rebuild. This is a measured 10k density sample only; it does not substitute for the disabled 200,000-function/10-million-operation gate or establish a hard memory bound.

2026-10-27 P10 full VERIFY and dense-tier headroom: Full Class Recovery VERIFY passed all three CTest targets: 277 GoogleTests (276 passed; `ClassRecoverySnapshotStore.ProcessQuotaWorker` intentionally skipped), with one additional disabled stress test left unselected, plus 5,349 Mermaid diagrams across 758 reports. The opt-in 200k/10M density case was then invoked directly with `--gtest_also_run_disabled_tests`; its safety check skipped at the first graph-publication checkpoint after available system commit fell to 24,901,079,040 bytes, below the required 24 GiB. This is not a completed density run. The full suite also emitted at least 3,400 SDK warning/error summaries; the first identifies `batch_span_processor.cc:92`, whose source reports a full queue and dropped span. The bounded in-process test capture still passed, but exported-span loss under this suite is a remaining observability issue requiring a measured response.

2026-10-27 P10 dense fixture policy correction: Code inspection found the disabled 200k/10M density fixture inherited Class Recovery's general 4 GiB estimated graph-projection cap, despite the fixture's documented 20 GiB workload estimate and 24 GiB available-commit safety preflight. The fixture now applies an explicit 20 GiB projection cap only to the 200k tier, persists/asserts that configured value in the model build-policy manifest, records it in the generated performance artifact, and keeps the routine 10k tier on the 4 GiB default. The tier-selection unit test and 10k density case pass (2 CTest targets; 2 GoogleTests). This prevents a predictable configuration rejection on a sufficiently provisioned host; the 200k case still safely skipped in this environment before reaching model build, so the full dense gate remains incomplete.

2026-10-27 P12 representative-density source-query follow-up: Extended the 10,000-function density fixture to release the three sampled report graph handles after report generation, query stable semantic references for one operation and one value, resolve both references from the zero-residency Global DFG body store, and compare their node-view group/domain/relation/field indexes before and after rebind. The fixture captures exactly four `class_recovery.find_node_views` spans and two transient `global_dfg.service.graph_body_reload` spans with cached=false, resident_bytes=0, and maximum_bytes=0. REWRITE and VERIFY both passed the focused wrapper (2/2 CTest entries each; the selected density GoogleTest took 51.54 s and 61.25 s respectively). The current build artifact records 4 node-view queries, 2 exact reloads, 6 ms for query/reload, and about 0.15 MB private / 0.25 MB working-set increase during that phase. This checks stable model query behavior and source eviction/reload for the routine 10k analog only; the 200,000-function/10-million-operation density gate remains unexecuted because its 24 GiB available-commit preflight has not passed, and P10/P12 and the overall goal remain open.


2026-10-27 P5 mutually recursive regular-constraint SCC regression: Added a regression fixture whose pointee-shape constraints form A -> B -> A, and asserted that the regular type graph closes this as one finite two-member recursive equation SCC with both reciprocal edges and exact field/source-occurrence provenance. The test also rejects fabricated SameType/ExactBits relations and checks the recursive-SCC count in OTel attributes and structured logs. The focused VERIFY test passed twice; the complete regular-type-graph test filter passed 24/24 directly. This closes only the previously untested multi-member-cycle boundary. P5's broader checklist, P10/P12 scale gates, and the overall PSM objective remain open; the 200k/10M workload still has not passed its 24 GiB available-commit preflight.

2026-10-27 P5 affine indexed-receiver invocation routes: `find_node_views` now ends an otherwise exact caller-to-callee route at a caller object root when its only producer dependencies are address calculations. It traverses the full-width caller-local COPY and call-argument mapping, keeps the call's MAY strength, and leaves PTRADD base/index/stride edges as computed-address provenance rather than treating them as pointer aliases. `ProjectsIndexedCallerGuardOntoExactSharedElement` verifies two callers guarded by distinct constants, the exact base/index/0x20 PTRADD used by each call receiver, the local COPY and call binding, matching guarded/projected field groups and index terms, separate contexts, and the OTel root-stop counter. Its paired reports show the caller tag at +0x08 and shared-callee payload at +0x10 on the same indexed array-element view; equal stride does not merge caller groups or create type identity. The focused regular-type-graph filter passed 25/25 tests in VERIFY, and the Mermaid validator passed all checked-in reports. This closes one affine receiver/context route boundary only; broader P5, P10/P12 scale gates, and the overall PSM objective remain open.

**L11 representative-density checkpoint (2026-10-28):** The routine `ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` VERIFY run passed with 10,000 functions, 500,000 Low P-code operations, 1,000,000 semantic occurrences, 490,000 relations, zero frontiers, paired sampled reports, a 37,196 ms model build, zero resident Global DFG graph bodies, and two exact operation/value source reloads. The repository Mermaid validator parsed the regenerated reports. The opt-in `DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity` test was attempted directly but stopped at its periodic graph-publication safety check: available system commit was 24,148,869,120 bytes, below the required 24 GiB (25,769,803,776 bytes). This is a resource-gated skip, not a passing 200k/10M run. L11 remains open until the full fixture completes and its paired reports and measured density/residency are reviewed.

2026-10-28 L1 report rendering and full-suite regression: Removed the field-binding sample-note emission from the per-context typed-guard loop. The typed-guard section now reports its sampled 128 of 10,001 guard contexts once after the table; the preceding field-binding section independently reports its 128 of 9,999 rows. The 10k relay test asserts exactly one guard-context sampling note in the generated Markdown. Focused REWRITE passes, and full Class Recovery VERIFY passes 3/3 CTest targets: 288 main-executable tests (287 passed, one intentional skip), seven loader-identity tests, and Mermaid validation of 5,746 diagrams across 809 reports. A scan of generated semantic-model report sections found no repeated identical sampling note. This fixes a presentation/test-oracle defect only; it adds no PSM semantic coverage and does not close L11, P10/P12 or the full plan.

2026-10-28 P2 detached-graph guard compaction: `FunctionWorkGraphProjection` now stores a single operation-guard representative per nonempty basic block when a verifier proves dense operation IDs, exact canonical block membership, complete guard-row coverage, and equality of every guard field including immutable typed-alternative pointer identity. Call, typed-guard, field-access, and pointer-adjustment consumers resolve guards through the operation's parent block; any failed proof retains the original per-operation map. The representative-density fixture asserts 500,000 source rows become 10,000 retained block rows, with 490,000 duplicates omitted across 10,000 compacted functions and no fallback. Its generated performance artifact reports those counts; `ClassRecoveryGuardContextIntegration.*` and the 10k density case pass in snapshot VERIFY mode. The repository-wide Mermaid validator was not rerun because this change does not modify report graph syntax. This bounds the retained guard-map portion of detached graph staging only; it does not bound source Global DFG guard maps, establish whole-build RSS, complete P10, or close the 200,000-function / 10-million-operation L11 gate.

**L11 retry (2026-10-28):** Rebuilt the test executable in REWRITE mode and directly ran `ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity`. The fixture ended after 489.478 seconds with its existing periodic graph-publication guard: available system commit was 25,654,157,312 bytes, 115,646,464 bytes below the required 24 GiB. GoogleTest reported one skipped case and no assertion failures; semantic-model build, query/reload checks, and paired report generation were not reached. This second resource-gated skip does not close L11. The guard remains unchanged; a later run needs more system commit headroom rather than a lower safety threshold.

**L11 safety-check cadence (2026-10-28):** The 200k fixture now samples available commit after each 256-function publication batch and reports the exact published-function count if it must stop. The 24 GiB safety floor and full workload are unchanged. The updated executable rebuilt successfully, then the opt-in test safely skipped after 219.726 seconds at 96,512 functions with 25,534,668,800 available commit bytes. It did not reach semantic-model construction, query/reload checks, or report generation, so L11 remains open. The finer cadence reduces time spent after a resource limit is crossed; it is not a substitute for the required full run.

**2026-10-28 P5 computed indexed-receiver route follow-up:** Extended `ProjectsIndexedCallerGuardOntoExactSharedElement` from a direct `items[index]` receiver to a non-wrapping `zext(index) + 1` expression followed by `PTRADD` with a 0x20 stride. The regression exposed that `find_node_views` treated the same address calculation as both `computed_dependency` and `address_expression` provenance, then incorrectly classified the exact caller pointer as an ambiguous local route even though it was already an indexed object root. The route now treats either relation kind as address-calculation provenance only when its transformation is `address_calculation`; it stops at the indexed root only if every incoming local value dependency is such an address calculation. This preserves the exact COPY and call binding at MAY certainty without turning base/index/stride into pointer aliases or identity edges. The test verifies widened arithmetic, two distinct caller contexts and tag constants, an indexed guard at `+0x28`, and the projected callee field at `+0x30`, both with the original index and 0x20 stride. Paired semantic and raw Global DFG reports were regenerated and reviewed; backward traversal correctly remains partial at the implicit-entry boundary, while the forward route includes the widened index, `PTRADD`, guard, COPY, call binding, and callee LOAD. Focused snapshot VERIFY passes 2/2 CTest entries, and the repository Mermaid validator parses 5,746 diagrams across 809 Markdown reports. This closes the computed affine receiver route boundary only; broader P5 obligations, L11 representative-density validation, P10/P12, and the overall PSM objective remain open.

**2026-10-29 P5 guarded affine-array call projection:** Added `ProjectsAffineArrayGuardOnlyToMatchingCallsiteIndex` with two Low P-code functions. The caller guards and stores `base[i].payload`, then invokes one helper with `i` and again with a distinct `j`; the helper independently guards `base[index].tag` before reading `base[index].payload`. The regression verifies that each projected field retains its exact caller index occurrence and 0x20 stride, that the caller's guarded STORE-to-LOAD MAY type constraint is supported only by the matching `i` callsite, and that the `j` call does not borrow the unrelated `i` discriminator. It rejects fabricated ExactBits/SameType/SameObject facts and requires an explicit guarded-interprocedural frontier for the unmatched route. The test checks aggregate OTel span attributes and structured logging and emits paired semantic-model and raw Global DFG reports; the latter starts forward/backward traversal from both index values. Focused snapshot VERIFY and Mermaid parsing are recorded with this continuation. This closes the exact-index guard qualification case only; general cross-function guard rebasing, the broader P5 checklist, P10/P12 scale gates, and the full PSM goal remain open.

**2026-10-30 P5 symbolic ABI-port guard projection through a call-only relay:** Added `ComposesAffineArrayGuardAcrossTwoCallsiteHopsWithoutCrossIndexLeakage` with caller, call-only relay, and guarded reader functions. The caller guards and writes `base[i].payload`; the relay forwards its symbolic RDX input; the reader checks `base[index].tag` before loading the payload. The regression exposed that affine field candidates and exact projection validation accepted only graph `value` occurrences, rejecting valid `implicit_entry_port` occurrences created for call-only ABI formals. Both checks now use the contract's semantic-value predicate, allowing symbolic entry ports without fabricating Global DFG nodes. The model emits a MAY STORE-to-LOAD type-assignability relation for the matching `i` call with both call boundaries in provenance, emits no corresponding relation for `j`, and keeps a frontier on the unguarded relay view. Assertions also forbid ExactBits/SameType/SameObject inferences and check OTel rejection counters. Paired semantic and raw Global DFG reports include index-specific call projections and forward/backward traversals from `i` and `j`. Focused snapshot VERIFY passed both registered CTest targets; Mermaid validation parsed 2,469 diagrams across 364 reports. This closes symbolic-port validation in this two-hop guard route only; the wider P5, P10/P12 scale gates, and full PSM plan remain open.

**2026-10-30 P5 interprocedural scalar guard ports:** `derive_field_slot_type_constraints` now rebases a scalar ABI guard operand through each exact projected-field call hop using the call/formal-indexed `call_argument` rows. A missing side-table width does not reject the binding when the relation itself contains equal complete `[0,width)` source and destination ranges; any known conflicting width remains a rejection. Different context IDs can join only when both contexts are in the same function and their complete typed predicate and DNF route rows match exactly; presentation text and subject hints do not participate. Lookup-row and predicate comparisons consume the existing guard work budget, and OTel spans/logs expose examined rows, equivalent-context matches, successful hops, missing/ambiguous mappings, and compact provenance. `RebasesScalarGuardAcrossCallOnlyRelayByExactActual` checks an unchanged selector through caller -> relay -> reader against a caller that changes RDX after the same guard; only the unchanged caller receives the MAY STORE-to-LOAD type relation, with both call boundaries and selector actual/formal handles retained. Paired semantic and Global DFG traversal reports were regenerated and pass focused snapshot VERIFY. This closes the call-only scalar-port guard route for exact direct full-range argument bindings; computed relay expressions, partial-width conversions, missing/ambiguous bindings, other guard formulas, P5 generalization, P10/P12 scale gates, and the complete PSM objective remain open.

**2026-10-30 P5 exact scalar alias at an interprocedural guard boundary:** Extended `RebasesScalarGuardAcrossCallOnlyRelayByExactActual` so the matching caller passes a full-width local COPY of the RDX value that its guard checked. Guard normalization recognizes an existing exact-value group after all call substitutions, but only when the final local occurrence has a known width equal to the predicate operand width. Constants retain canonical constant identities; computed dependencies, slices, extensions, and unknown-width values do not join through this rule. The test requires the COPY's exact full-range bit relation, verifies that source and copy share an exact-value group, confirms the guarded MAY STORE-to-LOAD relation and both call-boundary provenance rows, and retains the changed-RDX negative case. Span/log telemetry records exact-group normalizations. This closes only same-width local aliasing around exact call hops; arithmetic/transformed relays, partial-width transfers, unsupported guards, the broader P5 matrix, P10/P12, and the full PSM objective remain open.

**2026-10-30 P5 scalar-guard rule vocabulary:** Advanced the default semantic rule-set marker from v44 to v45 because exact-value-group guard normalization changes which guarded type constraints can be derived. The snapshot row schema is unchanged; v44 and older snapshots keep their historical compatibility behavior. The migration fixture now exercises v45-to-v44 before its existing legacy rule-version steps. Paired semantic and Global DFG report snapshots must be regenerated under v45 and checked before this gate is considered complete. This is a provenance/versioning correction, not a new capability beyond the preceding P5 guard-alias entry.

**L11 dense-tier retry (2026-10-30):** Rebuilt the class-recovery test executable in REWRITE mode and directly invoked `ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity` with disabled tests enabled. The 200,000-function / 10-million-operation fixture completed graph publication and entered semantic-model construction, then its unchanged 24 GiB available-system-commit safety guard canceled the build at 25,726,558,208 bytes (about 41 MiB below the floor). GoogleTest reported one explicit skip after 855.836 seconds and no assertion failure; full model validation, exact cold source reloads, and paired reports were not reached. The completed 10k-density analogue has 1,000,000 semantic occurrences and a 899,727,360-byte private-memory increase during model construction, so it does not justify claiming the 20-million-occurrence L11 case fits this machine's roughly 5.9 GiB starting margin. No safety threshold or system memory configuration was changed. L11 remains open; a successful release run requires a materially larger verified commit headroom or a measured reduction in whole-build resident duplication.

**2026-10-30 P5 partial scalar extraction non-alias route:** Extended `RebasesScalarGuardAcrossCallOnlyRelayByExactActual` with a caller that first creates a full-width COPY of its guarded RDX selector, extracts byte one through `SUBPIECE`, zero-extends that byte to the full ABI width with `INT_ZEXT`, and forwards it through the same call-only relay. Under the caller's `selector == 7` guard, the extracted byte is zero, so the reader's `selector == 7` path cannot be satisfied; the model must not derive a STORE-to-LOAD MAY type constraint for this route. Assertions prove the entry and full-width copy share an exact-value group while the computed call actual remains outside it, the field projection is retained, and an unsupported guarded-projection frontier remains visible. The generated semantic report records the Low P-code and frontier, and the raw Global DFG traversal visibly crosses COPY -> SUBPIECE -> INT_ZEXT -> call input -> relay -> reader. Focused REWRITE/VERIFY passes and repository Mermaid validation parses 5,850 diagrams across 821 reports. This closes a negative partial-width conversion regression only; symbolic reasoning through computed scalar expressions and the full P5 gate remain open.

**2026-10-30 P2/P10 compact detached operation operands:** `FunctionWorkGraphProjection` now stores compact `FunctionWorkOperation` rows with spans into two projection-owned contiguous arenas: ordered SSA input IDs and retained nonredundant P-code input storage. Construction reserves each arena before binding spans, and the projection is noncopyable/nonmovable to keep those borrowed ranges valid. Exact SSA-backed P-code storage elision remains unchanged. Both the 200k high-fan-in test and 10k representative-density test assert flattened operand counts, row-size reduction, retained arena capacity, and the number of per-operation input-vector allocations avoided; the density performance artifact records those values. Focused snapshot VERIFY passes 2/2 CTest entries. For 10,000 functions / 500,000 operations / 1,000,000 occurrences, the run flattened 500,000 input IDs into 4,000,000 arena bytes, avoided 500,000 per-operation input-vector allocations, and reduced fixed operation-row payload by 8,000,000 bytes. Its sampled semantic-build private-memory delta was 865,562,624 bytes versus 853,647,360 in the preceding sample, so this run does not demonstrate a peak-RAM reduction; semantic-build duration was 35.392 seconds versus 46.309 seconds in that earlier machine-dependent sample. The implementation reduces row payload and allocator count but does not close L11 or establish a whole-build residency bound.

**2026-10-30 P2/P10 compact detached SSA value rows:** `FunctionWorkGraphProjection` now stores compact `FunctionWorkValue` rows with immutable spans into graph-owned flat arenas for forward SSA input IDs and PHI incoming-edge IDs. Rows preserve value identity, kind, storage, defining operation, constant, register-composition, callsite, persistence, and ordered PHI semantics; the projection omits only reverse `uses`, which Class Recovery reconstructs from operation inputs. The focused PHI regression verifies both nonempty source spans and their edge association survive the detached handoff. The 10,000-function/500,000-operation density fixture captures handoff metrics and asserts `GlobalDfgValue` is 288 bytes and `FunctionWorkValue` is 248 bytes, yielding exactly 20,000,000 fewer fixed row bytes for 500,000 values; its performance report records the source/projected widths, arena capacities, and flattened counts (the fixture has no PHIs or value-input payload). Focused PHI and density snapshot VERIFY runs passed, and the full Class Recovery VERIFY suite passed all 3/3 CTest entries, including Mermaid validation. The density sample reports a 34,577 ms semantic build, 861,413,376-byte private-memory delta, and 797,286,400-byte working-set delta; these are machine-specific measurements, not proof of a whole-build RSS reduction. Fixed row payload excludes flat-arena data and allocator bookkeeping. L11 and the broader P2/P10 resource gates remain open.

**2026-10-30 P2/P10 compact detached operation addresses:** The Global DFG builder filters a function's input instructions to the address space of that function's entry. `FunctionWorkOperation` therefore stores the exact 64-bit instruction offset and reconstructs `Address{function.entry.space, offset}` for durable node identity and content fingerprints; projection throws if an operation violates the same-space invariant. The 10,000-function/500,000-operation density test checks the exported address strategy and byte accounting alongside its before/after cold-reload node-view checks. The generated performance artifact records 288-byte source operation rows versus 240-byte compact rows, 24,000,000 fewer fixed row bytes (including 16,000,000 bytes from repeated address-space objects embedded in the rows), and a 4,000,000-byte SSA input arena. The final focused snapshot VERIFY passed both registered CTest entries; the selected density case took 49.64 seconds. Its sampled semantic-build private and working-set deltas were 822,181,888 and 769,605,632 bytes respectively. These process samples are machine-dependent and do not establish a whole-build RSS improvement. The sparse and 10k density tiers do not replace L11's full 200,000-function/10-million-operation requirement; L11 and broader P2/P10 residency gates remain open.

**2026-10-30 P2/P10 compact detached memory-access predecessor adjacency:** `FunctionWorkGraphProjection` now stores compact `FunctionWorkMemoryAccess` rows whose ordered `may_reach_accesses` span borrows from a graph-owned contiguous ID arena. Projection reserves the total predecessor count before assigning spans and the graph owner is already noncopyable/nonmovable. All access metadata and predecessor order are retained; only the duplicated per-row owning vector is replaced. Handoff telemetry and structured logs report access count, flattened predecessor count, nonempty per-row vector allocations avoided, public/projected row widths, fixed row bytes reduced, arena capacity, and storage strategy. `ClassRecoveryScale.OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance` checks each source graph's ten-access predecessor chain, verifies the handoff counters and byte equation, and records the metrics in its generated performance artifact. Focused `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance --snapshot-mode=VERIFY` passed 2/2 CTest entries. The run observed 1,000 accesses, 900 ordered predecessor IDs, 200-byte source rows, 192-byte detached rows, 8,000 fewer fixed row bytes, and a 7,200-byte predecessor arena; it avoids 900 per-access predecessor-vector allocations in the detached copy. The arena payload offsets 7,200 of the 8,000 fixed-row savings, leaving 800 fewer row-plus-ID bytes before allocator bookkeeping; public source rows remain live during the handoff and this measurement does not prove a whole-build RSS reduction. The full Class Recovery suite was not rerun for this narrow representation change. This improves detached handoff density but leaves L11 and broader P2/P10 residency gates open.

**2026-10-30 L11 dense-tier retry after spool compression:** The test-only append-only body spool now compresses canonical Global DFG records losslessly when that reduces their size and stores records raw when it does not; cold reload restores the exact original bytes. The 10,000-function density analogue passed with a measured 16.1x spool reduction. The opt-in 200,000-function / 10-million-operation VERIFY run then completed full DFG publication without the prior body-store write failure and entered semantic-model construction. During that build, available system commit reached 25,766,309,888 bytes, 3,493,888 bytes below the 24 GiB safety floor. GoogleTest therefore skipped the remaining assertions after 586.179 seconds; CTest's 2/2 result includes this skip and is not a completed L11 pass. Model completeness, cold source reloads, and current-run paired reports were not reached. The dense L11 gate and P2/P10 whole-build residency requirement remain open; a future successful run needs lower peak memory or verified greater system-commit headroom.

**2026-10-30 P2/P10 interned detached SSA storage descriptors:** Detached FunctionWorkValue rows now borrow a 24-byte-or-smaller address-space/range view from one build-local pool instead of owning repeated optional<StorageLocation> address-space strings. The stable pool is released after every graph projection is consumed. Handoff and release spans plus structured logs expose range count, fixed bytes avoided, pool cardinality/payload, and zero remainder; the dense 10k regression checks byte accounting, repeated-name sharing, release, and records the measurements in its performance artifact. The 10,000-function/500,000-operation VERIFY passed 2/2 CTest targets; its 500,000 storage-bearing value rows save 32 bytes each (16,000,000 bytes total) with one interned address space and a 136-byte estimated pool. Measured semantic-build private and working-set deltas were 803,250,176 and 751,771,648 bytes; these are machine-dependent samples, not proof of whole-build RSS reduction. L11 remains open and is being retried with the existing 24 GiB commit safety floor.

**2026-10-30 L11 detached-row compaction follow-up:** The 10,000-function/500,000-operation density fixture records 112-byte detached operation rows and 104-byte detached value rows versus 288-byte Global DFG source rows, for 88,000,000 and 92,000,000 fewer fixed row bytes respectively. The reductions use checked one-word optional IDs, nullable adjacency-span headers, and omission of provider-only sequence/operand annotations from the class-recovery projection; the canonical Global DFG keeps its original P-code records. Nonempty adjacency ranges refer to pre-reserved sparse directories, preserving source order and PHI edge association. The focused density plus ABI VERIFY passed 2/2 CTest entries; this latest sample's semantic-build private/working-set deltas were 691,126,272 / 634,638,336 bytes, with model query and exact source reload in 5 ms. The higher sampled deltas versus the immediately preceding run show machine/process variation and do not establish a causal whole-build memory reduction. These are row-payload and machine-specific observations, not a whole-build residency bound. The operation-row difference extrapolates to 1.76 GB over 10 million operations before arena payload, sparse descriptors, allocator overhead, and later semantic state, so no fourth L11 retry was started. The 200,000-function full-density gate remains open; model completeness, cold reload, and paired reports still need one successful guarded run.

**2026-10-30 L11 projection-family diagnostics:** The successful `class_recovery.compact_graph_handoff` span and structured log already expose the detached projection estimate by graph manifest, CFG, operations, values, memory accesses, calls/local inputs, profiles/guards, and copied strings. The cancellation span and log now expose the same family totals accumulated up to the last completed function, so the memory-guarded 200k run can identify the dominant retained family without weakening its safety floor. `ClassRecoveryMutationTest.GraphHandoffCancellationReportsProjectionFamilyBytes` cancels after one projected graph and asserts all eight family attributes sum exactly to the reported partial total. The 10k/500k density VERIFY passed and its generated performance artifact reconciles to 182,378,890 estimated bytes: 7,920,000 manifest, 3,920,000 CFG, 60,500,000 operation, 68,000,000 value, 0 memory-access, 32,000,000 call/local-input, 720,000 profile/guard, and 9,318,890 string bytes. The 10k semantic-build private/working-set deltas were 689,602,560 / 646,062,080 bytes. This sample is diagnostic and machine-specific; it does not close L11 or establish that the whole 200k build meets its memory bound. The next guarded L11 cancellation diagnostic prints the per-family partial totals alongside completed functions and operation/value counts.

**2026-10-30 L11 compact local-entry reads:** Class Recovery consumes each `GlobalDfgLocalInputRead` only to discover ABI formals from its storage slice; operation identity and operand ordinal remain in canonical Global DFG and are not needed in the detached semantic projection. `FunctionWorkLocalInputRead` now stores only the interned storage range. The 10k/500k density VERIFY checked 500,000 such rows at 64 bytes source / 24 bytes projected, a 20,000,000-byte fixed-row reduction; the test also verifies the exact aggregate byte equation and the call-only relay ABI-formal integration case. The same edit removed an unused pool pointer from each graph projection, saving another eight bytes per graph (80,000 bytes in the 10k sample; 1.6 MB at 200k). The current tracked projection estimate is 178,298,890 bytes: 7,840,000 manifest, 3,920,000 CFG, 60,500,000 operations, 68,000,000 values, 0 memory accesses, 28,000,000 calls/local inputs, 720,000 profiles/guards, and 9,318,890 strings. The estimate intentionally charges an address-space descriptor per source range before interning, so it drops by 4,000,000 bytes even though fixed row storage drops by 20,000,000. The latest machine sample measured 651,333,632 bytes private growth and 601,845,760 bytes working-set growth during semantic build; the prior density run was higher, so this variation does not prove a causal whole-build RSS reduction. The focused VERIFY passed 2/2 CTest entries. L11 still requires a complete guarded 200k model, query/reload, and report run.

**2026-10-30 L11 compact local-entry handle:** Reduced `FunctionWorkLocalInputRead` again by replacing its per-row 64-bit address-space pointer with a checked 32-bit build-local interner index. `FunctionWorkLocalInputStorage` is now 16 bytes (`uint64_t` offset, `uint32_t` width, `uint32_t` space index); the immutable pool resolves the index while its lexical owner is alive and rejects out-of-range or unrepresentable handles. The final density-plus-cancellation-plus-call-only-relay VERIFY passed 2/2 CTest entries. Its 500,000 local-read rows are 64 bytes in Global DFG and 16 bytes in the semantic projection, saving 24,000,000 fixed row bytes; the 10-million-read linear row-only delta is 480 MB before allocator and interner costs. Because the conservative projection estimator charges one `AddressSpaceId` descriptor for every source read before interning, the aggregate estimate is 174,298,890 bytes with the call/local-input family at 24,000,000 bytes. The artifact records 34,258 ms semantic-build time, 658,124,800-byte private growth, 610,938,880-byte working-set growth, and 6 ms query/source reload; process deltas vary and do not prove whole-build RSS reduction. Canonical Global DFG retains operation/operand provenance, and the focused relay case confirms formal discovery still works. L11 remains open pending full 200k completion.

**2026-10-30 L11 interned detached memory-access descriptors:** `FunctionWorkMemoryAccess` now stores its optional memory-space as a pointer into the build-local address-space pool and its optional normalized base as the same compact 24-byte range view used by SSA storage. Public Global DFG rows retain their canonical owning data; the pool remains alive through all semantic consumers and is released only after projections are destroyed. The repeated-LOAD regression passed its focused VERIFY after these changes and measured 200-byte source rows versus 128-byte detached rows, 72,000 fewer fixed row bytes across 1,000 accesses, 900 exact predecessor IDs in a 7,200-byte arena, and the shared pool count/payload. This is 64,000 fewer fixed row bytes than the preceding 192-byte detached representation for the same access rows; at 10 million such rows the row-only difference would be 640 MB, excluding pool, arena, allocator, and canonical-source residency. The test also continues to validate all field identities and per-access provenance. This is projection-payload evidence only: semantic-build memory is machine-dependent, the density fixture has no LOAD rows, and L11 still needs a complete 200,000-function model/query/cold-reload/report run.

**2026-10-30 L11 representative memory-access density:** The routine 10,000-function density fixture now exercises two real memory facts in every 50-operation body: a four-byte `LOAD` from receiver `RCX + 0x20`, and a four-byte `STORE` to `RCX + 0x28`. The fixture profile explicitly defines `RCX` as the pointer formal. Its paired reports show the low P-code address calculations and LOAD/STORE rows, then the semantic model's sampled field observations and aggregate shape. The complete model asserts 10,000 functions, 500,000 operations, 20,000 memory accesses, 20,000 must-strength field observations, 10,000 independent object groups sharing one observed layout shape, and zero frontiers. The generated artifact reconciles to 183,488,890 estimated detached projection bytes, including 2,640,000 bytes of memory-access facts; semantic model build took 89,818 ms and model query plus exact source reload took 9 ms in that sample. The paired report snapshots were regenerated and the Mermaid CTest validator passed for the checked-in and build-generated report roots. This closes the zero-memory-density gap in the 10k analog only. The full 200,000-function / 10-million-operation L11 model, cold reload, and paired-report gate remains open; keep the 24 GiB available-commit safety guard unchanged.

**2026-10-30 L11 semantic-build telemetry and type-transfer staging:** The 10k representative-density performance artifact now samples private bytes and working-set bytes after selected aggregate semantic-build spans, with separate type-transfer seed/state/transition counts. Both `class_recovery.value_type_constraints` passes on this fixture seeded and processed 490,000 unique states, examined 450,000 candidate transitions, and added zero new evidence. To lower temporary lookup overhead while preserving deterministic relation traversal order, `propagate_type_use_constraints` now builds CSR adjacency over dense occurrence IDs and stores strongest strength plus depth in one hashed state table instead of two ordered maps. `ClassRecoveryTypeCapabilityConstraints.*` passed 2/2 CTest entries, and the 10k representative-density VERIFY passed 2/2 entries after the change. This sample measured an absolute peak of 1,434,718,208 private bytes (a 1,343,283,200-byte phase delta), essentially unchanged from the prior 1,434,046,464-byte peak; it does not demonstrate a whole-build peak-RAM reduction. The same 10k model spills 652,835,936 bytes of fixed-table payload, so linear extrapolation is about 13.1 GB at 200k before unmodelled overhead. The dense 200k test now sets a bounded test-only 16 GiB spill limit and checks for 20 GiB of free space on its temporary volume in addition to the 24 GiB available-commit floor. No 200k retry was made because the current machine's measured starting commit margin was insufficient; L11 remains open pending a complete run with adequate headroom, model queries, cold source reload, and paired reports.

**2026-10-30 L11 process spill-budget reconciliation:** The dense fixture's 16 GiB per-model spill allowance could not be honored by the process-wide 5 GiB cap in `TemporaryMappedIndexFile::create`, so the projected ~13.1 GB fixed-table spill would have failed even with adequate RAM and disk. The process-wide aggregate spill-file cap is now 16 GiB, still shared by all live model generations; the independent page-frame cache remains capped at 64 MiB. The isolated spill regression asserts the cap from the `class_recovery.query_index.spill` telemetry attribute, while the existing L11 preflight continues to require 20 GiB free disk and the 24 GiB available-commit floor. The focused spill target passes. The 200k workload was not rerun because available commit remains below a safe execution margin; L11 is still open.

**2026-10-30 L11 direct-seed type-transfer pruning and budget sizing:** `propagate_type_use_constraints` now indexes canonical direct type evidence by dense occurrence in a compact CSR directory, orders equivalent interpretations by certainty, and adds a direct state to the bounded worklist only if an eligible transfer reaches a destination without equal-or-stronger direct support. The canonical direct evidence remains queryable; the transfer helper is shared by pruning and fixed-point propagation, and propagation rechecks direct coverage before adding derived facts. Aggregate spans/logs and the 10k performance artifact expose direct evidence rows/states, pruned states, pruning relation checks, and the remaining active worklist counts. The 10,000-function/500,000-operation density VERIFY passed with 1,030,000 occurrences, 1,040,000 relations, zero frontiers, two exact source reloads, and an 18 ms query/reload stage. Each of its two type-transfer passes indexed 510,000 direct evidence rows, represented 490,000 unique direct states, pruned all 490,000 because their exact destinations were already covered, and checked 930,000 incident relation entries; the active worklist contained zero states and derived no redundant evidence. To ensure the required 200k projection is not truncated by fixed ceilings, inventory budget calculation is now centralized in `semantic_type_transfer_work_budget_for_inventory`, with hard caps of 25,000,000 relation rows and 15,000,000 type-evidence rows. `DensityCapsCoverTheTwoHundredThousandFunctionTier` checks both the projected 20.8 million relation / 10.2 million evidence rows and the bounded 25m/15m clipping case, including the derived 41.6m visit allowance. All 12 `ClassRecoveryTypeCapabilityConstraints.*` tests and the 10k density VERIFY passed. The sampled semantic-build private peak was 1,439,686,656 bytes, slightly above prior machine samples; these counters and fixed-row bounds do not establish whole-build RSS savings. The 200k test was not rerun because prior attempts stopped at the unchanged 24 GiB commit floor; full L11 remains open.

**2026-10-30 L11 incremental Global DFG publication validation:** `GlobalDataFlowService::build_functions` now computes no-return transitions from only entry summaries touched by each batch and avoids rebuilding the complete function-entry index for call-free append batches without indexed absolute-memory state. Replacements, calls, overlays, absolute-memory intervals, and other target-index states retain the full-index fallback. A regression covers non-returning and returning aliases sharing one entry across separate batches, verifies the append path, checks retraction of the all-alias no-return proof, and resolves both aliases from a later caller. The representative 10k/500k density fixture captures every publication span and asserts all 40 batches use `append_only_entry_rows` and `affected_entry_deltas`, with zero no-return eligibility changes. The generated artifact reports 34,345.9 ms total Global DFG batch-span duration, 146,501 ms semantic-build duration, 1,030,000 occurrences, 1,040,000 relations, zero frontiers, and 9 ms for model queries plus exact source reload. The focused no-return filter passed 6/6 tests, and the 10k density VERIFY passed twice (2/2 CTest targets each run), including after adding the span assertions. The latest process sample measured 89,681,920 bytes of private growth during DFG publication and a 1,027,407,872-byte private peak delta during semantic build; these machine-specific observations do not prove a causal whole-build reduction or satisfy the 200k memory bound. Current available commit was 8,280,207,360 bytes, below the unchanged 24 GiB guard, so no new 200k attempt was made. Full L11 completion, including model completeness, query/cold reload, and paired reports, remains outstanding.

**2026-10-30 L11 stage-span boundary correction:** The 10k performance artifact exposed telemetry spans that recorded `result(...)` but remained alive until the enclosing build function returned. This inflated measured durations for machine-data manifest capture, compact graph handoff, durable identity indexing, CFG release, and the two type-seeding stages; earlier per-stage values from those spans are not valid stage timings. Their owners now close explicitly at each stage boundary, and the density test sums six sequential stage durations and requires the sum to remain below the enclosing `class_recovery.build` span. The refreshed 10k VERIFY passed 2/2 CTest targets and reports 187,569 ms total semantic build, 29,391.5 ms graph handoff, 4,606.05 ms durable identity indexing, 9.36 ms CFG release, 55.80 ms operation type seeding, 13.05 ms pointer-access seeding, 1,118,236,672-byte private high-water, 1,251,459,072-byte working-set high-water, 1,030,000 occurrences, 1,040,000 relations, zero frontiers, and 36 ms for queries plus exact source reload. These corrected measurements identify the actual handoff cost but do not establish a 200k memory bound or a whole-build residency improvement. The current available commit is 23.41 GiB, below the unchanged 24 GiB guard; the full 200k L11 run remains unattempted and open.

**2026-10-30 L11 semantic fact-page compression:** Page-backed semantic spill now writes independent lossless zlib extents of at most 64 KiB, keeps incompressible extents raw, accepts the serializer's non-monotonic logical write order, restores sparse logical ranges as zeroes, and validates the logical/physical extent directory before reads. Per-model/process logical spill reservations and the 64 MiB process page-cache limit remain unchanged; the physical payload is capped by the logical reservation. `fact_page_file_copy` spans report logical/physical bytes, savings, compressed/raw extent counts, and directory capacity. The 10k representative-density VERIFY passed 2/2 CTest targets and generated paired semantic/Global DFG reports plus a performance artifact: 361,765,936 logical fact-page bytes became 68,591,319 physical bytes (293,174,617 saved, 81.0%), with 5,543 compressed extents and a 194,208-byte directory. The artifact reports a 105,084 ms semantic build and 113 ms for model queries/source reload. The page-copy span was added to the stress fixture's bounded capture allowlist, and the test now requires measurable compression on this representative input. Small early occurrence-identity directories through 1 MiB follow the configured page policy; larger lookup-hot directories keep the contiguous file-mapping path. The query-index spill VERIFY and all 17 matching spill tests pass, including raw fallback, compression, eviction, snapshot reload, and storage equivalence. This is a measured reduction for the 10k analog, not proof of 200k temporary-disk or process-memory fit. At the latest sample available commit was 18.62 GiB, below the unchanged 24 GiB safety floor, and C: had 6.44 GiB free, below the 20 GiB dense-tier preflight; no 200k run was started. L11 remains open.

**2026-11-02 L11 P-code descriptor-handle compaction:** The detached operation row now stores 32-bit indices for its optional P-code output range, sparse input-range directory, and build-wide memory-space interner instead of three process-local pointers. The canonical Global DFG operation remains unchanged. Index resolution checks sentinel and directory bounds, and the maximum 32-bit value is reserved for absent descriptors. The density test requires row savings from both compact operation addresses and narrowed P-code handles. Focused density+ABI VERIFY passed 2/2 CTest entries and confirmed 96-byte projected operation rows versus the prior 112-byte layout; the density artifact's report snapshots verified. At 10 million operations the measured 16-byte row reduction is 160,000,000 bytes before the graph-level pool-owner pointer (8 bytes per function). The initial 88-byte layout expectation was incorrect for the MSVC ABI and was corrected from the generated artifact. The existing L11 commit-headroom guard remains unchanged, and no whole-build bound is claimed.

**2026-11-02 P10 compact external effect contracts:** `ProgramSemanticModel` now stores external lifetime-effect and exact memory-no-write contracts as fixed rows plus per-family UTF-8 arenas instead of per-contract `std::string` and `Address` objects. Owning `get()`/iteration copies only the selected row's two strings; snapshots preserve their existing contract arrays and canonical ordering. Both rows and text participate in the common spill mapping and bounded page cache through one default-on `page_back_external_effect_contracts` switch, with per-family resident/payload/page-byte span and log metrics. `ExternalEffectContractsUseBoundedFactPages` forces eviction using a 16-byte page and one-frame cache, checks exact IDs, target addresses, lifetime flags, mapped opt-out, telemetry, and file cleanup. The focused spill case passed, including snapshot VERIFY. This closes the external-contract storage family gap only; broader P10 fact-family, whole-build residency, and L11 dense-tier gates remain open.

**2026-11-02 P10 external-contract staging reduction:** Build canonicalization no longer clones provider-owned lifetime/no-write contract objects and their strings into duplicate vectors before compact-row insertion. One generic validator sorts non-owning ordinal directories first by contract ID (to reject duplicate identities), then by `(address space, target offset, contract ID)` (to reject duplicate exact targets and produce canonical order). Those same directories validate typed no-write overlay ownership and perform binary-search exact-target lookups, replacing the previous copied-address `std::map` and owning-ID `std::set` structures. The no-write directory is released after compact-row insertion; the lifetime directory remains live for both external-effect lookup passes and is released immediately after the final per-operation CFG-epoch assignment. Handoff and release spans/logs record family counts, retained/released ordinal capacity, compact row/text payload, last consumer, and zero remainder. `AppliesExternalLifetimeEffectContracts` supplies two out-of-order contracts from each family, checks canonical reads and identical model identity after reversing provider order, and verifies the distinct release timing. Unit coverage rejects duplicate IDs in both families and duplicate targets in both families; the no-write integration still verifies the exact typed overlay lookup. Focused snapshot VERIFY passed, including paired reports. The staging directory costs `O(contract count)` fixed-width ordinals and `O(N log N)` comparisons; unlike the previous map/set design, it does not retain per-entry tree nodes or duplicate address-space/contract-ID strings. It does not close the broader P10 whole-model staging/residency gate or L11.

**2026-11-02 P2/P10 compact call-effect identity handoff:** Detached call-effect values now borrow the exact call-site string from their function's already-detached call-boundary row, using the immutable source Global DFG `call_site_index` to locate it. This removes one owning `std::string` row and repeated ID characters for each generated register effect without allocating a second function-sized hash map; malformed or unmatched IDs retain an explicit owning fallback. The pre-handoff projection estimate charges only those fallback copies so its budget model matches the actual detached representation. Handoff span/log counters report total references, matched and fallback counts, fixed string-object slots avoided, and a lower-bound character-byte estimate. `KeepsRepeatedCallsiteArgumentsAndReturnsSeparate` remains a semantic regression for distinct arguments and RAX returns and now asserts span/log parity and the reuse strategy. Three focused VERIFY runs each passed both registered CTest targets; the direct GoogleTest case passed after the final binary, and the report snapshots verified. These per-row estimates do not establish whole-build RSS reduction or close P10/L11.

**2026-11-02 L11 representative-density recheck:** `ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` passed in VERIFY mode (both registered CTest targets passed). The artifact reports 10,000 functions, 500,000 Low P-code operations, 1,030,000 occurrences, 1,040,000 relations, zero frontiers, 112 ms for query plus exact source reload, and semantic-build peaks of 1,112,252,416 private bytes / 1,241,456,640 working-set bytes. At this checkpoint 581,563,064 bytes of fixed-table payload were backed, and 361,765,936 logical fact-page bytes occupied 68,595,630 physical bytes. This is a measured 10k workload only; it does not establish a 200k extrapolation or close P2/P10 whole-build residency. Available commit was 22.6 GiB, below the unchanged 24 GiB dense-tier preflight, so the 200k tier was not started and L11 remains open.

**2026-11-02 broad Class Recovery VERIFY after report refresh:** `build.bat class_recovery --test --snapshot-mode=VERIFY` passed all 3 CTest targets. The main executable ran 303 tests: 302 passed and `ClassRecoverySnapshotStore.ProcessQuotaWorker` was skipped by its process-quota guard; three other tests remain marked DISABLED. The Mermaid validator passed. This confirms the previously refreshed report snapshots against the current build. It does not close L11: the representative 200k density tier remained below its unchanged 24 GiB preflight and was not attempted.

**2026-11-02 P2/P10 compact local STORE-address summaries:** Replaced per-function nested `set`/`unordered_map` address summaries with contiguous function rows, sorted per-function address-space slices, and a shared sorted byte-range table. The service sorts borrowed immutable STORE references in one reusable per-function scratch vector and reports its peak capacity. It materializes exact ranges only after proving a space contains one exact symbolic base and no unknown-address STORE; multiple bases and unknown/unscoped effects keep conservative LOAD-candidate behavior without retaining unusable range capacity. `MultipleLocalStoreBasesKeepLoadCandidateConservative` checks the multi-base fallback; ordinary exact-source, packed, overlap, volatile/atomic, and interprocedural route cases passed. Span and structured-log tests check per-directory capacity, scratch, release strategy, and zero remainder. The 10k representative-density VERIFY passed with 10,000 functions and 500,000 Low P-code operations; reported local summary capacity was 995,188 bytes (120,000 function / 679,728 address-space / 194,208 range bytes), with 8 bytes peak sort scratch. The prior same-fixture estimate was 9,313,756 bytes, an 89.3% decrease in reported staging estimate; this is not a before/after RSS measurement, and allocator metadata remains excluded. The 200k tier, full post-change suite, broader P2/P10 residency proof, and L11 remain open.


**2026-11-02 full Class Recovery VERIFY after the STORE-summary refactor:** `.\build.bat class_recovery --test --snapshot-mode=VERIFY` passed all 3 CTest targets. The main executable ran 304 tests across 55 suites: 303 passed, `ClassRecoverySnapshotStore.ProcessQuotaWorker` was skipped by its process-quota guard, and three tests remain disabled. Loader identity passed, and Mermaid validation parsed 5,894 diagrams across 825 reports. This validates current Class Recovery behavior and checked report snapshots after the local STORE-summary change; it does not close the 200k L11 workload, broader P2/P10 residency gates, P12 audit, or the full Program Semantic Model objective.

**2026-11-02 P5 equality-safe affine scalar guard projection:** Rule set v46 extends scalar guard rebasing across the existing exact call-only ABI relay when the call actual is a bounded, same-width chain of `INT_ADD`/`INT_SUB` operations with one ordinary constant operand. For equality and inequality predicates without operand masks, it compares the root scalar against the correspondingly adjusted bit-vector literal using the exact P-code width's modular arithmetic. It retains every affine source value and operation occurrence as proof support; it does not assert that the computed actual is an exact alias or grant `ExactBits`/`SameType`. The integration fixture checks an exact-copy positive route, a stale changed-constant negative route, a partial `SUBPIECE`/`INT_ZEXT` negative route, and an affine `selector + 1` positive route through caller -> relay -> reader. The reader's `selector == 7` condition matches the affine caller's `selector == 6`; exact constant operands are normalized to width-aware bit-vector keys before call substitution and when comparing scalar equalities, so an affine-adjusted literal compares consistently with a plain caller literal. The test checks MAY type-assignability and arithmetic provenance, exact-value-group separation, OTel counters, logs, and paired DFG/semantic reports. Masked guards, ordering predicates, width changes, mapped-address constants, cycles, ambiguous inputs, and over-budget affine chains intentionally remain unsupported. Snapshot schema is unchanged; v45 snapshots retain historical semantics. This closes this affine equality case only; the broader P5 matrix, P10/P12 gates, L11 dense tier, and complete PSM objective remain open.

**2026-11-02 P5 affine modular-boundary coverage:** The same integration fixture now adds three width-sensitive routes without changing production rules: `UINT32_MAX + 8` proves that a 32-bit `INT_ADD` wraps to the reader's selector value 7; `8 - 1` exercises the supported `x - constant` form; and `1 - 0xfffffffA` is deliberately left unresolved even though it also evaluates to 7 modulo 2^32. Positive routes retain MAY-only type-use relations with the exact arithmetic operation, caller call-boundary, and projected call provenance; their computed values stay out of the source selector's exact-value group. The reversed subtraction must have no relation, while the model retains its aggregate unsupported guard-projection frontier. The focused integration test and both paired reports pass; Mermaid's parser accepts all 45 diagrams across those two reports. This adds boundary coverage for the bounded affine rule only and does not close the broader P5, P10/P12, L11, or complete PSM objective.

**2026-11-02 P5 no-wrap unsigned ordered scalar guards:** Rule set v47 adds a sufficient unsigned-order subset for same-width affine actuals. `x + d <[=] c` is rebased to `x <[=] c - d` only when the adjusted bound is representable; `x - d >[=] c` is rebased to `x >[=] c + d` under the analogous no-underflow bound. Ordinary unsigned literals are compared using width-qualified numeric keys so the adjusted callee bound matches the same caller literal. The opposite directions, masks, signed predicates, width changes, and wrapped alternatives remain unresolved. `RebasesNoWrapUnsignedRangeGuardAcrossCallOnlyRelay` checks the positive `selector < 6` / `selector + 1` route through two call hops, a weaker `selector < 7` / `selector + 2` route, and a near-`UINT32_MAX` caller; `RebasesNoUnderflowUnsignedLowerBoundAcrossCallOnlyRelay` checks the positive `selector >= 6` / `selector - 1` route and the insufficient `selector >= 5` route. Both tests require MAY-only field type relations, computed-operation and call-hop provenance, frontiers for unsupported cases, span/log counters, and paired semantic-model/Global DFG reports with register traversals. The focused snapshot REWRITE passes both integration cases and their paired CTest entries. Schema is unchanged; v46 and older snapshots retain historical guard interpretation. This closes only these sufficient ordered-rebase examples and literal canonicalization; P5, P10/P12, L11, and the complete PSM objective remain open.

**2026-11-03 P5 unsigned range implication across projected calls:** Rule set v48 compares bounded unsigned guard intervals after normalizing affine call actuals. For one normalized value and width, a caller route may prove a source route when both predicates carry the same explicit `must` or `may` strength and the caller interval is a subset of the source interval. The derivation preserves MAY certainty, rejects empty intervals and masks, and never treats signed order or unknown/hypothesis predicates as ranges. The implementation probes the sorted caller-guard route by canonical subject and comparison operator, retaining logarithmic lookup for exact atoms and `O(log N + matching thresholds)` work for range atoms instead of scanning every guard predicate. The upper-bound fixture checks `selector <= 4` against a rebased `selector < 6`; the lower-bound fixture checks `selector > 6` against `selector >= 6`, both through two call hops and affine `+1` / `-1` actuals. The weaker and wrapping routes remain unresolved. Tests require MAY relations, arithmetic and callsite provenance, span/log counters, and regenerated semantic-model/Global DFG reports. This extends only the safe unsigned interval implication case; the complete P5 type-solver gate and broader PSM plan remain open.

**2026-11-02 P10 snapshot reload ownership:** The internal snapshot decoder now returns its freshly decoded mutable model under one owner. `decode_snapshot` moves that owner into identity normalization, query-index reconstruction, and configured row spilling, then converts it to the public immutable model handle. It no longer clones every decoded table before rebuilding derived indexes. The bounded codec cancellation/round-trip integration case checks the service span reports `move_decoded_model`, no whole-model copy, and one owner before reindexing; canonical model identity and byte-for-byte round trip remain unchanged. This removes one temporary whole-model copy on reload, but does not reduce build-time row staging or make 200,000-function RSS bounded; P10 and L11 remain open.

**2026-11-03 P10 type-evidence pre-index spill and P12 stage-span scope:** After the final type-constraint producer/consumer and source-inventory revision check, Class Recovery now canonicalizes type evidence, retains a copied-width first-evidence index, and pages the finalized table before final query-index construction. The zero-resident-threshold receiver-projection regression verifies spill telemetry/logging, post-build page-backed access, and unchanged projected fields; the full 27-test regular-type-graph filter passed. A first spill placement was too early and the full VERIFY suite caught indexed type-evidence access in final type constraints; the spill was moved behind that pass, after which the failing lifetime case and all 290 selected non-scale tests passed (one quota worker skipped by design). The sparse 200k VERIFY then passed with 200,000 graphs, 199,999 calls, 999,999 occurrences, 399,999 relations, zero frontiers, 4,213,694,464-byte private peak and 4,136,357,888-byte working-set peak. That run exposed five spans whose lifetimes included the build tail. Their RAII owners now close at the operation boundary, and the scale fixture guards each below 60 seconds. Final VERIFY passed both CTest targets; the measured model build was 218.286 seconds and the test took 325.10 seconds. The largest currently valid aggregate stages were compact graph handoff (52.547 seconds) and durable identity indexing (17.020 seconds); memory-state invocation-route binding was 385.452 ms. This corrects stage accounting and pages one finalized fact table before query-index construction, but peak semantic-build private memory remains about 4.21 GB. The separate 10M-operation L11 density tier and broader P2/P10 whole-model residency/throughput gates remain open; available temporary disk was below its unchanged 20 GiB preflight.

**2026-11-02 P2 compact graph-handoff cursor reuse:** `function_work_graph_compaction_plan` now reuses one build-local vector for per-block membership cursors instead of allocating one vector for every function. The scratch buffer retains at most 64 KiB; a larger one-graph cursor is released immediately, and all scratch is released before the stage ends. Span and lifecycle log fields expose capacity-growth count, peak capacity, oversize releases, release state, budget, and strategy. The sparse 200k VERIFY passed both registered CTest targets and asserted fewer than 16 growths, no oversize releases in the fixture, a peak no greater than 64 KiB, and zero post-stage capacity. The compact handoff took 37.423 seconds versus 52.547 seconds in the preceding scoped run (28.8% lower); because this is not a controlled benchmark, only the stage observation is reported as a comparison and the total model-build reduction is not attributed to this change. The overall test took 230.96 seconds; model build took 133.619 seconds. This removes per-function short-lived allocation churn for the bounded cursor and makes its retained memory explicit, but it does not close P2/P10 whole-build residency, L11 density, or P12 release gates.


**2026-11-02 P2 bounded graph-handoff cursor and cold-body audit:** The compaction handoff now reuses one per-build operation-membership cursor vector instead of allocating one per function. The retained capacity cap is 64 KiB; oversized cursors are released before the next graph lease and all scratch is released at stage completion. OTel span and lifecycle-log attributes expose strategy, capacity growth, peak and release bytes, oversize releases, and budget. The sparse 200k VERIFY passed both CTest targets and asserted fewer than 16 growths, no oversize releases, a <=64-KiB peak, and zero post-stage capacity. The handoff took 37.423 seconds versus 52.547 seconds in the preceding scoped run (28.8% lower); the comparison is same-fixture but uncontrolled, so the total model-build delta is not attributed to this optimization. A targeted cold-body audit found that reviewed public roots acquire before taking the service lock and internal call/tail/traversal reload helpers unlock and revalidate the snapshot. Existing barrier tests already cover cold multi-target memory and return, nested call effects, stack-argument resolution, value-flow, contextual/discriminator reads, and publication while reload is blocked. No duplicate test was added. This does not close P2's broader cancellation/streaming/all-entry-point review, P10 whole-build residency, L11 density, or P12 release audit.

**2026-11-02 23:56 UTC P4/G07 local stack-coordinate slice (validated):** Began replacing the blanket stack-row omission with a safe, bounded subset. The exporter accepts exact must-strength frame fields only when their evidence is complete, nonrecursive, non-dynamic, and owned by the function containing the access. Each transient Global DFG coordinate carries that owner. The resolver rejects a foreign root and stops a root-local stack query at a nested CALL with the explicit `stack_frame_activation_context_unavailable` reason, unless an exact session-scoped no-write contract preserves that memory history. Stack rows are capped at 65,536 and the overlay reports retained and omitted counts. Focused Class Recovery REWRITE and VERIFY runs passed positive local STORE resolution and negative cross-frame, nested-call, and recursive-frame cases; generated semantic and raw Global DFG reports matched their snapshots and show the local `0x2a` MUST route beside both Unknown boundaries. The exact no-write contract regression also passed, confirming the exception remains intact. Final Mermaid validation parsed 6,068 diagrams across 835 reports. This closes only root-query owner-local exact stack coordinates. Caller-stack arguments, nested/cross-frame bindings, recursive activation identity, frame escape/lifetime, aliases, dynamic layouts, and the rest of G07 remain unsupported, so P4/G07 remains open.

**2026-11-03 00:46 UTC L11 dense-tier preflight retry:** With startup resources above the unchanged 20 GiB TEMP and 24 GiB available-commit thresholds, reran the opt-in 200,000-function / 10-million-operation representative-density gate through the explicit disabled-test wrapper. It safely skipped at graph publication after 142,592 functions (7,129,600 operations, 7,557,376 values, 285,184 memory accesses) when system available commit reached 25,690,816,512 bytes, about 75 MiB below the required 24 GiB. The append-only body store held 142,592 records (3,305,091,827 encoded bytes / 246,756,853 compressed bytes); process private/working-set deltas were 581,222,400 / 575,311,872 bytes. No semantic model build, query, reload, or L11 report assertion ran. Loader identity and Mermaid CTest follow-ups passed; one OTLP HTTP exporter connection diagnostic appeared. This is a guarded skip, not completion evidence; no guard or safety threshold was weakened.

**2026-11-03 01:54 UTC P4/G07 exact caller-stack object through a direct leaf call:** Global DFG now recognizes a caller-owned stack-memory query that crosses one direct call to a leaf callee when the exact ABI pointer argument names the queried address. For normalized `RSP` accesses, the resolver treats the existing displacement as relative to function-entry SP instead of adding the live prologue-adjusted RSP a second time; the fixture proves caller `RSP-0x18` and callee `RCX+8` describe the same address for an object at `RSP-0x20`. Owner discharge is query-local and occurs only after exact unique pointer binding to a direct leaf, preserving Unknown for nested, recursive, indirect, ambiguous, or foreign-frame routes. `ClassRecoveryStackMemoryIntegration.ResolvesPassedStackObjectThroughDirectLeafCall` asserts the exact `0x5a` memory value, callee STORE and caller CALL provenance, `RCX+8` mapping, telemetry, and paired reports. Little-endian input metadata makes the semantic report's current-memory row complete; its interprocedural route shows the caller/callee address equivalence. Focused REWRITE and VERIFY passed, and Mermaid validation parsed 6,092 diagrams across 839 reports. This is a single-call positive slice, not a dynamic activation-token implementation: transit chains, escaped-frame lifetime, recursive activations, and general G07 memory epochs remain open, so the P4/G07 gate stays unchecked.

**2026-11-03 02:24 UTC P4/G07 direct-call stack-object relay:** Extended the query-local stack-frame proof through a non-leaf pointer-only relay. The initial direct call now discharges the caller frame owner only after one exact unique ABI pointer-base substitution; each subsequent direct call independently binds the same translated address before entering its target. The three-function fixture checks caller `RSP-0x18` → relay `RCX+8` → leaf `RCX+8`, MUST value `0x6b`, and provenance for both CALL operations plus the leaf STORE. Per-hop spans now carry bounded caller, call-site, target, base, and signed-offset details, and the test checks the owner discharge in a relay with nested calls followed by a distinct exact leaf binding. The semantic report generator now renders negative offsets as `-0x18` and route mappings as `base -0x18 → base +0x8`, not malformed or duplicated signs. Paired report snapshots pass VERIFY. This remains exact known direct-call pointer forwarding; it does not create general dynamic activation identities, prove recursive frame lifetime, resolve indirect/ambiguous routes, or implement the rest of G07. P4/G07 remains unchecked.

**2026-11-03 02:43 UTC P4/G07 exhaustive singleton indirect stack-object binding:** Query-local stack-owner discharge now also accepts one indirect hop when the query-pinned target set contains exactly one installed target and has no residual alternative. The resolver still requires a unique exact ABI pointer-base substitution for that candidate; open or multi-target CALLIND sets retain the frame owner and uncertainty. The Class Recovery integration runs the same caller/leaf fixture under both target states: the exhaustive singleton resolves the post-call LOAD to MUST `0x7c`, while the known candidate plus residual remains partial with an explicit Unknown and no MUST promotion. Both scenarios assert target-epoch/owner telemetry as applicable and generate semantic-model plus raw Global DFG reports. Focused REWRITE/VERIFY pass, and the Mermaid validator parses 6,178 diagrams across 851 reports. This adds one safe closed-indirect case only; polymorphic multi-target stack binding, dynamic activation identity, recursive frame lifetime, ambiguous pointer bases, and symbolic points-to analysis remain open. P4/G07 remains unchecked.

**2026-11-03 02:55 UTC P4/G07 exhaustive polymorphic indirect stack-object binding:** A query-pinned CALLIND target set is now eligible for query-local stack-owner discharge when it has one or more installed candidates and no residual alternative. Each candidate independently proves one exact ABI pointer-base substitution; its translated base, memory query, value and STORE provenance remain on that candidate's target-guarded route. The integration asserts two separate MUST values (`0x7c` and `0x9d`) and their distinct target guards/provenance for an exhaustive two-writer dispatch. The companion open-set case retains both candidates plus a residual Unknown and discharges no owner. Focused REWRITE and VERIFY, four direct selected GoogleTests, all 6,224 Mermaid diagrams across 855 reports, and `git diff --check` pass. This closes the two-candidate fixture only; target-specific no-write/disjoint-write memory preservation, dynamic activation identity, recursive frame lifetime, ambiguous pointer bases, and general symbolic alias analysis remain open. P4/G07 remains unchecked.

**2026-11-03 03:37 UTC P4/G07 closed-CALLIND disjoint stack write:** A high-value fixture now seeds caller `object+8`, then dispatches to one target that overwrites `object+8` and another that writes only `object+12`. Global DFG proves the exact target-specific store ranges do not overlap and returns guarded MUST values `0x7c` and `0x4a`; the preserved value retains caller STORE/CALL provenance and excludes the neighboring STORE. The first run exposed a resolver-depth issue: the CALL memory resolver entered at depth one, and its pre-call query incorrectly treated the same caller frame as a nested activation. The resolver now re-roots only same-owner caller-side pre-call memory queries at depth zero; callee queries retain the incremented depth and still require exact owner discharge. Report review also found that a preserved caller value had no callee STORE provenance, so its exact candidate base pair was lost for multi-target calls. A unique target guard now selects only that candidate's already-proven memory-base binding; ambiguous guards still cannot merge candidate mappings. The test checks `caller RSP-0x18` to `callee RCX+0x8`, the complete read, no stale Class Recovery invocation-binding frontier, and the paired semantic/raw reports. This closes the tested disjoint-memory route only; general aliasing, open targets, recursive activation identity, escaping frames, and full G07 remain open.

**2026-11-03 04:30 UTC P4/G07 closed-CALLIND no-write leaf:** The disjoint-stack fixture now adds a third exhaustive candidate with a complete leaf body and no memory accesses. The post-call object+8 query returns three distinct guarded MUST alternatives: `0x7c` from the exact overwrite and `0x4a` from both the neighboring object+12 store and the no-write target. Class Recovery now completes the no-write route without fabricating a callee pointer-base mapping or leaving `memory_state_invocation_binding_incomplete`. The proof requires one exact target function key from the route guard, candidate-set membership, a complete modeled CFG, no nested call, and no known or unknown write effect. The detached graph projection preserves `has_unmodeled_control_flow` so unsupported transfers cannot pass that check. Binding uses a temporary 8-byte-per-target-fact occurrence index with binary lookup and exposes row, capacity, proof-count, and lookup OTel fields/logs. The test checks the complete three-value result, caller STORE/CALL provenance on preserved branches, complete invocation routes, no stale frontier, and no-write telemetry. Its semantic report shows all three paths and no unresolved frontier. Focused REWRITE/VERIFY, the stack regression filter, all 14 memory-state integration tests, and Mermaid validation across 6,266 diagrams / 859 reports passed. Twelve older semantic memory reports were refreshed after line-level comparison showed their only differences were redundant positive/negative offset signs. This does not close open-target or unknown-effect routes, non-leaf calls, dynamic stack-frame identity, recursion, general aliasing, or P4/G07.

**2026-11-03 04:48 UTC P4/G07 exact stack coordinate with residual CALLIND:** The open-target/no-write regression exposed that `create_memory_region_overlay` discarded an otherwise exact local stack coordinate whenever its semantic object group was incomplete. Relaxed that gate only for coordinates whose stack origin, function owner, static lifetime epoch, and access function all match exactly; non-stack groups remain gated by `group.incomplete`. Global DFG still sees the residual CALLIND target, returns an explicit Unknown, and marks the whole query partial, while the known no-write route retains the caller's pre-call STORE and target guard. The integration checks the coordinate is present, the route is preserved, the residual remains unresolved, and the overlay span reports incomplete-group stack candidates. Paired reports are generated at [semantic model](../../services/class-recovery/tests/reports/semantic_model/OpenIndirectNoWriteCandidateRetainsUnknown.md) and [raw Global DFG](../../services/class-recovery/tests/reports/global_dfg/control_flow/OpenIndirectNoWriteCandidateRetainsUnknown.md). This does not add dynamic activation identities or close the residual path.

**2026-11-03 04:52 UTC P4/G07 residual-route validation:** The new open-target no-write case passes focused REWRITE and VERIFY, and the broader stack-memory filter passes all five GoogleTests plus loader identity. Both generated reports are included in the repository-wide Mermaid run: 6,308 diagrams across 863 Markdown reports parse, and `git diff --check` passes. The result confirms route-level MUST under an exact candidate guard can coexist with whole-query partial/Unknown state; it does not close dynamic stack activation or general G07.

**2026-11-03 05:27 UTC P4/G07 shared-helper stack-route regression:** Added `ClassRecoveryStackMemoryIntegration.SharedCalleeKeepsDistinctCallerStackObjectsAndValues`. Two caller functions pass different stack objects and RDX values to one helper whose single static STORE writes through RCX+8. The test asserts that both frame-relative field coordinates are `entry RSP-0x18` (object base `entry RSP-0x20` plus eight bytes), yet retain different region identities and their own function owners. Each post-call memory query retains its caller CALL and the shared helper STORE; each explicit `resolve_call_input` resolves to the corresponding caller-owned SSA COPY and constant. The semantic report adds a Mermaid diagram showing both invocation routes into the shared helper, and the paired raw Global DFG report shows the two caller graphs plus the common target. This validates two distinct caller contexts for an acyclic shared helper; it does not add per-invocation rows to the static overlay or solve repeated/recursive activation identity. P4/G07 remains open.

**2026-11-03 05:27 UTC L11 resource-guard retry:** Re-attempted the disabled 200,000-function / 10-million-operation density gate because startup reported about 27.5 GiB available commit and 28 GiB free disk. The unchanged system-commit safety guard stopped publication after 60,672 functions and 3,033,600 operations at 25,240,166,400 available-commit bytes (below the 24 GiB floor). Graph-phase private-memory delta was 274,677,760 bytes; the full attempt took 248.5 seconds before the guarded skip. It did not build the semantic model, query/reload the projection, or produce L11 completion evidence. Loader-identity and Mermaid CTest post-checks passed; the wrapper's zero exit is not counted as an L11 pass. L11 remains open.

**2026-11-03 05:34 UTC P4/G07 shared-helper validation:** Focused REWRITE and VERIFY both pass `ClassRecoveryStackMemoryIntegration.SharedCalleeKeepsDistinctCallerStackObjectsAndValues`; VERIFY reports one selected GoogleTest passed (59 ms), while the paired loader-identity executable had zero matching cases under the filter. A targeted parse accepted all Mermaid blocks in the new semantic-model and Global DFG reports (43 diagrams counted including one duplicate temporary copy). The assertions demonstrate query-time callsite-separated values, caller-owned `RSP-0x18` fields, and shared STORE/CALL provenance only. This still does not create durable invocation-specific overlay rows or model recursive/dynamic frame identities; P4/G07 remains open.
**2026-11-03 05:54 UTC P4/G07 sequential shared-helper memory epoch regression:** Extended `ClassRecoveryStackMemoryIntegration.SharedCalleeKeepsDistinctCallerStackObjectsAndValues` so caller A invokes the same helper twice on one stack object (`0xa1`, then `0xc3`) and reads after each call; caller B invokes it once with `0xb2` on a different object at the same frame offset. The test requires A's second LOAD to retain the A2 CALL and shared STORE provenance while excluding the superseded A1 CALL, then resolves each of the three RDX call inputs back to the correct caller COPY/constant. All three memory queries are complete MUST routes; A's two stack accesses retain one region identity while B remains distinct. REWRITE and VERIFY passed, and whole-report Mermaid CTest parsed 6,360 diagrams across 867 reports. This validates exact acyclic callsite memory epochs only; recursive activations, dynamic overlay identities, and general G07 remain unchecked.

**2026-11-03 06:14 UTC P4/G07 recursive frame non-promotion regression:** Added `ClassRecoveryStackMemoryIntegration.RecursiveStackStoreDoesNotCrossActivationBoundary`, a resolver-level companion to `RecursiveStackFramesKeepAliasCertaintyOpen`. The fixture has a recursive function with a depth-valued local stack STORE, a same-offset base-case STORE of `0x22`, a recursive call with decremented depth, and a post-call LOAD. Class Recovery's real overlay omits the recursive frame coordinates. The test then supplies a deliberately adversarial owner-only coordinate directly to Global DFG and verifies the query remains partial, does not promote the nested base-case constant to MUST, emits a same-function/deeper-call activation-boundary span, and logs the reason. The paired semantic report names the distinction between the root and nested activation; the raw Global DFG report shows the recursive call edge. Focused REWRITE and VERIFY pass. This closes the safety regression for static owner-only coordinates only; dynamic activation tokens, positive recursion-aware caller-stack binding, escaped-frame lifetime, and the broader G07 gate remain open.

**2026-11-03 07:13 UTC P4/G07 escaped caller object forwarded through recursion:** Added `ClassRecoveryStackMemoryIntegration.RecursiveCallPreservesEscapedCallerStackObjectBinding` in [class_recovery_stress_tests.cppm](../../services/class-recovery/tests/class_recovery_stress_tests.cppm). A caller passes an exact stack-local object in RCX and depth 2 in RDX to a self-recursive helper; the helper forwards the same pointer while decrementing depth and stores `0x5a` at object+8 in its base case. The test proves a concrete value route with the caller CALL, recursive CALL, and base STORE provenance, checks the query-local owner discharge plus OTel span/log, and separately requires the overall query and semantic model to remain partial because recursive memory history is unresolved. The candidate retains the outer and recursive static callsite contexts; those records are not dynamic activation tokens, and function-local RDX guard spellings are explicitly documented as belonging to different activations. Both paired reports are generated under [semantic_model](../../services/class-recovery/tests/reports/semantic_model/RecursiveCallPreservesEscapedCallerStackObjectBinding.md) and [global_dfg/control_flow](../../services/class-recovery/tests/reports/global_dfg/control_flow/RecursiveCallPreservesEscapedCallerStackObjectBinding.md). The raw traversal is rooted at the base-case constant to keep it bounded and expose its STORE edge/frontier; the semantic Mermaid route uses dotted edges for the concrete candidate and unresolved memory frontier. REWRITE and VERIFY passed; Mermaid validation parsed 6,398 diagrams across 875 reports. This establishes only a positive escaped-object path through a recursive helper, not arbitrary recursive activation identity, recursion termination, or escaped-frame lifetime. P4/G07 remains unchecked.


**2026-11-03 07:36 UTC P4/G07 equal-offset recursive frame isolation:** Strengthened `ClassRecoveryStackMemoryIntegration.RecursiveCallPreservesEscapedCallerStackObjectBinding` with a helper-local STORE at helper `RSP-0x18`, while the queried escaped object field is caller `entry RSP-0x20 + 8` (also `RSP-0x18`). The caller LOAD must retain the `0x5a` STORE through recursively forwarded RCX and must not acquire the helper-local `0xe1` STORE as a source, despite equal numeric displacement. The semantic report draws the two STOREs as separate activation-owned objects; the raw Global DFG report shows both Low P-code accesses and its bounded traversal rooted at `0x5a`. Focused REWRITE/VERIFY passed and Mermaid validation accepted the complete categorized report corpus. This is a same-query positive/negative frame-separation check, not a dynamic activation-token implementation; recursive invocation identity, complete recursive memory-history solving, lifetime, and G07 remain open.

**2026-11-03 08:06 UTC P4/G07 regression audit:** Ran both registered Class Recovery CTest targets after the latest P4 changes. Of 313 GoogleTests, 309 passed, one quota test was skipped, and three failed only because six canonical report snapshots lagged current VERIFY output; the loader-identity target passed. Refreshed those six snapshots and reran the three affected tests in VERIFY mode; all passed and each snapshot is byte-for-byte identical to the generated report. No source assertion failed. This validates the current checkpoint but does not add invocation-qualified overlay entries or close recursive activation/memory-history requirements.

**2026-11-03 08:31 UTC P4/G07 recursive root-frame coordinates:** The memory overlay now admits exact stack-frame field coordinates for recursive functions while retaining each static owner. This exposes useful root-query local-frame evidence; the existing Global DFG owner/depth check still rejects reuse at a deeper recursive activation, and exact pointer argument rebasing remains required to follow an escaped caller object into a callee. Updated `RecursiveStackFramesKeepAliasCertaintyOpen` to assert 12 rows (three per fixture function), per-row owner identity, recursive alias MAY results, and no promotion to dynamic identity. `RecursiveStackStoreDoesNotCrossActivationBoundary` now consumes the real exported root coordinate and confirms the nested base-case `0x22` is not a root MUST value. Focused REWRITE/VERIFY, the broader stack-memory and lifetime filters, all report Mermaid parsing, and report snapshot comparisons pass. This closes root-query access to exact recursive static layouts only; call-route-qualified overlay rows, arbitrary recursive activation identity, complete recursive memory history, and escaped-frame lifetime remain open.

**2026-11-03 08:39 UTC P4/G07 stack-owner cache isolation:** The Global DFG value-query cache key now includes the stable function identity in `semantic_memory_range.activation_owner`. Previously the same region, byte range, width, proof state, and overlay epoch could collide between a query valid in its owner function and one that must stop at a foreign activation boundary. `GlobalDfgMemory.SemanticRegionCacheIncludesStackActivationOwner` warms the cache with the foreign-owner query, then requires the root-owner query to miss the cache and resolve the exact STORE. The complete Global DFG CTest target passes. This fixes a cache-soundness hole; dynamic invocation-qualified stack bindings, recursive activation identities, and general G07 remain open.

**2026-11-03 08:47 UTC P4/G07 query-cache precision:** Extended the cache key to distinguish absent optional offsets from explicit zero for both `GlobalDfgLocation.memory_offset` and `GlobalDfgMemoryRegionCoordinate.byte_offset`. `GlobalDfgMemory.QueryCacheDistinguishesMissingMemoryOffsetFromZero` warms the result cache with a symbolic-base query whose offset is absent, then confirms an otherwise identical query at offset zero misses the cache and resolves the exact constant STORE. This closes another query-identity collision only; dynamic stack invocation bindings and the broader memory-state/G07 requirements remain open.

**2026-11-03 09:29 UTC P4/G07 grounded recursive symbolic field write:** The single-member grounded self-recursive memory summary now supports one exact object-relative byte range in addition to absolute constant ranges. It requires the queried base to be an exact ABI argument register, one complete local resolution at the recursive CALL to that same incoming `local_entry` storage, no unresolved pointer alternative, and a terminal constant STORE whose normalized base, displacement, and width exactly match the query. A singleton guarded MAY pointer fact is accepted only for this exact identity proof; the finite overwrite itself remains MAY and the unbounded recursive activation frontier remains Unknown. Pure post-call address calculations are permitted before the STORE; mutated, computed, ambiguous, non-ABI, and nonmatching bases remain on the conservative path. `RecursiveSymbolicFieldSummaryRequiresStablePointerArgument` checks both the stable RDI+8 case under a test-only ABI that preserves RDI and rejection of RDI copied from RDX, including fixed-point span attributes and a backward traversal report at [the categorized memory report](../../services/global_dfg/tests/reports/memory/RecursiveSymbolicFieldSummaryRequiresStablePointerArgument.md). The preflight has its own span so rejected candidates remain observable without appearing as solver executions. Focused VERIFY and the complete 264-test Global DFG target pass; repository Mermaid validation parses the categorized report corpus. This is one exact self-recursive symbolic-base case only: pointer alias sets, variable/partial stores, local loops, recursive multi-member symbolic SCCs, dynamic activation identity, and general MemorySSA remain open. P4/G07 remains unchecked.

**2026-11-04 01:18 UTC P4 recursive preserved-entry traversal link:** Backward slicing from a post-call callee-preserved register now reconnects a virtual, ID-less local-entry resolution to the exact materialized `local_entry` value in the caller graph. If no persistent entry node exists, the CALL remains the explicit frontier rather than being silently dropped. `RecursiveSymbolicFieldSummaryRequiresStablePointerArgument` asserts the RDI entry-to-call-effect edge, its guarded MAY certainty, and a `call_depth_budget` stop for the recursive caller cycle. Its report shows the RDI entry, recursive call effect, computed RDI+8 address, and the bounded frontier. The stack-address translation report also now exposes the caller's RSP entry and its `no_caller_for_implicit_entry` frontier. Focused REWRITE/VERIFY, all 264 Global DFG tests, repository Mermaid validation, and `git diff --check` pass. This fixes entry-node visibility for these preserved-register routes; it does not provide dynamic recursion identities or complete stack activation semantics, and P4/G07 remains open.

**2026-11-04 02:25 UTC P4/G07 multi-member symbolic recursive field summary:** Extended the grounded recursive-memory SCC summary from absolute addresses to exact object-relative byte ranges rooted at one ABI pointer argument. Every member must use the same ABI profile, carry the queried pointer in the same integer/pointer argument register, preserve that register across its recursive call, and resolve it back to that member's entry value. A paired two-function SCC test verifies a stable RDI pointer can retain finite field writes plus the unbounded recursion frontier, while a member that overwrites RDI from RDX cannot transfer those writes to the original object's field. The negative test also verifies that current-RDI and entry-RDI queries do not collide in the resolution cache. Added proof spans/logs for the entry-root and call-effect checks, and paired report traversals for both stable and changed-pointer paths. The integration report is [here](../../services/global_dfg/tests/reports/control_flow/MutualRecursiveSymbolicFieldSummaryRequiresStableArgumentAcrossEveryMember.md). Focused REWRITE/VERIFY, the complete Global DFG suite (265 tests), the categorized-report Mermaid validator, and `git diff --check` pass. This is a narrow exact symbolic-base SCC summary: alias sets, partial/variable stores, local loops, general recursive memory state, and dynamic activation identity remain open; P4/G07 and the overall plan are incomplete.

**2026-11-04 02:49 UTC P4/G07 disjoint symbolic stores inside recursive SCCs:** The exact object-relative SCC summary now accepts an additional STORE only when the access is nonvolatile/non-atomic, its actual SSA address reduces to the same member-entry pointer, the memory space is exact, and checked signed half-open intervals prove it disjoint from the requested byte range. The stable A/B integration cycle now writes both `object+0` and `object+8`; the test asserts that both object+0 stores are proven disjoint and that the object+8 caller seed and recursive writes remain available. It also asks for eight bytes at `object+4`, where a four-byte object+8 store covers only half the range, and requires Unknown/incomplete rather than a whole-width MUST constant. The changed-RDI cycle still fails the exact-root requirement. Focused REWRITE/VERIFY, the complete Global DFG test target, the complete categorized Mermaid validation, and `git diff --check` pass. Initial failures were a malformed test ranges lookup and then an overly strict use of the builder's `has_unknown_effect` bit for a post-call access; both are fixed. This supports only exact same-root disjoint ranges, not partial fragment summaries, arbitrary aliases, or dynamic activation identities; P4/G07 and the plan remain incomplete.

**2026-11-04 03:56 UTC P4/G07 recursive split-store values:** Extended the bounded symbolic recursive-memory SCC proof to compose a full query from adjacent same-guard STORE fragments whose sources are exact-width constants or pure pre-control SSA expressions. The source proof requires every operation definition to be in the entry block before its first branch/call, recursively accepts only earlier pure definitions and entry-register/constant leaves, and rejects memory reads, PHIs, call results, post-control definitions, potentially trapping or unknown effects, volatile/atomic operations, and incomplete coverage. A new diagnostic span reports source value/operation identity, owning function, width, and an explicit rejection reason; rejected proof paths also log the bounded reason. `MutualRecursiveSymbolicFieldSummaryRequiresStableArgumentAcrossEveryMember` now composes object+0x10..+0x18 from constant low bytes and `INT_ADD(SUBPIECE(RDX, 0), 1)` high bytes, checks both source proof spans and byte mappings, retains exact STORE provenance and the recursive Unknown frontier, and reports backward/forward traversals from the computed value. The regenerated report shows `RDX -> SUBPIECE -> INT_ADD -> STORE`; README documentation states the exact proof boundary. Focused REWRITE/VERIFY, all Global DFG tests, the complete categorized Mermaid validator, and `git diff --check` pass. An initial attempt to consume a 32-bit partial RDX input was rejected because the graph represented that input as a non-SSA-defined value; the fixture now explicitly extracts the low 32-bit range from the full-width entry register with SUBPIECE, allowing the proof to validate the real dependency chain without weakening its leaf rules. The P4/G07 checklist remains open for general aliasing, dynamic invocation-qualified stack identity, general memory epochs/lifetime, and opaque/volatile/atomic clobbers.

**2026-11-04 04:31 UTC P4/G07 mutually recursive escaped-stack coverage:** Added `ClassRecoveryStackMemoryIntegration.MutualRecursionPreservesEscapedCallerStackObjectBinding` to exercise a caller-owned stack object passed into A, then forwarded through A -> B -> A while A decrements the recursion counter. A's base-case STORE through RCX+8 must remain a concrete candidate with the caller CALL, both SCC callsites, and STORE provenance; A and B also write their own RSP-0x18 locals, which must not become values for the caller field at the same static displacement. The result remains partial with the recursive memory-history frontier and exact owner-binding span/log. New paired reports live under [`semantic_model`](../../services/class-recovery/tests/reports/semantic_model/MutualRecursionPreservesEscapedCallerStackObjectBinding.md) and [`global_dfg/interprocedural`](../../services/class-recovery/tests/reports/global_dfg/interprocedural/MutualRecursionPreservesEscapedCallerStackObjectBinding.md); the raw call graph shows A/B cycle edges and the semantic Mermaid view shows the guarded repeat-to-base-case path. Review caught and corrected an initial diagram that incorrectly placed the base case on the first B-to-A return; it now depicts the depth-2 cycle accurately. Focused REWRITE and VERIFY passed, the direct filtered test passed, the complete categorized Mermaid corpus parsed, and whitespace validation passed. This adds a mutual-SCC regression for existing bounded candidate resolution; it does not implement unbounded activation identities or a general recursive MemorySSA solver, so the dynamic stack-binding checklist and P4/G07 gate remain open.

**2026-11-04 04:35 UTC P4/G07 memory-overlay cache isolation:** Global DFG caches point-query results by `(memory overlay session_identity, epoch)`. `create_memory_region_overlay` previously returned the caller label directly for models without external no-write contracts, so reusing one label across distinct semantic generations could alias cache entries even though the overlay contract requires a changed immutable view to use a new identity or epoch. Overlay identity now hashes the caller label, complete model identity, and pinned target/image snapshot versions for every model; the epoch remains `1` because each result is a standalone immutable view. The external lifetime integration exports the no-end and may-end generations under the same caller label, checks distinct identities and deterministic identity for a repeated same-generation build, and checks the identity scope telemetry. P4/G07 remains open for dynamic stack activation identity, general byte/bit memory epochs and alias updates, and broader clobber/lifetime analysis.

**2026-11-04 06:30 UTC P4/G07 scoped interprocedural guard projection review:** Exact call-argument field projections now retain both caller invocation context and callee-local field context as a function-neutral conjunction DAG node; typed predicate occurrences and CFG edges remain in their original function scopes. Snapshot validation checks that the projection has the exact call binding as one required conjunct and retains the source field context. The focused test round-trips schema v54 and checks OTel span/log evidence. Review found that the semantic Markdown renderer indexed projected views by the composite context ID while the visible call relation is keyed by its caller child ID, hiding valid projected rows; it now joins them through the explicit conjunction child and displays the composite context on the caller view. The regression asserts that the caller-relative field appears beside its callee source row and that both context children render. Focused test and paired report generation pass; Mermaid validation remains pending. This proves route-scoped conjunction for exact argument projections only and does not establish a global type implication or resolve general aliasing, opaque targets, or path-completeness questions. P4/G07 remains open.

**2026-11-04 08:53 UTC P4/G07 recursive stack-query boundary audit:** Strengthened `RecursiveStackStoreDoesNotCrossActivationBoundary` to issue two distinct queries against the real owner-bound overlay: before the recursive CALL, the root activation resolves its prior local STORE as a complete MUST candidate; after the CALL, the same static frame coordinate remains an explicit partial `stack_frame_activation_context_unavailable` result, and the nested `0x22` STORE is never promoted to root MUST. A first attempted assertion that the root STORE also appear in the post-call alternatives failed; inspection showed the resolver deliberately returns only Unknown when it cannot bind the dynamic frame. The test now captures that boundary instead of claiming a candidate the service has not proved. Corrected the explanatory C sketch to match the Low P-code's zero return, and updated both paired reports so the raw query summary distinguishes pre-call evidence from the post-call frontier; the semantic Mermaid shows the root and nested activation paths separately. Focused REWRITE/VERIFY passed and repository Mermaid validation passed. No dynamic activation binding was implemented in this checkpoint; owner-only static coordinates still cannot follow local frame contents across recursion, so the explicit P4 requirement for invocation-qualified stack bindings remains open.

**2026-11-04 19:47 UTC P5 exact full-width interprocedural memory value transfer:** Added a post-binding type-flow projection for one complete memory-state fact whose unique source is a full-width callee STORE operand and whose unique route reaches a caller LOAD through one exact ABI memory-base binding. The route must have one call-argument relation, exact full-width bit ranges, compatible source/destination contexts, and a direct CALL whose target matches the callee that owns the STORE; unsupported guards, partial fragments, multiple sources/routes, and incomplete mappings remain excluded. The derived `ExactBits` relation keeps the LOAD and STORE/call/ABI provenance, guard, and callsite context. Its strength is the weakest contributing premise, so a MAY call-argument binding yields only MAY exact-bit flow and MAY type-use evidence. `PropagatesTypeUseAcrossExactInterproceduralMemoryRoute` checks the callee STORE -> caller LOAD path, f32 upper-requirement propagation, range and provenance, certainty/guard/context preservation, span counters, and structured logging. Its paired reports are under [`semantic_model`](../../services/class-recovery/tests/reports/semantic_model/InterproceduralMemoryRouteCarriesTypeUse.md) and [`global_dfg/memory`](../../services/class-recovery/tests/reports/global_dfg/memory/InterproceduralMemoryRouteCarriesTypeUse.md). This closes only the single full-width direct-call memory-to-type path. Cross-function packed or partial ranges, branch-guard composition, multiple alternatives, indirect targets, broader pointer aliasing, and the remaining scalar/pointer/recursive P5 solver gate remain open; P5 and the overall PSM plan are incomplete.


**2026-11-04 21:18 UTC P5 matching caller-guard memory route:** Extended the narrow full-width direct-call memory transfer to retain a single complete local caller guard only when the LOAD fact, call route, and ABI argument context carry the same typed guard atoms and CFG edge identities. Context IDs and display predicate strings may differ because the resolver composes callsite and local path text; structural route equality is the acceptance check. The relation keeps the LOAD context and weakest premise certainty. Malformed or contradictory target markers are rejected even when local guards match. The new `PreservesMatchingGuardOnInterproceduralMemoryTypeFlow` integration test asserts the MAY memory mapping, exact branch context, propagated f32 use, telemetry, logs, and paired reports. Multi-route/OR guards, partial or packed transfer, indirect target expansion, and general aliasing remain open; P5 remains incomplete.

**2026-11-04 22:26 UTC P5 range-qualified type-use propagation:** `SemanticTypeEvidence` now carries a compact optional subject bit interval; `[0,0)` remains the whole-value sentinel. Type constraints transfer over exact equal-width bit mappings only, retain the type bound's direction, weakest certainty, context, and provenance, and do not follow computed dependencies, malformed/out-of-bounds ranges, or width mismatches. Range-qualified facts are excluded from whole-value field-shape and pointer projections that do not yet model a selected range. JSON/compact snapshot schema v55 stores coordinates, while schema-v54 rows decode as whole-value evidence. `WideWordCopyAndSubpieceFieldLanes` checks the real LOAD/SUBPIECE propagation and round-trips the resulting ranges; a synthetic two-lane regression checks independent ranges, negative cases, and OTel counts. Semantic reports now display subject ranges to avoid presenting one lane as the whole carrier. Focused REWRITE/VERIFY passes; the full Class Recovery suite is still pending. This closes exact local bit-range type use only; cross-function packed transfer, broader type inference, aliasing, and the remaining P5 solver gates are open.

**2026-11-04 23:17 UTC P5 contiguous partial interprocedural memory type flow:** The direct-call memory-to-type projection now accepts one exact source interval when it fully supplies a caller LOAD, even if the source STORE value is wider: the little-endian qword-to-dword case records source `[32,64)` -> LOAD `[0,32)` and constrains only those source bits. It retains call/store/load provenance, guard/context checks, and weakest-premise MAY certainty; it does not turn the selected interval into a full-width COPY. The paired negative big-endian case has four scattered source segments and is intentionally left unresolved by this single-interval projection. `ProjectsPackedFieldFromWiderCalleeStore` and `ProjectsPackedBigEndianFieldFromWiderCalleeStore` assert the relation, range-only type evidence, rejection telemetry, and generated semantic/Global DFG traversals. Focused snapshot REWRITE and VERIFY pass, as does Mermaid validation across the categorized report corpus. This closes one contiguous direct-call fragment case only; scatter-map type constraints, multiple routes/alternatives, broader aliasing, and the remaining P5 type solver gates remain open.

**2026-11-05 00:07 UTC P5 transitive direct-call memory type flow:** The same exact contiguous STORE-to-LOAD projection now validates every hop in an ordered direct-call chain: each CALL target must identify the next route function, each hop must have one complete full-width memory-base argument binding, the final target must own the source STORE, and the single source interval must cover the complete LOAD. Per-hop target markers are checked in route order; every intermediate local context must be unconditional, while the reader context remains compatible with the LOAD. The derived MAY `ExactBits` relation includes all CALL and argument occurrences plus the leaf STORE/reader LOAD, and its guard preserves the full target-qualified chain. Route scanning is charged to the existing bounded build-work budget and OTel reports scanned hops, accepted transitive relations, and maximum accepted route depth. `ProjectsOrdinaryFieldStoreAcrossTransitiveCalls` now adds an f32 consumer and verifies the type requirement reaches the leaf value as MAY; the whole-value sentinel is retained for the full 32-bit source while the relation itself keeps exact `[0,32)` ranges. Its paired semantic and Global DFG reports show both call hops, type evidence, and traversal. Focused snapshot REWRITE/VERIFY, the memory-state plus type-capability suites (24 GoogleTests), and Mermaid validation (6,552 diagrams across 897 reports) pass. Multiple memory alternatives, indirect hops, guarded intermediate contexts, scattered range sets, broader aliasing, and the remaining P5 solver gates remain open.

**2026-11-05 02:08 UTC P5 guarded sibling memory alternatives:** `KeepsSiblingCallRoutesToSharedStoreDistinct` now proves that two mutually exclusive caller branches can reach one shared relay and writer, then retain separate caller guards, CFG contexts, invocation routes, and MAY `ExactBits` type-use transfers at one joined field LOAD. The leaf STORE source mapping is attached only for a matching exact discriminator byte range and full-width source value. Before type transfer, the destination LOAD must match the recorded memory-state coordinate; the source STORE interval is then projected through the canonical byte-order mapper and must reproduce the exact source-to-LOAD bit mapping. This prevents a `+0x4` STORE from being connected to an unrelated `+0x10` payload LOAD while accepting the existing little-endian qword-to-upper-dword transfer at `+0x14`. `KeepsResidualTargetUnknownBesideKnownStoreRoutes` additionally asserts that known candidates do not create an exact value relation while a residual target leaves the joined memory state MAY/incomplete. Its explanatory source sketch now matches the retained payload LOAD and the post-call float bit interpretation. The four paired Global DFG/semantic-model reports are regenerated and byte-identical to their generated counterparts; none includes model identity or rule-set version text. The complete 14-test memory-state integration filter passes, including the packed little-endian and big-endian cases, and Mermaid validation parses 6,552 diagrams across 897 reports. This closes guarded sibling alternatives and exact fragment-coordinate validation for these bounded cases only; multiple-route generalization, indirect type-transfer routes, scattered memory mappings, general aliasing, and the remaining P5 solver gates remain open.

**2026-11-05 02:55 UTC P5 type-use transfer across closed indirect memory routes:** The memory-to-type projection now accepts a CALLIND hop only when its exact query-local target fact is closed, names the expected callee index and entry address, and agrees with the ordered route target marker. The CALLIND expression may remain unresolved if an exhaustive target overlay supplies the closed candidate set. A residual unknown target keeps the post-call memory state incomplete and blocks the exact STORE-to-LOAD relation and type-use transfer. Direct CALL marker matching remains unchanged after the 26-test memory-state/type-capability filter caught and fixed an initial over-restriction. `ProjectsTypeUseAcrossClosedIndirectMemoryRoute` checks MAY f32 evidence reaches the exact callee STORE through an unresolved CALLIND input register whose query-local overlay proves one exhaustive writer; `RejectsTypeUseAcrossResidualIndirectMemoryRoute` verifies the known writer does not suppress a residual target. Both have paired Global DFG and semantic reports with telemetry/log assertions. Focused REWRITE/VERIFY passed, the 26-test regression filter passes, and final Mermaid validation parsed 6,596 diagrams across 905 Markdown reports. The temporary target posting index remains bounded by the existing build-work budget and reports retained capacity/row telemetry. This closes only the single exact closed-indirect memory/type path; multiple indirect candidates, guarded intermediate indirect routes, scattered source fragments, general aliasing, and remaining P5/P10/P12/L11 milestones remain open.

**2026-11-05 03:13 UTC P5 closed multi-target indirect memory type alternatives:** Added `ProjectsTypeUseAcrossClosedIndirectMemoryRouteAlternatives` to verify that the existing route-by-route projection handles two exhaustive CALLIND candidates without collapsing them. Both candidates write the same receiver-relative `+0x10` field; their distinct STORE values each receive a separate target-qualified exact `[0,32)` relation to the one caller LOAD, with MAY strength and reader-derived f32 upper evidence. The test also requires the target fact to contain exactly both writer functions, checks separate route guards and call provenance, and rejects a `same_type` relation between source values. The paired semantic report shows both candidate STORE-to-LOAD edges and their independent guards; the raw Global DFG call graph shows both listed targets. Focused REWRITE/VERIFY passed, and final Mermaid validation parsed 6,624 diagrams across 909 reports. Report review confirms the raw Global DFG backward slice itself currently stops at the CALLIND memory-effect node with `no_caller_for_implicit_entry`; the semantic-model relation view carries the interprocedural memory links. Exposing memory-state alternatives in raw Global DFG traversal remains open. This closes the two-known-target exact memory/type case only; residual multi-target combinations, guarded indirect hops, scattered mappings, broader P5 inference and the other P2/P10/P12/L11 gates remain incomplete.

**2026-11-05 03:37 UTC P5 scattered big-endian route safety and report correction:** The big-endian interprocedural fixture proves the caller's `+0x14` LOAD reads the low-significance dword from the qword's higher-address half and preserves the four byte-reversed STORE-to-container mappings. Its selected packed lane remains `[27,32)` in the physical dword container. The current relation/type-state contract stores one contiguous source/destination interval and cannot carry a composite map or a logical typed view over several source intervals; the projection therefore rejects this route and must not manufacture a contiguous range, a convex hull, or a 32-bit type claim over the entire 64-bit source. Added a dedicated `rejected_scattered_mapping_count` span attribute and structured-log field, and strengthened `ProjectsPackedBigEndianFieldFromWiderCalleeStore` to check all four source mappings, the absence of an exact STORE-to-LOAD range relation, the absence of the false qword-wide integer-use claim, and the rejection counter. Corrected the report's endian wording to distinguish the higher-address half from the low-significance dword. Focused REWRITE/VERIFY passed, `git diff --check` passed, and Mermaid validation parsed 6,624 diagrams across 909 reports; the report contains no volatile model-identity or rule-set version strings. This closes only safe rejection and diagnosis. Full cross-call scatter type flow remains a P5 gap and needs a bounded grouped range-map/type-view representation persisted by the relation store and snapshot codec, consumed by the range-aware type solver, and rendered with per-segment provenance. Any implementation must cap/intern map rows and never flatten them into a convex hull or allocate one fact per bit. P5, P10/P12/L11, and the overall PSM plan remain incomplete.

**2026-11-05 03:52 UTC P5 scatter rejection telemetry assertion:** The big-endian negative fixture now asserts the dedicated rejected-scatter count in both the `class_recovery.interprocedural_memory_type_transfers` span and its structured diagnostic log. Focused snapshot REWRITE/VERIFY passed both registered CTest targets; final Mermaid validation again parsed 6,624 diagrams across 909 reports. This makes the conservative unsupported boundary observable through both telemetry channels; it does not add composite-range type propagation, which remains open.

**2026-11-05 04:09 UTC P5 STORE/LOAD endian-map composition correction:** Re-examining the preceding big-endian fixture showed that its four STORE fragments are mapped to physical address-ordered bytes, and the big-endian LOAD has the same value-to-memory permutation. Composing those maps yields one exact logical transfer `[0,32) -> [0,32)`, so the earlier claim that this particular case required persistent composite relations and snapshot schema changes was incorrect. Added a bounded composition helper, complete-coverage and non-affine-map checks, and now emit the exact relation only after STORE coordinates and LOAD byte order compose to one full-width destination interval. `ProjectsPackedBigEndianFieldFromWiderCalleeStore` now verifies MAY 32-bit integer-use evidence only on source bits `[0,32)`, alongside the original four physical mappings; successful multi-segment composition and true residual-scatter rejection are separate telemetry counters. Focused snapshot REWRITE/VERIFY passed the 3 selected tests, and the paired reports are byte-identical between generated and checked-in copies. Generic truly non-affine multi-source type views remain unsupported and require a separate grouped-range solver design; this correction closes only the exact STORE/LOAD endian cancellation route.

**2026-11-05 07:00 UTC P5 sparse interprocedural type views:** The previous single-contiguous-fragment gate is now replaced by bounded sparse composition of STORE fragments through the complete LOAD byte-order map. Each composed segment remains a separate exact relation with its own source/destination bit coordinates, while type evidence records a stable logical-view anchor and offset so a 32-bit interpretation can cross 8-bit and 16-bit physical carriers without claiming that any carrier is a full-width copy. The route validates the exact call-argument destination at every hop, even when an earlier STORE in a relay is followed by a nested writer; function-local normalized pointer offsets are not compared across callee bases. Schema v56 persists logical-view coordinates and ruleset v50 identifies the changed transfer semantics. `ComposesNestedCalleeStoreFragmentsAcrossRoute` checks two relay fragments plus a leaf fragment, the reconstructed dword, all three logical intervals, snapshot round-trip, OTel attributes/logging, and MAY certainty; sparse and big-endian mapping unit cases cover incomplete and permuted maps. The tagged-pointer fixture now asserts that only `[3,64)` carries a normalized 64-bit pointer view and that the raw tagged carrier has no whole-value pointer type. Twenty affected semantic reports were regenerated, their snapshots pass focused VERIFY, and no report contains model-identity or rule-set-version headers. The focused 21-test filter and standalone 200,000-function per-call-context gate pass; Mermaid validation parses 6,624 diagrams across 909 reports. A full Class Recovery CTest run still exceeded its configured 1,500-second per-test timeout, so the complete suite is not claimed green. P5's broader pointer-capability variance, polymorphic field-view closure, general recursive constraints, and remaining P2/P10/P12/L11 gates remain open.

**2026-11-05 07:17 UTC P5 composed pointer-capability variance validation:** The regular type-shape query already emits separate read-covariant and write-contravariant constraints and recursively decomposes matching fields. Added regression coverage for a write-constrained outer pointer whose nested field independently requires either read or write: the read preserves the parent's reversed endpoints, while the nested write reverses them again. The query span and structured log now expose separate counts for both variance directions alongside the total. The focused VERIFY run and the six-case variance/recursive-constraint regression filter pass. An initial assertion expected two read constraints in the nested-write case instead of two write constraints; the corrected expectation matches the emitted facts. This closes an important tested direction-composition boundary and improves diagnosis; it does not add nominal pointer mutability, solve arbitrary subtyping conflicts, or complete P5's polymorphic/recursive acceptance corpus.

**2026-11-05 23:39 UTC P5 explicit SameType type-use flow:** The bounded type-use solver now treats explicit `same_type` rows as symmetric whole-value constraints alongside compatible-type rows. Only equal, known machine widths are eligible; lower alternatives and upper requirements flow both ways, while context-qualified evidence must remain compatible and keeps its weakest certainty. The solver does not synthesize `ExactBits`, `SameObject`, or new nominal relations. Four-byte value widths are persisted in former node-index row padding (the row remains 64 bytes), allowing the client `apply_user_hypotheses` path to rerun the solver after snapshot reload. A durable type-evidence watermark retracts prior overlay-derived rows before a replacement hypothesis set is reanalyzed. Schema 57 and ruleset 51 record these persistence/derived-fact changes. The integration fixture joins a pointer-reading input to an independently floating-point-constrained input, reloads the overlay, and removes it; unit coverage rejects unknown widths and conflicting contexts. Focused validation is pending in this continuation. Broader polymorphic field closure, arbitrary recursive constraint solving, and the full P5 gate remain open.

**2026-11-06 00:05 UTC P5 explicit SameType validation:** The expanded solver/hypothesis/snapshot filter passed 17 GoogleTests and both registered CTest entries. Its first run exposed a stale range-telemetry assertion: the solver correctly emitted two reverse-projected lane requirements and two forward logical-view facts; the corrected unit test checks both counts separately. Mermaid validation parsed 6,636 diagrams across 909 reports in 85.18 seconds. The four regenerated hypothesis reports contain no volatile model-identity or ruleset-version headers. This validates the SameType type-use increment, while explicit SameType field-slot transport, polymorphic field closure, and the broader P5 gate remain open.
