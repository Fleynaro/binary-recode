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
Type-use rows distinguish whole-value interpretations from a selected half-open bit range on a wider SSA value.
Range-qualified evidence follows exact source/destination mappings by intersecting their bit intervals; when one typed
value is assembled from several fragments, evidence retains both the fragment's carrier bits and its coordinates in
the anchored logical value. Polarity, strength, context, and provenance stay attached, and computed-dependency relations
are never treated as copies. Packed-lane evidence is kept out of whole-value field-shape and pointer consumers until
those projections model the selected range themselves. Semantic reports show both source and logical-view intervals.
Bounded regular type-graph queries also expose pointer-target shape constraints for exact field-slot assignability:
read-only pointee requirements create covariant candidate-layout edges, write-only requirements create contravariant
edges, and mixed read/write use keeps both directions. Each result retains the slot relation, both points-to facts,
capability evidence, context, certainty, and open-target markers. These are type-shape constraints, not runtime value
flow or nominal type equality; candidate pairing and work are bounded by `maximum_type_constraints`.
After current-memory resolution, provenance-backed exact relations connect STORE values to later LOAD results only for
the exact byte/bit intervals justified by the source fragment, memory mapping, and access context. Interprocedural
routes can emit several exact segment relations from one complete multi-STORE alternative; the independent route binder
must prove each address substitution and unique ABI pointer binding. A segment remains partial when its source STORE
supplies only part of the loaded value. The relation retains the callsite context, guard, memory-load transformation,
and weakest certainty among memory and call proofs; a MAY argument route therefore remains MAY. One complete local
caller guard is supported when the memory fact, call route, and ABI argument carry structurally identical typed
predicates and CFG edges. Mismatched or incomplete guard contexts, ambiguous bindings, unresolved targets, and
incomplete routes remain current-memory evidence only. These relations constrain compatible machine-use
interpretations; they do not establish nominal type or object identity. Rule set v50 adds anchored logical-view ranges
so a type use on the whole LOAD can flow backward through each exact source segment without widening a fragment into
the whole value.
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
one vector per nested range for contiguous storage; page-backed storage copies only the selected row payload into a
view-owned buffer, so returned route spans stay valid after page eviction. Public compatibility reads still materialize
`SemanticContextFact`. The fixed descriptor rows and all five flat guard/text arenas use the shared bounded fact-page
cache by default, with independent spill policy switches for rows and payloads. All segments detach through
copy-on-write on mutation and leave the versioned snapshot JSON shape unchanged.
Predicate-only normalization appends a replacement string range and updates one fixed row, so typed guard provenance
and caller alternatives remain intact.

Unresolved analysis boundaries use `SemanticFrontierTable`: each fixed row retains optional occurrence and object-group
handles, its context and exact half-open bit interval, while stable reason codes and bounded explanations share one
UTF-8 text arena. This keeps uncertainty queryable and serializable without retaining one heap-owning string object per
frontier. Snapshot batch assembly rebases both string ranges; resume filtering rebuilds retained rows atomically, and
the same row/text pair participates in the model spill budget and copy-on-write mapping. By default both segments also
use the shared bounded fact-page cache after spill. A page-backed read copies one row's reason and explanation into an
owning `SemanticFrontier`; zero-copy `view()` is restricted to resident or contiguous-mapped rows so a diagnostic
string view cannot outlive its page lease. The spill regression forces eviction with a one-page cache and checks
occurrence zero, bit ranges, iteration, diagnostic text, backing telemetry, and cleanup.

Static global-storage identity facts use `SemanticGlobalStorageIdentityTable`. A row identifies a canonical image-backed
or absolute storage range by stable digest plus collision-verification material, address space, optional module/RVA,
current absolute address, size, and relocation stability. The exact operation-occurrence handles that touched the range
remain as flat provenance. Repeated address-space and module labels are interned and digest text is stored in one shared
arena. This table contains range identity and access provenance, not memory bytes or the DFG operations themselves;
snapshot and query APIs continue to expose owning compatibility values.

Durable CFG-edge identities use `SemanticCfgEdgeIdentityTable`. Fixed rows retain the function manifest index, local edge
ID, stability class, and ranges into one shared arena for the stable digest and canonical edge descriptor. Stable-edge
resolution reads these views directly, while snapshot and compatibility boundaries materialize the existing owning row
shape. The edge rows and text share the model spill mapping, and batched snapshot decode rebases their text ranges.

Client semantic-tag assignments use `SemanticTagAssignmentTable`: each fixed row retains its semantic-domain handle,
context scope, evidence strength, and interned label index. Repeated labels share one dictionary entry and UTF-8 arena
per model generation. Spill and copy-on-write cover all three segments, while the snapshot format and owning public tag
value remain unchanged.

Observed layout candidates use `SemanticObservedLayoutShapeTable`. Fixed shape rows refer to flat slot rows and flat
object-group/source-field memberships; each slot stores exact logical bit ranges and references to shared bit-mapping,
affine-stride, and value-kind segments. This avoids keeping nested vectors in each authoritative shape while preserving
the existing owning shape value at the snapshot/API boundary. Shape views keep these spans pinned to the immutable
model generation, and all seven segments join the same spill mapping and copy-on-write lifecycle.

