> **Archive notice (2026-10-13):** This document is the original historical design prompt, not a current feature specification. Some proposed hypothesis kinds and their dependent workflows were removed; use the current source and tests for supported behavior.

You are performing a **read-only architecture investigation and design task** for the ReCode backend.

Do **not** implement anything yet. Do not modify production code, schemas, events, tests, or project data.

Your job is to deeply study the current backend and produce a very detailed Markdown architecture/integration plan for turning the **Hypothesis System into the core data model of ReCode**.

The resulting document will be reviewed and modified by a stronger LLM later. Therefore, the plan must be sufficiently detailed, justified, and source-linked so that the reviewer should not need to rediscover the current architecture by digging through the repository again.

Create a large document in the repository root:

`HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`

The document must contain direct links/references to relevant source files, classes, functions, schemas, events, projections, analyzers, storage code, RPC code, decompiler code, and tests.

For every important proposed architectural decision, explain:

- what currently exists;
- what must change;
- why the change is necessary;
- what alternatives were considered;
- why the selected design is preferable;
- memory/performance implications;
- lifecycle/invalidation implications;
- migration implications;
- risks and unresolved questions.

Do not merely describe an ideal greenfield architecture. The entire point is to determine how this design should be integrated into the **actual current ReCode backend**.

---

# 1. Fundamental design goal

ReCode should become a **hypothesis-centered reverse-engineering system**.

The project should no longer conceptually contain one canonical truth such as:

```text
address -> Function
type -> one layout
field offset -> one field
```

Instead, the project may contain multiple competing interpretations simultaneously:

```text
address 0x140001000
    -> Function hypothesis A
    -> Function hypothesis B
```

or:

```text
structure +0x20
    -> field hypothesis: uint32 health
    -> field hypothesis: uint64 healthAndFlags
    -> field hypothesis: Weapon* weapon
```

These alternatives must coexist.

The current usable program representation is obtained through a **projection/resolution step** which chooses a coherent subset of hypotheses.

Therefore the architecture conceptually becomes:

```text
Immutable event history
        ↓
Hypothesis projection / hypothesis graph
        ↓
Resolution / aggregation / selection
        ↓
Selected program projection
        ↓
Decompiler / generated C / GUI / editors / navigation
```

However, there is an important additional principle:

> A projection/aggregation result is itself a hypothesis.

For example, a reconstructed structure:

```cpp
struct CPed {
    int health;
    Weapon* weapon;
};
```

is not absolute truth.

It is another higher-level hypothesis derived from lower-level hypotheses such as:

```text
StructFieldHypothesis
SameTypeHypothesis
SemanticTagHypothesis
MemoryAccess evidence
FunctionDataFlowGraphHypothesis
...
```

Thus the system forms a **directed dependency/provenance graph of hypotheses**.

---

# 2. Hypothesis graph is the fundamental model

There should be a common logical concept similar to:

```cpp
Hypothesis
```

with stable identity and common metadata.

Exact naming is not prescribed. Propose better terminology if appropriate.

Each hypothesis must be immutable after creation.

Changing knowledge means:

- adding another hypothesis;
- adding evidence/assessment;
- deriving a new hypothesis;
- superseding or invalidating an old one;
- changing the selected projection;

not mutating the original hypothesis in place.

A hypothesis may depend on zero or more other hypotheses:

```text
H1
├─> H4
├─> H5
└─> H9
```

or conversely:

```text
H20 derived_from H1, H4, H8
```

The dependency graph must be traversable efficiently in **both directions**:

```text
parents / dependencies
children / dependents
```

This is critical for:

- provenance;
- explanation;
- invalidation;
- deletion;
- incremental analysis;
- rebuilding derived knowledge;
- UI navigation;
- branch merge;
- determining what becomes stale when an ancestor disappears.

Do not assume a heap allocated polymorphic object graph.

There may eventually be **millions of hypotheses**.

Memory efficiency is a first-class architectural requirement.

---

# 3. Hypothesis identity

Every hypothesis must have stable identity.

Investigate how identity should work across:

- process restart;
- event replay;
- branch creation;
- merge;
- incremental re-analysis;
- analyzer reruns;
- decompiler reruns;
- project migration.

Identity should preferably be deterministic where possible.

Examples:

### Function hypothesis

A discovered function candidate might be anchored by:

```text
binary identity
address space
entry address
possibly discovery origin / candidate lineage
```

The entry address is a strong part of identity, but two competing function hypotheses may exist at the same address.

Therefore address alone cannot always be the final unique hypothesis ID.

### Data-flow hypothesis

A function data-flow hypothesis depends on a particular FunctionHypothesis.

Its identity might incorporate:

```text
parent FunctionHypothesisId
analysis/decompiler version
relevant input revision
graph fingerprint
```

Investigate the correct model.

### StructField hypothesis

Suppose data-flow analysis finds:

```cpp
*(base + 0x20)
```

at machine instruction `0x140123456`.

A StructField-like hypothesis should retain a stable origin/provenance identity linking it to:

- originating instruction;
- function/data-flow hypothesis;
- relevant DFG nodes;
- memory expression;
- analysis rule/version.

A useful identity might therefore be derivable from its parents plus stable instruction/node identities.

Do not blindly use random UUIDs if deterministic/content/provenance-derived identities would provide better deduplication and replay behavior.

At the same time, explain where deterministic identities become dangerous or ambiguous.

Design canonical keys separately from internal dense handles if necessary.

---

# 4. Physical storage must support millions of hypotheses

This part is extremely important.

Do not design:

```cpp
std::shared_ptr<Hypothesis>
std::unique_ptr<Hypothesis>
virtual Hypothesis
```

per hypothesis unless you can prove that the memory cost remains acceptable.

Assume potentially millions or tens of millions of objects.

Investigate and propose compact physical representations such as:

- dense IDs;
- generational handles;
- typed dense stores;
- slot maps;
- arenas;
- slabs;
- sparse/dense sets;
- structure-of-arrays where useful;
- packed adjacency arrays;
- compressed integer IDs;
- string interning;
- payload interning;
- condition-expression interning;
- compact reverse-dependency indices;
- roaring bitmaps or similar structures where appropriate;
- on-disk materialization and partial/lazy RAM loading.

Do not over-engineer unnecessarily, but explicitly estimate the memory consequences of major choices.

The logical API may expose `Hypothesis`, but the physical implementation should be optimized.

Consider whether the architecture should resemble:

```text
HypothesisStore
    common metadata arrays
    dependency adjacency
    reverse dependency adjacency

Typed repositories / stores:
    FunctionHypStore
    DataFlowHypStore
    StructFieldHypStore
    SameTypeHypStore
    TagHypStore
    ...
```

instead of one huge variant-heavy object array.

Investigate whether one central lifecycle/identity store plus typed payload stores is preferable.

Explain the expected memory layout.

Where useful, provide approximate bytes-per-hypothesis estimates.

---

# 5. Deletion and lifetime safety

Hypotheses must be removable/invalidateable without dangling references.

Because dense storage and raw integer handles will likely replace heap ownership, lifetime semantics must be explicitly designed.

Study and propose:

- stable handles;
- generation counters;
- tombstones;
- free lists;
- compaction;
- cascading invalidation;
- cascading physical deletion;
- deferred garbage collection;
- reference validation;
- reverse dependency traversal.

Example:

```text
FunctionHypothesis
    ↓
DataFlowGraphHypothesis
    ↓
StructFieldHypothesis
    ↓
StructHypothesis
```

If the FunctionHypothesis is removed or superseded:

- what happens to the DFG?
- what happens to StructField hypotheses?
- what happens to a derived Struct hypothesis?
- what remains for historical provenance?
- what is deleted physically versus merely made inactive?
- how does event replay reproduce the same result?

The system is event-sourced, so distinguish carefully between:

```text
historical hypothesis existence
active/visible hypothesis
materialized cache
derived hypothesis cache
garbage collection
```

Do not design deletion as simply freeing memory and forgetting history.

---

# 6. Logical layers are not separate domain entities

Previous discussions used names like:

```text
L0
L1
L2
```

These are **logical/performance layers only**.

Do not create unnecessary domain classes such as:

```text
L0Fact
L1Fact
L2Fact
```

merely because some knowledge is more stable than other knowledge.

Instead, the difference is approximately:

```text
raw/static/reliable observations
    -> rarely change
    -> cheap to cache/materialize permanently

derived semantic knowledge
    -> changes more often
    -> may need invalidation/recomputation

expensive projections
    -> materialized when worthwhile

cheap derived views
    -> possibly computed lazily
```

Investigate how to represent this through provenance, lifecycle, storage policy, cache policy, and analyzer dependencies rather than artificial ontology layers.

---

# 7. "Everything is a hypothesis" — but use sensible granularity

The core principle is that recovered program knowledge is hypothetical.

Examples include:

```text
FunctionHypothesis
FunctionCfgHypothesis
FunctionDataFlowGraphHypothesis
FunctionPrototypeHypothesis

StructHypothesis
StructFieldHypothesis
ClassHypothesis
InheritanceHypothesis

SameTypeHypothesis
SemanticTagHypothesis
...
```

However, do **not** automatically turn every internal graph node into a heavyweight Hypothesis.

A critical design principle to evaluate is:

> A Hypothesis should generally correspond to a unit of uncertainty, interpretation, or independently derived knowledge — not every piece of deterministic payload data.

For example, a DataFlowGraphHypothesis may contain a specialized compact graph with:

```text
Value nodes
LOAD nodes
STORE nodes
COPY nodes
MULTIEQUAL nodes
CALL nodes
RETURN nodes
arithmetic nodes
...
```

Those internal nodes can have stable compact `NodeId`s without themselves becoming top-level global hypotheses.

Likewise:

```text
FunctionCfgHypothesis
```

may contain:

```text
BasicBlock
CfgEdge
BranchPredicate
```

as specialized compact graph data.

If the source architecture suggests finer hypothesis granularity is beneficial, explain why.

The plan must explicitly discuss where to draw this boundary.

---

# 8. Function discovery is already hypothetical

Study the current function-discovery architecture.

The binary begins as PE/raw bytes.

Analyzers discover:

- possible function starts;
- possible function ends;
- bodies;
- instructions;
- CFG;
- call relationships;
- signatures.

There is no perfect algorithm.

Therefore function discovery itself should naturally create hypotheses.

The architecture must allow:

```text
same address
    FunctionHypothesis F1
    FunctionHypothesis F2
```

Study all current assumptions that enforce:

```text
one address -> one function
```

including at minimum:

- analyzer context;
- runtime projections;
- SQLite;
- project query contracts;
- decompiler lookup;
- generated source;
- RPC;
- navigation;
- CFG/function editors;
- tests.

Provide a concrete migration strategy.

The compatibility selected-program projection may continue returning exactly one function per address to legacy consumers.

---

# 9. Two major projections

The architecture should clearly distinguish at least:

## Projection A: Hypothesis projection

Event history becomes the current graph of hypotheses.

It may contain:

