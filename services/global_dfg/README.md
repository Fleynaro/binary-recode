# Global Isolated DFG Service

This service builds type-independent, function-local DFG/CFG graphs directly from canonical Low P-code and decoded
instruction flow. It keeps each function graph immutable and separate, then composes calls through versioned target
relations and demand-driven state queries. It does not depend on services/decompiler and does not produce C/C++
source.

Whole-program consumers can use `build_functions` to stage a set of local graphs and refresh cross-function indexes
once after atomic publication. Direct calls can resolve regardless of batch input order. Its telemetry exposes
`recode.global_dfg.batch_result` to distinguish an empty successful no-op from a batch that published graph bodies;
both outcomes retain the bounded success class for metric aggregation. Batch construction records one aggregate
`global_dfg.service.build_functions` span and suppresses per-function stage spans/logs so trace volume stays bounded;
the aggregate span reports `batch_exceptional_control_edge_count` and `batch_non_returning_edge_count` across staged
and dependent graphs. Single-function construction keeps detailed builder-stage instrumentation for diagnosis, while
a target-driven dependent rebuild reports `no_return_dependent_terminal_edge_count` on the enclosing publication span.
Append-only call-free batches update only touched address-qualified no-return summaries and new function-entry rows;
their `batch.returnability_entry_delta_count` and `batch.function_index_update_strategy` attributes make that bounded
path visible. Batches that replace functions, introduce calls or indexed absolute-memory accesses, or interact with
existing call-target indexes retain the conservative full reverse-index rebuild.
Consumers can use
`get_function_inventory_page`
to enumerate bounded function metadata without copying
or retaining graph-body handles. The first page captures target and machine-data revisions; its continuation cursor
is bound to its originating service instance and rejects foreign-service use or later pages after either revision
changes. Each entry includes the graph revision and basic operation/value/
memory/call counts so clients can decide when to acquire a body through `get_local_graph`. Pages are capped at 4,096
entries. `get_function_inventory_snapshot` remains available for small compatibility inventories, bounded by
`maximum_compatibility_snapshot_graphs` (256 by default) and `maximum_compatibility_snapshot_body_bytes` (128 MiB by
default). The snapshot copies a body-free manifest under the service lock, uses publication-time byte estimates to
reject oversized inventories before loading bodies, then reloads exact body revisions without that lock and validates
the captured revision and actual estimates. When either configured budget is exceeded, or acquisition races with
publication, it returns `complete == false` and no graph handles; it never returns a prefix as a complete inventory.
Larger consumers should use metadata pages and acquire/release one `lease_local_graph` body at a time. The move-only
lease enforces the configured concurrent lease count and releases its permit at scope exit. All public body owners,
including build results, compatibility handles, inventory snapshots, and leases, also share the external pin budgets:
`maximum_external_graph_pin_handles` (65,536 owner blocks) and `maximum_external_graph_pin_bytes` (2 GiB unique
estimated body bytes) by default. Ordinary shared-pointer copies reuse their owner's count. At either limit, graph-returning
queries return `resource_unavailable`; single and batch builds reserve result pins before publication, so a failed
reservation leaves the new graph unpublished. Inventory snapshots return an empty incomplete result if the shared pin
budget is exhausted. Installed-function metadata and call indexes remain available when a body is absent from the
directory's approximate LRU cache. The default resident-body budget is
512 MiB; setting `GlobalDfgServiceOptions::maximum_resident_graph_body_bytes` to zero disables service-owned body
retention. A cache miss reads and checksum-validates the revision-qualified body record, rebuilds the immutable local
graph, and verifies its function key, graph revision, and source-byte manifest before returning it. When no body store
is configured, `source_inputs_` remains a compatibility fallback. When a body store is configured, the service keeps
only compact returnability facts and immutable record locators; exact inputs are read on demand for reload, dependent
caller rebuilds, or portable snapshots. The resident LRU remains a service-owned cache, while external pin accounting
now enforces independent owner-count and unique-body-byte caps for all returned handles. Service spans report current
and configured external-pin counts and bytes; ordinary copies of one handle remain one owner block. Compatibility
inventory snapshots are additionally bounded by both body count and estimated graph bytes. No-store services retain
canonical inputs. PSM still retains detached per-function facts across
whole-build stages, so the P2 whole-program residency gate remains open. Each immutable graph
also carries a digest-only source-body manifest captured before the builder
releases its decoded instructions. It reports exact-byte coverage, a complete-body digest only when every instruction
encoding is present, and contiguous exact-byte ranges; raw encodings are not copied into the derived graph metadata.

Runtime generation readers restore a cold graph through `IGlobalDataFlowService::restore_function_at_revision`, which
rebuilds the canonical local graph with its exact persisted graph revision and preserves the separately recorded
caller-assigned source-body revision. New source publications continue to use `build_function`/`build_functions` and
receive new graph revisions. Exact restoration rejects a conflicting revision already installed for that function;
function-qualified identities let a fresh service load immutable members in any revision order without rewriting their
stable node IDs.

Bulk consumers such as Class Recovery set `GlobalDfgGraphLeasePolicy::aggregate_telemetry` when the enclosing analysis
records function and duration totals, avoiding one exported lease span and nested cold-body reload spans per function.
Class Recovery also requests `release_cached_body_after_acquire`: after the revision-pinned lease owns the graph, the
service drops its own LRU reference so the compact PSM projection does not overlap with a second service-owned copy.
The lease and any other active public handles remain valid; the release only affects the service cache and is reported
by `recode.global_dfg.graph_body.cached_reference_released`. This limits duplicate residency by the configured graph
cache budget during handoff, but later PSM queries can repopulate that cache, so it is not a whole-build memory cap.
Standalone leases retain detailed spans and cache behavior by default. Bulk call-boundary queries can use
`GlobalDfgQueryPolicy::aggregate_call_boundary_query_telemetry`; this also suppresses nested cold-body reload and
per-record body-store spans. Storage behavior and failure diagnostics remain unchanged; standalone I/O stays detailed.

