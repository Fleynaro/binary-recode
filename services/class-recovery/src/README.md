# Class Recovery Service Sources

The source module directory owns production implementation for ReCode::ClassRecovery. Modules import Core
contracts and query Global DFG; they do not inspect decompiler state or retain source graph pointers in the published
semantic model.

The authoritative facts are the model's machine-grounded observations and relations: stable occurrence identities;
exact or computed value-flow mappings; object, region, and points-to relationships; field reads/writes with byte or bit
ranges; scalar/vector/pointer type constraints and use roles; call, return, PHI, and callback bindings; guard and
discriminator contexts; indirect-call candidates; observed layouts; semantic-tag assignments; and explicit unresolved
frontiers. A fact keeps its certainty and compact provenance handles, so a may-dependency or computed arithmetic result
does not become an exact copy. Lookup postings and directories are rebuildable accelerators over those facts; they are
not themselves the semantic evidence or the authority for a recovered type.

## Modules

- [semantic_query_index_spill.cppm](semantic_query_index_spill.cppm) also exposes `SemanticMappedScratchArena`, a
  build-scoped monotonic PMR allocator backed by auto-deleted file mappings. It creates extents lazily, never lets one
  allocation cross extent boundaries, checks a strict aggregate mapping cap, and reports mapped/payload bytes and
  extent count. `FunctionWorkGraphProjection` uses it for its outer CFG, operation, value, memory-access, call-boundary,
  entry-read, and guard row arrays plus flattened operand and PHI-edge arenas whenever the graph-projection byte budget
  is enabled. Nested strings and vectors inside copied source records, fallback guard maps, and downstream semantic
  worklists remain heap-backed. A zero byte budget retains the heap-backed compatibility path. The arena is released
  after all graph consumers finish; it does not
  outlive the build or become part of the durable PSM. Mapped pages remain OS-managed and can still contribute to the
  process working set, while scratch files consume temporary-disk space up to the configured cap. This is a measured
  P2 implementation slice, not proof that whole-build solver/model residency is bounded: other `FunctionWork`
  vectors, graph-derived worklists, model rows, and the fully materialized snapshot callback remain resident.
  Alignment, extent, cap, PMR-container, and cleanup coverage lives in
  [the isolated spill tests](../tests/class_recovery_query_index_spill_indirect_tests.cppm), runnable with
  `build.bat class_recovery_spill --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.MappedScratchArena*`.
  `ClassRecoveryResidencyTest.MappedProjectionScratchPreservesHeapBuildSemantics` compares the mapped and uncapped
  heap paths and checks release telemetry in [class_recovery_tests.cppm](../tests/class_recovery_tests.cppm). Detached
  CFG blocks use compact `FunctionWorkBlock` rows containing only the stable block ID, loop-header bit, and spans into
  two shared arenas: function-relative instruction offsets and operation IDs. Projection construction reserves the
  exact arena totals before binding spans and rejects instruction addresses outside the owning function's address
  space. This removes four nested vector headers and their per-block allocations from each copied block; compact
  verified blocks retain only the block head (and the function entry coordinate when it differs), while unverified
  fallback blocks retain their full ordered operation membership. The CFG release-stage metric reports its retained
  capacity estimate and explicitly marks that row references were cleared but monotonic mapped backing is not
  physically released until the graph-projection scope ends. The same distinction applies to local entry-read and
  memory-access rows: after their final semantic consumer, their PMR vectors are cleared and the release spans report
  zero remaining rows, but mark `physical_release_completed=false`; the shared mapping is reclaimed only when the
  complete graph projection and its scratch arena are destroyed. These lifecycle spans report retained vector-capacity
  estimates rather than bytes already returned to the OS.
- [semantic_node_identity_collision_index.cppm](semantic_node_identity_collision_index.cppm) keeps a sorted 32-bit
  occurrence-handle directory plus one 64-bit lexical key per graph-backed node for exact duplicate durable-anchor
  validation. The key is captured while each identity string is resident; current versioned node digests use their
  first 64 digest bits, whose order matches the full lowercase-hex anchor order. Shared keys and mixed anchor formats
  fall back to exact string comparisons, preserving bytewise sort order and collision equality. Stable anchors and
  canonical node descriptors stay in the semantic model's shared identity arena; the temporary audit does not retain
  another owning map of those strings. The builder later merges sorted demand-created entry-port handles against the
  same exact anchor order. Temporary payload is 12 bytes per graph-backed node on 64-bit builds, excluding vector
  capacity slack; the 200,000-function sparse test measured 6.1 MiB for 800,000 lexical keys.
- `class_recovery_service.cppm` reserves the durable identity table's fixed rows from the exact accepted graph-handoff
  occurrence count before scanning nodes. The `class_recovery.build_durable_identity_index` span records that bound,
  selected strategy, and row/text/collision-index capacities; a memory-guard cancellation also records scanned
  functions, operations, values, and occurrence rows so a stopped scale run identifies its resident identity payload.
  This removes geometric-growth slack and reallocation overlap for the fixed row buffer. The canonical identity text
  arena and whole-build `FunctionWorkGraphProjection` corpus remain independent residency costs and are not implied to
  be bounded by this row reservation.
- [semantic_source_manifest.cppm](semantic_source_manifest.cppm) converts PE loader results into validated PSM source
  identities and bounded Global DFG machine-data snapshots. Source identities use length-framed SHA-256 material,
  exclude load bases from content identities, require an explicit exhaustive-inventory attestation, and withhold
  image-set identity for partial inventories. Machine-data materialization checks that the immutable provider's exact
  ranges and permissions match the loader result, reads in chunks no larger than 64 KiB, and retains at most 256 MiB
  by default. It remaps region and relocation-place addresses, resolves HIGHLOW/DIR64 targets from mapped bytes,
  preserves unsupported formulas as unknown, and withholds the suffix of any region after an unknown-width fixup so
  placeholder bytes cannot be mistaken for exact constants. Callers publish the returned vectors atomically through
  `IGlobalDataFlowService::replace_machine_data`; this path bounds adapter reads but the Global DFG still owns a copy
  of the retained bytes. Both builders emit bounded span attributes and structured success/failure logs.
