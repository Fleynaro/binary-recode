# Source Materialization Service Extraction Study

## Executive assessment

Moving source materialization out of runtime is justified. The feature has grown beyond an RPC presentation concern: it accepts revisioned analysis and user-edit inputs, transforms native decompiler data into compilable source, computes semantic and include dependencies, persists and publishes generated files, maintains source maps, and repairs or regenerates artifacts. These responsibilities are split across runtime RPC modules, a runtime-side decompilation index, a repository/file publisher, and VS Code consumers.

The recommended target is an in-process C++ service library under services/source_materialization, composed by the existing application. It should own source rendering, file composition, include planning, materialized-source maps, and source-specific invalidation rules. Storage and physical file publication should be supplied through ports with explicit consistency semantics. Runtime should retain project lifecycle, RPC adaptation, native analysis/decompilation, task scheduling, authorization/context, and transaction coordination. Native-analysis dependency extraction remains with its analysis owner; the source service consumes its revisioned results and adds dependencies of emitted source. Runtime should pass narrow, revisioned inputs through contracts instead of owning source syntax/rendering algorithms.

This should be an extraction behind explicit contracts, not a rewrite of the analysis pipeline or a new process. Large function bodies, maps, and bounded batches would otherwise incur serialization and copy costs. A separate library gives ownership and test boundaries while retaining cheap in-process data transfer. The migration must preserve the current behavior that emits C++ declarations and definitions with namespaces, includes, stable identifiers, and generated-source mappings.

The largest architectural distinction to preserve is that the current code has two different dependency graphs:

1. A render-time include graph among types and generated headers. It is derived from type layout and is used to decide includes, forward declarations, and cyclic-layout fallbacks.
2. A semantic reverse-dependency index from functions to globals, types, fields, parameters, returns, calls, and other analysis entities. It determines which generated artifacts need to be revisited after a change.

They have different keys, lifecycles, and correctness rules. The service may consume both, but should model them separately. Treating either as a single generic dependency graph would make incremental regeneration harder to reason about.

The current implementation already has meaningful scalability controls: paged function-generation work, a bounded reverse-dependency fanout, deferred inventory work for large catalogs, capped worker counts, and explicit cache limits. Those safeguards should be retained and moved behind service contracts. The current source tree and layout path still has bounded-catalog cutoffs, and type include edges are not a durable, independently maintained projection. The study did not benchmark the large-binary baseline, so the figures below are design budgets and estimates, not measured performance.

## Scope and inspected implementation

The investigation followed source generation, artifact storage and publication, dependency extraction and lookup, source-tree inventory, cursor-to-entity resolution, project composition, and the VS Code consumer. The main implementation clusters are:

| Concern | Current implementation | Role |
|---|---|---|
| Source RPC entry points and substantial embedded implementation | [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) | Contains project metadata preparation, grouped-file composition, type/global/function publication, file moves and caller-include repair, source-map preparation, and callback wiring. This is a major extraction target, not currently a thin adapter. |
| Function source construction | [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) | Restores durable build inputs, applies overlays, resolves symbols/types, and builds function text plus high-P-code and mappings. |
| Function artifact schema | [generated_function_artifact.cppm](../runtime/rpc/service/source/generated_function_artifact.cppm) | Runtime representation and serialization of rendered function output and associated mappings. |
| Global artifact representation | [generated_global_symbol.cppm](../runtime/rpc/service/source/generated_global_symbol.cppm) | Generated global-symbol model used by source rendering. |
| Text and header rendering | [text_builder.cppm](../runtime/rpc/service/source/text_builder.cppm) | Builds type/global/function declarations and definitions, namespaces, include sets, and grouped source text. |
| Type spelling and layout rendering | [type_rendering.cppm](../runtime/rpc/service/source/type_rendering.cppm) | Resolves printable type declarations, layout details, and fallbacks needed to generate C++. |
| Map construction and resolution | [mapping.cppm](../runtime/rpc/service/source/mapping.cppm), [resolution.cppm](../runtime/rpc/service/source/resolution.cppm) | Produces source ranges and resolves a source location to a stable entity/edit target. |
| File membership, manifests, caches, publication | [generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm) | Owns generated-file layout and repository-level persistence/cache/publication behavior. |
| Tree, inventory, and edit mutations | [tree.cppm](../runtime/rpc/service/source/tree.cppm), [mutations.cppm](../runtime/rpc/service/source/mutations.cppm) | Provides tree/catalog views and source-related state changes. |
| Existing source invariants | [source README](../runtime/rpc/service/source/README.md) | Documents output, cache, manifest, page, and file-publication invariants. |
| Function analysis inputs and provenance | [decompilation.cppm](../core/domain/decompilation.cppm) | Carries decompiled source, P-code, markup, CFG/DFG data, recovered variables, and instruction/source provenance. |
| Revision-pinned durable function inputs | [decompilation_snapshot.cppm](../runtime/decompilation_index/decompilation_snapshot.cppm) | Captures native results, fingerprints functions, persists builder inputs and dependency snapshots. |
| Semantic reverse dependency index | [dependency_index.cppm](../runtime/decompilation_index/dependency_index.cppm) | Defines persisted dependency coverage, edges, access paths, and bounded dependent lookup. |
| Generated-file domain and projection | [generated_source.cppm](../core/domain/generated_source.cppm), [generated source events](../core/events/generated_source_events.cppm), [project query contract](../core/contracts/project_query.cppm) | Models generated files and membership, emits state changes, and supports indexed bounded queries. |
| Project/task orchestration | [project_session.cppm](../runtime/project/project_session.cppm), [project_facade.cppm](../runtime/api/project_facade.cppm) | Creates/owns queues and indexes; currently exposes some concrete source/dependency dependencies and publication callbacks. |
| C++ service composition example | [function_id CMake](../services/function_id/CMakeLists.txt), [services CMake](../services/CMakeLists.txt) | Demonstrates a separate service library depending on core and being composed by the root build. |
| VS Code source consumer | [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts), [sourceMapping.ts](../../re-vscode/extension/src/sourceMapping.ts) | Sends cursor-based resolution requests and consumes mapped entities for navigation and edits. |

This report was rechecked on 2026-11-02 against the current working tree based on commit 1281340ed826fcc5684f9a7511b82288ece4e60b. The checkout contains staged and unstaged implementation changes, so the findings describe those inspected files rather than only the commit. No runtime experiment or benchmark was performed, and test-source inspection is not a claim that the tests passed.

The second review corrected material gaps in the first version: existing generation fencing was under-described; replacement of individual files was called atomic too broadly; the 256 MiB cache ledger was mistaken for an overall source-memory ceiling; a type-file threshold was described as a type-count threshold; grouped-file work and native re-decompilation were insufficiently distinguished; and the proposed persistence boundary did not account for separate authoritative-event, projection, runtime-queue, and filesystem commits. The revised design below makes these constraints explicit.

## Current architecture and materialized-source inventory

### Ownership is distributed across layers

The current source-materialization feature is not a single runtime class or subsystem. Its behavior spans at least four layers:

1. **Core domain and projection.** core/domain/generated_source.cppm defines generalized generated-source file state. Files have stable IDs, normalized relative paths, file kinds, ordering modes, namespace grouping/order, member identities, and revisions. The model enforces important constraints such as rejecting path traversal, duplicate membership, and incompatible function header/implementation roles. Generated-source events update persisted projection state and indexes. core/contracts/project_query.cppm already supports bounded queries for paths, file membership, owners, and cursor-paged file members.
2. **Runtime analysis/decompilation persistence.** The native result is captured with a revision/fingerprint and saved builder input. A separate dependency index records coverage and reverse lookup data. These records are in a runtime SQLite sidecar rather than being first-class source-service contracts.
3. **Runtime RPC source implementation.** The runtime/rpc/service/source modules perform code construction, file rendering, repository caching, source mapping, source-tree/catalog operations, and mutations. The backend_source_rpc.cppm adapter wires those operations to project and runtime state.
4. **Frontend navigation.** The extension sends a document path and cursor position to source resolution, caches recent lookups, and applies returned ranges/entities to navigation, references, renames, and listing interactions.