Exact decoded-byte ranges are kept out of the per-function manifest rows in `SemanticSourceBodyRangeTable`. Each
function has a fixed `(range_offset, range_count)` membership row; range rows refer to one shared text arena for the
address-space label, optional module identity, and digest. `ProgramSemanticModel::source_body_range()` exposes a
range view, while `get()` materializes an owning compatibility value. Snapshot JSON/CBOR keeps its existing
per-function `source_body_ranges` shape. Fixed function-membership rows, range rows, and the address-space/module/digest
text arena use the shared bounded fact-page cache. A paged range view copies only its selected text bundle into
view-owned storage, so it survives page eviction without pinning a cache frame; contiguous storage keeps zero-copy
views. This removes the nested vector and per-range string allocations. Function identity/source metadata is now stored in
`SemanticFunctionManifestTable`: fixed rows, identity text, and deduplicated ABI/effect profile payloads share the same
bounded page cache. Rows point to exact serialized profile ranges; hash collisions are checked byte-for-byte. Public
reads decode owning profile values, so no evictable page is exposed and no resident profile-object dictionary remains.
The content index is builder-only and is released at the spill/finalization boundary. Later appends start a fresh
deduplication batch without scanning old rows; explicit compaction traverses all rows and deduplicates them again.
Snapshot values and the portable snapshot schema remain unchanged. The table is an identity
directory, not a semantic evidence-fact store. `ClassRecoveryQueryIndexSpillTest.SourceBodyRangeRowsUseBoundedPageCache` checks empty
function memberships, exact range/text parity, forced row and text page eviction, retained view validity, telemetry,
opt-out storage, and temporary-file cleanup.

The bounded spill policy also covers the compact value-relation directory family: points-to support occurrences,
exact-value group headers and memberships, and semantic-domain headers, memberships, and rule codes share the same
temporary fact-page file and per-model/process cache. Public helpers return a range view: resident and contiguous
storage stays zero-copy, while paged iteration retains the shared source and copies one row at a time without pinning
an evictable frame or allocating the complete range. Snapshot validation and serialization use checked row reads for
paged headers and retain the existing portable
JSON/CBOR arrays. This bounds these directory rows and memberships under the page-cache policy; it does not bound
unrelated primary-mapped payloads or whole-build peak memory.

Optional ABI table[-1] evidence is owned by `SemanticVirtualTableMetadataFactTable`. Fixed rows retain the Itanium/MSVC
schema result and address coordinates; CALLIND support ordinals, digest-only image reads, and address/name/reason text
live in flat segments. Probe merges replace one fact row and compact unreachable payload before publication. The
default spill policy pages all four flat segments, including the potentially large shared text arena, through the
shared bounded cache; `page_back_virtual_table_metadata_text` keeps this text policy independently measurable.
Materialized facts own their selected strings, so eviction cannot invalidate metadata returned to clients. Snapshot
encoding keeps the existing owning wire shape, and copy-on-write detachment preserves the published generation.

