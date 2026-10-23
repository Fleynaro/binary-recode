# Class Recovery Service Sources

The source module directory owns production implementation for ReCode::ClassRecovery. Modules import Core
contracts and query Global DFG; they do not inspect decompiler state or retain source graph pointers in the published
semantic model.

## Modules

- [class_recovery_service.cppm](class_recovery_service.cppm) implements automatic inventory scanning, stable
  provenance, conservative relation aggregation, function-scoped typed guard atoms, compact occurrence postings, and
  paged node/group/field/relation explanation queries. Its `apply_user_hypotheses` projection API replaces the full
  client `SameType`/field-layout set while retaining separately marked hypothesis-strength rows beside machine facts.
  Version 5 function fingerprints include ABI and machine-effect profiles, machine graph facts, digest-only
  source-body coverage; they normalize unmapped constant BRANCH/CBRANCH targets only when a matching instruction is
  present in the owning graph, while direct calls and static data addresses keep exact bits. Rule set v16 adds explicit
  machine-use roles. Model identities use source-manifest-qualified version prefixes and a bounded-memory digest chain
  over canonical semantic rows while excluding
  process-local snapshot counters. Published models pin machine-data image revisions alongside
  graph and call-target revisions. Rule set v18 adds interned abstract regions and point-to/escape facts with optional
  signed byte coordinates. Exact address-expression relations carry frame-base coordinates through normalized pointer
  arithmetic; unknown external values remain in a shared open region with no fabricated displacement. A bounded
  static-image evaluator follows supported CALLIND target expressions
  through local reaching stores, exact read-only non-executable image loads, and absolute or place-relative
  relocations, then iterates immutable producer-owned candidate overlays while preserving residual unknown
  alternatives. A resolved callee's interprocedural memory effects can therefore expose another target in a later
  bounded feedback round without changing shared Global DFG target state.
  Target expressions also follow canonical Global DFG PHI-value inputs, preserving known entry alternatives when
  loop-carried routes remain cyclic or unresolved; those alternatives never close the residual target/effect set.
  CALLIND facts retain bounded value and memory operation edges with their must/may strength for offline explanation.
  Scalar type-use rules classify operation operands and outputs independently, including Boolean comparison results,
  Boolean operators, integer/float conversions, and the condition operand of CBRANCH. Explicit use-role rows preserve
  the distinction between memory addresses and values, call targets and arguments, branch destinations and conditions,
  plus relation-backed call returns, PHI alternatives, and configured callback bindings.
  Exact reaching stores can also publish context-qualified current-memory-state facts beside historical guard paths.
  Rule set v23 applies this to ordinary whole-byte field reads as well as existing discriminator/packed queries;
  exact computed STORE operands retain full source-to-memory mappings, and branch alternatives remain distinct. Its
  path-complete byte-state contract accepts either a common known constant or an exhaustive set of exact mapped
  routes. Query count is bounded by `maximum_value_flow_queries` and unresolved same-space writes remain frontiers.
  Resolved current-memory call routes retain exact caller/callee base ranges and signed byte displacements; proven
  no-write calls also retain the exact caller-side CFG context before their memory-preservation shortcut. Unsupported
  address expressions remain incomplete rather than being treated as object identity.
  `ClassRecoveryBuildPolicy::external_memory_no_write_contracts` supplies versioned, exact-address provider facts for
  absent direct callees. The build composes them into its private Global DFG query environment, stores them in the
  immutable model identity and schema-v46 snapshot, and `create_memory_region_overlay` exports them to later queries.
  The claim affects only memory writes: installed bodies override it, and register, return, exception, lifetime,
  indirect-call, and residual-target effects remain independent and conservative.
  Packed LOAD and STORE observations compose exact bit-range transitions across extraction, masking, shift, and
  INSERT chains. Read rows point to the extracted lane value; write rows walk back through INSERT to the value placed
  in that lane. Computed arithmetic remains a dependency boundary and never becomes an exact copy. Structured
  frontiers retain a uniquely supported context and bit interval, while ambiguous alternatives keep those coordinates
  unset. Reports display logical field width separately from the wider P-code carrier width and include frontier
  context/range coordinates when available. Before semantic quantity grouping, direct-call formals that are used as
  memory addresses seed a bounded call-input prepass so receiver arithmetic stays in the address domain; pointer views
  propagate across exact signed address steps without becoming same-object or exact-bit relations.
  After local discriminator analysis, a unique full-width call binding can project a callee field through exact copies
  and signed constant receiver adjustments into a caller-owned field row. A bounded queue carries those contextual
  views across multiple call boundaries while every row retains its immediate parent, callsite, actual argument,
  invocation context, and weakest certainty; following the provenance chain reaches the original machine access and
  its function-local guard. Iterative call-graph SCC analysis allows local evidence to cross one recursive-component
  edge and prevents projected rows from circulating within that component. After component membership and recursive
  flags are durable, the field-projection SCC stage releases its forward/reverse adjacency, DFS visitation/order, and
  self-edge scratch before scheduling field views. Component labels and sizes remain live only for cycle-hop bounds and
  are released immediately after the projection worklist's final lookup;
  `class_recovery.release_consumed_field_projection_call_scc_scratch` reports populated edges, retained component
  rows, the last consumer, a scoped vector/bit estimate, and zero remaining traversal scratch. The post-worklist
  bookkeeping release also reports the function/component dimensions, capacity estimate, and zero remaining SCC
  membership rows. Complete normalized affine-indexed
  receivers can additionally project field coordinates while preserving their index occurrence and stride; such
  coordinates never imply value or object identity. Opaque, cyclic-address, and ambiguous receiver routes remain
  unprojected and visible as local evidence. Projection work and row counts are bounded and reported through aggregate
  span attributes and explicit frontiers. The temporary exact-copy and address-expression predecessor indexes use
  sorted `(destination occurrence, relation row)` ranges; the original relation ordinal keeps each incoming bucket's
  order stable, and both compact indexes are released after the last receiver walk. Formal pointer widths are indexed
  by sorted `(formal occurrence, type-evidence row)` handles; the earliest evidence ordinal remains authoritative,
  matching the former first-inserted map value even if later widths conflict. Eligible field and call-binding groups
  also use sorted formal/item row ranges; the seed-only eligible-field index is released after initial scheduling, and
  the call-binding index remains through transitive worklist expansion.