```text
address -> N function hypotheses
type subject -> N structure hypotheses
field -> N name/type interpretations
```

This projection is candidate-aware.

## Projection B: Selected program projection

Many existing consumers still need exactly one coherent answer.

For example:

```cpp
function_at(address)
```

must return one selected function.

Selection can initially be simple, for example:

```text
explicit user choice
otherwise highest score/confidence
otherwise deterministic tie breaker
```

But the architecture must allow future coherent/global resolution.

Do not assume independent `max(confidence)` decisions are always valid.

Examples:

- overlapping function bodies;
- incompatible structure layouts;
- incompatible field widths;
- ABI constraints;
- dependency constraints;
- contradictory type hypotheses.

Eventually resolving the program may become:

```text
choose highest-scoring mutually compatible set of hypotheses
```

Design the resolver API so that a simple MVP policy does not prevent more sophisticated constraint solving later.

---

# 10. Projection results are themselves hypotheses

This is a key principle.

Suppose many StructField hypotheses exist:

```text
+0x10 -> int
+0x18 -> Weapon*
+0x20 -> float
```

Aggregating them into:

```cpp
struct CPed { ... };
```

creates another hypothesis:

```text
StructHypothesis
```

which depends on the lower-level hypotheses.

Likewise a reconstructed:

```text
FunctionPrototypeHypothesis
```

may depend on ABI endpoint usage, call sites, data flow, tags, etc.

This must remain in the hypothesis dependency graph.

There should not be a magical non-hypothetical "final semantic layer".

The current selected C/C++ representation is simply a projection of the currently selected higher-level hypotheses.

---

# 11. User edits are new hypotheses, never destructive mutation

A user editing recovered knowledge must create new hypotheses.

Example:

Automatic analysis suggests:

```text
+0x20 uint32
+0x24 uint32
```

The user decides that this is actually:

```text
+0x20 uint64
```

The system should not mutate or delete the automatic hypotheses.

Instead:

```text
Automatic H1: +0x20 uint32
Automatic H2: +0x24 uint32

User H3:
    +0x20 uint64
    high/explicit confidence
```

The resulting structure projection may select H3 and suppress H1/H2 from the selected layout.

The old hypotheses remain available for:

- history;
- explanation;
- branch merge;
- later reassessment;
- alternate projection policies.

Inspect current function/type/variable rename and override paths, including any process-local RPC overlays, and determine how they should migrate into durable hypothesis events.

---

# 12. Confidence / score / evidence

Do not treat confidence as a magic probability unless calibration exists.

Investigate a model containing:

```text
hypothesis score/confidence
origin
supporting evidence
contradicting evidence
dependencies
explicit human assessment
explicit user pin/preference
analyzer/version provenance
```

A user selecting something should not necessarily mean:

```text
probability = 1.0
```

It may instead mean:

```text
projection preference / explicit selection
```

Repeated correlated evidence must not accidentally inflate confidence.

Explain whether the initial MVP should store a simple score while retaining enough provenance to upgrade to better scoring later.

---

# 13. Data-flow graph is foundational

Design in detail a **ReCode-native Data Flow Graph** built from Ghidra High P-Code.

This is one of the most important parts of the document.

The graph should be optimized for ReCode's needs rather than mirroring Ghidra objects one-to-one.

A FunctionDataFlowGraphHypothesis should contain a compact graph representing concepts such as:

```text
Value
COPY
MULTIEQUAL
LOAD
STORE
CALL
RETURN
ADD/SUB/MUL/etc.
comparisons
casts/extensions
pointer/address computation
...
```

Determine what should be preserved from High P-Code and what can be normalized.

Requirements:

- compact memory representation;
- stable NodeId;
- deterministic graph construction when possible;
- forward traversal;
- backward traversal;
- efficient predecessor/successor lookup;
- instruction/address provenance;
- originating High P-Code operation provenance where useful;
- ability to map nodes back to generated/decompiled source;
- ability to jump to CFG/basic-block context;
- ability to cross function boundaries;
- incremental invalidation when parent function/DFG changes.

Do not merely say "use adjacency lists".

Design the actual logical/physical data representation.

Discuss CSR-like storage, packed edges, edge kinds, node arrays, reverse adjacency, and costs.

---

# 14. Interprocedural "tentacles"

Function DFGs should physically remain manageable per-function graphs, but logically behave like a large interprocedural graph.

Do **not** automatically create one physically gigantic graph for the entire executable if this harms incremental rebuilding and memory behavior.

Instead investigate something like:

```text
Function A DFG
Function B DFG
Function C DFG
        +
interprocedural endpoint links
```

Traversal APIs should make these boundaries nearly invisible.

Function boundaries should expose stable ABI-level endpoints even before a prototype is known.

For Windows x64, examples include:

```text
RCX
RDX
R8
R9

XMM0...
stack argument locations

RAX / XMM0 return endpoints
```

Do not require FunctionPrototypeHypothesis to exist before interprocedural analysis.

Conceptually:

```text
caller:v17
    |
    | CALL argument in RCX
    v
callee:RCX endpoint
```

Likewise return flow:

```text
callee:RAX
    |
    v
caller:call_result
```

This solves the circular dependency:

```text
need signature for interprocedural analysis
need interprocedural analysis to infer signature
```

A prototype can later be derived from endpoint usage.

Study the current decompiler/calling-convention/signature infrastructure and determine how to integrate this.

---

# 15. Call targets may themselves be hypothetical

Especially for:

```asm
call rax
```

the target may be uncertain.

Potentially:

```text
CallTargetHypothesis C1 -> FunctionHypothesis F1
CallTargetHypothesis C2 -> FunctionHypothesis F2
```