The directory's keyed acquisition reloads a body without holding the service graph-state lock and revalidates the
requested graph revision before exposing the handle. Local input summaries, local guards, and discriminator roots
use this two-phase handoff for their single owner graph. Call-target reads, call-site snapshots, address-based target
updates, and portable target serialization use compact body-free call-site facts copied when each graph is published;
the facts include the owner identity and address space, graph revision, boundary, and instruction address. This
keeps common call-graph queries available while the corresponding local body is evicted. Materialized and paged
`backward_slice`/`forward_slice` now probe residency and acquire a cold exact-revision body after releasing the service
state lock. Their input-summary roots reuse the already pinned slice body, while cold transit-summary callees use the
same two-phase acquisition contract. Any graph or target publication during a wait stops the query with an explicit
partial `stale_target_snapshot` result, so a traversal never appends edges from a newer snapshot to its earlier
prefix. The service span records successful cold body loads completed outside the lock, including loads rejected after
snapshot revalidation, and the stale path emits one bounded warning log. Synthetic absolute-memory roots traverse
the shared memory index without choosing or loading an arbitrary function body. Call-input filtering and transparent
preserved-register flow read compact ABI range facts from body-free function metadata, so they do not reconstruct a
cold target merely to classify argument, return, or preserved register ranges. Transparent value-flow now shares the
slice's lock-releasing body acquisition path for its root, cross-function values, operation witnesses, and call owners;
a publication during reload discards that result with `stale_target_snapshot`. Nested memory-resolution helpers called
by `resolve_value_at`, `resolve_call_input`, and `resolve_call_output` propagate the same exact-revision lock
handoff through recursive memory-preservation summaries, callee memory effects, return relays, and exit-state queries.
Stack-frame affine evaluation also forwards that handoff while resolving pre-CALL stack-pointer values; a cold earlier
callee reload during stack-argument mapping can therefore proceed alongside publication and is rejected if its target
snapshot changes.
Transparent value-flow also propagates the handoff through its nested slice resolvers and reverse caller LOAD memory
resolution. If publication changes the target epoch during a body read, these public queries reject partial work
instead of mixing snapshots. Public tail-stack `resolve_call_input` also reloads cold incoming caller bodies outside
the lock and returns a conflict on epoch change. The grounded recursive-return SCC solver uses the same handoff for
each bounded proof member and retains the returned handle only while inspecting that member. The iterative return-
relay fallback also keeps the active lock handoff when it enters the general leaf resolver. A zero-cache regression
now blocks the second candidate in a multi-target memory-effect query, checks distinct guarded RAX return values, and
proves each candidate reload releases the active snapshot lock; other summary paths entered without an active
public-query lock and other multi-target/effect routes still need separate review. Contextual-access search now
acquires its root before taking the query lock and reloads each reverse-indexed caller through the same
exact-revision handoff; publication during either wait rejects the old query epoch. Positive reverse-summary cache
seeding uses the body-free function identity and revision catalog instead of reloading every caller in the closure;
zero-cache regressions verify unrelated caller bodies stay cold. Discriminator analysis now forwards the same handoff
through stale-tag memory resolution, provenance call routes, and reverse caller guard analysis, returning explicit
partial evidence if publication changes the snapshot during any of those reads. Public graph handles and inventory
snapshots now have service-wide owner-count and unique-body-byte caps in addition to the directory LRU; repository
record collection and detached PSM projection scaling remain P2 follow-up work.

Queries that must share one source generation can bind a `GlobalDfgQueryTargetEnvironment` through
`GlobalDfgQueryPolicy::bind_target_environment`. The inventory supplies its process-local service identity together
with the coherent graph/call and machine-data revisions; the environment retains the immutable target and semantic
memory overlays for that epoch. A memory overlay can also name exact direct-call target addresses whose memory-write
effect is proven empty. `resolve_value_at` then preserves earlier memory history across only those direct calls; this
does not establish their register, return, exception, object-lifetime, or indirect-call effects. Without such a
session-scoped fact, unavailable callees remain possible memory clobbers. A query rejects a foreign service, stale
source revision, or compatibility field that was edited after binding. Rebuild the environment after publishing
another overlay epoch. This contract pins query meaning; it does not release graph bodies retained by the repository
or by whole-program consumers.

## Module map

- [GLOBAL_DFG_GUIDE.md](GLOBAL_DFG_GUIDE.md) explains local graph isolation, cross-function resolution, traversal,
  query semantics, service API usage, examples, and precision boundaries.
- [src/README.md](src/README.md) documents the graph builder and service implementation modules.
- [tests/README.md](tests/README.md) documents unit, integration, telemetry, and report verification.
- [tests/simple_class_recovery/](tests/simple_class_recovery/) contains a test-only applied analysis example that
  consumes Global DFG to recover simple class-like layouts; this is not part of the production service API.
- [CMakeLists.txt](CMakeLists.txt) builds ReCode::GlobalDfg from the C++ module interface files.
- [src/global_dfg_snapshot_codec.cppm](src/global_dfg_snapshot_codec.cppm) implements the versioned, deterministic
  portable JSON snapshot format used to rebuild graphs without persisting derived node IDs or native pointers. It
  also exposes checksummed, canonical per-function input encode/decode helpers for independently stored graph bodies.
- [src/global_dfg_function_body_store.cppm](src/global_dfg_function_body_store.cppm) implements the injected
  filesystem artifact capability for immutable per-function records, with bounded I/O, idempotent publication,
  conflict detection, and repository lifecycle spans. When `GlobalDfgServiceOptions::function_body_store` is set,
  graph publication persists the checksummed canonical input before exposing a revision and tracks its opaque locator;
  portable reload writes/reuses the same records. The body directory now keeps body-free revision metadata and an
  approximate byte-budgeted LRU of graph bodies, coalesces concurrent misses, and reconstructs evicted bodies from
  checksummed records with revision/manifest verification. Without a configured body store, the retained input
  catalog supplies reconstruction data; store-backed services report missing or corrupt records as explicit errors.
  `maximum_resident_graph_body_bytes`
  defaults to 512 MiB and zero disables service-owned body retention. External shared handles and whole-inventory
  compatibility snapshots can pin bodies beyond this LRU budget, but they obey the separate service-wide external
  owner-count and unique-byte caps described above. This does not bound no-store `source_inputs_` or PSM's detached
  per-function projections.
  Old immutable records are deliberately not deleted
  by an individual service instance because another service may share the repository; repository-wide garbage
  collection remains open.
