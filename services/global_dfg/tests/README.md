# Global DFG Tests

This directory contains contract tests for sparse local graphs, CFG edge identity, SSA values, conservative effects,
late target links, profile-driven partial-register composition, stack-boundary conservatism, byte-addressed memory
fragments, contextual tag filtering, persistence, scale, telemetry, and report output.
Per-function raw DFG Mermaid rendering can be capped for dense stress fixtures while keeping the full Low P-code,
operation, and SSA tables; selected traversal diagrams then show bounded, reviewable dependency paths. The cap is
opt-in per report function, so existing reports retain their complete local DFG diagrams by default.
`GlobalDfgLocalGraph.CapturesSourceBodyContentAndCoverage` additionally verifies relocation-stable, digest-only
instruction-byte provenance, exact contiguous ranges, and explicit missing/partial encoding coverage.
`GlobalDfgSnapshot.EncodesIndependentFunctionBodyRecords` verifies a deterministic, bounded, checksummed per-function
source-input record can reload one graph revision and source-byte manifest without a whole-program snapshot or raw
instruction bytes, and rejects checksum corruption before rebuilding.
`GlobalDfgBodyStore.PersistsImmutableBoundedRecords` verifies filesystem persistence across store instances,
idempotent writes, locator conflict rejection, path-safe locators, idempotent erasure, and bounded repository spans.
`GlobalDfgServiceBodyStore.PersistsPublishedRevisionsAndReloadsCanonicalInputs` verifies service publication stores
the exact graph revision before exposure, portable reload reuses its record, replacements get new immutable records,
storage failure prevents publication, and removal from one service leaves artifacts available to other repository
consumers. `GlobalDfgServiceBodyStore.RebuildsNoReturnDependentsWithoutRetainingInputs` verifies a store-backed,
zero-cache service rebuilds direct callers from persisted inputs as no-return metadata is added, changed, and removed.
`GlobalDfgServiceBodyResidency.ZeroBudgetReloadsRevisionAndInventoryDoesNotLoadBodies` checks that a zero
body budget reloads the same graph IDs for both compatibility handles and explicit leases while paged inventory
remains body-free. `ByteBudgetEvictsAndReloadsExactOlderRevision` calibrates equal-shaped bodies, verifies unpinned
LRU eviction under a one-body budget, and checks reconstruction from the exact stored revision without a retained
Low P-code fallback. No-store compatibility instances still retain canonical inputs; repository-wide stale-record
collection remains open. `GlobalDfgInventory.ProjectionLeaseCanReleaseDirectoryCacheReference` verifies that a
projection-oriented lease can drop the directory's cache ownership without invalidating a live graph handle, and
that the resulting cache residency is visible in the lease span.
`GlobalDfgServiceBodyResidency.CallSiteAndLocalQueryReloadDoNotHoldGraphStateLock` parks a call-site snapshot in a
blocking body store while local input-summary queries, metadata inventory, an address-target update, and publication
run; the test proves body acquisition does not retain the global state or publication lock and that the exact graph
revision is returned afterward.

- [BOUNDARY_INTEGRATION_TEST_PLAN.md](BOUNDARY_INTEGRATION_TEST_PLAN.md) proposes ten additional realistic boundary
  scenarios, with priorities, distinct coverage gaps, semantic/traversal assertions, and report requirements.
  It distinguishes confirmed test coverage from source-level risk hypotheses and documented precision limits.
- [SIMD and packed-bit flow plan](../review/2026-10-15_19-40-57_simd-bit-range-flow-plan.md) records the design
  basis for sparse range transfers and the broader acceptance matrix. The current first implementation slice covers
  little- and big-endian wide STORE/narrow LOAD projections, an unknown-byte-order barrier, a second XMM lane,
  unaligned 3-bit/7-bit fields, masks, shifts, addition, SUBPIECE, PIECE, zero extension, and graph-only range
  traversal, plus a range-preserving argument/return path through one direct call. The remaining proposed
  multi-call/path-correlation, decoder-shaped contained-unique, overlapping-memory, and recursive-range cases are
  still follow-up coverage rather than proven support.
- [CMakeLists.txt](CMakeLists.txt) creates global_dfg_tests, links the service and GoogleTest, and supplies separate
  generated and checked-in report roots for the ordinary suite and applied examples.