At review time the 11 source .cppm modules total 9,512 lines, and backend_source_rpc.cppm adds 9,955 lines. This approximately 19,500-line footprint excludes the decompilation index and project orchestrator. The extraction must include business logic embedded in backend_source_rpc.cppm; moving only the source subdirectory would leave much of the materialization workflow in runtime. The exact size is less important than the coupled responsibilities: RPC DTOs, rendering, artifact persistence, file composition, dependency lookup, and editor behavior.

### The inventory is deliberately bounded for interactive requests

The system does not intend to hydrate every function and instruction into the interactive project model. The source tree response combines file metadata, inventory-completeness state, generation status, and removed paths. Relevant bounds observed in the implementation and documentation include:

- The interactive project model retains at most 256 functions.
- A complete reusable function inventory is admitted only for small catalogs (up to 512 functions); a recent materialized-ID overlay is capped at 512, and IDs are resolved in batches capped at 64.
- workspace_initial_source_tree defers the ordinary initial tree above 4,096 functions or 4,096 type files. The latter counts file bindings, not type descriptors: one file can own many types. Function paths stay flat for smaller sets and use address-prefix grouping above 1,000. Default global-variable output is sharded in groups of up to 1,000.
- Explicit full function generation is a durable task flow rather than a source-tree side effect. It uses child pages of up to 2,000 functions; dependent fanout pages are limited to 500 identities.
- Type/source metadata can be cached as descriptors. The separate publish_project_headers path can walk the full imported type/symbol catalog when reusable header manifests do not suffice. Deferring the initial tree therefore does not prove all source preparation is selective. A selected-type mapping request starts from one indexed owner file and follows referenced descriptors; its work depends on that file and closure, not simply on one descriptor.

These are valuable resource guards, not service API semantics. The service contract should expose explicit page sizes/cursors and completeness/deferred status, so callers cannot accidentally turn a source-tree request into a project-wide load. The service should not depend on the current 4,096 threshold as a magic product rule; it should receive budgets and return a continuation or an explicit deferred result.

The existing generalized GeneratedSourceFile membership model is a suitable basis for the service, but it coexists with older type-to-file binding state. The extracted service should make one projection authoritative for membership and derive compatibility views from it during migration. Two independent membership sources would produce stale mappings and inconsistent dependency resolution.

The complete-function manifest is also distinct from per-function source readiness. GeneratedSourceRepository::has_current_function_manifest accepts an entire expected inventory and checks expected paths; it is not an O(1) proof suitable for every open or cursor request. Large-project readiness should use persisted per-artifact state and compact coverage summaries, and any full-tree audit should remain explicit or incremental. Partial inventory responses must never delete unseen files or replace a complete manifest.

## Current artifact pipeline

### Function input capture and decoding

Native decompilation is upstream of source construction. core/domain/decompilation.cppm holds richer data than a display string: original decompiled text, P-code operations/varnodes, markup, instruction links, variable/symbol facts, and analysis provenance. The decompilation snapshot path captures a revision-pinned result and function fingerprint, then persists an RPC-oriented builder-input envelope together with CFG/DFG/source artifacts and dependency information. Large serialized inputs are compressed; decoding is bounded (the current path documents a maximum payload of 512 MiB).

The function source builder restores this durable input rather than requiring decompilation every time. It selects the current canonical function identity/name, reconstructs the signature where possible, and preserves the native ABI shape when type recovery is incomplete. It then overlays user edits such as function, local, global, and type renames; resolves identifiers against known entities; constructs high-level P-code DTOs; and emits the generated source plus symbol and instruction mappings. The builder has a presentation schema version (currently 6) so a source-format change can rebuild presentation from retained native input without rerunning native decompilation.

The runtime artifact includes function source, signature, symbol entries, instruction mappings and coverage, local bindings, global symbol references, and high-P-code presentation data. These concerns should not all be one service-owned artifact:

- The service needs only the canonical, revisioned source-generation input and its relevant dependency closure.
- The native decompiler's rich analysis records remain owned by the analysis/decompilation side.
- P-code/CFG/DFG visualization can remain a distinct consumer artifact unless generated-source features need a specific projection of it.
- The source service owns generated text, compile profile, output digest, dependencies used for invalidation, source map, diagnostics, and publication status.

This split avoids transferring megabytes of unrelated analysis data for a one-function rendering request.

### Rendering and publication

GeneratedSourceTextBuilder and the type-rendering code produce declarations, definitions, namespaces, include statements, type bodies, globals, and function text. Names are sanitized and made collision-resistant; generated entities can be traced with stable-ID markers. Type rendering accounts for layouts, fields, enum values, unions/overlap, aliases, forward declarations, and unresolved or flexible members. Where the original layout cannot safely be expressed as ordinary members, the generator uses an opaque or byte-storage fallback rather than claiming a faithful field layout.

The repository layer combines generated content with file layout, caches, a durable manifest, and physical file writes. write_generated stages a sibling .tmp file and tries rename. Its Windows fallback removes the destination before retrying rename, so continuous atomic replacement is not guaranteed; readers can observe a missing path during that fallback. A process-local mutex serializes physical writes, but does not coordinate multiple backend processes. Identical bytes skip rewriting and preserve the read-only contract.

The shared runtime cache ledger defaults to 256 MiB of estimated resident cache memory, including category limits such as the 64 MiB generated-global category and its 32 MiB auxiliary search-index cap. This is not a bound on source-generation RSS. backend_source_rpc.cppm separately permits a reusable source metadata snapshot estimated at up to 256 MiB, and native results, decompression, parsed JSON, generated strings, SQLite cache/WAL mappings, and in-flight workers need additional memory. See the explicit budget proposal below.

Function publication has an important completion invariant: the queued function-generation task is not considered complete until both its .cpp and .h outputs are published. The project facade currently registers a source-publisher callback, and the task/queue path waits for that callback. This keeps runtime queue behavior coupled to a concrete source publisher. The future contract should express "materialize and publish this generation" as a typed operation/result, not as an unstructured callback invoked from generic orchestration.

Generation fencing is already implemented. SqliteDependencyIndex authorizes source output against the claimed task/run/lease, rejects older native artifact generations, and complete_after_output_publication marks source readiness only after publication. Runtime tests cover older-run supersession and delayed task completion. Extraction must preserve these invariants, not replace them with a weaker cache-only revision check.

These fences do not create one atomic transaction across project events, the project projection, runtime.sqlite, and physical source files. A function task can also share its physical .cpp or .h with other functions, so function-run fencing alone is not sufficient as the new contract's file-consistency rule. The service needs an additional desired file generation based on membership, fragment revisions, layout, overlays, renderer, and build profile. Recovery must reconcile staged files and maps against that file generation. The detailed publication protocol below distinguishes database visibility, filesystem visibility, and task completion.

### What is and is not established about compilable output

The renderer implements real C++ declarations and layout machinery, and existing integration coverage compiles generated aggregate headers and checks supported MSVC sizes, alignments, field offsets, and bit values. See [backend_service_type_model_tests.cppm](../runtime/rpc/tests/integration/backend_service_type_model_tests.cppm), especially GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi. That is meaningful compiler coverage, but it does not establish that an arbitrary recovered program links and runs.