- [tests/reports/](tests/reports/) stores reviewed Global DFG Markdown snapshots in semantic subdirectories such as
  `simd/`, `bitfields/`, `abi/`, `memory/`, `interprocedural/`, and `control_flow/`.
- [build.bat](build.bat) selects the root focused global_dfg build mode.
- [../../core/contracts/global_dfg.cppm](../../core/contracts/global_dfg.cppm) defines portable input, graph,
  resolver, context, evidence, bounded graph-lease, and service-interface values.
- [../../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md](../../todo/global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md)
  is the design basis and acceptance matrix.
- The service depends on ReCode::Core, ReCode::Observability, ReCode::Std, and the existing vcpkg
  `nlohmann-json` package for portable snapshot JSON.

## Behavior and boundaries

GlobalDataFlowService consumes GlobalDfgFunctionInput snapshots. The builder derives stable function-local operation,
value, block, CFG-edge, call-site, memory-access, and sparse input identities. PHIs retain incoming edge slots, and
local inputs are created only after real Low P-code operands demand them. Calls retain opaque state barriers even when
no target is known; provider-supplied exceptional handler routes remain separately typed beside the normal call return,
without inferring exception classes or catch predicates. Schema-v7 CFG graphs also retain digest-only source-body
coverage and exact instruction ranges; schema-v6 CFG edges retain typed SSA predicates for simple
comparisons, including exact operand identities, widths, signedness, BOOL_NEGATE, and taken/fallthrough polarity;
unsupported compound guards remain untyped. They also distinguish exceptional routes and derived direct-call
no-return exits. Updating call targets changes only the virtual interprocedural relation and its reverse caller
index; it does not rebuild a local graph. External analysis can publish candidates either by stable call-site ID or
by the owning function and exact transfer instruction address, supplying one or more callee entry addresses without
constructing FunctionKey values. Address candidates remain attached before their bodies are built; unresolved body
or residual-target uncertainty stays explicit until graph publication resolves it. A terminal BRANCHIND with no
recovered local successors has a tail-transfer boundary for this same late target discovery, while a jump table with
explicit local successors stays local control flow.

Local typed guard construction preserves disjunctive CFG routes independently from the bounded legacy guard-string
renderer. It retains up to 64 typed alternatives per block; cycles, unsupported predicates, and fan-in beyond that cap
mark route coverage incomplete instead of silently presenting a truncated formula as exhaustive. The
`global_dfg.build_local_guards` span reports the effective typed path cap, the maximum alternatives and predicate
atoms observed, incomplete blocks, and blocks that reached the path cap. A textual `unknown(join_budget)` can therefore
coexist with a complete typed DNF when only the human-readable OR expression exceeded its smaller display budget.

`replace_machine_data` and `read_machine_data` expose a separate revision-pinned view of loader-mapped bytes. Reads
return covered chunks only, preserve unmapped gaps, and carry relocation formulas, read/write/execute permissions,
and optional region byte order; a chunk from a no-read region remains provenance but makes the read incomplete. The
inventory digest includes all three access permissions. Reads do not zero-fill holes or infer pointers from relocation
placeholders. Portable snapshot schema v6 persists the
image map, typed successor routes, function no-return metadata, digest-only source-body coverage, and atomic P-code
access annotations; the optional machine-data `readable` field defaults to true for older snapshots. The decoder
continues to accept schema-v1/v2/v3/v4/v5/v6 snapshots. Older snapshots retain
their graph facts and default the unavailable atomic annotation to false; schemas before v5 explicitly lack source
byte provenance. Graphs also derive a typed non-returning call edge when an exact direct `CALL` target is
installed, every function identity
at that entry is explicitly marked no-return, and no residual target remains. Batch loads and target returnability
updates re-evaluate direct callers atomically; indirect calls and ambiguous entry aliases keep their normal route.
Aggregate publication telemetry retains the exceptional and non-returning route counts even when per-function CFG
stage spans are suppressed for a batch or target-driven dependent rebuild.
When a decoded instruction is explicitly terminal but its flow kind has no supported transfer model, the graph keeps
an `unknown_terminal_transfer` CFG frontier, marks the CFG incomplete, and emits the bounded
`recode.global_dfg.unsupported_terminal_transfer_count` span attribute plus an aggregate debug log. A disconnected
decoded block under any incomplete CFG receives an unknown path guard rather than an `unreachable` claim; known
normal and exceptional successors retain their own route-local guards.
Volatile and provider-marked atomic accesses form explicit memory-state barriers in `resolve_value_at` and in
preservation summaries. Volatile routes report `volatile_memory_access`; atomic routes report
`atomic_memory_access`, because this service does not model inter-thread ordering. Both flags remain visible on
`GlobalDfgMemoryAccess` and in nonordinary raw Low P-code report rows.
Image replacement advances a dedicated image revision and the coherent program revision so a whole-program consumer cannot publish a
model assembled from mixed graph, target, and image generations.

`replace_analysis_call_targets` publishes a complete, replaceable candidate contribution owned by one analysis
producer. These derived rows merge conservatively with external target overlays, update reverse caller links
atomically, and can be retracted without modifying canonical local graphs. They are intentionally omitted from
portable snapshots; their producer recomputes them from the restored image and graph inventory.

Call-output memory queries can rebase exact root-relative byte ranges onto the pointer used by a target. For transit
functions, the resolver considers ABI pointer ports so a query can continue to a nested callee; for a leaf with
normalized memory accesses, it anchors matching on those concrete access bases and avoids false ambiguity from unused
ABI slots that carry the same root at another offset. Only full-width COPY and checked constant ADD/SUB chains support
this static address proof. Dynamic arithmetic, ambiguous target sets, and runtime stack-activation identity remain
open and produce conservative uncertainty.