- [class_recovery_service.cppm](class_recovery_service.cppm) implements automatic inventory scanning, stable
  provenance, conservative relation aggregation, function-scoped typed guard atoms, compact occurrence postings, and
  paged node/group/field/relation explanation queries. The published model is derived from Global DFG and machine
  metadata; no client-authored type or field proposal API is provided. `ClassRecoveryBuildPolicy::on_stage` is an
  optional best-effort callback at bounded whole-build stage transitions; it supports runtime resource attribution
  and is excluded from semantic policy identity and model contents.
  Source-module lookup uses binary search over the validated address-sorted module manifest. Digest-only machine-data
  rows are associated with modules in linear passes using compact row-index ranges, avoiding per-module scans and
  temporary per-module pointer vectors. The published data manifest stores region, relocation, and module-coverage
  facts as fixed rows beside three flat text arenas; rows and text use the default bounded fact-page cache, with
  `SemanticQueryIndexSpillOptions::page_back_program_data_manifest` providing a primary-mapping opt-out. Snapshot
  encoding and public reads still materialize the same owning values. Build-time conversion creates sorted owning
  staging vectors before compact assignment, so peak conversion overlap is not yet a hard-bounded streaming pipeline.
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
  Interprocedural call-target effects are resolved for current-memory projection only when the model has at least one
  read-field candidate (a non-write field occurrence). If no such candidate exists, the pass skips call-target queries
  because no memory-state read can consume their effects; this shortcut is disabled whenever a read candidate exists.
  Resolved current-memory call routes retain exact caller/callee base ranges and signed byte displacements; proven
  no-write calls also retain the exact caller-side CFG context before their memory-preservation shortcut. Unsupported
  address expressions remain incomplete rather than being treated as object identity. After local memory facts are
  built, invocation-route rebinding creates one compact sorted `(call occurrence, relation row)` index over bounded
  call-argument facts and uses binary-searched per-callsite ranges. This avoids rescanning the whole semantic relation
  table for every reaching-memory route. The dedicated span and structured log report indexed rows, route lookups,
  candidate rows visited, retained index payload, and the lookup strategy; the temporary index is released when the
  binding stage returns. A direct or exact guard-selected indirect call may also preserve memory when its installed
  body is a complete write-free leaf. Indirect target guards are parsed as full function keys and checked against the
  CALLIND candidate set; the temporary occurrence-to-target-row directory uses two 32-bit indexes per row, is sorted
  only when needed, and supports logarithmic fact lookup without materializing all spilled candidate rows. Target
  residuals and unselected candidates remain independent alternatives.
  `ClassRecoveryBuildPolicy::external_memory_no_write_contracts` supplies versioned, exact-address provider facts for
  absent direct callees. The build composes them into its private Global DFG query environment, stores them in the
  immutable model identity and schema-v52 snapshot, and `create_memory_region_overlay` exports them to later queries.
  The claim affects only memory writes: installed bodies override it, and register, return, exception, lifetime,
  indirect-call, and residual-target effects remain independent and conservative.
  The query overlay exports exact owner-bound stack-frame field coordinates only when the access, owner function, and
  static frame epoch are exact; this includes recursive functions, with the 65,536-row cap applying to these
  bindings. An incomplete semantic group may still contribute such a coordinate when the incompleteness concerns
  value/call effects rather than address or owner identity. Global DFG permits the coordinate in a root query for its
  owner, keeps residual CALLIND paths Unknown, and preserves known candidate routes. Cross-frame and nested-call
  queries require exact owner discharge at every supported call hop; a recursive static coordinate never identifies
  a deeper activation. Escaped lifetimes and dynamic alignment remain unresolved without activation-qualified state.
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
  coordinates never imply value or object identity. A callee-local affine scalar index is substituted only through
  one exact full-width `call_argument` relation for the same callsite, invocation context, and guard. A missing,
  ambiguous, weak, or differently guarded mapping withholds that caller field view and records a frontier instead of
  leaking a function-local occurrence into the caller's coordinate equation. The sorted scratch index stores 16-byte
  relation handles, is capped at 4,000,000 rows (64 MiB of row payload at the cap, excluding vector allocator slack),
  and is released after the projection worklist finishes; its span and structured log report candidates, substitutions,
  unresolved routes, capacity, and release. Opaque, cyclic-address, and ambiguous receiver routes remain
  unprojected and visible as local evidence. Projection work and row counts are bounded and reported through aggregate
  span attributes and explicit frontiers. The temporary exact-copy and address-expression predecessor indexes use
  sorted `(destination occurrence, relation row)` ranges; the original relation ordinal keeps each incoming bucket's
  order stable, and both compact indexes are released after the last receiver walk. Formal pointer widths are indexed
  by sorted `(formal occurrence, evidence ordinal, bit width)` rows; the earliest evidence ordinal remains
  authoritative, matching the former first-inserted map value even if later widths conflict. Once this lookup owns
  the needed widths and final type-constraint production/solver reads have completed, finalized canonical
  type-evidence rows spill to the configured bounded backing before whole-model query-index construction. This
  keeps the table resident while field projection and type constraints need indexed access, then releases its payload
  for final indexing. The authoritative rows remain queryable for query-index construction and clients; the lifecycle
  span/log reports released resident bytes and backing. Relation facts are canonicalized separately after field
  projection and type-constraint producers have completed. Eligible field and call-binding groups
  also use sorted formal/item row ranges; the seed-only eligible-field index is released after initial scheduling, and
  the call-binding index remains through transitive worklist expansion.
  Rule set v43 also canonicalizes a computed scalar array index only when one source value, coefficient, and
  nonnegative constant are representable at every P-code width without unsigned wrap. A widened `index + 1` becomes
  the caller's exact scalar actual plus one array stride; same-width wrapping arithmetic, mixed sources, and
  unsupported casts retain their computed local value or an explicit projection frontier.
  Rule set v44 carries this affine equation through another direct-call field-projection hop. Equal-width COPY/CAST
  wrappers can be reduced to their source, and a relay expression such as `zext(index) + 1` composes into the
  caller's scalar formal, checked byte stride, and field displacement. Missing bindings or signed overflow remain
  explicit frontiers; aggregate span/log counters report expansions and overflow cases.
  Rule set v45 lets scalar guard normalization recognize an existing exact-value group after exact call substitutions
  reach a local value. Rule set v46 additionally normalizes only same-width `INT_ADD`/`INT_SUB` chains with one
  constant operand when comparing an equality/inequality guard against an ordinary bit-vector constant. The bounded
  chain is interpreted modulo its exact P-code width; each computed operation and source occurrence is retained as
  MAY-relation provenance, and arithmetic results never join an exact-value group. Rule set v47 adds a sufficient
  no-wrap subset for unsigned ordered guards: `x + d <[=] c` rebases to `x <[=] c - d`, while `x - d >[=] c`
  rebases to `x >[=] c + d`, only when the adjusted bound is representable. Rule set v48 also proves caller-to-callee
  implication for unsigned intervals over the same normalized value and width when both predicates have the same
  explicit must or may strength. It supports cross-operator cases such as `x <= 4` implying `x < 6` and `x > 6`
  implying `x >= 6`, without upgrading MAY evidence. Empty intervals, mismatched or uncertain predicates, masks, signed ordering,
  width-changing conversions, mapped-address constants, ambiguous inputs, cycles, and over-budget chains remain
  unsupported. Snapshot compatibility retains prior rule semantics; new models and reports identify the v48 guard
  implication behavior.
  `find_node_views` uses the same separation when reconstructing a caller-to-callee invocation route: when the route
  reaches an already indexed caller object root, incoming `address_expression` and `computed_dependency` relations
  tagged as address calculations explain how the pointer was formed, but are not competing pointer aliases. The route
  can therefore remain complete through the exact local COPY and call-argument binding while preserving the call's
  MAY certainty. This stop is allowed only when every local value dependency at that occurrence is an address
  calculation and the occurrence is a proven indexed object root; other ambiguous or cyclic inputs remain unresolved.
- The build handoff keeps each CFG block's first instruction address, function-entry membership when distinct, and
  loop-header flag. It verifies canonical operation IDs, parent-block ownership, per-block order, and call-boundary
  coordinates before reducing each nonempty block's operation list to its final operation, which is needed to explain
  CFG frontiers. Lifetime transfer then reads the canonical operation vector and compact call-boundary bits; graphs
  that fail verification keep their complete block-operation membership as a compatibility fallback. Other
  instruction addresses are not used after handoff. Per-block predecessor/successor edge-ID vectors are also omitted:
  canonical `cfg_edges` rebuilds both lifetime-pass adjacency directions. Handoff span/log telemetry reports the exact
  omitted address, operation, and adjacency rows and their row-payload estimates; the remaining block projection is
  released after the final lifetime consumer.
- Temporary access-to-field associations occupy one append-only flat directory, with a base/count slice in each
  `FunctionWork`. Each function's slice is sorted independently so repeated local access IDs cannot cross function
  boundaries. The shared rows remain live through packed LOAD/STORE projection and contextual discriminator analysis,
  then the entire directory is swapped out before current-memory analysis. Compact/release spans report total and
  populated function counts, rows, shared-vector capacity, descriptor bytes, per-function vector-header bytes avoided,
  duplicate IDs, and a zero-row remainder. Durable field occurrences and group postings carry later work.
 - The reverse callee-to-caller adjacency and propagation-only `may write`/open-effect flags end immediately after
   transitive may-write propagation. The per-function interprocedural-writer result used by LOAD resolution remains
   intact, while `class_recovery.release_consumed_memory_writer_adjacency` releases the consumed edge vectors, temporary
   summary bit-vectors, and drained work deque before field-source alternatives accumulate. Its span/log record function
   and edge counts, the last consumer, a scoped vector/bit capacity estimate, and zero remaining slots; deque blocks and
   allocator metadata are excluded.
- Local STORE address summaries use three deterministic flat directories: one function row, contiguous address-space
  rows, and a shared sorted byte-range array. Sorting borrows immutable memory-access rows and retains scratch only for
  the largest function processed so far. A range slice is materialized only when every scoped STORE in that address
  space has one exact symbolic base and known byte coordinates; unknown addresses and multiple bases stay conservative
  and do not leave unusable range capacity behind. After the field LOAD candidate scan, the directories are released;
  later stages consume the already-materialized memory-state model rows. The per-function interprocedural-writer count
  is captured before its final bit-vector is released. `class_recovery.release_consumed_store_address_summaries`
  reports exact flat-vector capacity by directory, the one-function sort-scratch high-water mark, store/base/range
  counts, the last consumer, and zero remaining slots. The estimate excludes allocator metadata and the shared
  address-space pool.