- The build handoff keeps each CFG block's first instruction address, function-entry membership when distinct, and
  loop-header flag. It verifies canonical operation IDs, parent-block ownership, per-block order, and call-boundary
  coordinates before reducing each nonempty block's operation list to its final operation, which is needed to explain
  CFG frontiers. Lifetime transfer then reads the canonical operation vector and compact call-boundary bits; graphs
  that fail verification keep their complete block-operation membership as a compatibility fallback. Other
  instruction addresses are not used after handoff. Per-block predecessor/successor edge-ID vectors are also omitted:
  canonical `cfg_edges` rebuilds both lifetime-pass adjacency directions. Handoff span/log telemetry reports the exact
  omitted address, operation, and adjacency rows and their row-payload estimates; the remaining block projection is
  released after the final lifetime consumer.
- The temporary per-function access-to-field directory remains live through packed LOAD/STORE projection and the
  contextual discriminator pass, its final lookup site. It is then swapped out before current-memory analysis begins;
  `class_recovery.release_consumed_field_indexes` and its lifecycle log report released functions/rows, vector-capacity
  bytes, strategy, and a measured zero-row remainder. Durable field occurrences and group postings carry later work.
 - The reverse callee-to-caller adjacency and propagation-only `may write`/open-effect flags end immediately after
   transitive may-write propagation. The per-function interprocedural-writer result used by LOAD resolution remains
   intact, while `class_recovery.release_consumed_memory_writer_adjacency` releases the consumed edge vectors, temporary
   summary bit-vectors, and drained work deque before field-source alternatives accumulate. Its span/log record function
   and edge counts, the last consumer, a scoped vector/bit capacity estimate, and zero remaining slots; deque blocks and
   allocator metadata are excluded.
- The nested per-function local STORE address summaries are released after the field LOAD candidate scan. That scan
  uses their exact normalized space/base/range data to skip reads proven disjoint from local writes; later stages consume
  the already-materialized memory-state model rows. The per-function interprocedural-writer count is captured before
  its final bit-vector is released. `class_recovery.release_consumed_store_address_summaries` reports range/map rows,
  store-function counts, a scoped bucket/key/value estimate, and zero remaining slots; map/tree-node allocator overhead
  is excluded.