Queries can instead carry an immutable `GlobalDfgQueryAnalysisTargetOverlay` through `GlobalDfgQueryPolicy`. Its
session identity and positive local epoch isolate one analysis view, while its source target revision pins it to the
service snapshot from which it was built. Every target, resolver, input-summary, slice, context, discriminator, and
transparent value-flow API validates that pin before consuming overlay rows. Result-returning APIs report a stale pin
as `conflict`; bounded traversal APIs return a partial result with `stale_analysis_target_overlay` (or
`invalid_analysis_target_overlay` for malformed identity/epoch). These query-local rows never mutate the shared target
registry or canonical function graphs. Manual/external target facts and direct call targets remain visible within the
query view. Overlay producers rebuild the derived `call_sites_by_candidate_entry` map when publishing an epoch; it
makes reverse caller discovery proportional to the queried callee's callers instead of the full overlay row count.

Calling-convention interpretation is optional and belongs to the service contract, not the decompiler. A client may
set `GlobalDfgServiceOptions::default_calling_convention_profile` for every function built by one service instance or
set `GlobalDfgFunctionInput::calling_convention_profile` for a single function; the function-level value wins. The
Windows x64 factory resolves RCX/RDX/R8/R9 and XMM0-XMM3 scalar floating-point argument alternatives, RAX/XMM0
scalar/vector return locations, and passes 16-byte vector arguments indirectly under the default ABI. It also defines
the 32-byte shadow area, the first entry-RSP stack argument at `0x28`, and the preserved GP plus XMM6-XMM15 ranges through a provider-supplied
register resolver. With a target profile, call-input queries do not bind unrelated register reads as formal
arguments, and call-output queries do not advertise volatile non-return registers as results. A query remains
explicitly Unknown when Low P-code reads such an unassigned location. Incoming stack slices at or above the first
argument boundary remain eligible, including byte subranges; the return-address and shadow-space region is excluded.
Functions with no profile keep the previous broad boundary behavior. Profiles are captured on immutable graph
revisions and in portable snapshots so resolution and reload do not depend on later process configuration changes.
Build spans record the effective profile identity, while call-boundary spans and structured debug records identify
when an input or result was excluded by its convention.

`backward_value_flow` and `forward_value_flow` add an explicit bit-range view over the canonical operation/value graph.
The queries automatically cross modeled COPY/CAST, SUBPIECE, PIECE, integer extensions, masks, shifts, PHIs, register
compositions, arithmetic, resolved memory fragments, and matched call argument/return boundaries. Original P-code
stays in the graph and each compact route retains operation and memory witnesses, source/destination bit intervals,
guards, call-site paths, and precision. Exact identity and extraction/composition relations mean bit equality;
`computed_dependency` means influence only and is never rendered as a copy. Equal-width resolver-proven call effects
preserve selected bits; unsupported opcode behavior, missing byte order, unequal-width call effects, or an unresolved
memory boundary is returned as explicit unresolved flow and marks the result incomplete. Range-aware memory queries
can reconstruct a reached LOAD's exact branch-local STORE fragments through validated call-site target paths even when
the coarser ordinary slice reports only an unknown-memory frontier; each reconstructed transition retains its STORE
and CALL witnesses, branch guard, and exact source/destination bit intervals. A forward query rooted at a callee
value also walks the bounded reverse caller index (including query-local target overlays), resolves caller LOADs, and
retains the validated call path. This is a bounded caller-closure search rather than a full-program memory-alias index.
Function inputs may carry
`memory_big_endian` so an address-ordered fragment can be projected onto scalar bit coordinates; absence stays
conservative. Query spans record range counts, transitions by precision, and frontier reasons.