The value-only codec provides cancellable deterministic encode/decode operations and can be paired with the injected
[`ISemanticSnapshotStore`](../../core/contracts/class_recovery.cppm)
capability to publish immutable content-addressed generations independently of Global DFG body residency. The
file-backed implementation in [`semantic_snapshot_store.cppm`](src/semantic_snapshot_store.cppm) bounds both one
snapshot and aggregate payload bytes, makes a completed generation visible atomically, and checks its SHA-256 locator
before handing bytes back to the codec. `IClassRecoveryService::build_and_publish_snapshot` composes automatic
whole-program build, compact encoding, and store publication into one cancellable operation. It returns the stable
model ID, content locator, completeness, and bounded counts. The build-to-publish path streams compact CBOR directly
into the store's repository-local scratch file, then releases the built model as soon as serialization finishes and
before hashing or atomic commit. The explicit compatibility encoder still returns one bounded byte string, and the
256 MiB generation cap remains a known P10 limit. [`semantic_snapshot_quota_ledger.cppm`](src/semantic_snapshot_quota_ledger.cppm)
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
The human-readable JSON encoder writes each top-level fact table row directly to its bounded output stream and reports
aggregate table/row counts plus the largest serialized table. This avoids holding a second full-model JSON DOM beside
the immutable PSM and result bytes. Decode now uses two strict syntax passes: the first retains only known schema
metadata and empty table containers, and the second converts rows in batches capped at 8,192 rows or a conservative
4 MiB JSON-DOM estimate; one batch can exceed 4 MiB only when it contains a single row larger than the batch target.
A single row is capped at a 64 MiB estimate and nesting at 512 levels; source-module and
image-data manifest arrays are streamed through the same path. Dense cross-table handles are validated once after
all batches are moved into the output model. Decode spans report parser passes, tables, rows, batches, split tables,
and estimated staging sizes. The estimate bounds JSON staging rather than exact RSS; the output model remains
whole-program resident and the current caller-owned encoded string remains live. The two syntax scans and repeated
schema-row conversion add CPU work; large-baseline throughput and peak-RSS measurements remain open. Most canonical
fact, relation, context, field, memory-state, occurrence, digest-only image-read, unresolved-frontier, indirect-target,
abstract-region, CFG-edge identity, semantic-tag, observed-layout shape, source-body-range, and function-manifest
rows/text can spill; image manifests and object projections, nested proof payloads, and
a hard mapped-page working-set policy remain open P10 work, alongside runtime integration and the 200,000-function
memory gate. A separate schema-v58 compact codec now writes a versioned CBOR table container with a fixed header,
root-array directory, offsets, lengths, and CRC-32 checks for the directory and each table section. The decoder
validates this directory before its bounded two-pass SAX reconstruction; the content-addressed store verifies the
complete artifact with SHA-256 before returning it. The compact encoder is explicitly available through
`encode_compact_snapshot`, while `encode_snapshot` remains JSON for diagnostics and canonical legacy tests. The CBOR
rows still contain schema-shaped maps, but repeated object keys are replaced by short deterministic tokens and one
bounded generation-local dictionary. This is table-framed binary persistence rather than a fully columnar layout.
The build-to-publish route uses a fixed 64 KiB RAM output window and one repository-local scratch file bounded by the
configured per-generation maximum (at most 256 MiB); while writing, that transient file may use up to one extra
generation's worth of disk beyond the committed payload quota. The store holds the repository writer lock during
encoding, rereads the scratch file in 64 KiB chunks for SHA-256, and reads both files in bounded chunks only when
verifying an existing content locator. This removes the previous complete encoded string from peak live data, at the
cost of scratch-file I/O and longer exclusive lock ownership; throughput has not yet been measured at the
200,000-function baseline. Explicit calls to `encode_compact_snapshot` still return a complete bounded string. Codec tests cover compact deterministic
round-trip, streamed byte identity, corruption rejection, relative size on a numeric fixture, durable publish/reload/decode, a one-row JSON
batch above the 4 MiB target, row rejection above the 64 MiB estimate, and JSON nesting rejection beyond 512 levels;
those estimates remain staging policy, not measured process RSS.
The final build span and completion log also report a constant-table-pass lower bound for the model's top-level vector
capacities, split between authoritative rows and derived query postings, with occurrence and durable-node directories
shown separately. It deliberately excludes nested vector/string payloads, allocator metadata, and the model root, so it
helps quantify fixed row storage without claiming to be total model memory or adding another scan over all rows.
After deterministic query-index construction, large fixed-layout postings and canonical fact tables are moved from
ordinary vectors into a temporary model-owned file-backed store. Query postings and enabled canonical fact families
use the bounded page cache by default; explicitly disabled families may remain in the OS-managed primary mapping.
The dense occurrence facts and stable operation/value
identities now share `SemanticNodeIndexTable`: each fixed row contains the function/kind/local-ID key, dense handle,
exact-value/domain memberships, and offsets into one shared digest/collision-material text arena. A compact 32-bit
occurrence-to-sorted-row permutation preserves append-order handles after identity rows are sorted. This removes the
former per-node `SemanticOccurrence` row and avoids duplicating its function/kind/local-ID fields in a second identity
row. The identity rows, text arena, and reverse permutation enter the same resident threshold, per-model spill quota,
and process page-cache reservation; their resident and backed byte counts are reported independently.
Page-backed temporary files encode disjoint serializer write ranges as independent, checked zlib extents no larger
than 64 KiB, and retain raw extents when compression would expand them. Logical write order may vary; sealing sorts
and validates the extent directory, sparse ranges read as zeroes, and compressed-file bytes stay within the reserved
logical spill budget. Spill telemetry exposes logical and physical payload sizes, saved bytes, raw/compressed extent
counts, and directory capacity. Early occurrence-identity release pages directories up to 1 MiB when paging is
enabled; larger lookup-hot directories use a contiguous file mapping to avoid a page-cache miss and owning text copy
for every random identity lookup. The spill span reports this bounded lookup-cost exception explicitly.
Snapshot schema v49 introduced this canonical `node_index` representation and omitted the duplicate top-level
`occurrences` array. Decoding schemas v20-v48 still joins their occurrence-membership rows to the canonical identity
directory by dense handle, then rebuilds the reverse permutation before validation and spill. The persisted lookup key
remains content-qualified by function generation, node kind, and local ID.
Snapshot schema v52 introduced persistence for `ClassRecoveryBuildPolicy::maximum_estimated_graph_projection_bytes` and includes a
nonzero value in the v2 build-policy digest. Older policy manifests without the field retain their v1 digest and decode
with a zero no-cap value. The default handoff cap is 4 GiB of estimated fixed graph rows, nested vector elements, and
copied string contents; setting it to zero disables this individual cap. A budget cut fails strict builds or leaves a
complete-function prefix and `graph_projection_budget` frontier in partial mode.
That frontier identifies the omitted function by entity, address space, and entry coordinate, and records the candidate
projection estimate, already retained estimate, and configured total limit so the missing coverage is actionable.
The estimate excludes allocator slack and shared typed-guard payloads, so it is a staging payload guardrail rather than
a total heap or process-RSS limit. Schema v53 adds exact-storage rows for demand-created symbolic function-entry ports
when `resolve_call_input` returns an unchanged sparse caller entry with no local Global DFG value ID. These ports are
semantic-model endpoints with stable identities, exact address-space/offset/width facts, and `call_argument` relations;
they do not fabricate local graph values. Their compact snapshot arrays participate in the normal streamed decode,
validation, and model identity paths.
Type evidence records machine-supported scalar, pointer, vector, and aggregate interpretations; use observations record
which value occupies an operation, memory, control-flow, PHI, or call-boundary role, with row-level provenance;
exact-value rows retain only groups whose selected full-width machine bits are proven identical, with occurrence handles
stored in a flat member arena. Semantic-domain rows retain approved same-quantity relationships, with members and
typed transfer-rule codes stored in separate flat arenas; stable rule spellings remain unchanged in snapshots.
Field observations use fixed rows with flat bit-map, affine-index, and text arenas. Interprocedural relation rows now
store exact range mappings, certainty, context, boundary, displacement, and transformation inline, with support
occurrences and guard/environment-contract text in shared flat arenas. The service's hot scans use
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
immutable row order regardless of backing. The OS manages primary mapping pages, so that storage is not a hard RSS cap.
The 17 derived occurrence, context, owner, and stable-identity posting tables now use the same bounded fact-page
cache by default. Posting lookup performs indexed binary searches over checked row reads and returns a lazy
`SemanticRowRangeView`, so neither the query nor a retained result pins an evictable frame. Query-index posting bytes
are reported in the structured spill event, and the span records whether the posting family is page-backed; page
eviction counts are available from shared page-store statistics and are checked by the one-frame regression.
Explicitly disabled page-backed families can still
remain in the OS-managed primary mapping; this migration reduces mapped residency but does not close the whole-model
P10 working-set gate.
After spill, canonical type-evidence, use-observation, pending pointer-dependency cursor, points-to membership,
region-lifetime escape, field observations plus packed-bit/affine numeric payloads, and relation rows plus support and
proof-bundle numeric payloads use one shared fact-page file by default, with a 4 MiB per-model and 64 MiB process-wide
page-payload cache. Durable node-identity rows, their occurrence-to-sorted-row permutation, and the identity-text
arena also use that cache. Page-backed views own only the selected digest and collision-verification strings, so no
string view borrows from an evictable page. Field guard text and relation guard/environment text remain in the primary
mapping. Field and relation views copy selected numeric ranges into view-owned storage, preserving span lifetime while
allowing source pages to be evicted. Individual families can opt out, and all enabled tables share the same per-model
budget. On pressure, the requesting provider can evict unpinned frames from other live
providers using a rotating provider order and each provider's local LRU; pinned frames remain protected. Other fact
families still use the OS-managed mapping, so this is a tested migration step and does not close P10. Memory-state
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
The service accepts machine-derived `SameType` relations as symmetric whole-value constraints only when both sides have
the same known width and compatible context. Compatible lower alternatives and upper requirements cross those
relations while retaining their original certainty and context; they never create value-bit or object identity.
Matching field slots can also exchange type constraints when machine evidence links their owner roots. The transport
requires equal owner-relative offsets, widths, packed bit maps, affine array strides, and compatible guard partitions;
its derivation retains both field accesses and the `SameType` premise. It never merges object groups, and ambiguous
owner-root membership is reported as an incomplete frontier. The published model is rebuilt from Global DFG and
machine metadata; the service has no client-authored type or field proposal layer.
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
The detached object is the internal `FunctionWorkGraphProjection`, not the full public `GlobalDfgLocalGraph`: it keeps
only the rows Class Recovery reads and omits the public graph's empty query maps, dominance indexes, input summaries,
and profile optionals. ABI/effect profile payloads are interned separately and referenced from `FunctionWork`. The
200,000-function sparse stress report estimates 464 bytes for the compact graph object versus 1,544 bytes for the
public graph, reducing the tracked pre-intern projection estimate by 216,000,000 bytes. The same run measured a
5,088,718,848-byte semantic-build private high-water, but this remains machine-dependent evidence from a two-operation-
per-function fixture rather than a hard peak-memory bound.
Detached value rows retain their canonical forward `inputs` and PHI edge associations, but omit the per-value reverse
`uses` vectors. Those lists are a traversal accelerator owned by Global DFG; Class Recovery's consumers derive their
relationships from operation/value inputs, so copying reverse adjacency would duplicate its nested allocations and
row payload. The `GlobalDfgValue` vector member remains part of each value object, but is empty in this projection.
Handoff telemetry reports omitted source use rows and capacity bytes, and the graph-release span verifies that the
detached projection retained zero use rows/capacity.
When a Low P-code operand's exact storage equals the associated SSA input/output storage, the detached operation also
omits that duplicate `StorageLocation`; the per-operation side bitmap records the verified equivalence. Identity and
packed-operand logic read the exact storage from the SSA value, while any mismatched or missing source mapping retains
the original P-code descriptors. Handoff telemetry reports elided rows and avoided input-vector capacity.
Detached operations use compact `FunctionWorkOperation` rows rather than copying the public operation row's two
heap-owning input vectors. Ordered SSA input IDs and any retained nonredundant P-code storage inputs live in two
contiguous projection-owned arenas; each operation carries immutable spans into those arenas. The arenas reserve their
complete payload before spans are assigned, and the projection is noncopyable/nonmovable so those views cannot be
invalidated by relocating their owner. Handoff telemetry reports flattened operand counts, removed per-operation
vector allocations, fixed row bytes reduced, and retained arena capacities. The 10,000-function density fixture checks
that all 500,000 operation inputs survive this representation and are consumed by the complete semantic build. The
Global DFG builder selects only instructions in the owning function entry address space, so each detached operation
stores only its 64-bit instruction offset; the full address is reconstructed from the function key for durable
identity and content fingerprints. Projection checks this address-space invariant before dropping the repeated
address-space field. The density sample measures 288-byte public operation rows and 240-byte projected rows, or
24,000,000 fewer fixed row bytes for 500,000 operations (16,000,000 bytes come from repeated address-space objects
embedded in those rows). This is a row-payload reduction, not a whole-build RSS claim.
Detached memory-access rows also replace their owning `may_reach_accesses` vector with an immutable span into a
projection-owned predecessor-ID arena. The ordered immediate-predecessor chain is preserved, so transitive memory
reachability remains queryable while the detached projection avoids one separately allocated predecessor vector per
nonempty row. The routine L7 fixture measured 200-byte public rows versus 192-byte projected rows, 8,000 fewer fixed
row bytes across 1,000 accesses, and 900 predecessor IDs in a 7,200-byte arena; this is 800 fewer row-plus-ID payload
bytes before allocator bookkeeping, while avoiding 900 per-access allocations in the detached copy. The public source
graph still owns its original vectors during handoff, and the sample does not prove a whole-build RSS reduction.
Detached SSA value rows use the private 248-byte `FunctionWorkValue` representation instead of copying 288-byte
`GlobalDfgValue` rows. Ordered input IDs and PHI incoming-edge IDs use projection-owned flat arenas; the duplicated
reverse `uses` adjacency is omitted because Class Recovery derives consumers from operation inputs. The density test
accounts for 20,000,000 fewer fixed row bytes across 500,000 values, while `PhiEdgeAlternativesDoNotMergeObjects`
checks that nonempty PHI input and incoming-edge spans remain exact. This row-size saving does not establish a matching
whole-process RSS reduction: arena contents and allocator/build-stage costs must be measured separately.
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
candidate facts have been deduplicated or merged and conflict checks are complete. The durable metadata facts and
their CALLIND provenance remain available to query, explain, and snapshot operations. They now use
`SemanticVirtualTableMetadataFactTable`; replacement can leave superseded flat payload slices temporarily unreachable,
so the probe stage compacts those slices before the table becomes canonical. The release span/log reports dedup entries
against durable facts, address-space-name payload estimate, last consumer, and zero remainder.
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
Function-local unique-space alpha-renaming ranges share one build-wide flat arena, with each function's slice sorted by
range. Their first-use ordinals preserve relocation-stable operation/value identities while avoiding one retained
vector and one map node per function/temporary range.
The short per-function map used to assign first-use ordinals is discarded before the function projection is retained;
`class_recovery.compact_graph_handoff` reports the resulting row count and shared-arena capacity bytes. One flat
build-local vector stores all function-local rows; each `FunctionWork` carries a checked begin/count slice, so equal
numeric unique offsets in different functions stay isolated without per-function vector headers or heap blocks.
Identity construction uses exact binary-search lookup within each function slice, guard normalization uses the same
slice after graph projections are released, and the arena is released after the final guard consumer. This remains a
temporary build projection and is not a persistent semantic fact table.
Paged inventory descriptors are compacted as they arrive into exact fixed identity/revision rows, one shared entity
arena, and an interned address-space dictionary. Graph leases are acquired from one reconstructed `FunctionKey` at a
time, so the builder never holds a whole-inventory descriptor vector alongside `FunctionWork`. The final source check
streams a new page at a time and compares entity bytes, address-space name, entry offset, and graph revision exactly
against that same guard. The `class_recovery.compact_inventory_revision_guard` span/log reports bounded page capacity,
compact capacity, source string measurements, and row parity; the inventory-reader span/log distinguishes capture from
revalidation. Each source page is released as the cursor advances, and the compact guard is released after the final
comparison. This removes one duplicate whole-corpus metadata representation; it does not bound the retained
`FunctionWork` graph projections.
For inventories larger than 256 functions, graph acquisition uses `GlobalDfgGraphLeasePolicy::aggregate_telemetry`:
the handoff keeps its aggregate stage span and emits progress spans per 10,000 functions instead of exporting one
lease span per graph. Standalone Global DFG leases keep their detailed default telemetry.
The staged function inventory is already sorted by durable function anchor and content ID, so cross-function owner
lookups binary-search that vector directly instead of retaining a second `std::map` with one copied anchor string and
tree node per function. Equal anchors select the first content-sorted row, matching the former map's insertion result.
The graph-handoff span and log expose the bounded lookup-strategy name; the existing function count describes its
search corpus.
`FunctionWorkLookupIndex` separately keeps a sorted `size_t` ordinal per graph-backed function for exact repeated
resolver lookups (about 1.53 MiB / 1.6 MB of row capacity at 200,000 functions on 64-bit builds). After
`bind_memory_state_invocation_routes` performs its final lookup, `class_recovery.release_consumed_function_work_lookup_directory`
releases that ordinal vector and its non-owning work span while preserving summary counters for final telemetry. Its
released-capacity metric excludes allocator metadata.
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
needs the shared unique-space alpha-slot arena plus its compact per-function begin/count directory. The
`class_recovery.release_consumed_graph_projections` span records released graph row/input counts, selected nested
vector-capacity bytes, and zero remaining projections. The builder copies only fixed begin/count descriptors into a
compact function-index directory, releases the larger `FunctionWork` rows, and runs
`class_recovery.normalize_guard_text` against each checked arena slice. A final
`class_recovery.release_consumed_guard_alpha_slot_directory` span records the slot count and releases both the
directory and shared arena after guard strings are stable. Lifecycle estimates cover only the named vector
capacities; they exclude temporary map nodes, allocator metadata, dynamically allocated strings, and other indirect
payloads. This sequencing releases
the largest temporary graph rows and per-function staging records earlier while preserving relocation-stable guard
rendering. It is not an on-disk spill format and does not bound the final semantic model itself.
The graph-release lifecycle now also reconstructs a tracked staging-capacity subtotal by summing the disjoint CFG,
memory-access, and remaining graph-vector release estimates with the still-resident `FunctionWork` descriptor buffer
and unique-storage alpha arena. Its span and log expose each component and the combined estimate. The scope excludes
dynamic strings, allocator metadata, shared guard-route payloads, leased Global DFG bodies, and semantic-model tables;
it is diagnostic accounting, not a hard byte budget or process-RSS measurement. The residency regression verifies the
sum across release stages so future changes cannot silently omit one of these tracked components.
Machine-profile handoff uses a temporary strong-candidate interner because `SemanticFunctionManifestTable` serializes
each profile into its compact pageable byte arena instead of retaining shared pointers. The ABI and machine-effect
interner each retain at most 4 MiB of estimated profile capacity and 256 candidates, and each hash bucket compares at
most 64 values. Exceeding either bound skips only pointer reuse; the manifest table still performs exact serialized
profile deduplication. Both interner indexes are released after handoff, and telemetry reports retained capacity and
both bypass reasons. The profile estimate includes profile/vector capacities and address-space/identity string
capacities; allocator metadata is excluded.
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
The machine-data, graph-handoff, durable-identity, CFG-release, and type-seeding spans close at their individual stage
boundaries. The representative-density regression sums six sequential stages and checks that they remain shorter than
the enclosing build span, preventing a late RAII destructor from making an earlier stage appear to take the entire
remaining build duration.
After graph-backed stages finish, only the sorted unique-space alpha slots remain needed from `FunctionWork`. Their
rows already occupy one shared flat arena, so the builder copies fixed begin/count descriptors into a compact
index-preserving directory and releases the larger `FunctionWork` backing array before guard normalization. Its
lifecycle span/log reports function-order parity, flat slot count/capacity, and estimated net container capacity
reclaimed. Guard normalization indexes the checked slice by frozen positional function index, avoiding both per-function
slot-vector headers and a second whole-program `FunctionWork*` directory; the normalization span and build completion
telemetry report the lookup strategy. After the last guard rewrite, the compact directory and flat slot arena are
released before query-index construction.
This projection is still proportional to the analyzed operation/value/memory corpus, so it does not yet bound total
whole-program PSM working memory. Store-backed Global DFG services now release duplicate canonical `source_inputs_`
after publication and reload exact revisions from immutable records; no-store compatibility services intentionally
retain those inputs. A source-level audit of direct body acquisition found no additional cold reload under the
Global DFG state lock: public roots acquire before locking, and nested paths either use the lock-release handoff or
resident-only lookup. Broader concurrent multi-target and cancellation regression coverage remains open. The remaining
residency work requires further fact compression or scoped streaming.