In particular, render_global_file emits extern declarations; this path does not supply global storage definitions, initialized data, relocations, TLS initialization, or the original program's startup/link dependencies. A source file compiling in isolation, an aggregate matching its ABI, a whole target linking, and behavior matching the analyzed program are separate acceptance levels. The extracted service must report those levels and the missing prerequisites explicitly.

Type cycle-breaking and byte overlays can preserve declared storage extent without preserving typed field operations or proving behavior. If generated functions still access a field whose concrete declaration was replaced, source composition must either provide compatible accessors/rewrites or report the output as incomplete. Do not label an opaque fallback as behavior-preserving solely because sizeof matches. Likewise, recovered calling conventions, target pointer width, signedness, packing, imported API declarations, helper intrinsics, and executable entry points must be accounted for by the build/ABI contract.

## How updates and regeneration currently work

The current implementation has several localized update paths:

| Change | Current intended scope |
|---|---|
| Function body/signature or function-local overlay | Refresh the owner function through its durable lane; whether native work is reusable depends on input validity. Recompose its assigned physical files, which may contain other members. Signature changes can also affect callers. |
| Global symbol overlay | Republish the owning global header/shard, then queue functions found through reverse dependencies. |
| Canonical type edit | Republish the owning type file and revisit indexed dependent functions; layout and type-inference changes may require native re-decompilation, not merely textual substitution. |
| Generated-file layout or membership change | Update old/new file membership and affected outputs according to the changed grouping/path. |
| Missing or stale generated file | Repair from retained inputs/artifact state where possible, without native re-decompilation. |
| Presentation schema change | Rebuild presentation from the durable builder input; the version field makes renderer changes explicit. |
| Analysis revision/decompilation change | Refresh the revision-pinned function input, dependency coverage/snapshot, and affected generated artifacts. |

The persisted semantic dependency index tracks coverage as complete, partial, or unknown. This matters: "no dependency edges found" is safe only if extraction is complete. A missing/partial dependency record must not be treated as proof that an entity has no users. query_dependents is keyset-paged and capped at 500; larger fanout is continued as durable work. The dependency-fanout handler can queue a page and continuation atomically.

The extraction should make the invalidation decision explicit in a deterministic change plan. A mutation should:

1. Capture the old/new entity and membership facts needed for invalidation, and commit the domain mutation through its existing event/projection path.
2. Record a durable invalidation intent tied to the committed revision and determine the affected files, dependency lookup keys, and coverage requirements.
3. Admit bounded work and continuation through the existing commit gates, or consume a replayable outbox/checkpoint. Do not assume that the event log, projection, and runtime sidecar share one SQLite transaction.
4. Return quickly with a revision/task ID if work exceeds the synchronous budget.
5. Render only those items using the captured revision; reject publication if a newer revision superseded it.

This is compatible with the existing durable queue approach. The project limits are average server-side RPC response below one second and hard maximum three seconds; broader fanout belongs in incremental task work.

The current ProjectSession::commit uses before_append and after_boundary hooks to gate refresh work around append/projection visibility; enqueue_page makes a dependent page and its successor durable together. These are different atomicity boundaries. Preserve their append-failure and restart behavior when introducing service ports. A source service must not bypass canonical domain events by directly changing type/global/function projection rows.

## Dependency models

### Semantic dependencies used for invalidation

runtime/decompilation_index/dependency_index.cppm and decompilation_snapshot.cppm persist function dependency facts, coverage state, and access paths. Dependency keys include entities/facets such as functions, globals, types, fields, enum values, parameters, return values, memory, and calls. Access paths can describe nested pointer/field/array paths with stable roots and path segments.

The SQLite design includes records conceptually equivalent to function artifacts, dependency coverage, forward/reverse function dependencies, access sites, path segments, and backfill state. The reverse lookup is indexed by project, entity kind, entity ID/facet, and function identity. Dependents are fetched in bounded keyset pages (up to 500). The dependency-fanout handler can queue a page and continuation atomically.

This graph is shared analysis infrastructure, not wholly a source-renderer responsibility. Native dependency extraction from decompiler results should retain its analysis owner. The materializer consumes revisioned dependency facts through a core query contract and owns the additional edges created by emitted declarations, names, include paths, and support headers. The concrete SqliteDependencyIndex must not enter the public service contract.

There is also an important current fallback: backend_source_rpc.cppm uses function_users_from_reference_targets when moving declarations/globals to find directly affected callers through indexed binary references, including users absent from older or incomplete dependency records. Its synchronous limits include 50,000 reference rows and 512 target addresses per batch. This bounded fallback is not evidence that the semantic graph alone is complete; extraction must preserve its correctness role and move high-fanout work out of the request path.

### Include/layout graph used to produce compilable files

runtime/rpc/service/source/text_builder.cppm constructs a different graph for type headers during rendering. It maps type IDs to owning files, derives header dependencies from type references, distinguishes by-value requirements from pointer/reference cases, and uses forward declarations where a complete definition is not required. Strong definition cycles are analyzed through strongly connected components. The renderer retains a deterministic acyclic subset of include edges and handles cycle-breaking layout cases with byte-storage fallback where needed. Primitive/signature include requirements are handled separately.

The graph is currently derived for a shared render pass. SCC adjacency/visit state uses O(H + E) space, where H is the number of headers and E their candidate edges; type and ownership lookup dictionaries additionally depend on T type records, and descriptor payload is retained separately. Sorting/deduplicating paths/edges and following type chains add work beyond the linear SCC traversal. It is not a durable indexed graph with locally maintained edges. A change to one type can consequently require a broader planning pass than an ideal incremental service, depending on render scope.

For extraction, incrementally maintain type-to-file ownership and normalized include requirements. Also record the broader emitted-file graph: functions can include callee declaration files, global declaration files, and support headers. A move must repair those includes even if no native semantic input changed.

Updating SCCs is not automatically local. One added edge can merge previously separate components through a long path; one removed edge can split a large component. The affected reachability region can legitimately span all 40,000 types. Discover that region with bounded work and persisted continuation/visited state, or retain a measured full planning pass as explicit background work. Do not truncate traversal and claim correctness, or place it on project open. Deterministic ordering and cycle-breaking choices prevent unrelated churn, but changes within a genuinely affected component may require multiple headers to change.

The two graphs connect but should not be conflated: semantic dependency edges answer which functions/artifacts consume a changed entity; include edges answer which headers a generated declaration requires to compile.

## Source mapping and VS Code navigation

### Current end-to-end path

Function artifacts carry source maps while they are built. Mappings include function/declaration/call sites, types, fields, locals, globals, and instruction associations; coverage metadata indicates when instruction mappings are partial or unavailable. Grouping functions or declarations into a final generated file requires final offsets/ranges to be remapped after text composition. mapping.cppm builds the response DTOs.

The builder input is therefore more than a C++ body string. Its markup anchors, stable local identities, native storage/first-use scope, and operation/statement ownership enable edits, debugger source mapping, and instruction selection. A narrower typed contract must preserve those facts before high-P-code/CFG/DFG presentation is split away. In particular, a local cannot safely be reattached after native regeneration using only its name: optimized code can reuse storage and names across scopes.

Type mappings are often assembled on demand for a requested type/file by reading the generated header and finding stable marker-bounded regions, then mapping type names, fields, field names/types/comments/bitfields, enum values, aliases, and related layout elements to ranges. A selected-type source-map request can repair a missing indexed header; current mapping requests are not uniformly pure reads. Global resolution uses stable IDs and file/member ownership. resolution.cppm resolves a location to entity identity, parent/owner type, a candidate edit target, and source ranges. The source/resolveSymbol request accepts a file/cursor position and may use bounded global hints.