- The sparse per-function map that rebases ABI-preserved stack-pointer call effects remains available to address
  resolution, invocation binding, and pointer-adjustment candidate discovery. Immediately after the latter's final
  lookup, `class_recovery.release_consumed_preserved_call_effect_inputs` resets only allocated map owners and reports
  row/owner counts, inline-container bytes avoided, a bounded map/bucket/value-payload estimate, the last-consumer
  boundary, and zero remaining rows/owners. The copied exact bit relations and their original MUST/MAY certainty are
  model facts and remain available to all later stages.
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
- Whole-program handoff in [class_recovery_service.cppm](class_recovery_service.cppm) projects each leased public
  `GlobalDfgLocalGraph` into a private `FunctionWorkGraphProjection`. The projection retains the identity, source-body
  manifest, blocks, CFG edges, operations, values, memory accesses, calls, entry reads, guards, and status bits used by
  Class Recovery; it omits per-graph query indexes, dominance maps, input summaries, and profile optionals. ABI and
  effect profiles travel through the bounded build-local interner instead. On the sparse 200,000-function stress
  fixture, the tracked per-function graph-header estimate fell from 1,544 to 464 bytes, and the pre-intern projection
  estimate fell from 1,171,466,253 to 955,466,253 bytes. These are fixture-specific payload estimates; the sampled
  semantic-build peak remains about 5.09 GB, and the fixture's two operations per function do not establish the
  representative-density or whole-build residency gates. Detached operation rows use compact spans into graph-owned
  flat arenas for ordered SSA inputs and any retained nonredundant P-code input storage, eliminating per-operation
  heap-owning input vectors while preserving their exact order and descriptors. Projection construction reserves both
  arenas before binding spans, and the projection is noncopyable/nonmovable. Handoff telemetry and the 10,000-function
  density fixture report flattened operand counts, removed per-operation allocations, fixed row bytes reduced, and
  retained arena capacities; this reduces allocator fragmentation but does not alone close the 200,000-function dense
  residency gate. Since Global DFG keeps only instructions in the function entry address space, each detached operation
  stores its 64-bit instruction offset and reconstructs the full address from the owning function key. The handoff
  rejects a graph that violates this invariant, and operation identity/fingerprint generation uses the reconstructed
  address. Nonredundant P-code input/output descriptors live in graph-owned arenas, and memory-space names share
  the same build-local interner; each operation stores three 32-bit descriptor handles. Whether those descriptors
  were safely elided because SSA already represents the exact storage is now an inline bit in the compact operation
  row; the former retained byte-per-operation side vector is gone. Graph handoff reuses one temporary byte vector to
  compute each function's flags, then releases its capacity before identity indexing. This keeps the handoff scratch
  bounded by the largest individual function rather than the entire corpus. In the 10,000-function
  density sample this changes a 288-byte source operation row to a 96-byte projected row: 96,000,000 fixed row
  bytes across 500,000 operations, including 16,000,000 bytes from repeated address-space objects embedded in those
  rows. The sample's COPY outputs are exactly represented by SSA rows, so they add no
  sparse output-descriptor payload. These row figures do not establish a whole-build RSS reduction. Detached SSA values
  use compact `FunctionWorkValue` rows: ordered source IDs and PHI-edge IDs borrow from two graph-owned contiguous
  arenas, while reverse `uses` are omitted because Class Recovery derives consumers from operation inputs. Storage
  ranges use a non-owning fixed-width view whose address-space descriptor is interned once in a build-local pool; the
  pool outlives every projection and is released after graph-backed analysis finishes. Handoff telemetry reports
  value-range counts, fixed descriptor bytes saved, interned-space count, and estimated pool payload, while the release
  span records the pool's zero remainder. The same pool now backs value ranges, Low P-code memory spaces, and compact
  local-entry reads. The graph-projection estimate charges one address-space descriptor per source range as a
  conservative bound, although runtime storage shares repeated names. The 10,000-function density
  fixture checks the exact storage-size savings equation, repeated-name interning, and pool release. In the same
  density sample, value rows are 104 bytes versus 288-byte source rows, reducing fixed row payload by 97,520,000 bytes
  across 530,000 values; nullable adjacency headers are one pointer for empty rows, with nonempty span descriptors
  stored in sparse graph-owned directories. Provider sequence/operand annotations remain in the canonical Global DFG;
  the class-recovery projection retains the ordinal and storage metadata used by analysis and stable identity only.
  A separate PHI regression checks that nonempty input and incoming-edge spans survive projection. These are row-payload figures,
  not a claim about whole-build RSS: arena payloads, allocator effects, and all other stages still contribute.
  Successful and cancelled graph-handoff spans and structured logs report the tracked projection estimate by eight
  families (graph manifest, CFG, operations, values, memory accesses, calls/local inputs, profiles/guards, and copied
  strings). Cancellation totals cover completed graph projections only. The focused cancellation regression checks
  that every family attribute is present and that the partial family totals reconcile exactly to the reported total;
  these estimates still exclude allocator overhead and later semantic-model residency.
  Call-effect values borrow their call-site identity from the matching detached call-boundary row, resolved with the
  source graph's existing call-site index; handoff does not build a duplicate identity map. Only malformed or
  unmatched value identities keep fallback strings. The projection estimate follows that same rule, and the handoff
  span/log report matched references, fallback references, and fixed string-object plus lower-bound character bytes
  avoided. These byte counters exclude allocator metadata and are not an RSS measurement.
  `GlobalDfgLocalInputRead` retains its operation and operand ordinal in the canonical Global DFG, while the detached
  semantic projection keeps only the compact storage slice used for ABI-formal discovery. The row uses a checked
  32-bit index into the build-local address-space interner and changes from 64 to 16 bytes in the density fixture,
  saving 24,000,000 fixed bytes across 500,000 local reads; a call-only relay integration test checks that implicit
  ABI-formal discovery still works. The row-size saving does not include source graph residency or allocator effects.
  Detached memory-access rows replace each owning `may_reach_accesses` vector with a span into a graph-owned
  predecessor-ID arena, and intern both the optional access-space identity and normalized base range. The direct
  predecessor order and exact range semantics remain intact. The routine repeated-LOAD fixture checks the source
  chain, captured handoff counters, row-size equation, and arena capacity; it measured 200-byte public rows versus
  128-byte compact rows (72,000 fewer fixed row bytes across 1,000 accesses), plus a 7,200-byte arena for 900
  predecessor IDs. Compared with the earlier 192-byte detached row, interning the two repeated owning descriptors
  removes another 64,000 fixed bytes in this fixture. The build-local pool shares address-space names across values,
  P-code, local-entry reads, and accesses. Global DFG still owns its original access rows during handoff, so these
  row-payload measurements are not a whole-build RSS claim.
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
  For interprocedural type-use projection, the module also composes a reaching STORE's source-to-physical mapping with
  the destination LOAD's logical-to-physical mapping. This permits byte-reversed physical segments to reduce to one
  exact logical source-to-destination interval when both endian transforms cancel; genuinely piecewise mappings remain
  piecewise and are not promoted to scalar type identity.
  The projection stage also maps a source sign bit back to its physical bit only when an actual downstream payload use
  intersects the replicated sign range. The field keeps the original one-bit extent while the canonical DFG relation
  remains conservative one-to-many sign support; an aggregate span/log counter reports these projections.