The build's `maximum_occurrences` limit is enforced during graph handoff, before the next whole-function projection is
detached. Strict builds return `resource_unavailable` at that boundary; partial builds retain the preceding complete
function prefix and publish an `occurrence_budget` frontier. The handoff span and lifecycle log report accepted and
rejected graph occurrence counts and whether a projection copy was avoided. This prevents over-budget bodies from
being duplicated into `FunctionWork`, but it is still an occurrence-count limit rather than a byte-accurate whole-build
resident-memory cap; nested graph capacities, active solver state, model fact arenas, and operating-system mapping
residency remain separate P10 work.
The fixed `FunctionWork` descriptor vector reserves at most `min(inventory_rows, maximum_functions)` rows, so a
partial build does not allocate descriptor capacity for functions it will omit. The graph-handoff span reports the
actual descriptor capacity, and its lifecycle log repeats the row count; full builds still retain one descriptor per
accepted function.
The independent `maximum_estimated_graph_projection_bytes` policy now checks the tracked detached payload before the
copy: fixed graph rows, operation/value inputs, PHI edges, memory predecessor rows, retained profile vectors,
operation-guard map rows, and copied address-space, guard, profile, and provenance string contents. It does not count
allocator slack or shared typed-guard alternatives; its span and warning log expose the accepted subtotal, rejected
function estimate, string-content subtotal, and configured cap. This avoids knowingly copying a graph that exceeds the
configured projection estimate while leaving complete model residency and the P10 page-store gate open.