The extension-side generatedSource.ts obtains the active document and cursor, normalizes runtime-patch copies, and asks the backend to resolve a symbol. It keeps a small recent lookup cache (128 entries with a short 250 ms lifetime). sourceMapping.ts consumes half-open ranges and provides lookup behavior that maps fields/types/enums to their layout owner as needed. The same identities feed definition/type-definition, references, rename, and listing integration.

### Why the mapping belongs with materialization

The service must own the authoritative source map because it alone knows the exact emitted text, formatting, grouping, namespace wrappers, and output generation revision. Keeping the map in an RPC/frontend-only layer risks offsets becoming stale when the renderer changes a header or moves a declaration between files. The source text and map must be committed/published as one generation and carry the same digest and file revision. Runtime can expose source resolution as an RPC, but it should delegate the lookup to the source-materialization contract.

The service should provide both:

- **Point resolution:** indexed lookup by normalized file and line/range, returning the smallest relevant stable entity plus owner chain and revision.
- **Bounded map retrieval:** paginated map entries for a file/range or an entity, used by references, editor integrations, and diagnostics.

Do not serialize a million instruction mappings just to resolve a cursor. Instruction-address mapping should be queryable by address/range and paginated for broad coverage. Maps should have an explicit completeness indicator and support compact storage (for example, delta-encoded lines/offsets plus stable IDs), while the public contract returns ordinary range DTOs.

Ranges should declare their coordinate encoding. The current C++ path uses std::string_view byte offsets, while VS Code Position.character uses UTF-16 code units. Any non-ASCII text before a mapped token can make byte and editor columns diverge unless offsets are converted consistently. This is a concrete compatibility risk to address during extraction: persist canonical byte offsets or line/byte columns, declare the encoding, and convert at the service/RPC boundary using the exact UTF-8 source; alternatively persist both byte and UTF-16 coordinates if profiling shows conversion is too costly. Tests need Unicode identifiers/comments before mapped entities.

Mappings should use stable entity IDs and typed roles, not only text markers. Markers remain useful for recovery/reconstruction, but are not the identity contract. Every range should specify the generation, file ID/path, entity kind/ID, role (declaration, definition, use, field name/type, comment, instruction, etc.), half-open range, and optional owner/parent chain. resolve_cursor should return a stale-map response or current revision when the document generation no longer matches.

### Required mapping invariants

- Emit ranges while writing type/global declarations and function fragments wherever possible. If native text transformations replace or qualify tokens, transform their anchored ranges in the same pass. Searching for a name after rendering is ambiguous when names repeat in comments, strings, overloads, or different scopes.
- Keep fragment-local maps separate from file composition offsets. Removing include lines, stripping namespace wrappers, regrouping declarations, or changing sort order requires a new composition map; a constant line offset is insufficient for arbitrary rewrites. Preserve native statement/operation ownership used for source breakpoints.
- Include project identity and owner scope in keys. A field belongs to a specific type; a local belongs to a function and a stable native binding. Instruction lookup uses the target address space/module and can return several source ranges or files. A bare numeric address is not a sufficient request.
- Bind responses and frontend caches to a file generation/content digest. The current frontend refresh counter and 250 ms TTL reduce repeated work but are not a content-version handshake. A response arriving after a document refresh must be discarded unless its generation still matches.
- Keep runtime-patch/editable-document remapping distinct from canonical source maps. Patch-only lines must remain unmapped, as the current frontend already requires. If editable buffers are supported by the service later, give them an explicit document version and lineage; do not apply canonical ranges directly to changed text.
- Define deterministic resolution priority for overlapping ranges, such as a field-name token inside its field/type/function spans. Report unavailable or ambiguous identity instead of choosing a similarly named entity.

A proposed line/start-offset SQLite index does not by itself prove O(log M + K) point lookup for overlapping multiline intervals: a two-sided range predicate can still scan many earlier rows. Use file-member spans plus indexed per-line/token entries, or another measured interval structure, and test candidate rows visited. Entity-to-source references also need an occurrence index on emitted map entries. A native reverse-dependency edge identifies an affected function, not the exact textual declaration/use location.

Separate ensure-materialized submission from map/resolve reads in the new contract. The compatibility RPC adapter may submit repair for a missing header, but must return a bounded pending/not-ready result instead of hiding a large render or decompilation inside cursor resolution. Existing behavior and the frontend must migrate together.

## Proposed service boundary

### Placement and composition

Create a C++ library at services/source_materialization with its own CMakeLists.txt and English README.md per repository rules. It should depend on core/domain and core/contracts, plus the shared observability API, not on runtime/rpc, ProjectFacade, VS Code DTOs, or concrete runtime SQLite classes. Register it under services/CMakeLists.txt, following the existing services/function_id composition pattern. Concrete SQLite/filesystem adapters can remain in the infrastructure layer during extraction.

Initially keep it in-process. This allows the service to receive a single bounded entity bundle without JSON round-trips or copying large decompiler text. The service can still have an independent public contract, lifecycle, tests, and ownership. A future out-of-process split should require measured need and a versioned wire protocol, not be the first extraction step.

### Suggested core domain model

Add a domain module such as core/domain/source_materialization.cppm. The exact names can follow repository conventions, but the contract should have typed value objects for:

| Domain object | Required content |
|---|---|
| SourceEntityKey | Project ID, entity kind, stable entity ID, optional facet/member ID. |
| SourceRevision | Entity/facet revision, native-input fingerprint and semantic invalidation epoch, file-layout revision, overlay revision, renderer/schema version, and build-profile revision. A project revision is provenance, not a universal cache invalidator. |
| SourceBuildProfile | Language standard, target ABI/platform, defines, include roots, compiler options, required runtime/support headers, and profile revision/digest. |
| FunctionMaterializationInput | Function identity/signature, revision-pinned decompiled body, recovered parameter/local/global/type references, instruction/source provenance needed for mappings, overlays, and dependency snapshot/coverage. |
| TypeMaterializationInput | One type's canonical definition/layout, referenced type IDs and edge semantics, namespace, annotations, aliases/enums/fields, owning file/layout, and revision. |
| GlobalMaterializationInput | Stable identity, declaration/definition intent, type and linkage, target storage/address, alignment, TLS/const qualifiers, namespace, owning file, overlays, and revision. Definitions additionally require bounded initialization data and relocation/import expressions or an explicit missing-data diagnostic. |
| SourceDependency | Consumer artifact, dependency key/facet, access path when present, dependency kind, source revision, and confidence/coverage. |
| IncludeDependency | Header/type ownership edge, whether a complete definition is required, and deterministic reason/source location. |
| SourceRange / SourceMapEntry | File/entity IDs, role, start/end, coordinate encoding, generation and owner chain; half-open range semantics. |
| MaterializedArtifact | Stable artifact/file ID, path, kind, content or staged handle, digest, revision/generation, dependencies, maps, diagnostics, and publication status. |
| MaterializationChangePlan | Bounded affected entity/file IDs, invalidation reasons, continuation cursor/task requirement, captured revisions, and estimated work. |
| SourceChangeBatch | Durable change/event identity, old/new entity and file ownership, changed semantic facets, tombstones, and committed revision. Required for deletion and path/membership moves. |
| SourceInputSnapshot | Immutable operation-scoped resolver handle and captured revision set; its lifetime and release rules prevent mixing inputs from different project states. |
| NativeInputValidity | Native fingerprint, semantic epoch, extractor/input schema, and whether retained native facts remain valid for this requested generation. |
| SourceReadiness | Separate native, dependency, rendered, published, compiler, linker, and behavioral validation states with diagnostics. Unknown/partial is never silently promoted to validated. |