- [global_dfg_tests.cppm](global_dfg_tests.cppm) covers the portable core contract and service/query behaviors.
  Focused cases cover body-edit target-overlay invalidation, pointer chasing, caller/callee overlap fragments, input
  May/Must transfer, SP-relative stack memory, call-effect barriers, recursive input and preservation-summary
  convergence, nested signed pointer-offset normalization, nested and compound-negation tag compatibility,
  dominance/control dependence, and malformed persistence rollback. The semantic-region overlay regression binds two
  stores with distinct SSA pointer bases to one exact region and proves four-byte fragment composition, closed-region
  exclusion, open-target may-clobber retention, stale-snapshot rejection, malformed-width rejection, and overlay epoch
  telemetry. Companion cases verify that exact partial writes replace only their byte lanes, a weak may-alias write
  keeps both the unresolved clobber and old-value route, and interprocedural caller/callee stores compose through one
  revision-pinned overlay. `GlobalDfgMemory.DiamondJoinRetainsBothGuardedStores` runs the same two-path memory query
  with semantic region coordinates and requires both values to retain their distinct CFG predicates.
  `GlobalDfgMemory.RecursiveNoWriteSccPreservesCallerMemoryAndWriterRemainsUnknown` also replaces a member body in
  an already cached no-write SCC with a reachable STORE and requires the graph-revision dependency signature to
  invalidate the prior preservation result before separately checking call-target mutation.
  `GlobalDfgLowPcodeReports.ExactExternalNoWriteContractPreservesMemoryHistory` proves the uncontracted direct call
  remains an Unknown clobber, then supplies an exact target in a pinned memory overlay and requires the prior STORE
  to become the complete MUST result without changing the installed graph. Its reviewed graph report is stored under
  [reports/memory/](reports/memory/). `GlobalDfgLowPcodeReports.VolatileAndAtomicLoadsRemainMemoryTraversalBarriers`
  separately verifies that volatile and atomic LOADs remain explicit backward-traversal frontiers even when a known
  STORE precedes them and no unknown call is present; its paired graph report records both reasons.
  `GlobalDfgLocalGraph.ExceptionalCallSuccessorIsTypedAndPreservesNormalContinuation`
  checks that provider-supplied exceptional routes are separately typed from implicit normal call returns, round-trip
  through schema-v6 snapshots, and default to normal when an older snapshot lacks the new tag. Its companion
  `GlobalDfgLocalGraph.KnownDirectNoReturnTargetRebuildsCallersAndRestoresUnknownContinuation` checks incremental
  publication, no-return state changes, removal, a typed no-return edge, and telemetry; `BatchNoReturnTargetsAreOrderIndependentAndAliasConservative`
  checks complete-catalog batch building, portable reload, and a returning alias that must keep continuation open.
  `KnownNoReturnCallRetainsExceptionalHandlerWithoutNormalContinuation` also requires aggregate batch telemetry to
  count its separately typed exceptional and terminal no-return edges; target-driven caller rebuilds report the
  rebuilt no-return edge count on the enclosing `build_function` span, where per-function stage spans are suppressed.
  Context tests distinguish incomplete predicate
  interpretation from missing CFG route coverage: known tag atoms on an enumerated path can reject an incompatible
  caller, while an untyped disjunction remains Unknown. The scale case builds more than one million combined
  operation/value nodes, then queries
  across a separate 128-function/127-call chain; it writes nondeterministic timing/counter data to
  `build/test-reports/global_dfg/MillionNodeIndexedQueries.performance.md`.
  Batch graph publication is covered by the class-recovery 10,000-function relay case; it publishes all bodies before
  one cross-function index refresh, checks direct-target resolution independently of batch input order, and asserts
  that the build emits one aggregate span instead of per-function stage telemetry.
  `GlobalDfgBatchPublication.PublishesInInputOrderAndIndexesTargetsAtomically` also checks that batches emit one
  aggregate telemetry span and no per-function stage spans, while `GlobalDfgTelemetry.BuildEmitsStageSpansAndCounts`
  preserves detailed spans for an individual `build_function` call.
  That relay also runs a 10,000-function forward DFG slice, confirms the leaf LOAD is reached, reconstructs the full
  9,999-call route through result-local context IDs, and checks the compatibility chain is omitted past its cap.
  `GlobalDfgCallBoundary.ForwardSliceRetainsDistinctCompactRouteIds` verifies two invocations of the same static
  callee retain separate context edges after edge deduplication and checks the route-count telemetry attributes.
  `GlobalDfgSlice.BatchBackwardRootsShareCommonDependencyStates` additionally compares batched backward and forward
  traversals with the union of single-root results, requires fewer visited states where dependency cones overlap, and
  checks the batch spans expose root and work counters. `GlobalDfgSlicePage.*` covers real worklist continuation,
  page-union equivalence with the materialized slice, parent-linked call-context reconstruction across A→B→C,
  replay/foreign/direction/snapshot rejection, explicit release, LRU eviction, malformed page limits, disabled and
  undersized retention, and telemetry attributes for bounded work. `DisabledCursorFrontierDoesNotReloadImplicitEntryBody`
  blocks the next cold body read and proves that a disabled-cursor diagnostic uses its saved local-entry identity
  without holding up unrelated publication. `DisabledCursorFrontierUsesPinnedCallerEntryIdentity` verifies the
  exact ABI-entry node survives backward caller expansion when cursor retention is disabled.
  `GlobalDfgValueFlowPage.PreservesTransitionsAcrossGraphPublication` forces one semantic state per page and verifies
  that SUBPIECE extraction, PIECE recomposition, computed arithmetic support, guards, witnesses, certainty, and call
  routes survive an intervening unrelated graph publication. `RejectsCursorWhenReferencedGraphChanges` checks source
  revision invalidation and malformed work limits; `ReportsPendingRangesWhenCursorRetentionIsDisabled` checks the
  exact selected bits remain explicit when no cursor can be retained. Foreign and altered cursors are also rejected.
  `BoundedCursorCacheExpiresLeastRecentlyUsedSession` verifies session eviction reports an expired cursor instead of
  silently truncating the flow, while `ExplicitReleaseDiscardsRetainedResult` checks early memory release and
  idempotent cleanup.
- `GlobalDfgInventory.PagesMetadataUnderOneRevisionAndRejectsStaleContinuation` checks bounded metadata paging,
  revision pins, and graph-version acquisition. Its companion
  `GlobalDfgInventory.RejectsForeignCursorWhenSourceRevisionsMatch` proves a continuation from a different service
  is rejected even when both service instances have identical graph and image revision counters; telemetry records a
  bounded foreign-cursor outcome without exposing the process-local nonce.
- `GlobalDfgInventory.CompatibilitySnapshotHonorsGraphCountBudget` rejects an oversized function catalog before any
  body read, and `CompatibilitySnapshotHonorsEstimatedBodyByteBudget` rejects an oversized catalog from body-free
  publication estimates before any store read. Both require an empty incomplete result rather than a misleading partial
  inventory, while the snapshot span exposes the configured budgets and bounded manifest/body counts.
- `GlobalDfgCallBoundary.QueryTargetOverlaysAreIsolatedAndRevisionPinned` also binds each candidate view through
  `GlobalDfgQueryTargetEnvironment` and verifies service-instance rejection, compatibility-field coherence, stale
  revision behavior, overlay isolation, and a bounded telemetry attribute for pinned environments.
- `GlobalDfgInventory.BoundedGraphLeasesReleaseOnMoveAndDestruction` verifies that move-only explicit graph leases
  consume one configured permit until destruction, that zero disables them, and that exhaustion is visible in
  bounded telemetry. The permit count limits explicit lease owners only; service-owned graph bodies are independently
  bounded by the byte-budgeted LRU. Public graph owners also share hard handle-count and unique-body-byte limits across
  compatibility, build-result, inventory-snapshot, and lease APIs.
- `GlobalDfgServiceBodyResidency.BodyFreeCallSiteQueriesAndUpdatesDoNotReloadEvictedOwners` blocks a cold
  `resolve_value_at` reload and verifies `resolve_call_input` and `resolve_call_output` join it without holding the
  service state lock; call-site snapshots, target lookup, address-based target updates, metadata inventory, and another
  function's publication also proceed from body-free facts.
