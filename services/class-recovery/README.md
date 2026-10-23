# Program Semantic Model and Class Recovery

This service builds a compact whole-program semantic model from the isolated, type-independent Global DFG. It records
stable provenance, value identity, semantic quantity relations, object field observations, contextual uncertainty, and
type-use evidence. Explicit use-role observations distinguish address operands from loaded or stored values, branch
predicates from destinations, call targets from argument bindings, and relation-backed return/PHI/callback flows.
They retain range, context, certainty, and source-occurrence provenance so clients do not need to decode operation
shapes to identify the role. Scalar use evidence distinguishes comparison operands from Boolean results and keeps
conversion source and destination interpretations separate. Packed field observations bind exact extracted reads to
their logical SSA lane, so group queries can return the lane's scalar type evidence without equating it to the wide
LOAD. Exact value and call-boundary relations also propagate type-use interpretations while keeping shared-helper
callsite alternatives context-qualified and declining to infer nominal type equality.
Current-memory facts cover packed lanes and ordinary whole-byte field reads. A bounded may-write summary follows
installed call-target edges backward from functions with memory writes; residual, unavailable, and out-of-inventory
targets stay open. For candidate LOADs, the analyzer asks Global DFG for state immediately before the access and
retains exact local or callee STORE/value alternatives with their guards, context, certainty, invocation hops, and
source-to-memory bit mapping. A query-sized fragment may map a subrange of a wider STORE operand while preserving the
original source-bit coordinates; selected packed bits can then be intersected with that byte fragment. Different
branch and callsite alternatives remain separate, and a computed STORE operand remains the actual stored SSA value
 rather than an invented copy. Callee nodes are accepted only when their
function identity and body revision match this build's staged inventory, and memory-bit mappings require compatible
known byte order at the writer and reader. A complete byte fact means its fact-level must result accounts for every
modeled path through exact mapped alternatives or a proved common constant; an unresolved call route weakens the fact
even when a listed callee has one exact STORE. The shared `maximum_value_flow_queries` limit bounds memory-state
resolution, while call-target summary work is bounded by `maximum_work_items`. One current-memory alternative may be
composed from several disjoint STORE fragments, including caller and nested-callee writes. Each source fragment keeps
its operation/value occurrence, context, bit mapping, and invocation routes; fragments remain inside one path
alternative and are never presented as mutually exclusive paths. Coverage and overlap are checked across the whole
queried LOAD, and a constant is reconstructed only when every mapped source fragment is constant and the mappings
cover the complete query. Rule set v28 adds this multi-source projection while retaining the earlier byte-slice,
endianness, and packed-field behavior. General alias-driven strong/weak updates, activation-qualified stack memory,
and complete byte/bit epoch modeling remain open.

The authoritative memory-state collection uses `SemanticMemoryStateFactTable`: fixed observation rows point into one flat
payload arena containing packed bit mappings, guarded reaching alternatives, STORE source fragments, and invocation-route
provenance. Spill stages both segments in the shared generation mapping under the same resident and mapped-byte limits
as the other canonical fact tables. Public reads materialize owning facts at the API boundary; snapshot JSON retains its
existing versioned row representation. The row cursor caches one materialized owner until it advances, so references to
nested alternatives remain valid for the lifetime of that cursor position.

Context facts use `SemanticContextFactTable`, which stores fixed identity/scope rows beside flat UTF-8 predicate text,
disjunctive caller-context IDs, typed compatibility atoms, DNF route descriptors, and route-conjunctive guard atoms.
Keeping caller alternatives separate from local guard routes preserves the distinction between OR across invocation
contexts and AND within each path. `SemanticContextFactView` gives internal scans string/span views without constructing
one vector per nested range; public compatibility reads still materialize `SemanticContextFact`. All six segments share
the model's bounded temporary spill mapping, detach through copy-on-write on mutation, and leave the versioned snapshot
JSON shape unchanged. Predicate-only normalization appends a replacement string range and updates one fixed row, so
typed guard provenance and caller alternatives remain intact.