The named domain/contract modules can be umbrella exports. Follow the repository's one-primary-class-per-module convention with dedicated .cppm files; do not put all service classes into one large interface file.

The function input should not embed every project type, global, or function. It should contain the function's own durable build input and reference IDs; a resolver supplies the exact referenced records in set-oriented, bounded batches. For high-fanout types, header regeneration should not copy all functions into an input object. This distinction keeps data proportional to requested/affected records.

All resolver calls for a build must refer to the same immutable snapshot or a validated set of captured per-entity revisions. Holding a SQLite read transaction throughout native work or filesystem publication can pin WAL pages for too long; fetch a bounded immutable bundle, release the reader, and validate relevant revisions at commit. An oversized closure must yield continuation/background work rather than falling back to an unbounded all-project vector.

Generated output must carry a build profile/project manifest. Recovering readable C++ is not by itself proof of a reproducible executable. The profile should describe the declared C++ language version, target ABI, compile definitions, include directories, compiler options, generated dependencies, and any runtime support layer. Where the original binary has unavailable compiler/linker metadata, record that limitation and diagnostics rather than inventing a "same binary" guarantee. The long-term objective is behavior-preserving, runnable reimplementation; bit-identical output is only a defensible claim when all relevant build/link inputs are known and validated.

### Suggested core contracts

Add a contract module such as core/contracts/source_materialization.cppm, with interfaces conceptually equivalent to:

| Contract | Responsibility |
|---|---|
| ISourceMaterializationInputs | Fetch exact function/type/global inputs, referenced entities, layouts, overlays, and build profile by stable key/revision, using bounded set queries. |
| IEntityDependencyQuery | Query revisioned semantic dependencies, coverage, and indexed reference fallbacks through pages. Shared with analysis; source-specific emitted-file/occurrence edges remain source-owned. |
| ISourceMaterializationRepository | Atomically update source-owned generation metadata, fragment/file dependencies and maps within its declared storage boundary. Expose typed conditional commits and bounded queries, not a generic transaction implying atomicity with external stores. |
| ISourceMaterializationPublisher | Stage unique temporary files, serialize publication by physical file, verify desired generations, publish files, and reconcile interruption. State explicitly whether a guarantee is per-file, service-visible batch, or immutable build snapshot. |
| ISourceMaterializationService | Plan changes, materialize requested entities, retrieve file/source maps, resolve cursor/address, and enumerate bounded inventory pages. |

Expected operation shapes:

- plan_change_page(change_batch, cursor, budget) returns bounded affected files, dependency continuations, coverage gaps, and required work kinds (render, compose, native refresh, validate, remove).
- render_function_fragment(function_id, native_validity, snapshot, budget) is a worker operation returning source text, local maps, consumed dependency revisions, and diagnostics. It can return native_refresh_required; runtime schedules that analysis before retrying.
- compose_file(file_id, desired_generation, fragment_page, budget) combines current fragments and layout into a physical file/map generation. This is separate from changing one function fragment.
- materialize_type(type_id, revision, options) accepts one type and the bounded include/definition closure required for its header.
- materialize_global(global_id, revision, options) updates the owning shard/header and its map/dependency records.
- publish_generation(file_batch, expected_generations) uses the explicit protocol below and returns committed, superseded, retryable, or partially_published status.
- resolve_cursor(file_id/path, generation, line, character, encoding) returns the most specific entity and owner/edit targets without scanning the project.
- map_file(file_id, generation, range, cursor, limit) returns a bounded map page; resolve_address(target_address, generation/filter, cursor, limit) handles one-to-many instruction-to-source lookup.
- inventory_page(cursor, limit, filters) returns file/member records with explicit total/completeness semantics; no unbounded list-all API.

Contract operations should be deterministic and idempotent for the same input revisions and renderer version. They should accept cancellation/deadline/budget context for expensive closure resolution. Result types must distinguish stale input, incomplete dependency coverage, missing analysis facts, unsupported layout, retryable publication failure, and valid-but-degraded source.

The budgets must include bytes, output/map entries, query rows, CPU/deadline, and outstanding work, not only entity counts. These render/compose operations are worker APIs and can exceed an interactive request's duration. The RPC adapter submits work and returns its existing durable task identifier when the synchronous deadline cannot be met. An in-process call is not inherently fast.

An input generation must include the native semantic invalidation epoch as well as the local function fingerprint. The current snapshot fingerprint is function-local by design; dependency-triggered invalidation independently expires results after global/type changes. Replacing that with a fingerprint-only cache would incorrectly reuse native output.

### Responsibility split after extraction

| Keep in runtime (or existing analysis services) | Move into services/source_materialization |
|---|---|
| RPC transport, request validation, workspace/project selection | C++ text generation and declarations/definitions |
| Project open/close and service lifecycle | Namespace, include, type-layout and source-file grouping rules |
| Native analyzers, decompilation, and native semantic dependency extraction | Source-level dependency and emitted-file invalidation planning |
| Durable task scheduling, cancellation, progress, retry policy | Source artifact schema, manifests, file publication and cache policy |
| Canonical entity mutations/events and cross-store commit orchestration | Source maps, cursor/address resolution and map completeness |
| Fetching inputs through core contracts and projecting results | Source build profile/manifest and generation diagnostics |
| Adapting service results to current RPC wire schema | Pure/incremental source invalidation plan generation |

The queue can remain runtime-owned as a generic task scheduler, but task payloads and completion state must be typed around materialization generations. In particular, remove concrete SqliteDependencyIndex exposure from ProjectFacade over time. Runtime should inject an implementation of the storage contract or pass query results to the service, rather than letting source generation reach into a runtime sidecar.

### Lifecycle and overlay ownership

Create the service with a project/session identity and injected ports before accepting source work. Opening an existing project should load only essential source state and a bounded view. The current whole-project shared-header prerequisite must not become a mandatory fresh render on every open: reuse indexed published generations, prepare small support headers, and ensure the required header closure for a selected function as targeted work. Optional full header repair must not block ordinary unrelated requests.

Workers should carry immutable project/session handles. On close or project switch, stop admission, cancel/drain outstanding jobs with a finite policy, release readers/buffers, and fence all late publication against the closed session. The service/repository must outlive callbacks still in flight. This is particularly relevant because the current persistent RPC source collaborator has callbacks/workers that capture its instance.

Separate durable canonical edits from current process-local overlays. Two backend sessions with different local spelling/type overlays cannot both own different canonical bytes at the same path. Prefer event-backed canonical changes and a session-specific preview namespace for genuinely transient overlays, with a compatibility transition for existing behavior. Include overlay scope/revision in fragment keys and maps, and do not promote session state to authoritative durable project data as a side effect of extraction.

### File publication and crash recovery protocol

1. A committed domain/layout change creates or advances desired file generations through a replayable invalidation intent. Domain definitions and manual layout remain authoritative event-backed data; native inputs stay in the native artifact store; source files/maps/manifests are derived. No new authoritative service database is required.
2. Workers render changed entity fragments, then coalesce all pending changes for each physical file. Compose from one layout/member snapshot and the newest valid fragment set. Never let two function tasks independently overwrite a shared file from different member snapshots.
3. Stage file bytes and maps under unique generation/nonce names. Persist enough progress to retry safely. Before final publication, obtain a project/file ownership lock valid across every backend process using the same generated root, then recheck desired generation and consumed input revisions. A process-local mutex or a lease check performed earlier does not protect against a stale writer resuming later.
4. Publish the physical files, verify outcomes, and conditionally commit matching map/digest/publication metadata. Only then mark source-ready and settle the task. If another generation superseded this one, discard staging and replan. Preserve old valid fragments/maps until no active consumer requires them within the retention budget.
5. Reconcile interrupted batches on restart from durable intent and generation state. A successful rename followed by a metadata failure is retryable; a map for bytes not yet published must not be advertised as current. Deletions and removed paths are committed only when the corresponding ownership transition is confirmed.