- The sparse per-function map that rebases ABI-preserved stack-pointer call effects remains available to address
  resolution, invocation binding, and pointer-adjustment candidate discovery. Immediately after the latter's final
  lookup, `class_recovery.release_consumed_preserved_call_effect_inputs` swaps out the map and reports row counts,
  a bounded bucket-plus-value-payload estimate, the last-consumer boundary, and zero remaining rows. The copied exact
  bit relations and their original MUST/MAY certainty are model facts and remain available to all later stages.
- The pointer-formal prepass caches full Global DFG call-input resolutions only until the later ABI argument scan.
  That scan borrows cached alternatives to avoid copying provenance, then
  `class_recovery.release_consumed_pointer_call_input_cache` swaps the map out before callback binding and
  memory-state projection. Span/log telemetry reports entry, alternative, and hit counts, an explicitly scoped
  capacity estimate, and the zero-entry remainder; nested alternative payloads and allocator/node overhead are
  excluded.
- The pointer-register formal directory is released after direct-call prepass construction, when the call-input cache
  is its only durable downstream product. Interprocedural root vectors are erased individually after transfer to each
  function's active address worklist; aggregate span/log telemetry reports all discovered and transferred root IDs,
  estimated row capacity, unclaimed roots, and the zero remaining map rows.
- Exact-value/domain grouping releases its occurrence-sized union-find parent arrays after ordered member partitions
  are complete. Durable exact groups and semantic domains take ownership of those same member vectors by move, then
  the temporary partition/rule maps are released after model back-references and rule strings have been materialized.
  `class_recovery.release_consumed_value_group_parents` and
  `class_recovery.release_consumed_value_group_partitions` report element/member rows, transferred vector capacity,
  scoped temporary-capacity estimates, and zero remainders; map tree-node allocator overhead is excluded.
- Static-dispatch image reads are interned by operation occurrence, exact address, and width only while target feedback
  is being constructed. Once each CALLIND fact stores its durable machine-read row IDs, the
  `class_recovery.release_consumed_machine_read_fact_index` span/log releases that keyed map before metadata probing
  and reports its entry count, scoped address-key payload estimate, and zero remainder. The referenced machine-read
  facts stay in the durable model.
- Recursive lifetime classification releases its `visited_functions` bit vector and DFS finish order once recursion
  flags are durable. After transitive may-end effects reach their fixed point, the forward/reverse direct-call vectors
  and drained work deque are released before per-function CFG epoch assignment. Dedicated spans/logs report SCC scratch
  rows, call slots/edges, scoped vector-capacity estimates, and zero remaining storage; later epoch analysis keeps only
  durable function summaries and per-operation results.
- Static/resolved SameObject keys, resolved SubobjectAt keys, and the pending resolved-subobject relation buffer are
  released after the final relation-to-object-group join. Durable relation facts
  and symmetric related-group links are materialized first; no later type, guard, or layout pass reads the discovery
  containers. The release span/log expose per-container counts, zero residual rows, and a scoped key-value plus vector
  buffer estimate that excludes tree-node allocator overhead and nested payloads transferred into model relations.
- After normalized memory-access projection, the runtime-address support index, three address-to-object-group maps
  (process-wide absolute storage, lifetime-qualified absolute storage, and resolved runtime addresses), and the
  first-root lifetime-epoch map and lifetime/recursive-frontier membership sets are released before compact
  field-index construction. Any support
  occurrences needed for SameObject facts have already been copied into durable relation provenance; object-group
  origins, lifetime-change frontiers, and relations remain in the model. The lifecycle span/log report each address
  directory's entry count, support and frontier rows, scoped map-record/address-space-name/vector/set-key payload
  estimates, the last consumer, and zero remaining rows. Tree-node allocator overhead is excluded; ordered field
  postings and certainty facts remain model-owned.
- After memory invocation-route binding, the callsite-to-context lookup map is released before use-observation
  indexing. Typed contexts stay in the model, and bound route rows retain their context IDs. The release span/log
  report the map's entry count, scoped map-value-record estimate, and zero remaining entries; the tree-node allocator
  overhead is excluded.
- Address-expression value membership is stored in one dense function-indexed vector of sets instead of a tree map,
  with each discovery pass writing directly into its final set owner. This removes one map node per function and the
  duplicate set copy formerly made at handoff. The ID directory is released after inferred type evidence and local
  operation/PHI relations have consumed it, before dynamic-dispatch and memory-state expansion; the release
  span/log report exact function/value rows, map rows avoided, zero remainder, and a bounded vector-plus-ID-payload
  estimate that excludes implementation-specific set-node overhead.