- `GlobalDfgServiceBodyResidency.ExactReturnTargetReloadDoesNotHoldQueryLock` blocks the cold body read for one
  exhaustive direct return target and verifies unrelated function publication finishes before the read is released;
  the query retries target selection if that publication advances the snapshot and still returns the callee SSA value.
- `GlobalDfgServiceBodyResidency.RecursiveReturnProofMemberReloadDoesNotHoldQueryLock` pins a two-member grounded
  return-SCC root while its recursive peer is cold, blocks that peer's proof-body reload, and proves an unrelated
  publication finishes before the read is released. It checks the partial fixed-point query reports a typed snapshot
  conflict and that every observed reload span marks the service lock released.
- `GlobalDfgServiceBodyResidency.RecursiveReturnComponentHonorsAggregatePeerBodyByteBudget` uses a deliberately
  tiny SCC peer-body budget to check metadata preflight rejects the grounded proof before acquiring a cold peer. The
  captured solver span must report the two-member component, estimated over-budget bytes, and zero peer acquisitions;
  the enclosing query remains available to its conservative fallback.
- `GlobalDfgServiceBodyResidency.ReturnRelayLeafReloadDoesNotHoldQueryLock` follows an exact return relay to a cold
  leaf, lets relay recognition load and release that leaf once, then blocks the general fallback's second leaf read.
  Unrelated publication must finish before release, and the changed query epoch must yield a typed conflict with both
  reload spans marked as lock-released.
- `GlobalDfgServiceBodyResidency.SlicePositiveSummaryCacheSeedingUsesBodyFreeCallerFacts` places two callers in the
  target's reverse call closure, then slices through only one caller under a zero-byte graph cache. The body-store
  wrapper maps opaque locators back to function identities and proves positive summary cache seeding does not reload
  the unrelated caller just to obtain its key and graph revision; every selected body reload must still report that
  the service lock is released.
- `GlobalDfgServiceBodyResidency.ContextualAccessRootAndCallerReloadOutsideServiceLock` separately blocks a cold
  contextual-access root and its reverse-indexed caller. An unrelated graph publication must complete during each
  body-store wait; after release, the query returns a typed conflict instead of combining the earlier graph snapshot
  with newer call-site facts. A fresh query still returns the expected caller context and reload spans confirm the
  service lock was released.
- `GlobalDfgServiceBodyResidency.DiscriminatorCallerReloadRunsOutsideServiceLock` pins a target's local field graph,
  then blocks discriminator analysis while it reloads the guarded caller that supplies the object tag. Concurrent
  publication must complete before release; the query reports incomplete evidence for that changed epoch, and a fresh
  analysis recovers the same-object tag proof with every reload marked as service-lock released.
- `GlobalDfgServiceBodyResidency.InventorySnapshotReloadIsUnlockedAndExternalPinsAreAccounted` blocks a cold body
  reload while concurrently publishing another function. It verifies publication proceeds without the service lock,
  the compatibility snapshot retries into one coherent revision, and its span reports active exported pin owners and
  deduplicated pinned graph bytes; releasing the snapshot then reduces those counters.
- `GlobalDfgServiceBodyResidency.ExternalGraphHandleBudgetRejectsUntilRelease` configures one external owner slot,
  checks a second compatibility handle and a full inventory snapshot are rejected without exposing extra bodies, and
  verifies releasing the first handle makes the slot available again.
- `GlobalDfgServiceBodyResidency.ExternalGraphByteBudgetRejectsBuildBeforePublication` sets the body-pin byte cap below
  one graph's estimate and verifies the build returns `resource_unavailable` before publishing the graph.
- `GlobalDfgServiceBodyResidency.ExternalGraphHandleBudgetRejectsBatchBeforePublication` lets one staged result fit a
  one-owner cap, then verifies failure to reserve the next result releases the reservation prefix and publishes
  neither function.
- `GlobalDfgServiceBodyResidency.MemoryEffectCalleeReloadRunsOutsideServiceLock` reads a memory location after a
  direct CALL whose cold callee writes that location. It checks the stable result retains callee STORE provenance,
  blocks a later exact body reload while unrelated publication completes, then requires a conflict instead of mixing
  target snapshots; reload telemetry must report that the service lock was released.
- `GlobalDfgServiceBodyResidency.MultiTargetMemoryAndReturnEffectsReloadOutsideServiceLock` replaces one direct
  call's target set with two exhaustive writer candidates. Separate barriers block the second cold body read in both
  memory-effect and `resolve_call_output` queries; each time, unrelated publication must finish before release and the
  in-flight query must reject its mixed target epoch. Fresh queries retain each candidate's own guard, STORE
  provenance, and exact RAX return route.
- `GlobalDfgServiceBodyResidency.CallInputConventionFilterUsesBodyFreeTargetMetadata` drops a target body under a
  zero-byte cache and asks for a register excluded by its ABI profile; the resolver returns the explicit unresolved
  convention result without reading the cold body store.
- `GlobalDfgServiceBodyResidency.TailInputCallerReloadRunsOutsideServiceLock` follows a stack input through a tail
  transfer and an incoming caller, then blocks that caller's cold reload while an unrelated publication completes.
  The query rejects the changed target epoch instead of combining caller facts from different snapshots.
- `GlobalDfgServiceBodyResidency.PreservedValueFlowReloadsColdBodiesOutsideServiceLock` starts transparent forward
  flow at a pre-call register definition, verifies an exact ABI-preserved mapping reaches its call-effect value, and
  then blocks a cold body reload while unrelated publication proceeds. The traversal discards its partial result when
  that publication changes the target snapshot.
- `GlobalDfgServiceBodyResidency.ValueFlowMemoryConsumersReloadNestedWritersOutsideServiceLock` starts value flow in
  a function with an incoming caller whose LOAD observes a store through a nested callee. It blocks that cold nested
  writer reload, verifies unrelated publication can complete, and requires stale-snapshot handling with every reload
  span marked as running outside the service lock.
- `GlobalDfgServiceBodyResidency.CallComponentIndexDoesNotReloadUnrelatedBodies` builds an unrelated two-function
  recursive component under a zero-byte graph cache, then verifies an input query reloads only its requested root while
  the SCC index still reports the complete body-free function and call-edge inventory.
- `GlobalDfgServiceBodyResidency.EffectiveInputRootReloadDoesNotHoldQueryLock` blocks a cold
  `effective_may_read_input` root reload and proves unrelated publication completes before the store read is released;
  the summary then uses the pinned root revision without rereading it.