The value-only codec provides cancellable deterministic encode/decode operations and can be paired with the injected
[`ISemanticSnapshotStore`](../../core/contracts/class_recovery.cppm)
capability to publish immutable content-addressed generations independently of Global DFG body residency. The
file-backed implementation in [`semantic_snapshot_store.cppm`](src/semantic_snapshot_store.cppm) bounds both one
snapshot and aggregate payload bytes, makes a completed generation visible atomically, and checks its SHA-256 locator
before handing bytes back to the codec. [`semantic_snapshot_quota_ledger.cppm`](src/semantic_snapshot_quota_ledger.cppm)
keeps a SQLite row per generation, an aggregate byte total, and one crash-recovery journal row. It imports legacy
artifacts in one streaming pass, then quota decisions and locator lookups are O(1) in retained artifact count. The
payload quota includes preexisting untracked files but excludes SQLite index and transient rollback-journal overhead.
A process-local shared mutex and a native cross-process lock coordinate operations across processes: Windows uses
`LockFileEx`, and Unix-like systems use `flock`. Both backends release ownership on process exit, preserve shared-reader and
exclusive-writer semantics, poll cancellation while waiting, and cap lock waits at 30 seconds. Lock spans expose the
bounded backend category and wait/retry measurements. Steady-state loads stay shared, while migration and recovery
take exclusive ownership. At 200,000 retained generations, the
metadata projection is expected to use tens of megabytes on disk rather than retaining snapshot payloads in RAM;
SQLite's page cache and migration rollback journal are disk-backed/bounded resources. Publish and erase journal their
intent before filesystem changes, allowing the next operation to complete or roll back an interrupted transition.
Lock waits are capped at 30 seconds, and publication cancellation is polled during contention, migration, and before
atomic publication. Staging bytes are refunded only after cleanup is confirmed. Semantic schema and cross-table
validation still happens in the codec; clients select generations by the locator returned from publication.
The current JSON encoder writes each top-level fact table row directly to its bounded output stream and reports
aggregate table/row counts plus the largest serialized table. This avoids holding a second full-model JSON DOM beside
the immutable PSM and result bytes. Decode now uses two strict syntax passes: the first retains only known schema
metadata and empty table containers, and the second converts rows in batches capped at 8,192 rows or a conservative
4 MiB JSON-DOM estimate; one batch can exceed 4 MiB only when it contains a single row larger than the batch target.
A single row is capped at a 64 MiB estimate and nesting at 512 levels; source-module and
image-data manifest arrays are streamed through the same path. Dense cross-table handles are validated once after
all batches are moved into the output model. Decode spans report parser passes, tables, rows, batches, split tables,
and estimated staging sizes. The estimate bounds JSON staging rather than exact RSS; the output model remains
whole-program resident and the current caller-owned encoded string remains live. The two syntax scans and repeated
schema-row conversion add CPU work; large-baseline throughput and peak-RSS measurements remain open. The
binary/columnar format, spillable semantic fact tables, runtime integration, and 200,000-function memory gate remain
open P10 work. Codec tests cover a one-row batch above the 4 MiB target, row rejection above the 64 MiB estimate, and
JSON nesting rejection beyond 512 levels; those estimates remain staging policy, not measured process RSS.
The final build span and completion log also report a constant-table-pass lower bound for the model's top-level vector
capacities, split between authoritative rows and derived query postings, with occurrence and durable-node directories
shown separately. It deliberately excludes nested vector/string payloads, allocator metadata, and the model root, so it
helps quantify fixed row storage without claiming to be total model memory or adding another scan over all rows.
After deterministic query-index construction, large fixed-layout postings and the canonical `SemanticTypeEvidence`,
`SemanticUseObservation`, `SemanticExactValueGroupRow`, `SemanticDomainRow`, `SemanticPointsToFactRow`,
`SemanticEscapeFact`, and resumable `SemanticPendingDependency` tables are moved from ordinary vectors into one
temporary model-owned file mapping.
Type evidence records machine-supported scalar, pointer, vector, and aggregate interpretations; use observations record
which value occupies an operation, memory, control-flow, PHI, or call-boundary role, with row-level provenance;
exact-value rows retain only groups whose selected full-width machine bits are proven identical, with occurrence handles
stored in a flat member arena. Semantic-domain rows retain approved same-quantity relationships, with members and
typed transfer-rule codes stored in separate flat arenas; stable rule spellings remain unchanged in snapshots.
Field observations use fixed rows with flat bit-map, affine-index, and text arenas. Interprocedural relation rows now
store exact range mappings, certainty, context, boundary, displacement, and transformation inline, with support
occurrences and guard/hypothesis/environment-contract text in shared flat arenas. The service's hot scans use
allocation-free relation views; query pages continue to materialize independent owning relation values.
Points-to rows record possible region membership, contextual target view, certainty,
open-target state, and signed displacement. The builder counts exact groups and members before transfer and reserves
the two destination tables once, avoiding per-group vector blocks and repeated geometric append growth. Points-to
support-occurrence handles live in a separate flat `uint32_t`
arena referenced by offset and count, so provenance survives spill and snapshot reload without one heap vector per
membership. Semantic-domain members/rules and points-to support handles are serialized as canonical nested JSON arrays,
then flattened again on decode. Pending dependencies retain bounded pointer-transfer cursors and their exact relation, context, and
bit-demand handles; escape facts record region publication, function return, opaque-call, and callback routes with
their boundary, path context, certainty, open-target state, and region-relative displacement. These fact rows remain
canonical model data rather than being reconstructed from postings. Their combined resident vector capacity uses a
64 MiB default threshold; one mapping is capped at 2 GiB per model, and a 4 GiB process-wide reservation covers
concurrent live mappings. Snapshot decode rebuilds postings and remaps canonical fact families plus the exact-group,
semantic-domain, points-to, field, and relation payload arenas from the snapshot sequence. Query consumers see the same
immutable row order regardless of backing. The OS manages mapped pages, so this removes those ordinary vector
allocations and bounds temporary file bytes, but it is not a hard RSS cap or a page-cache budget. Memory-state
alternatives, nested contexts/guard/proof payloads, durable compact generation publication, source-body-eviction
equivalence, and planning-baseline memory/throughput measurements remain open P10 work.
The may-write fixed-point stage builds only its reverse caller adjacency. A dense last-caller stamp table suppresses
duplicate targets as they are discovered, rather than retaining a corpus-sized forward `set` for every function
alongside the reverse graph or buffering repeated callsite candidates. Ascending caller order makes the resulting
reverse rows deterministic and already unique. The memory-state span and log report raw resolved target candidates,
unique edges, duplicate candidates, removed forward membership rows, and the temporary marker table's capacity.
The call-effect stage reuses the exact entry-address directory already built for lifetime analysis; its first ordered
function index preserves the former first-match lookup for duplicate entries. The shared directory is released after
its last memory-state lookup, before per-field source facts accumulate, and telemetry reports the avoided duplicate
directory rows and release strategy. Memory invocation routes use a stable sorted vector of borrowed call-site IDs
instead of a second tree map with copied string keys. Duplicate IDs retain the former first-call occurrence, lookups
remain logarithmic, and the flat directory is released as soon as every resolved route has been translated to durable
operation-occurrence indexes; the span and completion log report hit/miss counts and its temporary capacity.
Once each memory invocation route has also received its typed caller-context ID, the builder releases the temporary
callsite-to-context map before use-observation indexing. The lifecycle span/log report its populated entry count, a
map-value payload estimate, and zero remaining entries; the context rows and route references remain model-owned.
Original STORE context lookup likewise uses a sorted flat sequence of `(operation occurrence, context ID)` pairs
instead of a tree node plus a separately allocated context vector for every STORE. Pair ordering preserves the old
ascending unique context lists; two binary range lookups retain those contexts for discriminator and current-memory
sources, after which the pair index is released. Telemetry records original field rows, unique pairs, eliminated map
nodes, lookup outcomes, and the vector's pre-release capacity.
Interprocedural receiver tracing indexes exact-copy and contextual address-expression predecessors as sorted flat
`(destination occurrence, relation-row index)` ranges. The relation ordinal is the tie-break, preserving the original
per-destination relation order and therefore the bounded walk's worklist/budget behavior. The 32-bit row handles avoid
per-destination tree nodes and nested pointer vectors; both temporary indexes are released immediately after the final
receiver walk. Projection spans and one lifecycle log report candidate rows, destination ranges, lookup outcomes,
relation visits, avoided map nodes, pre-release capacity, and the ordering/release contract.
The pointer-formal width directory used by the same stage is also a compact range index over original type-evidence
row ordinals. Sorting by formal occurrence and then evidence-table row preserves `try_emplace` first-evidence selection;
the first row remains authoritative if conflicting widths are present. It is released with the receiver indexes after
the final worklist item, and telemetry exposes duplicates, lookup outcomes, capacity, and avoided tree nodes.
Eligible callee fields and qualifying call bindings are grouped by sorted `(formal occurrence, field/relation row)`
vectors. Sorting by both keys retains ascending formal iteration and the former per-formal append order, including
duplicate field rows; the eligible-field index is released immediately after initial worklist seeding, while binding
ranges stay live through transitive scheduling. Stage telemetry records rows, groups, lookups, visits, capacity, and
each index's separate last-use release boundary.
The lifetime prepass releases iterative-SCC visitation/order rows after recursive components have been labeled, then
releases its forward/reverse local-call adjacency after transitive may-end effects reach a fixed point. The remaining
per-function recursion and lifetime summaries are the only inputs kept for local CFG epoch assignment. Lifecycle spans
and logs report function/edge counts, scoped vector-buffer estimates, drained work, and zero remaining staging rows;
allocator metadata and deque block capacities are excluded from the estimates.
Typed invocation contexts expose their caller predicates separately from the exact call-argument or return binding;
`query_context_call_bindings` retrieves those primary substitution relations through a compact context posting, so a
client can inspect the matched actual/formal edge without scanning or conflating shared-callee calls. `find_node_views`
also returns bounded caller-to-callee argument routes for object views. It follows complete full-range argument
mappings whose certainty is must or may, keeps each call path as an independent view, and places route contexts in
the view's context list only when every hop is exactly mapped. The route retains its weakest certainty and projection
never upgrades a may binding. It stops at adjusted/computed actuals, partial mappings, recursion cycles, or the
64-hop / 256-route search bounds; incomplete paths remain available as provenance and never project outer guards.
Route count and incomplete-search state are reported on the query span.
Exact constant-address call projections include zero-adjustment routes and guarded callee fields. Bounded transitive
projection preserves one callsite-qualified provenance row per hop and cuts repeated circulation inside recursive
call components. A normalized affine actual such as `base + index * stride` can also rebase a callee field while
retaining the index occurrence and stride on the caller view. This formula is coordinate evidence only: computed
addresses are never promoted to exact-bit or same-object identity. Opaque, incomplete, or ambiguous receiver routes
remain unprojected with an explicit frontier. Caller invocation context stays separate from the source field's local
guard context. Contextual caller comparisons therefore refine only their caller-relative field views: two callers that
reach one shared callee under different tag guards retain separate alternatives, while the callee's local field row
keeps its own CFG guard. Regular type-graph queries attach guarded type-use facts only to a matching helper-local
route.
Field-projection SCC classification now releases its temporary forward/reverse call adjacency, DFS visitation/order,
and self-edge detector as soon as the component labels and recursion counts are materialized. Component membership
and sizes stay available only while the projection worklist applies recursive-route bounds, then are released with the
per-field hop/origin vectors immediately after their last lookup. The
`class_recovery.release_consumed_field_projection_call_scc_scratch` span and lifecycle log report edge/function rows,
the retained SCC summary dimensions, a scoped capacity estimate, and zero remaining traversal scratch.
The call-binding map that carries normalized affine receiver roots and index terms is released immediately after the
transitive field-projection worklist finishes its last lookup. Projected field rows already own the durable caller
coordinates and provenance. The release span and log report receiver rows, nested address-term counts, a scoped map
value/vector-capacity estimate, the final consumer, and zero remaining rows/terms; map-node and allocator overhead are
excluded.
After the bounded projection loop exits, its queued work items and scheduled-pair deduplication set also have no
remaining consumer. Both are released before the incoming-relation indexes; lifecycle telemetry reports queue/set
parity, their scoped vector-capacity and set-key estimate, whether the work budget truncated processing, and zero
remaining entries. A budget-truncated loop has already recorded the model's partial-analysis frontier before its
unprocessed staging rows are reclaimed.
Three parallel per-field vectors track projection depth, hops within a recursive call component, and the original field
row only while that loop is active. After projection, each durable field record carries its source-field provenance,
so the vectors are released before incoming-relation-index cleanup. The same boundary releases the per-function SCC
labels and component sizes after their final cycle-bound lookup. Its lifecycle span/log compare per-field rows with the
durable field count, SCC-label rows with the function manifest, report the combined five-vector capacity estimate,
and confirm zero residual rows for both groups.
Clients can apply a complete replacement set of reversible `SameType` and field-layout hypotheses as separately
marked, hypothesis-strength rows; removing that set restores the machine-only model without changing source graphs.
Class layouts are one projection of the model; the service is
intended to support later type and semantic-tag consumers as well.