- [semantic_packed_value_flow.cppm](semantic_packed_value_flow.cppm) discovers the reverse demand closure from packed,
  sliced, masked, and shifted consumers through width-safe COPY/CAST and source-preserving zero/sign-extension edges.
  It gives the builder one shared demanded-value set for all consumers in a function, avoiding false negatives when a
  physical LOAD reaches SUBPIECE or bit operations through an intermediate exact copy. Arithmetic remains a boundary;
  the module selects which transparent Global DFG queries to issue and never creates value-flow or exact-copy facts.
- [semantic_bit_mapping.cppm](semantic_bit_mapping.cppm) maps exact logical value intervals to physical memory
  coordinates after Global DFG range composition. Identity mappings use the legacy interval field; any byte-order
  projection that changes coordinates retains paired source-to-memory segments, including one-segment big-endian
  ranges and byte-reversed ranges split across physical bytes. No mapping is flattened into an unrelated interval.
  Unknown byte order and malformed ranges remain explicit frontiers. The
  packed-projection span and structured stage log report unresolved endian accesses and fields that need coordinate maps.
  The projection stage also maps a source sign bit back to its physical bit only when an actual downstream payload use
  intersects the replicated sign range. The field keeps the original one-bit extent while the canonical DFG relation
  remains conservative one-to-many sign support; an aggregate span/log counter reports these projections.
- [semantic_type_constraints.cppm](semantic_type_constraints.cppm) propagates scalar, floating-point, pointer,
  code-pointer, vector, and aggregate machine-use interpretations across full-width exact transfers, PHI alternatives,
  matched call arguments/returns, and explicit callback bindings. Produced lower alternatives flow with the directed
  value transfer; upper consumer requirements flow backward. Facts retain invocation context and weakest transfer
  certainty; computed dependencies and partial bit lanes never establish identity. Legacy snapshots retain their
  pre-directional symmetric behavior, while new snapshots serialize the bound polarity explicitly. The bounded walk
  reports direction-specific counts, context mismatches, and depth frontiers through aggregate OpenTelemetry telemetry.
- [semantic_regular_type_graph.cppm](semantic_regular_type_graph.cppm) projects the model's candidate object views,
  field observations, and points-to inclusion facts into a finite contextual graph. It uses rebuildable owner-group
  field postings to expand only relevant rows, interns repeated object-view/context states, marks recursive strongly
  connected components iteratively, and reports explicit node/edge/type-use budget frontiers. Graph edges retain
  field, points-to, and context-compatible machine type-evidence row indexes. Type-use annotations refine how a
  field-content occurrence is consumed, but do not invent a source declaration or assert SameType or SameObject.
  Recursive edges remain finite shape/inclusion references, and exhausting the annotation budget leaves the structural
  routes intact while marking the result partial.
  Object-group and canonical-shape query views also summarize the full set of observed physical byte coordinates,
  independent of the requested page. They expose whether runtime index terms can extend the access and whether the
  static envelope was representable, while leaving exact object/allocation extent unknown unless independent evidence
  proves it. Group relations retain support strength and provenance, so an adjusted subobject view remains an
  evidence-qualified relation rather than a source-level inheritance claim.
  The public query contract is declared in [class_recovery.cppm](../../../core/contracts/class_recovery.cppm) and
  implemented by [class_recovery_service.cppm](class_recovery_service.cppm).
- Pointer evidence also records read-pointee and write-pointee requirements at each dereference. These upper
  requirements travel backward through full-width address expressions and matched call/return bindings while
  retaining call context and field-operation provenance. They describe observed capabilities, not a proof that an
  unobserved capability is forbidden.
- The rule set advances to v21 because pointer access capabilities change generated facts; model identity v19
  separates these outputs from v20 models while older generations retain their prior identity rules.