- `GlobalDfgServiceBodyResidency.EffectiveInputCalleeReloadDoesNotHoldQueryLock` blocks a transit-callee reload,
  proves unrelated publication can advance the target epoch, then checks the summary retries against that new snapshot
  and retains the callee's local input-read proof. It also verifies an explicitly pinned target epoch is rejected as
  stale when publication happens during a later cold-callee read.
- `GlobalDfgServiceBodyResidency.EffectiveInputBoundaryResolverReloadDoesNotHoldQueryLock` uses consecutive calls where
  the second boundary reads the first callee's RAX return. Its cold return-body read must release the service lock,
  allow unrelated publication to finish, and trigger a coherent effective-summary retry.
- `GlobalDfgServiceBodyResidency.StackArgumentCalleeReloadDoesNotHoldQueryLock` resolves a consumer's fifth stack
  argument after an earlier direct call. The established caller profile marks RSP preserved, so affine frame
  evaluation follows the earlier call effect and reloads its cold callee; concurrent publication must complete while
  that read is blocked, the query must reject the changed target epoch, and the reload span must report an unlocked
  service state.
- `GlobalDfgServiceBodyResidency.SliceRootReloadDoesNotHoldQueryLock` blocks a cold slice-root body acquisition,
  verifies a concurrent graph publication completes, and requires the old traversal to stop with an explicit stale
  snapshot frontier. A fresh slice then proves the exact entry-to-copy edge remains available, and a zero-cache
  resumable slice exhausts the same graph across cold-body pages while span telemetry reports each acquisition.
- `GlobalDfgServiceBodyResidency.GlobalMemoryOriginDoesNotLoadSyntheticHostBody` starts forward, backward, and paged
  slices at an absolute global-memory range absent from all installed function accesses. It verifies the synthetic root
  is returned with no edges, no incomplete frontier, and no arbitrary function-body reads.