PE loader output can be converted to this source-manifest contract through
[`semantic_source_manifest.cppm`](src/semantic_source_manifest.cppm). The adapter preserves current mapping bases for
address lookup, derives architecture and image-set identities from canonical loader facts, and publishes an
image-set identity only when the provider explicitly attests that its module inventory is exhaustive. This adapter is
available to service clients; automatic runtime registration remains outside this service's current boundary.

## Navigation

- [Design and acceptance plan](../../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) defines the model,
  solver stages, required fixtures, scaling gates, reports, and observability.
- [Mandatory stress fixture specification](../../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md)
  is the required machine-only integration-test matrix.
- [Core public contract](../../core/contracts/class_recovery.cppm) defines stable node references, model records,
  build policy, query APIs, and persistence boundaries.
- Build cancellation is polled inside large semantic-use scans every 256 operation, field, or relation rows. A
  cancelled staging model is discarded; the use-observation span records the exact stage and bounded scan counts.
- The whole-program build routes its cancellation checks and cancellation-aware helper stages through one counted
  probe. Optional virtual-table metadata discovery polls at target, slot-read, and address-point boundaries; a request
  there returns a typed cancellation error instead of silently publishing a model with a partially scanned metadata
  set. Build and metadata-probe spans expose the poll count and exact cancellation stage.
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
  P5 memory-to-type projection accepts sparse and endian-scattered exact fragments from one complete multi-STORE
  alternative. It intersects each STORE-to-query bit map with the full LOAD map and emits one exact relation per
  source/destination segment. Type evidence keeps the fragment's carrier bits separate from its anchored logical LOAD
  range, so a 32-bit use can annotate an 8-bit or 16-bit source fragment without claiming that the STORE operand
  itself was 32 bits. Transfers require matching byte order and memory space, exact source/LOAD widths, a complete
  memory fact, and validated call-target and ABI base bindings at each route hop; function-local normalized offsets
  are never compared across pointer bases. Derived certainty remains the weakest memory and route certainty, so a
  MAY call argument remains MAY. `InterproceduralMemoryFragmentsComposeOneRead` checks outer-byte relay fragments,
  a middle-word leaf overwrite, range-preserving backward type flow, and snapshot round-trip; positive and negative
  mapping cases are reported under `tests/reports/semantic_model` and `tests/reports/global_dfg/bitfields`.
  Exact memory type-flow now also follows an ordered multi-hop direct-call chain when each hop has one complete
  full-width memory-base argument binding and its direct target names the next function in the route. The final
  contiguous source fragment must still cover the complete LOAD, and intermediate hops must have unconditional
  local contexts; otherwise the type transfer remains unresolved. Derived relations retain every call/argument
  binding plus source STORE and destination LOAD provenance, keep the full target-qualified route guard, and use the
  weakest hop certainty. The route scan shares the bounded build-work budget and exposes accepted transitive count
  and maximum accepted depth in OTel. `OrdinaryFieldStoreAcrossTransitiveCalls` checks that a reader's f32 use reaches
  the leaf writer through a relay as MAY, with a paired report in `tests/reports/global_dfg/interprocedural`.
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
Before the build installs its private target overlay, it imports explicit service-wide producer rows from the pinned
Global DFG snapshot using body-free indexed callsite lookups. This preserves targets already published by other
analysis producers while keeping later PSM feedback isolated; explicit `initial_analysis_call_targets` rows override
the imported row for the same callsite. A caller-supplied query overlay remains isolated and is not merged with the
shared producer registry. The import work is linear in staged indirect callsites, bounded by `maximum_work_items`,
and retains only callsites with an explicit or resolved target row.