Forward and backward slices retain storage, accumulated guards, and matched call frames in their visited-state keys.
Their result includes typed dependency edges for SSA def-use, PHI inputs, memory contents, call-argument bindings, and
call effects, alongside guarded alternatives and an explicit incomplete reason when a relation cannot be modeled.
For a callee-preserved register effect, a virtual local-entry result is reconnected to the exact materialized entry
value in the caller graph when one exists; if the entry has no persistent node, the traversal retains the CALL as an
explicit incomplete frontier. Recursive caller expansion remains bounded by the query's call-depth budget and reports
that frontier instead of treating a static recursive cycle as complete.
Each edge and frontier also carries a result-local parent-linked call-context ID. For routes within the configured
materialization cap, the compatibility `call_chain` remains populated; deeper routes omit that repeated vector and
clients reconstruct the exact call-site path with `materialize_slice_call_context` against the result's context table.
Edge/frontier deduplication includes the context ID so two invocations of one static callee cannot collapse merely
because their endpoints and omitted compatibility chains match. Nested recursive call-summary expansion has a
stack-safety ceiling of 256; an explicit slice worklist can still follow a deeper route and marks unresolved
return-summary branches partial. Call-output memory queries also solve a bounded, revision-pinned preservation summary
over the complete reachable callee closure. A recursive component with complete targets and no writes or unknown
effects in the queried P-code memory space can return the caller's pre-call bytes without unrolling its cycle. For an
exact absolute constant-space address and nonzero query width, the summary may additionally allow exact
constant-address STOREs whose checked half-open byte ranges are disjoint from the query; the cache key includes that
exact range. Overlapping stores, symbolic or overflowing addresses, volatile/atomic accesses, unresolved targets,
non-returning functions, incomplete CFGs, and opaque effects remain clobbers or incomplete frontiers, so the ordinary
memory resolver stays conservative. When a nested call summary carries both sparse caller-entry byte fragments and
the resolver's matching uncovered-entry marker, composition treats those as two representations of the same missing
bytes. Path-aware CFG alternatives are paired by normalized guard, including
`uncovered memory bytes enter from caller state on this CFG path`; the legacy generic guard is accepted only with the
explicit partial-byte-coverage reason. This lets exact caller/relay/leaf fragments close the query without hiding
unrelated Unknown alternatives such as an open target or an independent call clobber. Class Recovery's
`ComposesCallerRelayAndLeafFragmentsAcrossNestedRoute` fixture covers this cross-service contract and retains paired
raw-DFG and semantic-model reports. A second fixture exercises two mutually exclusive partial-write branches inside
one callee and verifies their separate composed values, source ranges, and complete caller routes.
For register returns, an exact direct-call chain whose callee bodies each contain one unconditional `CALL`, one
`RETURN`, and optionally unguarded full-width `COPY` reads into unique temporaries is summarized iteratively. Those
copies cannot overlap the requested return register or feed the RETURN target; the aggregate span and log report how
many were accepted. Each frame retains its exact call-site and target identity, so repeated invocations of a shared
relay do not share continuations; the configured call-depth and state budgets still bound the walk. A
`recursive_reference` query mode keeps the established resolver available for differential checks. Branches, open or
ambiguous indirect target sets, unproven tail transfers, ABI mismatches, incomplete control flow, register-writing copies,
memory effects, and other effectful bodies stay on the general conservative resolver. A 10,000-relay fixture checks
stack-safe traversal, and a pure relay cycle without a producer returns `Unknown` rather than supporting itself.
For a distinct bounded case, a self-recursive function with one exact direct self-call, at least one independent
literal or exact full-width `COPY`-from-constant return, and an acyclic local CFG can solve the least fixed point
`R = base_values union R`. The recursive
route must return the call's requested register unchanged; post-call arithmetic, merged call/base continuations,
open targets, unsupported exits, and local loops decline the summary. The query retains only terminal values, widens
activation-local guards to `true` with `May` certainty, and records the recursive call edge once in provenance.
Non-returning recursive executions contribute no post-call value; a cycle with no grounded return remains explicit
`Unknown`. The `global_dfg.solve_grounded_recursive_return_fixed_point` span and structured log report bounded proof
work, grounded alternatives, recursive frontiers, outcome, and fallback category. For a multi-function SCC, the
same proof can solve a simple direct-call cycle when every member has exactly one closed direct call to the next SCC
member, every recursive return relays the requested register unchanged, and at least one member supplies an
independent literal or exact full-width `COPY`-from-constant return. The existing versioned call-component index
selects the candidate members; the fixed point cuts their internal call boundaries together and returns the finite
union of grounded producers with finite source-to-caller provenance. The
`global_dfg.solve_grounded_recursive_return_component` span reports member count and bounded proof/query work. A
multi-member cycle without a terminal producer remains `Unknown`, as does a component with transforms, multiple local
calls, open/indirect edges, incomplete CFGs, or other unsupported shapes. These special cases still do not form the
general register-value/MemorySSA SCC lattice. The solver preflights cold peer-body estimates against the configurable
`maximum_recursive_return_component_peer_body_bytes` limit (128 MiB by default) before acquiring any peer body, then
checks decoded body estimates as each peer is loaded. The exact recursive-memory SCC subset uses the same preflight
discipline with `maximum_recursive_memory_component_peer_body_bytes` (also 128 MiB by default), and follows the
component's singleton direct-call edges from the selected root rather than reloading graph bodies while ordering it.
An over-budget component declines the special proof and lets the ordinary conservative resolver continue; its span
and structured log report estimated/acquired peer bytes, the budget, and peer acquisition count.
`forward_slice_many` and `backward_slice_many` accept multiple roots and run them through one worklist and one
context-sensitive visited set. They return the same union of per-root dependencies while avoiding repeated visits to
shared cones; their common state budget and target snapshot apply to the whole batch. Existing single-root methods
remain available and delegate to the same traversal engine. Batch spans record origin, node, edge, visited-state, and
completeness summaries, plus interned-context and omitted-route counts.

`slice_page` provides a separate resumable worklist API for clients that cannot materialize one complete slice at
once. The first request pins one origin, direction, policy, and graph/target revision. Each bounded work page returns
only newly discovered nodes, typed edges, frontiers, and newly interned call-context records; `visited_states` and
completeness remain cumulative. Append pages in sequence with `append_global_dfg_slice_page` before reconstructing
call routes. Continuations reject replay, foreign-service cursors, direction changes, and graph/target mutations.
The service retains compact worklist state rather than source graph handles, and bounds active sessions plus
approximate retained bytes with an LRU policy. If retention is disabled or exhausted, the page is marked incomplete
and carries a frontier for the pending state. Clients can call `release_slice_cursor` when abandoning a traversal.
`GlobalDfgServiceOptions::maximum_slice_cursor_sessions` and `maximum_slice_cursor_bytes` default to 16 sessions
and 32 MiB of approximate retained state; setting either to zero disables continuation retention. The original
materialized `forward_slice` and `backward_slice` methods remain unchanged.

`value_flow_page` suspends and resumes the transparent bit-range worklist itself. Each request bounds both output
records (`limit`) and newly expanded worklist states (`work_items`); a page can therefore contain no new edges while
still returning a cursor for remaining work. Continuations preserve selected bit intervals, guards, certainty,
matched call routes, resolved LOAD fragments, and operation witnesses, so extraction, composition, masking, arithmetic,
and SIMD-lane mappings remain intact across page boundaries. The result counters are cumulative as of each page and
are final when `has_more` is false. Page records use deterministic worklist discovery order; materialized APIs keep
their canonical sorted order.

The bounded LRU retains only derived query state and stable graph identities, not graph-body handles. Graph revisions
used by a suspended cursor are checked before resuming; unrelated graph publication does not rewrite its captured
slice. Session count and approximate bytes are bounded, including pending states and accumulated evidence. If
continuation cannot be retained, the response becomes incomplete and exposes a frontier for pending work. Expired,
foreign, altered, replayed, or stale-graph cursors return typed errors. Clients that stop early can call
`release_value_flow_cursor` to return retained memory immediately. The existing `forward_value_flow` and
`backward_value_flow` materialized APIs remain available.
Both process-local cursor caches also expire abandoned sessions after
`GlobalDfgServiceOptions::cursor_idle_timeout` (five minutes by default). Expiration is checked during cursor lookup
and before new-session admission, releases the corresponding byte charge, and returns the existing typed expired
cursor error when a client resumes too late. Cursor memory therefore remains bounded even if no later query arrives
to trigger LRU pressure.
An embedding runtime may report a bounded query-preparation limit (for example, a partial caller/callee body restore)
through `GlobalDfgValueFlowPageRequest::query_preparation_incomplete_reason`. The first page records that limit as
an unknown frontier at the requested origin, marks the result incomplete, and retains it in the service-owned cursor
checkpoint so every continuation page preserves the same coverage warning.
Slice and transparent value-flow results include a bounded set of structured frontiers alongside the legacy first
`incomplete_reason`. Each record retains the nearest known node, selected bit ranges when applicable, route guard,
call-site chain, certainty, and stable reason; `frontiers_truncated` distinguishes a bounded sample from an exhaustive
frontier list. Value-flow page cursors page those records together with nodes and transitions. Integration Mermaid
reports draw each returned frontier at the route and range where traversal stopped.
Transit-only register or stack entry storage stays virtual while the slice crosses a function; the returned path uses
the relevant call operation as a concrete relay, and the public node list remains closed over every returned edge
endpoint. When a page cannot retain its pending worklist, implicit ABI-entry states carry the exact local-entry node
identity when one is already pinned, so emitting the incomplete frontier never reloads a cold graph body while the
service and cursor-cache locks are held. A transit-only entry without a local node still points at its call relay.