- [global_dfg_integration_tests.cppm](global_dfg_integration_tests.cppm) adapts the irreducible-loop and overlapping-
  subregister Low P-code fixtures from the decompiler integration suite and adds a three-function transit case, an
  indirect CALL whose externally supplied instruction-address overlay fans into two candidate functions before or
  after their bodies are installed, checks its argument/return DFG traversals, target snapshot persistence, and
  report-level call-graph fan-out. Other cases include an edge-indexed PHI diamond, a three-function transitive RAX
  return-value chain, adjacent calls that implicitly pass
  one callee's RAX return into the next callee and increment it, mixed XMM0_Da/EAX returns preserved through an
  empty callee and combined by the caller, an A -> B -> C -> A recursive call
  cycle with one RCX parameter, a zero-value termination branch, a returned RAX value, and bounded two-way traversal,
  and a six-argument Microsoft x64 `__fastcall` call with a floating-point second argument,
  SP-relative caller STOREs, callee LOADs for its two outgoing stack arguments, and an observed XMM0 return through
  the call-effect boundary. That fixture applies the convention as a service-wide default, renders the exact
  positional GP/scalar-XMM argument and stack map plus scalar/vector XMM0 return classes. It checks that a callee RBX
  read stays unbound, a body-local RDX write is not surfaced as a return value, and a malformed XMM6 clobber does not break
  preserved-state resolution. Two focused policy cases verify that a
  per-function profile overrides the global default and survives portable snapshot reload, while the absent-profile
  path retains broad register input/output resolution. The XMM memory round-trip case loads one 16-byte vector, updates only its four-byte
  `XMM0_Db` lane at byte offset `0x4`, composes the original remaining bytes through an explicit register-effect
  rule, and stores the resulting 16-byte register to a different memory range; its report traverses the loaded
  vector, changed lane, and composed register in both directions. It also reports a local Entity discriminator split
  into Vehicle and Ped field reads, plus separate Vehicle/Ped callers guarded by distinct `type` values before
  calling one shared Entity function. The latter deliberately builds and renders only the three local graphs; it
  does not aggregate caller discriminator evidence or infer a class family. Each report test hard-codes a commented
  C source sketch beside its Low P-code fixture so reports can explain the behavior in familiar terms. These sketches are explanatory
  only; graph inputs are rebuilt as portable service fixtures and do not depend on decompiler state or recovered
  type metadata. Every integration report also starts a backward and forward slice from a selected data value and
  follows all returned alternatives. The parameter transit case renders both A-to-C and C-to-A traversals through
  B's virtual register entry; the RAX return case starts at A's real call-effect value, traversing backward to C's
  definition and forward to A's post-call use. B contains only CALL and RETURN, so its return-register state is
  resolved from the child callee exit and its CALL operation appears as the visible transit relay instead of an
  artificial self-copy. The recursive case verifies that the exact base-case RAX producer survives alongside an
  Unknown alternative at the recursive cycle boundary, and that mid-cycle RCX and RAX values traverse the parameter
  cycle and returned value in both directions with explicit bounded frontiers. A two-member mutually recursive
  computed-return case checks independent base producers plus symbolic `INT_ADD` outputs, exact matched call-site
  provenance, raw-reference parity, and traversal through both members. A bounded component summary is accepted only
  for a complete acyclic member CFG whose recursive routes perform a straight-line chain of full-width literal
  `INT_ADD`/`INT_SUB` operations rooted in that exact call result, with an independent literal-copy base in the SCC.
  Each next operation must consume the exact SSA output of the preceding transform; every operation remains represented
  by its original output and provenance. `MutualRecursiveComputedReturnsWithoutBaseRemainUngrounded` checks the negative
  case: an arithmetic-only A <-> B cycle yields an explicit partial Unknown and cannot ground itself. Their
  [positive report](reports/interprocedural/MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes.md) and
  [negative report](reports/interprocedural/MutualRecursiveComputedReturnsWithoutBaseRemainUngrounded.md) render
  each local CFG/DFG and the returned-value traversals. This narrow result summary does not complete the general
  recursive value/memory lattice. A mixed two-member case also checks one unchanged A-to-B return edge beside
  computed arithmetic edges that close the A <-> B SCC. Its report asserts that B's producer retains the A-call
  predicate as an invocation context while B's own local guard remains separate; simple identity paths are bounded by
  the proof-item budget and an identity-only cycle becomes a partial Unknown frontier. A paired no-base fixture
  keeps the result partial Unknown. See the [grounded mixed report](reports/interprocedural/MixedIdentityAndComputedRecursiveReturnsKeepInvocationContexts.md)
  and [ungrounded mixed report](reports/interprocedural/MixedIdentityAndComputedRecursiveReturnsWithoutBaseRemainUngrounded.md).
  `MixedRecursiveIdentityCycleReturnKeepsGroundedProducersAndFrontier` adds an A <-> B identity-only cycle alongside
  computed edges. It keeps the four concrete base/computed producers reached on simple paths, adds a guarded Unknown
  at the cycle-closing edge, and marks the result partial until recursive invocation-context widening is implemented.
  Its [cycle-frontier report](reports/interprocedural/MixedRecursiveIdentityCycleReturnKeepsGroundedProducersAndFrontier.md)
  shows the local graphs, retained call predicates, and bounded traversal frontier.
  The fastcall
  case includes both callee entry binding and returned call-effect flow; the diamond and
  loop cases assert that every selected PHI input reaches the backward graph. The global-variable case indexes a
  fixed `ram:0x600000` range across installed function graphs: one eight-byte LOAD fans backward into two overlapping
  STOREs, the second STORE covers only the upper four bytes, and a disjoint STORE is excluded. The local function
  diagrams render a shared-memory vertex next to each absolute LOAD/STORE, and the traversal diagrams connect writer
  operations through one transitive-overlap region to the reader. Both traversal directions retain May certainty and
  exact intersecting byte ranges; an additional pair of traversals starts directly from the shared region node and
  walks into writer or reader functions. The unknown execution-order frontier remains explicit. A matching STORE in
  an unreachable block remains in its local graph but is excluded from the indexed global flow; portable snapshot
  reload is checked to rebuild the same cross-function index.
  The `GlobalDfgReturnRelaySummaries` stress cases compare exact small-chain results with the recursive reference,
  follow a 10,000-function direct CALL/RETURN chain without host-stack growth, query it from two distinct root
  call-sites, and prove that an ungrounded pure relay cycle produces only an explicit Unknown. The iterative shortcut
  accepts a structurally exact CALLIND/RETURN relay while resolving its target set against the pinned query snapshot;
  it also accepts a full-width COPY read into a unique temporary when the return register and RETURN target are
  unchanged, with an explicit copy count on the summary span/log and a recursive-reference differential check. See
  [the focused report](reports/interprocedural/ReturnRelaySummaryAcceptsFullWidthCopyAliases.md).
  Its negative companion rejects partial-width copies, computed aliases and local RAX writes from the shortcut;
  each result remains on the general resolver and is compared field-for-field with the recursive reference. See
  [the fallback report](reports/interprocedural/UnsafeReturnRelayAliasesStayOnGeneralResolver.md).
  `ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition` first proves a full-width temporary-copy relay,
  replaces its body at the same function identity with a local RAX write, and verifies that the unchanged caller
  resolves the new graph revision and no longer emits the stale summary. Its [report](reports/interprocedural/ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition.md)
  shows the post-mutation route and exact producer.
  `ReturnRelayHonorsBudgetsAndDoesNotCachePartialResults` forces both call-depth and visited-state frontiers on an
  exact three-relay route, checks the matching incomplete-reason telemetry, then repeats the same query under the
  default policy and requires the exact leaf output. Its [report](reports/interprocedural/ReturnRelayHonorsBudgetsAndDoesNotCachePartialResults.md)
  shows the call chain and both traversal directions without presenting either bounded frontier as a completed result.
  Target-overlay updates from one exact leaf to two leaves and then two leaves plus a residual unknown target are
  compared with the recursive reference and rendered as call-graph/traversal reports. Exceptional or non-returning
  CFG transfers and tail JMP bodies remain outside the value-only shortcut, with differential fallback coverage for
  explicit exceptional edges and a tail-adjustor case that stays on the tail-aware resolver. A known no-return call
  with an explicit exceptional handler removes its normal continuation but preserves both typed exceptional and
  terminal no-return edges across portable snapshot reload. A guarded branch-return
  leaf behind a transit relay keeps both constant alternatives tied to their distinct RCX == 0 / RCX != 0 paths, and
  its `GuardedBranchReturnsThroughTransitRelay` report visualizes each branch-specific return route. The relay may
  contain bounded acyclic branch routing before or after its nested call when all entry paths execute that call and
  every post-call path reaches a known return. Pre-call predicates that cannot select the call are discharged;
  post-call predicates remain as a disjunction on the result. `SummarizesPostCallDiamondGuards` and
  `SummarizesGuardedMultipleReturnSitesThroughTransitRelay` compare that summary with the recursive reference and
  check both edge guards, exact leaf identity, provenance, and summary-span route counts; the latter generates a
  dedicated CFG/DFG and traversal report. `KeepsReturnDependentPostCallBranchOnReferencePath` ensures a branch on
  the returned RAX value is not summarized before value substitution exists. Branch count, RETURN-site count,
  post-call route count, route work, and inspected local proof rows are exposed as bounded summary span/log attributes.
  `RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` checks a recursive RAM writer with a concrete base
  exit: call-output resolution retains the caller's 0x77 seed and the returning recursive 0x99 store under separate
  guards, while the result remains partial for the unbounded self-call. Its graph-only memory traversal connects
  both writers and the caller's post-call load, with the global execution-order frontier still explicit.
  `RecursiveMemorySummaryPreservesExactDisjointConstantRange` complements it with adjacent four-byte absolute
  intervals: a recursive exact STORE to the second interval preserves the first interval's caller seed, while querying
  the written interval remains partial and retains the concrete STORE. The test checks range-specific cache identity
  and summary-span attributes; its [memory report](reports/memory/RecursiveMemorySummaryPreservesExactDisjointConstantRange.md)
  shows both address-specific traversals and their explicit `global_memory_order_unknown` frontiers. This is exact
  constant-address preservation only; symbolic aliases and may-overlap writes remain conservative.
  `RecursiveSymbolicFieldSummaryRequiresStablePointerArgument` adds one exact object-relative self-recursive field
  case: the ABI pointer register must still resolve to its unique incoming `local_entry` at the recursive CALL, and
  the terminal STORE must match the same normalized base, displacement, and width. A guarded singleton MAY pointer
  value can prove that identity only when no unresolved pointer route remains. Its concrete recursive write remains
  MAY beside the unbounded-cycle Unknown; the paired reassigned-base fixture is rejected by the summary preflight,
  and its report visualizes the accepted field route and the bounded backward traversal. The fixture gives the object
  pointer a test-only ABI slot in callee-preserved RDI, so the post-recursion RDI+8 write does not rely on volatile
  RCX surviving a call. Its backward traversal reconnects the preserved call effect to the persistent RDI entry and
  stops at an explicit recursive `call_depth_budget` frontier.
  `GroundedRecursiveReturnFixedPointUsesTerminalValue` solves a self-recursive `RAX = base_value union RAX` shape
  only when a separate literal or exact full-width COPY-from-constant RETURN exists and every recursive edge is an
  exact direct self-call relay. It
  requires a single base producer, removes only the self-edge frontier, widens activation-local guards to a caller-safe
  May relation, checks the raw-reference result still contains that same producer beside its Unknown cycle frontier,
  and verifies the dedicated summary span. Its
  [interprocedural report](reports/interprocedural/GroundedRecursiveReturnFixedPointUsesTerminalValue.md) renders the
  local CFG/DFGs and both traversal directions. `RecursiveReturnValueTransformRejectsGroundedRelayFixedPoint`
  pairs it with an `INT_ADD` after the recursive call and an independent literal base. The bounded component solver
  now summarizes this one-self-call equation while retaining the computed RAX output and base COPY as separate
  symbolic producers; the exact-relay fixed-point span remains absent. Its
  [interprocedural report](reports/interprocedural/RecursiveReturnValueTransformRejectsGroundedRelayFixedPoint.md)
  shows the computed route, base route, and recursive frontier with report-only traversal depth capped at one call.
  `SingleCallComputedRecursiveReturnWithoutBaseRemainsUnknown` complements it with the same one-self-call computed
  shape but no independent base; it checks that the optimized query retains an Unknown frontier, the raw reference
  produces no constant, and telemetry does not claim a complete symbolic equation. Its
  [interprocedural report](reports/interprocedural/SingleCallComputedRecursiveReturnWithoutBaseRemainsUnknown.md)
  shows the ungrounded cycle and its operation provenance.
  `GroundedMutualRecursiveReturnComponentUsesAllTerminalValues`
  uses the pinned call-component
  index for A -> B -> C -> A, joins three independent RAX constants, compares all producers with
  `recursive_reference`, and checks backward traversal from the caller's return effect reaches every member while
  forward traversal reaches its RAX consumer. Its
  [interprocedural report](reports/interprocedural/GroundedMutualRecursiveReturnComponentUsesAllTerminalValues.md)
  renders the component and both traversal directions. `UngroundedMutualRecursiveReturnComponentRemainsUnknown`
  stages constants before calls that overwrite RAX and verifies a two-function cycle still yields only Unknown; its
  [report](reports/interprocedural/UngroundedMutualRecursiveReturnComponentRemainsUnknown.md) keeps the open cycle
  frontier visible. `GroundedBranchingMutualRecursiveReturnComponentUsesEveryBaseValue` checks a branching A -> B/C -> A
  SCC, verifies its four exact recursive call edges and every finite base producer against `recursive_reference`,
  checks the fixed-point span counters, and traverses backward from the caller's RAX effect to all three sources. Its
  [report](reports/interprocedural/GroundedBranchingMutualRecursiveReturnComponentUsesEveryBaseValue.md) renders the
  branch-specific call graph, local CFGs, and both traversal directions. `GroundedBranchingMutualRecursiveReturnComponentMergesAtSharedReturn`
  verifies that backward exit resolution enumerates the base and both recursive paths at one RETURN, allowing the
  component solver to return A's grounded base as a May value without a false Unknown frontier. Its
  [report](reports/interprocedural/GroundedBranchingMutualRecursiveReturnComponentMergesAtSharedReturn.md) shows the
  merged CFG, fixed-point outcome, and traversal from the caller's RAX effect. GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard
  verifies a singleton self-recursive SCC with two exclusive full-width RAX arithmetic call sites and an independent literal base.
  It compares optimized and recursive-reference producer identities and guards, checks one-member/two-edge telemetry, and
  traverses backward from the caller's RAX effect to all three producers. Its
  [report](reports/interprocedural/GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard.md) caps only the
  presentation traversal at three call frames and 512 states; direct resolver assertions use the default policy.
  This is a bounded branch-selected transform subset. Branches inside a post-call computed expression, local loops,
  open or multi-target indirect edges and general symbolic arithmetic remain unsupported. Exact constant-overwrite
  recursive-memory equations are covered by `RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` for one
  member, `MutualRecursiveMemoryWritesComposeAtTheRootContinuation` for two members, and
  `ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation` for three members. The bounded direct-cycle proof
  follows at most 16 functions, each with one exact call to the next member, a guarded base return, and an exact
  constant overwrite. The reports verify that the caller's entry value and root member's final overwrite survive,
  intermediate stores are excluded, and every cycle call remains in the Unknown frontier provenance. See the
  categorized [two-member](reports/memory/MutualRecursiveMemoryWritesComposeAtTheRootContinuation.md) and
  [three-member](reports/memory/ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation.md) reports. The
  three-member case also constrains `maximum_recursive_memory_component_peer_body_bytes` to one byte and checks the
  body-free preflight returns to conservative resolution with zero peer-body acquisitions. The bounded
  `BranchingRecursiveMemoryCycleKeepsGuardedOverwriteAlternatives` case adds one post-call conditional with two
  terminal exact-store leaves; it checks separate guards and branch/store provenance against the raw resolver, plus
  the unchanged Unknown cycle frontier. The raw exact route remains MUST under each full guard, while the recursive
  summary conservatively weakens its finite alternatives to MAY. Its [branch report](reports/memory/BranchingRecursiveMemoryCycleKeepsGuardedOverwriteAlternatives.md)
  shows the complete A -> B -> A fixture and all three function graphs. Nested branches, joins, memory-preserving
  leaves, branched call SCCs, other symbolic bases, variable or partial stores, local loops, and general recursive
  MemorySSA remain on the conservative resolver path. The negative sibling
  `BranchingRecursiveMemoryCyclePreservesMemoryOnOneLeaf` verifies that a leaf with no STORE prevents equation
  publication and preserves the child B=0xB2 result through the A no-write route; see its
  [fallback report](reports/memory/BranchingRecursiveMemoryCyclePreservesMemoryOnOneLeaf.md).
  `MutualRecursiveSymbolicFieldSummaryRequiresStableArgumentAcrossEveryMember` proves an exact `RDI+8` field through
  a closed A -> B -> A cycle only when both members use the same ABI profile, pass the pointer in the declared
  argument slot, preserve it across CALL, and resolve back to their exact entry value after the call. Its paired
  negative cycle rewrites RDI from another formal and keeps an Unknown remainder. The test also queries the same
  post-STORE point twice: the current RDI value resolves the `0xE1` write, while the original entry-RDI object remains
  Unknown, proving the result cache includes the entry-pointer identity. The address proof follows the post-call
  call-effect only because every known target's ABI preserves RDI, then discovers its RDX root mismatch. Callers seed
  the field so the report shows the incoming 0x77 route, B's final 0xB2 STORE, and exclusion of A's overwritten 0xA1.
  Both stable SCC members also write `object+0`; the recursive equation admits those writes only after normalizing
  their actual SSA addresses to the unchanged entry RDI and proving the four-byte intervals disjoint from `object+8`.
  They also write `object+0x10` and `object+0x14` as adjacent four-byte fragments. The low fragment is constant; the
  high fragment is `INT_ADD(SUBPIECE(RDX, 0), 1)`, computed as a pure SSA chain before the first branch and recursive
  CALL. An eight-byte query over `object+0x10..object+0x18` returns a MAY `memory_result` with two ordered source fragments and
  exact STORE provenance; the report includes backward/forward traversals from the constant and computed source. The
  solver accepts the computed fragment only after proving its definition and every dependency precede control flow,
  use no memory/call/PHI value, cannot trap, and terminate at an entry register or constant; telemetry captures the proof result and
  rejection reason. The fragment summary does not claim a scalar value or infer byte order.
  An eight-byte query spanning `object+4..object+12` remains partial when those four-byte stores cover only part of
  it, and the test rejects a whole-width MUST constant. The reassigned-pointer member cannot borrow the disjointness
  proof because its actual base resolves to RDX.
  Backward and forward DFG traversal reaches the caller pointer entry and both stable and reassigned field STOREs while
  displaying the remaining recursive call-depth and unknown-store-alias frontiers; see the categorized
  [symbolic-cycle report](reports/control_flow/MutualRecursiveSymbolicFieldSummaryRequiresStableArgumentAcrossEveryMember.md).
  `GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance` extends the literal transform subset with
  `INT_MULT`, `INT_OR`, `INT_XOR`, `INT_AND`, `INT_LEFT`, `INT_RIGHT`, and `INT_SRIGHT` on two mutually exclusive
  self-call routes. The shift counts are four-byte constants while RAX is eight bytes wide. It checks the exact final
  producers, every intermediate operation and matched call in provenance, distinct guards, optimized versus
  recursive-reference agreement, and traversal through each route. Its presentation traversal stops after one
  recursive call frame so the cycle frontier stays visible without repeating the same function context many times;
  direct resolver assertions use the default query policy. The categorized
  [bit-vector report](reports/control_flow/GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance.md)
  includes both local graphs and the bounded traversal.
  Exact closed singleton CALLIND edges can participate in the grounded constant-base component proof.
  `ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer` queries a grounded A/B component, replaces B in the
  same service under a new graph revision, and checks that the fixed-point span, result, recursive-reference result,
  and caller-rooted traversal all use the replacement producer. Its
  [report](reports/interprocedural/ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer.md) shows the current
  call graph and terminal paths; assertions compare the pre/post producer identities and reject the stale revision.
  ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent begins with an open A -> B -> C chain, then atomically
  replaces analysis-owned target facts to close C -> A. It checks target-snapshot/SCC-index invalidation, exact finite
  producer agreement with recursive_reference, and removal of only the proved cycle frontier. Its
  [report](reports/interprocedural/ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent.md) renders the final
  three-function cycle and both traversal directions. UngroundedIndirectRecursiveReturnComponentRemainsUnknown is
  the negative counterpart: exact A <-> B CALLIND edges overwrite each member's staged RAX constant, so no
  independent terminal producer exists and the result must remain Unknown. Its
  [report](reports/interprocedural/UngroundedIndirectRecursiveReturnComponentRemainsUnknown.md) shows the unresolved
  cycle frontier and caller-side route. Mixed identity/computed SCCs, unsupported or multi-operation transforms,
  local CFG loops, open or multi-target edges, memory-return equations, and general symbolic arithmetic still use the
  bounded reference path.
