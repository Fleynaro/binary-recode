# Hypothesis System Integration Plan

**Status:** Implementation in progress. Initial identity, support/resolution, durable projection, candidate API, native graph persistence, and report/fault-test slices are tracked in the [Hypothesis Test Ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md); the remaining design contracts are not complete.
**Original investigation:** The previous author reported reviewing the backend snapshot of 2026-10-02 and the frontend checkout at C:\RE
e-vscode.  
**Review evidence:** Attached IDEA(1).md, this plan, PROJECT_OVERVIEW.md, and primary P-Code/ABI documentation. Repository source and AGENTS.md were not supplied for this review; inherited source links and implementation-specific findings require confirmation against the target checkout in phase 0.  
**Scope:** Hypothesis core model, ownership/provenance, event and payload durability, projections, analysis, selected compatibility APIs, RPC, staged migration and acceptance scenarios.

## Executive recommendation

Make Hypothesis the common representation of recovered knowledge, including uncertain entities, relations and reconstructed aggregates. In this document, **claim is a synonym for an immutable hypothesis**, not a second domain model. A compact derivation/support record explains how a hypothesis is justified; it is infrastructure, not a new authoritative Fact/Entity ontology. A relation such as SameType is itself a hypothesis.

Retain immutable history and coexistence of competing interpretations. Add a candidate projection and an early resolver-backed selected-program adapter. A reconstructed structure, prototype or coherent resolution is a higher-level hypothesis with explainable inputs. Rendering a selected snapshot is a deterministic view of those hypotheses. It does not establish a separate final semantic truth.

Use stable subject anchors, immutable hypothesis IDs, compact handles, one common lifecycle/dependency registry and typed payload stores. Separate ownership, required references, independent derivations, semantic relations and DFG edges. A change in selection leaves other supported candidates alive. A withdrawal of their last support affects their dependent knowledge.

Durable history must retain every immutable payload needed to interpret a historical hypothesis. An event that references a DFG blob cannot be replayed from SQLite alone after that blob has been deleted. Treat retained referenced payloads as part of the logical event history; reserve ordinary cache eviction for reproducible copies and indexes.

### Review corrections incorporated

| Severity | Problem in the previous plan | Corrected decision and location |
|---|---|---|
| Critical | Field identity used a mutable SameType component; ownership and proof dependencies were conflated. | Stable SubjectRef anchors, explicit owned hypotheses and separate dependency kinds (§§3–4, 11–12). |
| Critical | DFG/field support could survive loss of a mandatory owner; changing selection could be mistaken for invalidation. | Required-reference closure plus OR-of-AND support; selection, withdrawal, applicability and residency are separate (§§3, 6, 17). |
| Critical | SameType included same-object language; context-sensitive call returns and memory effects were underspecified. | Exact scoped type equality only; matched call/return context and conservative memory-effect links (§§9–13). |
| Critical | Referenced graph blobs were described as both disposable caches and sufficient durable history. | Retained payload closure, blob-before-event publication and atomic batch recovery (§16). |
| High | A selected semantic resolution could escape the “results are hypotheses” requirement. | ResolutionHypothesis contains selected IDs, alternatives/holes, policy and dependency read set; Snapshot is its view/lease (§17). |
| High | Coherent resolution and durable user edits arrived after consumers had already switched. | MVP resolver precedes the switch; durable edits and one authoritative write path arrive at the migration seam (§22). |
| High | Re-analysis tracked positive parents only, so new candidates or removed observations could leave aggregates current incorrectly. | Partition/query read sets, producer publication sets and completed-run replacement (§14). |
| High | Merge retained assertions but did not define retractions or concurrent pins. | Observed assertion tags, explicit causal preference conflict and scope-aware merge (§19). |
| Medium | RAM estimates understated ID indexes and omitted support multiplicity/edge metadata. | Explicit hypothesis/support/edge cardinalities and measured hot/cold budgets (§5, 21). |
| Medium | Illustrative IDs, handles, branch flags, spans and condition IDs crossed incompatible lifetimes. | Immutable metadata separated from snapshot state; stable boundary references and owning leases (§24). |

### Design decisions at a glance

| Concern | Recommendation | Existing integration surface |
|---|---|---|
| Candidate knowledge | Candidate-aware HypothesisProjection plus coherent selected adapter | [IProjectQuery](core/contracts/project_query.cppm), [SoftwareModelQuery](runtime/projections/software_model/query.cppm). |
| Hypothesis versus support | One immutable proposition, several independently sufficient support records | Discovery and semantic analyzer output paths in [analysis coordinator](runtime/project/analysis/analysis_coordinator.cppm). |
| Subjects and owners | Stable anchors name the question; hypotheses describe competing answers and ownership | [FunctionKey](core/domain/function.cppm), [data types](core/domain/data_type.cppm), [signatures](core/domain/function_signature.cppm). |
| Physical storage | Central common registry, typed stores, local graph arrays; no allocation per hypothesis | [projections](runtime/projections/projection_coordinator.cppm), [SQLite](runtime/storage/sqlite_projection_store.cppm). |
| DFG and contexts | Exact graph versions, machine endpoints, operand/predecessor metadata and conservative memory effects | [Decompilation](core/domain/decompilation.cppm), [DecompilerService](services/decompiler/decompiler_service.cppm). |
| User edits | Immutable user hypotheses, assessments and preferences through one commit lane | [source mutations](runtime/rpc/service/source/mutations.cppm), [ProjectSession](runtime/project/project_session.cppm). |
| Persistence | Log plus retained referenced payloads is authority; SQLite and hot indexes are rebuildable | [AppendOnlyLog](runtime/event_store/append_only_log.cppm), [SQLite projection](runtime/storage/sqlite_projection_store.cppm). |
| Rollout | Shadow comparison, explicit migration cut, then one direction from hypotheses to compatibility views | [legacy adapter](runtime/project/analysis/legacy_analysis_adapter.cppm), [RPC source repository](runtime/rpc/service/source/generated_source_repository.cppm). |

## 1. Investigation scope and method

The original investigation identified the following source surfaces. Their links are retained for implementation work; this document review could confirm the attached architecture guide, but could not independently inspect those source files:

- Domain identities and payloads: [function.cppm](core/domain/function.cppm), [instruction.cppm](core/domain/instruction.cppm), [basic_block.cppm](core/domain/basic_block.cppm), [decompilation.cppm](core/domain/decompilation.cppm), [data_type.cppm](core/domain/data_type.cppm), [function_signature.cppm](core/domain/function_signature.cppm), and [architecture.cppm](core/domain/architecture.cppm).
- Query, event, analysis, and persistence contracts: [project_query.cppm](core/contracts/project_query.cppm), [analyzer.cppm](core/contracts/analyzer.cppm), [event.cppm](core/events/event.cppm), [function_events.cppm](core/events/function_events.cppm), [type_events.cppm](core/events/type_events.cppm), [AppendOnlyLog](runtime/event_store/append_only_log.cppm), [ProjectionCoordinator](runtime/projections/projection_coordinator.cppm), and [SqliteProjectionStore](runtime/storage/sqlite_projection_store.cppm).
- Current project/runtime path: [ProjectSession](runtime/project/project_session.cppm), [SoftwareModelProjection](runtime/projections/software_model_projection.cppm), [SoftwareModelQuery](runtime/projections/software_model/query.cppm), [analysis coordinator](runtime/project/analysis/analysis_coordinator.cppm), [legacy adapter](runtime/project/analysis/legacy_analysis_adapter.cppm), [analysis scheduler](runtime/analysis/analysis_scheduler.cppm), and [AnalyzerRegistry](runtime/analysis/analyzer_registry.cppm).
- Legacy assumptions: [AnalyzerContext](services/analyzers/shared/src/analyzer_context.cppm), [analyzer types](services/analyzers/shared/src/analyzer_types.cppm), and [built-in analyzer registration](services/analyzers/analyzer_builtin.cpp).
- Decompiler and UI contract: [DecompilerService](services/decompiler/decompiler_service.cppm), [GeneratedFunctionArtifactBuilder](runtime/rpc/service/source/function_artifact_builder.cppm), [GeneratedSourceRepository](runtime/rpc/service/source/generated_source_repository.cppm), [function RPC handlers](runtime/rpc/service/functions.cppm), [RPC API](runtime/rpc/API.md), frontend [contracts](../re-vscode/contracts/src/index.ts), [HighPcodeViewer](../re-vscode/webview/src/components/HighPcodeViewer.tsx), [highPcode helpers](../re-vscode/webview/src/lib/highPcode.ts), and [selection integration](../re-vscode/extension/src/highPcodeSelection.ts).
- Existing contract coverage: [event codec tests](core/tests/event_codec_tests.cppm), [domain tests](core/tests/domain_tests.cppm), [runtime tests](runtime/tests/runtime_tests.cppm), [project tests](runtime/project/tests/project_tests.cppm), [backend RPC integration tests](runtime/rpc/tests/backend_service_integration_tests.cppm), [replay tests](tests/replay/replay_tests.cppm), [decompiler tests](services/decompiler/tests), and [end-to-end tests](tests/integration/end_to_end_tests.cppm).

This revision changes the integration plan only. It makes no production-code or project-data changes and reports no successful builds/tests. Detailed implementation findings below are inherited from the original investigation; PROJECT_OVERVIEW.md corroborates the main service/runtime boundary and event path. Where the overview describes all source edits as durable but the original investigation identifies process-local overlays, phase 0 must inspect the actual mutation handlers rather than silently choosing one account.

## 2. Current architecture and constraints

### 2.1 Current execution path

~~~mermaid
flowchart TD
    B["Binary / project inputs"] --> L["Loader and decoder"]
    L --> LA["Legacy analyzers / adapter"]
    L --> E["Typed event proposals"]
    LA --> E
    X["Native analyzer registry"] --> Y["Entry materialization analyzer"]
    Y --> NS["Native scheduler / proposals"]
    NS --> E
    E --> PR["ProjectionCoordinator"]
    PR --> A["Append-only event log"]
    A --> P["SoftwareModelProjection"]
    PR --> S["SQLite projection"]
    P --> Q["IProjectQuery: selected state"]
    Q --> D["Decompiler / providers"]
    D --> ART["Generated source / High P-Code cache"]
    ART --> R["RPC"]
    R --> F["VS Code frontend"]
~~~

This is a useful base: event replay is separated from consumers, domain values are typed, and the RPC graph already carries operation/value/use and source-mapping details. It is not yet a hypothesis architecture:

- [FunctionSnapshot](core/domain/function.cppm) is one immutable snapshot payload containing body, blocks, signature, variables, name, source, and lifecycle status.
- [IProjectQuery](core/contracts/project_query.cppm) exposes a single optional function by exact entry and a single containing function. [SoftwareModelQuery](runtime/projections/software_model/query.cppm) implements this over an address-keyed map and copies all snapshots for functions().
- [SoftwareModelProjection](runtime/projections/software_model_projection.cppm) replaces the current function at an entry when it applies function state.
- [AnalyzerContext](services/analyzers/shared/src/analyzer_context.cppm) stores legacy functions by entry. Its create path declines a second current function at an entry and body carving removes or trims overlaps.
- SQLite’s functions table is keyed by entity id, but the in-memory query still collapses same-entry candidates. Persistence schema has no dedicated address-to-all-candidates index.
- [ProjectSession::decompile](runtime/project/project_session.cppm) resolves the requested FunctionKey by entry through function_at before submitting work. [QueryFunctionProvider](services/decompiler/decompiler_service.cppm) discovers direct callees through the same singular API and skips indirect dispatch.
- [GeneratedSourceRepository](runtime/rpc/service/source/generated_source_repository.cppm) builds generated-source names from entry address. Candidate-aware source needs candidate/version-aware artifact addressing to avoid collision.
- Existing event payloads communicate state revisions. [FunctionStateChanged](core/events/function_events.cppm) carries a function snapshot. Its idempotency key is a coarse content fingerprint for an event, not a complete epistemic identity for every function interpretation.
- [EventEnvelope](core/events/event.cppm) includes global sequence, aggregate identity, correlation, and at most one causation identity. It has no branch head, branch scope, or multi-parent merge event.
- [DataTypeDescriptor](core/domain/data_type.cppm) represents one current layout per stable ID; layout validation rejects overlapping fields. [TypeStateChanged](core/events/type_events.cppm) sends a complete descriptor snapshot. The source model provides one canonical name-to-ID lookup.
- Current native analysis and old analyzers coexist. [ProjectSession::open](runtime/project/project_session.cppm) registers EntryMaterializationAnalyzer then rebuilds; [AnalysisCoordinator](runtime/project/analysis/analysis_coordinator.cppm) also invokes the legacy adapter. The adapter reconstructs/runs a legacy analysis context and promotes one resulting map to current-state mutations. This is not a single hypothesis-producing pipeline.
- [AnalysisScheduler](runtime/analysis/analysis_scheduler.cppm) selects analyzers from event triggers and prerequisites and collects mutation commands. An analyzer output is not visible as a staged candidate to downstream analyzers in the same run until committed and queried again.
- [AppendOnlyLog](runtime/event_store/append_only_log.cppm) keeps recovered records in memory and reads project records by scanning. [ProjectionCoordinator](runtime/projections/projection_coordinator.cppm) rebuilds from the start of the log, and its current batch application copies whole software-model maps to provide rollback. These choices need attention at million-item scale.
- [SqliteProjectionStore](runtime/storage/sqlite_projection_store.cppm) records event payloads plus materialized rows and starts/commits a transaction for each persisted event. It can become the durable materialization substrate, but its current write granularity/rebuild contract is not sized for large analysis batches.
- [Decompilation](core/domain/decompilation.cppm) keeps rich, result-scoped p-code operation and varnode provenance; [highPcode/get](runtime/rpc/service/functions.cppm) builds/returns a graph from cached generated decompilation artifacts. Current RPC operation IDs and Varnode IDs are local to the artifact, not a stable global hypothesis address.
- The VS Code viewer receives the full graph payload, does local layout/search/highlight, and source selection maps to graph operations/values. Candidate identity and paging need to be added to backend contracts and frontend selection state.

### 2.2 Destination and publication boundaries

~~~mermaid
flowchart TD
    EV["Committed immutable history"] --> HP["Hypothesis projection"]
    HP --> AN["Analyzers on pinned inputs"]
    AN --> PR["Typed proposals"]
    PR --> COM["Validate / commit"]
    COM --> EV
    HP --> RES["Resolver"]
    RES --> RH["Resolution hypotheses / materialization"]
    RH --> PP["Selected program snapshot"]
    PP --> CQ["Compatibility APIs, decompiler and source"]
    HP --> HQ["Candidate / provenance APIs"]
    EV --> SQL["Rebuildable SQLite and hot indexes"]
~~~

Durable hypotheses enter the projection only through committed events. Reducers/replay do not run analyzers, append events or secretly “repair” history. Pure versioned materializers can provide derived hypotheses in an overlay bound to an exact input snapshot. Persist/promote them before a durable user action references them. This is a storage distinction within the common hypothesis model.

### 2.3 Snapshot consistency

A SnapshotRef identifies branch/history head, candidate projection version, resource set, materialization/rule-set versions and resolver policy/version. The selected snapshot identifies its ResolutionHypothesis. A SnapshotLease additionally owns a pinned read view.

Persist causal input identities/fingerprints, not process-local epoch counters. Epoch counters validate local handles; durable snapshot content keys survive restart. Paginated reads and cross-function navigation carry the same SnapshotRef or return an explicit snapshot-expired result. Candidate validity and selected output are published together. Fingerprints exclude unrelated partitions and a resolution's own output, so caching/materialization cannot perpetually change its inputs.

## 3. Unified hypothesis model, ownership and support

### 3.1 One epistemic model, several record roles

Hypothesis is an immutable typed proposition with stable identity and scope. FunctionHypothesis, ParameterHypothesis, SameTypeHypothesis and StructHypothesis use the same identity, assessment, provenance and lifecycle machinery. Their different payload stores are a physical optimization.

A hypothesis payload states one interpretation. Changing any meaning-bearing attribute creates another hypothesis. A ParameterHypothesis may bundle owner, logical position, storage, name and type with one assessment; if these attributes need independent alternatives, add parameter/name/type hypotheses at the required granularity. Do not silently mutate a parameter property or introduce a mandatory RDF has_param entity. The parameter proposition includes its ownership assertion.

Keep these compact record roles:

1. **Hypothesis/claim:** the proposition, its subject/owner, immutable typed payload, applicability scope and required references.
2. **Derivation/support:** an immutable independently sufficient recipe for that proposition, with ordered/named parent hypotheses, evidence references, rule/build identity, assumptions and scope. Equal propositions can have different supports.
3. **Assessment:** an immutable scored/supporting/contradicting opinion on a hypothesis, with author/rule, calibration and correlation provenance. New opinions are new records.
4. **Preference:** a durable user/policy instruction to prefer, pin or exclude a candidate for a subject and scope. It changes resolution; it is not a proof of validity.

Uncertain assessments/preferences may be represented by common hypothesis kinds when they are independently explainable/referenced. Deterministic support rows, addresses, pool offsets and event activation tags need no independent top-level hypothesis. This boundary preserves the common knowledge model without creating an object for every byte or edge.

### 3.2 Distinguish five kinds of connection

| Connection | Meaning | Lifecycle consequence |
|---|---|---|
| Ownership | A parameter belongs to an exact function candidate; a local graph belongs to its function. Membership is part of the child interpretation. | A required exact owner must be applicable for the child to be applicable. Ownership is acyclic. |
| Required reference | A NodeRef names a node of an exact DFG artifact, or a prototype names its parameter hypotheses. | A missing/invalid required target prevents use of this interpretation. Another unrelated support cannot substitute a different graph/owner. |
| Derivation dependency | All premises in one recipe justify its output. Other recipes may justify the same output. | Invalidate the recipe if a premise loses applicability; the output survives if another sufficient recipe remains. |
| Semantic relation | SameType, containment or a call-target interpretation. The relation itself can be uncertain. | Relations have their own supports. Symmetric/cyclic type relationships do not imply cyclic proof. |
| Local IR edge | Def-use, phi input, CFG successor or memory effect inside an immutable graph. | Local graph data is version scoped and does not participate as millions of global hypothesis objects. |

APIs expose owned children separately from provenance parents/dependents. A relation endpoint is not automatically a causal premise. An uncertain relation must explicitly list the hypotheses/observations supporting it.

For type reconstruction, a field refers to a stable recovery/type subject, not to the exact aggregate hypothesis that will later be derived from that field. The aggregate refers to field hypotheses and SameType proofs. This avoids a hash/proof cycle: struct → field → same struct. Recursive type references use subject anchors; they do not recursively hash full layouts.

### 3.3 Support validity: AND inside, OR across recipes

For snapshot S and query scope Q:

~~~text
eligible(H,S,Q) =
    visible assertion exists for H at S
    AND every mandatory reference of H is applicable in Q
    AND at least one live, sufficient support D justifies H in Q

valid(D,S,Q) =
    visible activation of D has not been withdrawn
    AND all premise hypotheses of D are eligible in the required scope
    AND input partition/assumption dependencies remain valid
    AND D justifies H's declared applicability scope
~~~

An empty-parent root support is valid when its recorded user/source/discovery assertion and required resource are visible. Merely allocating a hypothesis row is not proof. Different support sets are alternatives: (A AND B) OR C. Do not flatten them into A AND B AND C.

Every persisted support has a stable DerivationId. Canonical support identity includes output ID, premise roles/IDs, evidence identity, rule/build/configuration, applicability scope and semantic input fingerprint; analyzer-run UUIDs and wall clock are excluded. A root user action has a stable command/action identity. Repeated execution does not count as fresh independent evidence.

A support established only under type==1 cannot justify an unconditional hypothesis. Scope is meaning-bearing: identical field interpretations under C1 and C2 are distinct scoped hypotheses unless a rule proves a new C1 OR C2 or unconditional hypothesis. Equal hypotheses with the same scope may share supports. Scope weakening is an explicit derivation, not an accidental effect of deduplication.

~~~mermaid
flowchart TD
    A["Premise A"] --> D1["Recipe: A and B"]
    B["Premise B"] --> D1
    C["Premise C"] --> D2["Independent recipe: C"]
    D1 --> H["One immutable hypothesis"]
    D2 --> H
    O["Required owner / graph"] --> V["Applicability check"]
    H --> V
    V --> R["Resolution"]
~~~

Proof derivations reference existing inputs or a validated acyclic staged batch. Commit checks the existing recipe graph plus new premise edges: an earlier publication timestamp alone cannot prevent adding H1-from-H2 when H2 already depends on H1. Reject a circular proof insertion or replace it with an externally grounded finite summary. Semantic/IR graphs may contain cycles. Iterative analysis uses finite fixed-point summaries with external seed proofs, not circular H1 supports H2 supports H1. A cycle with no live external seed supplies no support.

### 3.4 Assessment, selection and state

An immutable hypothesis does not carry one mutable confidence, branch ID or selected flag. Root/derivation assessments are immutable; a versioned scoring policy computes a snapshot-specific summary. Use an explicit unknown/unscored value. Without calibration, a score is a ranking signal. Correlated observations share group IDs; observing one loop access repeatedly is not independent evidence.

Separate state axes: historical existence; branch-visible assertion/supports; applicability/supported versus stale/orphaned; contested; selected/excluded in a resolution; hot/cold residency. These are not mutually exclusive statuses. A supported hypothesis may be contested and unselected; a selected payload can be cold. A user seed remains preserved as intent when its graph disappears, but its current target is orphaned and its propagated results are inapplicable.

Selecting F2 does not withdraw F1. Updating an analyzer version does not invalidate a perfectly usable old interpretation by itself; producer replacement policy can retire that producer's prior assertions for a scope. Explicit withdrawal and changed inputs have their own lifecycle consequences.

## 4. Identity, subjects, scopes and deduplication

### 4.1 Separate the question from an immutable answer

Use these distinct identities:

| Identity | Role | Stability boundary |
|---|---|---|
| ResourceInterpretationId | Exact bytes, mapping/address spaces, architecture/loader interpretation | A byte/mapping/decoder assumption change creates a new interpretation. |
| SubjectRef | Stable anchor naming the question being interpreted | No current name, score, component ID or selected layout is included. It is an addressing key, not an authoritative recovered entity. |
| HypothesisId | One immutable answer and its required ownership/scope | Equal canonical payloads in the same namespace deduplicate. A different answer receives a new ID. |
| DerivationId | One sufficient recipe/evidence set | Independent evidence has a distinct ID; a repeated run on equal inputs does not. |
| EventId / assertion tag | One causal operation/activation in history | Distinguishes idempotent retry from a new explicit activation/withdrawal. |
| Dense handle | Internal slot, generation and store epoch | Valid only under the owning pinned store view; never serialized externally. |

Examples: function subject = resource interpretation + space + entry; parameter subject = exact function candidate + stable ABI/origin anchor; recovery type subject = a nominated root value/endpoint or an explicit user type subject; field subject = recovery type subject + stable member/location anchor. A renamed member keeps its subject. Two uncertain layouts remain distinct hypotheses about that subject.

There is no globally canonical type because a type subject exists. SameType hypotheses relate different stable subjects; a component ID is an epoch-local index label. Merging or splitting a component must not rewrite existing HypothesisIds. A recovery subject can be deterministically nominated from a retained origin, but that naming anchor is not automatically a mandatory live DFG reference. Current applicability comes from the proposition and its sufficient recipes. An assertion about an actual exact graph node does require that graph; an abstract type subject can have independent manual/other-source support. Aggregation names a fixed nominated root and records joining relation proofs in its support recipes.

### 4.2 Canonical keys and boundary IDs

Before emitting durable events, freeze key schema version, canonical byte encoding and digest algorithm. Recommended key schema v1 uses SHA-256 over versioned canonical bytes, truncated to 128 bits for HypothesisId, with full canonical equality verification and fail-closed collision handling. Full payload/artifact digests remain 256-bit. A change to ID width/algorithm is a versioned migration, not a late container optimization.

Canonical encoding specifies kind/field tags, address-space namespace, byte order, integer widths, null versus unknown, text byte/normalization policy, ordered operands and deterministic ordering only for genuinely unordered sets. Do not sort phi inputs or ABI storage pieces as though they were a set. Never include process-local slots or intern-pool IDs.

Examples of hypothesis keys:

- Function: resource interpretation + function subject + entry/body/decode interpretation and required inputs. Body changes create alternatives; name/score changes do not change the function body candidate.
- CFG: exact function hypothesis + decode assumptions + canonical topology/operand mapping fingerprint + schema.
- DFG: exact function/CFG inputs + decompiler build/configuration and selected prototype/type assumptions actually used + canonical graph payload digest + schema.
- Parameter: exact owner function + parameter subject + interpreted position/storage/type and any bundled attributes + scope.
- Field: stable recovery subject + normalized member location/bit range + candidate type/width and any bundled attributes + scope. The mutable component representative is excluded. Access sites normally belong to supports.
- SameType: canonical unordered pair of exact type subjects/occurrences + equality kind, qualifiers/type level and applicability scope.
- Tag/name: exact target subject or graph NodeRef + meaning-bearing value + scope. Different user actions supporting the same assertion are different supports, not duplicated semantic claims.
- Aggregate: nominated subject + membership/field hypotheses + layout/kind + scope. Recursive field types refer to subjects, not recursively expanded aggregate payloads.
- Resolution: requested subject/component/domain + exact selected IDs and sufficient recipe choices/holes/conflicts + policy + dependency read-set fingerprint. Exclude its own output and unrelated project changes.

Canonical bytes/payloads are immutable. Adding provenance updates the support projection, not the semantic key. Premises are included in the hypothesis key only when they fix meaning/identity (an owning graph, for example); discovery routes otherwise belong in DerivationId.

### 4.3 Graph and pool references

NodeRef = exact DFG HypothesisId + graph-local NodeId. Dense local indices are valid durable node identifiers within that exact immutable payload. Stable construction/export should preserve the same payload digest on equal inputs; if regeneration differs, publish a new DFG and NodeRefs. Do not pretend instruction address alone identifies a high-level operation. Remapping is an explicit checked correspondence with ambiguous/unmapped outcomes.

BlockRef and PhiInputRef likewise name the owning graph/version. A ConditionRef or ContextRef crossing RPC/events names a stable canonical content key and schema/pool domain. A 32-bit ConditionExprId is only an in-memory pool slot and cannot be reused as an external reference.

Resource identity separates exact file bytes from mapped image/address-space interpretation. ProjectId is a container identity. Rebase/relocation/import mappings are explicit hypotheses/translation records; they do not silently rewrite old addresses or identities.

## 5. Physical storage and honest scale estimates

### 5.1 Central registry and typed repositories

Use one common registry for identity, required-reference validation, support activation, provenance traversal and snapshot publication. Typed repositories own compact payload columns and kind-specific indexes:

~~~text
HypothesisStore
  immutable IDs, subject/owner references, kind and payload slots
  mandatory-reference index
  support headers, premise pools and reverse premise-to-support index
  immutable canonical keys/payload references

SnapshotState
  branch visibility, active support counts and applicability
  assessment summaries and resolution/materialization versions

Typed repositories
  Function / CFG / DFG / CallTarget / Parameter / Prototype
  SameType / StructField / TypeAggregate / Tag / Name
  Assessment / Preference / Resolution
~~~

Do not place a branch-scope flag on the deduplicated hypothesis row: the same hypothesis may exist on several branches with different live supports. Branch state is a sparse snapshot overlay. Immutable metadata and materialized state must not alias the same mutable header.

No heap-polymorphic object, shared pointer, per-node mutex or tiny hash map per hypothesis. Use SoA/compact headers, page/slab payloads, string/condition interning, graph-local node IDs and typed payload handles. Pool/index choices are implementation details behind the query contracts.

~~~mermaid
flowchart TD
    E["Events and retained payloads"] --> REG["Common immutable registry"]
    REG --> TYPES["Typed payload pages"]
    REG --> SUP["Support and reverse dependency pages"]
    REG --> STATE["Branch snapshot state"]
    SUP --> STATE
    STATE --> VIEW["Pinned query view"]
    TYPES --> VIEW
    REG --> SQL["Rebuildable SQLite indexes"]
~~~

### 5.2 Registry memory model

State cardinalities explicitly: H hypotheses, D support recipes, P premise references, R mandatory-reference edges, B active branches, and independently loaded IR nodes/edges. P is not the number of hypotheses, and D is not always H.

Illustrative decimal MB for H=1M, D=1.5M, P=4M and R≈0.5M required-reference edges; role columns, mandatory references and secondary indexes are in the explicit allowance:

| Component | Assumption | RAM |
|---|---|---:|
| Hypothesis stable IDs | 16 bytes × H | 16 MB |
| Immutable compact columns | 16 bytes × H, excluding IDs | 16 MB |
| Snapshot support/applicability state | 8 bytes × H + 4 bytes × D | 14 MB |
| Support headers | 32 bytes × D, including stable support ID; cold provenance referenced | 48 MB |
| Support → premise CSR | 4-byte premise slots × P + offsets × (D+1) | 22 MB |
| Premise → dependent support CSR | 4-byte support slots × P + offsets × (H+1) | 20 MB |
| Hypothesis → support CSR | 4-byte support slots × D + offsets × (H+1) | 10 MB |
| Hypothesis ID lookup table | Complete key/slot/control storage and load-factor slack | 28–40 MB |
| Premise roles, required-reference indexes and primary secondary indexes | R≈0.5M; explicit measured allowance | 24–40 MB |
| Estimated hot subtotal | One active branch/view, before spare pages and allocator overhead | 198–226 MB |

These are target layouts, not measured C++ sizeof values or guaranteed ceilings. A 16-byte key plus slot and hash-table occupancy cannot honestly be costed as an 8-byte map entry unless a different collision-verified lookup design is demonstrated. A hot DerivationId map, extra pinned snapshots, branch overlays and cold-provenance caches add cost. The proposed 250 MB gate is tight and includes measured allocator/capacity slack; failing it requires reducing hot residency or revising the target with evidence.

