# Global DFG Source Modules

The source modules implement a Low P-code-only function graph builder and a read/write-locked project-local service.

- [global_dfg_builder.cppm](global_dfg_builder.cppm) validates and orders the function input, constructs basic blocks
  and exact edge occurrences, snapshots operations, places sparse entries, edge-indexed PHIs and explicitly profiled
  partial-register compositions lazily, traces local input reads back to original entry slices, marks demanded call
  effects, and indexes memory facts and local guards. Exact direct calls to installed all-aliases no-return entries
  receive a separate typed terminal edge; exception routes remain independent, while indirect or ambiguous targets
  preserve normal continuation. A provider-marked terminal instruction with an unsupported flow kind retains an
  `unknown_terminal_transfer` edge and incomplete-CFG telemetry; disconnected decoded blocks stay unknown rather than
  being labeled unreachable. The builder counts these frontiers in a span attribute and emits one aggregate debug
  log. Memory accesses retain volatile and atomic flags. Atomic and volatile accesses stop exact local memory-state
  resolution with distinct incomplete reasons until a concurrency/external-state model is available. The builder
  also computes digest-only source-body coverage and exact contiguous instruction
  ranges before releasing the decoded inputs; missing or partial encodings cannot produce a complete-body digest.
  The service disables per-function stage telemetry when the enclosing batch span already aggregates graph builds;
  single-graph builds retain detailed stage spans and their bounded lifecycle logs.
  Schema-v7 local CFG graphs retain that provenance, while schema-v6 edges retain typed predicates for
  simple SSA comparisons, including operand identities, bit widths, signedness, BOOL_NEGATE, and taken/fallthrough
  polarity; compound or merged conditions stay text-only/unknown rather than being guessed from storage labels.
- [global_dfg_service.cppm](global_dfg_service.cppm) publishes immutable local graphs individually or in an atomic
  batch with one cross-function index refresh. It uses the complete function catalog for direct no-return calls and
  rebuilds indexed direct callers when a target's no-return proof changes or disappears. Batch spans classify empty no-ops as `ok` and add the bounded
  `recode.global_dfg.batch_result=empty` attribute; successful non-empty publication uses `published`. The service
  stores versioned external and
  analysis-owned call-target sets, maintains reverse caller indexes, and implements register, stack, memory, summary, slice, context, and
  discriminator queries. Stack queries can normalize real Low P-code SP-relative LOAD/STORE addresses. Effective
  input summaries use a cached iterative SCC index for the installed call graph, then discover only call edges that
  carry the queried entry value. A 0-1 worklist charges call-depth only when that value crosses between structural
  SCCs, so recursive components converge without making long acyclic relays unbounded; unresolved targets and
  exhausted shared work budgets remain Unknown. Call-input filtering and preserved-register value flow consult compact
  target ABI range metadata, so they do not reload a cold target merely to classify argument, return, or preserved
  registers. Forward slices retain
  complete positive summaries in their
  target-pinned checkpoint, so a long relay does not rescan every remaining suffix. Cache reuse is counted in
  `GlobalDfgSliceResult::summary_cache_hits` and included in cursor byte accounting. The builder folds bounded nested constant `INT_ADD`/`INT_SUB`
  address expressions into one symbolic base and signed displacement, so routes such as `p + 0x20 - 4` match
  `p + 0x1c` without conflating distinct dynamic bases. At CFG joins it carries that coordinate through a PHI only
  when every incoming edge normalizes to the same base and displacement; cyclic or differing address alternatives
  remain opaque. Register-preservation summaries use a descending worklist over the
  reachable call graph, with bounded cache entries keyed by transitive graph and target revisions; recursive cycles
  converge unless a member writes the queried storage. Call-output memory queries also use a separate bounded
  no-write fixed point over the reachable call closure, keyed by P-code memory space and graph/target revisions; a
  complete recursive SCC with no local writes or unknown effects can preserve caller memory without recursive exit
  expansion. Any store in the queried space, volatile access, unresolved target, incomplete CFG, non-returning
  target, or opaque effect keeps the conservative resolver path. Value-specific output and other MemorySSA queries
  still use bounded recursive resolution, except exact CALL/RETURN register relays with optional unguarded
  full-width COPY reads into unique temporaries; those temporary reads cannot write the queried return slice or
  determine the RETURN target and their accepted count is recorded in the summary span/log. Grounded recursive
  constant-base return components also admit exact closed singleton CALLIND edges from the pinned target view;
  open or multi-target edges and computed return transforms retain the bounded resolver's Unknown frontier.
  Global slices preserve storage/call/guard context and return typed dependency edges. Materialized and paged
  slice worklists probe the body directory without I/O, release the graph-state lock for exact cold-body reloads,
  and revalidate the target epoch before emitting further relations. A changed epoch returns a partial
  `stale_target_snapshot` prefix and warning instead of mixing graph snapshots; successful cold reloads completed
  outside the lock are counted on the query span, even if subsequent snapshot validation rejects one. Synthetic
  absolute-memory roots use the global access index directly without a placeholder function body. Input-summary roots
  reuse the pinned body, and transit-summary callees use the same lock handoff. Transparent value-flow uses the same
  lock release and epoch revalidation for root, cross-function value, operation-witness, and call-owner bodies; it
  drops partial transitions if a publication changes the target snapshot during reload. Public tail-stack call-input
  expansion also reloads cold incoming callers outside the lock and rejects a changed target epoch. Public value and
  call-input/output resolvers propagate the same handoff through memory-preservation worklists, callee memory effects,
  return relays, and exit-state queries. Transparent value-flow now propagates the active lock through nested slice
  input, memory, and exit resolvers and its reverse caller LOAD resolver; its cold nested writer reload is covered by a
  blocked-store regression. Recursive-return SCC proof-member walks and summary paths without an active public-query
  lock still need review and remain follow-up work. Its
  `backward_value_flow` and `forward_value_flow` queries additionally propagate selected bit intervals through
  reviewed P-code transfer rules, range-projected memory components, and resolver-proven call argument/return links.
  They keep arithmetic influence separate from bit equality, preserve P-code/memory/call witnesses, and use the
  explicit function-input data byte order for partial memory-fragment projections; absent layout facts remain
  unresolved. Unequal-width call effects stay unresolved without an explicit ABI bit-range rule. Nested