Object-group and observed-layout-shape query views expose page-independent summaries of the static physical access
envelope and whether any member uses runtime index terms. Their full paged field/type/support evidence remains
available to callers, while exact object or allocation extent is left unknown unless independent machine facts prove
it. Adjusted subobject relations retain their certainty and operation provenance; they are not presented as proof of
C++ inheritance.

Whole-program builds enumerate revision-pinned metadata pages, acquire each source graph through a short move-only
Global DFG lease, and hand later stages a detached projection of the operation, value, memory, call, CFG, guard, and
ABI facts they consume. The source body lease ends immediately after the projection is built, so `FunctionWork` no
longer pins the full service-owned graph. The `class_recovery.compact_graph_handoff` span records aggregate counts.
After local CFG lifetime epochs are projected, the build releases every copied basic block and its nested instruction,
operation-membership, predecessor, and successor vectors before memory-state and packed-flow analysis. The
`class_recovery.release_consumed_cfg_blocks` span reports released row counts and a vector-capacity-only byte
estimate; the following `class_recovery.memory_state_projection` span records the remaining block count and reports
zero when release completed. The byte estimate excludes allocator bookkeeping and dynamic data owned indirectly by
address-space values.
After memory-state alternatives and STORE provenance have been materialized, the build also releases the detached
`GlobalDfgMemoryAccess` rows and their may-reach predecessor vectors. The
`class_recovery.release_consumed_memory_accesses` span reports access/predecessor counts and a vector-capacity-only
estimate and records zero remaining rows after release. This reclamation occurs only after memory-state, use-role,
and abstract-memory passes have consumed the raw rows. Later field projections use the semantic model's durable field
and memory-state facts instead. This staged reclamation reduces overlap but does not bound all operation/value/edge
facts or accumulated model evidence.
After the transitive may-write fixed point is complete, the reverse callee-to-caller adjacency and propagation-only
function flags are released before field LOAD resolution grows memory-source alternatives. The
`class_recovery.release_consumed_memory_writer_adjacency` span and lifecycle log report function slots, reverse edges,
propagated/open-effect function counts, the scoped outer/inner vector and bit-vector capacity estimate, and zero
remaining slots. The per-function interprocedural-writer result that LOAD resolution still needs remains live through
that pass; the released adjacency is never consulted again.
After the final field LOAD has used the per-function local STORE address summaries, their nested space/base/range maps
and store-presence flags are released before later projections build more indexes. Durable memory-state facts and the
precomputed interprocedural-writer count survive this boundary. The
`class_recovery.release_consumed_store_address_summaries` span and lifecycle log report space/base/range counts,
store-function counts, a scoped map/bucket/key/value-payload estimate, and zero remaining container slots; allocator and
tree-node overhead are excluded.
The temporary per-function join from Global DFG memory-access IDs to initial field-observation rows is stored as a
sorted flat vector of ID/row pairs. Binary search serves packed-flow and caller-context joins without one ordered-tree
allocation per observed field. `class_recovery.compact_field_index` records row count, vector-capacity bytes, and
duplicate access-ID diagnostics; duplicates mark the model incomplete while retaining the lowest creation-order row,
matching the former map insertion behavior. After the discriminator pass performs the last contextual lookup, the
per-function flat indexes are swapped out before memory-state projection; the release span and lifecycle log report
row counts, a vector-capacity-only byte estimate, and a zero-row remainder. `FunctionWork` remains for other later
consumers, but no longer pins this completed join directory through those stages.
The sparse stack-pointer call-effect predecessor map is retained through address-expression consumers in memory
projection, call binding, and pointer-adjustment candidate discovery. It is swapped out immediately after its final
lookup, before later pointer-relation and memory-state projections. The release span and lifecycle log report nonempty
function count, exact row count, zero remaining rows, last-consumer stage, and an explicitly scoped estimate of bucket
pointers plus key/value payload (excluding implementation-specific hash-node and allocator overhead). The exact-bit
semantic relation, boundary, and resolver certainty are already materialized before release.
Pointer-adjustment discovery now drops its deduplication-key set immediately after candidate scanning; the compact
candidate vector remains available to the propagation fixpoint. After the fixpoint, the pointer-context states,
candidate vector, emitted-relation deduplication keys, context caches, and reverse-seed set are released before the
second type/object-view propagation passes. Separate lifecycle spans and logs report populated counts, zero residual
rows, last-consumer stage, and scoped payload estimates (excluding tree-node and allocator overhead). Durable address
relations, pointer type evidence, contexts, and frontiers are already stored in the model and remain available to later
stages.
The shared `flow_relation_keys` set now ends after both packed-value projection and cross-function absolute-memory
transfer indexing have appended their semantic relations. It is released before local operation-relation projection;
the relation rows remain in the model, and later local relations intentionally retain their own append behavior.
`class_recovery.release_consumed_flow_relation_keys` reports the dedup-key count, key/guard-string payload estimate,
last consumer, and zero remainder, with tree-node and allocator overhead excluded.
The relocation-by-place map used for optional virtual-table metadata probing now ends after the last CALLIND image-read
lookup. Its relocation pointers refer to records still owned by the pinned machine-data manifest; validated or
unresolved metadata rows and their read provenance have already been copied into the semantic model. The
`class_recovery.release_consumed_relocation_probe_index` span/log records distinct map entries, manifest relocation
rows, an address-space-name payload estimate, the last consumer, and a zero remainder, excluding map-node and
allocator overhead.
The metadata fact-identity map, `metadata_rows_by_identity`, is released at the same probe boundary after all
candidate facts have been deduplicated or merged and conflict checks are complete. The durable metadata vector and
each fact's CALLIND provenance remain available to query, explain, and snapshot operations. Its own release span/log
reports dedup entries against durable facts, address-space-name payload estimate, last consumer, and zero remainder.
The pointer-formal prepass also caches resolver results for the later ABI call-argument scan. That scan borrows cached
alternatives instead of copying their provenance payload; immediately after its final lookup, the cache is swapped out
before callback and memory-state projection. The
`class_recovery.release_consumed_pointer_call_input_cache` span and lifecycle log report entry/alternative/cache-hit
counts, zero remaining entries, and an estimate for map value objects plus owned key strings and alternative-vector
capacity. Nested alternative payloads and allocator/node overhead are excluded from the estimate.
The pointer-formal directory is released once the direct-call prepass has finished populating that cache. During the
following address scan, each interprocedural root vector is erased as soon as its IDs have moved into that function's
address worklist, shortening the overlap with later function scans. Their lifecycle spans and structured logs report
formal/root row counts, transferred roots, estimate scope, and unclaimed or remaining rows; the adjustor regression
checks both releases and confirms the complete root set was consumed.
Address-expression membership now uses a dense vector indexed by the frozen function position rather than a tree map.
Discovery fills each set in place, eliminating the copied set and map node per function; both membership consumers
retain the old out-of-range/missing behavior through an explicit bounds check. The vector of address-value sets is
swapped out directly after local operation relations and PHI contexts are complete, before dynamic call discovery and
the larger memory-state pass. Its release telemetry reports function/value counts, avoided map rows, zero remainder,
and an explicitly limited outer-vector plus ID-payload estimate; per-set node links and allocator metadata are not
included.
Function-local unique-space alpha-renaming ranges are also retained as a sorted flat vector, keeping the first-use
ordinal required for relocation-stable operation/value identities while avoiding one map node per temporary range.
The short per-function map used to assign first-use ordinals is discarded before the function projection is retained;
`class_recovery.compact_graph_handoff` reports the resulting row count and vector-capacity bytes. Identity construction
uses exact binary-search lookup, guard normalization scans the deterministic flat index, and the vector is included in
detached-projection release accounting.
After all paged inventory rows have supplied their graph leases, the builder retains only the exact function identity
and graph revision needed for the final source-stability check. This drops unused capacity-planning counts,
continuation-key strings, and excess inventory-vector capacity while preserving an ordered per-function comparison;
the `class_recovery.compact_inventory_revision_guard` span and lifecycle log report row parity and retained/reclaimed
vector capacity. The separately fetched validation page is also released immediately after the ordered comparison,
with `class_recovery.release_validated_source_inventory` reporting the validated rows and released descriptor capacity;
the compact function/revision guard is freed at the same boundary after its final consumer.
The staged function inventory is already sorted by durable function anchor and content ID, so cross-function owner
lookups binary-search that vector directly instead of retaining a second `std::map` with one copied anchor string and
tree node per function. Equal anchors select the first content-sorted row, matching the former map's insertion result.
The graph-handoff span and log expose the bounded lookup-strategy name; the existing function count describes its
search corpus.
Detached block rows keep block identity, the first instruction address, distinct function-entry membership, and the
loop-header marker. When a source graph's dense canonical operation vector is verified against every ordered block
membership and call-boundary owner, a block keeps only its last operation for CFG-frontier explanation; lifetime
transfer scans the canonical operations and a compact call-boundary list instead of copying each operation ID again.
Graphs that fail this structural check retain their complete ordered block-operation vectors. Other instruction
addresses are not used after handoff. Nested predecessor/successor edge-ID arrays are also omitted because the same
edge occurrences are already present in `cfg_edges`, from which the lifetime pass constructs both adjacency
directions. The graph-handoff span and log report omitted address, operation, and adjacency rows with estimated
row-payload bytes avoided; `ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` checks operation-order and epoch
behavior on a guarded branch with an opaque call between two reads of the same field, then verifies that CFG
identities and guarded payload evidence survive.
After observed-layout derivation, the builder releases each detached graph projection before normalizing guard text.
At this point operation/value, call, CFG, and raw memory rows have no remaining consumers; guard normalization still
needs the compact per-function unique-space alpha maps. The
`class_recovery.release_consumed_graph_projections` span records released graph row/input counts, selected nested
vector-capacity bytes, and zero remaining projections. The builder then moves the alpha maps into a compact
function-index directory, releases the larger `FunctionWork` rows, and runs
`class_recovery.normalize_guard_text` against that directory. A final
`class_recovery.release_consumed_guard_alpha_slot_directory` span records the moved slot count and releases the
directory after guard strings are stable. Lifecycle estimates cover only the named vector capacities; they exclude
map nodes, allocator metadata, dynamically allocated strings, and other indirect payloads. This sequencing releases
the largest temporary graph rows and per-function staging records earlier while preserving relocation-stable guard
rendering. It is not an on-disk spill format and does not bound the final semantic model itself.
FunctionWork's operation/value occurrence indexes are fixed base/count descriptors over the model's append-order
occurrence rows. The builder emits one-based operation and value IDs in vector order, so each dense local namespace
maps arithmetically into its own contiguous occurrence range. Class Recovery validates every ID against that order
while indexing and fails on sparse, duplicated, or reordered IDs instead of manufacturing incorrect provenance.
Exact-value and semantic-domain grouping walks these dense function-local value ranges directly. It no longer builds a
second whole-program vector containing one 32-bit occurrence index per SSA value; the
`class_recovery.group_value_occurrences` span and its aggregate log report the scanned rows, avoided index payload,
emitted group counts, and iteration strategy. The avoided-byte counter measures row payload only and does not pretend
to estimate allocator slack from the vector that is no longer allocated. After ordered member partitions are built,
the two occurrence-sized union-find parent vectors are released. Group construction moves each ordered staging vector
through a flat-arena appender, so its per-group buffer is released immediately after the IDs enter the pre-reserved
canonical arena. Semantic-domain policy names are represented internally by a closed typed code set while snapshots
retain their stable string spellings. The temporary exact/domain partition maps and typed domain-rule set are then
released after their last consumer. The corresponding
`class_recovery.release_consumed_value_group_parents` and
`class_recovery.release_consumed_value_group_partitions` spans report transfer/release counts, scoped capacity
estimates, and zero remaining rows; the estimates exclude tree-node allocator overhead. The focused value-integration
regression checks that durable memberships and exact-versus-computed identity remain unchanged across both release
boundaries.
The pointer-formal and address-quantity prepasses, local memory-address projection, packed-flow projection, local
operation-relation scan, caller-binding pass, and pointer-adjustment scan use borrowed `DenseGraphRecordPointerIndex`
views over one-based operation/value vectors rather than constructing temporary `unordered_map<GlobalDfgId, pointer>`
tables. Every lookup verifies that the row at `id - 1` carries the exact requested ID, including graphs scanned after a
durable occurrence budget has stopped identity publication. The grouping span reports the first two passes; the
`class_recovery.build` span and aggregate log report value and operation pointer rows avoided across all converted
passes. The static-dispatch evaluator also uses the checked views for value, operation, and memory-access rows, both
for caller expressions and recursively leased callee-return dependencies. Its build span and completion log report
the separately aggregated rows that no longer need per-evaluation pointer maps. These are exact row counts, not
estimated bytes. Machine-data image-read facts are interned through static-dispatch feedback; after call-target facts
retain their durable read-row IDs, `class_recovery.release_consumed_machine_read_fact_index` drops the temporary
address-key directory before metadata probing. Its span/log expose the interned row count, scoped key-payload estimate,
and zero remaining entries; the machine-read facts themselves remain in the model. Memoization, active-cycle detection,
entry substitutions, and call-target maps remain separate
because they hold recursive state or multi-key relationships rather than immutable graph-row directories.
Resolved object and subobject relations similarly shed their build-only deduplication sets and pending relation buffer
once address roots have been mapped to object groups and the accepted proofs have moved into `model.relations`.
`class_recovery.release_consumed_object_relation_staging` reports each key/row count, a scoped key-value plus vector
buffer estimate, the last-consumer boundary, and zero remaining rows; tree-node allocator overhead and nested relation
payloads transferred to the model are excluded. The constructor-phase vbtable integration fixture verifies that its
MUST `SubobjectAt(+0x40)` proof remains in the durable model across the release.
After memory-access projection consumes address supports needed for durable relations and emits every
activation/lifetime frontier, `class_recovery.release_consumed_object_view_staging` drops the runtime-address support
index, static-address and lifetime-qualified address-to-object-group indexes, the first-root lifetime-epoch directory,
and uncertainty-frontier deduplication sets before field-index sorting. Durable object-group origins, root memberships,
relation rows, and their provenance remain in the model. The span/log report entry counts for each released address
directory, support roots and occurrences, ambiguity/frontier keys, recursive activation rows, an estimate of map value
records, address-space name bytes, nested vector capacity, and set keys, plus zero remaining rows. Tree-node allocator
overhead is excluded. RAM/TLS, unknown-call lifetime, and vbtable regressions prove each address directory had real
entries and that durable object views survive the release; CFG-joined lifetime-history coverage also proves the
first-root epoch directory was populated and the emitted frontier survives release.
Local use-observation extraction resolves operation memory-access IDs through the checked dense view and joins
ordered operation/call-boundary rows with a streaming cursor. Its stage span and aggregate build span/log report both
avoided index row counts. The one-access zero-cache regression and two-tail-boundary role regression check exact
counts while preserving the address/content and call/branch roles derived from those rows.
Operation identities are materialized once into the model's append-order node index; values that name a defining
operation resolve its stable anchor and stability directly through the occurrence descriptor. The
`class_recovery.build_durable_identity_index` span reports
`class_recovery.identity_occurrence_index_descriptor_bytes`, the fixed descriptor footprint; it is independent of
per-function node count and excludes model-owned identity strings. No per-node occurrence slots, duplicate
anchor/stability tables, or unused value-anchor strings are retained in `FunctionWork`. Value grouping also walks
these dense descriptors directly; it does not build a second ordered `(function index, value ID)` occurrence map that
has no consumers. After deterministic function ordering, the anchor preimage, function-content digest, and optional
module identity are moved from `FunctionWork` into the output manifest instead of being copied while both owners remain
live. The stable function anchor is likewise retained only through operation/value and CFG-edge identity construction,
then moved to its durable function row; later provenance and context keys read that row by the frozen function index.
The identity span and lifecycle log report the moved string count and exact character payload bytes.
The validated, address-sorted source manifest follows the same ownership rule: it is copied once from provider input for
canonicalization, then moved into the model after graph identities are precomputed. A retargeted lookup directory lets
the existing function-work resolver use that durable copy for later interprocedural anchors. The handoff span/log report
module-row parity, source vector capacity, and zero remaining staging modules rather than retaining a duplicate manifest
through the whole-program passes.
After graph-backed stages finish, only the sorted unique-space alpha maps remain needed from `FunctionWork`. Those
per-function vectors are moved into a compact index-preserving directory, and the larger `FunctionWork` backing array
is released before guard normalization. Its lifecycle span/log reports function-order parity, moved slot counts,
retained nested-buffer bytes, and estimated net container capacity reclaimed. Guard normalization then indexes the
compact directory by its frozen positional function index, avoiding a second whole-program `FunctionWork*` directory;
the normalization span and build completion telemetry report the checked lookup strategy. After the last guard rewrite,
the compact directory and its nested slot buffers are released before query-index construction.
This projection is still proportional to the analyzed operation/value/memory corpus, so it does not yet bound total
whole-program PSM working memory. Store-backed Global DFG services now release duplicate canonical `source_inputs_`
after publication and reload exact revisions from immutable records; no-store compatibility services intentionally
retain those inputs. The remaining residency work requires further fact compression or scoped streaming, plus a full
audit of query paths and cancellation behavior around cold body reloads.