For N=1M DFG operation/value nodes and E=2M semantic edges, budget approximately 24 MB node columns, 24–32 MB shared edge descriptors (kind, operand ordinal, optional phi predecessor), 24 MB bidirectional edge-ID CSR, and 8–24 MB sparse provenance/auxiliary tables: approximately 80–104 MB before text, constants, memory-effect overlays or spare capacity. Preserve edge metadata once and store edge IDs in both traversal directions. Bit ranges, wide constants and rare metadata belong in side tables.

Always report total process RSS/working set in addition to this registry subtotal. Event-log pages, retained payload disk space, loaded graphs, intern pools, SQLite caches and source maps are real costs. Ten million hypotheses require partial residency/checkpoint indexes; extrapolating the hot representation does not promise low RAM.

### 5.3 Append and compaction

Use immutable CSR bases plus paged append-only deltas for new supports/references. Compact touched partitions at checkpoints or a measured threshold. Do not rebuild/copy every registry array on every event. Reverse adjacency maps a premise to support recipes, and another compact index maps a mandatory owner/reference to its dependent hypotheses.

When a premise disappears, invalidate the affected recipe; the output is stale only after it loses all sufficient recipes or a mandatory reference. Process new support, retraction, reactivation and score changes as deltas. Long cascades run in a private staging epoch with progress/cancellation. A query budget may return partial results; a lifecycle update must not publish a half-invalidated current snapshot.

### 5.4 Read views and locking

Retain the existing single-writer project commit lane. Analyzer workers read pinned immutable views and return proposals. Commit checks their relevant read-set fingerprint, parents, resource and producer scope; unrelated project commits do not force a rerun.

A SnapshotLease owns the view and any loaded artifact pages. Borrowed spans are reachable only through that view/lease. A serializable SnapshotRef identifies the content versions but is not itself an owning pin. RPC returns copied bounded pages with snapshot-specific cursors.

Slot generation plus store epoch detects reuse. Never reuse pages/slots under a live lease; compaction publishes a new store epoch and old readers retain their original mapping. Apply backpressure or cap lease duration for clients that would retain unbounded old pages. External IDs survive this process.

## 6. Lifetime, withdrawal, invalidation and retention

### 6.1 Define the operation before cascading

| Operation | Candidate knowledge | Dependent knowledge |
|---|---|---|
| Select F2 instead of F1 | F1 remains supported and queryable | F1's exact DFGs remain usable; selected-dependent caches/resolutions are updated. |
| Publish a new body/tool-version alternative | Old immutable hypothesis remains | No implicit cascade. Explicit producer replacement may retire old supports. |
| Withdraw one support assertion | Other independent supports can keep H applicable | Only recipes consuming lost applicability/read-set validity are invalidated. |
| Withdraw the last valid support or required owner | H becomes stale/orphaned in this branch/scope | Re-evaluate required-reference and recipe closure, then resolution. |
| Exclude a candidate by user preference | Knowledge is retained; candidate is prohibited/preferred under that policy | Selected view changes; evidence validity does not. |
| Unload an artifact page | Semantics unchanged | Readers reload the retained exact payload. |
| Delete a reconstructible cache copy | Semantics unchanged | Rebuild only when exact inputs/version are available. |

Analyzer replacement is scoped to its producer, target and successful publication set (§14). It cannot retract user support or another producer's discovery. A hard pin cannot resurrect missing required inputs.

### 6.2 Exact-owner and alternative-support example

DFG D has an immutable required owner F1 and CFG G1. Two independent graph-export derivations cannot make D applicable when F1 is no longer applicable: mandatory identity references are checked first. If F1 retains another independent discovery support, D may remain applicable. Field H can survive D's loss when another valid DFG independently supports the same field subject/interpretation/scope.

An exact aggregate S referencing field H1/H2 and relation R becomes stale when one required constituent is unsupported. A new aggregate of the remaining fields receives another ID. An identical complete layout may survive via an alternate sufficient recipe. A hypothesis claiming an incomplete layout can remain an alternative when another field is discovered; a hypothesis claiming completeness depends on the recorded enumeration read set.

~~~mermaid
flowchart TD
    F["F1 loses last live support"] --> D["D / G: required owner unavailable"]
    D --> SD["Invalidate recipes using D"]
    SD --> Q{"Field has another sufficient recipe?"}
    Q -->|yes| KEEP["Field remains applicable"]
    Q -->|no| STALE["Field becomes stale"]
    STALE --> A["Re-evaluate exact aggregates and resolutions"]
    A --> PUB["Publish one consistent new snapshot"]
    F --> HIST["Retain historical IDs, events and payloads"]
~~~

### 6.3 Logical versus physical removal

History retains assertion/withdrawal operations and immutable payload closure. SQLite rows, dense slot maps, component indexes, source render caches and loaded artifact pages are materializations. Normal GC may drop those copies once leases expire. A durable DFG payload referenced by retained history is not ordinary garbage simply because it is unselected/stale.

Physical removal of a retained authoritative payload requires a separate retention/history-pruning operation with a root set spanning all retained branch heads, events, checkpoints, user annotations and external references. MVP retains such payloads and evicts only hot/rebuildable copies. Reopening an older snapshot must not silently run a new decompiler and call the result the old graph.

Retractions and reactivations are immutable branch-visible operations on observed assertion tags (§19). Restoring a support creates a new activation; retransmitting the same withdrawn event does not restore it. On reactivation, propagate applicability forward and schedule affected component/resolution rebuilds.

### 6.4 Atomic publication

Compute lifecycle closure in staging, then publish one consistent epoch. If the budget is exhausted or the worker is cancelled, readers retain the last consistent snapshot with an explicit catching-up state. They cannot combine the newly retracted parent with still-current descendants. Rebuilds and historical reads use the same deterministic semantics.

## 7. Logical layers, not ontology tiers

Do not add L0Fact/L1Fact/L2Fact classes. Record source/provenance, derivation, storage cost, recomputation policy, and cache policy through common metadata and typed payload policy.

- Static observations such as bytes, decoded instructions, and instruction-to-address provenance are reliable evidence and can be persisted as source artifacts. They remain scoped by resource, loader, and decoder version.
- CFG/DFG interpretations are expensive versioned graph claims derived from instruction/function evidence.
- Memory access and call endpoint summaries may be compact claims/materializations; recompute only affected graph version.
- StructField, SameType, Tag, Prototype and Struct claims remain semantic alternatives.
- A ResolutionHypothesis records an uncertain coherent choice. Its selected snapshot and indexes are deterministic epoch-scoped views, not another ontology tier.
- Rendered C, simplified High P-Code, source maps and visualization layout are cache artifacts keyed by selected hypothesis IDs and versions.

A stable observation is not absolute truth: damaged bytes, overlapping image mappings, relocation, instruction mode, or architecture decoding can change its interpretation.

## 8. Function discovery and candidate migration

### 8.1 Candidate-aware function claim

Function discovery asserts immutable function body candidates on a stable entry subject. Reuse entry/resource, body ranges, instruction provenance and decode/ownership assumptions from FunctionSnapshot. CFG/DFG/prototype/name/no-return interpretations are separate child/related hypotheses when independently uncertain; do not put a future CFG or derived prototype ID into the owning function key and create a dependency cycle. Analyzer version and discovery evidence normally belong to support records. A name edit does not copy or replace the full function body.

A candidate identity includes the entry but is not the entry. Use an address-to-many-function-claim index and an interval index for bodies. The interval query returns a ranked candidate set, not a single owner. Overlap is allowed in candidate projection; coherence rules constrain which subset may be selected.

### 8.2 Current assumptions to remove incrementally

| Current surface | Existing constraint | Migration |
|---|---|---|
| [AnalyzerContext](services/analyzers/shared/src/analyzer_context.cppm) | Functions are held in an address-keyed map; create rejects an existing entry and body carving trims overlaps. | Preserve legacy context in phase 0; add a candidate output adapter that captures rejected starts/overlap alternatives before legacy selected-map normalization. Do not claim candidates recovered after destructive carving. |
| [SoftwareModelProjection](runtime/projections/software_model_projection.cppm) and [query](runtime/projections/software_model/query.cppm) | One current function by address, singular containing lookup. | Add HypothesisProjection first; resolver populates a separate selected map for compatibility. Later add candidate APIs. |
| [SQLite](runtime/storage/sqlite_projection_store.cppm) | Current row keyed by entity; no candidate index tables. | Add typed claim/payload/support tables and indices; do not repurpose canonical functions table as all candidates until reader compatibility is defined. |
| [IProjectQuery](core/contracts/project_query.cppm) | Singular function_at and function_containing contract. | Retain those methods with documented selected-view semantics; add candidate enumeration on a new candidate-aware interface rather than silently changing return types. |
| [ProjectSession::decompile](runtime/project/project_session.cppm) | Maps FunctionKey.entry to current function. | Add decompile-by-HypothesisId. Legacy address requests use the selected subject; explicit entity/candidate requests validate the migration mapping and fail if stale, rather than quietly substituting by entry. Return candidate/snapshot identity. |
| [QueryFunctionProvider](services/decompiler/decompiler_service.cppm) | Direct child lookup only; indirect calls skipped; callees deduplicated by entry. | Candidate queries expose bounded alternatives. Native decompilation receives the selected exact callee interpretation or conservative unresolved/common metadata from the same snapshot; it must not blend incompatible signatures as one known callee. Keep SCC summaries bounded. |
| [backend_service.cppm](runtime/rpc/backend_service.cppm) | Address/entity lookups and caches keyed by current entity/revision; called_functions uses direct flow targets. | Resolve by selected FunctionHypothesisId; key caches by candidate ID + graph/decompile version + policy snapshot. |
| [GeneratedSourceRepository](runtime/rpc/service/source/generated_source_repository.cppm) | Generated-source name uses entry. | Keep friendly selected path, but candidate source artifacts need stable candidate suffix/version and must not overwrite one another. |
| [RPC/frontend](runtime/rpc/API.md) and [HighPcodeViewer](../re-vscode/webview/src/components/HighPcodeViewer.tsx) | Graph request identifies function; response is whole graph with artifact-local IDs. | Add candidate list/selection and graph cursor/version contracts; include function hypothesis ID and graph ID on nodes/links. |
| Tests | Existing APIs assert selected snapshots and graph payload, not simultaneous same-entry candidates. | Introduce coexistence/replay tests before changing compatibility semantics. |

### 8.3 Legacy analyzer loss point

The legacy context can only export its final map and deterministic legacy function ID from an entry. Candidate preservation must occur before legacy candidate carving, or the next function discovery phase must bypass the one-function map for candidate assertions. A wrapper after the fact cannot reconstruct candidates that the map already discarded. This is a phase risk and argues for an explicit candidate discovery API at the analyzer-context boundary, not just a SQLite schema change.

## 9. Native CFG and DFG hypotheses

### 9.1 Current graph-producing evidence

ReCode already has useful pieces, but no durable whole-function DFG hypothesis:

- [Instruction](core/domain/instruction.cppm) preserves decoded instruction data, flow information, and P-Code sequences. [BasicBlock](core/domain/basic_block.cppm) and build_basic_blocks provide intra-function blocks and successors.
- [Decompilation](core/domain/decompilation.cppm) records P-Code operations, input/output Varnode indices, address, opcode and links to Clang markup. The code comments explicitly scope operation sequence values to one decompilation result.
- [DecompilerService](services/decompiler/decompiler_service.cppm) supplies P-Code from the queried function or a Sleigh fallback, then maps decompiler results to provenance. Provider discovery uses the selected current function and currently only direct call targets.
- [GeneratedFunctionArtifactBuilder](runtime/rpc/service/source/function_artifact_builder.cppm) builds operation/value/use data for the RPC artifact. The highPcode/get RPC serves the currently generated full or simplified graph, and [API.md](runtime/rpc/API.md) describes provenance and copy-chain simplification. This graph is a read-time artifact owned by the function artifact cache, not a durable candidate graph.
- Existing backend RPC integration tests cover High P-Code graph contracts in [backend_service_integration_tests.cppm](runtime/rpc/tests/backend_service_integration_tests.cppm); the simplifier has focused synthetic graph tests in [high_pcode_simplifier.cppm](runtime/rpc/high_pcode_simplifier.cppm) and RPC test sources.

The first native DFG can reuse this structured representation, but it needs a stable graph schema, typed operation/value records, def-use indexes, and an explicit parent FunctionHypothesisId/CFG identity.

### 9.2 Exact graph ownership and export contract

Create an immutable FunctionDataFlowGraphHypothesis owned by an exact function candidate and exact input interpretations. Reuse structured decompiler output, but export semantics at the decompiler boundary before an RPC rendering/simplification can discard them.

Use compact graph-local operation/value NodeIds. NodeRef adds the owning DFG ID. Nodes retain kind/opcode, width, address space, exact constants, input/output roles, source instruction provenance and graph block membership. Synthetic/optimized operations may have multiple or unknown source locations; do not invent a unique machine instruction or block.

Export the **matching control-flow topology used by High P-Code**, including each MULTIEQUAL input's exact incoming edge. A decoded machine CFG and the transformed decompiler CFG are not interchangeable. A CFG hypothesis can carry representation=decoded or high; the high CFG and DFG are emitted as a validated bundle from one export, with a shared export provenance fingerprint. High CFG depends on function/decoded inputs and assumptions, not on the new DFG. DFG depends on that high CFG. Keep explicit many-to-many/unknown mapping back to decoded blocks and instructions.

Operation/value edges reference one shared descriptor:

~~~text
EdgeRecord
  source local NodeId, target local NodeId
  kind: input-use | output-def | phi-input | effect-dependency
  operand ordinal (required, not display order)
  optional incoming HighCFG EdgeRef for phi
  optional bit range / effect metadata reference

Node arrays
  kind/opcode, width/storage/constant reference, flags
  source provenance reference, graph block membership

Adjacency
  incoming offsets + edge IDs
  outgoing offsets + edge IDs
~~~

A value has at most one defining operation in this SSA interpretation; entry/constant/unknown values explicitly have none. Multiple uses are legal. Edge IDs preserve repeated operands. Both traversal directions point to the same edge metadata rather than duplicating it.

Payload headers include schema, full content digest, exact function/CFG inputs, decompiler/Sleigh/compiler-spec build/configuration and all seed prototype/type assumptions actually supplied. Missing predecessor/effect/source information has an explicit unknown state.

~~~mermaid
flowchart TD
    F["Function hypothesis"] --> G["Decoded CFG interpretation"]
    G --> EX["Decompiler export and assumptions"]
    EX --> HG["Matching High CFG hypothesis"]
    EX --> D["Native DFG hypothesis"]
    HG --> D
    D --> O["Memory / call observations"]
    O --> FL["Field hypotheses"]
    FL --> AG["Aggregate hypotheses"]
~~~

### 9.3 Original semantics and normalized vocabulary

Preserve exact opcodes, operand roles, widths, signed/unsigned interpretations, constants, input/output links and provenance. Add a stable normalized classification for analyzers. COPY, CAST, SUBPIECE, PIECE, extensions, floating-point conversions, INDIRECT, PTRADD/PTRSUB, CALLOTHER and control operations are not interchangeable merely because a display can simplify them.