Therefore interprocedural DFG edges may themselves depend on call-target hypotheses.

The design must not hardwire every CALL node to exactly one callee forever.

Explain how candidate interprocedural links should work.

---

# 16. CFG integration and UnderCondition

The DFG and CFG must work together.

A DFG node should be able to identify the machine instruction and Basic Block in which it executes.

The system must support quickly answering:

> Under what control-flow condition can this DFG node execute?

For example:

```cpp
v3 = x->type;

if (v3 == 2) {
    y = x->weapon;
}
```

The system should derive something equivalent to:

```text
LOAD(x,+0x20)
under condition:
    LOAD(x,+0x4) == 2
```

Design a compact canonical Condition IR.

Initially it may support a restricted but useful subset:

```text
Value == Constant
Value != Constant
AND
OR
NOT
```

Do not use arbitrary strings.

Prefer interned canonical condition DAGs/expressions so equality and deduplication are efficient.

The CFG should allow computing path conditions from the entry block to a selected block.

Be careful:

```text
(A AND B) OR (C AND D)
```

cannot be flattened into a simple set of predicates.

Discuss:

- dominators;
- predecessor paths;
- branch predicates;
- loops;
- PHI/MULTIEQUAL;
- irreducible control flow;
- condition simplification;
- avoiding exponential path explosion;
- caching/materializing conditions;
- approximation when exact path conditions are too expensive.

---

# 17. Do not store one global UnderCondition directly on a DFG node

This is critical.

Consider:

```cpp
if (x->type == 1)
    Foo(x);

if (x->type == 2)
    Foo(x);
```

Inside `Foo`, the same static parameter/value node is reachable under two caller contexts.

Therefore a static DFG node cannot simply have:

```text
node.under_condition = type == 1
```

because another context has `type == 2`.

Instead design a model where conditions belong to:

- paths;
- observations;
- hypotheses;
- provenance contexts;
- interprocedural derivations;

rather than globally mutating the node.

Explain the exact representation.

A useful conceptual result is:

```text
StructFieldHypothesis:
    base = Foo:x
    offset = 0x20
    context = x.type == 1
```

and independently:

```text
StructFieldHypothesis:
    base = Foo:x
    offset = 0x20
    context = x.type == 2
```

These may both be valid and should not automatically conflict.

---

# 18. MULTIEQUAL / provenance-sensitive paths

Explicitly design for:

```text
v3 = MULTIEQUAL(v1, v2)
```

where:

```text
v1 under x.type == 1
v2 under x.type == 2
```

`v3` must retain enough provenance to understand that it can originate from either path.

This is particularly important for SameType analysis and UnderCondition reasoning.

The plan should include clear diagrams showing how provenance survives through:

- COPY;
- MULTIEQUAL;
- CALL;
- RETURN;
- LOAD/STORE;
- arithmetic;
- caller/callee transitions.

---

# 19. Canonical memory expression

When analyzing memory accesses, create a normalized representation such as:

```text
base
+ displacement
+ i1 * scale1
+ i2 * scale2
+ ...
```

For example:

```text
x + 0x20
x + index*4 + 0x20
x + i*stride1 + j*stride2 + 0x40
```

Design a canonical value type, for example conceptually:

```cpp
MemoryExpr {
    NodeRef base;
    int64 displacement;
    IndexTerm indices[];
}
```

where:

```cpp
IndexTerm {
    NodeRef index;
    int64 scale;
}
```

Canonicalization matters for:

- deduplication;
- indexing;
- comparing accesses from different functions;
- array recognition;
- struct-field recognition;
- tag/type propagation.

However:

> A memory access is not automatically a structure field.

For:

```text
base + index*4
```

the semantic meaning might be:

- array;
- array member inside a struct;
- lookup table;
- pointer arithmetic;
- something else.

The raw DFG should preserve the memory access observation.

A semantic analyzer then proposes hypotheses such as:

```text
StructFieldHypothesis
ArrayHypothesis
ArrayFieldHypothesis
...
```

Avoid premature semantic commitment.

---

# 20. StructField hypotheses

Design StructField-like hypotheses carefully.

A hypothesis may include concepts such as:

```text
base NodeRef
canonical MemoryExpr
read/write usage
observed storage width
candidate type
context/condition
originating instruction/access sites
parent DFG hypothesis
```

Do not necessarily put everything into one giant object; investigate normalized payloads and shared/interned values.

Multiple machine accesses should be able to support one semantic hypothesis.

Example:

```text
StructFieldHypothesis H17:
    owner/type candidate ...
    +0x20
    candidate type Weapon*

Evidence/access sites:
    DFG1:n12
    DFG8:n55
    DFG17:n9
```

Do not generate thousands of duplicate identical StructField hypotheses merely because thousands of accesses support the same interpretation.

Canonicalization/idempotence is mandatory.

Repeated analyzer execution must not create duplicate semantic knowledge.

---

# 21. SameType hypothesis

For the first implementation, focus on **SameType**, not SameObject/SameValue.

The goal is structure/type reconstruction.

Conceptually:

```text
SameTypeHypothesis
    nodes = [...]
```

However, carefully study whether storing one monolithic mutable set is actually the correct physical/logical design.

We need to support statements such as:

```text
X:param1
Y:param1
Z:v17
```

being believed to share the same data type.

This lets us collect memory-access/StructField hypotheses from distant parts of the binary.

For a selected value:

```text
X:param1
```

we should be able to quickly find all type-equivalent DFG nodes and then all relevant StructField hypotheses.

The earlier conceptual query is:

```text
X:param1
    ↓
SameType knowledge
    ↓
all equivalent/related DFG nodes
    ↓
all StructField hypotheses
    ↓
aggregate
    ↓
StructHypothesis / selected structure projection
```

Investigate whether SameType should physically be represented as:

- one hypothesis with a node set;
- pairwise/edge hypotheses;
- equivalence components built as a materialized projection;
- union-find derived index;
- another compact representation.

There is an important requirement:

Type-equivalence knowledge may later need to split when supporting hypotheses disappear.

Therefore irreversible union-find as the only source of truth may be problematic.

It may still be excellent as a rebuildable materialized index.

Explain the tradeoff.

---

# 22. SameType provenance hierarchy

SameType analysis must preserve provenance/context.

Example:

```cpp
if (x->type == 1)
    Foo(x);

if (x->type == 2)
    Foo(x);
```

Inside Foo there is one static parameter node.

However its incoming values originate from different call contexts.

Likewise:

```text
v3 = MULTIEQUAL(v1, v2)
```

may combine differently conditioned values.

The earlier idea is that SameType knowledge may retain a parent/child relation between participating nodes/occurrences so traversal can start from higher-level origins and move downward while accumulating conditions.

Investigate this carefully rather than blindly implementing a `vector<NodeRef>`.

Design the minimum representation needed to preserve:

- type equivalence;
- data-flow provenance;
- caller/callee provenance;
- MULTIEQUAL origin;
- accumulated condition context.

We want queries such as:

> Starting from X:param1, find all nodes believed to share its type, together with the provenance paths and conditions under which those associations were derived.

This is required for discriminated structures/classes.

---

# 23. Structure/class reconstruction with conditions

One major target is recovering non-virtual discriminated types.

Example:

```cpp
if (x->type == 1) {
    use *(x + 0x20);
}

if (x->type == 2) {
    use *(x + 0x30);
}
```

The system should eventually be capable of deriving knowledge like:

```text
Type discriminator:
    field +0x4

type == 1:
    field +0x20 ...

type == 2:
    field +0x30 ...
```

Potentially leading to:

```text
base/common structure
derived variant A
derived variant B
```

or another suitable model.

Conditions must therefore survive:

```text
CFG
→ DFG observation
→ StructFieldHypothesis
→ SameType aggregation
→ Struct/Class hypothesis
```

Explain this pipeline in detail.

---

# 24. Do not turn unresolved contradictions directly into C unions

This distinction is important.

Example:

```text
H1: +0x20 is Weapon*
H2: +0x20 is Vehicle*
```

with no discriminator does **not** automatically mean:

```cpp
union {
    Weapon* weapon;
    Vehicle* vehicle;
};
```

It may simply mean the system is uncertain.

By contrast:

```text
type==1 -> +0x20 Weapon*
type==2 -> +0x20 Vehicle*
```

may provide evidence for a discriminated union/variant-like representation.

The selected program projection may choose one hypothesis temporarily while still exposing unresolved alternatives.

Document this semantic distinction.

---

# 25. Semantic tags

The old FactEngine design contained a powerful semantic-tagging concept.

Preserve and integrate it into the hypothesis system.

Example:

A user identifies some DFG value as:

```text
Ammo
```

Create a SemanticTag-like hypothesis.

Then propagate semantic meaning through data flow.

Examples:

```text
COPY:
    Ammo -> Ammo

ADD constant:
    Ammo + 10 -> still Ammo

CALL:
    tagged caller argument
    -> callee ABI endpoint

RETURN:
    callee return endpoint
    -> caller result
```

The exact propagation rules are domain-specific.

The engine should allow analyzer/rule implementations to decide which operations preserve semantic meaning.

This can allow a tag set in one place to appear far away in the binary automatically.

Eventually the binary becomes covered in semantic information such as:

```text
Ammo
Health
Position
EntityId
Weapon
Physics
Network
Rendering
...
```

These tags may also assist:

- subsystem grouping;
- type inference;
- function semantics;
- class reconstruction;
- navigation/search;
- AI agents.

Treat tags as hypotheses, not as a completely separate metadata subsystem.

---

# 26. Materialized semantic propagation

Do not automatically persist one heavyweight hypothesis/event for every transitively propagated tag occurrence if this would explode storage.

Investigate a distinction between:

```text
durable source hypothesis
```

and:

```text
derived/materialized propagation result
```

For example:

```text
Tag(v17, Ammo)
```

may be durable.

The transitive result:

```text
Ammo reaches:
    Function1:v21
    Function7:v4
    Foo.RCX
    Bar.RAX
    ...
```

could be a rebuildable materialized index.

But because the architectural principle says projections/results are themselves hypotheses, explain carefully how derived/materialized hypotheses fit this model without forcing every cached traversal result into the durable event log.

Distinguish:

- durable hypothesis identity;
- transient calculation;
- materialized derived hypothesis;
- materialized index;
- event history.

This distinction is important.

---

# 27. Analyzer architecture

Call the components that derive knowledge **Analyzers** for now.

Avoid prematurely introducing an overly generic Rule DSL unless the project actually benefits from one.

Analyzers may consume:

```text
DataFlowGraphHypothesis
CfgHypothesis
StructFieldHypothesis
SameTypeHypothesis
SemanticTagHypothesis
...
```

and produce more hypotheses.

Examples:

```text
MemoryAccessAnalyzer
SameTypeAnalyzer
StructRecoveryAnalyzer
TagPropagationAnalyzer
PrototypeInferenceAnalyzer
DiscriminatorAnalyzer
...
```