`ClassRecoveryBuildPolicy::external_callback_relation_contracts` supports selected asynchronous callback lifecycles
across opaque registration and dispatch calls. It validates exact callsite graph references, ABI storage slices, and
the registered callback code pointer before adding separate uncertain context-capture and event-binding
relations. Opaque effects remain incomplete, and no synchronous callback frame is fabricated.

`ClassRecoveryBuildPolicy::external_memory_no_write_contracts` accepts provider-owned, versioned facts for exact
external code addresses. During a build these facts close only memory-write uncertainty for matching absent direct
calls; installed bodies take precedence, and indirect or residual targets remain open. The contracts are included in
the durable model identity and schema-v58 snapshots, and `create_memory_region_overlay` exports them for later Global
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
`create_memory_region_overlay` exports a separate immutable Global DFG query view for exact absolute process-storage,
explicitly addressed TLS-template, and bounded owner-local stack-frame fields. It pins each binding to the source
function body revision and target snapshot, uses stable abstract-region identity plus signed byte coordinates, and
drops access rows whose contextual owners disagree. The returned cache identity is derived from the caller's session
label, the complete semantic model identity, and the pinned target/image revisions; rebuilding the overlay for a new
model generation therefore cannot reuse query results cached for an older memory view. The immutable pair of this
identity and epoch identifies the overlay contents. A TLS coordinate names a per-thread storage template; it can carry
a same-thread synchronous call's memory effect but does not identify one concrete thread instance or establish
cross-thread object identity. A stack coordinate is admitted only when the field address, function owner, and static
frame epoch are exact; recursive functions may contribute exact static coordinates without implying unique runtime
activation identity. Semantic-group incompleteness caused by unresolved value or call effects does not by itself erase
that coordinate: Global DFG can retain candidate-specific routes while keeping the residual target as Unknown and the
overall answer partial. Stack coordinates still do not identify runtime activations; foreign-root and nested-call use
requires a resolver-created exact binding at every supported call hop. Recursive alias conclusions and memory histories
remain conservative when a complete activation path or effect summary cannot be established. The exporter also does
not implement general alias-driven strong/weak updates, all CFG-wide byte-reaching definitions, or opaque-call memory
summaries. Integration fixtures cover exact local, direct-relay, closed indirect, disjoint-write, no-write,
open-residual, recursive, and two-hop nested stack cases, while preserving the distinction between a known guarded
route and a complete query.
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
During call binding, call-effect values are indexed once by call-site within each caller graph, avoiding a full caller
value-vector scan for every call. Builds with more than 256 call boundaries aggregate call-site snapshot/input/output
query telemetry under stage spans and counters; memory-state call-target projection also reports bounded progress spans
per 10,000 call boundaries. Ordinary direct Global DFG queries still emit detailed spans.
Stable function content IDs include the effective ABI calling-convention and machine-effect profiles, Low P-code
operations, CFG, memory-access layout, and the Global DFG source-body manifest. Function fingerprints use the v5 format;
direct branch targets are owner-relative only when they resolve to an instruction in the same local graph; without
module mappings, calls and absolute memory targets retain exact address bits.
models with resumable dependency rows use identity v24; models without those rows retain the rule-version-specific
identity format, and legacy snapshots keep their earlier identity semantics.
The model ID folds canonical model facts through a bounded-memory SHA-256 chain and excludes process-local revision
counters; equivalent final facts therefore keep the same identity across graph installation order and unrelated image
revision changes, while a body, ABI/effect profile, field, context, resolved-target, or observed
static-image read-content change produces a different identity. Static-image evidence keeps a digest of the exact
returned chunks, permissions, byte order, and relocation expressions without retaining raw image bytes; the full
source-data inventory also records exact and relocation-normalized region digests, module coverage, and complete
module IDs when every declared byte is represented and all relocation equations have stable module-relative
endpoints. A derived whole-image-set identity additionally requires known target architecture and stable identities
for every complete module; unknown formulas, missing targets, and unmapped targets leave it unavailable. Provider-
supplied image-set IDs remain separate from this derived identity. The semantic snapshot writer emits schema v55 while
retaining read compatibility with schemas v2-v55. Schema v46 added grouped relation provenance; schema v47 added
rule identities but its provenance-based premise claims migrate conservatively as unknown. Schema v48 stores explicit
premise occurrences separately from provenance anchors. Schema v49 folds occurrence memberships into the canonical
node identity directory and drops the duplicate top-level occurrence array. Independent derivation bundles are OR alternatives, and
`all_of` applies only to the explicit premise range of one bundle. The stable model identity includes the rule contract,
composition, and premise handles when present. Rule set v29 adds shared exact field-slot type constraints; v30 also
allows a complete typed guard context to carry such a constraint between accesses in the same function-local route.
Rule set v31 propagates unsized code-pointer use evidence over exact, known-width transfers while retaining
`bit_width == 0` as the semantic width. The known storage width is only a transfer-matching coordinate; it does not
invent a pointee width or turn computed dependencies into identity. Rule set v32 emits directed write-to-read
assignability for exact shared field slots: stored lower alternatives flow to loaded values and consumer upper
requirements flow back to stored values. Same-kind slot observations retain symmetric compatibility; neither relation
claims exact bits or nominal type identity. Direction is encoded by the separate `type_assignability` relation kind and
validated against its durable producer rule, not inferred from guard text.
Schema v50 adds a provenance-backed MAY `compatible_type` rule for exact full-width observations of one caller-owned
field slot; unguarded observations may cross functions, while guarded observations require matching complete typed
contexts. Schema v51 added the directed field-slot assignability rule while retaining schema-v50 compatibility. Schema
v52 persists the graph-projection byte cap and its build-policy digest. Rule set v35 adds local unguarded field-slot
type compatibility for repeated observations without claiming value or nominal-type identity. Rule set v36 permits a
direct caller-projected helper field to participate under the caller's matching DNF guard only with an exact full-width
receiver binding and an unguarded helper source row. Rule set v38 extends this through exact, unguarded intermediate
field projections: every call hop is validated and retained as provenance, while the outer caller's guard stays on the
projected constraint. The type-implication solver still rejects guarded intermediate source rows. Schema v54 preserves
their caller AND callee guard composition as explicit context references, with each child retaining its own function-
local typed predicates and CFG edges; no cross-function type implication is asserted until the solver proves those
child predicates against the exact projected receiver chain.
Rule set v39 discovers ABI register formals that are only forwarded through direct-call relays, even when the relay has
no local P-code read of that register; it materializes the existing implicit-entry-port fact and derives call-argument
bindings from the bounded reverse demand chain.
Rule set v42 rebases callee-local affine field indexes through one exact full-width call-argument relation from the
same callsite, invocation context, and guard. Missing or competing actual bindings withhold the caller field view and
record a frontier rather than leaking a function-local occurrence into caller coordinates. Its sorted scratch index
stores 16-byte relation handles, is capped at 4,000,000 rows (64 MiB payload at the cap, excluding vector allocator
slack), and is released after field projection; span and structured-log fields report candidate/substituted/unresolved
counts, capacity, and release state. This adds caller-relative affine coordinate evidence only; it proves neither
index-value equality nor object identity.
Rule set v43 extends affine-index normalization to a single scalar source plus a nonnegative constant when every
intermediate unsigned P-code range proves that no wrap or truncation occurs. For example, a 32-bit formal explicitly
zero-extended to 64 bits and incremented by one projects as the original caller index with one element-stride added
to the field offset. A same-width `i + 1`, mixed-source expression, or negative coefficient remains an opaque local
coordinate; the service does not silently assume an index-range guard.
Rule set v44 carries that checked affine form across successive direct-call field projections. If an intermediate
function passes `index + 1` to a leaf, the leaf field first retains that computed actual in the relay view; the next
projection resolves the expression to the relay's scalar formal, multiplies the existing byte stride by its affine
coefficient, and adds the checked constant contribution to the caller-relative field offset. Equal-width COPY/CAST
wrappers remain transparent only when their bit-vector range is unchanged. Missing scalar bindings and signed-stride
overflow keep the field local and publish a structured frontier. An aggregate span/log reports successful affine
expansions and rejected overflow cases; no exact-value or object-identity relation is added.
Rule set v45 allows scalar guard rebasing to match a same-width local COPY/CAST through its existing exact-value group,
after exact interprocedural argument substitutions. Constants keep canonical identity; computed, sliced, extended, or
unknown-width values do not become aliases. This changes derived guarded constraints, so new snapshots use v45 while
older snapshots retain their original rule vocabulary and migration behavior.
This bounded derivation scans at most 2,000,000 call-binding relation rows, stores at most 1,000,000 16-byte tuples, and
canonicalizes at most 1,000,000 64-bit guard tokens. Container overhead is additional; exhausting a cap records an
incomplete frontier. These
constraints do not claim exact bits or nominal-type identity. Schema-v50 compact containers remain
readable. Schema v41 introduced value-only resumable pointer-dependency rows,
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