The official [P-Code reference](https://ghidra.re/ghidra_docs/languages/html/pcoderef.html) describes raw versus analysis-generated operations and warns that CALL/CALLIND/RETURN operands may change during analysis. The [additional operations reference](https://ghidra.re/ghidra_docs/languages/html/additionalpcode.html) defines MULTIEQUAL's incoming-path choice, INDIRECT's possible side effects, and pointer/type-oriented operations. Preserve those distinctions; unsupported semantics become opaque operations with original operands and conservative effects.

Simplified High P-Code is a query/rendering transform. Keep a mapping to the original graph; semantic analyzers consume the exact exported graph. A decompiler's recovered type/prototype is evidence conditional on its seed assumptions, not independent proof of those same assumptions.

Partial implementation: [`core/domain/pcode_opcode.cppm`](../../core/domain/pcode_opcode.cppm) maps every declared portable opcode to analyzer-facing families under schema `pcode-semantics.v1`, preserves signed/unsigned/floating comparison domains, and distinguishes direct effects from unknown barriers. The persisted graph retains its exact original opcode; `hypothesis/graph/page` derives and exposes versioned normalized semantics without changing graph identity. Candidate DFGs retain exact provider Low-Pcode operations and address-keyed prototype-provider results captured during native export, including explicit misses, ordered scalar/split parameter and return storage, calling convention, per-parameter indirect-storage, no-return, inline and variadic flags, and native fixup fields. These assumptions participate in the export fingerprint and are available through bounded `rawLowPcode` and `prototypeAssumptions` pages. The decompiler service materializes exact instruction snapshots and prototype results supplied to native Translate/provider boundaries; variadic, inline, and indirect-storage signature flags now reach the native prototype model, including custom-storage paths. [`core/domain/abi_register_evidence.cppm`](../../core/domain/abi_register_evidence.cppm) now uses exact candidate-body instruction membership, decoded CFG successors, and architecture-declared byte-addressable register spaces to retain ordered raw input occurrences whose bytes may still come from function entry. Partial writes split ranges, known CFG paths join as may-evidence, unresolved indirect branches widen and mark affected observations, and calls/opaque effects or provider instructions without semantics stop the flow. The DFG fingerprint, `abiRegisterInputs` page, RPC, and frontend validator retain these rows. A separate `abiCallBoundaries` page snapshots entry-backed register ranges immediately before raw calls clear them, preserving the call operation and may-path precision without claiming an argument ordinal or caller/callee value binding. This remains storage provenance, not a parameter/call-argument conclusion; capped or incomplete analyses produce no partial candidates. Types supplied to the provider remain native spellings, and project-backed `FunctionSignature` still cannot supply hidden-return storage or call-fixup identities, though lower-level providers and graph payloads can carry them; `FunctionParameter.indirect` maps to Ghidra `ParameterPieces::indirectstorage`. ABI convention mapping, stack/return/hidden-return endpoints, raw/High role links, legal-width execution, and analyzer transfer rules remain pending.

### 9.4 ABI evidence must precede prototype-dependent loss

High P-Code may reflect a provisional prototype and eliminate or reinterpret machine register uses. The current integration preserves provider Low-Pcode instructions, exact storage operands, call operations, and the prototype results actually returned during native queries. `abiRegisterInputs` derives a bounded storage-only may-origin view from the preserved raw stream and candidate CFG before consulting any prototype field; the project publisher supplements incomplete PE space metadata only when the active Sleigh translator resolves an exact observed Low-Pcode storage range to a named processor register; arbitrary offsets are not promoted. A real PE RPC case verifies the resulting typed register-space list while preserving storage-only semantics. The raw-evidence payload remains unchanged when only the provider prototype assumption changes. It does not yet identify parameter positions, bind caller and callee endpoints, or interpret calls under a convention. The new pre-clobber call snapshots preserve storage that would otherwise be discarded, while remaining may-evidence only. Next, map these raw observations to convention-specific entry/call/return storage without letting a prototype's own assumed parameter set suppress independent machine evidence, then join endpoint bindings to High P-Code by checked provenance. An optimized result that lacks a register argument must report unresolved evidence, not prove there is no argument.

The current raw-register solver caps candidate instructions/CFG blocks/register ranges at 100,000, CFG edges at 2,000,000, transfer visits at 4,000,000, aggregate range-merge elements at 1,000,000, and interval-scan comparisons at 16,000,000. If any cap is reached, it returns explicit budget uncertainty with no partial observations.

Implementation update (2026-10-05): the real project publisher now resolves a complete Microsoft x64 register profile only for explicitly identified little-endian Windows x86-64 projects, using the loaded Sleigh register table for every GP, SIMD, and return alias. The PE adapter selects canonical Sleigh language IDs from the COFF machine enum; its human-readable `AMD64 / x86-64` display label is not treated as an architecture token. The immutable DFG carries the profile, shadow-space/stack metadata, and derived `abiRegisterSlots` rows for raw entry uses and pre-call snapshots; integer/pointer and floating alternatives retain the same logical ordinal. Core codec/page, real PE RPC, Sleigh, and frontend contract tests cover this path, including incomplete-profile suppression and byte-level mapping. These rows remain conditional register evidence: caller-to-callee endpoint matching, stack/return/hidden-return binding, prototype inference, and F10 SameType propagation are still pending. This supersedes the earlier statement above that all convention mapping was pending; only the initial Microsoft x64 register-position slice is implemented.

Implementation update (2026-10-05): the DFG now derives versioned `abiHighValueCandidates` from exact same-instruction intersections between mapped slot bytes and ordered High SSA input values. Entry-use rows require an undefined High value; call-argument rows require CALL/CALLIND and skip operand zero, which is the target. All distinct value/use alternatives survive with their exact slot index, operation ID, input ordinal, and matched byte pieces. A bounded all-or-nothing pass reports unmatched source slots and budget exhaustion; no match or an empty page is explicitly inconclusive. The DFG validator recomputes every source, operation, operand, site rule, and storage intersection during encode/decode. CandidateGet publishes the pass summary, and RPC/frontend types expose the typed page. Core mutation/round-trip/budget/legacy tests, RPC serializer/integration coverage, and frontend shape validation now cover the page contract. These rows connect storage candidates to High SSA uses only; they do not bind a call target to a callee, infer a parameter, or prove SameType.

Implementation update (2026-10-05; extended 2026-10-09): raw CALL/CALLIND target evidence has a separate versioned `abiHighCallTargets` overlay. It retains same-instruction High operations with the same direct/indirect kind and exact target storage intersection, explicit native function-spec associations, and (for one unique supported indirect expression) a `highConstantValue` summary. The DFG validator rederives candidate identity and constant summaries under record/root bounds. RPC and frontend contracts preserve the evidence kind and serialize resolved addresses as decimal strings. This remains a may-association: it does not itself resolve a function identity. A separate `CallTargetHypothesis.v1` now promotes a bounded high-constant indirect target only when its raw call and High graph row validate and an exact same-resource body candidate already exists. Missing bodies, ambiguous expressions, unsupported operations, and incomplete call evidence remain unresolved. See the [2026-10-09 indirect-target checkpoint](#bounded-indirect-call-target-resolution-checkpoint-2026-10-09-utc) and INC-40. Core mutation/round-trip/budget, RPC serializer/integration, and frontend contract coverage protect this boundary. Caller/callee endpoint binding and F10 SameType inference remain separately scoped.

A DFG produced with prototype P0 records P0 as an input assumption. PrototypeInferenceAnalyzer can derive P1 from machine endpoints and DFG0; a later DFG1 may consume P1. This versioned progression is acyclic. Unchanged fingerprints stop the loop; inference cannot cite a DFG's own assumed prototype as its sole evidence.

### 9.5 Conditions: typed expressions plus precision

Use interned immutable Boolean DAGs with True, False, typed comparison atoms, Not, And and Or. Atoms identify exact value/memory observations and bit width/signedness; comparisons of loads need memory-version identity. Canonicalization can sort commutative Boolean operands and fold constants, but does not promise general theorem proving.

Keep epistemic Unknown and approximation **outside** Boolean logic:

~~~text
GuardSummary
  expression: stable ConditionRef or absent
  precision: exact | necessary_overapproximation | unknown
  context: stable ContextRef
  reasons/provenance: capped or interned references
~~~

Unknown is neither True nor False, and two unknown conditions are not proof of equality or disjointness. For a safe may-reach approximation, widening can use True while retaining overapproximation/unknown precision. Such a result cannot prove unconditional field presence or discriminated variants.

Compute branch/edge guards on the matching High CFG and associate them with paths, occurrences and supports. Dominators/control dependence yield useful necessary guards. Joins combine path alternatives with OR, not a bag of predicates. Loops/irreducible CFG/exceptional or incomplete edges use bounded fixed-point summaries; widen when limits are reached and preserve the precision flag.

Initial configurable limits are explicit (for example call-string depth 1, 16 disjuncts and 4096 condition-DAG nodes per query/partition). These are provisional resource budgets, not semantic guarantees. Exceeding them produces an approximation/budget result; it must not quietly relabel a condition exact.

Partial implementation: the native High CFG edge record now preserves whether a source block has an unknown condition, no captured `CBRANCH`, or a captured `CBRANCH`; bound edges retain the exact condition Varnode ID, native true-output identity when unambiguous, and raw `boolean_flip`/`fallthru_true` flags. These facts flow through durable v1 CFG payloads, typed graph pages, `highPcode/get`, and frontend validation. Historical rows missing these fields remain `unknown`; their old CFG digest is accepted only when no new condition facts are present. Original Ghidra `Funcdata::beginOpAll()` enumerates alive operations, so optimized-away CBRANCH terminators may not appear as DFG operation records; the CFG's condition value is linked to the retained DFG value directly.

Partial implementation: [`core/domain/condition_expression.cppm`](../../core/domain/condition_expression.cppm) provides immutable content-addressed `True`, `False`, typed atom, `Not`, n-ary `And`, and n-ary `Or` nodes. Atoms preserve exact DFG owner/value or load-operation/memory-version identity, captured operand widths, original comparison opcode, and signed/unsigned/floating comparison domain. Safe constant, double-negation, associative, commutative, and idempotent simplifications produce stable SHA-256 references; nested same-kind groups flatten while `(A AND B) OR (C AND D)` remains two independent alternatives. The canonical JSON codec checks structure, stable IDs, exact bytes, and explicit 4 MiB/4096-node limits. `GuardSummary` keeps exact, necessary-overapproximation, and unknown precision outside Boolean logic, and validation forbids an unknown summary from carrying a Boolean expression. The DFG extractor recognizes supported comparison, Boolean, and width-preserving copy operations; unsupported producers remain exact value-test atoms, and LOAD-derived predicates require explicit memory-version bindings. Each distinct native CBRANCH condition value is published as a condition-expression hypothesis in the same event batch as its CFG/DFG, with the exact DFG as its mandatory owner and an active producer derivation. Event and registry validation bind payload graph IDs, observation IDs, and widths to that owner; repeat exports reuse records and reopen replay preserves payload/support. Candidate decompilation returns the condition count, while paged ownership dependencies expose the child hypotheses. A bounded pure edge normalizer combines native true-output identity and `boolean_flip` with the typed source expression. A positive necessary-overapproximation remains safe for may-reach queries; its complement remains unknown, and negative-edge budget exhaustion widens to `True` with necessary-overapproximation precision. Absence of a captured CBRANCH is conservatively summarized as widened `True`; the producer does not prove that a switch/default or incompletely captured route is unconditional. Every CFG edge now receives a compact `ConditionEdgeGuardHypothesis.v1` linked to the exact CFG/DFG and optional source-condition hypothesis. Store validation recomputes the guard from the owner graph and raw flags; graph publication activates its support atomically with the graph and source condition; replay preserves it. Candidate decompilation reports guard counts and DFG ownership paging exposes the summaries without duplicating complete DAG payloads. Dominance/control dependence, route joins, bounded CFG fixed points, memory SSA, cancellation, and occurrence/support association remain pending.

### 9.6 MULTIEQUAL, memory and provenance

Each phi input stores operand ordinal and exact predecessor edge in the graph CFG. v3 = MULTIEQUAL(v1,v2) has two provenance routes; a downstream query carries the corresponding guard/context, rather than asserting both types/tags unconditionally on v3.

~~~mermaid
flowchart TD
    P1["Predecessor edge e1 / c1"] --> V1["Input 0: v1"]
    P2["Predecessor edge e2 / c2"] --> V2["Input 1: v2"]
    V1 --> PHI["MULTIEQUAL v3"]
    V2 --> PHI
    PHI --> U["Use under route / context"]
    V1 -.-> O1["Origin v1, e1, c1"]
    V2 -.-> O2["Origin v2, e2, c2"]
~~~

Register/value SSA alone does not establish a LOAD's reaching STORE. Add a conservative memory-effect overlay: regions/address expressions, byte/bit ranges, operation ordering/reaching definitions, may-alias versus must-alias, merge effects and unknown-call clobbers. Full memory SSA can be deferred; a bounded reaching-store index with explicit unknown effects is sufficient for MVP.

A definite STORE→LOAD propagation requires compatible widths/ranges, a proven reaching write, no intervening possible clobber and a compatible path/context. Otherwise return may-flow/unknown. INDIRECT/CALLOTHER, volatile/atomic accesses, external calls and unsupported instructions are barriers or conservative effects. They are never transparent COPY edges. The overlay is versioned and participates in derivation read sets.

| Operation | Provenance retained | Permitted initial semantic transfer |
|---|---|---|
| COPY | Exact source value/use edge | Preserve quantity tags; propose SameType only at the correct type level. |
| CAST / extension / slicing | Original type interpretation, widths and bit ranges | Rule-specific; bit identity does not establish type equality. |
| MULTIEQUAL | Each incoming edge and route guard | Separate may/origin alternatives; must-property only if proven on every feasible route. |
| CALL / RETURN | Target, ABI endpoint and matched caller context | Directional flow conditional on target and effect summary. |
| LOAD / STORE | Address versus stored value, reaching write, alias/range proof | Value tag flows via a justified memory link, never just equal offset text. |
| Arithmetic | Operand role, widths and rule semantics | Quantity-preserving rules can transfer tags; object/pointee equality is not implied. |

Partial implementation: native High P-Code capture now retains the LOAD/STORE target address-space selector separately from the operation's ordered Varnode inputs, carries it in the durable DFG payload and typed graph-page contract, and decodes historical v1 operations without that optional field as unknown. The memory inventory and same-block flow sections below add bounded address expressions, access widths, and limited must/may/disjointness decisions. They still do not classify arbitrary aliases, join predecessor blocks, model memory versions, or propagate semantic tags.

## 10. Interprocedural tentacles, ABI endpoints and matched contexts

Keep per-function DFGs and an indexed interprocedural overlay. Endpoints and links are immutable interpretations, not one giant mutable graph.

EndpointKey identifies exact function candidate/DFG where available, role (entry, call argument, return, clobber/effect), architecture/convention interpretation, register or entry-SP-relative stack storage, bit range and call-site NodeRef where relevant. A callee ABI endpoint can exist before its DFG or prototype; its later binding to a graph value is an explicit versioned mapping.

The [Microsoft x64 convention](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention?view=msvc-170) assigns integer/pointer argument positions to RCX/RDX/R8/R9 and floating-point positions to XMM0–XMM3; returns commonly use RAX/XMM0. Shadow space, stack arguments, varargs and hidden return storage affect mapping. A register observation is therefore not yet a known source parameter. Apply convention candidates and checked bit/stack-offset mappings; do not assume every register is an argument or each XMM register an independent extra parameter.

A CallTargetHypothesis identifies caller call site, exact target function candidate/address interpretation, scope and evidence. A target address may map to several function candidates. Indirect targets coexist. Unresolved/external targets retain conservative parameter/return/effect summaries; absence of a resolved target does not mean absence of effects.

Matched flow uses ContextRef = bounded call-string/summary context + target-candidate and origin binding. Return traversal must match the call activation that introduced the callee context. Without this, a tag from caller A could return to caller B through one shared static callee node. Query results distinguish exact bounded matches from merged may-flow.

~~~mermaid
flowchart TD
    A["Caller A argument / context CA"] --> L1["Call link CA, target F"]
    B["Caller B argument / context CB"] --> L2["Call link CB, target F"]
    L1 --> P["F: static ABI input endpoint"]
    L2 --> P
    P --> R["F: return summary"]
    R --> M{"Match recorded call context"}
    M --> RA["A result / CA"]
    M --> RB["B result / CB"]
~~~

Caller predicates can cross a call only through a formal endpoint/object binding and valid memory-effect reasoning. A check on caller x->type proves a fact about that observed load; a callee's later load after a possible mutation is a different observation. Unknown write effects degrade the inherited guard. Call entry reachability context can remain recorded even when the memory predicate no longer describes a later value.

Recursive SCCs and tail calls use finite parameter→return/memory summaries and widening. Summary dependencies include target sets, exact graph/effect versions, rule version and context abstraction. A graph API follows links lazily; an unloaded target graph yields a loadable endpoint or unresolved diagnostic. No prototype is required to begin interprocedural traversal.

## 11. Canonical memory expressions and field interpretations

### 11.1 Observe before interpreting

The DFG keeps LOAD/STORE/address-taking observations even when their meaning is unknown. Distinguish address operands, loaded/stored values, storage width, bit range and memory effect. An access can be a stack local, global, array, nested member, header, bitfield, unaligned/vector span or ordinary pointer arithmetic.

Canonical MemoryExpr has address space and pointer width, exact graph-scoped base, displacement, ordered/canonical scaled index terms and a residual expression when affine reduction is unsupported. The access width/range belongs to AccessObservation, since the same address may be accessed at different widths.

Fold/sort affine terms only when bit-vector width, sign/zero extension and address arithmetic semantics justify it. Checked arithmetic must reject unrepresentable affine forms or retain the original modular expression, rather than change wraparound behavior. Normalization can recognize equivalent expressions within one graph; comparing different bases requires explicit SameType/subject binding evidence. Similar offsets alone never establish the same object or type.

Partial implementation: [`core/domain/memory_expression.cppm`](../../core/domain/memory_expression.cppm) derives graph-scoped access observations directly from borrowed ranges over the retained High SSA DFG, without copying its value or operation collections, and [`core/domain/high_pcode_graph.cppm`](../../core/domain/high_pcode_graph.cppm) exposes them as the typed `memoryAccesses` page. It expands only same-width COPY, INT_ADD, INT_SUB, and constant INT_MULT using modular bit-vector arithmetic; terms are sorted and repeated exact SSA atoms combine by width-bounded coefficients. Different operation sites and their byte widths remain separate. Unsupported nonlinear, width-changing, or cyclic producers stay explicit residual atoms; unsupported pointer widths remain unknown. The page uses the exact owning DFG hypothesis ID as graph scope, and unknown memory spaces never compare equal. Core coverage verifies the encoded DFG page and reviewed complete report; the RPC integration verifies exact counts including a valid empty page, and a synthetic serializer test checks nonempty graph-scoped rows and decimal-safe 64-bit values. This is an inventory/canonicalization foundation only: PTRADD semantics, signed/zero extension expansion, bit ranges, effective access ranges, alias classification, memory versions, reaching writes, and cross-graph subject binding remain pending.

Partial implementation: [`core/domain/memory_flow.cppm`](../../core/domain/memory_flow.cppm) adds a bounded same-basic-block reaching-write overlay exposed through the `memoryFlow` page. It reports `must` only for an exact full-range same-expression write with no later possible clobber; it retains candidate write IDs as `may` after possible aliasing, partial or width-mismatched stores, calls, unknown effects, and unlocated writes. Proven distinct memory spaces or nonoverlapping modular byte intervals whose expressions share the same canonical SSA terms preserve a candidate; this includes constant addresses and shared-base affine offsets. Later exact full-range stores replace earlier writes, and loads before any same-block store remain unknown. Candidate comparisons are capped at one million pairs. This is a deliberately local overlay: predecessor joins, cross-block flow, memory SSA, volatile/atomic metadata, byte/bit-splitting, semantic tag transfer, and derivation read-set integration remain pending.

### 11.2 Stable field subjects and support sites

A StructFieldHypothesis states a member interpretation on a stable recovery/type subject: candidate location/bit range, storage width, type (including pointer versus pointee level), scope and any bundled attributes. Ordinary source DFGs/access sites belong to each sufficient recipe, not to a mandatory union of every origin. Only exact references that fix the proposition itself (a graph-specific target/guard, for example) are mandatory. This lets a field survive loss of one observation graph when independent same-scope evidence remains. A separate NameHypothesis can avoid copying field/type knowledge when only a name changes.

Many accesses support one field only when subject, interpreted payload and applicability scope are equal. Equal hypotheses share compact supports; unrelated subjects or disjoint scoped interpretations do not silently collapse. Access-only inputs can remain compact observations until a useful owner interpretation exists. When equality/binding evidence relates source subject TY to a fixed nominated subject T, a field-lifting recipe can propose the field on T from that observation and relation proof. Independent sites then support the same T-field; removal of one proof does not invalidate another. Formal discriminator scopes can be shared only after an explicit justified binding/lifting rule. The transient SameType component representative is never a durable field subject.

~~~mermaid
flowchart TD
    X["X: access at +0x20"] --> SX["Support: X graph / guard"]
    Y["Y: access at +0x20"] --> SY["Support: Y graph / guard"]
    SX --> H["Field hypothesis on stable subject T"]
    SY --> H
    R["SameType proof joining source subjects"] --> A["Aggregate for nominated root T"]
    H --> A
    A --> ALT["Alternative layout / interpretation"]
~~~

Conflicting widths are candidate evidence, not proof of a union. A vector load spanning adjacent fields does not force a vector field. Bitfield access includes storage unit and bit range. Selected structure generation validates a coherent layout and inserts deterministic padding only as presentation.

An explicit user action may nominate a stable type subject from an eligible unconditional field and attach an unguarded pointee-level SameType assertion to that name. The command stages the user assertion and all currently supported field lifts in one durable batch; retrying the same operation is idempotent. Repeating the action on another source subject with the same type name can add an independent proof to the same named field identity. This is a user claim with its own support, not an inference from matching registers, offsets, or ABI slots. Conditional/contextual field interpretations are not copied by this command and require their own scoped rule.

### 11.3 Nested field bridge

For p2 = *(p1+0x20), p3 = *(p2+0x8), preserve the first loaded value as the second address base. TypeA's field may be TypeB*; the second access concerns TypeB's pointee subject. This is pointer indirection, not an embedded TypeB member at +0x20. An embedded member instead requires address computation such as p2 = p1+0x20 without a pointer load.

Alternative integer-handle and pointer interpretations remain possible. A nested-type hypothesis depends on pointer-width/usage evidence and the exact def-use/effect route; it does not follow merely from two matching offsets. Recursive structures reference stable type subjects, with no recursive content-hash dependency.

## 12. SameType, conditions and aggregate reconstruction

### 12.1 SameType means equality of a type interpretation

Focus on SameType, not SameObject or SameValue. The operands must identify the same type level (pointer type, pointee type or a qualified/storage representation) under a declared scope. SameType(A,B) does not imply A and B are the same address, receiver or allocation. Two different objects may have one type. Equal bit patterns, assignment, integer ADD, a cast, compatible signatures or subtype compatibility do not automatically imply exact type equality.

Store atomic symmetric SameTypeHypotheses with supports; use a spanning set rather than all pairwise O(n²) edges when a rule establishes a group. Components are rebuildable indexes, not mutable authoritative claims. Type equivalence is transitive only within compatible scopes and type interpretation levels.

A context-insensitive cache contains only unconditional, currently supported equalities. For a contextual query, traverse (subject, occurrence context, accumulated guard, precision) states. Joining routes conjoins their guards; alternative proofs disjoin them. Prove contradictions only with implemented checks on the same bound values/memory versions. Unknown compatibility returns conditional/may-related results and cannot promote unconditional equivalence.

Retraction can split components. BFS/rebuild of the affected component is the MVP; one removed bridge in a giant component can legitimately cost the whole component, so enforce budgets/staged publication instead of promising constant-time splits.

Partial implementation: [`core/domain/type_relations.cppm`](../../core/domain/type_relations.cppm) supplies a canonical symmetric SameType payload with explicit value, pointer, pointee, and qualified-storage levels, plus deterministic bounded route evaluation. [`runtime/hypotheses/hypothesis_store.cppm`](../../runtime/hypotheses/hypothesis_store.cppm) validates typed records, maintains a symmetric endpoint index, computes grounded support under the requested scope, and exposes the traversal through the pinned [`IHypothesisQuery`](../../core/contracts/project_query.cppm) snapshot. The runtime query filters relation scope, exact guard context, and scope-compatible support recipes; withdrawal creates a new snapshot while earlier pinned snapshots retain their result, and replay reproduces the current result. Runtime tests show that on-demand queries remove routes after a true bridge withdrawal, retain membership through an alternate proof, and leave unrelated components unchanged; there is no cached component representative or staged cache invalidation yet. The current support pass still scans active derivation recipes registry-wide before the indexed component walk; no native inference rule, contradiction solver, or field lookup is connected yet. TYPE-01/02/04/05/09/11/12 and aggregate reconstruction gates remain pending; TYPE-03/10 and parts of TYPE-06/07/08 have focused core and runtime coverage.

~~~mermaid
flowchart TD
    A["Stable type subject A"] --- R1["Supported equality A=B"]
    R1 --- B["Stable type subject B"]
    B --- R2["Scoped equality B=C"]
    R2 --- C["Stable type subject C"]
    R1 --> V["Query component / scope view"]
    R2 --> V
    R2 -. withdrawal .-> S["Rebuild A-B and C if no alternate path"]
~~~

### 12.2 Aggregate hypotheses and layout constraints

A TypeAggregateHypothesis (struct/class/union/variant kind) is an immutable proposed layout on a nominated stable type subject. Its payload names constituent field/type interpretations, size/alignment assumptions, completeness status and scope. Joining relation proofs belong to its sufficient recipes, so two independent proofs of the same payload do not force duplicate aggregate identities. It does not adopt a mutable component ID as identity.

**Implementation checkpoint (2026-10-07):** `TypeAggregateHypothesis.v1` admits only partial, non-overlapping structures assembled from exact unconditional field hypotheses in one scope. Its identity depends on the fixed nominated root and exact field set. Members on other source subjects are accepted only when each sufficient support recipe contains exact unconditional pointee SameType premises that connect every member subject to the root; different route sets are alternative recipes for the same aggregate. `ProjectSession::derive_and_publish_partial_struct_aggregate` collects all pages from one complete pinned `struct_fields` view, enforces page/read-set consistency, rejects unsafe or over-budget route combinations before append, and atomically publishes the aggregate plus stable recipes. Repeating an active publication adds no events. The proof-sensitive query fingerprint is returned for diagnostics but excluded from aggregate and recipe identity, and it is not a completeness token. Focused `LAYOUT-01/02` coverage now exists; enumeration-only freshness, durable deltas/invalidation, aggregate query/RPC/UI, variants, extent/alignment, and selected-layout integration remain open.

**Enumeration identity groundwork (2026-10-07):** `StructFieldQueryPage` now carries a second, separately bounded token over the exact query target, effective scope/context, and sorted immutable field proposition identities. Support recipes and SameType proof routes are intentionally excluded, so a proof-strength change with unchanged membership alters only `read_set_fingerprint`; adding or removing an eligible field changes `enumeration_fingerprint`. Paging does not alter either token, and an incomplete traversal withholds both. OTel result categories distinguish proof-read-set incompleteness from unavailable enumeration tokens. This gives LAYOUT-03 a query primitive, not yet a complete-layout contract: complete aggregate identity/recipes, membership delta events, and stale-descendant invalidation are still pending.

**Complete-membership freshness checkpoint (2026-10-07):** The typed aggregate payload now supports a `completeEnumeration` structure claim only with a valid enumeration fingerprint. Complete aggregate IDs include that token; their sufficient recipes include it as well, while partial aggregate identities and their byte encoding remain unchanged. Project publication pages the complete query, refuses to omit any eligible but unsafe field, and preflight checks exact current membership before appending both new aggregate records and support activations. `struct_aggregate_currentness` reports partial/current/stale/unavailable against a pinned query. When a newly supported field reachable from the fixed root appears, project publication withdraws all support tags for the affected complete aggregate in that same commit. A newly supported exact, unconditional pointee SameType edge invalidates a complete candidate only when it extends the root component to a subject with an eligible or same-batch field; same-scope disconnected edges no longer invalidate unrelated candidates. Relation chains in one event batch are closed before deciding membership, and incomplete pinned reachability or more than 4,096 staged relation edges conservatively invalidates potentially affected candidates. Activation-only attempts to revive an obsolete membership claim are rejected. Direct StructField and exact SameType support loss are checked against a copy-on-write preview of the staged registry: alternate evidence preserves the candidate when membership is unchanged, while final field or route loss changes the enumeration token and durably withdraws complete-recipe tags in the same event commit. `ProjectRuntimeTest.CompleteAggregateBecomesStaleWhenNewFieldAppears` checks field-addition invalidation, `ProjectRuntimeTest.CompleteAggregateInvalidationTracksNewTypeReachability` verifies unrelated-edge retention and atomic edge-plus-field invalidation, and the `CompleteAggregateWithdrawsOnlyAfterFieldLosesLastSupport` / `CompleteAggregateWithdrawsWhenSameTypeRouteLosesSupport` regressions cover member support loss and replay. This remains partial LAYOUT-03 lifecycle coverage: transitive graph/body owner loss, broader producer replacement deltas, scheduled refresh, aggregate RPC/UI lifecycle, variants, and selected declaration remain open.

**Aggregate RPC/UI checkpoint (2026-10-07):** `hypothesis/aggregate/build` exposes revision-pinned partial and complete-known-field proposals, and `hypothesis/aggregate/currentness` returns partial/current/stale/unavailable status. The field nomination RPC returns the opaque stable type subject needed to follow the action with a layout proposal. The Hypothesis List offers both build actions and presents the bounded meaning of a complete-known-field claim. Contracts and response validators exist in the sibling VS Code checkout. The production no-PDB RPC regression verifies malformed modes, missing expected revisions, unknown aggregate IDs, collect-all overlap rejection without advancing revision, and successful explicit-subset publication with idempotent replay. Its native fixture now also exports an uncalled function that reads four and eight bytes at the same `+0x50` displacement; the real RPC test verifies these remain distinct fields backed by one DFG, rejects ungrouped overlap in partial and complete modes without advancing revision, accepts the explicit group as a two-field partial candidate and a full-enumeration complete candidate, reports partial/current status, and replays both writes idempotently. The Hypothesis List exposes checkboxes to choose a partial member set; the backend requires every selected ID to occur as an eligible unconditional field in the same pinned query. Competing widths remain separate and unselected propositions stay supported. After an explicit user opt-in, the current UI groups selected fields with the same starting offset into separate union slots and leaves selected singleton fields as ordinary members. Every overlap must be covered by exactly one group, and ungrouped conflicts still reject. Malformed or incomplete payload previews are not grouped by the UI and remain subject to backend validation. The backend never guesses field widths or infers a union from overlap alone. Complete union groups are bound to enumeration freshness and exercised through project, RPC, and Hypothesis List tests. Selected-layout conversion and consumer-capability declaration remain pending.

Current [DataTypeDescriptor](core/domain/data_type.cppm) is a selected compatibility payload. Keep candidate layouts separate from its canonical validation. Unknown overlaps remain competing interpretations. A caller-explicit partial union-member group is now represented in the aggregate hypothesis, but selected rendering still needs a materializer and consumer-capability check that can carry the union group into a supported descriptor.

Two interpretations at +0x20, Weapon* and Vehicle*, do not imply a union. A variant proposal requires guards proven mutually exclusive for the same bound discriminator observation and evidence that those guards distinguish applicable layouts. Unknown/overapproximated guards cannot establish this. An unconditional field accessed by Foo in both caller contexts is still common evidence; calls under type==1/type==2 do not by themselves prove different layouts.

Begin with conditional structural variants in TypeAggregate. Explicit Class/Inheritance hypotheses can be introduced once there is independent candidate evidence; class inheritance must not be inferred merely because conditional field sets differ.

### 12.3 Fast query without a prototype prerequisite

“Fields for X:param1” first accepts either an exact ABI endpoint/NodeRef or a selected/requested ParameterHypothesis. A prototype is a convenient naming view, not a prerequisite.

1. Pin SnapshotLease and map the requested value to its stable pointee/recovery subject and occurrence context.
2. Consult the unconditional component index; expand bounded scoped relations as needed, returning route/guard precision.
3. Consult a component-to-field cache or the subject-to-field postings for visited stable subjects, preserving the joining relation proofs.
4. Filter live candidates for the requested scope. Deduplicate only equal immutable hypotheses, then sort by offset/range and rank.
5. Return fields, alternatives, completeness/budget status and snapshot-bound cursor. Fetch long explanations separately.

Do not scan all DFGs per query or allocate postings for every unannotated node. Invalidation touches affected relation/field partitions. A complete aggregate's derivation records the query/read-set fingerprint, including additions as well as removals (§14).

## 13. Semantic tags and materialized propagation

A durable SemanticTagHypothesis attaches Ammo/Health/etc. to a subject or exact graph value with scope. The same common hypothesis identity/assessment/support machinery handles tags. The user seed is retained even if its target becomes orphaned; remapping is an explicit checked action.

Versioned analyzer rules decide which meaning flows in which direction. COPY can preserve a quantity tag. Ammo+10 can preserve an ammunition-quantity interpretation; arithmetic that converts units, compares, hashes, masks unrelated bits or combines distinct semantics may weaken/change/stop it. Propagation does not establish SameType/SameObject. Distinguish definite versus may-tag and path guard.

CALL and RETURN use matched context/target/ABI links. LOAD/STORE transfer a stored value's tag only through justified reaching memory effects. Tagging p as an object does not tag every value read from p as that object, and tagging an address is distinct from tagging memory content.

~~~mermaid
flowchart TD
    SEED["Durable Ammo seed"] --> COPY["COPY / preserve quantity"]
    COPY --> ADD["ADD 10 / explicit rule"]
    ADD --> CALL["CALL / target and context"]
    CALL --> CALLEE["Callee value"]
    CALLEE --> RET["Matched RETURN"]
    RET --> IDX["Derived tag hypotheses / reachability index"]
    FX["Alias and effect summary"] --> IDX
~~~

Derived tag occurrences remain hypotheses with stable deterministic keys and explanations. Ordinary reachability calculations/postings are not separate semantic objects. A versioned materializer may expose hypotheses lazily without one durable event per intermediate node/path.

Persist/promote a derived hypothesis and its payload/required support closure before a durable edit/pin/event references it. Mere display does not force persistence of every occurrence. Cached results are reproducible only from retained exact graph/effect inputs and an available rule version; a seed plus a version string alone does not guarantee reconstruction after implementation changes.

Tag-to-target postings store at most compact target/scope/support summaries, not all paths. Support removal uses seed-dependency indexes or affected-region recomputation; do not rely on naive cyclic support counts that keep a tag alive around a loop after its last seed is removed. Fixed points and SCC summaries are externally grounded and bounded.

“Find Ammo” returns snapshot, scope/precision, direct/derived and supported/stale/orphaned summaries with lazy explanation. A partial query states its budget/completeness. A whole-binary tag index can be populated in background rather than holding a UI request until every cold DFG is loaded.

## 14. Analyzer scheduling, publication sets and incrementality

### 14.1 Evolve existing contracts

[IAnalyzer](core/contracts/analyzer.cppm), [AnalyzerRegistry](runtime/analysis/analyzer_registry.cppm), [AnalysisScheduler](runtime/analysis/analysis_scheduler.cppm), [AnalysisCoordinator](runtime/project/analysis/analysis_coordinator.cppm) and [LegacyAnalysisAdapter](runtime/project/analysis/legacy_analysis_adapter.cppm) are the migration surfaces. Preserve worker/cancellation/prerequisite infrastructure; change output from canonical overwrites to immutable proposals.

~~~text
AnalyzerDescriptor
  consumes/produces kinds, query partitions and artifacts
  producer namespace + semantic rule/build/config version
  work scope, bounded context, cancellation policy

AnalyzerInput
  owning pinned snapshot and scope
  changed IDs/partitions, indexed input slice
  read set of exact hypotheses/artifacts and partition fingerprints

AnalyzerOutput
  hypothesis proposals and sufficient support records
  exact publication set for this producer/scope
  hypothesis assessments, diagnostics, budget/completion status
  input read-set fingerprint and command/work identity
~~~

A completed run publishes its new supports and retires only that producer's previous assertion activations for the same explicitly defined scope. This handles outputs that disappeared without a positive parent being retracted. An interrupted/failed/budget-incomplete replacement run cannot retire the old complete output set. A monotonic analyzer may append a marked partial delta without claiming the scope is complete.

Commit checks relevant read sets instead of rejecting every proposal when an unrelated global revision changes. Exact owners/premises and resource references are validated under the commit lane. A stale relevant partition causes a retry for that work item. An analyzer never retracts user or another producer's supports.

### 14.2 Positive dependencies are insufficient

Derived “current best layout”, inferred absence, complete field collections, top candidate and call-target sets depend on enumeration/negative information. Record partition/query dependencies such as:

~~~text
fields(stable type subject, scope)
SameType relations incident to affected subject/component
function candidates(resource, space, entry/body region)
call targets(callsite, scope)
selected prototype/type assumptions for a decompiler request
~~~

A new candidate increments the relevant partition version and triggers re-evaluation, even if all old premise hypotheses remain supported. Use stable semantic partition keys and content/version fingerprints; volatile component IDs are not durable dependencies. A conservative partial field interpretation may stay valid as an alternative, while a completeness/selection hypothesis becomes stale.

### 14.3 Scheduling graphs and feedback

Static analyzer prerequisites remain a DAG. The immutable proof graph is acyclic. DFG/CFG and semantic relations may be cyclic. Same-kind iterative analysis uses worklists/SCC summaries over finite abstract states and external seed proofs.

WorkKey = producer semantics/version + stable target scope + relevant input fingerprint. Coalesce identical work, cap concurrent duplicate jobs, propagate cancellation and use queue backpressure. A fixed-point iteration without meaningful semantic change emits no new durable event. Separate the pure reducer from scheduling: post-commit deltas schedule work, replay only reconstructs records and deterministic materializations.

### 14.4 Concrete incremental paths

New F2 at an existing entry changes that entry/body partition, not the whole binary. Compute its CFG/DFG, access observations and call links; update fields/relations only for touched subjects. Rebuild affected SameType components and aggregate/resolution hypotheses. Existing F1/DFG1 stay supported unless an explicit producer replacement or input withdrawal says otherwise.

When DFG1 loses applicability: invalidate its required-node bindings and recipes; retire affected materialized tag/effect summaries; keep fields that have alternate independent support; recompute only relevant relation components, aggregates, call summaries and selected artifacts. A changed field set schedules StructRecovery even if no old field became stale.

Telemetry follows [OBSERVABILITY.md](docs/OBSERVABILITY.md) and [runtime telemetry](runtime/telemetry.cppm): bounded producer/version, input/output/affected counts, queue/retry/cancellation categories, durations and partition-level work. Avoid unbounded per-node tracing and raw payloads. Performance tests include no-op reruns, additions, deletions and producer replacement.

**Implementation checkpoint (2026-10-07):** The event and registry layers now represent one completed publication set per stable producer namespace and exact scope. The set records semantic producer version and read-set fingerprint; replay atomically retains tags for unchanged derivations, adds fresh output tags, and retires omitted tags owned by that producer/scope only. Project preflight requires an explicit expected revision, rejects a derivation whose scope differs, rejects duplicate producer/scope replacements in one batch, and validates the staged transition before appending. Empty completed output is valid, while invalid staging leaves the previous set intact. The pinned query exposes the active prior derivation/tag pairs for one producer/scope. After the reducer validates and applies a replacement, the session records idempotent ordinary withdrawal events for omitted old tags so the existing transitive support-loss closure also stales complete aggregates in that same commit. Focused tests cover `{A,B} → {A,C}`, retained `A`, user/other-producer support for `B`, another scope, an empty result, no-op retransmission, failure without revision advance, reopen replay, and complete-aggregate invalidation through producer-set replacement while alternate support remains. This is a durable publication primitive only: `AnalyzerDescriptor`/`AnalyzerInput`/`AnalyzerOutput` still do not carry it, the coordinator does not emit a set only after completion, read-set fingerprints are stored but not checked against versioned partitions, partial-delta status and incremental scheduler work keys are not integrated, and the active publication index is rebuilt from event history rather than maintained as an on-disk index.

**Follow-up (2026-10-07):** The legacy candidate-profile adapter now emits one artifact-scoped completed set after its full-profile gate, and ordinary result facts publish with the typed set in the same commit batch. The native scheduler still exposes only `MutationCommand` results and does not yet pass typed hypothesis proposals or validate that each result revision matches its pinned snapshot; see the scheduler follow-up below.

## 15. Index ownership and query cost

| Query | Class | Representation / cardinality | Invalidation / cost |
|---|---|---|---|
| HypothesisId → slot | Required hot for resident registry | Full-key flat index or verified sorted index, H entries | Account for key storage, load factor and collision checks (§5). |
| Subject/kind → candidates | Required hot in active partitions | Sorted postings of immutable hypothesis slots | Additions, retractions and candidate-set changes update partition fingerprint. |
| Address → function candidates | Required hot | Resource/space/address range postings; interval index for bodies | No overwrite by entry; interval hits are paged/bounded. |
| Function → CFG/DFG/parameter/prototype | Required hot | Typed owner postings, usually small per candidate | Ownership and recipe indexes are distinct. |
| Required owner/graph → users | Required hot | Reverse mandatory-reference pages, R edges | Handles graph-node orphaning and exact-owner invalidation. |
| Hypothesis ↔ sufficient recipes/premises | Required hot | Forward and reverse CSR/deltas, D/P cardinalities | Recompute support validity; don't invalidate all outputs from one lost recipe. |
| NodeRef → fields/tags | Lazy/rebuildable | Sparse graph-local postings | No empty vector/hash table for every node; scan small local summaries when cheaper. |
| Subject → SameType relations | Required hot for active semantic partitions | Sparse adjacency | Component cache is epoch-local and can split. |
| Component/scope → related subjects/fields | Rebuildable cache | Compact component label plus subject/field postings | Read-set fingerprint uses stable subjects/relation IDs, not a component label. |
| Callsite/target → endpoint links | Required for active interprocedural view | Sparse link postings | Target-set, ABI/effect and context-version changes dirty only affected summaries. |
| Producer/scope → publication set | Required for replacement/invalidation | On-disk index with hot active partition | Needed to find disappeared output, not merely diagnostic. |
| Partition → subscribers/read dependencies | Required for incrementality | Compact query-key/read-set postings | New candidates and negative/collection dependencies trigger work. |
| Branch/head → activation/withdrawal/preference state | Rebuildable sparse overlays | Shared immutable base + deltas/bitmap where justified | No branch ID on a shared hypothesis; cost scales with overrides/active branches. |
| Instruction/source address → hypotheses | Optional/on-disk | Sorted support postings/SQLite index | Build lazily for explanation/search. |
| Tag → targets / seeds → affected region | Rebuildable | Sparse postings and seed dependencies | Bounded population; re-evaluate cyclic regions after withdrawal. |
| Hypothesis → long explanation | Cold/on-disk | Support/evidence/payload lookup | Page by depth/count/bytes; don't copy the entire transitive graph. |

Specify whether each index is durable metadata, hot materialization or lazy cache. Measure total bytes and cardinality. Rare queries can scan a bounded typed partition, never an unbounded full project through a UI call.

## 16. History, payload durability, atomic commits and SQLite

### 16.1 Authoritative closure and event families

The logical history is the event stream **plus every retained immutable resource/payload referenced by its events**. Small hypothesis payloads can be inline. Large DFG/CFG/source inputs may be content addressed, but their bytes must survive SQLite rebuild and historical reopen. SQLite is never the sole copy of a non-reconstructible durable payload.

Event families encode immutable hypothesis publication, support/assertion activation, assessment/preference publication, observed support withdrawal/reactivation, completed producer publication sets, migration manifests and later history-head/merge actions. They carry schema/key version, external IDs and stable scope references. Event/action identity and hypothesis identity are distinct.

Existing EventEnvelope sequence is physical append order. Correlation/causation IDs remain operation provenance; neither is implicitly a branch-history parent. From the first new-schema event, use an extensible HistoryScope/head reference with implicit single-main behavior. Multi-head branching can be implemented later without reinterpreting old IDs.

Pure reducers/replay reconstruct records, activation/visibility and versioned materializations. They do not emit fresh hypotheses or run a different current analyzer/decompiler. A durable event may reference a derived materialization only after its exact hypothesis/support/payload closure is promoted in the same committed batch or a prior one.

### 16.2 Prepare, append, publish and recover

The existing [AppendOnlyLog](runtime/event_store/append_only_log.cppm) and [ProjectionCoordinator](runtime/projections/projection_coordinator.cppm) provide the seam. Their per-frame recovery does not itself prove multi-event logical atomicity; implementation must establish a versioned batch protocol.

1. On the single writer lane, validate command idempotency, expected subject/read-set, canonical IDs, premise/owner closure and an acyclic staged proposal batch. Prepare an unpublished projection delta rather than copy all maps.
2. Write new immutable blobs to temporary files, verify digest, flush and publish by atomic rename under the supported Windows/filesystem durability contract. Only then can committed events name those blobs.
3. Append a bounded transaction with durable batch ID, event count/digest and terminal commit marker (or an equivalent atomic transaction record). Flush at the declared commit boundary. Legacy singleton records remain readable.
4. Apply all new candidate/support/selected materializations and the covered checkpoint in one SQLite transaction. Publish the new in-memory epoch only when its lifecycle/resolution closure is consistent.
5. Publish post-commit notifications. Delivery failures are retriable from committed IDs; they cannot undo history or duplicate claims.

Recovery replays only complete committed batches, validates blob existence/digest and ignores/truncates an unfinished tail under an explicit policy. Complete corruption or a missing retained committed blob is an error, not a reason to invent a new graph. A crash after blob publication but before event commit leaves an orphan eligible for later retention GC.

A failure after durable log commit is **committed but projection behind**, not rolled back. Return commit ID/state, pause dependent mutations, preserve the last consistent read snapshot with its actual head, and catch up from history. A retry with the same command ID retrieves the outcome. A lost acknowledgment may produce outcome-unknown until recovery; retry must never generate a second semantic action. Failed SQLite/event-bus publication does not erase committed events.

Do not cancel halfway through durable commit. Cancellation before commit discards staging; after the commit boundary, complete publication/recovery and report the recorded outcome. Fault-injection tests cover every boundary.

### 16.3 Pragmatic materialization schema

Proposed tables (names are design targets, not existing schema):

~~~text
hypotheses(id, kind, subject_key, resource_scope, key_version, payload_digest/ref)
hypothesis_required_refs(hypothesis_id, role, target_kind, target_ref)
support_recipes(id, output_id, producer/rule/build, scope_ref, input_fingerprint)
support_premises(support_id, role/ordinal, hypothesis_id)
support_assertions(assertion_event_id, support_id, history_scope)
support_withdrawals(event_id, observed_assertion_event_id)
assessments(id, target_id, payload_ref)
preferences(id, subject_key, target_id, strength, causal_scope)
producer_publications(producer_scope, publication_id, support_set_ref, read_set_ref)
query_dependencies(query_key, consumer_ref, partition_fingerprint)
function_candidates(resource_scope, address_space, entry, hypothesis_id)
field_candidates(stable_subject, scope_ref, offset/range, hypothesis_id)
resolutions(id, policy_version, input_read_set_ref, selected_set_ref, conflict_ref)
history_heads / branch operations (when enabled)
projection_checkpoints(history_head, applied_batch, reducer_schema, materializer_versions)
~~~

Typed tables/columns serve high-volume candidate queries; large immutable graphs use packed blobs. Long evidence/condition dictionaries are cold. State flags are snapshot/branch materializations, not mutable semantic rows. Both dependency directions and paged explanation queries must have owned indexes.

Use one SQLite transaction per bounded committed batch. Checkpoints name the exact covered head/batch and reducer/materializer versions. Hydrate a validated checkpoint then replay the suffix; invalidate it when history/schema/payload checks fail. The checkpoint/SQLite can be deleted and rebuilt without losing durable user knowledge.

### 16.4 Legacy migration and one write authority

At a deterministic migration cut, replay old events with the old revision semantics. Import one current state per live legacy entity, with split body/name/prototype/type interpretations as appropriate and a LegacyCurrent support containing source sequence/entity provenance. Old snapshots remain historical revisions; they are not all simultaneous alternatives.

Persist a migration manifest: source covered head/revision, key/reducer version, entity→subject/hypothesis mappings, per-kind authority mode and migration completion. Derive import IDs deterministically. Stage/resume the migration; expose its new mode only after complete publication.

Before a kind is switched, old events remain that kind's authority and the new model can run in shadow. After the switch, every command/analyzer writer for that kind creates hypothesis events; legacy selected tables/views are downstream materializations only. Never run two independent authoritative writers and reconcile them by last write. Unmigrated infrastructure/semantic kinds remain explicitly marked until their own cut.

This includes process-local user edits: preserve/translate live edits that can be identified at the cut, and do not claim to recover edits lost before persistence existed. Full historical candidate views before the cut would require a separate revision-aware importer; MVP supports ordinary old history reads plus candidate history from the cut onward.

### 16.5 Artifact cache identity

Separate retained semantic payloads from reconstructible decompile/render/index caches, even if one physical blob store serves both. A selected decompile/source cache key includes candidate ID, exact input graph/resource/prototype/type/endpoint/effect fingerprints, tool/config versions and resolution policy/read-set. A friendly entry-only source path is an alias whose update is coordinated with its snapshot; candidate canonical URIs include stable identity.

Source maps and graph NodeRefs are version bound. Cold eviction cannot change identity or silently substitute a different graph. Persist graph payloads when referenced by user hypotheses or retained durable graph events; regenerate only explicitly reconstructible copies using exact available inputs.

## 17. Resolver, resolution hypotheses and selected compatibility view

### 17.1 Result is a hypothesis, wrapper is a view

Resolve visible/applicable candidate sets, preferences, assessments and constraints into an immutable **ResolutionHypothesis**: “these selected interpretations form a usable program/component under policy P and assumptions A.” It records selected hypothesis IDs and chosen sufficient recipe IDs, compatible required/premise closure, input candidate/read-set fingerprint, scope, policy/build version, holes/unresolved conflicts and selection rationale.

The selected ProgramSnapshot is a lease/view over that resolution and selected aggregate/parameter/prototype hypotheses. Rendering/indexing is deterministic payload processing; recovered layouts and inferred coherent choices stay in the hypothesis graph. There is no exemption granting selected semantic results absolute authority.

Resolution may be a lazy/rebuildable derived hypothesis with a deterministic ID. Displaying/re-querying equal inputs does not append another event. Persist/promote it when retained or used by a durable action. For large programs, use shared component resolutions/selected-ID chunks so a local edit does not copy millions of choices. Dependency fingerprints exclude the resolution's own output and unrelated project partitions.

### 17.2 Minimum coherent resolver before consumer migration

An MVP resolver must exist before IProjectQuery/decompilation switch to candidate data:

1. Compute eligibility from branch-visible sufficient support and mandatory references. Selection of an invalid parent/graph is prohibited.
2. Group candidates by stable subject and the compatibility component they affect. User hard pins constrain these groups; soft preferences influence rank.
3. Choose a compatible sufficient recipe for each selected semantic conclusion, retaining its scoped obligations, and enforce required-reference closure. A support depending on body F2 cannot justify a selected world that excludes F2 as an incompatible body unless an independent recipe establishes the conclusion. Local hard constraints include one body candidate at a selected function subject, consumer-specific overlap policy, valid selected layout/bitfield/union representation, prototype/ABI compatibility and guarded applicability.
4. Rank remaining admissible candidates by a versioned scoring policy and stable HypothesisId tie-break. Greedy/component-local resolution is an MVP policy, not a claim of globally optimal inference.
5. Validate the resulting selected subset. If an infeasible pin set or unsatisfied component remains, produce an explicit hole/conflict and preserve valid unrelated components. Do not choose an incompatible pin silently.
6. Publish the candidate/selected snapshot consistently. Compatibility optional lookups return absent/unknown for unresolved subjects with diagnostics; a conflict in one type must not take down all project navigation.

The future resolver API accepts incompatibility/requirement constraints, local/global solving strategy and objective weights. No independent max(score) selection across fields/functions. Shared tails/body overlap can be allowed by a declared consumer policy; “all overlaps are errors” is not universal semantics.

~~~mermaid
flowchart TD
    C["Applicable candidates / read set"] --> R["Versioned constrained resolver"]
    P["User pins and preferences"] --> R
    R --> H["Resolution hypothesis"]
    H --> S["Selected snapshot / compatibility query"]
    H --> X["Holes and conflicts with explanation"]
    S --> D["Decompiler / source / editors"]
~~~

A provenance reference to historical observations need not make every observation selected, but meaning-bearing hypothesis assumptions must be compatible with the selected interpretation. A DFG built using prototype P0 remains a supported alternative when P1 is selected; a current P1 decompilation cannot silently reuse it as though it assumed P1. Record applicability-only versus selected-compatible obligation roles and request the matching graph/rebuild.

Selection changes re-evaluate selected-dependent graphs/caches and resolutions without withdrawing the losing candidate's ordinary supports. An aggregate depends on explicit candidate fields and sufficient relation proofs; if it additionally claims “best/current/complete”, its enumeration/selection read set is required.

## 18. Durable user edits, owned parameters and source remapping

Move knowledge-changing edits to the hypothesis commit lane at each kind's authority cut:

- Function rename creates a NameHypothesis on a stable function subject; selecting a new body does not accidentally delete the name.
- Parameter edits create another immutable ParameterHypothesis on an exact function owner/parameter subject, or a separate Name/Type interpretation when granularity warrants it. Ownership confidence is part of the parameter proposition; no obligatory has_param hypothesis is required.
- Prototype edits create an aggregate prototype candidate with the chosen parameter hypotheses, convention/storage/return interpretation and explicit user preferences.
- Structure edits add field/layout/type/name hypotheses; selected export materializes a valid DataTypeDescriptor. Automatic alternatives remain.
- Local value annotations name exact NodeRefs/subjects and retain the source-map/DFG version used to identify the edit.
- A generated-text edit is translated into a supported semantic operation (name/type/layout), or stored as an uninterpreted user source overlay. Do not pretend arbitrary C text proves binary semantics.

Current integration points are [ProjectSession](runtime/project/project_session.cppm), [source mutations](runtime/rpc/service/source/mutations.cppm), [BackendService](runtime/rpc/backend_service.cppm), type events and selected source generation. Phase 0 verifies which paths currently persist and which only use process-local overlays.

The current implementation has a deliberately partial function-body authority slice: explicit candidate selection cuts only `function_body`; compatibility reads resolve one supported candidate (including candidate-only entries) or expose a hole; `CreateFunction`, selection, rename, signature edits, the legacy analyzer adapter, and primary-loader seeding route body facts through hypothesis events after that cut. Legacy metadata is carried separately in body-free `FunctionMetadataStateChanged` events. Focused project tests audit those command event batches, exact-byte fail-closed behavior, and reopen replay. A real PE integration test also cuts body authority, reruns the production analyzer, and audits the committed revision interval for stable selected-body/candidate support, both run markers, body-free metadata, and no `FunctionStateChanged` event. Primary-loader after-cut runtime behavior, parameter/type/field/generated-source edits, every external RPC writer, shadow retirement, and remaining semantic-kind cuts are still not covered by this slice; this status is tracked in [`HYPOTHESIS_SYSTEM_TEST_PLAN.md`](HYPOTHESIS_SYSTEM_TEST_PLAN.md) and [`runtime/tests/HYPOTHESIS_TEST_LEDGER.md`](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

An edit request includes expected subject/candidate and SnapshotRef/read-set. If the source moved, reject stale targeting or offer a checked remap rather than edit whatever now occupies the old line/node number. Persist externally referenced derived hypotheses before recording the edit.

Store old-target intent as orphaned when a graph is unavailable. A correspondence analyzer may propose remaps using instruction/operation/ABI provenance; ambiguous matches require explicit selection. A high assessment or pin cannot make an orphan currently applicable.

An additive override may publish a field, a replacement aggregate and a preference atomically. For +0x20 uint64 replacing automatic +0x20/+0x24 uint32 interpretations, the resolver needs a compatible aggregate containing the new field, not just a preference for a field absent from every aggregate candidate. A completed user command returns the resulting resolution/diagnostics.

## 19. Branches, assertion withdrawal and semantic merge

A branch is a named causal history head. Physical append sequence and operation causation are distinct from that history. The history DAG may group a command batch under one head node; it need not make every evidence event an independent Git-like commit. Normal head advancement has one parent, merge has two or more. Worktrees need explicit shared-history/event exchange; filesystem copying alone has no merge semantics.

### 19.1 What merges

Merge imports the causal ancestor closure of both heads, preserving EventIds, immutable hypotheses, support recipes and operation identities. Transfer/verify the retained resource/payload closure before committing a destination merge head; importing event references alone cannot make missing graph bytes available. Canonical identical hypotheses/recipes deduplicate; evidence provenance remains. Reducers are deterministic under any valid topological order. Physical replay tie-breaks can order unrelated events by stable ID, but do not define their semantic precedence.

Supports use observed activation tags. A withdrawal names the assertion events it actually observed. A new activation is a new causal action; replaying the same EventId does not revive a withdrawn tag.

| Concurrent history | Merged meaning |
|---|---|
| Both branches share assertion tag t1; A withdraws t1 | t1 is inactive in the merged head; B merely retaining inherited t1 does not recreate it. |
| A withdraws t1; B adds independent support/tag t2 | t1 is inactive, t2 remains; H may still be supported. |
| Both publish equal H with independent evidence | One H, both evidence/support records; correlated evidence still grouped. |
| A pins name health, B pins hitPoints for one exclusive subject | Both instructions retained; concurrent hard-pin conflict is explicit. |
| One later causal action changes its observed preference | It supersedes the observed action for that scope; an unrelated concurrent action is not silently overwritten. |

Source/analyzer producer activations and completed publication sets carry producer/scope identity. Two concurrent completed runs do not let one branch withdraw unseen outputs from another. Re-analysis of the merged scope may later publish an explicit completed replacement set.

### 19.2 Candidate retention versus usable result

Equal candidate sets can survive a merge while the selected component remains unresolved. Soft evidence rank/ties can choose deterministically. Incompatible concurrent hard pins require an explicit resolution/preference event naming the actions superseded. Conflict is a resolution result, not a destructive mutation of the losing hypothesis.

~~~mermaid
flowchart TD
    BASE["Shared head and assertion t1"] --> A["A: name health / preference PA"]
    BASE --> B["B: name hitPoints / preference PB"]
    A --> M["Merge head: both parents"]
    B --> M
    M --> H["Both name hypotheses retained"]
    M --> P["Concurrent preference conflict"]
    H --> R["New explicit choice / resolution"]
    P --> R
~~~

Apply support/owner/read-set validity per head. A branch not seeing an observed withdrawal remains unchanged. Merge/revert adds operations; it does not edit old events. Resource/key/schema namespaces must be compatible or an explicit import mapping is required.

## 20. RPC, source identity and frontend contracts

Retain existing selected methods. Add candidate-aware APIs with external stable references, expected snapshot/read-set and bounded pages:

~~~text
hypothesis/candidates(subject/address, kind, scope, snapshot, cursor, limit)
hypothesis/get(id, snapshot, summary/payload, maxBytes)
hypothesis/dependencies(id, ownership|premises|dependents, snapshot, budget, cursor)
hypothesis/explain(id, snapshot, context, maxDepth/maxItems/maxBytes)
function/candidatesAt(resource, space, address, snapshot, cursor)
function/select(subject, candidate, strength, expectedSnapshot, commandId)
function/decompile(candidate, snapshot, options)
dataflow/get(dfgId, snapshot, node/edge slice, budget, cursor)
dataflow/follow(sourceNodeRef, linkId, contextRef, snapshot, budget)
type/fields(subject/endpoint/NodeRef, context, snapshot, budget, cursor)
tag/locations(tagId, scope, snapshot, budget, cursor)
~~~

These are proposed methods, not a claim about today's RPC names. Command routes require idempotent command IDs and return commit/publication state, new snapshot/resolution and conflict diagnostics. Existing selected mutation methods translate at the authority cut.

Results include hypothesis and subject/owner IDs, SnapshotRef/ResolutionHypothesisId, exact graph/condition/context references, support/applicability axes, assessment policy/score semantics, selected status and completeness/precision. Never expose dense handles, bare pool condition IDs or a graph-local node without its graph ID.

Call navigation follows an exact target candidate/context and can show unresolved/external endpoints. A target graph is loaded separately under the same snapshot. Expired snapshots/cursors return an explicit error; the client can refresh rather than silently combine epochs.

Current integration points remain [RPC API](runtime/rpc/API.md), [function handlers](runtime/rpc/service/functions.cppm), [frontend contracts](../re-vscode/contracts/src/index.ts), [HighPcodeViewer](../re-vscode/webview/src/components/HighPcodeViewer.tsx), [highPcode helpers](../re-vscode/webview/src/lib/highPcode.ts) and [source selection](../re-vscode/extension/src/highPcodeSelection.ts). Backend owns semantic simplification, candidate filtering and bounded traversal; frontend owns display/layout of the returned slice and navigation state.

Canonical source URIs/cache identities include candidate and relevant graph/resolution fingerprints. Entry-only paths remain friendly selected aliases, updated with their source map and snapshot. Tests cover candidate switch, cross-function context, stale source edits and graph cursors, not just panel rendering.

## 21. Performance, scale, and operational limits

### 21.1 Targets to measure before committing representation

Establish baselines on representative small, medium and large binaries before selecting integer widths or default graph residency. Suggested first acceptance targets (not yet measured):

- H=1M hypotheses, D=1.5M sufficient recipes and P=4M premise references: target under 250 MB for the full hot registry/support/required-reference and primary-index budget of §5, including allocator/capacity slack; payloads, event pages and SQLite caches reported separately plus total RSS.
- Building claim ID and address indexes for 1M items: under 10 seconds on the supported developer machine class; stable repeated build hash/result.
- A local invalidation touching 10K recipes and only small affected components: target under 100 ms p95 warm, with atomic publication. Giant component splits have a separate size-sensitive benchmark and bounded staged completion.
- A 100K-node DFG with declared edge/provenance/effect counts persists/reloads in a provisional 2 seconds; a bounded slice of at most 10K nodes and 20K edges targets 100 ms p95 warm. Enforce a serialized response byte cap (initially 8 MiB, tunable), not node count alone.
- “Fields for parameter” query over a component of 10K nodes and 1K fields under 50 ms p95 warm; graph traversal returns budget-exceeded rather than exceeding configured response/time limit.
- Provisional project-open target: validated checkpoint plus a 100K-event suffix within 10 seconds on a declared baseline machine; report progress and benchmark full cold replay, blob validation and SQLite rebuild separately. Phase 0 approves/revises this measured target.
- One million claims appended in batches should not require copying all existing projection maps or doing one SQLite transaction per item.

These targets need environment definition and measurement. If MSVC allocator/table overhead exceeds budget, evaluate 32-bit dense slots, hot/cold metadata split, reverse CSR offload, and lazy indexes before switching to more complex compressed formats.

### 21.2 Avoid initially

- One allocation/shared_ptr/virtual dispatch per claim, graph node, edge or support.
- A vector of vectors for every NodeRef; duplicated parent+child HypothesisId vectors per claim when CSR plus derivation table suffices.
- Unbounded path conditions, storing full path strings, or materializing every possible flow path.
- One graph joining every function; one DFG update would dirty the entire program.
- Treating resolver score as probability without calibration and independence treatment.
- Replacing reversible SameType claims with authoritative union-find.
- Rebuilding the entire event log, project map, call graph or every generated C artifact after one local change.
- Reinterpreting current state snapshots as candidate alternatives.
- Putting graph JSON both in event payload and copied SQLite rows without content-addressed storage.
- Making entry address, source filename, or decompiler local IDs the only candidate/artifact identity.
- Publishing half-applied lifecycle state, or partial query slices without snapshot and completeness/precision metadata.

### 21.3 Startup, SQLite, threading and UI

Startup should load a checkpointed hot index, not eagerly materialize every cold DFG body. Candidate summaries, selected functions, type subjects, and reverse invalidation metadata are hot; full operation arrays and long evidence trails can be paged. Use one writer plus immutable read epochs first. SQLite WAL/batch policy and sync behavior must be benchmarked against the append-log recovery contract. The UI requests paged graph neighborhoods, not all graph data for the whole binary, and can cache by graph ID+version+slice key.

## 22. Staged migration with explicit authority gates

This plan changes no implementation. Every implementation slice updates owning source/module documentation, event/RPC schemas where changed, telemetry and meaningful tests. Preserve the core → services/runtime dependency boundaries from PROJECT_OVERVIEW.md: core owns portable hypothesis values/contracts, runtime owns stores/history/resolver publication, services own interpretation algorithms, and project composition wires them. No SQLite/thread-pool/native-decompiler dependency in core.

| Phase | Components / APIs / files | Compatibility and authority | Tests / exit gate | Main risk |
|---|---|---|---|---|
| 0. Verify source and baselines | Confirm inherited links in core/domain/contracts/events, runtime/project/analysis/projections/storage/RPC, services/analyzers/decompiler and sibling frontend; read actual AGENTS.md/CMake. Capture old replay, mutation persistence and artifact identity behavior. | No runtime switch. Preserve original legacy fixtures. | Reproducible baseline, identified process-local overlays and carving loss points; choose representative hardware/data and measured budgets. | This review has documents, not the actual checkout; do not treat inherited findings as newly verified. |
| 1. IDs, references and durable transaction seam | Resource interpretation/SubjectRef/HypothesisId/DerivationId, graph/pool boundary refs, versioned codecs, retained blob closure and batch commit/recovery in core/events and runtime/event_store/storage. | Old event bytes and singleton records remain readable; implicit main HistoryScope. | Canonical golden vectors/collision failure, missing blob, every commit crash point and idempotent retry. Gate: durable identities and logical batch atomicity specified and proven. | Durable key or recovery errors cannot be fixed by rebuilding SQLite. |
| 2. Shadow hypothesis core plus MVP resolver | Common registry, typed payload stores, required refs, support activation/withdrawal, pinned snapshots, query read sets and early local constrained resolution in runtime/projections. | Existing IProjectQuery still reads old state; resolve imported fixtures in shadow. | Alternate support versus exact owner, no self-support, coherent partial results, handles/compaction and replay parity. Gate: selected resolution is coherent before consumers migrate. | A registry without eligibility/resolution is insufficient to replace selected APIs. |
| 3. Deterministic legacy cut and durable write adapters | ProjectSession, ProjectionCoordinator, migration manifest, function/type/name/prototype imports; translate existing commands and initial user overlays. | Per-kind authority manifest. After switch, hypothesis events are that kind's sole writer; selected legacy state is derived. Continue other kinds explicitly in legacy mode. | Restart parity, migration interruption/resume, post-cut old RPC commands, no dual authoritative writer and no old revision becoming an alternative. Gate: one commit lane and no new RAM-only user knowledge for switched kinds. | Legacy promotion/commands can bypass the cut unless every writer is inventoried. |
| 4. First candidate-aware end-to-end slice | Capture discovery before AnalyzerContext rejects/carves; address/interval candidate indexes; candidate-by-ID decompilation/source/RPC; Parameter/Name/Prototype and field/layout user edit adapters. | Resolver-backed function_at/type export; friendly selected source aliases with exact candidate artifacts. Existing artifact-local edits are persisted against exact artifact refs until native DFG targeting exists. | Two same-entry/overlap candidates, independent source/CFG identities, body selection versus withdrawal, persisted user rename and coherent conflict hole. Gate: candidates coexist across reopen while old clients still work. | A wrapper around the final lossy legacy map cannot recover rejected candidates. |
| 5. CFG/native DFG and conservative memory foundation | core graph values, decompiler semantic exporter, matching High CFG/phi mapping, graph/effect blobs, machine ABI observations, DFG views and source remap. | highPcode/get adapts exact selected DFG to old DTO; old local annotations remain preserved/remap candidates. | Arity/width/opcode retention, phi predecessor, effect barriers, prototype assumptions, digest/NodeRef stability, cold reload and source map tests. Gate: semantics required by analyzers exist before simplification. | Optimized High P-Code may omit raw register/effect evidence. |
| 6. Interprocedural/context and guard foundation | CallTarget, ABI endpoint binding, matched call/return overlay, Condition IR/GuardSummary, bounded SCC summaries and edge-context APIs. | Existing called_functions is a selected direct-target view; endpoints work without prototypes. | Mixed register/stack ABI cases, unresolved target, two callers/no cross-return contamination, changed discriminator memory, loops/tail calls/recursion and budgets. Gate: context/effect uncertainty stays explicit. | Unmatched return or stale guard creates persuasive but false knowledge. |
| 7. SameType, fields and aggregate/prototype inference | Scoped reversible equality, stable subject-to-field indexes, StructRecovery/PrototypeInference, Parameter hypotheses and Resolution constraints. | Existing type/signature/header consumers read coherent selected hypotheses. | Type versus object/value counterexamples, component split, same semantic field with independent support, new-field read-set invalidation, nested pointer versus embedded member, width/layout conflict. Gate: fields-for-endpoint works without a known prototype and explains conditions. | False SameType can merge unrelated layouts across a binary. |
| 8. Semantic tags/materializers | Durable seeds, versioned directional rules, memory/endpoint flow, seed-dependency and tag-target index; promotion of referenced derived tags. | Display/query adapters include direct/derived and precision; no event per intermediate path. | Ammo COPY/ADD/CALL/RETURN, mixed phi origins, STORE/LOAD clobber, last-seed removal through loops, promotion/replay. Gate: useful long-range semantics with bounded storage and explanation. | Naive reachability/loop support retains unjustified tags. |
| 9. Conditional variants and remaining recovered declarations | Discriminator/variant layouts; convert remaining enum/global/symbol/type interpretations at their authority cuts; uncertain reference relations use common model where independently meaningful. | Final cutover checklist removes remaining recovered-semantic write islands. Deterministic binary/listing inputs remain versioned source artifacts. | Variant evidence versus uncertainty, enum/global alternatives, declaration/header/navigation replay and compatibility fixtures. Gate: recovered program knowledge has one common hypothesis lifecycle; no permanent second semantic truth. | Ontology expansion or treating deterministic listing details as millions of unnecessary hypotheses. |
| 10. Causal branches/worktrees/merge | History heads, visibility overlays, assertion-tag withdrawal, causal preference merge and explicit event exchange. | Legacy projects use implicit main head; storage worktree management is separate. | Assert/withdraw/new-support merges, conflicting pins, same event import twice, revert, replay under shuffled valid topological orders. Gate: alternatives and lifecycle intent survive merge deterministically. | Merely unioning candidates or ordering preferences by timestamp is incomplete. |
| 11. Measured scale and advanced solving | Checkpoint hydration/suffix replay, partial graph/registry residency, index compression if measured, component/global resolver policy and OO relations when independently justified. | Keep stable IDs/authority semantics; optimization does not change inference meanings. | Full RSS/disk/time reports, pinned-reader pressure, large component split, 1M/10M-shaped datasets, targeted regression suite. Gate: documented budgets met or revised with measured evidence. | Microbenchmarks can hide payload/event/SQLite costs. |

### 22.1 First usable slice and completion boundary

Complete phases 0–4 as a reviewable vertical slice: legacy state import, one second candidate at one entry, durable user selection/rename, coherent selected adapter, candidate-specific decompile/source and replay. Phase 2's resolver is minimal but real; advanced global optimization can wait. Native graph/semantic analyzers then consume that same model.

Do not claim candidate completeness from a lossy discovery adapter. Inventory every legacy write path before each kind's cut. Phase 9 completes the common recovered-knowledge authority goal; advanced class inheritance/global solving are extensions, not prerequisites for this first useful integration.

### 22.2 Migration risks and rollback

Until an authority cut, shadow data can be discarded/rebuilt. After new durable hypothesis events are written, rollback is a versioned reader/adapter operation preserving those bytes, not deleting events to make old code appear compatible. Keep explicit project schema/minimum-reader capability metadata. A binary that cannot read the new format fails clearly rather than writing a mixed history it misunderstands.

## 23. Hypothesis catalogue and storage policy

All rows use one common Hypothesis identity/support/assessment model. A “parent” below is qualified as required owner/reference or recipe input; it is not a universal mutable parent list. Cardinalities are workload estimates. Assessments are unscored/versioned heuristic by default, calibrated only with evidence; selected confidence is never automatically 1.

| Kind | Proposition / payload and why uncertain | Required references and recipe inputs | Identity / cardinality / lifecycle | Index and retention | Assessment / possible consolidation |
|---|---|---|---|---|---|
| Resource/DecodeInterpretationHypothesis | Byte mapping, architecture/mode or decode assumptions when alternatives exist | Retained resource bytes and loader/decoder config | Interpretation key; few per image; long lived | Resource scope; retained inputs | Versioned source/decoder assessment. Deterministic byte storage itself is an artifact, not one hypothesis per byte. |
| FunctionHypothesis | Entry/body/ownership interpretation | Exact resource interpretation; discovery recipes | Function subject + body/decode payload; few per entry, alternatives retained | Address/body interval hot; durable payload | Discovery support quality; distinct supports merge only equal interpretations. |
| FunctionCfgHypothesis | Decoded or high block/edge interpretation | Exact function; export/decode assumptions | Owner + representation/topology/export digest; few per function/version | Owner index; retained graph blob | Edge/predicate evidence. Local blocks/edges remain payload, not ontology. |
| FunctionDataFlowGraphHypothesis | SSA/data/effect interpretation with original provenance | Exact function/CFG/seed assumptions; export recipe | Owner + complete input/build/schema + graph digest; potentially many retained versions, lazy residency | Owner/version; retained immutable blob if durable | Confidence conditional on input assumptions. Unselected graph remains valid unless supports/required refs fail. |
| CallTargetHypothesis | One possible target interpretation at a call site | Exact call NodeRef and target function interpretation; target/effect evidence | Callsite + target + scope; potentially many indirect targets | Callsite/target reverse postings; durable meaningful target claims | No-target resolution remains unknown/effectful, not proof of no call. |
| ParameterHypothesis | Parameter belongs to exact function with interpreted logical/storage/type/name attributes | Exact function owner and endpoint/origin anchors | Owner + parameter subject + payload/scope; alternatives per parameter | Function/subject; durable imported/user/inferred declarations | One bundled assessment covers membership and attributes; split Name/Type when independent uncertainty is needed. |
| FunctionPrototypeHypothesis | Ordered parameter set, return/convention/variadic interpretation | Function, selected parameter hypotheses and ABI/type evidence | Exact function + normalized signature/member IDs + scope; few to many | Owner index; compact durable payload | Do not validate a signature solely from a DFG that assumed it. |
| SameTypeHypothesis | Scoped equality of a declared type level/representation | Stable type subjects or exact occurrence NodeRefs; sufficient equality proofs | Unordered subject pair + type level/qualifiers/scope; sparse edges | Subject adjacency; durable relation, components rebuildable | Neither SameObject/SameValue nor subtype/compatibility. Pair/group evidence stored without O(n²) complete graphs. |
| StructFieldHypothesis | Candidate member/bitfield/array-member interpretation on a stable type subject | Subject anchor, type refs; access/guard/equality recipes | Stable subject + normalized location/type/width/scope; many per type | Subject/offset postings; compact access supports | Do not identify by a component ID or treat all memory accesses as fields. |
| TypeAggregateHypothesis | Struct/class/union/variant layout and completeness interpretation | Field/type hypotheses and joining equality proofs/read set | Nominated root + membership/layout/scope; few layouts with shared chunks | Subject/layout; retained semantic payload | StructHypothesis is this kind with struct payload. Separate inheritance when independent semantics require it. |
| SemanticTagHypothesis | Meaning on a target and scope | Exact seed target; user/rule and directional/effect recipes | Target + tag + scope; seeds and useful/materialized targets | Sparse tag postings; seed durable, derived lazy or promoted | May/definite semantics explicit; user seed retained if orphaned. |
| NameHypothesis | Candidate name of function, parameter, field, local or global | Stable subject or exact artifact/NodeRef target | Subject/target + name bytes + scope; usually sparse alternatives | Subject/name postings; durable edits | Independent of body/layout whenever the subject anchor allows; remaps require evidence. |
| AssessmentHypothesis | Scored/supporting/contradicting opinion with provenance | Exact target and author/rule/evidence | Immutable assessment/action key; sparse or compact per support | Target lookup; durable material opinions | Separate belief from selection; correlated evidence groups retained. Can be embedded as compact support metadata when not independently addressed. |
| SelectionPreferenceHypothesis | User/policy instruction to prefer/pin/exclude | Target/subject and causal action scope | Action + target/subject/scope; sparse | Subject/head preference overlay; durable | Preference strength is not calibrated belief. Distinct concurrent actions cannot be deduplicated by chosen value alone. |
| ResolutionHypothesis | Coherent selected interpretation with unresolved holes under a policy | Selected IDs, preferences, constraints and candidate/read sets | Domain/component + result/policy/read-set digest; structural sharing | Resolution view/cache; promote when retained/referenced | Derived inferred choice remains hypothetical; deterministic rendering is just a view. |
| Enum / GlobalVariableHypothesis (later coverage) | Recovered enum/member/value or global storage/type interpretation | Resource/subject/type/name evidence | Stable declaration subject + payload/scope; alternatives retained | Existing data-type/global query adapters and typed indexes | Reuse Name/TypeAggregate where sufficient; add kinds only for independent lifecycle/selection. |
| Class / InheritanceHypothesis (deferred) | OO ownership/base relation beyond conditional field sets | Vtable, adjustment, call/type/layout evidence | Exact subjects/relation interpretation; uncertainty often high | Later typed store with common lifecycle | Initial class-like layout can use TypeAggregate; inheritance needs its own supported relation. |

Do not add an independent StructAccessSummary/Condition/Context hypothesis kind merely to cache postings or intern deterministic expressions. If a summary is independently uncertain and externally referenced, represent its semantic conclusion with the common model; otherwise it is typed materialization data.

## 24. Illustrative C++23 contracts and physical graph data

These are interface sketches, not compiled production code. Project types such as Address, ResourceInterpretationId, SubjectRef, SnapshotRef, ScopeRef, Page, Result, Budget and ArtifactRef are abbreviated. Public values below are not the per-hypothesis hot layout estimate; implementation uses the SoA/page representation of §5. Core holds portable values/contracts; concrete stores/leases/commit coordination live in runtime.

~~~cpp
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace recode::hypothesis {

// Strongly typed IDs prevent confusing a subject, proof recipe and hypothesis.
template<class Tag>
struct StableId128 { std::array<std::byte, 16> bytes; };
using HypothesisId = StableId128<struct HypothesisTag>;
using DerivationId = StableId128<struct DerivationTag>;
using ConditionRef = StableId128<struct ConditionTag>;
using ContextRef = StableId128<struct ContextTag>;
struct Digest256 { std::array<std::byte, 32> bytes; };

// Ephemeral handle: only valid under the view that owns store_epoch.
struct HypothesisHandle {
    std::uint32_t slot;
    std::uint32_t generation;
    std::uint64_t store_epoch;
};

enum class HypothesisKind : std::uint16_t {
    resource_interpretation, function, cfg, data_flow_graph, call_target,
    parameter, prototype, same_type, struct_field, type_aggregate,
    semantic_tag, name, assessment, preference, resolution
};

// Immutable logical metadata. No mutable confidence, branch or selected flag.
struct HypothesisMetadata {
    HypothesisId id;
    HypothesisKind kind;
    SubjectRef subject;
    ScopeRef applicability;
    ArtifactRef payload;
    RequiredReferenceRange required_refs;
};

// Separate snapshot columns; rebuilt from visible assertion/withdrawal events.
struct HypothesisSnapshotState {
    std::uint32_t live_sufficient_support_count;
    std::uint32_t applicability_flags; // supported/stale/orphaned/contested axes
    AssessmentSummaryRef assessment;
};

// Exactly one recipe has AND premises; several recipes supply OR support.
// Pool slots are physical references under a pinned view, never event IDs.
struct SupportRow {
    DerivationId id;
    std::uint32_t output_slot;
    std::uint32_t rule_provenance_slot;
    std::uint32_t scope_slot;
    std::uint32_t immutable_flags;
};
// premise_offsets[D+1], premise_slots[P], premise_roles[P] and the reverse
// premise->support CSR are separate columns, plus paged online deltas.

struct NodeId { std::uint32_t value; };
struct EdgeId { std::uint32_t value; };
struct NodeRef { HypothesisId dfg_id; NodeId node; };
struct GraphBlockRef { HypothesisId cfg_id; std::uint32_t block; };

enum class GuardPrecision : std::uint8_t { exact, overapproximation, unknown };
struct GuardSummary {
    std::optional<ConditionRef> expression;
    ContextRef context;
    GuardPrecision precision;
    ReasonSetRef reasons;
};

// Pool IDs below are graph local. Access width belongs to the observation.
struct MemoryExpr {
    NodeId base;
    std::int64_t displacement;
    std::uint32_t index_term_begin;
    std::uint32_t residual_expression;
    std::uint32_t address_space_slot;
    std::uint16_t index_term_count;
    std::uint16_t pointer_bits;
};
struct IndexTerm { NodeId value; std::int64_t scale; };
struct AccessObservation {
    NodeId operation;
    std::uint32_t memory_expr;
    std::uint32_t access_bits;
    BitRangeRef range;
    MemoryEffectRef effect;
};

enum class EdgeKind : std::uint8_t { use, definition, phi_input, effect };
struct DataFlowEdge {
    NodeId source;
    NodeId target;
    std::uint16_t operand_ordinal;
    EdgeKind kind;
    std::uint8_t flags;
    std::uint32_t phi_predecessor_edge; // invalid sentinel unless phi_input
};

// Borrowed arrays are usable only while the owning graph ArtifactLease lives.
struct FunctionDataFlowGraphView {
    HypothesisId id;
    HypothesisId function_id;
    HypothesisId matching_cfg_id;
    Digest256 payload_digest;
    std::uint32_t schema_version;
    std::span<const std::uint8_t> node_kinds;
    std::span<const std::uint16_t> opcodes;
    std::span<const std::uint32_t> widths;
    std::span<const DataFlowEdge> edges;
    std::span<const std::uint32_t> input_offsets; // N+1
    std::span<const EdgeId> input_edges;
    std::span<const std::uint32_t> use_offsets;   // N+1
    std::span<const EdgeId> use_edges;
    ConstantTableView constants;
    NodeProvenanceView provenance;
    EndpointTableView abi_endpoints;
    MemoryEffectsView effects;
};

// Ownership is part of the parameter proposition and a mandatory reference.
struct ParameterPayloadView {
    HypothesisId owner_function;
    SubjectRef parameter_subject;
    std::span<const StoragePiece> storage;
    TypeSubjectRef interpreted_type;
    std::optional<NameRef> bundled_name;
    ScopeRef scope;
};

// SameType states type equality, with the correct type level and guard.
struct SameTypePayload {
    TypeOccurrenceRef left;
    TypeOccurrenceRef right;
    TypeLevel level;
    ScopeRef scope;
};

// Runtime read view owns SnapshotLease; pages copy summaries for RPC safety.
class HypothesisReadView {
public:
    auto snapshot() const -> SnapshotRef;
    auto functions_at(ResourceInterpretationId, Address, Cursor, Budget) const
        -> Result<Page<FunctionCandidateSummary>>;
    auto owned_children(HypothesisId, HypothesisKind, Cursor, Budget) const
        -> Result<Page<HypothesisSummary>>;
    auto support_recipes(HypothesisId, Cursor, Budget) const
        -> Result<Page<SupportSummary>>;
    auto dependent_recipes(HypothesisId, Cursor, Budget) const
        -> Result<Page<SupportSummary>>;
    auto graph(HypothesisId) const
        -> Result<ArtifactLease<FunctionDataFlowGraphView>>;
    auto related_types(TypeOccurrenceRef, QueryContext, Cursor, Budget) const
        -> Result<Page<ConditionalTypeAssociation>>;
    auto fields(ValueOrEndpointRef, QueryContext, Cursor, Budget) const
        -> Result<Page<FieldCandidateSummary>>;
    auto explain(HypothesisId, QueryContext, Cursor, Budget) const
        -> Result<Page<ProvenanceRecord>>;
};

// Infeasible candidate components become explicit holes/conflicts in a valid
// partial resolution. Result errors are malformed inputs or operational failure.
class ProgramResolver {
public:
    auto resolve(const HypothesisReadView&, const ResolverPolicy&) const
        -> Result<ResolutionMaterialization>;
};

// Only the project writer can publish proposals. It validates relevant read
// sets, stores required blobs and atomically commits one history batch.
class HypothesisCommitLane {
public:
    auto publish(const ProposalBatch&, const ExpectedReadSet&, CommandId)
        -> CommitResult;
};
} // namespace recode::hypothesis
~~~

Common read operations use the same pinned view:

~~~cpp
// Illustrative inside a callback holding the owning SnapshotLease.
auto candidates = view.functions_at(resource, address, cursor, budget);
auto fields = view.fields(abi_endpoint_or_node, context, cursor, budget);
auto relation_routes = view.related_types(type_occurrence, context, cursor, budget);
auto proof_page = view.explain(requested_hypothesis, context, cursor, budget);
// Inspect Result and page completeness; an empty/conflicted result is valid.
~~~

Store internals never expose unpinned spans to RPC, long-lived tasks or callers that can outlive the view. Serialized payloads use canonical IDs/content references, not SupportRow pool slots. Typed repositories implement the same central required-reference/lifecycle contract; they cannot independently free dependent payloads or publish a second semantic authority.

## 25. Meaningful implementation validation

This review validates document consistency only; repository builds/tests have not been run. The following are future implementation contracts and gates.

### 25.1 Identity, ownership and lifecycle

- Canonical key vectors survive restart/platform codec use; shuffled unordered evidence does not change identity, ordered phi/ABI operands do. Forced digest collision fails rather than merges/suffixes a key nondeterministically.
- A component merge/split or field rename does not change unrelated stable subject IDs. Parameter hypotheses have exact function ownership. Recursive type references do not produce recursive hashes.
- Repeating an analyzer run produces the same hypotheses/support recipes and no score inflation. Independent evidence adds a distinct support.
- (A AND B) OR C validity survives losing A when C is sufficient; losing a required owner/DFG makes its exact child inapplicable despite another unrelated recipe.
- Changing selected F1→F2 leaves supported F1/DFG1 alive. Last-support withdrawal, explicit exclusion, cache eviction and supersession policy have different tested consequences.
- Handles fail after generation/store replacement; pinned old snapshots retain their own arrays through compaction.
- Cyclic tag/type summary evidence loses applicability after its last external seed; no self-support.

### 25.2 DFG, conditions, type relations and semantics

- Round-trip graph edge kind/ordinal, repeated operands, exact widths/large constants, opcode effects, source mappings and High CFG phi predecessor identity.
- COPY versus CAST/truncation/extension, INDIRECT/CALLOTHER effects, memory alias/may-clobber and byte-range/partial STORE→LOAD cases.
- Prototype-seeded High P-Code cannot prove absence of raw ABI evidence or validate its assumed prototype without independent input.
- Matching call/return with two callers, target alternatives, external calls, tail calls, recursion and bounded context widening.
- Exact/overapproximate/unknown guards remain distinct; OR joins, loops, phi contexts and changed discriminator loads do not become unconditional facts.
- SameType on different objects can be valid; equal values, compatible/subtype types, pointer versus pointee, interior pointer arithmetic and casts are counterexamples to automatic equality.
- Relation withdrawal splits affected components; no cross-context unconditional merge.
- Fields deduplicate only on stable subject/payload/scope; widths, bitfields, arrays/vector spans and nested pointer versus embedded member remain alternatives.
- Discriminated variant requires proven applicable guards/evidence, not merely two competing types at one offset.
- Ammo seed covers configured COPY/ADD/CALL/RETURN and justified memory links; may/must and conditions survive mixed phi routes.

### 25.3 History, commits, migration and user edits

- Byte-for-byte retained old event decoding and deterministic current-state import; revisions are not simultaneous candidates.
- Migration resumes or remains unexposed after interruption. Post-cut legacy commands/analyzers use exactly one write authority for each kind.
- Crash/fault injection before/after blob rename, partial event batch, commit marker, log flush, SQLite/checkpoint and notification. A complete committed batch survives; an incomplete batch does not become visible.
- SQLite deletion/rebuild and historical DFG reopen work with retained payloads; missing authoritative payload is explicit corruption, not silent current-tool regeneration.
- Idempotent retry after lost acknowledgment/projection-behind does not duplicate an action.
- Fresh replay, checkpoint suffix and rebuild produce equal IDs, branch support/applicability, resolution choices/conflicts and selected API results.
- Durable function/type/parameter/local edits survive reopen and analyzer rerun; stale source targeting/remap ambiguity is detected.
- Atomic user override creates a compatible aggregate and keeps automatic alternatives queryable.
- Adding a new field/call target changes an aggregate/resolution read set even when old positive premises remain supported.
- Incomplete/cancelled analyzer replacement preserves its prior completed output set.

### 25.4 Branch, RPC and frontend integration

- Same event imported twice is idempotent; shared assertion withdrawal, concurrent new support and explicit reactivation follow §19.
- Concurrent exclusive hard pins yield conflict; a later causal choice resolves named actions and preserves losing candidates.
- Valid topological replay orders yield equal branch semantics; no timestamp precedence.
- Candidate-specific source URIs, exact graph navigation/context, paged cursors, snapshot expiry and partial-resolution holes are reflected in RPC and frontend contracts.
- Existing selected-query/type/header/decompilation fixtures pass unless an intentional contract change is documented; candidate alternatives do not overwrite each other.

### 25.5 Stress and test ownership

Use H=1M, D=1.5M, P=4M plus mandatory-reference edges, realistic payload/string ratios and sparse branch overrides. Report compiler/build, baseline hardware, distribution, cache state, p50/p95/p99, total RSS, subsystem allocations and disk. Include no-op reruns, new-candidate deltas, 10K-recipe invalidation, a giant bridge-component split, old pinned readers, 100K-node graph and checkpoint+100K-event replay. Measure the provisional gates in §21 rather than presenting them as achieved.

Expected source ownership: portable codecs/IDs/graphs in [core tests](core/tests/domain_tests.cppm) and [event codec tests](core/tests/event_codec_tests.cppm); concrete stores/commit/recovery in [runtime tests](runtime/tests/runtime_tests.cppm); migration/user commands in [project tests](runtime/project/tests/project_tests.cppm); history parity in [replay](tests/replay/replay_tests.cppm); semantic export in [decompiler tests](services/decompiler/tests); candidate/source contracts in [RPC integration](runtime/rpc/tests/backend_service_integration_tests.cppm). Reuse existing report generation in [integration tests](tests/integration/README.md) and documented report fixtures instead of creating a competing harness.

Frontend tests belong with [High P-Code helpers](../re-vscode/webview/tests/highPcode.test.ts) and extension navigation/selection tests. Confirm paths in phase 0. Follow the repository's supported focused build wrappers during implementation and its required final checks; no test success is claimed by this architecture review.

## 26. Decisions to ratify, deferred work and dangerous assumptions

### 26.1 Before the first durable hypothesis event

The review resolves the conceptual choices; implementation must ratify concrete codecs/adapters, not reopen the entire model by default:

1. **IDs and canonical bytes:** freeze 128-bit hypothesis namespace, full payload digest, collision failure, key schema and address/condition/context serialization (§4).
2. **Required references and support rules:** codify ownership, scope sufficiency, assertion activation/withdrawal and OR-of-AND validity, including no self-support (§3).
3. **Durability protocol:** choose batch framing/marker and Windows flush/rename implementation; retain payload closure and define committed/projection-behind retry semantics (§16).
4. **Authority cut:** inventory real writers/process-local overlays; choose per-kind migration head, mapping manifest, old-reader behavior and command translators (§§16, 22).
5. **DFG export:** verify actual provenance/High CFG/phi/machine endpoint/effect availability and implement unknowns where missing (§9). Review the inherited source links.
6. **MVP resolution:** approve hard constraints and conflict-hole behavior for current consumers; install it before switching reads (§17).
7. **Query dependencies and producer replacement:** freeze semantic read-set/partition keys and completed-run publication semantics (§14).

Full CFG guard and occurrence integration can wait. Current durable condition summaries describe the exact native branch-value expression only, keep polarity flags untouched, and remain children of their owning DFG; do not emit path feasibility or field-presence conclusions until route semantics are implemented.

### 26.2 After a working vertical slice

Measure context/disjunction defaults, graph residency, score correlation/calibration needs, large component split cost and exact signature/effect capabilities. Implement richer variants/class inheritance/global solving when concrete evidence/consumers need them. Extend remaining recovered declarations under explicit authority cuts; avoid permanent legacy semantic islands.

MVP retains durable referenced graph bytes. A future reproducible-tool archive can permit more aggressive payload reclamation, but must preserve exact historical NodeRefs/content. User source remapping remains checked and may be ambiguous.

### 26.3 Safe later optimizations

Flat-map/CSR/page implementation, hot/cold index placement, compressed postings/bitmaps, slab size, graph compression, checkpoint hydration and parallel worker policies may change without changing semantic IDs. An ID algorithm/width or applicability/support rule change is a schema migration, not this category.

### 26.4 Ranked failure modes

| Dangerous assumption | Failure | Required guard |
|---|---|---|
| Hypothesis ownership is just one optional proof edge | A graph/parameter survives without the exact owner that gives it meaning | Separate mandatory refs from alternate sufficient recipes. |
| Mutable component ID is a durable type subject | Splits/merges rewrite identity or conflate unrelated interpretations | Stable subjects; component labels are disposable indexes. |
| Selected means supported; unselected means deleted | Normal exploration destroys alternate graphs and user knowledge | Separate eligibility, resolution and residency. |
| Any SameType route proves the same object/value | Incorrect field/type collection and alias/tag flow | Exact scoped type level; separate occurrence/provenance. |
| Scalar SSA supplies memory flow | A load inherits a value despite aliasing/clobber | Conservative reaching effects, ranges and unknown barriers. |
| Shared callee nodes allow arbitrary return traversal | A tag/condition from caller A returns into B | Matched call context, finite summaries and precision flags. |
| A caller guard describes every later callee load | Mutated discriminator becomes stale evidence | Exact binding and memory-version/effect reasoning. |
| Unknown guard equals unconditional True | False variants, contradictions or unconditional field inference | Boolean expression plus separate precision; only proven disjointness. |
| All semantic results may disappear as caches | Durable annotations point at unrecoverable hypotheses/graphs | Promotion before durable references; retained payload closure. |
| Positive parents capture every analyzer input | New fields/targets leave “current complete” aggregates unchanged | Enumeration/negative partition dependencies. |
| Cancellation may retract incomplete output sets | A failed run removes good prior knowledge | Retire previous producer assertions only on completed publication. |
| A durable frame implies an atomic multi-event command | Partial overrides/migration appear after a crash | Committed batch marker/count/digest and fault injection. |
| SQLite rollback rolls back the event history | Ack/retry duplicates durable edits | Committed-but-projection-behind and stable command IDs. |
| Merging hypotheses alone merges lifecycle/intent | Withdrawn support or concurrent pins resurrect/disappear | Observed assertion tags and explicit causal preference conflict. |
| Hash index costs only a slot | Project exceeds RAM budget despite compact headers | Full-key/load-factor/recipe/edge/cold-cache accounting and total RSS. |
| Documentation proves the exact current source path | Implementation starts from stale assumptions | Verify inherited source/AGENTS/CMake links in phase 0. |

## 27. Worked use cases and acceptance traces

These are proposed behavior traces, not implemented behavior. Every durable step uses the common commit protocol; every query names a snapshot and reports scope/precision.

### A. Two functions at the same address

1. Retained resource interpretation R/ram contains entry E=0x140001000. Stable function subject T=(R,ram,E) groups alternatives without claiming the function is real.
2. Discovery recipe d1 asserts F1 with body [E,E+0x80); independent recipe d2 asserts F2 with body [E,E+0xc0). Canonical IDs differ by body/decode interpretation, not timestamps. An equal second discovery of F1 adds support to F1, not F3.
3. Address postings contain T→{F1,F2}. Interval postings retain overlapping candidates. CFG G1/DFG D1 have required owner F1; G2/D2 have required owner F2. Graph payloads and node IDs are exact version scoped.
4. Resolver produces resolution Q1 selecting F1 under policy P. Compatibility function_at(E) returns F1's materialized FunctionSnapshot; candidate RPC returns both, their support states, selected ID and SnapshotRef. An unresolved hard-pin conflict instead yields a hole with diagnostics.
5. Decompile-by-F2 uses F2, its input type/prototype/effect assumptions and candidate-specific artifact URI even while Q1 selects F1. Its result cannot overwrite F1's source map/DFG. Legacy address requests use Q1; explicit stale entity/candidate requests fail instead of quietly resolving by entry.
6. Selecting F2 creates Q2 and updates the selected alias. F1/D1 remain supported and inspectable. Withdrawing d1's last activation later makes F1 inapplicable in that branch, and required-owner closure makes G1/D1 inapplicable. F2 is unaffected.
7. History and retained D1 payload remain available; RAM pages/cache copies can be evicted after leases expire. An older snapshot or branch can still explain/inspect F1 with its exact nodes. Close/reopen reproduces candidate IDs and current/historical resolution behavior.

### B. Structure reconstruction from many functions

1. X reads p+0x20, Y writes q+0x30, Z reads r+0x40. Their exact DFGs retain address versus loaded/stored value and MemoryExpr/AccessObservation. No field type is inferred merely from a numeric offset.
2. Nominate stable recovery subjects TX/TY/TZ for the pointee interpretations of each input endpoint/value. They are independent of current SameType component representatives.
3. Sufficient call/type evidence asserts scoped SameType relations RX,Y and RY,Z at the pointee level. Distinct object instances can share a type. If the evidence establishes only compatibility or a conditional association, the query keeps that weaker/scoped result.
4. Access rules assert HX(TX,+0x20), HY(TY,+0x30), HZ(TZ,+0x40), each with width/type candidates, guard and compact origin supports. A repeated X run is idempotent; another exact-scope X access adds support.
5. A context-compatible component view joins TX/TY/TZ. StructRecovery on nominated root TX creates S1 referencing HX/HY/HZ and exact relation proofs plus the field/relation enumeration fingerprint. It does not reparent every field onto a mutable component ID. Alternative width/type choices create S2.
6. Resolver chooses an admissible S1 and produces Q; header generation derives DataTypeDescriptor/C struct from it, inserting presentation padding. Unsupported overlap is shown as alternatives/conflict, not an invented union.
7. Fast query: ABI endpoint or requested parameter → pointee subject → component/scoped route cache → stable-subject field postings → support/guard filter → offset-sorted copied page. No prototype prerequisite or full-binary scan. Provenance pages link back to graph operations.
8. If Y's DFG loses applicability, HY survives only if it has another sufficient recipe. Exact S1 loses validity if a required constituent/relation disappears. If a new H4 is added while old fields remain valid, its enumeration dependency schedules a new complete aggregate; S1 can remain an incomplete candidate only if that is what it asserted.

### C. Caller-dependent discriminator

Use the exact example family:

~~~cpp
if (x->type == 1)
    Foo(x);
if (x->type == 2)
    Foo(x);

void Foo(void* x) {
    // Accesses may be common or guarded; no known prototype is required.
}
~~~

1. Caller DFG/CFG exports the discriminator LOADs, comparisons, true edges and two call sites C1/C2. Guard g1 names the actual first observed value, and g2 the actual second observation; text “x->type” alone is not a stable value identity.
2. Call target hypotheses link each site to exact Foo candidate F. ABI evidence binds the caller argument to Foo's provisional input endpoint; Foo need not have a Parameter/PrototypeHypothesis yet. Contexts K1/K2 preserve callsite, target and formal object binding.
3. Inside Foo, one static entry value can be reached as occurrence (node,K1,g1) or (node,K2,g2). No global node.under_condition field is set. SameType relates the relevant pointee interpretations under those scopes without claiming the two callers share an object.
4. A Foo LOAD at +0x20 has its local guard plus inherited entry context. A conditional field hypothesis retains that complete scope; a common unconditional LOAD can be supported in both contexts. It does not by itself become “member only of variant 1”.
5. Guard substitution across the boundary requires an object binding and valid memory effects. If Foo or another intervening effect can change type, the entry observation cannot prove a later discriminator load has the same value. In this sequential example, the first Foo call may also change the value tested by the second if.
6. A variant analyzer can propose layouts A/B only when evidence actually differentiates the layouts and guards are proved mutually exclusive on the same bound discriminator/memory version. Equal offsets/types observed under both contexts can support common fields. Unknown/mutated guards retain conditional/may knowledge.
7. Querying Foo's field candidates with K1 versus K2 returns separate route/guard precision; they are not inherently contradictory. Following RETURN uses the matching C1/C2 context. The UI can display provenance and navigate back to the exact call site.

### D. MULTIEQUAL and conditional origins

1. Matching High CFG has predecessor edges e1/e2. MULTIEQUAL v3 has operand 0=v1/e1 under c1 and operand 1=v2/e2 under c2. Edge records preserve operand ordinal and predecessor, even if a display reorders nodes.
2. A provenance query reaches states (v1,e1,c1,K1) and (v2,e2,c2,K2), not one unconditional merged origin. A loop-carried operand has its own edge and bounded summary.
3. If v1/v2 have different pointee interpretations, a LOAD via v3+0x20 emits separate scoped field candidates or may-related evidence. It cannot unconditionally union their types into one SameType component.
4. If both routes prove the same proposition under the same declared scope, its supports can deduplicate at the hypothesis level. Combining C1/C2 into a weaker guard produces a new explicitly justified scoped hypothesis. A path query may show c1 OR c2 while preserving which operand each term selects.
5. A tag on v1 alone makes a downstream v3 association conditional/may-tag. A definite tag requires evidence on every feasible incoming route. Unsupported predecessor mapping or widening remains unknown/overapproximate.
6. Withdrawal of one route's only support recomputes associated semantic outputs; remaining route evidence survives. Exact graph topology stays immutable. Round-trip export tests verify the e1/e2 mapping rather than infer it from input display order.

### E. Nested fields: pointer indirection versus embedded member

1. In p2 = *(p1+0x20), retain the first LOAD output p2. In p3 = *(p2+0x8), the second address base is that exact value (or a justified transparent copy), not an unrelated p1+0x28 expression.
2. Pointer-width/usage evidence proposes HA: TypeA field at +0x20 has type TypeB*. HB interprets TypeB's field at +0x8 as TypeC* or another value. The type graph bridge is HA's pointee subject bound to the subject observed through p2.
3. Different object types can coexist; an integer handle alternative for p2 remains until dereference/type evidence selects a pointer interpretation. Nested aggregation cites the bridge and effects, not coincident offsets.
4. Contrast the genuinely embedded access p2 = p1+0x20; there is no pointer LOAD. Its address relation can justify an embedded/interior member interpretation if supporting type/layout evidence exists.
5. Recursive TypeA→TypeA* references name a stable subject. No struct→field→same struct hash cycle is introduced. Retracting the pointer bridge makes only aggregates/relations depending on that interpretation stale; original observations and other alternatives remain.

### F. Ammo tag across operations and functions

1. Persist T0=Tag(A:v1,Ammo,scope) with exact DFG target and user support u0. Seed identity, scope and assessment are distinct from a pin/preference.
2. A versioned COPY rule propagates to A:v2. A quantity-preserving ADD-constant rule propagates to A:v3=Ammo+10 with explicit rule/width/guard. A comparison or unrelated mask need not preserve Ammo.
3. Callsite C has target hypothesis F and endpoint link L. Matched context K carries the tag to F's input. A second caller with untagged input does not become tagged just because both use the same static callee node.
4. Callee arithmetic/RETURN propagates only under valid rule, target/ABI/effect evidence; the return route leads back to C's result. LOAD/STORE routes require a reaching-write/alias proof; unknown clobber produces may/unknown instead of definite transfer.
5. The materializer exposes derived tag hypotheses and sparse tag-target postings. Intermediate walks/path strings are not all durable events. A meaningful externally retained occurrence Tn is promoted with support/payload closure before a user edit references it.
6. Find Ammo reads the snapshot-scoped postings, returning direct/derived, target, route, guard precision and completeness. Loading unprocessed cold graph partitions can continue in background.
7. Removing u0's activation removes results whose only external seed was T0, including cyclic reachability. Another independent seed can keep an equal scoped tag supported. A missing target graph or rule input makes a current association orphaned/stale; user seed intent and retained historical target survive.

### G. Additive user structure override and merge

1. Automatic A1=(T,+0x20,uint32) and A2=(T,+0x24,uint32) remain immutable supported fields. Aggregate S_auto references both.
2. At expected snapshot Q, the user command creates U1=(T,+0x20,uint64), compatible aggregate S_user including other preserved fields, and a selection preference. Publish them in one logically committed batch with the exact expected field/read set.
3. Resolver validates S_user's storage/layout and selects it. A1/A2 are unselected where incompatible, not retracted. Source/header and selected type APIs all reference the same new resolution.
4. An analyzer rerun cannot retire the user support. Removing the preference leaves U1 as a candidate; excluding/withdrawing it is a separate recorded action.
5. Branch B can publish a competing field/layout/name and preference. Merge retains both layouts/supports. Compatible soft choices can resolve deterministically; conflicting hard pins create a component conflict, leaving unrelated project selections usable.
6. A later explicit resolution action supersedes the named conflicting preferences. Losing fields/layouts remain available in history/candidate queries. No C union is inferred merely because two incompatible layouts survived merge.

~~~mermaid
flowchart TD
    A1["Automatic +0x20 uint32"] --> SA["Automatic aggregate"]
    A2["Automatic +0x24 uint32"] --> SA
    U["User +0x20 uint64"] --> SU["User aggregate"]
    SA --> R["Coherent resolver"]
    SU --> R
    P["User preference"] --> R
    R --> S["Selected user aggregate; alternatives retained"]
~~~

### H. Withdrawal, stale descendants and physical eviction

1. Current history head has F supported by discovery activation t1; D requires F; field H has recipes dD from D and dOther from another graph; aggregate S requires H and relation R.
2. Withdraw observed t1. If F has another live discovery activation, F/D remain applicable. Otherwise F becomes stale and D fails its required-owner check. A second D-export recipe cannot substitute a different F.
3. Reverse recipe/mandatory-reference indexes stage closure. dD becomes invalid; dOther keeps H supported if it proves the same payload/scope. If no sufficient H support remains, H and exact S become stale. A different valid aggregate may be resolved.
4. A large cascade is processed privately. Until complete, queries retain their last consistent head and catching-up status. Publication never exposes new F withdrawal with old descendants labelled current.
5. Field/component/tag/selected cache invalidation follows changed IDs and partition versions. Replaying the recorded withdrawal yields equal applicability and resolution, without executing new analysis.
6. Evict D's loaded pages/source render copies after leases expire. Retain its authoritative graph bytes while history/annotations reference them. An old snapshot/branch that does not see t1's withdrawal can still inspect D.
7. Reactivating support is a new assertion action t2, not retransmission of t1. It may restore F/D applicability and schedules affected summaries; branch merge respects observed activation/withdrawal rules.

### I. New field with no retracted parent

1. S1 asserted a complete layout for subject T from HX/HY and recorded field-partition fingerprint f1.
2. A new valid HZ appears at +0x40. HX/HY remain supported, so positive-parent invalidation alone would miss this change.
3. Partition fingerprint changes to f2. The read-set index marks S1's completeness/current-resolution recipe stale and schedules StructRecovery on T only.
4. The completed run publishes S2={HX,HY,HZ} and retires only its previous producer assertion set for T. A cancelled run preserves S1's old completed publication, with its applicability/read-set status explicit until catch-up.
5. Candidate queries can still explain historical S1; selected current output does not silently call the old complete layout current. An independently asserted partial S1 can remain a valid partial alternative.

### J. Commit failure and deterministic replay

1. A command proposes F2, a graph reference and preference. Required blobs are durable before any committed event names them.
2. A crash before the batch commit marker leaves an uncommitted tail; none of the command's hypotheses/preferences becomes visible. Unreferenced prepared blobs may be collected later.
3. A crash after durable commit but before SQLite/epoch publication leaves a committed batch. On recovery, replay catches up and publishes the whole result. The client retry with the same command ID returns that recorded outcome.
4. A missing committed retained blob is an explicit integrity failure. Re-running today's decompiler is not a substitute for the recorded historical graph.
5. Fault tests compare IDs, support activation, required-reference closure, conflicts and selected query results across fresh replay, suffix replay and SQLite rebuild.

## Implementation progress addendum — 2026-10-05

The native publisher adds typed `CallTargetHypothesis.v1` relations for a direct call only when raw CALL and High target operand zero corroborate one complete constant in the caller's code space and exact body candidates already exist at that same-resource entry. The proposition requires the caller body, caller DFG, and one target body; runtime registration and replay revalidate the callsite, graph row, constant bytes, candidate subject, scope, and target entry. Same-entry alternatives remain separate and target graphs stay lazy. CandidateGet reports the relation count and ordinary hypothesis ownership/get APIs expose each immutable record. **At this 2026-10-05 checkpoint**, computed/indirect targets and direct calls without a currently known body remained unresolved. The later bounded indirect-constant slice is recorded in INC-40 and the 2026-10-09 checkpoint below. A later 2026-10-05 follow-up adds bounded relinking when a target-body graph is published: the publisher pages previously supported call-target dependents, combines each with the exact newly published target DFG, and emits endpoint hypotheses in the same graph/support batch when the ABI evidence is complete. This does not trigger a callee decompilation. ABI return endpoints, matched contexts, type-preservation/SameType inference, and the F10 field query remain pending.

Partial F10 update (2026-10-05): [`core/domain/abi_call_endpoints.cppm`](../../core/domain/abi_call_endpoints.cppm) derives bounded ABI-only may-bindings from a supported direct-call target, caller call-argument High-use candidates, and callee entry High-use candidates. Both sides must retain a complete, equal convention profile and the same logical ordinal, value class, exact register slot, and intersecting byte evidence. It preserves surviving SSA-use alternatives, marks legacy or budget-limited graphs incomplete, and suppresses partial rows when comparison work exceeds its cap. Canonical `AbiCallEndpointBindingHypothesis.v1` records preserve the exact call-target, caller/callee body, and caller/callee DFG IDs. Publication derives them when the target DFG is in the pinned project view; when a target-body DFG is newly published, a bounded dependent scan re-evaluates earlier supported direct-call targets against that exact graph. Store and pre-append validation rederive every row against both exact graph payloads, and generic DFG dependency/get APIs plus CandidateGet expose the records. Project coverage verifies both later-graph branches: a missing ABI profile remains explicitly incomplete and produces no endpoint, while a real loaded Windows x64 profile derives an exact RCX-to-entry endpoint, publishes it with the callee graph, and preserves its eligibility and payload after replay. This remains ABI may-binding only: it makes no SameType, source-parameter, return, or same-object claim. Return/context modeling, type-preservation evidence, and F10 field queries remain open.

Return-endpoint implementation update (2026-10-05; supersedes the earlier note that ABI return endpoints were wholly pending): `AbiCallReturnEndpointBindingHypothesis.v1` now links a caller High CALL output to exact callee High RETURN inputs only when both map to the same complete ABI return-register slot and the raw Low-Pcode RETURN observation confirms that return site. Exact raw/High site, operation, value, profile slot, shared storage bytes, call target, bodies, and DFG owners are retained; store and pre-append validation rederive the row. Project publication handles both a retained target DFG and late callee-graph publication, with bounded all-or-nothing work and CandidateGet/RPC ownership counts. Core tests cover exact mapping, mismatch/missing/empty uncertainty, graph mutation, codec, and budget behavior. The Windows x64 project test verifies RAX return ownership alongside its RCX argument endpoint, durable replay, and pre-append rejection of a forged return value. This advances only ABI endpoint ownership: matched runtime call/return context, return-type preservation, SameType, and the no-prototype native decompiler-backed F10 field query remain pending.


F10 access-query update (2026-10-05): The no-PDB native PE path now reaches a pinned `IHypothesisQuery::abi_call_endpoint_field_accesses` view after a supported argument endpoint is established. It verifies exact endpoint/body/DFG owners and support, then derives a bounded read-only page from that callee DFG, retaining operation/value IDs, normalized affine address terms, independent access width, unresolved-address count, CFG precision, and all-or-nothing budget state. The RPC surface is `hypothesis/endpoint/field-accesses`; its snapshot cursor binds the endpoint and retained epoch, while full-width operation/address and signed fixed displacements are decimal strings in the frontend contract. The Windows x64 test demonstrates the real no-prototype path from RCX call boundary through callee entry, LOAD `+0x20`, and RAX return, with durable replay. This phase is still partial: observations are not declared structure members, no member type/SameType or dynamic invocation context is inferred, and indirect/stack arguments and recursive layout reconstruction remain open. The independent PE fixture is generated by CMake from source into the build tree, so the test does not require a prebuilt source-tree executable.

F10 golden/full-suite validation follow-up (2026-10-05): The first complete `build.bat all --test` run built every target and completed all 59 registered CTest entries; 58 passed and `recode_project_tests` failed only because the reviewed candidate High graph Markdown golden still contained earlier content-derived graph/hypothesis IDs. The complete generated-versus-fixed reports were compared: normalizing only content IDs and fingerprints made the full text identical, including CFG/DFG operations, phi edge ordinals, condition/guard rows, ownership, replay state, and precision. The checked-in golden was therefore deliberately refreshed from that inspected report. A subsequent complete `build.bat project --test` run passed. Re-run the full all-mode suite at the final integration gate. This refresh does not close the still-pending invocation-context, type-preservation/SameType inference, source-member, or aggregate-layout work.

#### F10 pointee-preservation implementation update (2026-10-05)

The abi-call-endpoint-pointee-preservation.v1 rule now supplies the bounded positive type-preservation case described by F10. It requires an exact supported direct-call argument endpoint, a complete pointer-width ABI slot with contiguous matched-byte coverage, complete access evidence, and an exact callee entry value used as an unscaled base in a pointer-width memory address. It emits a SameType hypothesis only at the pointee interpretation level and gives it a nonempty callsite/endpoint context without inventing a Boolean guard. The derivation names both the ABI endpoint and exact callee DFG, plus the qualifying memory operation; publisher, pre-append, store insertion, derivation registration, and replay each revalidate the reserved relation against those owners. The related-types query now honors nonempty contexts for both guarded and context-only rows.

The native no-prototype F10 project case demonstrates the positive relation, exact-context query, rejection under a different context and a context-insensitive query, ABI-byte-only negative case, pre-append rejection of a forged endpoint context without revision change, and durable replay of the supported route. The prior four-byte partial-slot case remains a negative. This closes only the bounded type-preservation subcase. Fields(endpoint, context) still returns the access observation rather than a recovered StructFieldHypothesis; matched dynamic invocation contexts, source parameter identity, alternative/cross-caller field evidence, and field/layout reconstruction remain pending.
F10 compatibility note (2026-10-05): The context-only relation changes the accepted SameType payload contract. New unguarded relations with a nonempty context serialize as payload schema v2; unchanged legacy v1 rows remain accepted and byte-canonical, while a v1 row cannot claim context-only semantics. The proposition kind remains stable, and the test plan covers both decoding paths.
Standalone producer-recipe validation follow-up (2026-10-05): The project event lane is append-first, so validating a contextual SameType proposition alone was insufficient. A forged DerivationRecord for an already registered reserved-context SameType could be rejected by the projection after event append, leaving current revision unchanged but poisoning reopen. ProjectSession now resolves the conclusion in the prior batch or pinned snapshot and rederives every standalone reserved-context recipe against the exact endpoint, callee DFG, scope, rule key, and address-use operation before it creates event drafts. The F10 test includes a forged producer with the correct relation conclusion and plausible premises; it must fail without revision change, and project reopen must still restore the exact contextual route.

#### F10 endpoint-derived structure-field implementation update (2026-10-05)

`StructFieldHypothesis.v1` now represents a stable-subject, immutable member candidate with a nonnegative byte offset, nonempty storage width, optional value type, guard precision, and applicability context. The bounded F10 producer uses the pointer's stable pointee subject only after a supported complete pointer-width endpoint establishes the scoped pointee SameType relation; it then requires an exact fixed-displacement access from the retained callee DFG. The source-built no-prototype PE now produces a candidate at `+0x20`, width four, with unknown member type, exact endpoint context, exact access operation, and separate sufficient support naming endpoint, DFG, and SameType evidence. It does not promote the candidate to a selected `DataTypeDescriptor` layout.

Typed canonical codec and identity tests cover optional type, stable context identity, offsets/widths, guards, owner validation, and malformed/noncanonical encodings. The hypothesis store and `ProjectSession` both rederive reserved-context field records and support recipes from the exact endpoint and callee graph; the project publisher performs these checks before the append-first event lane. The no-prototype integration test rejects a forged `+0x21` offset and a recipe missing its SameType premise without revision advance, then verifies the field payload and support replay and compares a complete deterministic BEFORE/AFTER/DELTA golden report. This is a bounded F01/F10 vertical slice. General nominated-subject field collection, independent recipes across separate graph owners/callers, a dedicated endpoint-to-fields query/RPC, field names and types, arrays/nesting, aggregate completeness/layout resolution, and remaining F01–F28 scenarios remain pending.

F10 multi-access / F01 support-lifting update (2026-10-05): the source-built no-prototype callee now retains two volatile four-byte loads at the same `+0x20` displacement. The endpoint field pass groups equal stable-subject/offset/width/context payloads into one immutable StructField hypothesis and gives each exact load operation its own deterministic recipe. The project publisher activates the recipes independently; withdrawing one support leaves the candidate eligible through the second, and replay restores the same recipe identities with the exact support activation state. Endpoint derivation also now accepts a High-use operation anywhere inside the exact callee body when it matches its own instruction-local slot observation and carries the exact entry-backed SSA value. This extends support lifting for repeated accesses in one DFG only; independent DFGs/callers with general subject nomination, a dedicated fields endpoint/RPC, arrays/nesting, field types/names, layout aggregation/selection, and F02-F28 remain pending.

#### Cross-function scoped field recovery checkpoint (2026-10-06)

The pinned `IHypothesisQuery::struct_fields` API now accepts a stable `TypeOccurrenceRef`, supported ABI endpoint ID, or exact DFG `NodeRef`. It traverses only supported SameType routes that match the exact requested scope and condition context, then returns typed field records with their own guard/context, active support derivations, activation tags, and SameType route provenance. NodeRef-to-endpoint indexing is built as hypotheses enter/replay the store; a callee node shared by multiple callsites produces separate contextual field rows instead of merging callers. Subject and NodeRef queries use deterministic pages and explicit state/route/result bounds. Registry lifecycle tests seed exact field/type propositions to isolate merge, scope, guard, paging, and withdrawal behavior; the no-prototype F10 project test exercises the endpoint and NodeRef overloads against native graph output.

The ordinary `decompile(FunctionKey)` adapter now selects a uniquely exact eligible body candidate, or a unique selected preference when multiple candidates have the same exact ranges, and delegates to the candidate completion path. CFG/DFG/call/SameType/field hypotheses therefore come from the already completed native decompilation result, with no second decompiler invocation. Concurrent batch completions that race on the registry revision rebase bounded hypothesis derivation/publication against the latest snapshot; the expensive decompiler result is reused. The native F10 fixture now also performs two volatile LOADs and one STORE at `+0x20`; they share one field proposition with three independent operation supports, and withdrawing one leaves two.

This checkpoint does not yet implement native cross-function SameType inference or recover array/scaled-index fields, nested pointer-versus-embedded paths, bitfield slices, or path-sensitive `MULTIEQUAL`/branch guards. Current fixed-width LOAD/STORE candidates remain type-unknown and do not imply a complete layout. The focused goldens are [`runtime/tests/reports/cross-function-scoped-fields.md`](../../runtime/tests/reports/cross-function-scoped-fields.md) and [`runtime/project/tests/reports/f10-struct-field-hypothesis.md`](../../runtime/project/tests/reports/f10-struct-field-hypothesis.md); the validation status and exact focused commands are summarized in [`HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md) and the test-plan addendum.

#### Nonblocking generated source follow-up (2026-10-06)

The workspace-open source-tree path no longer awaits project-wide decompilation in the serialized RPC handler. `workspace/initialize` uses a background source-tree callback; missing source artifacts are decompiled in groups of two at background priority, and each completed C/header pair is published while unrelated RPCs remain available. The tree returns canonical function paths with `materialized` state, creates `recode/functions` immediately, and exposes progress through `source/tree/status`. The VS Code controller reuses the initial tree response, polls only status, and uses file events to enable completed outputs.

The first regression run identified a hidden eager global-symbol collector that recursively requested every uncached function despite deferred artifact preparation; it now collects only cached artifacts on the background path. Source artifacts are keyed by stable function identity and explicit source mutation invalidation rather than changing project graph revisions. A source-version manifest allows a completed output tree to be reused on reopen. The no-PDB source-tree integration test asserts a sub-two-second initial response, a concurrent RPC, immediate directory creation, eventual physical function source/header files, and fast manifest-backed refresh; workspace lifecycle integration also verifies prompt completion. RPC worker concurrency and one cache-repair attempt are bounded; failures are surfaced as per-function status diagnostics.

#### Direct function-entry field and graph-list identity checkpoint (2026-10-06)

The field producer now handles exact formal pointer inputs without caller endpoints. It requires a complete ABI register-slot mapping, exact High input/DFG identity, a paired CFG, and a fixed unscaled LOAD/STORE in the CFG entry block; the resulting unknown-type field is keyed to the body/ABI-slot subject and carries independent body+DFG proof recipes per access. NodeRef lookup resolves these function-entry type subjects from the DFG's entry ABI candidates, while SameType/caller routes remain context-separated. The native no-PDB uncalled-export F01 test verifies `param_1 + 0x18` with one LOAD and one STORE and compares a deterministic golden.

The native F10 fixture also proves a direct `+0x18` entry field alongside separate caller-context accesses at `+0x20`. The RPC repeated-decompile test lists the exact body-owned closure after function-key decompilation, candidate decompilation, and repeat candidate retrieval; exactly one High CFG and one DFG remain for that exact body. The Hypothesis List now includes the function-entry address and short owner IDs on graph cards, making equal graph sizes from different functions/body interpretations distinguishable.

Remaining planned behavior: nested pointer versus embedded members, indexed/scaled arrays, bitfield slices, path-sensitive MULTIEQUAL/branch guards, and automatic SameType linking for unrelated entry-slot subjects. The current direct field producer deliberately emits only complete unscaled fixed-width accesses in the exact function-entry CFG block.

#### F06 explicit stable-subject field-lift checkpoint (2026-10-07 UTC)

The project facade now exposes a revision-pinned operation for transferring currently supported unconditional field candidates from one exact pointee subject to a caller-nominated stable subject through one active, exact, context-free SameType proposition. It pages the source-subject index rather than scanning all hypotheses, limits one atomic output to 4,096 lifted candidates, and emits one deterministic field conclusion plus one independent AND recipe per source-field/relation pair. Conditional or call-context candidates are left on their original route. Repeating a live request is idempotent; after prior support is withdrawn, a new revision receives a new activation tag. Reflexive lifts are rejected at the core derivation boundary to avoid self-support cycles.

The native F06 project regression uses independently produced F01 and F10 entry-field evidence at `+0x18`, then supplies explicit type-binding assertions to a fixed root. One shared destination field ID survives withdrawal of either source, becomes ineligible only after both source fields lose support, and reactivates/replays under a new X activation. This validates native field generation and project-level stable-subject transfer without treating matching ABI storage as inferred type equality.

This is an explicit project/facade operation only. SameType inference still does not nominate a general cross-function root automatically, no RPC/frontend command invokes this operation yet, and later field arrivals do not trigger automatic incremental reruns. Full owner withdrawal/replacement, node tags, aggregate enumeration deltas, eviction/reload, historical branch views, and remaining F01–F28 scenarios remain pending. The detailed test contract is in [`HYPOTHESIS_SYSTEM_TEST_PLAN.md`](HYPOTHESIS_SYSTEM_TEST_PLAN.md), with the current status in [`HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md).

#### F06 native graph-owner restoration checkpoint (2026-10-07 UTC)

The native independent-field test now removes all active export support for source X's exact DFG after the other graph's field support has been withdrawn. Required-owner closure makes the DFG's field, the explicit X-to-root binding, and the nominated field ineligible without deleting their immutable records; the independently supported body and pre-withdrawal snapshot remain valid. Re-activating the same graph export derivation with a fresh causal tag restores the exact DFG identity and every dependent field-lift conclusion, and replay preserves that state.

This verifies the support lifecycle for an unchanged semantic graph. It does not yet construct a new body or changed DFG version as a replacement producer, automatically rederive stable subject nominations, re-run lifts after later fields appear, or integrate RPC/UI nomination, node tags, aggregate read sets, graph eviction/reload, and historical branch views. Those acceptance items remain open.

#### F06 user-nominated type through RPC and Hypothesis List (2026-10-07 UTC)

The Hypothesis List now offers an explicit stable type name for an eligible StructField. `hypothesis/field/nominate` stages an empty-premise user SameType assertion and all currently eligible unconditional field lifts in the same project revision, keyed to the action ID for retry idempotency. The request is revision-pinned, validates the name and selected field, and does not treat equal ABI slots or offsets as type evidence. The extension and Webview clients validate the response; the inspector reports the count and reloads the list.

The production RPC integration test exercises the no-PDB F01 field, one successful nomination, a same-action retry, and a distinct stale action that leaves the current revision unchanged. The Webview test checks the user-facing action and request; focused frontend typechecks and RPC-client tests validate both response adapters. This provides a narrow explicit user route. F06 still lacks multi-source UI convergence, later-field incremental lifts, withdrawn-command recovery, node tags, aggregate deltas, graph eviction/reload, and historical branch selection. Native SameType inference across unrelated function-entry subjects remains deliberately unresolved.

#### F06 atomic incremental lift for later field facts (2026-10-07 UTC)

[`ProjectSession::publish_hypothesis_events`](../../runtime/project/project_session.cppm) now recognizes a newly registered unconditional field when its exact source pointee already has an active, direct, exact, context-free SameType relation to a nominated subject. It stages the lifted field and its independent source-field/relation recipe after the source field's own events in the same ordered batch. Existing proposition identities do not need another lift when only a new support recipe appears, because downstream eligibility follows the proposition. Derived lift fields are not reprocessed, so this increment is direct-only and does not flatten transitive type routes.

The producer uses `IHypothesisQuery::related_types` with fixed state and alternate-route limits. It copies only one-edge unguarded exact routes in the same scope; incomplete component queries or output over budget reject the incoming event batch before append. This preserves the direct proof rule and avoids silently marking a partial scan complete. [`ProjectRuntimeTest.NewlyPublishedFieldIsLiftedThroughExistingUserNomination`](../../runtime/project/tests/project_tests.cppm) verifies a later field fact receives a stable destination identity and exact two-premise lift in the same ordered commit. The synthetic test isolates the project publication seam; native graph publishers enter through that seam as well.

This closes the narrow later-field relift variant for one already nominated source. Automatic equality across unrelated source subjects, UI convergence from multiple graphs, changed body/graph replacement, alternate route/node tags, aggregate deltas, graph eviction/reload, and historical branch selection remain open.

#### F06 sequential multi-source nomination convergence through the production list/RPC path (2026-10-07 UTC)

[`BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination`](../../runtime/rpc/tests/backend_service_integration_tests.cppm) now decompiles the independent native F01 and F10 functions and exercises two separate field nominations through the same `hypothesis/field/nominate` RPC used by the Webview. Both exact, unconditional entry-pointer fields are at `+0x18`, four bytes wide, but have different source proposition IDs and different source subjects. After the second explicit user action, subject browsing must find one unchanged destination field ID with two lift recipes; the direct `hypothesis/explain` response must name the F01 and F10 source-field IDs in separate AND proofs. The test also checks that F10's independent `+0x20` field is present, while its context-specific `+0x18` row cannot be nominated.

The Webview regression in [`hypothesisListViewer.test.tsx`](../../../re-vscode/webview/tests/hypothesisListViewer.test.tsx) selects two source rows in succession and verifies that both requests keep the same explicit type name, the second uses the refreshed revision, and each user action has a distinct retry ID. This demonstrates the current per-row UI path; bulk multi-select is not introduced, and equal offsets never create equality without the user's action.

Focused validation passed: the isolated RPC command `$env:RECODE_BUILD_DIR=$env:TEMP\recode-hypothesis-multisource; .\build.bat rpc_debugger --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` and the Webview file command `pnpm --filter @recode/webview test -- tests/hypothesisListViewer.test.tsx` (7/7). The first RPC attempt found a test-only unavailable helper, then the fixture selected F10's contextual version and the production guard correctly rejected it; both issues were corrected before the passing run. This does not close F06: automatic SameType inference, content-changing body/graph replacement, node tags, aggregate deltas/read sets, eviction/reload, historical branch selection, and broader performance/semantic cases remain pending.

#### F06 independent native field support survives exact DFG-owner withdrawal (2026-10-07 UTC)

The native independent-field regression now withdraws every active export activation for X's exact DFG while the equal field from W remains supported. The current view must mark X's graph, X's source field, and X-to-root binding ineligible, while the single shared root field remains eligible through the W proof alone. The report checks the surviving recipe names W's exact source field. The test restores the original X DFG proposition using a fresh activation tag; X's prior field-access tags remain withdrawn, so this step cannot accidentally restore the source observation. It then continues through W withdrawal, X field reactivation, final X graph-owner withdrawal, fresh-tag restoration, and durable reopen.

The generated-versus-fixed Markdown diff was inspected before updating [`runtime/project/tests/reports/f06-native-independent-field-lift.md`](../../runtime/project/tests/reports/f06-native-independent-field-lift.md). The focused `build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject` passes after the deliberate golden update. This closes the native alternate-support-across-owner-loss variant only; changed graph/body replacement, node tags, aggregate/read-set deltas, graph eviction/reload, historical branches, and automatic SameType inference remain pending.

#### F06 complete field-query read-set fingerprint groundwork (2026-10-07 UTC)

`StructFieldQueryPage` now carries a versioned fingerprint for a complete logical query. Canonical framing includes the exact query target, effective scope, caller context, composition mode, every discovered field identity, active supporting derivations and activation tags, and each SameType route plus the active relation proofs that justify it. Offset and page size are intentionally excluded so pages from one complete result share a token. The implementation is bounded, hashes the full canonical bytes with SHA-256, and withholds the fingerprint while marking the result incomplete if traversal or serialization exceeds its limits. OTel records only availability and the bounded serialized token length, never the digest.

The focused runtime regression checks page independence, scope/context separation, field addition, SameType proof support addition/withdrawal with unchanged candidate rows, direct field proof withdrawal, and no token on traversal truncation. This closes the query-token foundation needed by later aggregate enumeration reconciliation. It does not implement aggregate/layout hypotheses, delta emission, a dependency scheduler, stale-descendant withdrawal, graph replacement/eviction, or historical branch views; LAYOUT-03 and the corresponding F06 acceptance work remain open.

#### LAYOUT-03 transitive support loss through producer-owner dependencies (2026-10-07 UTC)

[`ProjectSession::publish_hypothesis_events`](../../runtime/project/project_session.cppm) now discovers complete-layout candidates through a bounded closure over both required-owner children and premise-dependent conclusions. This covers a producer graph or body whose withdrawal makes an owned or premise-derived field ineligible, even when the event does not directly withdraw a StructField or SameType assertion. Complete aggregates are terminal candidates; a private projection preview compares their complete field enumeration after the staged batch and adds withdrawals for every active aggregate recipe only when the membership fingerprint changed. Thus an independent alternate field proof preserves the layout. The traversal validates its paginated index responses and rejects before append if either its 8,192 unique-proposition budget or dependency-reference budget is exceeded. OTel records bounded closure, reference, and candidate counts on the project publication span.

[`ProjectRuntimeTest.CompleteAggregateWithdrawsAfterTransitiveOwnerLoss`](../../runtime/project/tests/project_tests.cppm) covers producer root → required-owner child → field proof premise → complete aggregate. It verifies the aggregate activation is withdrawn in the same commit as owner loss, a previously pinned view stays stable, and reopen replays the stale aggregate with no active tag. The focused project command passed after correcting the fixture to activate the field proof recipe. This closes one synthetic transitive owner-loss lifecycle case; producer replacement/read-set deltas, scheduled refresh, graph content replacement, branch merge, dependency-budget exhaustion, and the rest of LAYOUT-03/F06 remain open.

#### Completed legacy candidate-profile publication checkpoint (2026-10-07 UTC)

The project coordinator now passes a revision-pinned hypothesis query into the legacy analysis adapter and publishes ordinary analysis events together with typed hypothesis events through one serialized project commit. When the default legacy profile completes its existing analyzer-count/completion checks and legacy promotion is enabled, function-body/name candidates are wrapped in one `HypothesisProducerPublicationSet` for the stable `legacy.function-candidate-profile` producer namespace and exact artifact resource scope. Its read-set fingerprint includes stable artifact identity, decoder identity, profile version, and sorted unique analyzer IDs. Existing derivation activation tags are retained for unchanged outputs; new outputs receive run-correlation-specific tags. The set is emitted only after the complete-profile gate succeeds.

Selected/partial analysis profiles continue through the legacy generic-event path and do not replace the complete profile's producer set. A real no-PDB project regression runs a selected partial profile after a complete analysis and verifies the prior set remains unchanged. The synthetic replacement test verifies `{alpha,beta} → {alpha,gamma}`, unchanged `alpha` tag retention, independent support preserving `beta`, invalid typed output rejecting its ordinary event prefix before append, shared correlation, and replay. Start/end run-state markers remain separate lifecycle commits.

This is an adapter integration slice, not the complete scheduler contract. `AnalyzerDescriptor`/`AnalyzerInput`/`AnalyzerOutput`, per-analyzer relevant-index read-set partitioning and currentness validation, stale-input retry, scheduler cancellation/failure injection, WorkKey coalescing/backpressure, multi-writer completion ordering, independent producer-index persistence, and safe retirement/migration of historical generic `legacy-analysis:v1` candidate supports remain pending. Cancellation and failure must preserve the previous completed set; direct scheduler-owned cancellation/failure variants still need tests. See [INC-11](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-11-completed-legacy-candidate-publication) and [progress checkpoint 44](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#44-completed-legacy-candidate-publication-integration-2026-10-07).

#### Native scheduler typed-result and revision guard checkpoint (2026-10-07 UTC)

`AnalyzerResult` now carries typed `HypothesisEvent` proposals alongside compatibility commands. `AnalysisScheduler` rejects invalid tasks, thrown task exceptions, cancellation, and results whose `read_revision` differs from the immutable snapshot. It collects typed proposals only in a successful `SchedulerReport`; a later triggered-analyzer failure returns an error and therefore cannot expose an earlier producer set to `AnalysisCoordinator`. The coordinator combines scheduler proposals with the legacy adapter's outputs and sends them through the existing mixed project commit batch.

Focused runtime tests cover typed producer-set pass-through, stale revision rejection, cancellation after a result was computed, invalid tasks, thrown task exceptions, and failure after an earlier analyzer produced a publication. Focused project tests continue to pass after coordinator integration. This is a transport and fail-closed foundation, not full `AnalyzerDescriptor`/`AnalyzerInput`/`AnalyzerOutput` modeling: semantic producer metadata, relevant partition/read-set fingerprints, safe partial-delta classification, retry/coalescing, and external operation cancellation wiring remain pending. The detailed status and exact validation are in [progress checkpoint 45](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#45-native-scheduler-typed-output-and-pinned-result-guard-2026-10-07) and [INC-12](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-12-native-scheduler-typed-output-and-result-guard).

#### Native producer metadata and read-set binding checkpoint (2026-10-07 UTC)

`AnalyzerDescriptor` can now declare a stable hypothesis producer namespace and semantic version; registration rejects descriptors that set only one part. The registry captures that descriptor at registration and gives the scheduler the captured metadata with the analyzer implementation, so later mutation of the implementation's returned descriptor cannot claim a different producer. `AnalyzerResult` carries the input read-set fingerprint. Before collecting output, `AnalysisScheduler` verifies each completed `HypothesisProducerPublicationSet` belongs to the captured namespace/version and carries the same input fingerprint reported by the result. A mismatch fails the complete scheduler run before any result reaches the commit lane. This closes native output ownership and result/event token binding for INC-05/07.

The token is currently self-reported and opaque. The scheduler does not recompute it from typed input partitions or compare it with current partition state. Precise partition dependencies, negative/enumeration reads, freshness validation that tolerates unrelated project changes, stale-work retries, completion/budget statuses, partial-delta semantics, WorkKey scheduling, and external cancellation remain open. Focused coverage is in [INC-13](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-13-native-producer-identity-and-read-set-binding) and [progress checkpoint 46](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#46-native-producer-identity-and-read-set-binding-2026-10-07).

#### Analyzer completion and budget-incomplete output gate (2026-10-07 UTC)

`AnalyzerResult` now carries `complete`, `partial`, or `budget_incomplete` status. `AnalysisScheduler` accepts proposals from a completed result only. A partial or budget-incomplete result contributes its diagnostics and one warning, but its ordinary commands, affected entities, and all hypothesis events are discarded. In particular, an incomplete `HypothesisProducerPublicationSet` cannot retire the last completed output set. This is deliberately fail-closed until a typed monotonic partial-delta event is defined.

`RuntimeInfrastructureTest.AnalysisSchedulerDiscardsIncompleteProducerOutputs` covers both non-complete states with both ordinary and typed output proposals. Explicit budget counters, partial-delta publication, typed partition currentness and stale retries remain open; see [INC-14](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-14-analyzer-completion-and-budget-gate) and [progress checkpoint 47](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#47-analyzer-completion-and-budget-incomplete-output-gate-2026-10-07).

#### Revision-pinned analyzer project query checkpoint (2026-10-07 UTC)

`IProjectQuery::pinned_snapshot()` now provides an immutable query contract
whose projected rows and hypothesis registry share one captured revision.
`SoftwareModelProjection` copies all query-visible partitions and clones the
registry while holding its shared lock. `AnalysisCoordinator` supplies this
view to the native scheduler and legacy adapter, checks its revision against
the lifecycle revision, and fails closed on a mismatch. The project query
snapshot is stable across later projection commits.

`RuntimeInfrastructureTest.ProjectQuerySnapshotPinsAllModelReadsToOneRevision`
captures a view, commits another instruction, and verifies the old view's
revision, instruction rows, and hypothesis revision remain unchanged while the
live query advances. This addresses the project-projection part of analyzer
snapshot isolation only. Memory and decoder providers remain shared service
objects; commit-time currentness, retries, and lock release remain open. Typed
partition tokens are tracked in [INC-16](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-16-canonical-typed-analyzer-read-sets). See [INC-15](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-15-revision-pinned-project-query-snapshots) and
[progress checkpoint 48](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#48-revision-pinned-analyzer-project-query-2026-10-07).

#### Canonical typed analyzer read-set checkpoint (2026-10-07 UTC)

`AnalyzerResult` now carries `AnalyzerReadSet`, exact immutable hypothesis IDs
and typed semantic partition kind/key/content-token/completeness entries,
instead of a bare self-reported aggregate fingerprint. The core helper sorts
hypothesis IDs and partitions canonically, rejects duplicate IDs/keys, empty
identities/tokens, incomplete enumeration, unknown kinds, and bounded-size
violations, then hashes versioned length-prefixed bytes. The scheduler requires
every output to declare an exact read, and completed producer-set output to
include at least one complete partition so omitted/new collection members are
observable. It recomputes the digest and checks the event's durable
`read_set_fingerprint` against that value. OTel records only the bounded total
read-item count without recording keys, IDs, or content tokens.

`RuntimeInfrastructureTest.AnalyzerReadSetFingerprintIsCanonicalAndComplete`
checks order independence, content sensitivity, duplicate rejection, and
incomplete-read rejection; scheduler tests reject output without declared
reads and completed collections backed only by exact IDs. Existing producer
ownership/version and forged publication-token tests now use typed inputs.
This closes typed declaration and aggregate consistency only: partition tokens
are still provider-supplied, and commit-time freshness, negative-dependency
subscriptions, stale retries, and WorkKey coalescing remain open. See [INC-16](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-16-canonical-typed-analyzer-read-sets) and
[progress checkpoint 49](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#49-canonical-typed-analyzer-read-set-2026-10-07).

#### INC-17 project-backed read-set currentness (2026-10-07 UTC)

Added bounded currentness validation for exact hypothesis IDs,
`hypothesis_subject` partitions, and canonical function-body candidate-set
partitions. The coordinator recomputes each supported token from one fresh
pinned hypothesis query immediately before publication. A missing exact ID or
changed candidate membership/eligibility rejects analyzer output; an
unsupported partition family returns an explicit fail-closed diagnostic. The
session mutation lock remains held while analysis and currentness checks run.

Runtime tests cover subject membership and support changes, function-body
candidate membership, unsupported provider partitions, and scheduler output
with no typed dependency. A focused project test exposed that the read-only
`EntryMaterializationAnalyzer` echoed unchanged function rows as
`affected_entities`, which the scheduler correctly treated as undeclared
output. That analyzer now reports diagnostics only; its checks do not mutate or
produce new entity facts. This restores the complete legacy profile path without
weakening the scheduler contract.

This checkpoint does not provide currentness adapters for struct-field,
SameType, call-target, project-model, artifact-memory, or decoder partitions.
The session lock cannot be released until those providers expose coherent
snapshot/currentness semantics. Stale reads currently reject the run and have
no automatic retry; negative-dependency subscriptions, per-analyzer input
materialization, explicit resource budgets, and WorkKey coalescing remain open.
See [INC-17](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-17-project-backed-analyzer-read-set-currentness) and
[progress checkpoint 50](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#50-project-backed-analyzer-read-set-currentness-2026-10-07).

#### Exact project-model row currentness checkpoint (2026-10-07 UTC)

The project-query contract now defines a versioned canonical key for one exact
function entry or instruction address, including its named address space. The
software-model projection recomputes a bounded SHA-256 token from every
query-visible field of that row. Row absence has its own token, so adding a
function or instruction invalidates a prior negative read. Unrelated rows and
global revision changes do not affect an exact row token. Rows whose canonical
representation exceeds 256 KiB return a resource-limit diagnostic.

`AnalysisCoordinator` now captures a fresh pinned project query immediately
before publication and validates both model and hypothesis dependencies through
that one snapshot. Tests cover function and instruction absence/presence,
meaningful row changes, unrelated address updates, pinned-view stability, and
canonical key parsing. The project mutation lock remains held while artifact
memory and decoder providers lack the same snapshot/currentness contract.

This adds only exact function-entry and instruction-address scopes. Broad
project-model enumeration, struct-field, SameType, call-target, artifact-memory,
and decoder currentness, stale retry, WorkKey scheduling, and unlock/relock
remain open. See [INC-18](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-18-exact-project-model-row-currentness) and
[progress checkpoint 51](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#51-exact-project-model-row-currentness-2026-10-07).

#### StructField partition currentness checkpoint (2026-10-07 UTC)

The canonical analyzer partition contract now supports two StructField read
modes. `struct_field_enumeration` uses the membership-only fingerprint and
therefore remains current when a proposition keeps the same membership but
gains or loses an independent support recipe. `struct_field_query` uses the
proof-sensitive read-set fingerprint, so active recipes and SameType routes
are part of its currentness contract. Both keys encode the exact target,
scope, context, composition flag, and traversal budgets; page offsets and page
sizes are intentionally omitted because provider tokens describe the complete
logical query. The currentness adapter repeats the query against the same
pinned `IHypothesisQuery`, validates page identity/completeness, and rejects
missing tokens or incomplete traversal rather than treating them as current.

Coverage includes target-variant key round-trips and pagination invariance,
support-only changes versus membership changes, and a low-budget SameType
traversal that must fail currentness. The coordinator already validates all
non-model partitions through the single pinned hypothesis view captured before
publication; its mutation lock remains held. SameType component partitions,
call-target sets, broad project-model enumeration, artifact memory, decoder
configuration, stale retry, per-analyzer `AnalyzerInput`, and safe lock release
remain open. See [INC-19](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-19-struct-field-read-currentness)
and [progress checkpoint 52](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#52-struct-field-read-currentness-2026-10-07).

#### SameType component currentness checkpoint (2026-10-07 UTC)

The typed analyzer partition adapter now supports `same_type_component` reads.
Its canonical key records the exact source occurrence/type level, scope,
condition context, context-composition flag, and state/route budgets. At
publication, the resolver reruns `related_types` against the current pinned
hypothesis query and hashes the complete sorted component: each reachable
occurrence and each ordered route's relation IDs, per-relation contexts,
guards, and weakest precision. Alternate recipes for the same supported
relation do not alter the route identity; adding or removing a route or
withdrawing the relation's final support changes the token. Incomplete,
over-budget, malformed, duplicate, or unsorted results fail closed.

Coverage includes partition-key round-tripping, unchanged currentness after an
alternate recipe, stale rejection after a new route, token changes when routes
are removed and final support is withdrawn, and rejection of state-limited
traversal. The coordinator continues to validate against one fresh pinned
query while holding the project mutation lock.

Broad project-model enumeration, artifact memory, decoder configuration,
automatic stale retries, per-analyzer `AnalyzerInput`, WorkKey scheduling, and
safe lock release remain pending. Call-target set currentness is covered by
[INC-21](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-21-call-target-set-currentness)
and [checkpoint 54](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#54-call-target-set-currentness-2026-10-07).

#### Call-target set currentness checkpoint (2026-10-07 UTC)

The typed analyzer partition adapter now supports `call_target_set` using a
canonical versioned key containing the exact shared callsite subject and
non-empty applicability scope. Currentness recomputes the complete scoped
candidate collection from the coordinator's pinned hypothesis query, paging in
stable ID order and hashing each immutable canonical identity plus its grounded
eligibility. Every page retains the same exact kind and scope filters; malformed
pages, changed totals, duplicate ordering, incomplete enumeration, and bounded
candidate/byte overflows fail closed. Added recipes for an already eligible
CallTarget do not change set currentness. Eligibility changes and newly
published target-body alternatives invalidate prior reads. The project mutation
lock remains held during the operation.

Coverage publishes and replays 65 same-entry target alternatives, crosses the
64-candidate page boundary, checks distinct-scope tokens, proves alternate
support stability, withdraws one target's final support, restores its
eligibility with a fresh activation, and adds a newly supported body
alternative. An adversarial runtime query mixes one out-of-scope row under the
same subject and verifies the continuation preserves the exact scope filter.
Focused runtime and project integration checks pass. The project test target uses MSVC `/bigobj` because the growing
integration module otherwise exceeds the default COFF section limit.

Broad project-model enumeration, artifact-memory and decoder currentness,
automatic stale retries, per-analyzer `AnalyzerInput`, WorkKey scheduling, and
safe lock release remain pending.

#### Whole project-model collection currentness checkpoint (2026-10-07 UTC)

`ProjectModelEnumeration` now names complete reads of functions, instructions,
data objects, symbols, memory regions, data types, and generated type-file
bindings. Each collection has a canonical versioned key and a content token
computed from one pinned project query. Rows sort by stable identity;
empty/duplicate identities fail closed. The token includes each query-visible
row field and is independent of the global project revision, so an update to a
different collection does not stale the read. The software-model projection
rejects canonicalization above 4,096 rows, 256 KiB per row, or 16 MiB total.
Checkpoint 56 adds a 64-row provider-page contract. The fingerprint validates
collection kind, offsets, stable totals, row variants, exact page lengths, and
cross-page identity order, and copies only one bounded page at a time. The
projection rejects canonicalization above 4,096 rows, 256 KiB per row, or
16 MiB total. Function-body overlays have a separate 4,096-item registry-work
ceiling and fail closed when the estimate exceeds it. Collection attempts emit
a bounded OpenTelemetry span with collection kind and current/error/over-budget
result.

Runtime tests cover every key kind, additions across the supported collections,
pinned empty-view stability, function and symbol edits, type-removal effects on
generated-file membership, and row/count limits. Eight focused GoogleTests
cover these cases plus exact-row and CallTarget dispatch. Checkpoint 56 adds
`ProjectModelEnumerationPagesAreStableAndBounded` for a 130-row collection,
`ProjectModelEnumerationPageValidatorRejectsMalformedResponses` for invalid
page shapes, and direct coverage that an over-budget collection returns only
one page before rejection. `pinned_snapshot()` still clones the project maps
and registry; paging removes additional fingerprint vector copies but does not
make snapshot capture lazy. Range-specific `instructions_in`/
`references_from` reads, artifact-memory and decoder currentness, stale
retries, per-analyzer `AnalyzerInput`, WorkKey scheduling, and safe lock
release remain open.

#### Range-scoped project-model currentness checkpoint (2026-10-07 UTC)

`ProjectModelPartition` now distinguishes exact function/instruction rows, a
normalized instruction range, and one exact reference source address. The
versioned key encodes address spaces and inclusive range endpoints, rejects
non-normalized/oversized scopes, and round-trips without alternate spellings.
`IProjectQuery` exposes bounded pages for the two collection-shaped queries;
the software-model provider caps a logical scope at 4,096 rows, copies at most
64 per page, preserves the existing instruction address order and reference
insertion order, and fails before returning a partial result when the cap is
exceeded. Fingerprints include the full scope and every query-visible
instruction/reference field. They validate page family, offset, stable total,
row type, scope, unique identities, byte bounds, and cross-page instruction
ordering. The projection emits a bounded OTel span with scope kind and outcome.

Tests cover key canonicalization, including the valid empty-range key and
empty page/fingerprint behavior, instruction additions/edits and unrelated
address stability, pinned negative reads, a 64-row continuation, malformed
page totals/families, and both providers' over-count failure. The reference
page also receives synthetic rows to verify source filtering and continuation.
The repository has no `ReferenceStateChanged` or equivalent producer path and
`references_` is never populated by committed events, so production
non-empty-reference invalidation cannot yet be exercised. This provider is
prepared for such rows, but producer-side reference publication remains open.
No artifact-memory, decoder, stale-retry, WorkKey, or lock-release work was
started in this checkpoint. See [INC-23](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-23-range-scoped-project-model-currentness),
[checkpoint 56](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#whole-project-model-collection-currentness-checkpoint-2026-10-07-utc),
and [task report 57](../../tasks/2026-10-07_15-15-09_range-read-currentness.md).

## Native hypothesis-input integration checkpoint — 2026-10-09 UTC

The native analyzer input path now has working artifact and decoder
currentness. Artifact partition tokens bind the stable resource key, exact
source-byte SHA-256, and bounded loader/mapping metadata. The Sleigh provider
tokens the exact compiled SLA bytes, selected language/compiler identity, and
versioned adapter semantics. Providers without a trustworthy identity fail
closed. The focused providers live in [`services/pe_loader`](../../services/pe_loader/README.md),
[`services/sleigh`](../../services/sleigh/README.md), and
[`runtime/analysis/read_set_currentness.cppm`](../../runtime/analysis/read_set_currentness.cppm).

`AnalyzerInput` now owns each scheduled analyzer's snapshot, shared trigger
batch, scope, fingerprinted declared partitions, and bounded project-model
collection pages. WorkKey uses analyzer identity/semantic version, stable
scope, project identity, and the complete declared read-set fingerprint. It
does not use global revision or trigger-event payloads: those determine when
work is scheduled, while opt-in reusable analyzers promise that their result
depends only on the declared inputs. A bounded 256-entry process-local cache
stores markers only for successful, complete, output-free and diagnostic-free
read-only results whose returned read set exactly matches the declared input.
Registry validation requires explicit opt-in, semantic version, exact scope,
no prerequisites, and complete read declarations. Output-producing analysis
is never reused.

The project session releases its commit lane while the dependency-aware native
scheduler runs. After reacquiring it, the coordinator pins the latest query and
revalidates every output read set, including artifact and decoder providers.
If a declared partition changed, it refreshes full event history and reruns
the native scheduler, with at most two retries. The focused project test
injects a function addition in the unlocked callback and confirms the first
input has zero functions, the retried input has one, and only the current
result proceeds.

Focused validation passed for core SHA vectors, PE source/mapping identity,
Sleigh compiled-configuration identity, runtime external currentness, runtime
AnalyzerInput/WorkKey reuse and invalidation, and project stale-retry behavior.
The user requested the full suite only at the end; it remains reserved for
final validation.

A final identity review found that the native Sleigh runtime cache previously
used normalized path, file size, and modification time. Those attributes can
remain unchanged after a same-size replacement with a restored timestamp, so a
new SLA fingerprint could describe different bytes than the cached translator.
The cache now uses the exact content digest, the loaded runtime exposes that
digest to the service, and initialization rejects a file that changed during
loading. `SleighServiceConfiguration.RuntimeCacheRejectsChangedBytesWithRestoredTimestamp`
covers the same-path replacement case.

This checkpoint does not finish the full incremental-scheduling design in §14.
The current retry reruns the complete native scheduler rather than only stale
work; concurrent in-flight duplicate coalescing, durable result caching,
post-commit delta scheduling, and generated reference producer state remain
open. The legacy compatibility profile still runs in the coordinator's
lock-held section. No claim is made that all F00–F28 semantic acceptance cases
or the complete integration plan are finished. See [INC-24 through INC-26](HYPOTHESIS_SYSTEM_TEST_PLAN.md#native-input-currentness-integration-checkpoints-2026-10-09)
and [`runtime/tests/HYPOTHESIS_TEST_LEDGER.md`](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

## In-flight read-only WorkKey coalescing checkpoint (2026-10-09 UTC)

`AnalysisScheduler` now coalesces simultaneous executions only when a descriptor explicitly opts into `reusable_read_only` and supplies a complete versioned WorkKey. One leader owns each active key; a bounded 256-key table retains only shared completion signals, never analysis payloads. Followers wait outside the worker pool. Their cancellation ends only their own wait and does not signal the leader. A leader publishes a reusable marker only after the scheduler validates a complete, output-free, diagnostic-free result whose read set exactly matches the declared partitions. Error, cancellation, partial completion, extra reads, diagnostics, or outputs resolves the flight as unsafe, removes the key, and lets a follower retry with its own analyzer invocation. The capacity-bypass path preserves execution when the active-key table is full; worker-pool submission retains its independent bounded queue/backpressure contract.

Structured analyzer spans/logs expose cache-hit and in-flight-coalesced outcomes and the scheduler aggregates both counts. No output-bearing analyzer is coalesced, because the current contract does not prove that sharing its proposal batch across independent command runs is safe. Durable cache markers, per-work-item stale retries, and post-commit delta scheduling remain open.

`AnalysisSchedulerInputContract.CoalescesConcurrentIdenticalReadOnlyWork` holds the leader task pending and verifies that a second scheduler invocation produces one coalesced report while the analyzer runs once. `RetriesAfterFailedInFlightReadOnlyWork` verifies a failed leader is not cached and the follower starts fresh work. `CancellingCoalescedFollowerDoesNotCancelLeader` verifies the follower exits before the leader completes and the leader still succeeds. The focused `build.bat runtime --test --gtest_filter=AnalysisSchedulerInputContract.*` passed all four selected GoogleTests. The first rebuild failed at MSVC C1128 in the consolidated runtime test module; adding `/bigobj` to the existing runtime test target resolved the compiler section limit.

The previous end-of-slice full run passed 59/59 targets before this checkpoint. The remaining full test plan still has to run after all implementation slices are complete. This closes only read-only in-flight coalescing; output-bearing scheduling, durable cache, selective retry, generated reference producers, legacy lock release, and the remaining F00–F28/RPC/frontend/scale gates remain open. See [INC-27](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-27-in-flight-coalescing-for-reusable-read-only-work), the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and [execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).
## Listing-derived reference materialization checkpoint (2026-10-09 UTC)

SoftwareModelProjection now derives direct control-flow references from committed ListingStateChanged rows. Direct conditional/unconditional jumps, direct conditional/unconditional calls, and representable fallthroughs receive stable source/target identities and provenance from the listing event. An instruction update replaces only generated flow references for that source and preserves rows owned by other producers. Replay recomputes these rows from the same event, so query output and reference-partition fingerprints do not depend on running analysis during reconstruction. Fallthrough arithmetic omits an edge if its address would overflow.

SoftwareModelReferenceProjection.ListingFlowReferencesUpdateAndReplayDeterministically checks call/jump/fallthrough categories, source-local replacement, preservation of another source's edges, duplicate event idempotency, a changed populated references_from fingerprint, and an identical fingerprint after replay. The command cmd /c build.bat project --clean --test --gtest_filter=SoftwareModelReferenceProjection.* passed its one selected GoogleTest. The clean build was used because the new test module changed the project test target graph.

This closes only listing-derived direct control-flow reference currentness. References produced from data/scalar operands, analyzer publication of those rows, and post-commit delta scheduling remain open. The all-mode suite remains reserved for the final implementation state. See INC-28 in the test plan, the test ledger, runtime/projections/README.md, and the execution report.
## Unlocked compatibility-analysis checkpoint (2026-10-09 UTC)

The coordinator now releases the ProjectSession commit lane around LegacyAnalysisAdapter::run, in addition to native scheduler execution. The adapter consumes a pinned hypothesis query and still lacks declared semantic read partitions, so the coordinator captures the global input revision before unlocking and rejects all combined analyzer output if any project event commits before the adapter returns. This conservative fence prevents stale compatibility facts from being published while allowing user/project commits to proceed. The coordinator also rejects a closed project, discards output after cancellation, contains adapter exceptions, and restores a retryable ready lifecycle state after stale legacy output is rejected. ProjectSession rejects a second analyze call while the first run owns the analyzing lifecycle state.

AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges injects one function change during native scheduling, verifies scheduler retry against the refreshed collection, then injects a second function while compatibility analysis is unlocked and verifies no second publication occurs. cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.* passed the project CTest target; the selected test completed in 8.84 seconds.

This closes lock release and a conservative revision fence for legacy compatibility work, not typed per-analyzer currentness for those results. Any unrelated project revision change discards the whole combined batch and requires the caller to retry. Publication-set semantics for native analyzers, output-bearing coalescing, post-commit delta scheduling, and the remaining F00-F28/RPC/frontend/scale gates remain open. See INC-29, the project test README, and the execution report.

## Native producer-set publication through the coordinator checkpoint (2026-10-09 UTC)

The production scheduler/coordinator path now has an integration regression for a descriptor-aware native analyzer that returns an immutable hypothesis, derivation, and completed producer/scope set. Its `AnalyzerReadSet` fingerprint is computed from the exact complete function-enumeration partition and matched against the registered producer namespace/version. A concurrent membership update in the unlocked native window forces a fresh scheduler attempt; the coordinator then revalidates the successful output against a current pinned query before it invokes the durable publication callback. A later project update while legacy compatibility analysis is unlocked discards the whole combined result. A follow-up current run replaces the same producer/scope using its stable activation identity and a fresh partition fingerprint. Rebuilding the software projection from the append-only log restores the active output.

`AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges` passed via `cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.*`; CTest reported one target and 8.54 seconds. The first integration attempt revealed that `HypothesisProducerPublicationSet` installs its listed activation tags; emitting an additional `HypothesisSupportActivation` for a new producer tag caused a preflight conflict. The fixture now follows the production legacy-adapter convention and publishes the record, derivation, then the completed set only.

This verifies typed native output passage, but no production native semantic analyzer has migrated to this descriptor contract. It does not add automatic post-commit delta scheduling, safe output-bearing coalescing, per-work-item stale retries, or producer lookup persistence. See INC-30, the project test README, the test ledger, and the current execution report.

## Selected-layout materialization through RPC and generated C++ checkpoint (2026-10-09 UTC)

An explicit aggregate candidate is now consumable through `hypothesis/aggregate/materialize`. The endpoint rechecks the candidate against the latest pinned query, then lowers selected field assertions into the existing canonical `DataTypeDescriptor` graph and binds the root type to the existing generated-header service. The caller must provide object size and alignment; unknown selected meanings require an explicit byte-array fallback; overlapping assertions require an explicit union group. This preserves existing type mutation, revision, generated-source, and decompiler type-provider paths instead of introducing a parallel type store.

The candidate freshness fence permits an older displayed candidate revision only after every selected member is revalidated against current producer support. Complete candidates also require their known-field enumeration fingerprint to remain current. The resulting type batch commits at the latest pinned project revision. A project test interleaves an unrelated type update after candidate construction, proves materialization revalidates and succeeds, then withdraws a selected field producer and proves currentness becomes stale and a retry conflicts.

The RPC integration exercises a real same-offset native union candidate, obtains currentness immediately before materialization, supplies an explicit 0x60-byte extent and eight-byte alignment, verifies the canonical struct/union type and generated header, and retries the request idempotently. Focused core, project, RPC, and frontend checks passed. The first RPC attempt after reading the generated header failed because the test itself kept an `ifstream` open while asking Windows to replace the read-only file; closing the test handle before the idempotent retry resolved the fixture issue.

This connects explicit aggregate evidence to a durable canonical C++ type and generated source. It does not infer object extent/alignment, reinterpret overlapping fields without user union grouping, attach vector/span semantics, or infer unknown field types. Production semantic analyzers, arbitrary post-commit scheduling, the remaining F00-F28 scenarios, and broader replay/frontend/scale acceptance remain open. See INC-31 in the test plan, checkpoint 63 in the progress report, and the task execution report.

## Typed legacy-profile read-set checkpoint (2026-10-09 UTC)

Promoted compatibility output now carries the standard `AnalyzerReadSet` contract for its primary artifact and loaded decoder. The project coordinator captures source SHA-256/byte size from its immutable PE provider; the adapter independently reloads the PE, requires exact identity with the session image and configuration, and checks the SLA bytes it loaded against the exact compiled-byte fingerprint retained by the project decoder. Both typed partitions are validated against a fresh project query and the original immutable providers before compatibility mutations or producer output are merged. Completed legacy candidate sets now store the canonical `analyzer-readset-sha256-v1` fingerprint, and their semantic version includes the effective option digest, completed analyzer set, and loaded decoder identity.

`ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` verifies the durable completed set uses the common read-set schema. `ProjectRuntimeTest.LegacyCandidatePromotionRejectsReplacedPrimaryArtifact` appends a parseable PE overlay after project load and verifies compatibility analysis returns a conflict without publishing producer activations. `AnalysisContextDecoderIdentity.UsesLoadedSpecificationFingerprint` proves legacy provenance comes from the translator's loaded bytes. The coordinator's prior global revision fence remains in place as an additional conservative guard.

This checkpoint covers the profile's primary PE and Sleigh decoder inputs. It does not yet declare per-analyzer reads, selectively rerun stale legacy work, or represent optional PDB/data-archive file contents as typed input partitions. Automatic post-commit scheduling, production native semantic producer sets, remaining F00-F28 acceptance, broad replay/RPC/frontend/scale validation, and the final full suite remain open. See INC-32 in the test plan, checkpoint 64 in the progress report, the test ledger, and the execution report.

## Post-commit native delta scheduling checkpoint (2026-10-09 UTC)

Each ProjectSession now installs a weak-capture event subscription only after durable recovery and legacy migration. A stable TriggerIndex is built from descriptors captured by AnalyzerRegistry. Matching committed events are deduplicated by the global sequence and copied into a mailbox bounded to 4,096 envelopes and 32 MiB of payload. Overflow switches to a full native refresh instead of losing trigger coverage. One background task drains causal delta batches for at most eight waves, invokes AnalysisCoordinator with the exact committed trigger events, and exits when no matching work remains. Automatic waves exclude LegacyAnalysisAdapter, preserving its explicit compatibility semantics. The current registered production descriptor checks entry materialization; semantic graph and field publication is still initiated through the explicit native decompilation completion hook.

The project commit lane is never blocked waiting for analysis or worker capacity. WorkerPool adds a second bounded deferred-submission lane, also capped at the configured queue capacity. Deferred jobs are promoted by priority and sequence as the primary queue opens. A newer trigger arriving during a failed wave causes one follow-up attempt, but a repeated failure without new cause is retained rather than busy-looped. Residual work after eight waves is submitted as a new worker job. If both bounded lanes are saturated, the retained mailbox is retried on the next matching commit or successful manual full analysis.

The delta coordinator path avoids loading complete event history on an ordinary wave. It uses the immutable trigger batch directly and, on a stale read-set retry, reads only from the first sequence after the batch watermark. AppendOnlyLog performs a lower_bound over its globally ordered recovered record index before filtering to the requested project. After the WorkerPool deferral change, focused project delta/retry and runtime queue/tail-read tests passed. The integration regression confirms unrelated type updates do not trigger work, PE load does, run-state events do not recurse, and each observed run has paired start/completion events.

This closes session-level automatic scheduling for the current native registry, not the broader producer migration. No production native semantic analyzer currently emits completed output sets from AnalyzerInput, and the 34-analyzer legacy profile is not scheduled automatically. Both bounded worker lanes may still reject when saturated; causes remain retained in memory until the next retry signal. Production semantic output migration, per-analyzer legacy currentness, data/scalar reference producers, remaining F00-F28 cases, and broad replay/RPC/frontend/scale gates remain open. See INC-33 in the [test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-33-post-commit-native-delta-scheduling), [progress checkpoint 65](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#65-automatic-post-commit-native-delta-scheduling-2026-10-09), the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the [execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## Durable analyzer-reference publication checkpoint (2026-10-09 UTC)

Successful complete promoted legacy profiles now publish one bounded
`AnalyzerReferenceSetStateChanged` event alongside ordinary analysis and
candidate publication events. Its stable producer/resource key scopes
replacement, its producer semantic version binds the complete effective
profile, and its typed read-set fingerprint identifies the immutable loaded PE
and compiled Sleigh inputs. Data, scalar, stack, external, access direction,
operand, stack displacement, and flow override facts are preserved in the
versioned payload. An empty successful set clears only that owner's old rows;
an incomplete or selected profile cannot claim absence.

`SoftwareModelProjection` reduces the event as an exact producer/resource
replacement and preserves listing-derived control-flow references and other
owners' rows. The existing range/source fingerprint includes access direction.
SQLite's `references_projection` now has an additive migration for older
four-column layouts and materializes each complete replacement in one
transaction. Event history presents a bounded count and sample without adding
row IDs to search text.

Focused coverage passes for reducer replacement/replay/fingerprint behavior,
SQLite migration and empty-scope deletion, and a real no-PDB PE complete legacy
profile followed by a selected partial run. This is durable reference output
for the promoted legacy profile only. It does not make native scheduler
analyzers publish their own reference sets, nor does it close optional
PDB/data-archive currentness, per-analyzer legacy inputs, or the full F00-F28
acceptance matrix. See INC-34 in the test plan and checkpoint 66 in the progress
report.

## Optional legacy artifact currentness checkpoint (2026-10-09 UTC)

Promoted compatibility profiles now capture explicitly consumed external file
inputs as content-addressed resources before analysis. The default profile adds
an adjacent PDB only when it enables PDB Universal; selected profiles add their
configured PDB when a PDB analyzer is enabled. Selected data-archive paths are
also captured when Apply Data Archives is enabled. Resource keys use stable
artifact-relative IDs, while managed paths remain runtime-only and do not enter
the durable fingerprint.

The runtime streams SHA-256 and byte count in bounded chunks. Artifact read
validation rechecks a managed file against the pinned identity immediately
before publication, so disappearance or any content change rejects the whole
compatibility output. The adapter copies captured files to a per-operation
temporary directory, verifies the copies against the pinned hashes, and points
legacy analyzers at those immutable copies. The temporary directory is removed
through RAII on successful, failed, or exceptional exits. PDB and explicit
archive resources join the existing primary-PE and compiled-Sleigh partitions
in the same analyzer read set.

`RuntimeExternalInputCurrentnessTest.ExternalFileCurrentnessTracksExactBytesAndAvailability`
checks same-size replacement and disappearance. The real project test
`ProjectRuntimeTest.OptionalPdbBytesChangeDurableLegacyReadSetAndCleanupStaging`
runs the complete profile with no sidecar, adds the fixture PDB beside a copied
PE, and verifies that the durable read-set changes and temporary staging is
removed. The focused runtime, no-PDB project, and PDB project checks passed.

This closes explicit PDB and configured data-archive file currentness for a
promoted profile; it does not split the combined legacy execution into
per-analyzer read sets or selectively retry stale work. Installed/default FID
databases, analyzer model/pattern files, source-language archive discovery,
automatic legacy refresh, production native semantic producer sets, and the
remaining F00-F28 and broad replay/RPC/frontend/scale gates remain open. The
existing PDB analyzer still does not establish CodeView identity match; this
checkpoint proves byte provenance, not that the configured symbols belong to
the PE. See INC-35 in the test plan and checkpoint 67 in the progress report.

## Bounded complete-profile stale-input retry checkpoint (2026-10-09 UTC)

When compatibility analysis finishes after the project revision or one of its
typed external inputs changes, the coordinator now marks that run
`superseded` durably and restarts the complete native-plus-compatibility
profile from fresh project history and resource identities. Restarting the
whole profile prevents native outputs from an earlier snapshot from being
combined with refreshed legacy output, and catches trigger events committed
while the compatibility lane was unlocked. Retries are bounded at two; a
continued change returns a conflict while leaving the completed attempts
explicitly superseded. Adapter conflicts and stale typed legacy read sets use
the same restart path. Closed-project and cancellation outcomes remain
fail-closed.

`AnalysisCoordinatorRetry.RefreshesNativeInputsAndRestartsFullProfileAfterUnlockedProjectChanges`
continues to exercise one native stale-input retry, then appends a second
function while the compatibility profile is unlocked. The coordinator now
re-runs native analysis against both functions before publishing, and replay
restores the final completed producer set. The focused project test passed in
`cmd /c build.bat project --test --gtest_filter=AnalysisCoordinatorRetry.*`
(one CTest target, 7.94 seconds).

The test also mutates the function collection during each retry attempt and
confirms exactly two full-profile restarts occur before the next stale attempt
returns a conflict without publishing. The strengthened focused test passed
in 8.31 seconds of CTest time.

This is bounded whole-profile retry, not per-analyzer selective legacy retry.
Repeated external-input churn can consume two full retries before returning a
conflict; the final full integration suite and broader F00-F28/API/replay
acceptance remain open. See INC-36 in the test plan, checkpoint 68 in the
progress report, the test ledger, and the execution report.

## PE/PDB identity validation checkpoint (2026-10-09 UTC)

Both production PDB paths now bind symbol application to the exact loaded PE's
CodeView identity. PDB Universal compares RSDS GUID bytes plus age or NB10
timestamp signature plus age using the parsed PDB identity before any name,
function, data, or bookmark mutation. Its missing, malformed, unsupported, and
mismatched cases fail closed. PDB MSDIA converts the same supported PE records
to DIA identity tuples and calls `IDiaDataSource::loadAndValidateDataFromPdb`
before opening a session or enumerating symbols. No configured, adjacent, or
staged PDB can silently contribute symbols for an unrelated image.

Ghidra's universal reader checks PDB identity in the legacy signature
verification path; its interactive path can offer a continue-on-mismatch
choice, while headless use rejects it. The native analyzer has no equivalent
interactive decision point, so strict rejection is intentional. The DIA
provider uses its SDK validation API. Portable universal-provider tests cover
RSDS and NB10 matching, mismatch, missing evidence, and rejection before
mutation. Windows MSDIA tests check a matching fixture and a mismatched PDB;
both provider-dependent cases are explicitly skipped on machines without the
registered DIA COM class. On this host, `0x80040154` confirmed that the COM
class is not registered, so those two provider tests skipped; the portable
Universal provider's matching and mismatch paths executed successfully.

Focused validation passed: `cmd /c services\analyzers\pdb_universal\build.bat
--test --gtest_filter=PdbUniversal.*` and `cmd /c
services\analyzers\pdb_msdia\build.bat --test --gtest_filter=PdbMsdia.*`.
The first MSDIA compile exposed DIA's non-const `GUID*` API signature; passing
a call-local GUID copy fixed compilation without making the parsed PE identity
mutable. This closes PDB-to-PE identity for the two registered native PDB
providers. Other PDB capabilities, per-analyzer currentness, analyzer model
resources, production semantic producer migration, remaining F00-F28 cases,
and the broader acceptance suite remain open. See INC-37 in the test plan,
checkpoint 69 in the progress report, the test ledger, and the execution
report.

## Durable terminal analysis-run checkpoint (2026-10-09 UTC)

After the coordinator commits `started`, a scope guard now persists `failed` or
`cancelled` when a later return exits without an already committed terminal
state. Successful `completed` and stale-work `superseded` markers disarm the
fallback. During `ProjectSession::close`, the session requests cancellation and
waits for the active coordinator before closing the event log. While closing,
the commit lane accepts only a single cancelled run marker. The guard restores
project state to `ready` unless the project is closing or closed, and logs a
sanitized error if it cannot persist the fallback marker.

`AnalysisCoordinatorRetry.FailedCompletionMarkerClosesStartedRun` injects a
single conflict when the normal `completed` marker is committed. It verifies
that the call still returns the original conflict, the durable event stream
contains `started` followed by `failed` for the same run, and project state
returns to `ready`. Focused project build/test and direct one-case execution
passed. `AnalysisCoordinatorRetry.ClosingProjectClosesStartedRunAsCancelled`
emulates shutdown during the unlocked analyzer window and verifies the same run
ends in `cancelled`, with the closing status retained for the session.

The fallback is best effort when the event store itself rejects all commits;
that condition is logged and the original analysis error is preserved. Broader
thread-level `ProjectSession::close` race coverage and the final full suite
remain open.

## F03 endpoint affine-address evidence checkpoint (2026-10-09 UTC)

The existing endpoint query retains the exact affine expression and leaves
`fixedFieldOffsetBytes` empty whenever the address has additional terms. The
Hypothesis List inspector now reads the first bounded page of endpoint-rooted
LOAD/STORE observations, renders value names from the same pinned DFG snapshot,
and navigates to each exact operation. An address such as
`p + 0x20 + index * 4` is described as possible indexing or pointer arithmetic;
the UI explicitly leaves scalar field identity, element type, and array extent
unknown. Incomplete scans and unresolved address operations remain visible.

Focused validation passed the core `AbiCallEndpointFieldAccess.*` case, the
frontend navigation and viewer tests (22/22), and the webview TypeScript
typecheck. The current regression verifies that the scaled index remains an
additional graph term with no fixed field offset. The UI labels the unresolved
address count as graph-wide because those accesses cannot be tied to this
endpoint; a separate budget-exceeded state prevents a discarded all-or-nothing
scan from looking like a successful empty result. This checkpoint makes the
evidence inspectable and protects scalar-field suppression; it does not add a
durable `ArrayHypothesis`/`ArrayFieldHypothesis`, infer array extents, interpret
multiple indexes, or cover endpoint-free function-entry array candidates.
Those F03 semantics and the final full suite remain open.

## Primary PE identity binding checkpoint (2026-10-09 UTC)

The public project descriptor carries the primary binary path but not a SHA-256.
The RPC-created `BinaryArtifact` therefore previously reached promoted legacy
analysis with an empty digest. Grafana Loki/Tempo showed that real-ready startup
rejected the unchanged fixture as `source_identity_mismatch`, then exhausted the
bounded profile retry. The loader had not copied its parser's source identity
back to project configuration before emitting `ProjectInputsChanged` and
starting the compatibility profile.

`PeLoaderService::load` now derives raw source SHA-256 and byte size from its
owned parsed image. Non-empty caller assertions are checked and rejected when
they differ. `PrimaryBinaryLoader` confirms its separately opened long-lived PE
memory image contains those same bytes, then stores the verified artifact
identity before committing initial facts. This keeps symbol metadata, memory
decoding, typed read sets, and promoted hypotheses attached to one exact binary
revision.

Focused PE identity tests and the path-only complete-profile project regression
pass. A post-fix real-ready profile subsequently reached `analysisStatus=ready`;
RPC reported the project open and complete before the project was closed. Tempo
contained the completed initialize operation. The selected operation's Loki
query returned no matching log rows, so that check did not establish log
coverage. This addresses one production integration failure; the broader
F00-F28 semantics, analyzer producer migration, and final full suite remain
open. See INC-39 in the [test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-39-bind-project-analysis-to-exact-primary-pe-bytes),
the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the
[execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## Public common struct-field RPC checkpoint (2026-10-09 UTC)

The common pinned `struct_fields` query now has a read-only RPC route for its
three typed roots and carries its query bounds, exact scope/context inputs,
snapshot lease, support records, SameType route provenance, and completeness
fingerprints. The frontend DTO maps and validators are being added with an
explicit inspector action to browse fields for a selected proposal's stable
type subject. The native F04 route will verify both context inclusion and
context-free exclusion through the public endpoint. Focused validation and
additional endpoint/node, multi-page, composition, and response-bound checks
are still pending at this checkpoint.

## F04 exact native phi-origin field checkpoint (2026-10-09 UTC)

The bounded function-entry field producer now handles a native High-SSA
two-input `MULTIEQUAL` when the merged pointer feeds a fixed-width memory
access. It accepts only the exact same-block phi residual; each ordered input
must trace through at most eight width-preserving COPY definitions on its
captured predecessor to one complete function-entry ABI pointer slot. The
producer maps each operand to its exact High-CFG predecessor edge and an exact
one of the paired entry CBRANCH routes. Each route receives its own exact guard
and DFG-scoped `StructFieldHypothesis.v1` context, preserving separate stable
ABI subjects and field IDs. It does not assert pointer equality, field type,
or a complete aggregate layout. Missing guard polarity, ambiguous route/slot,
unsupported transfer, nested phi, or incomplete graph evidence fails closed.

The core mutation case removes one entry-edge polarity from a freshly
re-exported matching CFG/DFG pair and verifies no phi fields are emitted. The
no-PDB F04 project fixture demonstrates the actual optimized graph: two
distinct pointer inputs, a native two-input `MULTIEQUAL`, and one `+0x20`
four-byte LOAD. The project query returns each row only under its exact
condition context; project close/reopen preserves candidate IDs and proof
eligibility. Its report
[`runtime/project/tests/reports/f04-native-phi-field-origins.md`](../../runtime/project/tests/reports/f04-native-phi-field-origins.md)
shows the operand-to-CFG-edge-to-ABI-slot route correspondence and both guard
IDs. The production function list carries both rows through RPC, and the
Hypothesis List displays the exact branch applicability, guard ID, and DFG
condition context.

Focused core, project, RPC, Webview, and typecheck validation passed, including
the incomplete-polarity rejection. Wider CFG path enumeration, nested/multi-
block phis, loops, general aliases, source type inference, and conditional
layout composition remain separate planned work; the full suite remains
reserved for the final integration gate. See [INC-46 in the test
plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-46-exact-native-phi-origin-struct-fields),
the [progress report](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#78-exact-native-phi-origin-fields-2026-10-09),
the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the
[execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## Bounded indirect call-target resolution checkpoint (2026-10-09 UTC)

The DFG association pass now resolves a unique bounded High SSA constant for
an exact same-site raw/High `CALLIND`. Candidate validation recomputes this
summary from the retained expression graph and checks both opcode number and
opcode spelling. Unsupported, dynamic, cyclic, or ambiguous expressions stay
unresolved. The RPC row uses `highConstantValue`, an empty storage-piece list,
and a decimal `resolvedConstantValue`, preserving full-width addresses across
JavaScript. The extension contract accepts the new evidence kind and rejects
missing or malformed decimal values while remaining compatible with older
rows of the two existing evidence kinds.

The separate `CallTargetHypothesis.v1` relation revalidates the raw call,
High-target row, constant, and already-known exact body candidate at the same
resource/entry. It therefore enables indirect target ownership, ABI argument
and return endpoints, and durable replay without resolving unsupported
expressions or forcing callee decompilation.

Focused core tests passed for the constant evaluator, graph-summary mutation,
opcode spelling mismatch, codec, and indirect target rule. The focused project
test passed its late-callee graph publication path with indirect argument and
return endpoints and replay. The RPC serializer-only wrapper passed and emits
`8192` as the decimal string for the synthetic address; frontend contract
validation passed 36/36 plus extension typecheck. An attempt to include the
production RPC page integration test stopped before its page assertions:
`BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts`
passes through the real graph page after the shared broad-profile fixture
excludes optional `pdb-msdia`, whose machine-specific DIA COM registration is
covered by dedicated provider tests. The test checks the `v3` graph overlay
and pins follow-up reads to the returned snapshot so a post-publication
revision increment does not make stable graph identities appear stale. The
RPC serializer and frontend contract checks also pass. See INC-40, progress
checkpoint 73, the test ledger, and the task report.

## F03 durable endpoint array-candidate checkpoint (2026-10-09 UTC)

The endpoint affine scan now has a durable `ArrayFieldHypothesis.v1` output.
Candidates retain a stable pointee subject, exact call context, pointer width,
access width, byte displacement, canonical signed index strides, and unknown
extents. A complete exact ABI endpoint and callee DFG are required. Every
matching access contributes an independent recipe. The publisher accounts
for these rows in the shared bounded transaction, re-derives them before
append, and the hypothesis store repeats validation on replay. Insertion of a
forged offset or a candidate without its exact SameType premise fails before
the project revision changes. Independent withdrawal and reopen preserve the
expected eligible/inactive states; the same type subject can retain distinct
candidate contexts for different callers.

Focused core and project regression commands passed. The fixture was adjusted
to select the intended ABI slot and exact endpoint context after an extra
register input introduced additional legitimate endpoint alternatives; the
first two stale count assertions failed, and the corrected focused project
run passed. The existing Hypothesis List still renders affine observations
without exposing these durable rows, and no function-entry-only array
publisher exists. Scale-one and pointer-width mismatch coverage, path guards,
extent inference, broad migration acceptance, and the final full suite remain
open. See INC-41, checkpoint 74, and the execution report.

## F03 durable array-candidate RPC and Hypothesis List checkpoint (2026-10-09 UTC)

`hypothesis/endpoint/array-fields` now reads one pinned ABI endpoint and its
callee DFG, re-derives conservative indexed-member proposals, and returns only
rows already present in the durable hypothesis registry. The bounded page
includes eligibility, byte offsets, signed strides, unknown extents, exact
supporting operation IDs, total count, and explicit scan completeness. Invalid
endpoint identity and page bounds are covered by the real-backend service
integration; the method is declared read-only and emits bounded telemetry.

The Hypothesis List requests this page from the same snapshot as endpoint
accesses, verifies snapshot identity and contiguous offsets, and displays each
persisted candidate's displacement, pointer/access widths, signed strides,
unknown extents, support count, eligibility, and exact graph links. Incomplete
scans and frontend page truncation are disclosed; they are not presented as a
complete empty result. Focused navigation, viewer, and RPC-client tests passed
47/47, contracts built, and the webview typecheck passed after it was rerun
sequentially behind the contracts build.

The focused core derivation filter passed with scale-one, negative-stride,
zero/folded-constant, multidimensional, and pointer-width-forgery coverage. A
positive production RPC fixture now also publishes and reads an actual
persisted array row, exercising the end-to-end backend serialization path.
Function-entry-only array candidates, path/branch guards, evidence-based
extents, and broader migration/scale gates remain open.

## F03 residual-index candidate checkpoint (2026-10-09 UTC)

Real native endpoint access data exposed a gap between address inspection and
durable array inference: the normalizer kept a width-changing index producer
as a `residual` atom, with the exact outer scale in its term coefficient, and
the array producer rejected every residual term. The producer now preserves
such terms as possible dimensions when the coefficient and complete endpoint
evidence are exact. The opaque index semantics and any constant hidden inside
it remain unknown; the candidate keeps an unknown extent and no inferred
element type. It also leaves the trusted base displacement at zero when the
constant cannot be separated from the residual index.

Core coverage creates an unsupported width-changing `INT_SEXT` value, verifies
the stride-four candidate, and rederives its support recipe. The real no-PDB
RPC fixture independently generates two accesses whose residual SSA terms
have coefficient four, proves that the durable candidate is visible through
`hypothesis/endpoint/array-fields`, and validates its support count, access
width, pointer width, unknown extent, and conservative zero displacement.
`cmd /c build.bat core --test
--gtest_filter=ArrayFieldHypothesis.*:AbiCallEndpointArrayField.*` and the
focused RPC filter for
`BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination`
passed. See INC-43 and the current progress report. Function-entry-only array
publication, path-sensitive guards, extent evidence, and full F00-F28
acceptance remain open.

## F03 durable function-entry array-candidate checkpoint (2026-10-09 UTC)

The array producer now accepts an uncalled function's complete pointer-width
entry ABI slot as the unscaled affine root when each LOAD/STORE is in the exact
body-entry CFG block. The immutable `ArrayFieldHypothesis.v1` remains keyed by
the exact ABI profile/ordinal type subject and retains byte offset, access and
pointer widths, canonical strides, unknown extents, and a body/DFG-framed
context. Every memory operation contributes its own body+DFG recipe. Repeated
raw-use observations for one logical profile/ordinal/class/storage slot are
deduplicated for subject selection; distinct ABI profile interpretations stay
separate hypotheses. Unresolved rooted accesses discard partial support, and
accesses outside the exact entry block are not asserted unconditional.

Project publication, pre-append validation, registry insertion, and replay
rederive this path. The uncalled F04 source export produces one candidate from
its indexed LOAD/STORE pair; project close/reopen retains both independent
recipes and current eligibility. The production function-scoped hypothesis
list also returns the persisted row. The Hypothesis List summarizes offset,
widths, strides, unknown extents/type, eligibility, and links to the exact
support operations from the pinned body/DFG recipes.

Focused core, project, RPC, and frontend checks passed, including alternate ABI
profile preservation, entry-block rejection, uncalled native publication,
replay, function-list visibility, and exact UI graph navigation. This closes
the direct entry-slot producer/publication/query slice of F03. Branch/path
guards for accesses beyond the entry block, independently justified extents,
automatic element-type inference, broader F00-F28 migration coverage, scale
gates, and the final complete test suite remain open. See [INC-44 in the test
plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-44-durable-function-entry-array-candidates),
the [progress report](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#76-durable-function-entry-array-candidates-2026-10-09),
the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the
[execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## F03 exact function-entry array path guards (2026-10-09 UTC)

The entry-array producer now admits a non-entry indexed access only when it
enumerates all relevant entry-to-access paths within fixed resource bounds,
the relevant CFG is acyclic, and every edge on those routes has a complete,
exact CBRANCH condition. Edge polarity is normalized against the exact
condition DAG; a route is the conjunction of its edge guards, and the access
guard is the disjunction of all complete routes. The canonical path formula is
stored in the version-2 ArrayField payload while the v1 schema and stable
identity recipe for unguarded entry-block arrays remain unchanged.

This support is intentionally narrow. Relevant unconditional or unknown
edges, absent/widened conditions, unsupported switch/goto/loop-exit cases,
cycles/backedges, unreachable blocks, or exhausted CFG/path/guard limits make
the derivation fail closed and discard partial rows. It does not infer array
extent or element type, and does not yet propagate conditions through
unconditional transfers or support loops and general joins.

The core filter checks exact and inverse branch polarity, recipe revalidation,
and missing-polarity rejection. The uncalled source-built F04 fixture performs
indexed accesses under `index != 0U`; project publication and replay preserve
the guard, the production function-scoped RPC still exposes the row, and the
Hypothesis List communicates its captured-path applicability alongside exact
operation navigation. Focused core, project, RPC, frontend, and typecheck runs
passed. See [INC-45 in the test plan](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-45-retain-exact-branch-path-guards-for-function-entry-arrays),
the [progress report](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#77-exact-branch-path-guards-for-function-entry-arrays-2026-10-09),
the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the
[execution report](../../tasks/2026-10-09_01-21-52_hypothesis-system-integration.md).

## Public pinned common struct-field RPC checkpoint (2026-10-09 UTC)

The shared `IHypothesisQuery::struct_fields` path is now exposed as the
read-only `hypothesis/struct-fields` RPC for tagged type-occurrence,
supported ABI-endpoint, and exact DFG-node targets. The handler preserves
scope and condition filters, opt-in context composition, bounded traversal and
candidate paging, snapshot leases, independent completeness/fingerprint
fields, active support recipes, ordered SameType routes with per-edge contexts
and guards, full-width decimal offsets, and the 1 MiB response cap. It records
bounded target and result telemetry at the RPC boundary.

The native F04 integration queries both exact guarded phi-origin fields under
their matching DFG context on the function-list snapshot, checks identity,
guard, support, route, revision, and fingerprints, and confirms that omitting
the context excludes each row. It reaches the same evidence through the ABI
endpoint and matching DFG nodes and rejects a missing node value ID and an
oversized page. Method metadata verifies direct dispatcher registration and
read-only classification. The Hypothesis List issues this query only after an
explicit user action and continues bounded pages with the same snapshot;
frontend tests verify the two-page flow and malformed nested route rejection.

Focused validation passed: three selected CTest entries in 32.94 seconds,
43/43 Webview tests, 37/37 extension backend DTO tests, contracts build, and
both frontend typechecks. A later production F05 RPC case verifies explicit
cross-call context composition: strict mode excludes the leaf field, opt-in
mode returns it with the ordered four-edge route and both static-call contexts
on the same snapshot. The same F05 production query enumerates persisted field
candidates with `pageSize=1` across distinct offsets and verifies that snapshot
identity plus the read-set and enumeration fingerprints stay fixed. A focused
synthetic service-boundary test also proves 256 long-subject rows trigger the
1 MiB response guard with RPC code `-32002`. The query/RPC/UI vertical slice is implemented;
broader producer/UI and F00-F28 acceptance, scale checks, and final full-suite
validation remain open. See [INC-47](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-47-public-pinned-common-struct-field-query),
[progress checkpoint 79](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#79-public-pinned-common-struct-field-query-2026-10-09),
and the [test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

## Factored F05 SameType route checkpoint (2026-10-09 UTC)

Aggregate publication stores exact root/member SameType route certificates
instead of expanding a Cartesian product of route choices across all fields.
Each missing root/member relation gets one canonical proposition with
independently activated supported route recipes; the aggregate recipe consumes
that proposition once. Existing supported direct relations are reused as base
evidence to avoid circular certificates through SameType symmetry. Store and
project preflight independently rederive certificates and reject disconnected,
conditional, wrong-scope, or otherwise incomplete route premises.

Focused coverage includes a three-function chain with two `root→Y` proofs,
pre-append rejection of a forged disconnected route, close/reopen replay,
nine subjects with two routes each (512 possible products), 257-row field
pagination, complete membership staleness, and transitive support withdrawal.
The combined focused project command passed five selected GoogleTests inside
one CTest target. A follow-up withdrawal case confirms one route activation
can be retired while the alternate keeps the proposition and aggregate
eligible; the pinned snapshot and reopened project retain their respective
captured/current support states. Withdrawing the final route after reopen
makes the proposition and aggregate ineligible only in the new snapshot. See
[INC-48](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-48-factor-same-type-routes-before-aggregate-publication),
[progress checkpoint 80](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#80-factor-same-type-route-proofs-before-aggregate-publication-2026-10-09),
and [LAYOUT-01/02 in the test ledger](../../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

Open F05 work still includes deriving the aggregate from native multi-caller
call evidence, incremental membership refresh, and bounded large-component
behavior. Other layout selection and broader producer/UI gates also remain.

## Native constructor aggregate through scaled High Pcode (2026-10-12 UTC)

The no-PDB constructor pair at `0x140001FA0` and `0x140001EB0` now exercises
the project aggregation path end to end. The High `CALL` contains only its
target operand, so caller-side SameType inference uses the exact complete raw
Microsoft x64 call-boundary slot, maps it to one unique unchanged formal SSA
value, and requires that value to be an independent memory-address base in the
caller DFG. This closes the prior gap where caller parameters without a
same-instruction High operand row could not reach their call-boundary subject.
The recipe version advanced to v2 to distinguish the strengthened evidence
contract. Callee field inference consumes normalized memory accesses, so the
helper's `PTRADD(param_1, 1, 8)` and `PTRADD(param_1, 2, 8)` produce fields at
`+0x8`/4 and `+0x10`/8. The outer constructor contributes `+0x0`/8 and
`+0x18`/4. One explicit partial aggregate is published from the caller's
stable ABI subject with both exact SameType route edges retained.

Exact guarded field hypotheses remain conditional members in partial layouts.
The project regression verifies the exact `tag-equals-two` condition ID,
precision, and DFG context survive publication; complete layout creation still
rejects conditional members. The C-style preview shows member guards and
contexts. This preserves guard evidence but does not yet infer whether
different discriminator predicates are mutually exclusive, model default
routes, or publish a complete discriminated variant. LAYOUT-05/06 and F05
multi-caller aggregate refresh remain open.

Focused validation passed: the selected five-case project filter (one CTest
entry, 26.67 seconds), the selected eight-case core filter (one CTest entry,
0.08 seconds), the aggregate RPC integration (three CTest entries, 5.39
seconds), 18/18 focused Webview viewer tests, and Webview typecheck. See
[INC-49](HYPOTHESIS_SYSTEM_TEST_PLAN.md#inc-49-native-constructor-aggregation-through-scaled-high-pcode-and-omitted-call-arguments),
[progress checkpoint 82](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md#82-native-constructor-aggregate-through-scaled-high-pcode-2026-10-12),
the [project integration test](../../runtime/project/tests/project_tests.cppm),
and [`tasks/2026-10-12_02-41-40_hypothesis-system-integration.md`](../../tasks/2026-10-12_02-41-40_hypothesis-system-integration.md).