- [semantic_type_constraints.cppm](semantic_type_constraints.cppm) propagates scalar, floating-point, pointer,
  code-pointer, vector, and aggregate machine-use interpretations across full-width exact transfers, PHI alternatives,
  matched call arguments/returns, explicit callback bindings, and explicit `SameType` constraints. Produced lower alternatives flow with the directed
  value transfer; upper consumer requirements flow backward. Facts retain invocation context and weakest transfer
  certainty; computed dependencies and partial bit lanes never establish identity. Legacy snapshots retain their
  pre-directional symmetric behavior, while new snapshots serialize the bound polarity explicitly. The bounded walk
  reports direction-specific counts, context mismatches, and depth frontiers through aggregate OpenTelemetry telemetry.
  Its bounded shared-field-slot pass connects exact full-width or canonically mapped packed observations on one
  caller-owned owner view. Exact affine array-element observations also connect when owner, base offset, value width,
  packed-bit map, and the canonical sorted byte-stride shape match. Dynamic index occurrences remain separate runtime
  instances and are retained in relation provenance; matching stride shape is not SameObject or ExactBits evidence.
  Unguarded observations may connect across functions; guarded local observations connect within one function when
  their complete typed context matches. A projected helper field may connect to a caller-local observation only when
  projection provenance ties the caller view to its actual and an exact full-width receiver call-argument relation
  binds that actual to the source owner. The actual can be a COPY alias rather than a literal caller-group root.
  For every guarded row in a projection ancestry, the solver rebases exact field operands through each call hop and
  checks that every complete caller guard route implies a source route. Scalar guard operands also cross a call hop
  only through one exact full-range `call_argument` relation for that callsite and formal. The call-binding index is
  ordered by call/formal so scalar lookup examines only that boundary's rows; if the field projection and argument
  relation carry different context IDs, they are joined only when their complete structured guard routes match in the
  same function. Display text and subject hints do not define guard equality. A zero side-table width is treated as
  unavailable only when the call relation itself supplies matching complete source and destination bit ranges; any
  known conflicting width, non-unique actual, incomplete route, or computed relay value is rejected. After call
  rebasing, a full-width `COPY` or same-width `CAST` alias may match through its existing exact-value group only when
  its known width matches the guard operand. This does not admit computed dependencies or partial-width
  transformations. This lets a
  call-only relay forward a symbolic scalar ABI formal without claiming that a caller value changed after its guard is
  still guarded. Matching discriminator and selector guards can therefore constrain a field slot across multiple
  functions, while an unguarded, changed-actual, or mismatched caller route cannot erase the source guard and keeps a
  partial frontier. Symbolic `implicit_entry_port` occurrences are accepted as semantic values in guard and affine
  normalization and exact projection validation, so a relay can carry ABI inputs without fabricating local Global DFG
  value nodes. Context identities remain function-local; composition compares canonical predicate structure,
  owner-relative byte/bit coordinates, and stable constants instead. Field evidence and every scalar/receiver call
  boundary remain available as compact occurrence provenance. Same-direction
  pairs produce `compatible_type` MAY constraints; STORE-to-LOAD pairs produce directed `type_assignability` MAY
  constraints. Distinct guard routes and packed lanes remain separate. The lower/upper value-use worklist keys states
  without certainty and retains the strongest known route for each otherwise identical interpretation, bound, capability,
  and context. This prevents MAY edges around recursive SCCs from adding redundant weaker copies of an existing MUST
  fact while still reprocessing a state when a stronger route arrives. Aggregate telemetry includes processed states,
  candidate and deduplicated transitions, stale queued states, and depth frontiers. The shared-slot pass now admits
  affine element observations under a separate 1,000,000-term scan cap. It groups by owner-relative base, width, and
  sorted strides while retaining every source index as support; an exact-value or object-identity edge is never inferred
  from array shape. Guarded affine field operands compose only when their canonical indexed selection matches exactly
  after rebasing through every call hop; distinct dynamic index occurrences never match merely because their strides
  agree. Ambiguous, incomplete, overflowing, or otherwise unsupported affine paths remain outside slot-guard
  composition and keep an explicit frontier when they could affect a candidate.
  Constants, incomplete guards, field candidates with unknown value widths, and packed observations whose complete
  mapping is invalid or unsupported remain excluded. A missing side-table width for a scalar ABI binding is usable
  only when its retained exact call relation spans the complete equal-width source and destination ranges.
  A guarded slot relation is accepted only when every DNF route compares a value observed in a field owned by that same
  view and function; unrelated local conditions cannot make a field-type constraint appear discriminant-specific.
  These constraints never create exact-bit or nominal-type identity. At most 2,000,000 field rows and 2,000,000
  bit-mapping rows are inspected,
  1,000,000 fixed-size candidates (56,000,000 row-payload bytes) are retained, and 100,000 relations are emitted per
  build. The candidate width is 56 bytes at that one-million-row cap; affine shape indexing retains at
  most 1,000,000 64-bit strides (8 MiB payload). Caller work budgets further cap each scan; a frontier marks truncated
  analysis. These payload figures exclude
  vector and allocator overhead. The guarded call-projection lookup independently scans at most 2,000,000 relation
  rows and retains at most 1,000,000 fixed 20-byte exact argument rows plus a 4 MiB 32-bit formal-order handle index.
  The shared guard-formula budget also charges context-alias comparisons and scalar-binding candidate rows, and caps
  canonicalization at 1,000,000 64-bit work tokens. Map/vector and allocator overhead is additional and is not an RSS
  bound. Span/log counters report scalar-binding lookup rows, equivalent-context matches, successful hops, missing or
  ambiguous mappings, and compact provenance handles. Aggregate span attributes break unsupported-candidate counts down by affine shape, missing metadata,
  value shape, packed-bit shape, and projection-chain validation. Exhausting either cap marks the model incomplete
  instead of proving a relation from a partial index.
  The call-projection binding scan runs only if at least one field row is call-projected; local-only models do not pay
  for or truncate on an irrelevant full-relation scan. The lower/upper propagation phase independently caps scanned
  relation rows at 2,000,000 for direct bounded-pass callers; whole-model builds size relation scanning and eligible
  transfer adjacency to the current inventory, with 25,000,000-row hard caps. Each eligible relation contributes at
  most two CSR adjacency handles; inventory-derived visits for direct-seed redundancy checks and actual propagation
  are each bounded to twice the scanned-row allowance. Whole-model seed indexing scales to the current type-evidence
  inventory under a 15,000,000-row hard cap. A compact CSR index keeps direct evidence outside the propagation map;
  a state enters the worklist only when at least one eligible destination lacks equal-or-stronger direct support.
  Canonical direct facts remain queryable even when their worklist seed is pruned. Seed pruning and propagation share
  one transition-rule helper, and the worklist checks direct destination coverage again before adding derived evidence.
  Whole-model builds scale distinct certainty-independent states by the larger of eight per function or 64 per field
  observation, with a two-million-state hard ceiling. Inventory-derived limits are computed by
  `semantic_type_transfer_work_budget_for_inventory` and unit-tested against the measured 10k density projection and
  its 200k linear estimate. At the hard caps the relation-ID staging and two-endpoint CSR arrays use up to about
  300 MB of 32-bit handle payload, while direct-seed handles use at most 60 MB plus occurrence offsets; hash-table,
  vector, model, and allocator costs remain outside those fixed-payload estimates. Each exhausted cap records the
  first omitted occurrence and a distinct incomplete frontier while keeping the already-derived prefix.