`get_local_guard` preserves the existing readable predicate string and also returns bounded typed path alternatives.
Each alternative is a conjunction of exact SSA comparison atoms selected by distinct CFG edge occurrences; separate
alternatives remain disjunctive. The established `complete` flag continues to describe the readable guard expression;
`typed_alternatives_complete` reports whether every path predicate is represented by exact typed atoms, while
`typed_route_coverage_complete` separately reports whether the CFG path set was fully enumerated. This distinction lets
context filtering use an exact tag atom that is a necessary condition on a route even when another compound predicate
on that same route is unsupported; it may exclude a context only when all route pairs contradict and neither side has
an omitted or widened route. Unsupported provider predicates remain route-local uncertainty, and loop widening or
path-budget exhaustion clears route coverage. Identical immutable alternatives are shared by operations in one basic
block to keep the local graph footprint bounded.

Effective input-use summaries visit the installed call graph with a finite monotone worklist. A revisited function
does not create a new existential may-use fact, while missing bodies, residual targets, incomplete CFGs, and budgets
remain `Unknown`. Register-preservation summaries use a finite descending worklist over reachable call targets, so
recursive components without a clobber converge to preservation while one clobber invalidates its callers; completed
facts use a bounded cache keyed by the transitive graph and target revision closure. Value-specific return and memory
effect queries use bounded recursive expansion rather than a general register-value/MemorySSA summary lattice. The
value-resolution cache fingerprints semantic memory ranges with their activation owner and optional offset presence;
it also distinguishes a missing symbolic memory offset from an explicit zero. Otherwise identical ranges cannot reuse
results whose activation or address precision differs. An owner-bound stack range is valid only in its owning root
activation and must stop at an unbound activation boundary. Specialized exceptions are the proven register-return
relay route, the grounded self-recursive return shape, and the iterative no-write memory closure.
Relay
proofs accept small acyclic branch routing before and after one nested call when every entry-to-return route executes
that call, all local effects are full-width copies into unique space, and each post-call edge guard is exactly known.
Pre-call branch conditions can be discharged because they cannot select whether the child call executes; post-call
conditions remain as a disjunction on the returned value, including when several terminal RETURN sites forward it.
Branches that depend on the requested call-result slice, loops, local register writes, memory effects, unresolved
edges, and exceptional transfers stay on the general resolver path. Local shape inspection is capped at 256 combined
block, edge, and operation rows; post-call route derivation has independent 256-work-item and eight-alternative caps.
Guard rendering is bounded to 512 bytes and declines the summary rather than dropping a return-path predicate. The
summary span and log report branch, RETURN-site, route, and proof-work counts.
The iterative return relay route obeys the query's call-depth and visited-state budgets; an incomplete frontier is
not cached as a completed summary, and a later query with a larger budget can still resolve the exact leaf value.
For a requested non-preserved register, call-output resolution inspects the callee's modeled exit states and can
return a nested call's concrete value even when a transit function has no local read or copy of that register; its
slice path uses the transit CALL operation instead of inventing an SSA definition. Unwritten or uncertain exit paths
remain explicit unknown alternatives.
Context searches map object storage through each caller, conjoin path guards,
filter definite same-field equality/inequality contradictions from typed SSA guard atoms, and retain `Unknown` when
bindings or route coverage are unresolved. Disjunctive paths remain alternatives, and one contradictory pair cannot
exclude a context if another complete route pair is compatible. Compound boolean expressions are not flattened into
independent facts; known conjunctive tag atoms on their route can still participate conservatively. The service does
not implement a general predicate DAG or SMT solving.

Replacing a function graph invalidates every explicit target overlay owned by its previous call boundaries before
publishing the replacement. Call-site IDs include their owning graph revision, so stale call handles are rejected
after a body edit; direct targets are derived again from the new body.