- [global_dfg_bit_range_integration_tests.cppm](global_dfg_bit_range_integration_tests.cppm) is a separate integration
  module for operation-transparent range traversal. Its SIMD fixtures cover explicit little- and big-endian mapping
  from a 16-byte XMM STORE to a four-byte lane at offset `+4`, and verify that absent byte-order metadata leaves the
  partial projection unresolved. The packed-field fixture builds a three-bit field beside an unaligned seven-bit
  field, extracts and increments the latter, masks it to width, and writes it back; it checks zero-fill semantics,
  mask pruning, exact shift ranges, computed ADD support, and backward/forward routes. Separate operation fixtures
  validate SUBPIECE extraction, PIECE composition, INT_ZEXT high-bit zero fill, XOR mask inversion, and exact P-code
  INT_NEGATE bit inversion. The
  interprocedural case follows a seven-bit argument through a mask and shift, crosses the RAX return effect, and
  reaches the caller observation while preserving the external input frontier. All scenarios emit categorized,
  graph-only range-flow reports and include focused OTel span-attribute assertions.
  The five `GlobalDfgBoundaryIntegration` cases also generate checked-in reports for guarded alternatives at one
  callsite, explicit versus unspecified EAX/RAX effects, pointer-dereference budget exhaustion, fifth stack-pointer
  transit across A/B/C, and a known access retained beside an unresolved indirect target. Each report includes the
  participating local graphs and bounded DFG traversal diagrams.