- [semantic_regular_type_graph.cppm](semantic_regular_type_graph.cppm) projects the model's candidate object views,
  field observations, and points-to inclusion facts into a finite contextual graph. It uses rebuildable owner-group
  field postings to expand only relevant rows, interns repeated object-view/context states, marks recursive strongly
  connected components iteratively, and reports explicit node/edge/type-use budget frontiers. Pointee-shape constraints
  induced by pointer field assignability remain a separate directed relation. A bounded monotone closure matches
  corresponding nested pointer fields only when byte offsets, access widths, logical lanes, and complete value-to-memory
  bit maps agree; it carries the root relation and every parent/field/points-to/capability support into explicit
  constraint dependencies. Dependency source/destination fields and pointee facts follow the normalized variance
  direction together, so contravariant write requirements retain provenance for the reversed field pair. Canonical
  query-local type variables close recursive equations instead of expanding an
  infinite tree. Separate iterative SCC passes label structural layout cycles, variance-constraint cycles, and recursive
  field-decomposition equations. Per-query closure work is capped at four times the selected type-constraint budget,
  packed-map inspection is capped at 1,048,576 rows (16 MiB of mapping payload), and dependencies cannot outnumber the
  work cap. Exhaustion returns a partial graph with a named frontier; affine field coordinates remain unresolved for
  this structural decomposition. Aggregate span attributes and structured logs report closure work, retained map rows,
  dependencies, and all three SCC counts. The SCC labels and finite closure expose regular recursive constraints but
  do not claim to solve the full scalar/polymorphic type lattice to a semantic fixed point. The query span and
  structured summary log report separate read-covariant and write-contravariant totals, making the direction mix
  visible without scanning query-local graph rows. Graph edges retain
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
  relocation, byte, and coverage counts. The published three fact families use compact pageable rows and flat text
  arenas; canonical snapshot values and model identity remain storage-policy independent.
 - [semantic_snapshot_codec.cppm](semantic_snapshot_codec.cppm) writes deterministic schema-v58 value-only model
   generations and reads schemas v2-v58 independently of source graph residency. Schema v49 merges exact-value/domain
  memberships into stable node identity rows and rebuilds a compact reverse occurrence map during bounded streaming
  decode; schema v50 adds the shared-field-slot compatibility rule without changing row layout. Schema v51 persists
  the distinct `type_assignability` relation kind for write-to-read constraints. Schema v52 persists the bounded
   graph-projection policy field and its build-policy digest. Schema v57 stores each value occurrence's machine width
   and a watermark separating machine-derived type evidence from replaceable SameType-overlay transfers; the width uses
   prior node-row padding, keeping the fixed row at 64 bytes. Older schemas decode widths as unknown and cannot support
   width-validated type transfer through a client overlay. Rule set v51 adds SameType type-use closure without
   synthesizing exact-value or object identity. Rule set v52 transports field-slot type constraints across explicit
   SameType owner roots only for matching offsets, widths, packed maps, affine strides, and guard partitions; it keeps
   object groups separate and records ambiguous roots as an incomplete frontier. Rule set v33 also matches packed
  fields by exact logical-to-physical coordinate maps, keeping neighboring lanes in one access separate. Rule set v35
  also derives MAY compatible-type constraints between repeated unguarded reads or writes of the same owner-relative
  slot within one function; these relations retain operation provenance and never assert value or nominal-type
  identity. The rule-v35 change alters derived facts without changing the schema-v52 snapshot layout. It caps
  mapping inspection at 2,000,000 rows and exposes packed-candidate counts in aggregate telemetry. Rule set v33 sends
  stored lower alternatives to loads and loaded upper requirements back to stores. Rule set v30 adds
  complete, function-local typed-guard propagation for that rule; it never carries the result to a sibling route.
  Older schemas keep
  their separate occurrence arrays and are joined to node identities by handle. Relation
  derivation bundles preserve
  producer provenance separately from explicit logical premise occurrences. Independent bundles are OR alternatives;
  `all_of` applies only to the premise array, never to the provenance array. Schema v46 bundles migrate as unclassified,
  and schema v47 premise claims migrate as unknown because they reused provenance handles as premises. Encode/decode operations accept an
  optional cancellation probe, check it at table and parser intervals of 256 rows/events, and abort JSON or CBOR
  output at 64 KiB boundaries while enforcing the existing 256 MiB limit. Compatibility APIs write into a returned
  bounded string; build-to-publish writes compact CBOR through a fixed 64 KiB buffer into a store-owned file sink.
  Node-anchor uniqueness validation sorts fixed-width digest keys and reacquires canonical identity material only
  when digests match; a dedicated span records its row count and duration without retaining a map node and two strings
  per occurrence.
  Exact-value-group and semantic-domain validation reads paged header rows through checked `read()` results; their
  member and rule arenas are traversed through `SemanticRowRangeView`, preserving the portable snapshot tables.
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
  split tables, and largest row/batch estimates. The decoder transfers its single mutable model owner directly to the
  service, which rebuilds derived postings and applies configured spilling in place before returning an immutable
  model; this avoids a whole-model clone at reload. The service decode span records the transfer strategy and owner
  count. The extra syntax scan and repeated per-batch header conversion trade CPU for a bounded JSON staging set; the
  returned whole-program model and caller's encoded byte string stay resident.
  The diagnostic `encode_snapshot` path remains deterministic JSON. The separate `encode_compact_snapshot` path emits
  a versioned CBOR table container with checksummed row-array ranges; its bytes round-trip through the same decoder
  and can be atomically published by `FileSemanticSnapshotStore`. Row records remain schema-shaped maps, but their
  repeated keys use deterministic short tokens with one bounded generation-local dictionary.
  `IClassRecoveryService::build_and_publish_snapshot` composes model construction, compact streaming, and atomic store
  publication, returning only the stable model/locator and bounded generation counts. A store-owned scratch artifact
  is bounded by the per-generation cap (at most 256 MiB) and is excluded from the committed-payload quota while being
  written; one repository writer lock serializes this period. The model is released as soon as the codec callback
  finishes, before the store hashes the scratch file and commits it. Hashing rereads that file in 64 KiB chunks, and
  collision verification reads existing/new files in bounded chunks. This removes the full encoded string from the
  build-to-publish working set but adds disk I/O and holds the writer lock through encoding; throughput and peak RSS
  have not yet been measured at the 200,000-function baseline. Rows are not column vectors, mapped-page residency is
  not hard-capped, and nested durable payloads are not spilled, so P10 remains open. Schema v45 persists multiple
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
  when the coordinate systems differ; schema v51 persists the directed field-slot assignability relation introduced by rule-set v32; rule-set v33 extends candidate
  matching to validated packed coordinates without changing the row layout. Schema v31 persists pointer read/write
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
  guard paths (conjunctions within a route, disjunctions across routes), machine-derived relation provenance,
  compact machine-read and indirect-target evidence, per-read static-image content digests without raw bytes, and
  a digest-only machine-data inventory with exact and relocation-normalized identities, per-module coverage, stable
  whole-image-set identities only when exhaustive coverage is attested, and mapped relocation targets; operation-level dispatch routes; the service rebuilds
  transient query postings after reload.
- [semantic_snapshot_quota_ledger.cppm](semantic_snapshot_quota_ledger.cppm) owns the per-repository SQLite projection
  for immutable generation sizes, aggregate payload quota, and the single pending publish/erase recovery intent. It
  streams a legacy repository exactly once with O(1) per-entry memory, then serves quota and locator lookups through
  indexed SQL queries, including bounded locator keyset pages used by background PSM-orphan reconciliation. The ledger stores metadata only; encoded snapshot payloads stay in content-addressed files.
- [semantic_snapshot_store.cppm](semantic_snapshot_store.cppm) implements the injected
  `ISemanticSnapshotStore` capability as an immutable file-backed artifact repository. It derives stable SHA-256
  locators from exact encoded bytes, enforces per-generation and aggregate payload limits, verifies content on reload,
  and exposes complete generation directories only after an atomic same-filesystem rename. A process-local mutex plus
  a native cross-process lock coordinates operations sharing one repository path across processes (`LockFileEx` on
  Windows and `flock` on Unix-like systems). Both use the same lock file, shared-reader/exclusive-writer semantics, crash release,
  a 30-second ceiling, and cancellation polling; spans identify the bounded lock backend. Publish and erase take
  exclusive locks; steady-state loads share access, while first-use migration and journal recovery upgrade
  to exclusive ownership. The store exposes a lock-protected bounded locator page for runtime mark-and-sweep; catalog ownership is revalidated before a candidate is erased. SQLite keeps one compact row per generation and a single byte total, so quota checks stay
  O(1) after migration. The accounted quota covers snapshot payload plus legacy-untracked bytes, not SQLite metadata
  or transient rollback-journal bytes. With 200,000 generation rows, metadata is expected to occupy tens of megabytes
  on disk, and the one-time import rollback journal can also grow with imported-row count. Each SQLite connection
  caps its page cache at 2 MiB and uses file-backed temporary storage; payload data is not loaded into RAM for quota
  decisions, and migration retains only the current directory entry. Acquisition waits are bounded to 30 seconds;
  publication polls cancellation while waiting, during
  migration, and before rename. Failed staging cleanup retains the durable journal for later recovery. The callback
  must not reenter the same store while its repository lock is held. Test-enabled builds expose a nested
  `TestFaultPoint` overload for deterministic ENOSPC coverage at scratch flush/close, staging creation, streamed-file
  promotion, and final generation rename, plus an after-rename callback for child-process crash recovery tests;
  production builds omit these test seams. The codec remains responsible for
  semantic schema validation; repository paths and graph-body residency are not inferred or retained.
- The build span and required lifecycle log include aggregate typed-guard route, atom, incomplete-route, masked-
  operand, exact address-adjustment, pointer-call prepass, and rebased field-view counts. These stage metrics make path widening, receiver
  rebasing, and mask projection visible without per-operation logs. Static-dispatch feedback rounds, productive rounds,
  and target-expression evaluations are also bounded aggregate telemetry fields.
- Semantic use-role extraction polls the caller cancellation callback every 256 operation, field, and relation rows.
  The `class_recovery.derive_use_observations` span reports bounded scan counts and the cancellation stage; a cancelled
  pass returns a typed error and cannot publish the partial staging model.
- The main build and cancellation-aware helper stages share a counted cancellation probe. Optional virtual-table
  metadata discovery checks cancellation at each target, slot-read, and address-point boundary and returns the typed
  `cancelled_during_virtual_table_metadata_probe` stage error; it never treats cancellation as a normal loop exit.
  The child span records polls before scanning and at cancellation, and the build span carries the aggregate count.