## Navigation

- [Design and acceptance plan](../../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) defines the model,
  solver stages, required fixtures, scaling gates, reports, and observability.
- [Mandatory stress fixture specification](../../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md)
  is the required machine-only integration-test matrix.
- [Core public contract](../../core/contracts/class_recovery.cppm) defines stable node references, model records,
  build policy, query APIs, and persistence boundaries.
- Build cancellation is polled inside large semantic-use scans every 256 operation, field, or relation rows. A
  cancelled staging model is discarded; the use-observation span records the exact stage and bounded scan counts.
- [Source modules](src/README.md) document the service implementation and its relation to Global DFG.
- [Tests](tests/README.md) document unit and whole-program fixture coverage. The S1.11 affine-array case combines a
  16-byte shift-scaled record, an exact strength-reduced 20-byte stride, a wrapped-shift negative case, a
  two-dimensional grid, and count-guarded SOA lanes; its paired reports show traversals through each address route.
  The S1.12 packed-memory case preserves unaligned/overlapping byte spans, transparent bit extraction, and
  branch-specific float-versus-integer views without choosing a source union layout. The S1.13 scalar-use case
  keeps signedness unresolved across signed/unsigned comparisons, requires a downstream dereference for pointer
  evidence, and recognizes vector use at an exact XMM0 return binding or a direct call-argument binding only when
  the applicable machine profile declares that complete vector-class slot. The S1.14 ABI fixture checks partial
  register write rules, opaque truncated-pointer views, explicit vector argument profiles, fifth stack-argument
  rebasing, hidden sret versus receiver storage, and rejection of an unassigned register as a formal input.
  The S1.15 lifetime fixture reuses a frame slot across an unknown-effect boundary, follows a stack address published
  in global storage into another function, and proves that an RSP-based receiver spill is not merged with the
  receiver's field view. The S1.16 decoy fixture independently reads matching Account and Car fields, then passes both
  origins through one untyped helper at separate callsites and through a PHI-selected pointer. It checks that owner
  groups stay separate while their measured layout shape is shared, and that layout compatibility never becomes
  nominal type or object identity. Paired reports retain the matched call routes and source provenance.
  The shared-callee guard fixture calls one field reader from separate Vehicle- and Ped-like callers; it checks that
  the two projected field views keep their own discriminator values while the reader's local field remains
  unconditional. Its semantic and raw Global DFG reports are categorized under `tests/reports/semantic_model` and
  `tests/reports/global_dfg/control_flow`.
  The S2.1 virtual-family fixture separately defines a canonical Entity/Vehicle/Ped object and three-slot table image,
  resolves update calls from relocations, and keeps source class names confined to report-only oracle sketches.
  The vptr lifecycle case also dispatches once while the Entity construction table is current and again after the
  Vehicle vptr STORE, then preserves phase-specific destructor dispatch, residual unknown targets, and Ped address
  reuse in its paired reports.