- The service obtains one revision-pinned Global DFG machine-data manifest per build. It stores exact and
  relocation-normalized region digests, maps complete ranges and relocation endpoints to module RVAs when possible,
  records absolute fallbacks, and derives a module image ID only after every byte in the provider-declared image range
  is covered and every relocation equation has stable mapped coordinates. A whole image-set ID additionally requires
  a known target architecture, stable identities for all modules, and an explicit provider attestation that the module
  list is exhaustive; unknown relocation formulas stay unresolved. Set hashing uses module identities, not current
  load-address order, so independently relocated modules may exchange positions without changing the set digest.
  No image bytes are copied into the PSM. Aggregate spans and lifecycle logs report bounded region,
  relocation, byte, and coverage counts.
- [semantic_snapshot_codec.cppm](semantic_snapshot_codec.cppm) writes deterministic schema-v46 value-only model
  generations and reads schemas v2-v45 independently of source graph residency. Relation support bundles preserve
  producer-grouped occurrence provenance; legacy generations keep their flat union and an explicit unknown-grouping
  marker. This compact grouping does not yet encode rule-aware proof-combination semantics. Encode/decode operations accept an
  optional cancellation probe, check it at table and parser intervals of 256 rows/events, and abort compact JSON
  output at 64 KiB boundaries while enforcing the existing 256 MiB limit directly into the final output string.
  Encoding now emits every top-level relation array one row at a time; it does not retain the full serialized-model JSON
  DOM alongside the model and final byte string. Each temporary row is released before the next one is built, while
  nested payloads within a single row remain row-scoped. Codec spans/logs report bounded stage, row/event, byte,
  streamed-table and largest-table counts; cancellation never returns partial output. Decode makes two syntax passes:
  the first keeps only known root metadata and empty table containers, and the second converts recognized top-level
  fact rows plus source/data manifest rows in batches capped at 8,192 rows or a conservative 4 MiB JSON-DOM estimate;
  one batch can exceed 4 MiB only when it consists of a single row larger than the batch target. A single decoded row
  is limited to a 64 MiB estimate and nesting to 512 levels; these estimates are not exact RSS measurements. Each
  batch reuses the existing schema row decoder with dense cross-table validation deferred until
  all batches are assembled. Duplicate known root properties are rejected, while unknown extension properties are
  skipped as the decoder did not consume them before. Decode spans report table/row/batch counts, parser passes,
  split tables, and largest row/batch estimates. The extra syntax scan and repeated per-batch header conversion trade
  CPU for a bounded JSON staging set; the returned whole-program model and caller's encoded byte string stay resident.
  The 256 MiB snapshot cap remains per generation, and large-baseline peak-RSS/throughput gates plus binary/columnar
  persistence remain open. Schema v45 persists multiple
  STORE source fragments on one current-memory alternative, including each source's value, context, bit mapping, and
  invocation-route provenance. Schema v39 persists caller guard-field proof links scoped to exact memory-base roots.
  Schema v38 persists recursive stack-frame activation ambiguity so alias queries cannot mistake one static function
  frame for one runtime frame. Schema v37 persists typed caller guard-context handles on interprocedural
  current-memory route hops; schema v36
  persists exact caller and callee byte
  displacements on those routes; schema v35 persists selected packed
  bit ranges on current-memory facts and exact STORE-value-to-byte-container bit mappings for each reaching route.
  Schema v34 persists ordered
  interprocedural current-memory routes with exact call occurrences, canonical argument-relation indexes, and
  full-width caller/callee memory-base substitutions for transit-only ABI ports, or a proven direct leaf callee with
  no memory writes where no object-pointer substitution is required; schema v33 persists typed source
  guard-context handles for reaching STORE alternatives; schema v32 persists exact packed
  value-to-memory mappings
  when the coordinate systems differ; schema v31 persists pointer read/write
  capabilities; schema v30 persists lower/upper type-bound polarity; v2-v29 rows migrate as legacy
  symmetric observations. Schema v29 persists region-relative
  pointer coordinates and escape coordinates; schema v28 rows migrate with their unavailable byte offsets left unknown.
  Schema v27 persists explicit machine-use roles with range/context/certainty provenance and relation indexes; schemas
  v2-v26 reload with no fabricated role rows.
  The optional source manifest retains
  target architecture, whole-image-set identity, exhaustive-module attestation, and canonically ordered module content/mapping facts; mapped function
  manifests record module identity and RVA. Durable node and CFG-edge anchors store only node/edge-local descriptors;
  their function owner is reconstructed from the deduplicated manifest when validating snapshot digests. Snapshot
  validation rejects overlapping/overflowing module ranges and
  function-to-module mismatches. Function manifests also retain typed
  ABI argument/return slots, machine-effect/register-write rules, and known memory byte order. Snapshots include persisted
  address-space-qualified absolute/TLS and activation-scoped stack-frame origins, complete local
  guard paths (conjunctions within a route, disjunctions across routes), reversible client-hypothesis provenance,
  compact machine-read and indirect-target evidence, per-read static-image content digests without raw bytes, and
  a digest-only machine-data inventory with exact and relocation-normalized identities, per-module coverage, stable
  whole-image-set identities only when exhaustive coverage is attested, and mapped relocation targets; operation-level dispatch routes; the service rebuilds
  transient query postings after reload.