- Paged function-metadata reads poll cancellation after every 256 copied rows and between shorter pages. Their stage
  span reports rows and pages scanned; callbacks run only after each Global DFG page call returns, so callers may
  safely re-enter inventory without inheriting the source lock.
- Validated asynchronous callback work records retain dense function indexes plus call-site, operation, and entry-value
  IDs, then re-resolve graph-local rows at the consuming stage. This removes cross-stage pointers into graph vectors;
  `FunctionWork` now stores a detached projection of the operation, value, memory, call, CFG, guard, and ABI facts used
  by later stages. Each source body is acquired through one move-only Global DFG lease and released after projection;
  those handoff leases now also release the Global DFG directory's LRU reference, avoiding up to its configured
  resident-body budget of duplicate service-owned graph payload during this copy stage. External leases remain valid,
  and later resolver queries may repopulate the cache, so this reduces handoff overlap but does not close the P2
  whole-build memory gate. The admission estimate now also includes the capacity of typed guard-alternative and atom
  vectors retained through copied shared guard owners; compact guards are charged once per nonempty block and the
  per-operation fallback is conservatively charged once per map row. This closes an estimate blind spot, not the
  allocator/RSS accounting gap or the corpus-proportional `FunctionWork` residency issue.
  Each detached graph is owned by exactly one `FunctionWork`, so its owner is now a `unique_ptr` instead of a
  `shared_ptr`; no pass copies the owner. On 64-bit builds this saves one pointer word (8 bytes) in every work row,
  or 1.6 MB across 200,000 functions, and removes the per-graph shared-ownership control block. The compile-time
  ownership invariant and residency span/test report the unique ownership and pointer-slot size. This is a bounded
  per-function reduction, not a closure of the P2 whole-build gate.
  The `class_recovery.compact_graph_handoff` span reports aggregate function/operation/value counts. Detached SSA
  values preserve forward inputs and PHI associations but omit Global DFG's reverse `uses` accelerator: Class
  Recovery derives dependency roles from forward operation/value inputs and does not query those reverse lists. The
  vector member remains in each value object, but its nested allocation and rows are omitted. The handoff reports
  skipped source rows/capacity and the release span verifies zero retained use rows. This removes
  PSM's ownership of full Global DFG bodies, but the projection still retains core per-function records, and Global DFG's
  compatibility input catalog and handles remain outside the service body-cache budget.
  For operations, exact P-code operand storage already represented by the same SSA input/output rows is omitted from the
  detached copy. A per-operation equivalence flag drives identity and packed-operand reads; unmatched mappings retain
  the original descriptors. The handoff records omitted operand rows and avoided input-vector capacity. Global DFG
  currently assigns one immutable guard summary to every operation in the same basic block; the detached projection
  verifies dense operation IDs, exact block membership, and equality of the expression, precision, completeness flags,
  and typed-alternative pointer before storing that guard once per nonempty block. Class Recovery resolves an
  operation's guard through its canonical parent-block coordinate. Malformed or nonuniform rows retain the exact
  per-operation map fallback. Aggregate handoff spans and structured logs report source, retained, and omitted guard
  rows plus compacted/fallback function counts.
- Cross-function work resolution uses `FunctionWorkLookupIndex`, a sorted vector of ordinals into the already-owned,
  deterministically ordered `FunctionWork` rows. It compares borrowed `(address space, entry, entity)` identity views,
  validates graph revisions for exact function keys, and treats duplicate function identities or multiply-owned direct
  entry addresses as unresolved. Lookup is O(log N) after O(N log N) directory construction. On x64, 200,000 ordinals
  require about 1.6 MiB of vector payload (plus capacity/allocator overhead); this directory is only a lookup
  accelerator and does not compact or bound the much larger `FunctionWork` projections. Aggregate OTel attributes and
  a structured log report indexed rows, queries, binary comparisons, and strategy. The 10,000-function relay test
  checks that comparison count stays within 32 per lookup; representative 200,000-function RSS and end-to-end timings
  remain unmeasured.
- The rarely populated pre-call map for ABI-preserved stack-pointer effects is held behind a nullable owner in each
  `FunctionWork` row. Only functions with an actual preserved-effect candidate allocate the hash map; the ordinary
  empty case stores one pointer instead of an inline hash-map object. Its final-consumer span/log report sparse owner
  count, empty function count, and the implementation-specific inline container bytes avoided, then release populated
  maps before memory-state expansion. The 10,000-function relay checks empty rows stay unallocated, while the hidden-sret
  fixture checks a real RSP relation still resolves. This is a bounded per-row overhead reduction, not a whole-build
  working-set limit.
- After graph projections and memory routes are consumed, guard rendering needs only each function's sorted unique-space
  alpha slots. One shared flat arena stores those rows, while each `FunctionWork` row carries only a checked begin/count
  slice; the builder copies fixed slice descriptors into an index-preserving directory and releases the larger
  `FunctionWork` array before normalizing guards. The compaction span/log reports index parity, flat slot count and
  capacity, directory capacity, and estimated outer-container capacity reclaimed. Once all field, memory-route,
  relation, and context guard strings have stable alpha names, a second span/log releases the directory and shared
  arena before query-index construction. The directory's saved function indexes preserve the old defensive positional
  check, and normalization still uses the same canonical per-function slots without cross-function offset aliasing.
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
- Exact instruction-byte coverage stays in the source manifest after Global DFG leases are released, but its variable
  ranges no longer live as one nested vector per function. The builder appends one compact range segment per function;
  fixed rows retain absolute/module-relative coordinates and a shared byte arena retains address-space labels and
  digests. The snapshot codec still writes and reads the established per-function JSON/CBOR array. Query-index spill
  pages the function-membership rows, exact-range rows, and shared text arena by default, so source-range views copy
  only their selected strings across page eviction. Function manifests use their own default-on row-and-text policy.
- Paged inventory entries are compacted as they arrive into exact fixed identity/revision rows, one shared entity-text
  arena, and an interned address-space dictionary. Graph acquisition reconstructs a temporary `FunctionKey` from one
  row at a time; the full source descriptor vector is never retained beside `FunctionWork`. Final source-revision
  validation streams a fresh inventory page at a time and compares exact entity bytes, address-space name, entry
  offset, and graph revision against the same rows. OTel spans/logs report page peak capacity, compact payload,
  continuation-key observations, comparison mode, and row parity. The source page is released before the reader
  returns, and the compact guard is released after final validation. Relocation, multi-address-space identity, and
  10,000-function tests exercise these boundaries.
- Global DFG query overlays stay pinned through CALLIND discovery, interprocedural input resolution, and memory-state
  queries. Once the final memory-state query completes, the builder copies only the session identity used by local
  points-to derivation and drops its environment/target/memory overlay references. This does not mutate caller-owned
  overlays. The release span/log report target and memory row counts, overlay ownership flags, and zero remaining
  build-local handles; the relocation test supplies caller-owned empty overlays and checks they remain unchanged.
- Exported memory overlays derive their cache identity from the caller session label, semantic model generation, and
  pinned target/image revisions. Global DFG's `(identity, epoch)` cache key therefore cannot alias different PSM
  generations that reused a session label; the external lifetime-effect integration covers distinct and repeat builds.
- Build policy may include exact-address external lifetime-effect contracts. These contracts are content-qualified in
  current schema-v36 snapshots and can state that an external target does or does not end existing object lifetimes; memory,
  allocation, exception, and return effects remain outside this narrow capability.
- Typed guard projection recognizes bounded width-preserving COPY/CAST and constant INT_AND chains. It records the
  original compared SSA value and composed operand mask, so a packed discriminator is not reduced to an anonymous
  temporary; masks, signed address deltas, callsite-qualified field projections, and use-role rows participate in the
  versioned semantic model identity. Local typed guard routes also retain demand-created ABI entry ports as exact
  function-scoped scalar operands; cross-function scalar-guard rebasing still requires a separate exact call-binding
  rule. ABI and machine-effect profile validation is persisted with the schema-v18 function-profile contract.
- [Parent service documentation](../README.md) explains the public responsibilities and focused build.
- [Core contracts](../../../core/contracts/class_recovery.cppm) define the value-only result and caller API.
- [Global DFG source](../../global_dfg/src/README.md) documents the graph builder, query service, and snapshot codec
  consumed by this module.