Study the existing `runtime/analysis` and `services/analyzers` architecture.

Determine whether the current:

```text
analyzer registry
prerequisites
revision-stamped snapshots
trigger selection
scheduler
mutation proposals
```

can evolve naturally into a hypothesis-producing analyzer pipeline.

The plan should specify:

- inputs;
- outputs;
- triggering;
- incremental rerun conditions;
- dependency tracking;
- idempotency;
- cancellation;
- parallelism;
- avoiding duplicate work.

---

# 28. Incremental analysis

Incrementality is mandatory.

Example:

```text
New FunctionHypothesis discovered
    ↓
new DataFlowGraphHypothesis
    ↓
new memory accesses
    ↓
new StructFieldHypotheses
    ↓
SameType component expands
    ↓
StructHypothesis updated/replaced
```

Do not recompute the entire binary.

The dependency graph should make local invalidation and recomputation possible.

Study whether analyzers should subscribe to hypothesis kinds/events or whether another scheduling mechanism is preferable.

Provide concrete incremental examples.

---

# 29. Indexing strategy

We absolutely need indices.

Potential queries include:

```text
address -> all FunctionHypotheses

FunctionHypothesis -> all DFG/CFG/prototype hypotheses

Hypothesis -> parents
Hypothesis -> children

DFG NodeRef -> StructFieldHypotheses
DFG NodeRef -> SemanticTagHypotheses
DFG NodeRef -> SameType membership

type/structure -> field hypotheses

instruction address -> hypotheses derived from it

branch -> visible hypotheses

kind -> hypotheses

origin analyzer -> hypotheses
```

But every index consumes RAM.

Do not create an index simply because it might occasionally be convenient.

For every proposed index, classify it as:

- required hot index;
- optional/lazy index;
- rebuildable cache;
- query-by-scan acceptable;
- SQLite-only/on-disk index.

Estimate cardinality and likely memory cost.

Example:

If a DFG generally contains only a small number of StructField hypotheses, perhaps:

```text
DFG -> scan local StructField IDs
```

is cheaper than maintaining:

```text
NodeRef -> vector<StructFieldHypId>
```

for every node.

The plan must explicitly discuss such tradeoffs.

---

# 30. Repositories versus global store

Investigate the best organization.

A likely direction is:

```text
HypothesisStore
    identity/lifecycle/dependencies
    common metadata

Typed stores/repositories:
    FunctionHypStore
    DfgHypStore
    CfgHypStore
    StructFieldHypStore
    SameTypeHypStore
    TagHypStore
    ...
```

This provides localized payload/index logic while maintaining one unified dependency/lifecycle graph.

Compare this to fully independent repositories.

Avoid a design where cross-repository invalidation becomes an ad hoc mess.

---

# 31. Branching, worktrees, and semantic merge

The hypothesis model should eventually power Git-like branches/worktrees.

A branch should preserve alternative knowledge rather than destructively overwrite it.

Example:

Branch A:

```text
Field F17 name = health
```

Branch B:

```text
Field F17 name = hitPoints
```

Merge should retain both hypotheses.

It should not require immediate destructive conflict resolution.

The candidate/hypothesis projection exposes:

```text
health
hitPoints
```

The selected program projection may choose one deterministically.

Later a user can explicitly add a preference/assessment/selecting hypothesis.

The losing alternative remains in history.

Investigate how this should fit the existing event log.

Potential conceptual model:

```text
Branch = event-history head

events have causal parents

normal event = one parent
merge event = two parents
```

Do not blindly rely on wall-clock timestamps for merge ordering.

If `latest wins` exists as a projection policy, define deterministic causal semantics and tie breaking.

This may be a later implementation phase, but the hypothesis architecture must not prevent it.

---

# 32. Current event log integration

Study the existing append-only event log and projection system deeply.

Determine:

- what remains unchanged;
- what events become hypothesis-creation events;
- what existing canonical state events must eventually be replaced or wrapped;
- whether hypothesis creation should itself be represented as typed events;
- how evidence/assessment/invalidation is represented;
- how replay reconstructs the same hypothesis graph;
- how SQLite remains a rebuildable projection;
- how selected program projection is rebuilt;
- how old projects migrate.

Do not reinterpret every historical state snapshot as a simultaneous competing hypothesis unless that interpretation is actually valid.

Existing history may represent revision rather than alternative epistemic claims.

Plan migration explicitly.

---

# 33. SQLite / persistence design

Study the current SQLite projection schema.

Design an efficient materialization strategy for:

```text
hypothesis identities
typed payloads
dependencies
reverse dependencies
provenance
selection
branch visibility
indexes
projection checkpoints
```

Do not assume one giant JSON/blob table is necessarily correct.

At the same time, do not normalize everything into dozens of tiny tables without justification.

Consider:

- hot in-memory representation;
- cold persistent representation;
- replay speed;
- migration/versioning;
- partial loading;
- large projects;
- millions of hypotheses.

Explain what is authoritative and what is rebuildable.

---

# 34. Frontend / visualization requirements

The new ReCode data-flow graph must eventually be visualized in the VS Code frontend.

The plan should include backend API/RPC requirements for this, even though implementation is not part of this task.

Important UX capability:

A user viewing Function A's DFG should be able to follow an interprocedural edge into Function B.

For example:

```text
A:v17
  |
  | RCX argument
  v
B:param/RCX
```

Clicking/following the edge should navigate to B's graph and selected node.

The frontend should also eventually visualize:

- hypothesis provenance;
- parent/child hypotheses;
- alternative hypotheses;
- confidence/score;
- selected candidate;
- unresolved alternatives;
- conditions;
- SameType/type-equivalent values.