A pair of .cpp/.h renames is not an atomic batch. For stable workspace paths, the initial contract should admit a partially published batch and make service readers return pending/stale while repair completes. External compiler/editor readers can still observe intermediate paths. A reproducible build/export must pin a coherent generation and use an immutable build snapshot or a coordinated publication/read barrier. Do not claim that a database transaction makes the filesystem batch atomic. Avoid copying or enumerating the whole source tree on every edit merely to obtain snapshot semantics; build/export is explicit work with its own bounded streaming plan.

Use platform-appropriate replace behavior and unique temporary names; document durability separately from atomic visibility. If power-loss durability is promised, flushing staged content and directory/metadata semantics require explicit platform handling. Path ownership must also protect user-authored files and normalize project-relative paths consistently with the existing domain validation.

## Incrementality and performance design

### Unit of work and invalidation

Use stable entity/facet revisions plus deterministic content digests. An artifact key should include source identity, native validity, renderer schema, build profile, overlays, and relevant dependency revisions; file composition additionally includes membership/layout and fragment generations. Maintain desired/dirty epochs incrementally rather than walking every dependency closure to calculate a cache key on every read. An unrelated project revision must not invalidate all source.

Do not store duplicated full dependency closures inside every function artifact if normalized indexed edges can serve the same queries. Keep direct dependency edges and access sites normalized; materialization can resolve the bounded transitive type-header closure from indexed ownership/include records. A type include change may affect files that include that header, but compilation correctness and textual regeneration are separate: often only the changed header needs rewriting; dependent source files need rewriting only if generated inline text or path/membership changed. The change plan should name exactly which outputs are content-dirty and which only need validation.

### Classify changes before choosing the work

| Changed fact | Required action and invalidation scope |
|---|---|
| Comment, safe spelling change, or renderer formatting | Re-render anchored source/map locations that consume the fact. Reuse native input only when its semantic validity remains established. |
| Header path, file membership, declaration enabled/disabled, order, or namespace grouping | Recompose old/new owner files, update occurrence/definition paths, and rewrite emitted includes/qualified names in indexed consumers. Usually no native work is needed. |
| Type size, alignment, packing, signedness, array extent, field offset, or pointer/field interpretation | Propagate layout/semantic impact through aliases, arrays, and by-value owners. Ask the analysis owner to invalidate affected native results and re-render from fresh input. |
| Parameter/return type, calling convention, varargs, or callable ABI | Refresh the owner and affected caller analysis where needed, then regenerate declarations and uses. A header-only replacement can leave native casts/call expressions stale. |
| Machine bytes, function body boundaries, or analysis override | Invalidate the relevant native result/dependencies and its source fragment; let the existing analysis lane recompute it. |
| Renderer/input schema | Re-render from saved native facts if compatible; request new native input only when the required provenance is unavailable or semantically obsolete. |
| Removal, merge, or entity/file move | Use old IDs/owners and tombstones to find stale declarations/includes/maps before removing them; retain the invalidation intent after the original row disappears. |

A field edit cannot always be limited to users of that field ID. For example, increasing field A's size can move field B, changing code that uses B, and can alter every by-value enclosing type or ABI classification. The change batch must name the changed facets and derived layout impacts. Conversely, a comment change should not trigger native re-decompilation of every function using the type.

The existing native task lane can distinguish reusable saved input from work requiring decompilation. Preserve this path during extraction. The new materializer should report native_refresh_required with precise entity/revision reasons; it must not silently turn stale native C into a supposedly current result using text substitutions.

### Incomplete coverage, concurrent changes, and real fanout

An empty reverse page under partial/unknown coverage is not proof that no output is affected. First use selective canonical/reference indexes and recorded source occurrences; queue dependency backfill where needed and expose affected source readiness as unknown/pending. If no selective evidence exists, a conservative paged repair sweep may be necessary as explicit work. Do not hide it in a read request or mark stale source complete while waiting.

Keyset cursors must carry the change identity/epoch and query generation. Dependency rows can change while pages are processed; a newly published artifact must validate consumed dependency epochs against the current invalidation state, and the fanout consumer must retain a durable processed watermark. This closes the race in which a stale function adds a dependency after the fanout cursor has passed its ID. Use short page snapshots rather than a long-lived reader pinning the entire WAL.

High fanout can be real: changing a ubiquitous ABI type may affect most of 200,000 functions. Incrementality means avoiding unrelated work, not promising a constant total regeneration cost. Return promptly with tasks, deduplicate repeated changes, coalesce per-file generations, prioritize visible files, and process legitimate broad work in bounded pages.

### Grouped files are the publication unit

The current publish_grouped_function_implementation_file hydrates the selected file's functions in batches, obtains their artifacts, collects/deduplicates includes, removes per-function namespace wrappers, orders definitions, and writes one composed file. Batching the reads does not bound the total members or output retained for that file.

The new design should keep entity fragments reusable, and schedule composition by physical file ID. One fragment change may require rewriting all bytes of that file and recomputing its final mapping offsets. This is a legitimate O(file bytes) lower bound. Avoid re-decompiling unchanged siblings; stream their stored fragments/maps where possible. Debounce/coalesce several changed members into one file generation so N nearby edits do not cause N full rewrites.

Define member-count and output-byte limits for interactive composition. Oversized custom files must use background streaming or an explicit split workflow, with diagnostics; default 1,000-global sharding does not bound user-created function/type groups. Never silently move user-assigned members to meet a budget.

### Expected costs and large-project budget

The target baseline is approximately 200,000 functions, 10 million instructions, 40,000 types, and 500,000 references. The broad collection size must not determine RPC latency or project-open time. Suggested bounds:

- One function fragment render: O(input body + directly required closure + emitted text/map), followed by O(affected physical file bytes) composition when grouped. No scan of unrelated functions.
- One type/global mutation: O(changed entity + indexed direct/reverse dependents returned in bounded pages + changed file size). No global source-tree reconstruction.
- One cursor resolution: target O(log M + K) through a measured line/interval lookup, not by loading the entire map. Verify both returned and visited rows.
- One fanout page: at most 500 dependent identities plus a continuation, admitted atomically in runtime task storage. Cross-store invalidation intent is reconciled separately.
- One inventory/tree page: bounded indexed SQL (for example 250 records/page), explicit cursor and completeness status.
- Open existing project: essential metadata and bounded initial view only; no full instruction, function, reference, include-graph, or mapping traversal. Preserve the project-open requirement of readiness within 10 seconds.

Memory needs both retained-cache accounting and transient admission. The existing 256 MiB shared cache ledger and the separate up-to-256 MiB source metadata snapshot can already total roughly 512 MiB of estimated retained allocations before native results or working buffers. The 512 MiB decoded-artifact ceiling is a format limit, not a sensible per-worker allocation allowance; four such raw decodes alone could consume 2 GiB before JSON objects and copied strings. Bounds on entities/workers do not solve this.

As an initial design budget, keep retained source caches within the existing shared ledger; progressively eliminate the additional whole-catalog source snapshot rather than assuming it is free. Propose a separate process-wide 128 MiB admission pool for source decode/render/composition buffers, up to 32 MiB per normal job, and at most four source jobs while that pool permits. These are proposed source-owned allocation budgets, not measurements or total-process RSS limits. Oversized jobs need a diagnosed large-input/background path, compact/streaming representations, or explicit failure; they must not bypass admission. Do not enforce a new small payload cutoff in the first extraction phase before compatibility with currently supported large artifacts is understood and an appropriate path exists.