- [Source CMake target](../CMakeLists.txt) compiles these modules as C++23 and links Core, Global DFG, telemetry,
  nlohmann-json, SQLite, and zlib for checked lossless fact-page spill compression.
- [Service tests](../tests/README.md) define the fixtures that validate this implementation.
- [semantic_query_index_spill.cppm](semantic_query_index_spill.cppm) provides the file-backed storage policy for
  rebuildable postings and canonical fact rows/payload arenas. It bounds ordinary row/arena vector capacity at 64 MiB per
  model by default, caps a model's mapping at 2 GiB unless its caller explicitly raises that limit, and reserves at
  most 16 GiB across concurrent live spill files in one process. The disabled L7 million-LOAD scale gate measured a
  4,805,801,128-byte query index; the dense L11 fixture uses a separately bounded 16 GiB per-model allowance after a
  20 GiB temporary-volume free-space preflight. The page-frame payload remains capped at 64 MiB
  process-wide. Field bit mappings, affine address terms, guard text, relation support handles,
  proof-bundle rows, proof occurrence handles, and relation guard/environment text now share the bounded
  fact-page cache with their fixed rows. JSON snapshots and owning query pages retain
  their existing shape. OS page residency is not
  a hard RSS guarantee. Every corpus-sized authoritative fact, context, proof, provenance, manifest, layout, and
  object-membership row family is page-backed by default. The separate source-image manifest is bounded to 4,096
  modules and 256 bytes per module/address-space identity; scalar generation metadata stays directly owned. By default,
  the `page_back_type_evidence`, `page_back_use_observations`, `page_back_pending_dependencies`,
  `page_back_points_to_facts`, `page_back_value_relation_indexes`, `page_back_escape_facts`, `page_back_field_observations`, and
  `page_back_relation_facts`, `page_back_node_identities`, `page_back_memory_state_facts`,
  `page_back_context_rows`, `page_back_machine_data_read_rows`, `page_back_source_body_ranges`,
  `page_back_abstract_regions`, `page_back_cfg_edge_identities`, `page_back_semantic_tag_assignments`,
  `page_back_global_storage_identities`, `page_back_observed_layout_shape_rows`,
  `page_back_observed_layout_shape_payloads`, `page_back_object_group_rows`,
  `page_back_object_group_memberships`, `page_back_object_group_origin_text`, `page_back_virtual_table_metadata`,
  `page_back_virtual_table_metadata_text`, `page_back_implicit_entry_ports`, `page_back_external_effect_contracts`,
  `page_back_function_manifests`, and `page_back_program_data_manifest` policies place their
  selected rows and numeric packed/proof payloads in one temporary
  fact-page file once spill starts. CFG-edge identities page their stable-anchor and canonical-identity text with
  their rows; page-backed identity views copy only the selected strings so cache eviction cannot invalidate them.
  The implicit-entry-port family also pages its deduplicated address-space range rows and UTF-8 arena with the port
  facts, and snapshot reload reapplies the same policy without changing the serialized array shape.
  The program-data-manifest policy also pages its text arenas along with its rows; setting one family flag to false
  keeps that family in the primary mapping. The
  writer mapping is flushed and released before reads.
  Page-backed files store the serializer's disjoint logical write extents as independently checked zlib payloads,
  with a raw fallback whenever compression does not reduce the bytes. Extents are capped at 64 KiB, may be written
  out of logical order, and are sorted and range-checked before reads; uncovered logical ranges read as zeroes. The
  reusable compression/decompression scratch stays bounded to one extent, the physical payload cannot exceed the
  reserved logical spill budget, and `fact_page_file_copy` reports logical/physical bytes, savings, raw/compressed
  extent counts, and extent-directory capacity. Early occurrence-identity spilling uses the configured page cache
  through 1 MiB of identity payload; larger lookup-hot directories stay in a contiguous file mapping to avoid a
  page-cache miss and owning text copy for every random identity lookup. The early-spill span reports this choice.
  All family switches share one page-cache selection predicate, so enabling only a late-added family still uses the
  requested page size and per-model frame limit instead of falling back to default values.
  `SemanticRowTable` then returns row copies from a pin-safe LRU: the default
  payload cap is 4 MiB per model and 64 MiB process-wide, with 64 KiB pages. Type-evidence, use-observation, and
  resumable pointer-transfer cursor rows and pointer-to-region membership rows can share one page file and one
  per-model cache when their options are enabled. Region-lifetime escape rows use that same cache and are read through
  checked row copies by node views, object-group queries, and escape-fact queries. Fixed field-observation rows,
  packed-bit mappings, affine numeric ranges, and guard text use checked page reads. Fixed relation rows,
  support occurrences, producer-bundle descriptors, premise/provenance occurrence handles, and shared
  guard/environment text also use checked page reads.
  Observed-layout shape headers and their flat field, membership, bit-range, stride, and value-kind segments have
  independent default-on page policies. `SemanticRowRangeView` keeps internal shape/field payload selections lazy and
  eviction-safe, while compatibility materialization is explicit at owning boundaries.
  A field or relation view copies only its selected numeric ranges and strings into view-owned buffers, so returned
  spans and string views remain valid after cache eviction without pinning source frames; resident and ordinary-mapped
  reads remain zero-copy.
  Memory-state fact headers and their encoded packed-lane, guarded-alternative, STORE-fragment, and call-route payload
  bytes share the fact-page file; fact reads copy bounded page ranges into owning decoder input, and copy-on-write
  detaches both segments before mutation.
  Fixed context descriptors use checked page reads before their flat arena coordinates are followed; predicate text,
  caller IDs, typed atoms, and guard-route arenas stay in the primary mapping. Fixed machine-image read descriptors
  also use checked page reads; address-space names and digest bytes stay in the primary mapping so internal string
  views never reference an evictable frame.
  Durable node-identity rows and the occurrence-to-sorted-row permutation share the same fact-page file; stable digest
  and collision-verification text stays in the primary mapping so returned identity string views never reference an
  evictable page.
  Points-to support occurrences, exact-value group headers/members, and semantic-domain headers/members/rule codes
  share the same bounded cache as one page-backed relation-index family. `SemanticRowRangeView` is zero-copy for
  resident/contiguous rows and retains the paged source descriptor for lazy row-by-row iteration, so large ranges do
  not allocate a range-sized copy or pin cache frames. The JSON and compact snapshot representations remain unchanged.
  A miss can reclaim unpinned LRU frames
  across live providers through a rotating provider scan; page leases prevent eviction while bytes are in use. The
  all corpus-sized fixed-row and byte-arena families in `ProgramSemanticModel` have default-on page policies, including
  value-relation indexes, field observations, relation proofs, contexts, machine-image reads, node identities, source
  ranges, manifests, object groups/layouts, and symbolic implicit-entry ports. Their shared frame cache bounds payload
  residency; this is not a whole-model RSS bound because allocator metadata, bounded root metadata, and operating-system
  file-cache residency are outside that payload cap.
  Page size, cache capacity, evictions, and read failures are
  available through typed row statistics and aggregate spill telemetry. Digest-only static-image read observations
  use `SemanticMachineDataReadFactTable`; fixed descriptors and address-space/digest text use the bounded page cache
  by default. A page-backed view copies out only the selected row's strings, so later cache eviction cannot
  invalidate them; disabling `page_back_machine_data_read_rows` keeps both segments in the primary mapping.
  Snapshot JSON remains unchanged.
  Indirect-call target bundles now use `SemanticIndirectCallTargetFactTable`: fixed CALLIND rows reference flat image-read,
  value-flow-edge, matched-function, and candidate-address segments, while repeated address-space names share one
  dictionary. Fixed rows, numeric provenance segments, and interned address-space text use the shared bounded
  fact-page cache by default. A page-backed view copies its selected candidate names and numeric ranges into an owning
  buffer, so cache eviction cannot invalidate the view. Snapshot encoding keeps the prior portable fact shape.
  `SemanticSourceBodyRangeTable` pages its fixed function-membership rows, range-coordinate rows, and shared
  address-space/module/digest arena. Paged `source_body_range()` views own only the selected text bundle, so a held
  view remains valid when the common cache evicts its pages; contiguous reads remain zero-copy. The regression forces
  row and text eviction and checks membership, exact range values, retained-view validity, telemetry, opt-out storage,
  and file cleanup.
  `SemanticAbstractRegionTable` pages fixed region rows, interned address-space descriptors, and identity text;
  returned views own only selected strings across cache eviction. `SemanticCfgEdgeIdentityTable` pages fixed edge rows
  and stable/canonical identity text, with page-backed views owning only selected strings. `SemanticTagAssignmentTable`
  pages assignment rows, interned-name descriptors, and canonical tag text; page-backed views own the selected label.
  `SemanticGlobalStorageIdentityTable` also pages fixed range rows, interned address-space and
  module descriptors, the complete stable-anchor/collision-preimage/label text arena, and flat operation-access
  handles. Returned views copy only one identity's selected strings and access handles, so later page eviction cannot
  invalidate them. Copy-out reads and copy-on-write preserve the existing owning snapshot values. These four families
  raised the selected
  page-backed family count to nineteen; page-backed observed-layout and object-group header rows raise it to
  twenty-one. `SemanticVirtualTableMetadataFactTable` then pages fixed ABI candidate rows, CALLIND support ordinals,
  and digest-only image-read rows while keeping type names, unresolved explanations, address-space names, and read
  digests in stable mapped text. Its owning `get()` reads copy numeric slices while bounded pages are pinned, bringing
  the selected page-backed family count to twenty-two. Symbolic `SemanticImplicitEntryPortFact` rows now use an
  independent default-on page policy as the twenty-third selected family; exact register/stack slices survive cache
  eviction while the small deduplicated address-space dictionary remains generation-owned. P10 adds object-group
  origin address-space descriptors/text under an independent switch; returned origins own the selected name.
  Trusted external lifetime and no-write summaries use `SemanticExternalEffectContractTable`: each family has
  fixed-width contract rows and one compact UTF-8 arena, and both segments use the default-on shared page cache.
  Checked owning reads copy only the selected contract strings, while JSON/CBOR snapshots retain their existing
  contract shape. The lifetime and no-write summaries expose separate counts, payload, and page-backed byte metrics,
  bringing the explicitly counted page-backed row families to twenty-five. Build validation sorts one non-owning
  ordinal directory per family to check unique IDs and exact targets; the same directories power binary-search target
  lookup and canonical row handoff, avoiding copied owning contract strings and map/set tree nodes. The no-write
  directory is released after row insertion, while lifetime ordinals remain until per-operation epoch assignment has
  made its final exact-target lookup. Both release points report their retained/released capacity and last consumer.
  Observed-layout headers and all flat slot, membership, packed-bit, stride, and value-kind payloads use the shared page
  cache by default. Lazy range views retain descriptors instead of page leases, so returned ranges remain safe across
  eviction; compatibility materialization is explicit at owning API boundaries. Broader whole-build residency and
  large-baseline measurements remain separate gates.
  `SemanticGlobalStorageIdentityTable` stores stable static-range identities in fixed rows, interns address-space and
  module labels, and keeps digest/collision text plus accessed-operation occurrence handles in flat arenas. The text
  arena is page-backed with the other identity segments by default; returned page-backed views copy only their selected
  strings. The table records coordinates and provenance only; it does not copy memory bytes or retain source DFG
  operations. Snapshot encoding keeps the existing portable `global_storage_identities` representation.
  `SemanticCfgEdgeIdentityTable` stores the durable function/local-edge key and stability class in fixed rows, with
  stable anchors and canonical edge descriptors sharing a text arena. Stable-reference lookup uses checked row reads;
  snapshot encoding keeps the existing portable `cfg_edge_identities` representation. `SemanticTagAssignmentTable`
  stores domain/context/strength assignment rows plus a generation-local interned tag-name dictionary and UTF-8 arena;
  all three segments use bounded page backing by default, page-backed views own only their selected labels, and checked
  reads preserve the established portable `tag_assignments` representation.
  `SemanticObservedLayoutShapeTable` compacts deduplicated shape headers, physical/packed slot rows, object/support
  memberships, bit mappings, affine strides, and value-kind summaries into fixed rows and flat segments. Its internal
  identity/query/codec paths read lazy, page-safe non-owning views. The fixed headers and all six flat numeric payload
  segments use the bounded page cache by default; these views retain source descriptors but no page frames. The public
  and snapshot boundaries keep the nested owning shape representation.
  `SemanticObjectGroupTable` similarly compacts candidate-view rows and their root, field, related-view, and current-
  memory memberships; exact origin address spaces use one interned dictionary/text arena. Fixed headers, all four
  numeric membership segments, and the interned address-space descriptors/text use the bounded page cache by default.
  An origin in `SemanticObjectGroupStorageView` owns its selected address-space name, so cache eviction cannot
  invalidate it. Lazy membership ranges read one row at a time without pinning cache frames. Explicit compatibility
  reads materialize owning values, and `edit()` detaches the table before mutation; snapshot schema rows remain
  unchanged.

  Selected page-backed fact segments are copied into their temporary file using positioned writes in chunks of at most
  1 MiB. The fact file has no whole-file writable mapping during migration; resident source tables are written directly,
  and a previously paged source uses a bounded row-range buffer. The child span
  `class_recovery.query_index.spill.fact_page_file_copy` records required/copied bytes, writer-mapping bytes, chunk
  limit, and explicit source-buffer peak. This bounds the explicit application copy buffer, not the operating-system
  file cache or total process RSS. Primary contiguous spill data and the disk payload budget remain unchanged.
  At the 200,000-function planning baseline, if paged payloads approach 2.8–4.4 GiB, the migration avoids faulting a
  same-sized writable process mapping and performs an estimated 2,900–4,500 one-MiB writes; it leaves disk usage
  unchanged. No RSS or throughput measurement has been made yet, and direct file I/O can cost more CPU/time than the
  previous mapped copy.
  Unresolved-frontier facts now use `SemanticFrontierTable`: fixed rows retain optional occurrence/object handles,
  context, and exact bit ranges, while reason and explanation strings share a spillable text segment. Snapshot batches
  rebase those text ranges before the temporary decode batch is released; resume filtering rebuilds the table and keeps
  the remaining model generation unchanged. Both segments use the shared bounded fact-page cache by default. Public
  owning reads and iterators copy only the selected row/text; the non-owning `view()` is rejected for page-backed data.
  The unified occurrence/identity directory also joins this mapping: sorted fixed rows, shared identity text, and a
  compact 32-bit occurrence-to-row permutation all use bounded page reads without retaining a second occurrence-row
  vector or the full identity-text arena. Page-backed views copy only one selected digest/collision string pair.
  Snapshot schema v49 persists the unified rows; legacy schema decode joins separate membership rows before
  rebuilding the direct-handle permutation.