Observed-layout candidates are stored in `SemanticObservedLayoutShapeTable` as fixed shape/field rows plus flat object
and support memberships, packed-bit mappings, affine strides, and value-kind rows. By default
`page_back_observed_layout_shape_rows` and `page_back_observed_layout_shape_payloads` put these segments in the shared
bounded fact-page cache. Shape fact views use lazy `SemanticRowRangeView` selections for every numeric segment, so a
retained shape or field view survives page eviction without pinning frames or copying an unbounded payload range.
Contiguous generations remain zero-copy, and owning compatibility reads preserve the existing shape contract.
The spill writer streams these page-backed segments into the temporary fact file with positioned file I/O, without
mapping the complete file writable. Its `class_recovery.query_index.spill.fact_page_file_copy` span reports the file
extent, zero writer-mapping bytes, copy chunk limit, and any bounded row-buffer peak. The file still consumes the same
disk budget, and the operating-system file cache is not an RSS cap. At the design baseline, if the selected fact payload
approaches the existing 2.8–4.4 GiB estimate, this removes a similarly sized writable process mapping during migration;
it does not reduce disk bytes. A 1 MiB chunk implies roughly 2,900–4,500 writes for that payload. This is a defensible
operation-count estimate, not a measured RSS or throughput result; sequential file I/O may be slower than mapped memcpy.


Indirect-call target resolution uses a compact authoritative bundle table. Each CALLIND row points into flat image-read, value-flow-edge, matched-function, and candidate-address arenas, while address-space labels are interned within the generation. The seven fixed segments share the model spill budget and immutable mapping; snapshot compatibility continues to expose the established serialized target-fact shape.

Candidate object interpretations use `SemanticObjectGroupTable`: each fixed row owns offsets into flat root-occurrence,
field, related-view, and current-memory membership segments. Absolute/TLS origin address-space names are interned once.
By default `page_back_object_group_rows`, `page_back_object_group_memberships`, and the independent
`page_back_object_group_origin_text` policy page the scalar headers, all four membership segments, and the interned
address-space descriptors/text through the bounded fact-page cache. Origin views own their selected address-space
name, so page eviction cannot invalidate it. `SemanticRowRangeView` keeps membership
queries lazy and reads one selected index at a time, so the view does not retain a page lease or allocate a copy of a
large membership range. Contiguous storage still exposes zero-copy ranges. Explicit compatibility reads can materialize
`SemanticObjectGroup` values, and copy-on-write detaches the full table before edits. Spill telemetry reports header,
membership, and origin-text bytes separately, and the existing snapshot object-group shape is preserved.