Use immutable handles to avoid duplicate JSON/body/map copies, and account for leases held after cache eviction. Release query bundles and staging buffers at job completion/cancellation. Share transient admission across projects and all callers in the process, and budget native decompiler workers separately with their owner. The current type-tree renderer allows at most four workers; extraction must not multiply that lane by another independent worker pool.

Storage estimates are intentionally rough and should be confirmed by measurement. Ten million full instruction mapping entries at roughly 48-96 bytes of compact payload each would be about 480-960 MB before SQLite indexes, page overhead, or duplicated coordinates; practical indexed storage may reach roughly 1-2.5 GB depending on map detail. Five hundred thousand compact dependency edges at 100-300 bytes each are roughly 50-150 MB before indexes and access-path segments. Binary references, semantic dependency edges, type/include edges, and source-map occurrences do not have equal cardinality: nested paths and one-to-many instruction mappings can expand these counts. These estimates are scenarios, not a prediction from the 500,000-reference baseline. Measure actual shape, graph density, index overhead, and map coverage/compression statistics.

Expected benefit: isolating the service should reduce runtime coupling and make the hot paths easier to optimize, while indexed deltas and bounded service inputs keep latency independent of unrelated entities. RAM cost should stay within explicit bounded worker/cache budgets; disk cost increases by durable maps/include projections and generation metadata. This report does not claim a measured speedup. Initial extraction itself may be neutral or briefly slower; only the incremental design and measured query plans can demonstrate a performance gain.

Disk estimates above exclude generated source text, retained native JSON/compressed envelopes, staging copies, WAL, indexes on occurrences, and build outputs. Track them separately. Keep at most one active staging generation plus one recoverable predecessor per file under a global staging-byte cap; reclaim superseded staging and maps once unpinned. Before large generation/export, check free space and the worst concurrent temporary requirement, stop admission before exhaustion, and clean confirmed disposable outputs incrementally. Do not delete authoritative inputs or user files.

### Query/index guidance

Retain or add indexes for:

- generated artifact lookup by project + entity kind/ID + revision;
- file membership by project + file ID + sort key/member ID;
- normalized path to file ID;
- source map point lookup through indexed file-member spans and per-line/token buckets, plus entity-to-occurrence lookup by project + entity kind/ID + owner scope;
- reverse semantic dependency by project + dependency kind/ID/facet + function ID;
- include dependency by owner type/file and referenced type/file;
- generation state by project + status/updated time for recovery.

Use covering/selective queries and keyset pagination. Avoid offset pagination for large changing collections. Inspect EXPLAIN QUERY PLAN for point resolution, bounded map retrieval, dependency fanout, and file membership. SQLite write amplification from many narrow indexes should be measured; add only indexes used by real service operations. Keep WAL/checkpoint and cleanup lifecycle explicit for generation staging and obsolete maps.

### Build/index metadata must also update incrementally

The inspected source modules do not establish a complete generated-target build-profile or compile_commands.json publication contract. Add one explicitly. Use the declared target ABI, include roots and compiler options for both compiler validation and the C++ language service; custom semantic maps do not replace correct declarations, includes, and real materialized definition locations.

Avoid rewriting a 200,000-entry compilation database in every local mutation. Persist translation-unit metadata by file ID; reuse stable shared flags/response files, and update only affected rows. If a consumer requires a monolithic compile_commands.json, generate it by bounded streaming as explicit background/export work and publish a generation token, while providing a valid common configuration for newly added files. Report index/build metadata as pending until it is usable. Whole-target link validation must include global definitions, runtime support/imports, relocations/initialization, and the entry point.

### Observability belongs in the extraction

Preserve current telemetry and add service spans for planning, input/dependency fetch, native-input reuse decision, fragment rendering, composition, map lookup, staging/publication, and recovery. Propagate operation/trace context through queued work. Record bounded counts, bytes, cache admission, queue age, SQL/stage time, coverage, and stale/superseded dispositions; do not log entire source/native payloads or place entity IDs in indexed metric labels. The [observability API](../observability/cpp/telemetry.cppm) and [observability workflow](../docs/OBSERVABILITY.md) are the existing integration points.

## Migration sequence

1. **Freeze behavioral baseline.** Inventory current output formats, mapping roles/range semantics, file manifests, generation schema version, fallback diagnostics, and existing cache/work limits. Add focused fixtures for namespaces, includes, recursive type graphs, partial dependencies, Unicode map columns, and interrupted publication.
2. **Define domain/contracts.** Add typed source-generation inputs, revisions, build profile, output/map/dependency results, and bounded operations under core/domain and core/contracts. Do not make RPC JSON types part of the contract. Review that request cardinality and cancellation are explicit.
3. **Extract pure rendering and map construction.** Move type rendering, text building, function fragments, mapping construction, resolution, and the corresponding embedded backend_source_rpc.cppm algorithms into the service. Preserve native storage/statement provenance while separating unrelated visualization output. Initially adapt current runtime DTOs at the edge, then replace them with core values.
4. **Put persistence/publication behind ports.** Preserve existing native artifact/run/lease fences and commit gates; add file-generation coalescing, unique staging, explicit per-file/batch guarantees, and restart reconciliation. Remove any claim of universal atomic filesystem replacement.
5. **Move source dependency planning behind contracts.** Keep native extraction and its SQLite store with the analysis/infrastructure owner, expose bounded neutral queries, and maintain source occurrence/include edges incrementally. Remove ProjectFacade's concrete dependency-index API and source-publisher callback as consumers migrate.
6. **Migrate RPC handlers to thin adapters.** RPC handlers validate/translate requests, invoke service operations, enqueue returned continuations, and translate results. They should no longer construct source text or know source map internals.
7. **Migrate VS Code mapping calls.** Preserve the current wire response during transition, but source resolution should be backed by service-owned maps and generation IDs. Make coordinate encoding explicit; verify Unicode and stale document cases.
8. **Scale and verify the unified file model.** Compare output and navigation results on representative projects; inspect query plans, cold-open time, peak RSS, disk growth, p50/p95/p99 latencies, and regeneration fanout. The generic `GeneratedSourceFile` membership projection is now the sole physical-file owner model for types, functions, and globals; old development projects must be recreated rather than migrated.

At each stage, compile the generated recovered-source target when its profile and required dependencies are available. A fixture that only compares source strings is insufficient: acceptance includes declaration/definition compatibility, resolvable includes, stable symbol navigation, and a compiler invocation using the declared target configuration. If native analysis lacks a required type or ABI fact, surface the limitation and diagnostic explicitly.

Do not combine initial extraction with a new storage format, output layout, decompiler schema, and whole-program reconstruction feature in one step. First retain existing wire/output compatibility through adapters and establish the ownership boundary. Subsequent changes can introduce durable source maps, more selective include planning, and global definition/build export with their own versioned migrations and acceptance evidence.

## Validation evidence and implementation test plan

The following existing test sources were inspected during review; they were not executed:

| Existing coverage | Evidence and practical limit |
|---|---|
| Native/run fencing and delayed source completion | [decompilation_index_runtime_tests.cppm](../runtime/tests/decompilation_index_runtime_tests.cppm): SourceArtifactRemainsRunningUntilOutputIsPublished, SourceOutputAuthorizationSupersedesOlderGeneration, RunningSuccessorFencesAndSupersedesTheOlderPublication. These validate runtime SQLite/task semantics, not atomicity of a shared physical file batch. |
| Large reverse lookup | The same module has TwoHundredThousandFunctionLookupUsesBoundedPages. This is useful coverage of paging; it does not establish 10-million-instruction cold-open, peak RAM, or full end-to-end RPC latency. |
| Dependency paths and uncertainty | [decompilation_snapshot_runtime_tests.cppm](../runtime/tests/decompilation_snapshot_runtime_tests.cppm) covers nested paths, unknown roots, and indexed type lookup. Preserve partial-coverage behavior. |
| Source maps and targeted header repair | [backend_service_source_map_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm) covers exact global-name ranges, selected-type materialization, functions/types, instruction ownership, and source breakpoint distinctions. |
| Mutations and file moves | [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm) covers local edits, global rename, declaration/global location moves, caller include repair, and method grouping. |
| Layout compilation | [backend_service_type_model_tests.cppm](../runtime/rpc/tests/integration/backend_service_type_model_tests.cppm) compiles selected aggregate layouts against supported MSVC ABI expectations; this is not a full recovered-program link/run test. |
| Renderer/repository behavior | [type_rendering_tests.cppm](../runtime/rpc/tests/unit/type_rendering_tests.cppm) and [generated_source_repository_tests.cppm](../runtime/rpc/tests/unit/generated_source_repository_tests.cppm) cover type cycles/spellings and repository concurrency, budget, and filesystem behavior. |

Implementation must extend these with focused tests for:

- Two changed functions sharing one .cpp/.h, an older composer finishing after a newer generation, and two backend processes targeting the same generated root.
- Crash/failure after each publication boundary, including one renamed file with missing metadata, append failure after gated task admission, retry deduplication, and cleanup without deleting user data.
- A field-size edit moving another field, nested by-value/alias layout effects, caller ABI changes, and a pure comment/path edit proving that unrelated native functions are not recomputed.
- Partial/unknown dependency coverage, empty reverse pages, a dependency added while a fanout cursor advances, and a real high-fanout change.
- Unicode before tokens, CRLF/LF, grouped namespace/include transformations, duplicate local/field names, stale editor responses, and runtime-patch-only lines.
- Oversized single functions/headers and dense type graphs under byte admission limits, cancellation, WAL growth, disk pressure, and project close/switch.
- Generated declarations and definitions compiling together, supported target linking, and deterministic behavior fixtures where reconstruction facts are sufficient.

For service extraction, prefer the focused unit suites first and the directly affected runtime/RPC integration suites next. The repository wrappers include build.bat runtime --test and build.bat rpc --test; choose test filters after identifying migrated ownership. Baseline-scale validation should separately record clean/cold and warm open, initial bounded view readiness, RPC average and worst response, total task throughput, peak RSS, transient/cache allocations, disk/WAL/staging growth, and query plans. This report provides no new test pass or performance measurement.

## Risks, gaps, and decisions

1. **Not a clean module boundary today.** Source builders return runtime/RPC JSON-shaped values and the project facade exposes concrete runtime services. Extraction will need adapters and staged schema migration, not a directory move.
2. **Distinct dependency graphs over one membership model.** Generic generated-file membership is the sole owner model. Native semantic dependencies and emitted-file include dependencies still answer different questions and must remain separately queryable rather than being flattened into one graph.
3. **Include graph recomputation is broader than semantic fanout.** Include edges are derived in a render pass rather than maintained as an indexed incremental projection. Measure affected closure before choosing full-project SCC or cache strategy; never put a 40k-type pass on project open.
4. **Partial dependency extraction.** Correctness depends on coverage state. Preserve unknown/partial semantics through contracts and ensure a mutation cannot falsely conclude there are no dependents.
5. **Output and database recovery.** Existing native task/run fencing must be preserved, and file-level generations added for shared outputs. Cross-store commits, delete-then-rename fallback, and multi-file publication need the explicit recovery protocol above.
6. **Source-map coordinate ambiguity.** Byte offsets and UTF-16 editor positions can diverge on Unicode. Make encoding part of the type and test conversion.
7. **Memory and disk growth.** The cache ledger is not total RSS and excludes the separate metadata snapshot and work buffers. Durable maps/access paths, staging, and WAL can be substantial. Validate aggregate admission, compression, index overhead, and cleanup.
8. **Build reproducibility scope.** The current implementation's ability to produce compilable source is not equivalent to having all metadata needed for the exact original binary. Track the build profile and unresolved ABI/linker facts as first-class diagnostics.
9. **No large-scale measurements were made in this investigation.** The current bounds are visible in source/docs, but cold-open and end-to-end latencies, actual memory, and disk footprint must be measured on representative small and baseline-scale datasets before claiming acceptance.
10. **Validity and lifecycle.** Fingerprint-only reuse can miss dependency-triggered semantic changes; session overlays can conflict on shared paths; callbacks can outlive the active project. Preserve semantic epochs, overlay isolation, and close/switch fencing.

## Recommended acceptance criteria

- runtime source RPC code is a thin adapter; materialization algorithms and mappings are owned by services/source_materialization.
- Core contracts use stable/scoped IDs, pinned inputs, native semantic validity, old/new change facets, build profile, coverage, coordinate encoding, file generations, and typed diagnostics.
- One function/type/global can be rendered from byte- and work-bounded inputs without loading the project catalog; oversized closures/jobs use an explicit asynchronous or diagnosed path.
- A local mutation enqueues only its actual content/semantic dependents, with durable intent and continuation for fanout over 500. Layout propagation, deletion, incomplete coverage, and concurrent dependency changes are covered.
- Source text and maps carry the same file generation/digest; shared-file composition coalesces fragment changes, rejects stale writers, and recovers interruption. Filesystem batch guarantees are stated accurately.
- File/tree/map APIs are paginated or range-bounded; cursor resolution is indexed and avoids per-row queries.
- Existing projects open from the prepared projection without replay/reparse or project-wide materialization, meeting the 10-second readiness ceiling at representative scale.
- Readiness includes usable core requests and the initial bounded source/listing view. Returning a nominal ready status while those requests still wait on a project-wide shared-header prerequisite does not meet the open-time requirement.
- New/changed user-facing RPC calls meet under-one-second average and three-second maximum server response expectations on representative small and large projects; heavy follow-on work returns a task ID.
- Large-scale validation records cold-open stage timings, peak memory, on-disk growth, cache/worker high-water marks, and p50/p95/p99 request and generation latency. SQL plans confirm intended indexes.
- Generated-source integration fixtures compile under the declared profile where dependencies permit; navigation tests verify definitions, type definitions, references, and field resolution against actual materialized files, including Unicode and file regrouping.
- Link/run readiness is reported separately from syntax/layout compilation; missing global definitions, initialization, ABI/support/import facts, or entry points remain visible diagnostics.
- Retained caches, whole-catalog metadata, transient buffers, native workers, SQLite/WAL, staging, and map storage are measured separately and bounded in aggregate. Telemetry propagates task context through the service.
- services/source_materialization/README.md documents the module hierarchy, configuration, dependencies, build, and tests; the generated artifact/build profile documents the C++ language and target options.

## Recommendation

Proceed with an in-process services/source_materialization extraction. Start with the core domain and contract, then move text generation and mapping together, because both depend on exact output bytes and generation identity. Keep native decompilation, project lifecycle, queue scheduling, and RPC transport in their current owning layers. Put semantic and include dependencies behind separate indexed interfaces, and make publication of source plus map one revision-fenced generation. Preserve the existing bounded paging, cache, and worker safeguards, then validate at scale before claiming faster operation.

This boundary supports the product goal: progressively reconstruct binaries as readable, behavior-preserving C++ that is internally consistent, compilable when dependencies and target metadata are known, and navigable from VS Code. It also gives runtime a small orchestration role without weakening correctness or creating a global-regeneration path.