- [semantic_snapshot_quota_ledger.cppm](semantic_snapshot_quota_ledger.cppm) owns the per-repository SQLite projection
  for immutable generation sizes, aggregate payload quota, and the single pending publish/erase recovery intent. It
  streams a legacy repository exactly once with O(1) per-entry memory, then serves quota and locator lookups through
  indexed SQL queries. The ledger stores metadata only; encoded snapshot payloads stay in content-addressed files.
- [semantic_snapshot_store.cppm](semantic_snapshot_store.cppm) implements the injected
  `ISemanticSnapshotStore` capability as an immutable file-backed artifact repository. It derives stable SHA-256
  locators from exact encoded bytes, enforces per-generation and aggregate payload limits, verifies content on reload,
  and exposes complete generation directories only after an atomic same-filesystem rename. A process-local mutex plus
  a native cross-process lock coordinates operations sharing one repository path across processes (`LockFileEx` on
  Windows and `flock` on Unix-like systems). Both use the same lock file, shared-reader/exclusive-writer semantics, crash release,
  a 30-second ceiling, and cancellation polling; spans identify the bounded lock backend. Publish and erase take
  exclusive locks; steady-state loads share access, while first-use migration and journal recovery upgrade
  to exclusive ownership. SQLite keeps one compact row per generation and a single byte total, so quota checks stay
  O(1) after migration. The accounted quota covers snapshot payload plus legacy-untracked bytes, not SQLite metadata
  or transient rollback-journal bytes. With 200,000 generation rows, metadata is expected to occupy tens of megabytes
  on disk, and the one-time import rollback journal can also grow with imported-row count. Each SQLite connection
  caps its page cache at 2 MiB and uses file-backed temporary storage; payload data is not loaded into RAM for quota
  decisions, and migration retains only the current directory entry. Acquisition waits are bounded to 30 seconds;
  publication polls cancellation while waiting, during
  migration, and before rename. Failed staging cleanup retains the durable journal for later recovery. The callback
  must not reenter the same store while its repository lock is held. The codec remains responsible for semantic schema
  validation; repository paths and graph-body residency are not inferred or retained.
- The build span and required lifecycle log include aggregate typed-guard route, atom, incomplete-route, masked-
  operand, exact address-adjustment, pointer-call prepass, and rebased field-view counts. These stage metrics make path widening, receiver
  rebasing, and mask projection visible without per-operation logs. Static-dispatch feedback rounds, productive rounds,
  and target-expression evaluations are also bounded aggregate telemetry fields.
- Semantic use-role extraction polls the caller cancellation callback every 256 operation, field, and relation rows.
  The `class_recovery.derive_use_observations` span reports bounded scan counts and the cancellation stage; a cancelled
  pass returns a typed error and cannot publish the partial staging model.
- Paged function-metadata reads poll cancellation after every 256 copied rows and between shorter pages. Their stage
  span reports rows and pages scanned; callbacks run only after each Global DFG page call returns, so callers may
  safely re-enter inventory without inheriting the source lock.
- Validated asynchronous callback work records retain dense function indexes plus call-site, operation, and entry-value
  IDs, then re-resolve graph-local rows at the consuming stage. This removes cross-stage pointers into graph vectors;
  `FunctionWork` now stores a detached projection of the operation, value, memory, call, CFG, guard, and ABI facts used
  by later stages. Each source body is acquired through one move-only Global DFG lease and released after projection;
  the `class_recovery.compact_graph_handoff` span reports aggregate function/operation/value counts. This removes PSM's
  ownership of full Global DFG bodies, but the projection still retains core per-function records, and Global DFG's
  compatibility input catalog and handles remain outside the service body-cache budget.