- [Parent services directory](../README.md) owns CMake service registration and shared build dependencies.
- [Global DFG](../global_dfg/README.md) owns Low P-code graph construction, CFG/SSA, and interprocedural traversal.
- [CMake target](CMakeLists.txt) defines ReCode::ClassRecovery; [build.bat](build.bat) selects the focused
  class_recovery mode from the repository root.

## Dependencies and validation

The service uses C++23 modules, ReCode::Core, the authoritative ReCode::GlobalDfg query service, runtime
telemetry, and the existing vcpkg-managed dependencies of those targets. It does not depend on the decompiler.

`ClassRecoveryBuildPolicy::maximum_pointer_depth` bounds nested pointer-field following, while the independent
`maximum_pointer_transfer_depth` bounds exact value/call relation hops used to carry pointer and general type-use
interpretations across the program. `maximum_static_dispatch_feedback_rounds` separately bounds immutable CALLIND overlay epochs, allowing
an already discovered callee's memory effects to reveal further targets without publishing derived targets into the
shared Global DFG registry. Long call relays therefore do not consume the budget intended for nested object paths.
Static target evaluation follows both P-code MULTIEQUAL operations and canonical Global DFG PHI values, so a known
first-entry target remains available while loop-carried inputs are still unresolved; productive feedback can then add
new candidates without turning a partial target set into a closed effect guarantee.
`ClassRecoveryBuildPolicy::initial_analysis_call_targets` optionally seeds one build with immutable facts from an
upstream target producer. Rows must reference installed indirect-call boundaries and installed candidate bodies;
they seed only the build's query overlay and never mutate Global DFG's shared target registry. Automatic discovery
can widen a seeded candidate set and reopens a seeded closed row if it finds an omitted address. The selected target
facts and residual status are retained in the immutable model's indirect-call table, while the build policy remains
focused on bounded computation controls.