context queries carry object bindings and typed tag predicates across caller edges without cloning local graphs.
Exact current-state memory alternatives also retain full-width caller/callee memory-base substitutions per resolved
target, allowing downstream clients to follow a forwarded object through a transit-only ABI entry with no local SSA
node. A leaf body with exact normalized memory-access bases uses those concrete bases first; broad ABI pointer-port
fallback is reserved for transit calls or bodies without a normalized memory base. This avoids treating an unused
argument that aliases the queried root at another displacement as a second writer location. Ambiguous target or
pointer-port mappings stay absent and leave the route incomplete.
  They preserve CFG path alternatives and distinguish complete route coverage from untyped compound predicates, so
  known necessary tag atoms can filter a contradiction without parsing guard display strings. The batch slice APIs
  seed several roots into one call-context-aware worklist and deduplicate shared states without merging distinct
  guards, parent-linked route IDs, or relay anchors. Slice results retain exact invocation routes in a compact
  result-local context table and preserve compatibility call-chain vectors only up to the configured cap; nested
  recursive call-summary expansion has a stack-safe maximum depth of 256. `value_flow_page` pauses and resumes the
  contextual bit-range worklist at a caller-selected state budget, returning accumulated nodes, semantic transitions,
  and frontiers in bounded output pages. Its cache estimates retained pending states, visited keys, LOAD resolutions,
  raw-slice evidence, and accumulated transitions; cursors reject replay, foreign services, direction changes, and
  changed source graph revisions. Sessions retain no graph-body handles and can be released early. The materialized
  range-flow APIs remain available for one-shot callers. The service also exposes a revision-pinned digest-only
  machine-data inventory: each region has an exact-byte digest and a second digest with validated relocation slots
  zero-filled, while canonical relocation records preserve place, width, formula, target, and addend. Inventory
  queries never return raw region bytes and report bounded counts in telemetry.
- [global_dfg_snapshot_codec.cppm](global_dfg_snapshot_codec.cppm) owns schema-versioned JSON encoding and decoding
  for portable source snapshots, call-target overlays, and mapped machine data/relocations; it serializes canonical
  Low P-code inputs and image facts, then rebuilds derived graph IDs and alias-safe no-return caller edges for direct
  calls and exact constant-target `CALLIND` operations on load. Computed indirect targets remain conservative. Schema v6
  persists typed exceptional/no-return successor tags, digest-only source-body provenance, and atomic-access
  annotations without raw instruction bytes; the decoder also accepts schema-v1/v2/v3/v4/v5/v6 snapshots, defaults
  their untagged routes to normal and missing atomic facts to false, and leaves
  their unavailable source-byte provenance explicitly absent.
- [global_dfg_function_body_store.cppm](global_dfg_function_body_store.cppm) implements the injected filesystem
  store for immutable checksummed per-function records. It requires an explicit root path, validates locator shape,
  bounds reads/writes, publishes through same-directory rename, and exposes lifecycle spans. Installed graph publication
  persists each canonical input before publication, and evicted bodies reload from the exact stored revision. A
  store-backed service keeps only compact returnability facts and record locators instead of duplicating all Low
  P-code inputs; direct callers are rebuilt from checked records when no-return metadata changes. Portable snapshots
  capture locators and body metadata under the graph-state lock, then read and validate those immutable records after
  releasing that lock. Without a configured store the service retains its compatibility source-input catalog. Old
  immutable records are not deleted by one service because repositories may be shared; repository-wide collection
  remains an open boundary.
- [global_dfg_service.cppm](global_dfg_service.cppm) keeps each exact callsite guard attached to a current-memory
  discriminator STORE alternative. Its discriminator-query span reports the aggregate number of retained invocation
  guards without exposing callsite IDs or predicate text.
- The graph service contract is [../../../core/contracts/global_dfg.cppm](../../../core/contracts/global_dfg.cppm).
- Parent configuration is [../CMakeLists.txt](../CMakeLists.txt); the source files are exported through the
  recode_global_dfg CMake module file set.
- Dependencies are the core domain/contracts, runtime telemetry API, project standard module target, and the existing
  vcpkg `nlohmann-json` package. The service has no direct decompiler link or Ghidra native pointer dependency.
- Focused tests and report generation are in [../tests/README.md](../tests/README.md).

Every source module begins with an in-file purpose comment and keeps its public and private declarations documented
near the code that owns each behavior.