- [global_dfg_boundary_integration_tests.cppm](global_dfg_boundary_integration_tests.cppm) adds nine Low P-code
  boundary fixtures: repeated same-callee callsites, unreachable callee exits, pointer-based output parameters,
  conditional return-register preservation, partial AL writes, reused RBP-based fifth-argument slots, adjustor tail
  thunks, loop-carried callee memory updates, and a Windows x64 fastcall structure return into caller-owned stack
  storage. The aggregate-return case uses a hidden RCX result pointer, checks the returned address in RAX, queries
  all three callee-written Ped fields, and confirms that the caller materializes and reads the stack-local value.
  Each fixture asserts resolver behavior and emits CFG/DFG and two-way traversal diagrams.
- `GlobalDfgMemory.ExactStackAddressCallTranslationKeepsCallsiteOffsetsSeparate` verifies bounded exact address
  rebasing through full-width COPY and constant displacement: two caller `RSP`-relative objects at `+0x100` and
  `+0x200` pass through separate calls to one `RCX`-based writer at `+4`. The resolver maps the caller ranges
  `RSP+0x104` and `RSP+0x204` to callee `RCX+0x4` without merging the callsite contexts, and asserts the aggregate
  query span; the service also emits a bounded structured debug log for exact and unresolved rebase outcomes. The paired
  [interprocedural report](reports/interprocedural/CallsiteStackAddressTranslationKeepsCallsiteOffsetsSeparate.md)
  renders both local CFG/DFGs, call-input evidence, and forward/backward traversals from each pointer. Its backward
  traversal from the second object also shows the preserved RSP entry relation and the explicit no-known-caller
  boundary. This is a static address translation proof; it does not identify a runtime stack activation.