`ClassRecoveryBuildPolicy::external_callback_relation_contracts` supports selected asynchronous callback lifecycles
across opaque registration and dispatch calls. It validates exact callsite graph references, ABI storage slices, and
the registered callback code pointer before adding separate hypothesis-strength context-capture and event-binding
relations. Opaque effects remain incomplete, and no synchronous callback frame is fabricated.

`ClassRecoveryBuildPolicy::external_memory_no_write_contracts` accepts provider-owned, versioned facts for exact
external code addresses. During a build these facts close only memory-write uncertainty for matching absent direct
calls; installed bodies take precedence, and indirect or residual targets remain open. The contracts are included in
the durable model identity and schema-v46 snapshots, and `create_memory_region_overlay` exports them for later Global
DFG queries. They do not claim register preservation, return values, exceptions, object lifetime, or any other effect.

Exact signed pointer arithmetic remains in the model as `address_expression`. When both endpoints have a proven
data-pointer interpretation, the model also emits a normalized `subobject` adjusted-view relation; a negative
adjustment is oriented from the lower-address endpoint to the higher-address view. This relation retains its
call/guard certainty and provenance, links separate object-view groups for navigation without asserting whether
they share an allocation, and never promotes adjusted addresses to `ExactBits` or `SameObject`.

Before a model is hashed or indexed, structurally identical relation rows are coalesced and their operation-level
support occurrences are unioned. Schema v46 also retains each original relation producer's support-occurrence group
beside that compatibility union, so equal facts from separate derivations remain distinguishable without copying
relation operations into another index. Older snapshots retain the union and mark producer grouping unknown; the
decoder never fabricates a group from that union. These bundles are provenance storage only and do not yet claim a
rule-aware AND/OR proof interpretation. Distinct callsite, guard, range, or boundary facts remain separate. Guard
routes remove only repeated copies of the same edge atom, preserving distinct CFG edges as separate alternatives.
Semantic report graphs include each relation's boundary occurrence in the edge label so two observations between the
same values remain visually distinguishable.