The implementation uses exact storage-slice equality for register definitions and conservative unknown results for
partial overlaps. Memory resolution follows compact per-access predecessor links, retains guarded store candidates,
resolves constant pointer chains, and can represent byte-addressed fragments from overlapping local or known-callee
writes. Local composition requires bounded exact address ranges; interprocedural composition can additionally rebase
those ranges through full-width COPY and constant pointer offsets at known callsites. A partial fragment map can pass
through a memory-transparent relay so an outer caller can supply preserved bytes; every still-uncovered byte remains
an explicit Unknown until an enclosing state proves it. Dynamic aliases, path-dependent writes, endian-ambiguous scalar
reconstruction, and unknown calls remain explicit uncertainty.
For query-local symbolic aliases, `GlobalDfgQueryPolicy::memory_region_overlay` can attach revision-qualified memory
access coordinates from an upstream analysis. A query may supply the matching `GlobalDfgLocation::semantic_memory_range`;
the resolver can then compose address-ordered fragments across distinct SSA pointer bases when both ranges identify the
same closed, exact region. Different closed regions are excluded, partial overlaps invalidate stale whole-value
definitions, and open or ambiguous target sets remain possible clobbers. The overlay is immutable, keyed by function,
graph revision, and local access ID, and pinned to the Global DFG target snapshot. It is an analysis-session input and
does not mutate installed graphs or shared call-target state. The Class Recovery exporter publishes unambiguous
must-strength absolute-storage and TLS-template coordinates, plus a bounded set of exact owner-bound stack-frame
coordinates whose field accesses belong to their owning functions. Exact static coordinates may also be exported for
recursive functions; they retain the function owner and do not claim that a relative offset uniquely identifies a
runtime activation. Such coordinates are accepted directly only by root queries in the owner function. At each known
call with established caller/callee stack profiles, Global DFG translates an exact owner-bound address into the
callee's entry-SP coordinate and attaches a query-local `GlobalDfgStackActivationBinding` containing the complete
owner-to-current call path. Normal CALLs include the configured return-address width; tail transfers do not. The
binding is resolver-created, excluded from installed graphs and persisted overlays, and discarded at public query
entry points. Static overlay rows remain activation-agnostic; nested stack alias checks use the translated physical
stack coordinate and retain `stack_frame_activation_context_unavailable` when any call target, stack transform, or
address proof is incomplete. This is not a runtime stack token or a complete recursive memory-state solution:
recursive history, opaque effects, and unsupported routes can still leave a query partial. The overlay caps stack rows
at 65,536 and reports omissions. Affine-array, dynamic, cross-function-projected, and context-conflicting rows remain
omitted; recursive static coordinates can be retained when each access is exact, while semantic alias conclusions
across possible activations remain conservative.
The focused Global DFG contract tests also distinguish a strong partial write (the exact written bytes replace older
bytes while untouched fragments survive), a weak may-alias write (Unknown and the pre-write value remain separate
alternatives), and strong-fragment composition across direct and nested exact-rebase call boundaries. Class Recovery's
resolver integration tests cover recursive one-hop isolation and two-hop A-to-B-to-C stack-address translation with
different frame sizes and both return-address pushes. These fixtures do not establish runtime frame handles, general
interprocedural alias analysis, or complete MemorySSA epochs.
The guarded-diamond case also replays a two-path memory query with semantic region coordinates and confirms that each
branch's value retains its own predicate instead of becoming one unconditional write.
Grounded recursive-memory SCC summaries also support exact symbolic object-relative ranges when every member proves
the same ABI entry-pointer identity. An additional nonvolatile STORE is ignored only after its actual SSA address is
normalized to that same entry pointer and checked byte intervals prove it disjoint from the query. For a bounded query
of at most 256 bytes, ordered same-guard STORE fragments can compose a complete range when each source is either an
exact-width constant or a pure SSA expression proven in the entry block before its first control transfer or call. The
expression proof follows only earlier same-block definitions and grounded register/constant leaves; memory reads,
PHIs, call results, post-call definitions, trapping or unknown effects, volatile/atomic operations, and incomplete
coverage reject the composition. A composed range is represented as `memory_result` with exact byte mappings and STORE provenance; it
does not imply scalar copy identity or byte order. Changed pointer roots, overlapping writes with incompatible guards,
arithmetic overflow, volatile/atomic access, or unresolved memory effects stay on the conservative resolver path; finite
recursive effects still retain the unbounded-recursion Unknown frontier. The categorized
`MutualRecursiveSymbolicFieldSummaryRequiresStableArgumentAcrossEveryMember` report checks disjoint fields, a partial
overlap, and a split eight-byte query whose high four-byte fragment comes from pre-call `INT_ADD(SUBPIECE(RDX, 0), 1)`.
Normal calls account for the configured return-address width when mapping a stack slot; tail transfers do not add
another return address. Local guards, caller contexts, and discriminator evidence preserve uncertainty instead of
presenting guesses as exact facts.
Exact current-state discriminator evidence also retains the memory resolver's callsite-guard chain. Nested invocations
remain individually identified when a callee STORE establishes bytes later read by a guarded caller. Each hop carries
an exact full-width memory-base substitution when Global DFG proves the same pointer value at caller and callee ports;
this preserves routes through transit-only functions that have no local SSA entry node for a forwarded ABI argument.
Class Recovery also retains any canonical call-argument relation rows after relation canonicalization.
Backward slices from caller return effects also treat a recognized terminal tail-transfer block as a modeled function
exit. They resolve the tail target's requested return register and keep the original caller continuation, rather than
dropping the result because the tail block has an external CFG successor instead of an empty successor list.

Backward and forward slices also use an interval index over reachable constant-address LOADs and STOREs from all
installed function graphs. Overlapping accesses connect through a shared global-memory vertex whose address range is
the transitive overlap component; each STORE-to-vertex or vertex-to-LOAD edge retains its exact intersecting bytes.
Consumers can start a slice directly at a `GlobalDfgGlobalMemoryLocation` and walk backward into writers or forward
into readers. Because function execution order is not inferred, these routes remain `May` and retain a
`global_memory_order_unknown` partial frontier. Known direct caller/callee pairs keep their existing matched
call-effect handling, and incomplete CFGs conservatively retain unproven blocks. This supports direct globals and
fixed absolute memory locations, but does not claim alias coverage for symbolic pointers, dynamic addresses, or
arbitrary interprocedural MemorySSA.

The local graph also contains indexed dominators, terminating-path post-dominators, dominance frontiers, and
edge-specific control dependencies. A loop or incomplete CFG marks post-dominance incomplete rather than treating
diverging paths as normal exits. The scale test builds more than one million combined operation/value nodes in one
function, then installs a second 128-function/127-call chain and measures an indexed effective-input query across it.
Machine-dependent timings, state counts, and memory measurements stay in the build tree outside deterministic goldens.

`save_portable_snapshot` and `load_portable_snapshot` serialize the canonical function inputs and call-target overlays
as schema-versioned JSON. Loading validates and rebuilds into temporary state, then atomically replaces service
indexes; malformed input leaves the published service state intact. The codec preserves optional data byte order so
the same byte-fragment projection is obtained after reload. The codec is a standalone persistence boundary, not
runtime storage integration.

## Current precision limits

This service implements the scoped acceptance gates below; broader binary-lifting requirements remain open:

- Partial-register reads are conservative unknowns unless the machine-effect profile supplies an exact write-slice
  rule. The service models explicit preserve-unwritten-bits and zero-extend-high-bits rules, but no architecture
  adapter currently populates a complete register alias map automatically.