- `GlobalDfgLowPcodeReports.CallsiteNestedStackAddressTranslationComposesRelayAdjustments` extends that proof over a
  transit-only relay. The caller's `RSP+0x104` query maps to relay `RCX+4`; the relay passes `RCX+0x10` in RDX, so the
  writer's STORE at `RDX-0x0c` maps back to the same bytes. The test checks both hop records, exact writer value,
  `resolve_call_input` results, and exact-rebase span attributes. Its
  [interprocedural report](reports/interprocedural/CallsiteNestedStackAddressTranslationComposesRelayAdjustments.md)
  shows all three local graphs and the traversal through the relay. This also guards against false ambiguity from
  unused ABI pointer slots when a leaf function already has an exact normalized memory-access base.
- `GlobalDfgLowPcodeReports.CallsiteNestedStackAddressTranslationComposesPartialByteFragments` extends the same
  two-hop route to a partial 2-byte STORE inside a caller-seeded 4-byte stack range. It verifies address-ordered
  caller/writer/caller fragments, exact source-STORE provenance, both rebasing hops, post-call equivalence, and a
  5-byte query whose uncovered byte remains an explicit Unknown. A follow-up residual-target query also requires an
  explicit Unknown beside the known fragment route. The paired
  [interprocedural report](reports/interprocedural/CallsiteNestedStackAddressTranslationComposesPartialByteFragments.md)
  records the observed fragment map and traverses through the relay to the writer.
- [global_dfg_test_support.cppm](global_dfg_test_support.cppm) centralizes the deterministic complete Microsoft x64
  ABI profile and its exact report aliases so profile-driven fixtures use one shared register map.
- [simple_class_recovery/](simple_class_recovery/) is a test-only applied analysis example. It owns the illustrative
  analyzer and its local value records, plus a large Low P-code fixture covering two tagged hierarchies, untagged
  objects, shared nested pointees, caller guards, a fifth stack pointer argument, parameter/return relays, bounded
  recursion, and indexed fields. Its boundary fixtures cover overwritten self-links and incompatible nested layouts
  reached through one opaque allocator. Assertions compare recovered ranges with independent source-layout oracles,
  check telemetry, and generate both ordinary DFG/CFG/traversal reports and class-focused evidence reports; none of
  this implementation or its records is built into `ReCode::GlobalDfg` or Core's public contracts.
- [global_dfg_report_generator.cppm](global_dfg_report_generator.cppm) implements verify_function_report, which
  renders each fixture's commented C source sketch immediately before its Low P-code, plus complete graph data,
  Mermaid CFG/DFG views, call boundaries, guards, selected resolution traces, and a graph-only Mermaid section for
  both directions of each selected slice. When present, its resolved ABI table shows global defaults versus
  per-function overrides, exact GP/scalar argument ranges, return classes, shadow space, stack-entry offset,
  and preserved registers. Traversal diagrams label data and operation nodes, typed edges, guards,
  certainty, and incomplete frontiers without a separate node table. Its input-read table links
  entry-origin byte slices to the consuming operation, SSA value, and raw Low P-code operand; its certainty table
  shows fixture aliases with exact byte coordinates and groups adjacent byte facts only when their proof states agree.
  Typed contextual query envelopes show call chains, accumulated caller predicates, local callee guards, definite
  incompatibility counts,
  object-binding certainty, and graph/target revisions. The report call graph reads the service's coherent target
  snapshot, so externally supplied multi-target indirect calls appear as separate candidate edges and retain any
  residual unknown edge. Local DFG diagrams collapse ordinary operation-output
  storage vertices into direct, destination-labeled edges while retaining explicit PHI and register-composition
  vertices.
- [reports/](reports/) stores deterministic Global DFG Markdown goldens grouped into `abi/`, `bitfields/`,
  `control_flow/`, `interprocedural/`, `memory/`, `performance/`, and `simd/`; generated copies use the same category
  under `build/test-reports/global_dfg/`. The applied class-recovery example owns separate goldens under
  [simple_class_recovery/reports/](simple_class_recovery/reports/) and generated copies under
  `build/test-reports/simple_class_recovery/`. Report category selection is centralized in
  `report_category_for_name` in the generator module; relative pointers, compressed handles, and other pointer or
  memory-observation fixtures are grouped under `memory/`, while shared callback/virtual dispatch fixtures are
  grouped under `interprocedural/`.
- [../../../tests/report_snapshots.cppm](../../../tests/report_snapshots.cppm) supplies the shared VERIFY/REWRITE policy
  used by ordinary DFG and applied-example reports. The owning test target links `ReCode::TestReportSnapshots`.
- Parent build and module registration are in [../CMakeLists.txt](../CMakeLists.txt). Tests use the existing
  ReCode::Core, ReCode::Observability, GoogleTest, and ReCode::GlobalDfg dependencies.

Each test and helper documents the contract it verifies and why its assertions protect the graph or query semantics.
The focused suite verifies checked-in reports byte-for-byte. The integration cases extend coverage for multi-edge PHI
identity and cross-function argument provenance; they do not claim to exhaust every ABI or control-flow shape.