Study the existing RPC/frontend-facing model and identify integration points.

Do not design the frontend deeply unless required, but define the backend contracts the frontend will need.

---

# 35. Required architecture diagrams

The document should contain multiple clear Mermaid or ASCII diagrams.

At minimum show:

1. Current ReCode architecture relevant to this migration.
2. Event log → hypothesis projection → selected program projection.
3. Hypothesis dependency graph.
4. Function → CFG hypothesis → DFG hypothesis → StructField hypotheses → Struct hypothesis.
5. Per-function DFGs with interprocedural "tentacles".
6. CFG + DFG + conditions.
7. SameType propagation across functions.
8. MULTIEQUAL with multiple conditional origins.
9. User override as additive hypothesis.
10. Branch merge retaining competing hypotheses.
11. Invalidation cascade.
12. Physical storage/index architecture.

Make the diagrams understandable without reading implementation code.

---

# 36. Required worked use cases

The document must end with detailed step-by-step worked examples proving the architecture.

Do not merely describe features abstractly.

## Use case A: Two functions at the same address

Show:

```text
0x140001000
    FunctionHyp A
    FunctionHyp B
```

Explain:

- identity;
- storage;
- indexes;
- DFG ownership;
- selected projection;
- decompiler behavior;
- deletion/invalidation;
- UI query.

---

## Use case B: Structure reconstruction from many functions

Example:

```cpp
Function X(CPed* p)
{
    read p + 0x20;
}

Function Y(CPed* p)
{
    write p + 0x30;
}

Function Z(CPed* p)
{
    read p + 0x40;
}
```

Show:

```text
DFGs
→ memory expressions
→ StructField hypotheses
→ SameType knowledge
→ aggregation
→ StructHypothesis
→ selected C structure
```

Explain the exact fast query path for:

> Give me all currently known fields for the type of X:param1.

---

## Use case C: Caller-dependent discriminator

Use this exact family of example:

```cpp
if (x->type == 1)
    Foo(x);

if (x->type == 2)
    Foo(x);
```

Inside:

```cpp
void Foo(void* x)
{
    ...
}
```

Show:

- caller CFG conditions;
- caller DFG nodes;
- ABI endpoint connection;
- Foo parameter node;
- provenance;
- SameType analysis;
- UnderCondition;
- StructField hypotheses created inside Foo;
- why type==1 and type==2 contexts are not contradictions;
- how a later class/variant hypothesis may emerge.

---

## Use case D: MULTIEQUAL

Example:

```text
v3 = MULTIEQUAL(v1, v2)

v1 comes from context type==1
v2 comes from context type==2
```

Show precisely what provenance/context is retained and how downstream hypotheses are conditioned.

---

## Use case E: Nested fields

Example:

```cpp
p2 = *(p1 + 0x20);
p3 = *(p2 + 0x8);
```

Show how the DFG and StructField hypotheses preserve the bridge:

```text
TypeA +0x20 -> TypeB
TypeB +0x8  -> TypeC
```

---

## Use case F: Semantic Ammo tag

A user tags one value:

```text
Ammo
```

Then the value flows through:

```text
COPY
ADD 10
CALL
callee arithmetic
RETURN
```

Show:

- durable source hypothesis;
- propagation;
- which derived results are persisted;
- which can remain materialized caches;
- provenance;
- query path:

```text
Find all program locations currently associated with Ammo.
```

---

## Use case G: User structure override

Automatic hypotheses:

```text
+0x20 uint32
+0x24 uint32
```

User adds:

```text
+0x20 uint64
```

Show:

- new immutable user hypothesis;
- no destructive edit;
- selected structure changes;
- old hypotheses remain queryable;
- branch merge behavior.

---

## Use case H: Hypothesis invalidation/deletion

Example:

```text
FunctionHyp
 ↓
DFGHyp
 ↓
StructFieldHyp
 ↓
StructHyp
```

Invalidate/supersede the FunctionHypothesis.

Show exactly what happens to every descendant:

- active state;
- stale state;
- cache invalidation;
- persistent history;
- physical memory reclamation.

---

# 37. Performance analysis

Create a dedicated performance section.

Assume a large executable may produce:

```text
hundreds of thousands / millions of DFG nodes
millions of hypotheses
millions of dependency edges
large numbers of memory accesses
large numbers of semantic propagation relationships
```

Discuss:

- RAM footprint;
- startup/replay;
- incremental analyzer latency;
- query latency;
- index cost;
- graph traversal;
- caching;
- memory locality;
- threading;
- lock strategy;
- read-heavy workloads;
- SQLite interaction;
- frontend paging.

Explicitly identify designs that should be avoided.

For example:

```text
one allocation per hypothesis
shared_ptr graph
unordered_map for every tiny relation
duplicated strings
duplicated NodeRef vectors
duplicated full structure snapshots for every tiny edit
```

unless measurements justify them.

---

# 38. Compatibility and migration strategy

The plan should not require rewriting the whole backend at once.

Propose staged integration.

For example, investigate phases such as:

```text
Phase 1:
Hypothesis identity/store/dependency graph.

Phase 2:
Function hypotheses while keeping compatibility selected function view.

Phase 3:
Native CFG/DFG hypotheses.

Phase 4:
Interprocedural DFG endpoints.

Phase 5:
StructField and SameType analyzers.

Phase 6:
Struct hypotheses / projections.

Phase 7:
Semantic tags.

Phase 8:
User edits as hypotheses.

Phase 9:
Branch/worktree semantic merge.
```

Do not copy this blindly; improve the phases based on the actual repository.