- After graph projections and memory routes are consumed, guard rendering needs only each function's sorted unique-space
  alpha slots. The builder moves those nested vectors into an index-preserving compact directory and releases the
  larger `FunctionWork` array before normalizing guards; the compaction span/log reports index parity, moved slot rows,
  retained nested-buffer capacity, and estimated outer-container capacity reclaimed. Once all field, memory-route,
  relation, and context guard strings have stable alpha names, a second span/log releases the directory and every nested
  slot buffer before query-index construction. The directory's saved function indexes preserve the old defensive
  positional check, and normalization still uses the same canonical slots.
- Once `FunctionWork` is deterministically sorted, the function-anchor preimage, content digest, and optional module
  identity have no build-only consumer after manifest creation. They are moved into the durable function manifest so
  one build no longer holds copied string payloads in both the staging row and output row; the identity span and
  lifecycle log report moved string count and character bytes. The stable anchor stays in staging only until all local
  operation/value and CFG-edge identities have been materialized, then moves into the durable manifest row; later
  provenance and context keys read that row by the frozen function index. The canonical source manifest similarly
  moves into the output model after the graph-anchor prepass; a retargeted lookup view lets the already-created work
  resolver continue using the durable manifest without keeping a second module vector and module-string payload alive.
  Its handoff span/log report row parity, vector capacity, and zero staging modules. Unmanifested work rows in
  occurrence-budget cutoff cases retain their staged anchor for conservative downstream handling.
- After graph leases are projected, the rich paged inventory is compacted to exact `{FunctionKey, graph_version}`
  revision guards. Final source-revision validation still compares every function and body revision in deterministic
  order, while unused operation/value/memory/call counts, continuation-key strings, and excess descriptor-vector
  capacity are released. The compaction span/log report source and retained row counts, vector-capacity delta,
  nonempty cursor-key count, and row parity. The final re-read inventory is released immediately after exact comparison;
  its separate span/log reports descriptor count, capacity, and zero remaining rows. The compact revision guard is
  released at the same boundary after the exact ordered comparison, with its own row/capacity span and log. The
  module-relative relocation test checks all three lifecycle boundaries.
- Global DFG query overlays stay pinned through CALLIND discovery, interprocedural input resolution, and memory-state
  queries. Once the final memory-state query completes, the builder copies only the session identity used by local
  points-to derivation and drops its environment/target/memory overlay references. This does not mutate caller-owned
  overlays. The release span/log report target and memory row counts, overlay ownership flags, and zero remaining
  build-local handles; the relocation test supplies caller-owned empty overlays and checks they remain unchanged.
- Build policy may include exact-address external lifetime-effect contracts. These contracts are content-qualified in
  current schema-v36 snapshots and can state that an external target does or does not end existing object lifetimes; memory,
  allocation, exception, and return effects remain outside this narrow capability.
- Typed guard projection recognizes bounded width-preserving COPY/CAST and constant INT_AND chains. It records the
  original compared SSA value and composed operand mask, so a packed discriminator is not reduced to an anonymous
  temporary; masks, signed address deltas, callsite-qualified field projections, and use-role rows participate in the
  versioned semantic model identity. ABI and machine-effect profile validation is persisted with the schema-v18
  function-profile contract.
- [Parent service documentation](../README.md) explains the public responsibilities and focused build.
- [Core contracts](../../../core/contracts/class_recovery.cppm) define the value-only result and caller API.
- [Global DFG source](../../global_dfg/src/README.md) documents the graph builder, query service, and snapshot codec
  consumed by this module.
- [Source CMake target](../CMakeLists.txt) compiles these modules as C++23 and links Core, Global DFG, and telemetry.
- [Service tests](../tests/README.md) define the fixtures that validate this implementation.
- [semantic_query_index_spill.cppm](semantic_query_index_spill.cppm) provides the file-backed storage policy for
  rebuildable postings and fixed-layout canonical facts. It bounds ordinary row/arena vector capacity at 64 MiB per
  model by default, caps a model's mapping at 2 GiB, and reserves at most 4 GiB across concurrent live mappings in
  one process. The field-observation row, bit mappings, affine address terms, guard text, and hypothesis IDs now share
  that mapping while retaining the same JSON snapshot shape and owning query-page contract. OS page residency is not
  a hard RSS guarantee; variable nested relation, current-memory, context, and proof payloads still remain resident.