Build-stage spans for machine-data manifest capture, compact graph handoff, durable identity indexing, CFG projection
release, operation type requirements, and pointer access requirements close at their own stage boundaries. The
implementation keeps optional RAII span owners and resets them after the completion result and summary log are
recorded; otherwise a span could remain active until the whole model-build function returns and report an inflated
duration. The representative-density regression sums selected sequential stage durations and checks that they remain
below the enclosing model-build duration.

The same lifetime rule now covers discriminator-context projection, nested-view root indexing, inventory-revision guard
release, the pre-query-index type-evidence spill, and memory-state invocation-route binding. The sparse 200,000-function
regression asserts that each of these stage spans remains under 60 seconds, so a future missing scope boundary cannot
silently present the rest of model construction as the stage's own cost.

The graph handoff also reuses one build-local per-block operation-membership cursor instead of allocating a tiny vector
for each leased function. Retained cursor capacity is capped at 64 KiB; a larger cursor is released after validating
that graph, and all scratch is released when handoff completes. The handoff span and lifecycle log report capacity
growth, peak size, oversized releases, and post-stage capacity. The sparse 200k fixture checks that fixed-shape graph
inventories reuse this storage and that it does not escape the stage.

During semantic-model construction, `SemanticNodeIndexTable` also interns byte-identical canonical node descriptors
across function owners. The open-addressed builder index has a 4 MiB slot cap, verifies full text on hash matches, and
is released as soon as all graph and symbolic-entry identities are finalized. The versioned stable anchors remain
per-occurrence; this only removes duplicate exact collision-preimage bytes and preserves snapshot/public identity data.
The temporary identity-collision audit captures a 32-bit lexical prefix per graph node, then drops that array immediately
after exact graph-only duplicate validation. It retains only sorted 32-bit occurrence handles for the later
symbolic-entry merge. The smaller key halves scan-time prefix scratch; releasing it later frees another approximately
76 MiB for 20 million graph nodes before the remaining whole-program stages.