The immutable result exposes `find_node_views`, `get_group`, `query_fields`, `query_relations`,
`query_use_observations`, `query_memory_alias`, `query_points_to_facts`, `query_escape_facts`,
`query_regular_type_graph`, and `explain` for bounded
client access to contexts, storage origins, candidate fields, explicit machine-use roles, possible target regions and
byte coordinates, lifetime escape routes, pairwise field-range overlap and exact bit mappings, type evidence,
provenance relations, and unresolved frontiers. Unknown or unrelated pointer roots remain unresolved rather than
being treated as disjoint. Object-group queries return the persisted address-space or activation-scoped origin directly.
The regular type graph additionally attaches context-compatible type-use evidence references to field-content routes,
including scalar interpretations and pointee read/write requirements. Its independent annotation budget can make the
query partial without dropping structural routes, and these annotations remain machine evidence rather than nominal
source type declarations.
`create_memory_region_overlay` exports a separate immutable Global DFG query view for exact absolute process-storage
and explicitly addressed TLS-template fields. It pins each binding to the source function body revision and target
snapshot, uses stable abstract-region identity plus signed byte coordinates, and drops access rows whose contextual
owners disagree. A TLS coordinate names a per-thread storage template; it can carry a same-thread synchronous call's
memory effect but does not identify one concrete thread instance or establish cross-thread object identity. The
exporter still omits activation-local stack, affine-array, dynamic, open-target, and otherwise ambiguous mappings.
The current stack-region identity contains function scope and inferred static lifetime epoch, but no dynamic call-stack
activation token; exporting it as an exact cross-call coordinate would merge separate invocations of a helper or
recursive frame. Supporting stack effects in this overlay requires call-context-qualified bindings and resolver-side
activation matching. The exporter also does not yet implement general strong/weak updates, CFG-wide byte reaching
definitions, or opaque-call memory summaries. The stress fixture passes both global and TLS rows through synthetic
query storages into Global DFG; the TLS
case checks a direct writer call and the original callee STORE provenance, while separate assertions keep equal
numeric RAM/TLS coordinates distinct and stack frames unexported.
`apply_user_hypotheses` returns a new generation from the source model and full active hypothesis set, preserving
machine observations alongside hypotheses and marking each client contribution with its stable ID.
Every model also pins the Global DFG machine-data image epoch alongside its graph and call-target revisions so future
static-image observations can identify the exact bytes and relocation map used during analysis. A build binds every
Global DFG value, slice, and CALLIND query to one `GlobalDfgQueryTargetEnvironment` from its paged source inventory;
productive indirect-target rounds create a new immutable environment for the newly published overlay epoch. This keeps
service identity, graph/call revision, machine-data revision, and query-local target rows coherent across the build.
After the final memory-state resolver query, the builder copies the small environment session identity needed by local
points-to derivation, then drops its references to the query environment and both overlays. Caller-owned overlay
objects are left untouched; `class_recovery.release_consumed_query_environment` reports bounded overlay row counts,
caller ownership flags, and zero remaining build-local handles.
Bounded indirect
target discovery reads only complete read-only non-executable mappings or exact supported relocation expressions;
its replaceable call-target contributions preserve residual Unknown and are recomputed after graph or image changes.
The build also captures the full digest-only Global DFG machine-data inventory. Exact IDs retain loaded-byte content,
while relocation-normalized IDs mask loader-owned slots and include their formulas separately; ranges and both
relocation endpoints use module RVAs when mapped and explicit absolute coordinates otherwise. Per-module coverage
must exactly span the provider-declared image before the model exposes a whole-image digest. Partial data stays
queryable as known evidence and never fills missing bytes with zeroes.
Before value grouping, the analyzer identifies ABI register formals that the callee actually dereferences, resolves
their direct-call actuals once, and treats their address-calculation dependency cones as pointer views. Exact signed
`INT_ADD`/`PTRADD`/`PTRSUB` steps are retained as contextual address-expression relations across the call boundary;
related object views remain separate and are never converted to exact-bit or same-object equality by an adjustment.
Stable function content IDs include the effective ABI calling-convention and machine-effect profiles, Low P-code
operations, CFG, memory-access layout, and the Global DFG source-body manifest. Function fingerprints use the v5 format;
direct branch targets are owner-relative only when they resolve to an instruction in the same local graph; without
module mappings, calls and absolute memory targets retain exact address bits.
models with resumable dependency rows use identity v24; models without those rows retain the rule-version-specific
identity format, and legacy snapshots keep their earlier identity semantics.
The model ID folds canonical model facts through a bounded-memory SHA-256 chain and excludes process-local revision
counters; equivalent final facts therefore keep the same identity across graph installation order and unrelated image
revision changes, while a body, ABI/effect profile, field, context, resolved-target, active hypothesis, or observed
static-image read-content change produces a different identity. Static-image evidence keeps a digest of the exact
returned chunks, permissions, byte order, and relocation expressions without retaining raw image bytes; the full
source-data inventory also records exact and relocation-normalized region digests, module coverage, and complete
module IDs when every declared byte is represented and all relocation equations have stable module-relative
endpoints. A derived whole-image-set identity additionally requires known target architecture and stable identities
for every complete module; unknown formulas, missing targets, and unmapped targets leave it unavailable. Provider-
supplied image-set IDs remain separate from this derived identity. The semantic snapshot writer emits schema v46 while
retaining read compatibility with schemas v2-v45. Schema v46 serializes relation support bundles and an explicit
coverage flag; the stable model identity includes those groups when present. Schema v41 introduced value-only resumable pointer-dependency rows,
including source membership, relation and destination handles, demanded bits, use role, context, optional current-memory
epoch, pinned query-session identity, and the condition under which draining the queue can restore completeness. Schema
v42 adds a deterministic outgoing-transfer ordinal so each pending source membership retains one adjacency cursor
instead of one row for every outgoing edge. Older snapshots migrate with an empty dependency queue, while non-empty
schema-v41 queues retain their legacy edge-per-row identity and resume semantics. `resume_pending_dependencies` accepts
a positive delta-work budget and returns a new immutable generation; cursor rows survive snapshot round-trips and do not
retain graph pointers or process-local graph handles. The work budget bounds processed deltas, and high-fanout queue
storage scales with pending source memberships rather than their outgoing relation count. Schema v43 adds a
domain-separated `memory_state_epoch_identity` derived from the full immutable model ID. Every memory-state fact handle
and resumable dependency is interpreted only within that owning generation; resume validates the epoch before reading
queue handles and refreshes it with each new immutable generation. The label is a snapshot-generation binding rather
than a standalone memory-table digest, so it may advance for non-memory semantic changes and need not match an
independent rebuild. Schemas v2-v42 are migrated by deriving the explicit epoch label from their persisted model ID;
schema v43 retains its explicit epoch and migrates the new cursor as empty. Schema v44 adds a value-owned
relation-table cursor for deferred call-argument, return, PHI, and callback use roles.
The cursor resumes from the canonical relation index without reacquiring graph bodies; its rows retain relation
provenance, exact bit ranges, context, and evidence strength, while graph-only width and ABI-slot details remain unknown.
During resume, the copied pending-cursor vector is released immediately after its rows move into the private deque; if
the delta budget leaves a frontier, only the unprocessed deque rows are materialized back into the new immutable model.
The caller's source snapshot remains unchanged, and a bounded lifecycle span/log reports row parity and the released
vector-capacity payload estimate. The cursor-validation deduplication set is released immediately after validation.
After the cursor loop, its points-to index, transfer adjacency, role lookup, visited-state, and overflow-deduplication
directories are released before escape widening and snapshot query-index rebuilding. The remaining deque suffix is
kept for durable resume, while release spans/logs report each staging structure's row count, transfer-edge totals,
scoped inline-payload estimate, and zero residual rows. Once that suffix is copied into the next model generation, the
private deque is released before sorting and index reconstruction; its span/log compare deque rows with the published
frontier and report live-row payload only because standard deque block/map capacity is not directly observable.
The escape-widening pass also releases its copied preexisting escape rows immediately after its mutation-safe iteration;
the model already owns the original and any newly widened facts before sorting begins.
Schema v40 persists multiple source STORE fragments per current-memory
alternative; schema v39 persists caller guard-field bindings. Schema v38 persists recursive stack-frame activation ambiguity so
static frame-relative offsets do not become must-alias proofs across dynamic recursive calls. Schema v19 stores an optional
provider-supplied target architecture, image-set content identity, and non-overlapping loaded-module mappings.
Mapped functions retain module identity and RVA, and their function anchors survive load-base changes; the current
per-function content digest normalizes known address roles and alpha-renames unique temporaries, while unsupported
absolute constants retain their exact bits. Durable function, operation, value, CFG-edge, and static-global-range
anchors are persisted as a compact lookup directory; node and edge descriptors omit owner digests already interned
in the function manifest. Schema v22 persists the pinned digest-only machine-data inventory, exact and relocation-
normalized range IDs, module-relative relocation coordinates, coverage counts, and derived full-module IDs without
raw bytes; schema v23 adds the relocation-stable derived image-set identity without replacing the provider ID. Schema
v26 requires an explicit provider attestation that the module mapping lists every module in the image set before that
derived identity can be published. The image-set digest sorts by stable module identity rather than current load
address, so rebasing may exchange module address order without changing the content identity. Snapshots older than
v26 retain their module and profile data but migrate without an unproven exhaustive-module claim or derived set ID.
Schema v24 adds bounded, digest-only table[-1] metadata reads and separate optional Itanium `type_info` and MSVC x64
Complete Object Locator evidence. Schema v25 adds provider contract IDs to asynchronous callback capture/event
relations and preserves the new relation kinds while older snapshots remain readable without fabricated callback
facts. Schema v27 adds explicit machine-use observations; schema v28 adds abstract memory regions and PointsTo/Escape
rows; schema v29 persists signed region-relative byte coordinates while older v28 rows migrate with their offsets
unknown. Schema v30 persists directional lower alternatives and upper type requirements; schema v31 persists
read-pointee and write-pointee requirements, while earlier schemas leave those capabilities unspecified. Schema v32
persists exact packed value-to-memory bit mappings, v33 typed STORE guard contexts, v34 interprocedural current-memory
routes, v35 selected packed current-memory ranges, v36 exact caller/callee memory displacements, and v37 typed caller guard-context handles for each memory route hop, and v39 caller guard-field proof links scoped to exact memory-base storage roots, with materialized ABI rows retained only as optional corroboration. Rule set v23 admits complete ordinary byte facts backed by an
exhaustive set of exact source-to-memory routes, including disjunctive branch values; v24 extends those exact routes to
installed callee STOREs while keeping unresolved target alternatives open; v25 maps a complete LOAD from a byte slice of a wider callee STORE and preserves the slice's source bits and byte order; v26 retains only exact full-width memory-base argument rows and links caller guard operands to fields whose owner root has the routed caller memory-base storage. Rule set v27 keeps caller-contextual discriminator comparisons on caller-relative projected field views and preserves the shared callee observation's own local CFG guard; rule set v26 snapshots remain readable with their recorded identity semantics. An ABI argument row is optional corroboration, and the caller predicate stays in caller scope rather than being copied into the callee's local context. Older rule-set snapshots retain their recorded semantics. The analyzer
first obtains the actual table address point from the object-vptr
relocation and checks it against the selected CALLIND slot; the method slot itself is never treated as table[-1].
Only structurally validated metadata publishes an ABI schema or encoded type name. Mapped unrecognized bytes remain
unresolved evidence, and an unmapped slot does not prove that RTTI is absent.
Function manifests persist
the exact optional ABI calling-convention, machine-effect, and memory-byte-order facts from each indexed graph;
schemas before v18 retain those profile facts as unknown. Schema v13 persists address-space-qualified absolute and TLS storage origins plus function-scoped stack-frame
origins; schema v14 adds exact reaching-store state alternatives at queried access points; schema v15 adds external
lifetime-effect contracts; schema v16 persists the deterministic build limits and query modes with a separate policy
digest. The policy manifest excludes callbacks and process-local revision preconditions, and does not alter the semantic
fact model ID. Schema v17 adds per-read static-image content digests to the semantic identity and snapshot provenance.
Schema v18 adds typed per-function profile rows; schema v19 adds the source image mapping manifest; schema v20 adds
durable operation/value, CFG-edge, and static-global-range identities; schema v21 adds exact source-byte coverage,
whole-body digests, and mapped contiguous code ranges without persisting raw instruction bytes. Older snapshots reload without fabricating facts or settings
introduced by later schemas. Schema v11
preserves exact caller-relative field projections with their source field row, callsite, and signed
receiver adjustment. Guard contexts preserve disjunctive route alternatives and conjunctive atoms
per route instead of reducing a nested path to a flat, ambiguous edge list. Typed guard atoms also unwrap bounded
width-preserving COPY/CAST and constant INT_AND chains, retaining the original SSA source and composed bit mask as
durable operands for packed discriminators.
Each indirect-call fact also persists a bounded operation-level route, including local definition edges, reaching
STORE-to-LOAD evidence, image reads, and the final CALLIND use. Edge strength is retained so a may-alias memory
route is never presented as a must dependency after the source graphs are evicted.
Simple CFG comparisons retain typed SSA operands, bit widths, signedness, exact edge polarity, function scope, and
provenance in contexts; compound, PHI, and unsupported conditions remain unclassified instead of being parsed from
display strings. Occurrence postings are derived from the semantic fact tables and rebuilt after snapshot reload;
they are not part of the durable snapshot payload. Schema v12 adds deduplicated observed-layout shape candidates with
supporting field-row handles; candidates preserve separate object groups and do not imply nominal type equality.

Build and run the focused service tests from the repository root with:

    build.bat class_recovery --test

GoogleTest case selection is available through --gtest_filter=PATTERN. Markdown integration reports are generated
under the build tree and compared with reviewed baselines in tests/reports/.
