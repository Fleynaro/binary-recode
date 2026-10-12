# Hypothesis System: Architecture and Service Extraction Assessment

**Assessment date:** 2026-10-13
**Scope:** Current repository architecture and the hypothesis implementation visible in this worktree. This is an architecture recommendation, not an implementation proposal or a claim that the broader hypothesis migration is complete.

## Executive recommendation

Moving substantial hypothesis *inference rules* into a dedicated in-process capability under `services` is promising and fits the project's existing architecture. Moving the entire hypothesis system out of `core` and `runtime` is not. The useful boundary is the algorithm boundary: services should decide which candidate propositions follow from immutable evidence; runtime should arrange the work, validate that its inputs are still current, and commit the resulting proposal; core should keep the stable types, schemas, contracts, and durable event vocabulary.

This answers the concern about “where the complicated logic lives” without demoting hypotheses from their intended conceptual role. A system concept can be central to the product and still have its inference implementation owned by a feature service. In this codebase, “service” means an in-process C++ capability with a contract and lifecycle, not a separate network process. The architecture specification says this explicitly in [Section 3](../../docs/ARCHITECTURE.md#L212).

Recommended direction:

1. Create a focused `services/hypotheses` capability, initially as a static library and a service-focused test target.
2. Extract producer and interpretation algorithms from large core modules in small rule-family slices. Start with the ABI call argument/return endpoint derivation because it has a clear pair of immutable graph inputs and a clear set of candidate outputs.
3. Keep canonical hypothesis values, codecs, event schemas, read contracts, event replay, registry state, support activation/withdrawal, indexes, project revision checks, and commit ordering in their current layers.
4. Split resolver policy from registry access only after the producer boundary works. Do not make the first extraction an attempt to move every resolver, projection, and lifecycle operation.
5. Do not make this a separate process or RPC service at this stage.

The short version is: **move inference policy into a hypothesis service; keep the hypothesis model in core and its durable lifecycle in runtime.**

## What “move it to a service” could mean

These alternatives have very different costs and should not be treated as one decision.

| Interpretation | What moves | Assessment |
| --- | --- | --- |
| In-process feature service | Rule implementations and producer orchestration move into a library under `services`; runtime calls it with a stable snapshot and receives proposals. | Recommended. It matches how the repository describes feature services and preserves a single project transaction and event history. |
| Whole subsystem relocation | Domain values, event codecs, registry, support graph, resolver, projection, and project commit behavior all move under `services`. | Not recommended. It would put persistent state and project lifecycle in the wrong layer and either violate dependency direction or duplicate it. |
| Out-of-process service | Hypothesis engine runs in another process and is called through RPC. | Not justified by the current architecture or workload. It adds revision consistency, serialization, failure, deployment, and graph transfer problems without a demonstrated need. |

The user's concern is primarily about *centralizing complicated decisions and testing them*. That requires the first option, not the second or third.

## Current architecture and where the work lives

The architecture specification defines the current intended layers as follows: core owns immutable domain values, contracts, and event payloads; services perform feature operations and return immutable results or proposals; runtime owns lifecycle, scheduling, event storage, projections, and project composition. The corresponding rules are in [Architecture Section 3.1](../../docs/ARCHITECTURE.md#L252), and the services overview says that services do not write the event log or SQLite; runtime owns persistence and commit order in [services/README.md](../../services/README.md).

Hypothesis behavior currently crosses those boundaries in recognizable ways:

| Responsibility | Current location | What it owns today | Suggested destination |
| --- | --- | --- | --- |
| Stable proposition and evidence vocabulary | [hypothesis.cppm](../../core/domain/hypothesis.cppm), plus the domain modules below | Identity, stable IDs, hypothesis/derivation values, canonical proposition data. | Keep in core. These values must be understood by event replay, query contracts, RPC, tests, and future consumers without importing a concrete service. |
| Typed hypothesis payloads and codecs | [high_pcode_graph.cppm](../../core/domain/high_pcode_graph.cppm), [abi_call_endpoints.cppm](../../core/domain/abi_call_endpoints.cppm), [condition_expression.cppm](../../core/domain/condition_expression.cppm), [struct_field.cppm](../../core/domain/struct_field.cppm), [array_hypothesis.cppm](../../core/domain/array_hypothesis.cppm), [type_relations.cppm](../../core/domain/type_relations.cppm), and [type_aggregate.cppm](../../core/domain/type_aggregate.cppm) | Versioned payloads, canonical encoding, stable identity construction, required-reference rules, and some producer algorithms. | Keep the stable values and wire/durable schemas in core. Move producer decisions out selectively; several modules mix both responsibilities and should be split rather than moved whole. |
| Durable history | [hypothesis_events.cppm](../../core/events/hypothesis_events.cppm) | Versioned record, derivation, activation, withdrawal, and producer-publication event payloads. | Keep in core/events. Persisted bytes are a compatibility contract. |
| Query and service contracts | [project_query.cppm](../../core/contracts/project_query.cppm) | Read-only project/hypothesis query APIs, including typed and pinned query results. | Keep stable cross-layer contracts in core/contracts. Consider a narrower read-only hypothesis query facet if it makes the producer request smaller. |
| Registry, support, and indexes | [hypothesis_store.cppm](../../runtime/hypotheses/hypothesis_store.cppm) | Event projection state, validation, indexes, support grounding, activation lifecycle, withdrawal, producer replacement, and pinned read views. | Keep in runtime. This is stateful projection/lifecycle work, not a feature's inference policy. |
| Replay and projection | [software_model_projection.cppm](../../runtime/projections/software_model_projection.cppm) | Rebuilds hypothesis registry state from durable events and publishes pinned snapshots. | Keep in runtime. It must remain available even when no fresh analysis is being run. |
| Rule execution and proposal assembly | [project_session.cppm](../../runtime/project/project_session.cppm) | Runs graph-related rules, combines outputs, verifies existing records/supports, stages publication events, and commits them under the project revision. | Leave transaction/orchestration in runtime; delegate derivation to the service. |
| Candidate resolution | [hypothesis_resolver.cppm](../../runtime/hypotheses/hypothesis_resolver.cppm) | Traverses supported candidates/recipes from a concrete store read view, honors pins and bounds, and returns a coherent selection or explicit holes. | Split in a later phase: runtime supplies a consistent candidate/support snapshot; a stateless service policy can rank/select it. Keep query access and application in runtime. |
| Staleness and read-set validation | [read_set_currentness.cppm](../../runtime/analysis/read_set_currentness.cppm) and project preflight | Determines whether evidence read by a producer still matches the current project state. | Keep revision and publication enforcement in runtime. A rule service may describe its read set, but cannot accept its own stale output. |

This is already a *distributed architecture*, but not necessarily a bad one. Stable types, algorithms, persistence, and orchestration are different responsibilities. The problem is that some inference algorithms currently sit in `core/domain`, while other related rules are called and coordinated in a very large runtime module. That makes it harder to discover the complete rule set and harder to run all relevant logic through one service-oriented test seam.

### The most consequential current seam

The native graph publication method begins at [ProjectSession::publish_candidate_graph_hypotheses](../../runtime/project/project_session.cppm#L4066). The completed native decompilation has already returned; this is not a hook inside native decompilation. In the post-decompilation publication path, runtime creates the exact-owner CFG/DFG records using [create_function_graph_hypothesis_records](../../core/domain/high_pcode_graph.cppm#L2980), decodes those graph payloads, and immediately calls function-entry struct and array inference in [project_session.cppm](../../runtime/project/project_session.cppm#L4204). Conditions, edge guards, call targets, call/return endpoints, endpoint fields, arrays, and support/event drafts are staged in the same broader publication operation.

Some rules need two functions. When the exact caller and callee graph pair is already in the pinned view, runtime can derive the ABI endpoint in the same publication pass; the current call is visible at [project_session.cppm](../../runtime/project/project_session.cppm#L4942). When the second graph arrives later, runtime revisits the stored counterpart and derives the link at [project_session.cppm](../../runtime/project/project_session.cppm#L5126). This is a useful service boundary: the service can be called with either one completed graph or an exact graph pair, while runtime decides *when* the evidence exists and commits a complete batch. Extracting the algorithm does not require an extra decompilation or a new scheduler stage.

The implementation files show that the seam is meaningful in size. A local line-count check found approximately 3,214 lines in `abi_call_endpoints.cppm`, 3,171 in `high_pcode_graph.cppm`, 3,910 in `hypothesis_store.cppm`, 763 in `hypothesis_resolver.cppm`, and 7,651 in `project_session.cppm`. These counts include declarations, comments, codecs, and blank lines; they are only indicators of review surface, not a complexity score. They do show why moving whole files would be blunt: the large core modules contain both durable data definitions and derivation logic, while the runtime modules contain both operations and storage-oriented details.

## What should be extracted first

The best initial service boundary is **proposal production over immutable graph evidence**. It should be a normal in-process capability that accepts a bounded, revision-identified input and returns deterministic proposal values. It should not own the project, event store, SQLite, projection, registry, or a live mutable decompiler.

### First extraction: ABI call and return endpoint rules

The model and rule are currently concentrated together in [abi_call_endpoints.cppm](../../core/domain/abi_call_endpoints.cppm). The module declares candidate/result types and codecs, then implements argument binding at [line 1026](../../core/domain/abi_call_endpoints.cppm#L1026), endpoint-rooted field analysis at [line 1441](../../core/domain/abi_call_endpoints.cppm#L1441), function-entry field analysis at [line 1535](../../core/domain/abi_call_endpoints.cppm#L1535), caller-side pointee SameType derivation at [line 2604](../../core/domain/abi_call_endpoints.cppm#L2604), and return binding at [line 2858](../../core/domain/abi_call_endpoints.cppm#L2858).

The argument fallback illustrates why rule ownership benefits from a visible feature boundary. The normal evidence is the caller's High call-argument-use overlay. Only when there are no High call-argument candidates at all for that exact call may the current rule use a complete raw pre-clobber ABI register snapshot. It still needs a matching exact callee entry value, profile, slot, and storage. It does not fill one missing High slot if other High candidates exist, and it cannot invent a callee DFG parameter that is absent. This bounded behavior is recorded in the [deep dive, Section 7.3](HYPOTHESIS_SYSTEM_DEEP_DIVE.md#L206). Keeping the raw fallback beside the primary endpoint rule makes its trigger and negative cases easier to see and test. It is a graph-matching fallback, not an RPC/runtime fallback.

The service should produce exact candidate rows and their evidence/provenance. Core should continue to own the durable payload schema, rule-version strings and stable identity/encoding contract. Runtime should check the result against the pinned graph pair, compare it with prior producer output, and append events atomically.

### Next rule families

After ABI endpoints are extracted and behavior is characterized, consider these groups:

| Rule family | Likely algorithm work for the service | Core data that should remain |
| --- | --- | --- |
| CFG/DFG hypothesis construction | Map one complete native decompilation export into exact body-owned graph propositions and provenance. Current factory is in [high_pcode_graph.cppm](../../core/domain/high_pcode_graph.cppm#L2980). | CFG/DFG payload types, codecs, limits, canonical hashes, graph-local IDs, and stable owner references. The codec half of the 3,171-line module should not move just because the factory does. |
| Conditions and edge guards | Interpret supported High-P-Code boolean expressions, associate exact branch edges, compute guarded applicability, and fail closed on unsupported or over-budget control flow. See [condition_expression.cppm](../../core/domain/condition_expression.cppm#L678). | Condition/guard identities, payload schemas, precision values, Boolean expression values, codecs, and durable versions. |
| Struct fields and arrays | Convert exact DFG memory accesses into fixed-offset or affine/scaled access candidates; derive guards and preserve per-access support evidence. See [endpoint and entry rules](../../core/domain/abi_call_endpoints.cppm#L1441) and [array rules](../../core/domain/array_hypothesis.cppm#L1). | Field/array payloads, canonical offset/stride representation, validation invariants, stable subjects, and rule version identifiers. |
| SameType inference | Decide when evidence supports a relation at a particular interpretation level, scope, and call context; return the relation and exact evidence. | Type-occurrence vocabulary, the SameType payload, guard/context fields, canonical relation identity, and durable codec in [type_relations.cppm](../../core/domain/type_relations.cppm#L19). |
| SameType route/query policy | Choose compatible proof routes and contexts over supported relations. Runtime currently gathers supported edges and calls the pure route helper from the store read path. | Runtime indexes and support state remain with the registry. Whether the bounded route search belongs in the service should be decided later, because it currently participates in query and currentness semantics. |
| Aggregation/materialization | Group supported field candidates into complete/partial aggregate proposals and materialize only under the current explicit policy. | TypeAggregate payload/schema and relation to field/SameType IDs. Keep final application of selected layouts in the existing project commit boundary. |
| Resolver policy | Rank candidates, pick coherent recipe alternatives under closure/attempt budgets, and report holes. | Stable candidate query, grounded eligibility, hard-pin validation, support closure, and read-view epoch belong to the runtime registry/query boundary. |

Do not start by extracting every row in this table. “One hypothesis service” should be a clear owner with small rule modules, not one new 10,000-line module. Keep rule families separately testable and versioned.

## Why an in-process hypothesis service is promising

### 1. It gives inference rules a recognizable owner

Today a reader may need to follow a core domain module, a large ProjectSession publication method, runtime store validation, and a read/query adapter to understand one proposition. A service folder with an explicit producer catalogue provides one place to discover which evidence is consumed, what rule version is applied, what proposition can be produced, and what failure/budget behavior is expected.

### 2. It separates feature policy from generic runtime machinery

Runtime should know that it has a candidate proposal, a project revision, and an atomic commit to perform. It should not decide what raw Low-Pcode evidence means for a missing High argument, which DFG operations establish a field, or whether a branch route carries a usable guard. Those are hypothesis-specific interpretations. This agrees with the architecture rule that a service performs an operation while runtime owns infrastructure, and that runtime should not decide what a P-Code rule means in [Architecture Section 3.2](../../docs/ARCHITECTURE.md#L267).

### 3. It can make meaningful unit tests smaller and more direct

Most derivation policies can be tested from immutable graph payloads, exact scopes, and bounded input snapshots. A service suite can test the positive rule, a near-miss, ambiguous evidence, stale/incomplete evidence, budget exhaustion, and determinism without opening a project, SQLite database, event log, or native decompiler. That shortens iteration and makes negative evidence explicit.

Centralization alone does **not** guarantee tests. The tests have to be deliberately reassigned: pure inference tests under `services/hypotheses/tests`; model/codec/invariant tests under `core/tests`; support, replay, and epoch tests under `runtime/tests`; and publication/currentness/reopen tests under `runtime/project/tests` and RPC integration. The current suite already shows this split in [core/tests/CMakeLists.txt](../../core/tests/CMakeLists.txt), [runtime/tests/CMakeLists.txt](../../runtime/tests/CMakeLists.txt), and [runtime/project/tests/CMakeLists.txt](../../runtime/project/tests/CMakeLists.txt).

### 4. It permits a proper producer API instead of one giant callback

The current publication method has to resolve graph records, read prior state, run several rule families, reconcile producer outputs, build events, and coordinate endpoint pairs. A service interface can expose named operations such as graph proposal, same-function candidate derivation, caller/callee linking, and candidate resolution. Runtime remains the caller and transaction owner. This makes the orchestration visible without copying runtime state into a service.

### 5. It supports the original “hypotheses are the knowledge model” direction

Hypotheses may be the common representation of recovered knowledge while the producers remain replaceable services. The integration plan says the selected program should eventually be derived from immutable hypotheses and that competing interpretations and their separate support must coexist in [the integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md#L11). Putting producers beside decompiler, analyzers, PE loader, and debugger clarifies that different capabilities can contribute to one knowledge model. It does not mean hypotheses are less important or merely optional decoration.

### 6. It creates a controlled extension point for future evidence sources

Decompiler graphs are only one source of evidence. Future analyzers, debugger traces, PDB/imported types, binary lifting, or cross-function analyses may propose hypotheses using the same core vocabulary. A hypothesis service can host shared derivation policies while producers for each evidence source remain separately testable. A central store still remains a runtime concern because the store has to reconcile provenance from all those producers.

### 7. It improves rule telemetry and budget visibility

Rule-level spans and bounded counters can be emitted around meaningful producer operations: graph pairs considered, candidate rows accepted/rejected, fallback selected, budget exhausted, incomplete evidence, and result completeness. Runtime can separately record revision, publication outcome, and activation changes. The distinction makes it easier to say whether a failure came from a rule refusing evidence or the commit path rejecting stale output.

### 8. It may reduce compile and review fanout

Core currently exports algorithm-heavy modules used by core tests and runtime project code. Moving producer implementations behind a service module can reduce how much domain implementation every core consumer imports and make the broad module boundary smaller. The benefit depends on splitting schema and policy cleanly; moving a whole module containing codecs would instead increase service dependencies and preserve the same fanout.

### 9. It matches a pattern already used for other capabilities

The services tree contains per-capability libraries, adapters, and focused tests; for example, [the PE loader service](../../services/pe_loader/CMakeLists.txt) builds a service target and a separate service test executable in [services/pe_loader/tests/CMakeLists.txt](../../services/pe_loader/tests/CMakeLists.txt). Analysis algorithms also live under services while their manager and scheduler live in runtime, as stated in [Architecture Decision 21.9](../../docs/ARCHITECTURE.md#L2148). Hypothesis producer logic fits that same split more naturally than putting every algorithm in generic core.

## Reasons not to move the whole system

### 1. The model must be lower-level than its producers

Hypothesis identity and payload values are read by event codecs, projection replay, RPC/query code, runtime validation, and potentially several producer services. If the types themselves move under one concrete service, core contracts/events would either depend upward on a service implementation or define duplicate “service” and “domain” versions of the same record. Both outcomes undermine the reason for the core layer.

The stable records are part of the project vocabulary; the inference implementation is a replaceable capability. These are not the same ownership decision.

### 2. Durable events and replay cannot be owned by a producer service

The service may propose a new record, but the event log and projection must continue to reconstruct that record after restart even if no new analysis runs. Event payloads are persistent compatibility formats in [hypothesis_events.cppm](../../core/events/hypothesis_events.cppm). Projection replay is in [software_model_projection.cppm](../../runtime/projections/software_model_projection.cppm), and project writes go through a revision-checked runtime commit path. Services are explicitly prohibited from owning SQLite and event-log writes in [services/README.md](../../services/README.md).

If those concerns move to the new service, it is no longer a feature algorithm boundary; it becomes an alternative runtime with a different persistence owner.

### 3. Support semantics are stateful registry behavior

The store tracks immutable records, derivation recipes, activation tags, withdrawals, mandatory owners, indexes, grounded eligibility, producer output sets, and pinned read views. A withdrawal may invalidate descendants while preserving a conclusion with another independent derivation. A feature service should not mutate this shared state or take responsibility for whether a project can replay. Runtime is the right owner of those lifecycle guarantees.

Some pure graph calculations could eventually be extracted from the store, but store mutation and projection semantics should not be relocated as part of “centralizing the rules.”

### 4. Runtime remains more than a thin wrapper

Even after producer extraction, runtime must still select the right pinned project revision, decide whether a counterpart graph is available, serialize or own input snapshots for asynchronous work, revalidate the service read set, stage replacement/withdrawal events, serialize writes through the project commit lane, apply the projection, publish notifications, and reject stale results. These are correctness responsibilities, not accidental glue. The goal should be a smaller and clearer runtime coordinator, not a runtime with no policy or lifecycle responsibilities.

### 5. The current large modules mix model, codec, and algorithms

`abi_call_endpoints.cppm` contains both schema/encoding and several endpoint, field, and SameType rules. `high_pcode_graph.cppm` contains graph payload/codec work and the graph-to-hypothesis factory. Moving either file whole would make a service own durable schemas and stable identity rules, while core still needs those types. The extraction therefore needs source-level separation and may require new `.cppm` modules and module re-exports.

### 6. A service that depends on concrete runtime storage reverses the architecture

The new service must not import `HypothesisStore`, `SoftwareModelProjection`, SQLite, or a concrete `ProjectSession`. Doing so would create an upward dependency and make the rule tests use a real project registry. It should accept immutable core values and a read-only contract/snapshot instead. Runtime composition can then depend on the service, as the existing [runtime/project target](../../runtime/project/CMakeLists.txt) already depends on concrete feature service targets.

### 7. Extraction can centralize code without centralizing understanding

A large new service class can become another place where every rule family, query, validation, and publication detail accumulates. A good owner is not one giant implementation. Use small submodules by evidence family with shared proposal helpers and rule-version conventions. Keep the catalogue and routing visible in a short service README.

### 8. Existing test coverage is intentionally cross-layer

Service unit tests cannot prove replay, event ordering, activation withdrawal, SameType-context isolation, currentness, or reopen behavior. If integration tests are moved or deleted because a new service has “coverage,” regressions will be easier to introduce. The architecture should move the *rule tests*, not eliminate the lifecycle tests.

### 9. IDs, rule versions, and historical support make behavior migration-sensitive

Hypothesis IDs and derivation IDs are canonical and become durable references. Moving code must preserve canonical payload bytes, record identity, recipe identity, and producer version when semantics are unchanged. If behavior changes, producer/rule versions and replay/preflight behavior need an explicit compatibility decision. A refactor that accidentally changes a derivation identity can look like withdrawal and replacement rather than a transparent move.

Historical events cannot rely on today’s inference code being rerun to recreate their original output. The store must replay what was recorded. For ongoing validation or producer replacement, however, current rule versions may rederive outputs. The migration must preserve both facts.

### 10. A separate process adds costs the current model avoids

The project uses one in-process project session and commit lane. An external service would require serializing large graph inputs, agreeing on the exact revision and support view, handling service restarts/timeouts, versioning RPC payloads, deciding whether proposals remain valid after process failure, and correlating telemetry across a new boundary. The current architecture explicitly says a project is in-process and no network service boundary is required in [Architecture Assumptions](../../docs/ARCHITECTURE.md#L2234). No code evidence currently shows that process isolation is needed for hypothesis computation.

## Recommended ownership after extraction

| Keep in core | Put in services/hypotheses | Keep in runtime |
| --- | --- | --- |
| Hypothesis, derivation, activation, subject, scope, graph, condition, type-occurrence, endpoint, field, array, and aggregate value types. | Rules that interpret graph or other evidence and produce candidate propositions and derivations. | Project lifecycle, event log, projection, replay, SQLite, registry state, index maintenance, support activation/withdrawal, producer-set replacement, and query snapshots. |
| Canonical payload codecs, schema versions, durable event payloads, canonical IDs, required-reference vocabulary, and stable cross-layer query/service contracts. | ABI endpoint candidate matching, raw fallback policy, ABI returns, CFG/DFG-to-proposition conversion policy, guard/condition derivation, field/array candidate derivation, SameType inference policy, and later resolution scoring. | Choosing the correct input revision and when to run a producer; passing immutable input; stale-read preflight; event-draft and activation construction; atomic commit and post-commit publication. |
| Generic diagnostics, IDs, budgets represented in cross-layer request types where appropriate. | Rule-specific diagnostics, bounded traversal, deterministic candidate ordering, explicit incomplete/budget outcomes, and rule-level metrics. | Operation context, cancellation and project generation, commit ordering, lifecycle errors, registry read leases, and telemetry for commit/replay results. |

### Resolver split

The resolver is a special case. The current [HypothesisResolver](../../runtime/hypotheses/hypothesis_resolver.cppm#L69) is instantiated with a concrete `HypothesisStore` and reads a `HypothesisReadView`. That mixes two responsibilities:

1. Obtain one consistent view of eligible hypotheses and sufficient recipes from the registry.
2. Pick candidates/recipe alternatives under scope, pins, ranking signals, closure bounds, and attempt budgets.

The first belongs to runtime because the store owns the epoch and support truth. The second is candidate-selection policy and can become a stateless service function over a copied/pinned candidate snapshot. Do not make the service lock the registry while exploring alternatives. Keep hard-pin existence/scope validation and application of a selected result at the runtime/query boundary. This gives the selection algorithm a clean test seam while preserving consistent reads.

### SameType split

SameType is also not one thing. The payload and interpretation level are core vocabulary; producing a relation from ABI/DFG evidence is feature inference; deciding which active, scope/context-compatible routes connect occurrences is a query over registry state. Today that query is split: the store gathers indexed, supported relations, then invokes core route logic; `read_set_currentness` also uses typed hypothesis state to capture dependencies.

Keep the payload and identity in core. Move only the *evidence-to-relation rule* in an early extraction. Decide later whether route evaluation moves to the service, and if so expose it as a pure algorithm over a bounded list of supported relation values. The runtime must still supply only currently supported records from one pinned revision. Do not move support eligibility or query indexing into the service as part of that refactor.

## Proposed service contract and call flow

The preferred service contract is a pure or mostly pure operation over immutable inputs. It can be synchronous first; asynchronous scheduling can remain with runtime.

1. Runtime resolves one supported body candidate and completes the native decompilation as it does today.
2. Runtime creates canonical CFG/DFG payloads and captures the project revision, body owner, ABI profile, scope, and any counterpart graph/query evidence needed by a rule.
3. Runtime passes a bounded immutable request to the hypothesis service. Use copied, immutable graph/value data or a snapshot that is safe for the full call. Do not expose `HypothesisStore`.
4. The service returns a deterministic proposal result: proposition records, derivation records, proposed support/output identities, exact read dependencies, diagnostics, and an explicit completeness outcome such as complete, incomplete evidence, or budget exhausted. It must not silently return a partial batch when a rule's contract requires all-or-nothing output.
5. Runtime validates the read-set fingerprint/revision against the fresh pinned project state, rederives or preflights reserved producer payloads, reconciles prior completed producer output, and stages durable event drafts.
6. Runtime commits one event batch through the existing project commit lane, updates the projection, and exposes the new pinned query view.

Cross-function work follows the same pattern. Runtime calls the service with the newly completed graph and exact stored counterpart graph when available. When a counterpart does not yet exist, runtime records an incomplete/not-ready outcome or simply defers that pair; when the second graph later arrives, runtime calls the same service operation again. The rule service does not schedule decompilation and does not guess that missing evidence is a negative result.

An API sketch, not a required final type design:

| Request/result concept | Required contents |
| --- | --- |
| Analysis request | Operation/cancellation context if needed; base project revision; exact body/CFG/DFG IDs and payloads; ABI profile and scope; optional exact call target/counterpart graph; rule-family selection and limits. |
| Proposal result | Canonical immutable proposition and derivation values; producer namespace/version; evidence read set; completeness state; deterministic diagnostics and bounded counts. |
| Runtime commit request | Expected revision; complete producer output set; record/derivation/activation/withdrawal drafts; currentness revalidation result. |

If a stable contract is used by multiple services or public adapters, define it under `core/contracts` in the same style as [decompiler](../../core/contracts/decompiler.cppm) and [analyzer](../../core/contracts/analyzer.cppm). If it is private composition between one runtime project target and one service, keep rule-specific implementation DTOs private to the service boundary and avoid prematurely expanding the universal contract surface.

Important invariants for the contract:

- Input represents one exact graph/body identity and one known revision; graph-local NodeRefs must not escape their owner.
- Candidate outputs are deterministic for equal input, rule version, and limits.
- Ambiguous, incomplete, unsupported, and budget-limited cases are explicit and fail closed where current rules do.
- The service cannot activate, withdraw, or delete existing support itself.
- The service cannot append events or mutate a projection.
- Runtime is the authority for whether the inputs are still current and whether the proposal may be committed.
- Durable IDs, codec bytes, and rule-version compatibility are explicit review points.
- Long-running service work should not hold the store's shared read lock. Runtime should provide an owned immutable snapshot or a bounded DTO, then reacquire current state for preflight.

## Build, documentation, telemetry, and test consequences

An implementation would need a new `services/hypotheses/README.md`, `CMakeLists.txt`, source modules, and focused tests. Register the directory from [services/CMakeLists.txt](../../services/CMakeLists.txt), add its target to the `recode_services` aggregate, and link it from `recode_runtime_project`; do not make `recode_runtime` depend upward on it. The root target graph already adds `services` before `runtime/project`, while `runtime/project` links the other feature services in [its CMake file](../../runtime/project/CMakeLists.txt). A dedicated build selector would be helpful for the focused service loop; the current [build.bat modes](../../build.bat#L50) have service and feature modes but no hypothesis-specific mode.

The test ownership should look like this:

| Test layer | What remains covered there |
| --- | --- |
| `core_domain_tests` | Canonical IDs, codecs, schema-version compatibility, structural invariants, and value-level boundary checks. Move only tests whose purpose is producer decision policy. |
| New hypothesis service tests | Each producer rule's exact positive/negative cases, ambiguity, completeness, budget behavior, determinism, fallback selection, and output recipe identity. |
| `recode_runtime_tests` | Store validation, duplicate identity, independent derivations, support activation/withdrawal, owner invalidation, scope/guard behavior, index/query consistency, read-view epochs, and replay semantics. |
| `recode_project_tests` | First-decompilation publication flow, late counterpart linking, event batch atomicity, stale revisions, pre-append revalidation, producer replacement, and reopen results. Preserve the existing source-built F10/F01-style reports. |
| RPC/frontend integration | Public contract, query/selection behavior, stable paging, and user-visible interpretation of the committed data. |

Add tests at the service boundary before moving a rule. Then move one rule family and run its focused test target plus the owning project integration cases. Do not substitute a service unit test for an end-to-end event/replay assertion.

The service should emit operation-level structured telemetry for useful aggregate boundaries, not per-node hot-loop logs. Keep project operation/trace context flowing from runtime. Useful bounded results include producer family, input graph count, candidates produced, unmatched/incomplete evidence count, fallback use, budget status, and elapsed stage time. Stable IDs may be diagnostic fields where existing policy permits, but do not log serialized graph payloads or full request bodies. Runtime separately records revision/preflight/commit outcomes. Existing hypothesis component levels are documented in [runtime/hypotheses/README.md](../../runtime/hypotheses/README.md).

## Migration plan with decision gates

### Phase 0 — Characterize before moving

- Inventory producer functions, runtime call sites, validators, event rules, and owning tests for one selected family.
- Record canonical output/recipe IDs and golden report results for current behavior, including expected negative cases.
- Decide which version string governs the producer and how the service reports incomplete/budget outcomes.
- Do not rename durable event kinds or change payload bytes during a code-only extraction.

**Gate:** There is a direct list of inputs, outputs, current call sites, and tests for the first family. If not, keep researching instead of creating a generic service API.

### Phase 1 — Establish the library seam

- Add `services/hypotheses` with a small README and focused target/test executable.
- Define a minimal immutable request/result and a single service operation for the first rule family.
- Call the new service from `ProjectSession` behind the existing publication flow, preserving runtime event construction and commit logic.
- Keep old and new paths comparable during characterization if that can be done without maintaining two long-lived implementations.

**Gate:** Service tests pass on owned graph payloads; runtime/project golden output and stable identities are unchanged.

### Phase 2 — Move ABI argument and return endpoint matching

- Move High-call candidate matching and the no-High-candidates raw boundary fallback as one cohesive policy family.
- Move return candidate matching alongside arguments or in the immediately following slice, keeping their shared profile/ownership assumptions visible.
- Retain model payloads, codecs, `required_references`, stable IDs, and runtime query/store validation in core/runtime.
- Preserve both same-pass and late-link call sites.

**Gate:** Existing positive and forged/ambiguous cases pass; fallback only runs under its existing trigger; missing exact callee input produces no endpoint; event identities and the F10-style golden remain stable unless a separately approved semantic change is recorded.

### Phase 3 — Move same-graph producer rules

- Extract condition/guard generation, entry fields/arrays, and CFG/DFG proposition construction in separate steps.
- Keep a single output-batch/commit boundary in `ProjectSession`.
- Make unsupported or over-budget evidence explicit rather than permitting partial outputs to masquerade as complete producer results.

**Gate:** Direct service tests and current project publication/replay cases pass; exact path/context and negative-case behavior is preserved.

### Phase 4 — Review SameType, aggregate, and resolver boundaries

- Move SameType *inference* first, preserving current scoped/contextual relation payloads.
- Only then decide whether SameType route enumeration and resolver ranking deserve an algorithm service. Their runtime callers need a stable pinned support snapshot first.
- Keep support grounding, indexing, activation, and projection mutation in runtime.

**Gate:** Support withdrawal, alternate proof preservation, pinned-query epoch behavior, and currentness tests still pass.

### Phase 5 — Remove transitional code and refresh architecture docs

- Remove duplicate or obsolete exports only after all callers and tests have migrated.
- Update core/service/runtime READMEs, the integration plan/progress report, module lists, build target aggregation and selectors.
- Reconcile architecture documentation, especially the current [Section 20](../../docs/ARCHITECTURE.md#L2028), which still describes hypotheses as a future knowledge projection even though the runtime now contains a substantial event-backed hypothesis registry. The conceptual future selected-program goal can remain, but the current implementation status should be accurate.

**Gate:** There is one authoritative producer implementation per rule family, a visible source map, and all test layers still cover their ownership.

## Decision matrix

| Decision | Recommendation | Reason |
| --- | --- | --- |
| Keep hypotheses as the common knowledge representation | Yes | This is compatible with the integration plan and supports competing explanations and independent evidence. |
| Move every hypothesis type out of core | No | Durable values and events are shared vocabulary below services. |
| Move inference algorithms out of core into `services/hypotheses` | Yes, incrementally | This is the main policy seam and addresses rule discoverability/test isolation. |
| Move registry, support activation, invalidation, replay, and event publication into the service | No | Those are runtime state, persistence, and project transaction responsibilities. |
| Make runtime only a generic wrapper | No | Runtime must retain lifecycle, currentness, scheduling, support state, projection, and commit invariants. |
| Split resolver candidate policy from concrete store access | Likely, after producer extraction | It can centralize selection policy, but the current resolver is tightly bound to a pinned runtime read view. |
| Run the hypothesis engine out of process | No, absent new evidence | It conflicts with the documented in-process model and creates consistency/serialization problems. |

## Risks and mitigations

| Risk | Why it matters | Mitigation |
| --- | --- | --- |
| Service imports runtime storage | Creates an upward/circular dependency and defeats service-level unit testing. | Accept only core values and a read-only snapshot/contract. Keep `HypothesisStore` and `ProjectSession` out of the service's public API. |
| Large module moved wholesale | Mixes durable schemas and algorithm policy and makes event/API ownership unclear. | Split payload/codec modules from rule modules before deleting the old exports. |
| Runtime and service both make semantic decisions | Produces duplicate rules and divergent edge cases. | Let service produce candidate results; let runtime enforce revision, lifecycle, and commit invariants only. Document exactly which layer owns each validation. |
| Existing rule semantics shift accidentally | Canonical IDs, derivation identity, or producer replacement may change. | Characterize output IDs and reports before moving; use explicit rule versions for semantic changes. |
| Unit tests replace integration coverage | Replay or invalidation bugs escape. | Preserve the four-layer test matrix above and keep golden event/reopen cases. |
| One new service becomes a god module | Complexity moves folders without becoming comprehensible. | Subdivide by graph, ABI, guards, fields/arrays, SameType, and resolution; keep shared utilities small. |
| Expensive work blocks registry writers | Store read view holds a shared lock while consumers inspect a consistent epoch. | Copy bounded immutable input and release the read lease before rule traversal; revalidate under runtime before commit. |
| Architecture documents disagree | Developers cannot tell whether hypotheses are current infrastructure or future work. | Refresh Section 20 and current progress/plan after the boundary is accepted. |

## Final assessment

The proposal is **strongly promising as a feature-service extraction of inference rules**. It directly addresses rule discoverability and makes a central hypothesis rule suite possible. It is **not promising as a wholesale relocation of the hypothesis system**, because the system includes durable types, event schemas, projection replay, support lifecycle, and project transaction semantics that intentionally belong below or beside feature services.

The desired outcome is not “hypotheses are no longer core.” It is: **hypotheses remain the central knowledge model; a dedicated in-process hypothesis service becomes the clear owner of how evidence produces candidate knowledge; runtime remains the owner of when that work runs and whether its proposals become durable.**

## Source map

Use these as the shortest route into each subsystem:

1. [Core domain overview](../../core/README.md) and [domain-specific overview](../../core/domain/README.md): stable records, graph payloads, conditions, fields, arrays, relations, and aggregates.
2. [Hypothesis identity](../../core/domain/hypothesis.cppm), [durable event types](../../core/events/hypothesis_events.cppm), and [query contracts](../../core/contracts/project_query.cppm): shared vocabulary and compatibility contracts.
3. [ABI endpoint rules and payloads](../../core/domain/abi_call_endpoints.cppm), [graph records](../../core/domain/high_pcode_graph.cppm), [conditions and guards](../../core/domain/condition_expression.cppm), [SameType](../../core/domain/type_relations.cppm), [fields](../../core/domain/struct_field.cppm), and [arrays](../../core/domain/array_hypothesis.cppm): the main inference/model seam to split.
4. [Runtime hypothesis overview](../../runtime/hypotheses/README.md), [registry](../../runtime/hypotheses/hypothesis_store.cppm), [resolver](../../runtime/hypotheses/hypothesis_resolver.cppm), [projection](../../runtime/projections/software_model_projection.cppm), and [currentness](../../runtime/analysis/read_set_currentness.cppm): state, support, replay, query, and stale-result rules.
5. [Project orchestration](../../runtime/project/project_session.cppm) and [project overview](../../runtime/project/README.md): first-decompilation publication, same-pass rules, cross-function late linking, preflight, and commit.
6. [Architecture specification](../../docs/ARCHITECTURE.md), [service overview](../../services/README.md), [service build aggregation](../../services/CMakeLists.txt), and [project target dependencies](../../runtime/project/CMakeLists.txt): intended layering and integration points.
7. [Integration plan](HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [progress report](HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), and [system deep dive](HYPOTHESIS_SYSTEM_DEEP_DIVE.md): intended knowledge model, current completeness, producer behavior, and known limits.