For every phase include:

- files/components touched;
- new APIs;
- migration shims;
- tests;
- exit criteria;
- risks.

---

# 39. Testing strategy

Design tests before implementation.

At minimum propose unit/integration/replay tests for:

- deterministic hypothesis identity;
- duplicate analyzer results;
- parent/child dependency traversal;
- invalid handle detection;
- deletion/invalidation;
- event replay;
- two functions at one address;
- multiple DFG hypotheses;
- interprocedural endpoint traversal;
- reverse traversal;
- CFG condition reconstruction;
- MULTIEQUAL conditions;
- SameType across functions;
- StructField canonicalization;
- user hypotheses;
- selected projection;
- semantic tag propagation;
- cache invalidation;
- branch merge conflicts;
- millions-of-items memory/performance stress tests.

Include measurable performance/memory acceptance criteria where possible.

---

# 40. Source investigation expectations

Spend most of the task **investigating the repository and thinking**, not writing generic architecture prose.

Start with the major areas, but follow the actual code wherever necessary:

```text
core/domain
core/contracts
core/events

runtime/project
runtime/analysis
runtime/event_store
runtime/projections
runtime/storage
runtime/rpc

services/analyzers
services/decompiler
services/sleigh / translation engine

tests/integration
tests/replay
```

Pay particular attention to:

- current function identity and storage;
- current function-at-address assumptions;
- current CFG representation;
- current P-Code/High-P-Code representation;
- decompiler outputs;
- call graph/call-site representation;
- calling convention/prototype analysis;
- type and field storage;
- project commands/events;
- analyzer scheduler;
- replay;
- generated source caches;
- RPC overlays and temporary overrides.

For every important conclusion, link the relevant implementation.

Do not assume documentation is perfectly current. Prefer current source/CMake/tests when documentation disagrees.

---

# 41. Required section: proposed hypothesis catalogue

Include a table of every hypothesis kind you believe should exist in the first several implementation stages.

For each one document:

```text
Name
Purpose
Why it needs to be a hypothesis
Parent/dependencies
Payload
Identity
Expected cardinality
Expected lifetime
Indexes
Persistence/materialization policy
Invalidation rules
Confidence semantics
Whether it could be removed/merged with another hypothesis kind
```

Examples to evaluate, rename, merge, or reject:

```text
FunctionHypothesis
FunctionCfgHypothesis
FunctionDataFlowGraphHypothesis
FunctionPrototypeHypothesis
CallTargetHypothesis

SameTypeHypothesis

StructFieldHypothesis
StructHypothesis
ClassHypothesis
InheritanceHypothesis

SemanticTagHypothesis
```

Do not blindly accept this list.

Minimize ontology bloat.

If two proposed kinds should actually be one, say so.

If another fundamental kind is missing, add it.

---

# 42. Required section: proposed C++ API/data model

Provide concrete illustrative C++23 structures/interfaces.

Not final production code, but enough to make the architecture unambiguous.

Show concepts like:

```cpp
HypothesisId
HypothesisHandle
HypothesisMetadata
HypothesisStore
TypedHypothesisStore<T>

NodeId
NodeRef

FunctionDataFlowGraph
DataFlowNode
DataFlowEdge

ConditionExprId

MemoryExpr

SameType representation

HypothesisQuery / indexes

Resolver / ProgramProjection
```

Show how a caller performs common operations.

For example:

```cpp
auto functions = hypotheses.functions_at(address);

auto dfg = hypotheses.selected_dfg(function_id);

auto related = same_types.related_nodes(node);

auto fields = fields.for_type_equivalent_nodes(node);

auto result = resolver.resolve(branch_head, policy);
```

Exact names are yours to design.

Favor APIs that prevent invalid references and accidental expensive operations.

---

# 43. Required section: open questions and dangerous assumptions

End with a ranked list of unresolved architectural questions.

Separate:

```text
Must decide before implementation
Can defer until MVP
Can safely optimize later
```

For every dangerous assumption, explain how it could break the architecture.

Examples:

- deterministic hypothesis identity collisions;
- SameType splitting;
- context explosion;
- path-condition explosion;
- indirect calls;
- recursive functions;
- loops;
- analyzer cycles;
- branch-specific visibility;
- stale derived hypotheses;
- DFG regeneration changing NodeIds;
- persistence format evolution;
- source mapping;
- memory reclamation;
- concurrent analysis.

---

# Final quality bar

This should be an **architecture investigation document**, not a brainstorm.

A strong result should make it possible for another engineer/LLM to understand:

1. how ReCode works today;
2. where the current single-truth assumptions live;
3. what the new hypothesis-centered model is;
4. how hypotheses are stored efficiently;
5. how identities and lifetime work;
6. how dependencies are represented;
7. how event sourcing integrates with hypotheses;
8. how the two projection stages work;
9. how the native DFG/CFG is designed;
10. how interprocedural traversal works;
11. how SameType works;
12. how control-flow conditions propagate;
13. how structures/classes are recovered;
14. how semantic tags propagate;
15. how user edits become hypotheses;
16. how invalidation/deletion works;
17. how the frontend will query and visualize this;
18. how the whole design can be introduced incrementally into the existing codebase.

Be skeptical of the proposed ideas.

If some assumption above is fundamentally wrong, inefficient, or unnecessarily complex, say so explicitly and propose a better design.

Do not preserve an idea merely because it appears in this prompt.

However, do not silently ignore requirements either: explain why a requirement should change if you recommend changing it.

The final document should be detailed enough that the next reviewer can critique the architecture itself instead of spending most of their time rediscovering the repository.