- Stack mapping applies the established call return-address shift and follows exact constant `COPY`, `INT_ADD`, and
  `INT_SUB` SP expressions when incoming `PHI` alternatives agree. It does not interpret arbitrary stack-pointer
  arithmetic, path-dependent SP values, stack realignment, or dynamic-SP expressions. A caller-owned stack-memory
  query can cross a bounded chain of exact direct calls when each hop's unique ABI pointer argument proves the same
  address. A CALLIND hop is also accepted when the pinned target view is exhaustive and each candidate's ABI pointer
  argument independently proves that same address. Candidate effects remain separate under their target guards;
  open indirect sets or candidates without an exact base mapping retain Unknown.
  The caller frame owner is discharged only on the query-local copy after the first exact pointer binding; every
  later hop must independently rebind the memory base, so a pointer-only relay needs no local LOAD or STORE.
  Unresolved pointer arithmetic and stack coordinates without an exact pointer route remain Unknown. Recursive
  activation identity and escaped-object lifetime are not inferred from this route.
- Memory queries do not implement general points-to/alias analysis, symbolic range disambiguation, or arbitrary
  interprocedural MemorySSA. Exact recursive-memory subsets recognize a complete acyclic function with one direct
  self-call or a closed direct-call cycle of two through 16 functions, an independent guarded base return per member,
  and exact constant `STORE` effects in each recursive continuation after optional pure address calculations. The
  single-member self-recursive proof also accepts one exact object-relative query when its base is an ABI argument
  register, resolves to that same `local_entry` at the recursive CALL, and the STORE's normalized base, displacement,
  and width exactly match. The multi-member cycle proof accepts the same symbolic range only when every member and
  its direct target use an identical ABI profile, the queried register is an integer/pointer argument and is
  callee-preserved, and local resolution after each recursive CALL still reaches that member's exact entry value.
  For multi-member symbolic queries up to 256 bytes, one return route may compose multiple nonvolatile, non-atomic
  constant stores when their actual SSA addresses normalize to the same entry pointer, their complete byte coverage
  is exact, and their complete path guards agree. The result retains one source-to-destination byte component per
  surviving store fragment as `memory_result`; it is never reinterpreted as a scalar copy without an explicit byte
  order. Oversized queries retain the prior exact whole-width-store restriction. A reassigned or
  profile-incompatible base fails this proof even when the register spelling and offset match. Guarded singleton
  `MAY` pointer alternatives are accepted only without an unresolved remainder; computed/ambiguous bases remain on
  the conservative path. Finite recursive overwrites remain `MAY` and retain an Unknown cycle frontier.
  Once a symbolic base is substituted across a call boundary, `GlobalDfgLocation::memory_base_is_entry_value` keeps
  that query anchored to the incoming pointer value rather than the register's later contents. Exact local writes are
  revalidated by reducing the complete address SSA through full-width COPY, equal PHIs, constant ADD/SUB, and only
  ABI-proven preserving call effects. A changed or unresolved entry root becomes an explicit may-alias Unknown; it is
  never upgraded because the static register name and byte offset happen to match. The query cache includes this
  entry-value bit so current-register and incoming-object queries cannot reuse one another's result.
  Multi-function proofs preflight aggregate peer body estimates against
  `maximum_recursive_memory_component_peer_body_bytes` (128 MiB by default), then recheck decoded body estimates
  during acquisition; an over-budget proof falls back before peer bodies are pinned.
  Exact pointer chasing follows a bounded, acyclic subset of constant `COPY`/integer
  arithmetic. Partial byte-fragment-to-scalar mapping requires an explicit data byte order; unknown order produces a
  dotted unresolved route. Dynamic selector mappings remain conservative, and unequal-width call-effect ranges
  without a reviewed ABI bit map remain unresolved rather than exact.
- Effective input-use and register-preservation summaries have finite worklists and revision-keyed caches. A shared
  SCC domain for general value-specific register outputs and MemorySSA is still absent, so unsupported recursive
  value/effect queries return explicit Unknown at their depth/cycle boundary. Exact direct CALL/RETURN register relays
  use the iterative matched-continuation summary and are tested at 10,000 functions. Grounded self-recursive and
  multi-function return summaries solve a bounded constant-base identity equation. Multi-function SCC members can
  have several direct calls, including identity-return paths that converge at a shared RETURN; the path-sensitive exit
  resolver enumerates each incoming route before the component solver unions grounded alternatives. Computed operations
  after a recursive call, open or indirect targets, local loops, and other general output SCCs remain on bounded
  fallback. Recursive memory SCCs with other symbolic bases, variable stores, multiple recursive calls, local loops,
  or other transfer shapes remain unsupported. Other recursive call-summary expansion retains its stack-safe ceiling of
  256. Explicit slices can follow
  deeper parent-linked routes. Backward and forward slices pair call frames, but this is not yet a universal
  matched-return engine for every query family. A same-service source-revision regression verifies that replacing one
  recursive component member discards its old return producer from the next fixed point and traversal.
- Context search traverses nested caller chains and filters the tested equality/inequality tag cases. It does not solve
  general Boolean formulas, prove arbitrary memory stability, or compute cyclic contexts to a symbolic fixed point.
- Snapshot reload and a one-million combined-node query benchmark are covered. The benchmark also exercises a
  128-function/127-call chain, but it remains a synthetic focused fixture rather than a broad binary corpus; concurrent
  publication throughput is not measured.
- The report integration cases preserve two demanding fixture shapes from the decompiler suite, but they are portable
  hand-authored Low P-code snapshots rather than compiler-generated binary regressions.

These limits are reflected in `Unknown`/residual query results and in the task execution report. Runtime registration,
RPC endpoints, architecture adapters, compiled-binary corpora, and worker scheduling remain outside this standalone
service task.

## Build and tests

Build and run the focused suite from the repository root with: build.bat global_dfg --test. On MSVC, the service and
aggregate integration-test executable use `/bigobj` because their C++ module object files can exceed the default COFF
section-count limit as graph and recursive-query coverage grows.

The CMake test target is global_dfg_tests; checked-in complete Markdown reports live under semantic subdirectories of
tests/reports/. The report test helper writes generated copies into matching categorized paths in the build tree and
compares their complete text with the repository baselines.
The [simple class-recovery applied example](tests/simple_class_recovery/README.md) demonstrates one client analysis
built on the public graph/query contract. Its code, type records, integration fixtures, telemetry checks, and Markdown
reports are test-only and are not linked into `ReCode::GlobalDfg` or exported by Core contracts.
