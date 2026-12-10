# Class Recovery Service Tests

This directory validates the public Program Semantic Model contract using machine-backed Low P-code and the real
Global DFG service. Tests must provide no nominated object roots or family IDs. Independent fixture declarations are
documentation-only oracles and are never passed to the analyzer.

## Contents

- [CMakeLists.txt](CMakeLists.txt) builds and registers class_recovery_tests with CTest.
- [class_recovery_query_index_spill_indirect_tests.cppm](class_recovery_query_index_spill_indirect_tests.cppm) builds as a
  small standalone CTest executable to keep spill-policy coverage out of the aggregate integration translation unit.
  Run it with `build.bat class_recovery_spill --test`; pass `--gtest_filter=ClassRecoveryQueryIndexSpillTest.*` to select
  spill cases.
  Its mapped-scratch tests also cover file-backed PMR allocation alignment, finite aggregate extent limits, lazy
  allocation, standard polymorphic-container use, and automatic scratch-file cleanup. Select them with
  `--gtest_filter=ClassRecoveryQueryIndexSpillTest.MappedScratchArena*`.
- [class_recovery_source_node_tests.cppm](class_recovery_source_node_tests.cppm) is a standalone CTest target for durable
  PSM provenance. It serializes a semantic generation, loads its Global DFG snapshot with a zero-byte resident-body
  budget, queries fields/type evidence and a tag overlay without source bodies, resolves an exact operation and value
  through scoped leases, then replaces the body and checks that stale content is rejected. Run it with
  `build.bat class_recovery_source_node --test`.
- [class_recovery_service_call_test_helpers.cppm](class_recovery_service_call_test_helpers.cppm) keeps common public
  service-build calls in a small test module. The snapshot-codec and opaque-callback integration tests use these
  wrappers to keep MSVC translation-unit compiler pressure bounded without changing test behavior.
- [class_recovery_identity_collision_tests.cppm](class_recovery_identity_collision_tests.cppm) verifies exact
  duplicate-anchor detection after identity-row sorting, complete-byte comparison for near-collision anchors,
  malformed handle rejection, and release of per-node prefix scratch while preserving the sorted handles required by
  the later cross-table merge.
- [class_recovery_loader_identity_integration_tests.cppm](class_recovery_loader_identity_integration_tests.cppm) loads the checked-in PE fixture through the real PE loader service and the production PE-to-PSM source-manifest adapter, then proves PSM function/node anchors remain identical when the same module image is mapped at a different base. It also checks multi-module identity ordering/rebasing, partial-inventory conservatism, malformed and mixed-architecture rejection, the adapter's telemetry, and maximum-count 4,096-module source lookup and machine-data aggregation. The target is separate from the large aggregate test executable and runs with the focused `class_recovery_loader_identity` build mode.
- [class_recovery_snapshot_store_tests.cppm](class_recovery_snapshot_store_tests.cppm) verifies content-addressed PSM
  snapshot publication, atomic generation reuse, reload integrity, path-safe locators, concurrent same-byte writers,
  per-record and aggregate disk budgets, one-time migration of legacy generations and untracked files, O(1) quota reuse,
  cross-process serialization of competing quota decisions, migration cancellation, and crash recovery after
  interrupted publish/erase transitions. Deterministic ENOSPC injection at scratch flush/close, staging creation,
  streamed-file promotion, and generation rename verifies rollback, quota refund, preservation of an earlier
  generation, retry, and failure-stage telemetry. The suite also checks bounded lock, migration, and recovery telemetry
  without rebuilding DFGs. Its filtered
  child-process worker is launched by the parent integration test and is skipped during ordinary standalone discovery.
- [class_recovery_query_index_spill_indirect_tests.cppm](class_recovery_query_index_spill_indirect_tests.cppm) verifies
  bounded spill policies outside the aggregate test translation unit. It forces indirect-call target rows and interned
  address-space names through a one-page cache, checks eviction-safe owning views and the mapped-storage opt-out, and
  verifies that five live providers stay within the 64 MiB process cache by evicting and reloading an earlier provider's
  authoritative fact. A sole-family case proves global-storage pages still honor a 16-byte page and one-frame budget
  when every other spill family is disabled. The implicit-entry case pages the address-space descriptors and UTF-8
  arena with symbolic port rows, verifies exact register/stack storage queries after eviction and snapshot reload,
  and checks the mapped opt-out. `ExternalEffectContractsUseBoundedFactPages` applies the same 16-byte/one-frame
  constraint to compact lifetime and no-write contract rows plus their UTF-8 arenas, alternates reads across both
  families to force eviction, verifies copied-out contract IDs, target addresses, and lifetime flags, checks the
  contiguous-backed opt-out, and asserts per-family OTel page-byte attributes. All bounded-family cases check spill
  telemetry and temporary-file cleanup; `ReclaimsPageFramesAcrossLiveProviders` independently checks the process
  cache limit across simultaneously live models.
- [class_recovery_snapshot_codec_tests.cppm](class_recovery_snapshot_codec_tests.cppm) verifies deterministic
  diagnostic JSON encoding, bounded table splitting, cancellation during large model validation and parser events,
  row/parser counters, and correlated service/codec span outcomes using a 10,000-operation
  Low P-code fixture. The fixture deliberately crosses a table-batch boundary so report counters cannot pass on an
  unchunked small input. Boundary coverage inserts an ignored 3 MiB row extension to prove one batch may exceed the
  4 MiB target, confirms canonical round trip, rejects a 33 MiB row above the 64 MiB estimate, and rejects a 600-level
  nested extension above the parser depth limit. Producer-failure cleanup and cancellation after staging are covered
  by the snapshot-store suite.
- [class_recovery_snapshot_codec_exception_tests.cppm](class_recovery_snapshot_codec_exception_tests.cppm) isolates
  the throwing cancellation-probe regression in its own small C++ module. It verifies both encode and decode translate
  callback exceptions into sanitized diagnostics without exposing exception payloads.
- [class_recovery_compact_snapshot_tests.cppm](class_recovery_compact_snapshot_tests.cppm) verifies compact CBOR
  table encoding, deterministic and lossless decode/encode identity, checksummed corruption rejection, and exact
  byte equivalence between streaming publication and the compatibility store API. It also checks bounded codec span
  attributes. `ClassRecoverySnapshotPublication.BuildsAndPublishesCompactGenerationEndToEnd` remains in the aggregate
  test module and exercises public build-to-store orchestration plus reload through a fresh store instance. The
  companion `CancelledPrepublicationObserverDoesNotPublishSnapshot` case verifies a stopped runtime query-index
  observer cannot make the immutable PSM snapshot visible.
- [class_recovery_snapshot_input_validation_tests.cppm](class_recovery_snapshot_input_validation_tests.cppm) rejects
  duplicate schema properties, wrong table value types, and truncated JSON before any partial semantic model can be
  returned.
- [class_recovery_fixture_oracle.cppm](class_recovery_fixture_oracle.cppm) provides reusable typed expectations for
  exact Low P-code operations, ABI pointer width, direct/indirect call boundaries, field ranges, relations, and explicit
  unresolved frontiers. Its raw validation returns an assertion result that each fixture must check before semantic
  construction, requires at least one independent machine access or call, and can constrain the exact opcode, memory
  address space, call kind, and direct target. The oracle consumes only function keys and immutable graphs, so main
  integration tests can use it without importing report-only source sketches. It never supplies fixture type names as
  analyzer inputs. The same module carries a typed 73-row catalog for all mandatory S1/S2/S3, M0-M21, and L1-L10
  scenarios. Rows enumerate machine-memory, call, CFG, image, semantic field/relation/frontier, mutation, and scale
  obligations; plan-bound machine manifests fail early when required typed anchor vectors are empty. The catalog is a
  traceability contract and does not claim that every scenario's full acceptance gate has already passed.
- [class_recovery_tests.cppm](class_recovery_tests.cppm) includes
  `ClassRecoveryInterproceduralIntegration.KeepsRepeatedCallsiteArgumentsAndReturnsSeparate`, which invokes one
  static callee twice and verifies both argument and RAX return resolution remain scoped to their exact callsites.
  The same regression checks compact graph handoff telemetry: each generated call-effect value reuses the matching
  detached call-boundary ID through Global DFG's existing index, no normal row needs a fallback string, and both the
  OTel span and structured log report the fixed string-object and lower-bound character bytes avoided.
- [class_recovery_memory_epoch_tests.cppm](class_recovery_memory_epoch_tests.cppm) isolates S3.9 byte-overlap,
  volatile/atomic, packed, and ordinary whole-byte current-memory fixtures from the broad stress module. It emits
  paired semantic/raw-DFG snapshots for unaligned tag writes, externally mutable state frontiers, a branch-joined
  three-bit read-modify-write, and a two-branch ordinary dword store/read. The ordinary case checks that a joined
  address PHI preserves one common affine base, while distinct computed STORE values remain complete guarded
  alternatives with full-width source-to-memory bit maps. See
  [its semantic report](reports/semantic_model/OrdinaryFieldReadRetainsExactComputedStoreSource.md) and
  [its raw CFG/DFG report](reports/global_dfg/control_flow/OrdinaryFieldReadRetainsExactComputedStoreSource.md).
- [class_recovery_dependency_resume_tests.cppm](class_recovery_dependency_resume_tests.cppm) proves that budget-limited
  pointer-adjustment and high-fanout worklists survive schema-v51 serialization without process-local graph handles,
  reject a zero resume budget and stale model digest, and drain through bounded immutable delta generations. It checks
  one deterministic adjacency cursor per source membership, exact points-to propagation across every fan-out branch,
  retirement of the pointer-worklist frontier after drainage, and resume-span work counters. It also round-trips the
  explicit whole-program memory-state epoch, rejects stale epoch labels, and migrates cursor queues from schemas v42
  and v43. A separate direct-call fixture fills the role budget, persists one relation-table cursor, resumes one row at
  a time from snapshots, and verifies call/return role provenance and cursor telemetry without graph reacquisition.
  Its pointer-delta resume case also checks that the duplicate pending-cursor vector is released after deque handoff,
  the immutable caller snapshot retains its original queue, and release span/log row counts agree. It also exercises
  cursor-validation membership release before propagation, populated propagation indexes, and lifecycle telemetry for
  transfer edges, point indexes, visited states, estimated inline payload, and zero residual staging rows. It also
  verifies a nonempty budget remainder is fully published before the private resume deque is released.
  `EscapeSnapshotIsReleasedAfterWidening` publishes a pointer into global storage while pointer work remains queued,
  then confirms the existing escape facts survive all resume passes and the copied escape snapshot is released after
  its last consumer.
- [class_recovery_memory_state_route_tests.cppm](class_recovery_memory_state_route_tests.cppm) keeps the shared-writer
  route regression out of the main test module. Two mutually exclusive callsites reach one static STORE through a
  relay and converge on one field read; the test checks that both caller guards, exact substitutions, and distinct
  durable invocation routes survive model construction and snapshot round-trip. It also proves the may-write reverse
  adjacency stores the caller-to-relay edge only once despite two callsite candidates, and checks dense-marker memory
  plus span/log counters. Route rebinding builds one sorted index over call-argument rows with valid CALL boundaries,
  then examines only each retained route's callsite range; the test independently recomputes expected index, lookup,
  and candidate counts and checks the dedicated OTel span and structured log. Direct-call cases also check ordinary
  full-width field reads: a known callee STORE becomes a byte-mapped source with a typed call route, and a residual
  target weakens that known source while preserving an explicit frontier. Their paired semantic and raw-DFG reports are
  [OrdinaryFieldStoreAcrossDirectCall](reports/semantic_model/OrdinaryFieldStoreAcrossDirectCall.md) and
  [OrdinaryFieldStoreWithResidualTarget](reports/semantic_model/OrdinaryFieldStoreWithResidualTarget.md), with raw
  graph diagrams under [reports/global_dfg/control_flow/](reports/global_dfg/control_flow/). The residual-target case
  leaves a possible unknown writer beside the listed callee. The
  `ProjectsOrdinaryFieldStoreAcrossTransitiveCalls` case follows a reader through a relay to a leaf writer and checks
  the exact STORE, ordered two-hop route, receiver-relative offsets, typed contexts, and snapshot round-trip; its
  semantic and raw call-graph reports are
  [OrdinaryFieldStoreAcrossTransitiveCalls](reports/semantic_model/OrdinaryFieldStoreAcrossTransitiveCalls.md) and
  [the interprocedural Global DFG report](reports/global_dfg/interprocedural/OrdinaryFieldStoreAcrossTransitiveCalls.md).
  `KeepsReturnedChildPointerSeparateFromItsParentObject` adds a complementary return-flow fixture: an unconditional
  getter returns `parent->next`, and a conditional getter returns either `parent` or `parent->next`. The test checks
  two guarded RAX alternatives, distinct parent/child object views, and the caller's `+8` read. Its paired reports show
  the return-to-caller route and both alternatives in the backward traversal from the conditional call's RAX effect,
  including the remaining implicit caller-value frontier:
  [semantic model](reports/semantic_model/S1_4ReturnedChildPointerRemainsDistinct.md) and
  [raw Global DFG](reports/global_dfg/memory/S1_4ReturnedChildPointerRemainsDistinct.md).
  Packed interprocedural cases store one qword in a callee, read only its upper dword in the caller, and then extract
  bits [3,8). They check little-endian source bits [32,64) в†’ dword bits [0,32), plus four separate big-endian byte
  mappings and the corresponding [27,32) physical lane. The little-endian case also round-trips the sliced mapping
  through the snapshot codec. See [the little-endian semantic report](reports/semantic_model/PackedFieldSourceFragmentAcrossDirectCall.md),
  [the big-endian semantic report](reports/semantic_model/PackedFieldSourceFragmentAcrossBigEndianDirectCall.md),
  and both raw graphs under [reports/global_dfg/bitfields/](reports/global_dfg/bitfields/).
   The big-endian interprocedural projection deliberately retains its four byte mappings without propagating the
   caller's 32-bit type requirement onto the entire 64-bit STORE value; the transfer span reports the scatter
   rejection separately.
  The `ProjectsTypeUseAcrossClosedIndirectMemoryRoute` and `RejectsTypeUseAcrossResidualIndirectMemoryRoute` cases
  cover a CALLIND writer whose receiver-relative STORE feeds a caller LOAD and f32 use. A closed target set carries a
  MAY type-use relation with the exact target and call provenance; a known candidate beside residual uncertainty
  remains a MAY memory alternative and cannot create that exact relation. Their paired reports are
  [ClosedIndirectMemoryRouteCarriesTypeUse](reports/semantic_model/ClosedIndirectMemoryRouteCarriesTypeUse.md) and
  [ResidualIndirectMemoryRouteKeepsTypeFlowOpen](reports/semantic_model/ResidualIndirectMemoryRouteKeepsTypeFlowOpen.md),
  with raw Global DFG views under [reports/global_dfg/memory/](reports/global_dfg/memory/).
   `ProjectsTypeUseAcrossClosedIndirectMemoryRouteAlternatives` checks a closed two-target overlay: both distinct
   writer STORE values receive separate MAY f32 requirements and target-qualified LOAD relations, while the test
   rejects nominal type unification between those values. Its paired reports are
   [ClosedIndirectMemoryRouteAlternativesCarryTypeUse](reports/semantic_model/ClosedIndirectMemoryRouteAlternativesCarryTypeUse.md)
   and [the raw Global DFG report](reports/global_dfg/memory/ClosedIndirectMemoryRouteAlternativesCarryTypeUse.md).
- [class_recovery_tests.cppm](class_recovery_tests.cppm) also contains `ClassRecoveryQueryIndexSpillTest`, which
  checks sorted fixed-layout postings in the OS-managed opt-out mapping and in the default bounded page cache,
  checks authoritative type-use facts in temporary backing, combined resident and spill-budget/cancellation behavior,
  copy-on-write detachment, mapping cleanup, and compares
  public queries plus canonical snapshot round trips between resident and spill-backed models. The storage-equivalence
  test also verifies both table families are remapped after snapshot decode and storage policy is independent of
  durable semantic identity. `DerivedQueryPostingsUseBoundedSharedPages` forces all 17 occurrence, context, owner, and
  stable-identity posting tables through one 16-byte cache frame and verifies values after eviction;
  `PublicQueriesAndSnapshotReloadRemainStorageIndependent` checks that binary-search posting queries, public node views,
  and snapshot reload remain equivalent with one-page backing. The spill tests also verify raw fallback for small
  extents, compression of repetitive fixed-row payloads, out-of-order logical writes, page-boundary reads after
  eviction, and telemetry for logical bytes, physical bytes, saved bytes, and directory capacity. The same spill
  case checks that unified stable-node/occurrence rows, their shared digest/
  preimage arena, and the compact occurrence-to-row permutation are budgeted and mapped together, retain lookup data
  after backing, and detach independently on edit. Digest-only static-image LOAD facts are also checked for fixed-row
  plus shared-text byte accounting, zero-allocation indexed lookup, budget/cancellation atomicity, and copy-on-write
  behavior after backing. Unresolved frontiers are covered as authoritative evidence too: the test checks fixed-row and
  shared-text byte accounting, optional handles/context/bit-range round trips, occurrence-only lookup, batch text-range
  rebasing, copy-on-write, and spill telemetry without emitting explanation text. Each mapped segment's bytes are checked, and a copied backed
  directory is edited to verify copy-on-write leaves the published generation unchanged. The node-index unit tests
  also prove that sorting the identity rows does not change dense occurrence order or membership updates.
  `CfgEdgesTagsAndObservedLayoutsUseCompactRowsAndSharedSpill` covers durable CFG-edge identities, semantic-tag
  assignments, canonical observed-layout shapes, candidate object groups, source-body ranges, and optional ABI
  virtual-table metadata: it checks exact packed-bit mappings, array strides, value kinds,
  object/support memberships, decoded-batch rebasing, budget and cancellation atomicity, all seven mapped layout
  segments, exact payload bytes, bounded telemetry, and copy-on-write detachment. `CfgEdgeIdentityTextPagesSurviveEvictionAndCanBeDisabled`
  forces 16-byte identity-text pages through a one-page cache, retains a view across eviction, verifies exact stable and
  canonical strings, exercises copy-on-write, and checks the independent mapped-storage opt-out. `SemanticTagTextPagesSurviveEvictionAndCanBeDisabled`
  verifies interned tag text survives eviction through view-owned storage, exercises copy-on-write, and checks the mapped
  opt-out and semantic-family telemetry. The mega interprocedural snapshot
  fixture compares the complete owning observed-shape row before and after reload. The arithmetic-domain snapshot test
  also verifies that repeated tag labels survive encode/decode as two differently scoped assignments while remaining
  represented by one interned dictionary entry. The module-relocation identity test compares every edge field across
  snapshot reload. The same spill test also checks candidate object-group rows, every flat membership/origin segment,
  repeated address-space interning, exact mapped bytes, staging/compact batch append, budget and cancellation atomicity,
  bounded payload telemetry, mapped reads, and copy-on-write isolation; the storage-origin stress test compares every
  complete object group across snapshot reload. The same spill fixture covers `SemanticSourceBodyRangeTable` with
  mapped and absolute ranges, an empty per-function segment, decoded-batch offset rebasing, all three mapped segments,
  exact payload telemetry, budget/cancellation atomicity, and reads after backing. The same fixture verifies all four
  virtual-table metadata segments, page-backed payload byte totals, failed-spill atomicity, digest-only provenance
  reads, and copy-on-write after backing; `VirtualTableMetadataTextUsesBoundedPagesAndOwnsReads` forces long labels,
  address-space names, reasons, and digests through a one-page cache and checks returned strings survive eviction.
  `LayoutObjectGroupAndVirtualMetadataPagingCanBeDisabledIndependently` checks the text opt-out separately from row
  paging. `VirtualTableMetadataFactTableCompactsMergedProvenance` proves replacement compacts
  superseded CALLIND/read/text payload without changing the public owning fact. Source-body provenance tests verify
  the unchanged snapshot range shape across reload and reject an RVA that conflicts with the mapped address.
  `CfgEdgesTagsAndObservedLayoutsUseCompactRowsAndSharedSpill` also pages abstract-region stable-identity and
  address-space text, forces shared-cache eviction, and verifies a returned view retains exact strings; the dedicated
  `AbstractRegionTextPagingCanBeDisabled` case checks the mapped-storage opt-out.
  `ObjectGroupOriginTextPagesSurviveEvictionAndCanBeDisabled` applies a one-page cache to interned object-origin
  address-space descriptors and long labels, checks retained owning origins across eviction, copy-on-write isolation,
  exact backing bytes, duplicate interning, and the independent mapped-storage opt-out.
  `ImplicitEntryPortsUseBoundedFactPages` forces symbolic call-input ports through a one-page cache, reads after
  eviction, checks the exact register/stack range and telemetry, and verifies the explicit primary-mapping opt-out.
  The 200,000-function fan-in test checks that every caller port is page-backed and reads exact first, middle, and tail
  ranges through the production model build path.
  `AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` also pages points-to support handles, exact-value group
  headers/members, and semantic-domain headers/members/rules together, checks lifetime-safe reads under a one-page
  cache, pages global-storage stable-anchor/canonical-identity/interned-label text with eviction-safe views, asserts
  bounded-family telemetry, and compares canonical snapshot bytes across resident and paged models.
  `GlobalStorageIdentityTextPagingCanBeDisabled` verifies the family opt-out keeps the exact same owning identity
  values on the primary spill mapping.
  `ClassRecoveryNodeIndexTest.SharesIdentityTextAndSortsFixedRows` checks deterministic row ordering, bounded-batch
  append, compatibility materialization, and key-preserving identity replacement.
- [class_recovery_tests.cppm](class_recovery_tests.cppm) covers stable identities, automatic discovery, value
  grouping, field observations, function-scoped typed discriminator guards, packed XMM lanes, paged
  group/relation/explanation queries, relocation-backed CALLIND discovery and target retraction, constructor-written
  vptr precedence over a conflicting initial image, durable STORE-to-LOAD dispatch paths, reversible client
  `SameType` and field-layout hypotheses, schema-v26 exhaustive-module inventory attestation, schema-v25 asynchronous
  callback relation provenance, schema-v24 digest-only optional virtual-table metadata, schema-v23 source-data inventories and relocation-stable
  whole-image-set identities (with schema-v22 migration), schema-v21 source-body byte coverage and mapped ranges, schema-v20 durable
  node/edge/global-range identity and schema-v19 source image/module mapping, typed function-profile, image-content,
  and policy-manifest snapshot round trips plus schema-v18/v17/v16/v15/v13/v12 compatibility migrations,
  module-relative function anchors across load-base relocation, malformed module-range rejection, route-structured guard snapshots, report
  snapshots, and telemetry. Its guard-route case distinguishes OR across routes from AND within a route, and checks
  current-schema round trips, schema-v7 migration without fabricating later guard facts, and aggregate span counters for
  mapped routes, atoms, incomplete alternatives, and masked operands. A masked-guard case maps chained constant masks
  back to the original field LOAD, preserves the composed mask across snapshots, and retains the branch-local route.
  `ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation` also audits the compact unique-
  storage slot count/capacity against actual Low P-code ranges while proving operation, value, PHI, and CFG-edge
  identities remain stable across two image bases; it also asserts that function-owner lookups use binary search over
  the sorted staged-function vector. Its telemetry assertions verify that the canonical two-module manifest is moved
  into the durable model with its sorted order intact and no module rows left in build staging.
  The same regression checks that each paged inventory is converted directly into exact compact identity/revision
  rows, without retaining a whole source-descriptor vector beside `FunctionWork`. It verifies row parity, bounded
  source-page and compact capacities, interned address-space identity, and release of the source page before the reader
  returns. The final source check must report `exact_paged_validation` and compare every entity string, address space,
  entry offset, and graph revision against the original compact guard; the guard itself reports zero dynamic payload
  after that comparison. A separate same-offset/different-address-space case protects the key's space component. The
  test pins empty caller-owned target and memory overlays to both relocated services, then verifies their
  identities/pointers are unchanged after the builder releases its own final query environment and overlay handles.
  `ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts` also exports two different immutable
  model generations with the same memory-session label and asserts distinct stable Global DFG overlay identities,
  preventing query-cache reuse across lifetime-state changes.
  `ClassRecoveryDispatchIntegration.ProjectsCallerAndCalleeGuardsAsScopedConjunction` guards a direct call on the
  caller's `kind` field and guards the callee payload read on an independent `enabled` field. It checks that the
  projected `+0x10` observation carries an explicit AND context linking caller- and callee-scoped typed predicates,
   survives schema-v58 snapshot round-trip, appears in both semantic/raw reports, and emits projection span/log counts.
  Its paired artifacts are [the semantic guard-composition report](reports/semantic_model/InterproceduralCallerAndCalleeGuardsComposeByNamespace.md)
  and [the raw Global DFG/CFG report](reports/global_dfg/control_flow/InterproceduralCallerAndCalleeGuardsComposeByNamespace.md).
  The test also asserts that the report places the caller-relative projected field beside its callee source row and
  names the composite context's caller and callee children.
  `ClassRecoveryIdentityTest.OverlappingOperationAndValueIdsRemainKindQualified` also checks direct dense local-ID
  indexing and the durable-identity span's fixed base/count descriptor estimate; the estimate excludes model-owned
  identity strings. `ClassRecoveryIdentityTest.MovesIdentityPayloadIntoFunctionManifestWithoutDuplicateStringStorage`
  verifies stable-anchor, anchor-preimage, and content-digest move counts and exact character bytes against the
  immutable function manifest and lifecycle log. `ClassRecoveryResidencyTest.ConsumedCfgBlocksAreReleasedBeforeMemoryProjection` verifies copied
  branch fixture omits duplicate block predecessor/successor lists in favor of canonical `cfg_edges`, retains only the
  block head and function-entry membership from instruction addresses, and verifies canonical operation order before
  retaining only the final per-block operation needed for frontier explanations. An opaque call between repeated
  reads checks that call-delimited lifetime epochs and guarded field observations survive the canonical operation
  scan. Exact omitted rows/payload bytes and structured-log parity are checked before the compact block vectors are
  released ahead of memory projection.
  `ClassRecoveryResidencyTest.FunctionBudgetBoundsWorkDescriptorReservation` builds a two-function inventory with a
  one-function policy limit and verifies the graph-handoff telemetry reports only one reserved `FunctionWork` row.
  This prevents a partial-prefix build from reserving descriptor capacity for functions beyond its explicit limit.
  `ClassRecoveryResidencyTest.ConsumedMemoryAccessesAreReleasedBeforeFieldProjection` uses three raw memory reads to
  check exact access and predecessor counts, nonzero released-capacity telemetry, and zero raw access rows after the
  memory-state, use-role, and abstract-memory passes have finished. The
  `ClassRecoveryResidencyTest.GraphProjectionsAreReleasedBeforeGuardNormalization` regression compares released row
  counts to the exact source graph, checks that graph rows and the large `FunctionWork` array are gone before guard
  normalization, including early release of ABI entry-read rows immediately after formal discovery. The fixture
  checks their exact count, nonzero released-capacity telemetry, zero residual rows, and release-before-normalization
  order. It also verifies that the shared flat alpha-slot arena and fixed per-function slice directory survive
  through normalization before both are released. Field evidence and scan statistics remain intact. The test also
  checks flat-arena capacity accounting, function-index parity, positive reclaimed outer-container capacity,
  checked positional alpha-directory lookup, and avoidance of the former one-pointer-per-function directory in stage
  and build telemetry. It also compares the source graph's reverse-use row/capacity totals with handoff telemetry and
  proves the detached projection keeps zero reverse-use rows while preserving observed field evidence. This guards
  the forward-input-only projection contract. `ClassRecoveryIdentityTest.FunctionLocalUniqueSlotsRemainIsolatedInSharedArena` builds two
  functions that reuse the same unique-space offsets but encounter them in opposite first-use order, then compares
  each function's stable node identities when built alone versus in one multi-function model. This guards against
  accidentally resolving a local temporary through another function's slice.
  `ClassRecoveryResidencyTest.FieldAccessIndexUsesCompactRowsAndPreservesObservations` verifies two functions with
  repeated graph-local memory-access IDs retain three exact-address observations apiece, while a third function has an
  empty slice. It checks that the shared flat directory preserves operation provenance per function, reports two
  populated slices and six rows, and accounts for the replaced per-function vector headers. The same case verifies
  that all six rows are released after discriminator analysis, before the memory-state span starts, with
  structured-log parity and unchanged output observations. The
  `ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate` case verifies an ABI-preserved RSP call effect
  retains its exact 64-bit relation and MAY certainty after the resolver-only predecessor map is released. It checks
  the map's nonempty row count, sparse owner count, inline-container savings, zero-row/map-owner remainder,
  release-before-memory-stage ordering, and lifecycle-log parity. The
  `ClassRecoveryAddressExpressionIntegration.ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute` case also verifies
  that pointer-adjustment deduplication keys end at candidate-scan completion and that fixpoint states, relations,
  candidates, and context caches end after durable relation/type materialization. Both boundaries report populated
  rows, scoped estimates, zero residuals, structured-log parity, and release order while the caller's +0x10 field
  route remains unchanged. The
  `ClassRecoveryStress.GlobalSlotWriterAlternativesRemainMayAndSeparate` case verifies packed/global flow dedup keys
  are released after both transfer passes; both writer-to-reader `memory_load` relations remain durable at MAY
  certainty, and the release span/log agree on populated rows, estimated payload, last consumer, and zero remainder.
  The
  `ClassRecoveryStress.RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate` case also verifies that a computed
  relative target keeps its `address_calculation` dependency and pointer role after its dense address-value directory
  has been released; span order, address/function rows, avoided map rows, zero remainder, and lifecycle-log parity
  protect the last-consumer boundary.
  `ClassRecoveryStress.UsesCompactGraphHandoffWithZeroBodyCacheBudget` case additionally verifies that value-group
  construction walks the dense per-function occurrence ranges directly, reports the corresponding avoided
  32-bit-row payload, and preserves the field evidence after the Global DFG body has been evicted. Its ABI-backed
  graph also checks exact value/operation row totals for all converted dense-ID passes instead of materializing
  per-value/per-operation pointer hash tables. Its use-observation span, aggregate build span, and completion log also
  agree that its single LOAD's memory-access row was handled without a temporary ID-to-pointer map.
  `ClassRecoverySnapshotTest.ReloadedQueriesAndProvenanceSurviveZeroBodyCache` loads three portable source graphs into
  a fresh Global DFG service with a zero-byte resident-body budget, releases each bounded graph lease, then decodes
  the semantic snapshot into a separate service. It compares every queried field fact, resolves each stable operation
  reference, and requires encode-after-decode bytes to remain canonical while all graph leases report zero cached
  bytes.
  `ClassRecoveryValueIntegration.DiscoversExactAndComputedRelationsWithoutASelectedRoot` also verifies that exact
  COPY members and computed quantity-domain members survive value-group materialization, while the unmodified input
  and incremented result remain distinct exact identities. Its parent-release and partition-release span/log checks
  prove that union-find rows and temporary maps are gone only after their final consumers, and that transferred member
  capacities remain represented by the durable groups.
  `ClassRecoveryUseObservationIntegration.StreamsMultipleOrderedTailCallBoundaries` validates the Global DFG ordering
  invariant used by the no-allocation call-boundary join and checks that two external BRANCH targets retain both
  `call_target` and `branch_target` observations, with exact stream-join counters on the span and build log.
  `ClassRecoveryUseObservationIntegration.IndexesMemoryAndControlRolesWithProvenance` checks address-versus-content
  roles for LOAD, branch target-versus-condition classification, stable node explanations, indexed role queries,
  schema-v51 persistence/schema-v26 migration, and the query span. Use roles are explicit machine facts and do not
  replace the detailed field/range or interprocedural relation tables.
  `ClassRecoveryMemoryStateIntegration.RetainsGuardedCalleeStoreInvocationRoute` follows a guarded caller through a
  relay to a callee that overwrites the discriminator. It checks Global DFG retains both call guards, Class Recovery
  orders the route from the access toward the reaching STORE, and each hop retains an exact full-width caller/callee
  memory-base storage pair plus signed caller/callee byte offsets. This is the required proof that the same exact
  address range crosses the hop. The storage pair covers transit-only functions whose implicit ABI input has no local
  SSA node. Rule set v26 retains only full-width call-argument rows whose callee endpoint matches the routed memory
  base. A caller guard-field proof is emitted when the field's caller object root has the exact routed caller storage;
  a matching ABI row is optional corroboration. The snapshot and report keep this evidence in caller scope and do not
  inject the guard into the callee's local context. A separate no-write-call case proves that a known direct leaf with no
  memory writes preserves caller memory without inventing a pointer substitution and retains each guarded callsite's
  typed caller context, while an unresolved indirect target remains partial. Current schema-v51 round-trip preserves
  the route and its scoped guard-field proof. The memory-state span/log checks also assert that two unique caller-to-
  callee edges survive while the redundant per-function forward membership rows are removed by dense last-caller
  stamps. It also checks that the call-effect stage reuses and then releases the lifetime pass's exact function-entry
  directory, with matching span and structured-log telemetry. It checks the borrowed call-site index's exact row
  count, strategy, and release point. `ClassRecoveryMemoryStateIntegration.ComposesNestedCalleeStoreFragmentsAcrossRoute`
  exercises resolver-produced invocation routes and verifies that both nested call IDs hit the borrowed index with
  no misses before becoming durable operation occurrences. Its semantic report adds a focused
  interprocedural current-memory route table beside the ordinary field/CFG and raw Global DFG reports.
  `ClassRecoveryMemoryStateIntegration.ExternalMemoryNoWriteContractPreservesAndExportsCurrentState` compares the
  uncontracted open query with a PSM-owned exact direct-target no-write contract. It verifies the resulting complete
  MUST field state and source STORE, contract-sensitive model identity, schema-v51 round-trip plus schema-v44
  migration, overlay export back into Global DFG, and bounded OTel span/log counts. The paired reports are
  [semantic](reports/semantic_model/ExternalMemoryNoWriteContractPreservesCurrentState.md) and
  [raw Global DFG](reports/global_dfg/memory/ExternalMemoryNoWriteContractPreservesCurrentState.md); the contract
  intentionally proves no memory writes only and does not close other call effects.
  `ClassRecoveryMemoryStateIntegration.ComposesNestedCalleeStoreFragmentsAcrossRoute` checks that a relay STORE and
  a nested leaf STORE compose into one complete four-byte memory value after the leaf overwrites the relay's middle
  two bytes. It asserts the raw byte components, exact source-to-memory bit maps, reconstructed constant, two-hop call
  route, and verifies each source fragment retains exactly the sorted original STORE contexts. The same fixture
  checks flat-index row/dedup counts, map-node avoidance, lookup hit/miss telemetry, and release timing through the
  memory-state span and structured log. It now also proves the two-entry callsite-to-context staging map is released
  after both route hops retain their context IDs, with matching span/log counts and release-before-role-index order.
  The same route checks that its two callee-to-caller may-write edges and the propagation-only bit vectors are
  released after the fixed point, before memory-source resolution; their lifecycle span/log report populated edges,
  the scoped capacity estimate, and zero residual slots without changing the two-hop STORE result.
  It also checks that flat local STORE address summaries are released after the LOAD-source candidate scan and that
  the span/log report function, space, and range directory bytes, sort-scratch high-water, strategy, and zero
  remainder. `ClassRecoveryStress.MultipleLocalStoreBasesKeepLoadCandidateConservative` adds a same-space, two-base
  regression: the LOAD remains a candidate and the unusable exact-range slice stays empty.
   The fixture also checks schema-v51 round-trip, composed-alternative telemetry, and paired reports at
  [the semantic model report](reports/semantic_model/InterproceduralMemoryFragmentsComposeOneRead.md) and
  [the raw Global DFG report](reports/global_dfg/memory/InterproceduralMemoryFragmentsComposeOneRead.md).
  `ClassRecoveryMemoryStateIntegration.ComposesCallerRelayAndLeafFragmentsAcrossNestedRoute` extends this chain with
  a caller-seeded dword, a relay byte overwrite, and a nested leaf's two-byte overwrite. It verifies that the raw
  resolver removes only the paired uncovered-entry marker after exact fragments cover all queried bytes, while
  retaining unrelated unknown effects; Class Recovery then reconstructs `0x11aabb88` from three STORE sources,
  preserves the two-hop invocation route, and round-trips exact source-to-memory mappings through schema v51. Paired
  reports are [here for the semantic model](reports/semantic_model/InterproceduralCallerRelayLeafFragmentsComposeOneRead.md)
  and [here for raw Global DFG](reports/global_dfg/control_flow/InterproceduralCallerRelayLeafFragmentsComposeOneRead.md).
  `ClassRecoveryMemoryStateIntegration.KeepsInterproceduralBranchWriteAlternativesSeparate` seeds a caller dword,
  then calls a callee whose two CFG branches overwrite different individual bytes. It checks that both complete
  guarded values combine exactly one branch-local STORE with the untouched caller bytes, preserve disjoint 32-bit
  source mappings and a complete invocation route, and report the resolved alternatives in OTel. Backward and
  forward slices start at the caller LOAD and callee discriminator condition; the semantic report adds a Mermaid
  byte-composition graph for both results. See [the semantic report](reports/semantic_model/InterproceduralBranchingPartialWritesRetainAlternatives.md)
  and [the raw Global DFG report](reports/global_dfg/control_flow/InterproceduralBranchingPartialWritesRetainAlternatives.md).
  `ClassRecoveryStress.InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState` seeds `p+0x20` with 10, passes
  a separate unresolved pointer `q` to a direct callee that writes `q+0x20`, then reads through `p`. Global DFG
  preserves the known seed alongside an unresolved call-memory remainder; the semantic fact downgrades 10 to MAY,
  retains the caller STORE provenance, and publishes the alias frontier. Aggregate memory-state telemetry is checked.
  See the [semantic report](reports/semantic_model/InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState.md)
  and [raw DFG report](reports/global_dfg/memory/InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState.md).
  `ClassRecoveryMemoryStateIntegration.LoopCarriedCalleeWriteKeepsZeroAndRepeatedUpdatesOpen` seeds a four-byte
  receiver field, uses a counted CFG loop that can skip its body or invoke an increment callee repeatedly, and reads
  the field after exit. The zero-iteration STORE remains a MAY source, while the repeated history remains incomplete
  with an explicit frontier and aggregate memory telemetry. The paired reports show both local CFGs, the bounded raw
  memory query, and the semantic current-state route; they also make clear that the current model cannot yet bind the
  repeated callee STORE to a complete post-loop epoch. See the [semantic report](reports/semantic_model/LoopCarriedCalleeWriteKeepsZeroAndRepeatedUpdatesOpen.md)
  and [raw Global DFG report](reports/global_dfg/memory/LoopCarriedCalleeWriteKeepsZeroAndRepeatedUpdatesOpen.md).
  `ClassRecoveryMemoryAliasTest.ClassifiesAbsoluteRangesAndMapsOverlappingBits` checks exact, partial, and disjoint
  absolute ranges across separate object groups, verifies address-ordered overlap bit mappings, and confirms two
  unrelated incoming pointer roots remain unresolved instead of being declared disjoint. The query emits a bounded
  classification span and rejects stale field handles.
  `ClassRecoveryValueIntegration.PreservesExactCopyCastChainAndSeparatesComputedResult` verifies that a same-width
  CAST joins the raw exact-bit component without merging semantic domains, while a subsequent arithmetic result
  remains a computed dependency.
  The disjunctive-guard and signed-address cases also assert canonical fact rows: repeated staging passes must not
  duplicate exact relations or identical guard atoms, and relation diagrams name their boundary occurrences.
  `DerivesRelocationNormalizedModuleDataIdentity` verifies a complete 64-byte module at two load bases with mutated
  relocation placeholder bytes, stable RVA-based normalized IDs, exact-byte identity changes, partial coverage,
  unmapped fallback ranges, current schema-v51 persistence, conservative schema-v25 migration, schema-v22 migration, and a
  paired detailed semantic/Global DFG report.
  `DerivesImageSetIdentityAcrossRelocationFormulaKinds` checks absolute cross-module, place-relative, and image-relative
  formulas across rebased complete modules whose runtime address order can reverse, confirms formula and architecture
  mutations change the derived digest, confirms missing architecture or a missing exhaustive-module attestation
  withholds the set identity, and persists the canonical whole-image-set identity.
  `RequiresProviderAttestationForCompleteModuleInventory` proves that complete byte coverage can produce a module
  digest without claiming that an un-attested subset is the complete program image; its paired report explains the
  distinction.
  `UnknownRelocationKeepsImageSetIdentityUnresolved` and
  `UnmappedRelocationTargetKeepsImageSetIdentityUnresolved` confirm complete bytes cannot make an unknown formula or
  unmapped absolute target stable.
  The reports are
  [DerivedRelocationNormalizedModuleDataIdentity](reports/semantic_model/DerivedRelocationNormalizedModuleDataIdentity.md)
  and [PartialSourceDataInventoryKeepsCoverageUnknown](reports/semantic_model/PartialSourceDataInventoryKeepsCoverageUnknown.md),
  [RelocationStableDerivedImageSetIdentity](reports/semantic_model/RelocationStableDerivedImageSetIdentity.md),
  [UnattestedModuleInventoryKeepsImageSetIdentityUnresolved](reports/semantic_model/UnattestedModuleInventoryKeepsImageSetIdentityUnresolved.md),
  [UnknownRelocationKeepsImageSetIdentityUnresolved](reports/semantic_model/UnknownRelocationKeepsImageSetIdentityUnresolved.md),
  and [UnmappedRelocationTargetKeepsImageSetIdentityUnresolved](reports/semantic_model/UnmappedRelocationTargetKeepsImageSetIdentityUnresolved.md).
  Their paired raw graph reports are under [reports/global_dfg/control_flow/](reports/global_dfg/control_flow/).
  The S2.6 multiple-inheritance fixture gives one object separate primary and secondary vptr relocations, resolves both
  `CALLIND` paths, follows the secondary receiver through a `this - 0x10` thunk, and requires the complete-object
  `health + 0x20` read. Writable object bytes remain unresolved image evidence while each vptr LOAD keeps its exact
  reaching STORE and table-slot relocation. The model report distinguishes the may-strength `SubobjectAt(+0x10)` route
  from exact pointer identity and marks the secondary-relative `+0x10` field as a call-context projection, not an
  unconditional field of a separate type. See [S2_6SecondaryVfptrAdjustsToCompleteObject](reports/semantic_model/S2_6SecondaryVfptrAdjustsToCompleteObject.md)
  and its paired [raw Global DFG report](reports/global_dfg/control_flow/S2_6SecondaryVfptrAdjustsToCompleteObject.md),
  which includes the traversal across the secondary call and thunk.
- [class_recovery_mega_integration_tests.cppm](class_recovery_mega_integration_tests.cppm) composes two independently
  discriminator-based object families (Entity/Vehicle/Ped and Device/Weapon/Tool), two untagged standalone types,
  guarded subtype fields, matching nested pointer-to-`+0x20` observation paths in both hierarchies, an affine array,
  the fifth Win64 stack argument, a packed 16-byte XMM
  memory round trip, and a bounded A-to-B-to-C-to-A recursive component into one machine-only program. The standalone
  `MegaPayload` is observed through the stack argument, while `MegaConfiguration` has an independent four-byte read
  and eight-byte write. It verifies typed field guards and the Tool float-use evidence alongside both the
  semantic model and the raw Global DFG report and stores the class-recovery view under
  [reports/semantic_model/](reports/semantic_model/) and its graph report under
  [reports/global_dfg/](reports/global_dfg/).
- [class_recovery_packed_integration_tests.cppm](class_recovery_packed_integration_tests.cppm) verifies an eight-byte
  memory copy alongside two exact four-byte SUBPIECE lanes, computed float/integer uses, and a later four-byte read.
  Its semantic report keeps the physical copy width visible while mapping the logical lane ranges; the companion raw
  Global DFG report records both transparent traversals. Its S1.12 case adds a little-endian packed-wire reader with
  an unaligned +1/2B read, adjacent byte/dword reads, an overlapping +0/8B read, and a flags extraction at bits
  [2,5). A second function reads one +0/8B floating value or two +0/4B and +4/4B integer lanes under complete
  mutually exclusive guards. The test requires every byte span and use route to remain visible and rejects a
  source-level union/SameType conclusion; see the paired
  [semantic report](reports/semantic_model/PackedUnalignedOverlapRetainsByteSpans.md) and
  [raw graph report](reports/global_dfg/bitfields/PackedUnalignedOverlapRetainsByteSpans.md).
  Its S1.13 scalar-type case combines signed/unsigned comparisons, f32/f64 uses, a guarded nested pointer read,
  and 16-byte `SUBPIECE` lanes in a callee that returns the unchanged vector through XMM0. The caller consumes the
  return lanes, while an unrelated 16-byte read remains untyped; the paired reports show the matched return route,
  physical field spans, and exact lane mappings in both traversal directions. See the
  [semantic report](reports/semantic_model/S1_13NumericTypeUsesRequireUseEvidence.md) and
  [raw graph report](reports/global_dfg/control_flow/S1_13NumericTypeUsesRequireUseEvidence.md).
  Three P6 boundary cases complete the packed-transfer matrix: [pure SUBPIECE/PIECE recomposition](reports/semantic_model/PureSubpiecePieceStoreNeedsNoArtificialSink.md)
  reaches one real eight-byte STORE without arithmetic or a synthetic sink; [dynamic selector flow](reports/semantic_model/PackedDynamicShiftKeepsWholeWordAndSelectorDependencyConservative.md)
  keeps payload and selector roles separate and refuses a fixed lane; [sign-extension projection](reports/semantic_model/PackedSignExtensionProjectsToSourceSignBit.md)
  maps consumed extended bits back to their one-bit memory source while retaining conservative sign-replication provenance.
  Their paired raw traversal reports are in [reports/global_dfg/bitfields/](reports/global_dfg/bitfields/).
- [class_recovery_abi_integration_tests.cppm](class_recovery_abi_integration_tests.cppm) verifies the S1.14 ABI
  boundaries: AL preservation and EAX zero-extension require explicit machine write rules; a truncated and widened
  pointer remains an opaque object view; a custom machine profile is required to bind a full XMM vector argument;
  Win64 caller entry `RSP+0x20` maps to callee entry `RSP+0x28`; hidden sret RCX stays separate from the RDX receiver;
  and an unassigned R12 read is not promoted to a formal argument. Its paired reports are
  [PartialEaxAndTruncatedPointerKeepMachineRanges](reports/semantic_model/S1_14PartialEaxAndTruncatedPointerKeepMachineRanges.md)
  and [VectorArgumentFifthStackAndHiddenSretPorts](reports/semantic_model/S1_14VectorArgumentFifthStackAndHiddenSretPorts.md),
  with raw Global DFG diagrams in [reports/global_dfg/abi/](reports/global_dfg/abi/). The partial-write fixture also
  asserts that every omitted P-code output range has an exact SSA output range backing it.
- [class_recovery_lifetime_integration_tests.cppm](class_recovery_lifetime_integration_tests.cppm) closes the S1.15
  stack-origin cases: it reuses an RSP-relative slot after an unknown-effect boundary, publishes a local stack address
  through a global pointer slot and follows it into a second function, and keeps an RCX receiver spill separate from
  its +0x20 pointee field. Its paired semantic and raw graph reports include traversals and verify frame-pointer
  omission. It also checks self and mutual recursion: function-relative stack fields remain visible, while alias
  queries return MAY when dynamic activation identity is unavailable; an acyclic frame remains exactly queryable.
- [class_recovery_decoy_integration_tests.cppm](class_recovery_decoy_integration_tests.cppm) completes the S1.16
  shared-helper negative case: independent Account and Car readers observe the same +0x10/8B slot, yielding distinct
  owner groups and one shared layout shape. Both origins then reach one untyped reader through separate callsites and
  through a real two-edge PHI. Resolver, relation, traversal, and paired-report assertions preserve source provenance
  without promoting layout compatibility to SameType or SameObject.
  `SymbolicUntouchedRegisterGetsStableSemanticPort` covers a direct call whose caller never reads or copies RCX: it
  verifies that the resolver's sparse implicit entry becomes a stable semantic endpoint with exact storage and
  source-to-callee bit ranges, survives snapshot reload, and emits the aggregate discovery span. Its paired reports are
  [semantic-model](reports/semantic_model/SymbolicImplicitEntryPortWithoutCallerCopy.md) and
  [raw Global DFG](reports/global_dfg/control_flow/SymbolicImplicitEntryPortWithoutCallerCopy.md).
- [class_recovery_virtual_family_integration_tests.cppm](class_recovery_virtual_family_integration_tests.cppm) begins
  S2.1 with an oracle-only Entity/Vehicle/Ped source family and explicitly encoded 0x20-byte base, derived payloads,
  and three-slot image tables. Generic Low P-code names, read-only image regions, and absolute relocations drive two
  CALLIND targets; machine and semantic reports preserve the canonical image evidence without feeding source names
  or declarations into the analyzer.
  Its S3.6 `KeepsVtableSlotOffsetOutOfInstanceFieldOwner` case deliberately uses `+0x20` for both the selected code
  slot and the method's instance payload. Assertions require separate table/instance owner groups, data-pointer roles
  for the table and receiver values, and a code-pointer role for the slot contents. See the paired
  [semantic-model report](reports/semantic_model/S3_6VtableSlotOffsetDoesNotBecomeInstanceField.md) and
  [raw Global DFG report](reports/global_dfg/control_flow/S3_6VtableSlotOffsetDoesNotBecomeInstanceField.md).
- [class_recovery_stress_tests.cppm](class_recovery_stress_tests.cppm) adds S3.7 adversarial control-transfer cases:
  a recovered local BRANCHIND switch stays separate from an unresolved CALLIND, while an RCX-adjusting tail thunk
  carries a fifth stack argument and the exact RAX result across one caller continuation. The tail case also checks
  backward and forward value-flow transitions, the caller's decoy stack slot, and the absence of a synthetic tail
  return frame while preserving exact RAX bit mapping with MAY confidence. See the paired [semantic-model report](reports/semantic_model/S3_7TailAdjustorKeepsOneReturnFrameAndFifthStackArgument.md),
  [tail-transfer Global DFG report](reports/global_dfg/interprocedural/S3_7TailAdjustorKeepsOneReturnFrameAndFifthStackArgument.md),
  and [BRANCHIND/CALLIND report](reports/global_dfg/control_flow/S3_7BranchindSwitchEdgesStaySeparateFromCallindDispatch.md).
- [class_recovery_type_capability_tests.cppm](class_recovery_type_capability_tests.cppm) verifies that pointee read
  and write requirements originate at real LOAD/STORE operations, propagate backward through pointer address
  arithmetic and matched Win64 call arguments, and remain isolated by callsite context. It checks schema-v32 pointer
  capability and value-to-memory map persistence plus schema-v31 migration without losing directional type bounds, captures aggregate
  propagation spans/logs, and writes a paired semantic-model/Global DFG report under
  [reports/semantic_model/](reports/semantic_model/) and [reports/global_dfg/](reports/global_dfg/).
  Its code-pointer constraint test checks that an unsized `code_pointer` use crosses a known-width exact transfer in
  the direction required by its lower/upper polarity, preserves semantic width zero, rejects unknown-width data-pointer
  evidence, and does not traverse a computed dependency. It also verifies the dedicated OTel count.
  Its exact-local-memory round trip stores one dword, reads that same current-memory version, and consumes the result
  as f32. It verifies the memory-reaching-definition derivation, full `[0,32)` mapping, backward type-use propagation,
  and dedicated projection span/log. The paired report is
  [semantic](reports/semantic_model/ExactLocalMemoryRoundTripCarriesTypeUse.md) and
  [raw Global DFG](reports/global_dfg/memory/ExactLocalMemoryRoundTripCarriesTypeUse.md).
  `PropagatesTypeUseAcrossSharedCrossFunctionFieldSlot` adds a second route: a reader constrains an exact `+0x10/4B`
  field to f32 and a separate writer stores an XMM1 value through the same caller-owned object view. It checks that
  a provenance-backed MAY `type_assignability` relation carries the use constraint across functions while creating
   neither exact-bit nor nominal-type identity. The schema-v58 round-trip preserves the directed rule, and a schema-v50 marker
   on that relation is rejected. A direct bounded-pass check confirms an exhausted field-row scan publishes a partial frontier.
  The pass caps its scan at 2,000,000 rows, candidate storage at 250,000 fixed-size rows, and output at 100,000
  relations, further limited by the build work budget. Its paired reports are
  [semantic](reports/semantic_model/SharedCrossFunctionFieldSlotCarriesTypeUse.md) and
  [raw Global DFG](reports/global_dfg/control_flow/SharedCrossFunctionFieldSlotCarriesTypeUse.md).
  `KeepsGuardedFieldSlotTypeUseWithinTheExactContext` exercises the same rule boundary on a compact synthetic fact
  model: the complete `type == 1` context propagates an f32 upper use between a LOAD result and a STORE value, while
  the separate `type == 2` context remains unlinked. This helper-level regression has no graph fixture or paired
  report because it directly constructs the canonical typed-context facts that the integration tests already cover.
  It also includes a guarded read/write pair whose predicate compares an unrelated local value; the solver rejects
  both rows and reports the `unrelated_guard_rejection_count` instead of attaching their type relation to the owner.
  `PropagatesGuardedFieldConstraintsThroughASharedCalleeByCallsite` builds two Low P-code callers that guard the same
  object field with different discriminator values, store different scalar interpretations, and pass the receiver to
  one shared reader. It checks that each STORE-to-LOAD MAY assignability relation uses its own caller's complete guard,
  exact receiver call-argument binding, and callsite provenance, with no sibling-route leakage or `ExactBits`/`SameType`
  inference. Its report includes both the raw Global DFG and a Mermaid route diagram with each call binding and
  context-qualified type-constraint edge:
  [semantic](reports/semantic_model/GuardedCallsiteFieldSlotConstraintsRemainPolymorphic.md) and
  [raw Global DFG](reports/global_dfg/interprocedural/GuardedCallsiteFieldSlotConstraintsRemainPolymorphic.md).
  `RelatesRepeatedUnguardedFieldReadsWithinOneFunction` covers two independent unguarded LOAD results from one exact
  owner-relative slot: their scalar lower/upper constraints interact through one MAY `compatible_type` relation, with
  both LOADs preserved as support and no `ExactBits` or `SameType` claim. Its aggregate span and lifecycle log expose
  the `same_function_unguarded_slot_count`. Rule set v35 records this additional slot-constraint behavior without a
  snapshot-schema change.
  `TransportsFieldSlotTypesAcrossMachineSameTypeOwnerViews` checks positive transport and rejects mismatched offsets,
  widths, ambiguous owner roots, and unsupported machine SameType rows. It verifies MAY certainty and provenance,
  bidirectional type-use propagation, owner-group separation, and aggregate OTel attributes and logging.
  `PropagatesTypeBoundsByStoreToLoadDirection` separately pins polarity: a STORE lower alternative reaches a LOAD,
  a LOAD upper requirement reaches the STORE, and the reverse lower/upper routes remain absent. It also protects the
  legacy symmetric rule for same-direction compatible observations. `PropagatesTypeUseAcrossMatchingPackedFieldCoordinates` proves that an identical packed lane map carries lower/upper
type use across its STORE/LOAD pair while an adjacent lane in the same word stays separate; it also checks the packed-map
work budget and telemetry. This canonical-fact regression complements the Low P-code packed extraction and recomposition
fixtures. `CarriesPointeeRequirementsAcrossFieldAssignability` proves that a STORE-side pointer alternative flows to the
LOAD and that distinct read/write pointee requirements flow backward through the same directed slot constraint without
creating value identity. `ConvergesDirectionalBoundsAcrossRecursiveAssignabilityCycle` checks that seeded lower
alternatives and upper requirements reach only the directionally reachable states in a recursive SCC, that a disconnected
rootless SCC invents no types, and that the certainty-aware worklist deduplicates cycle returns.
`ReportsFrontierWhenRecursiveConstraintPathExceedsBound` confirms a truncated type path marks the model incomplete and
names the first omitted value. Both tests assert the relevant span/log counters; these synthetic constraint tests do not
require report fixtures.
`BoundsTypeUseTransferWorkAndReportsFrontiers` forces the relation-row scan, eligible-relation, seed-row, unique-state,
and transition-attempt limits independently. It verifies that the deterministic analyzed prefix remains available,
unprocessed values are named by the matching frontier, and each partial outcome is reflected in aggregate telemetry.
- [class_recovery_regular_type_graph_tests.cppm](class_recovery_regular_type_graph_tests.cppm) verifies the public
  bounded regular type-shape query over machine-built fields and points-to facts. Its self-linked stack-local Node
  fixture requires a finite self-reference backed by a real pointer-field STORE and points-to membership, and checks
  recursive SCC telemetry and the paired diagram in
  [RegularRecursiveTypeGraphSelfPointer](reports/semantic_model/RegularRecursiveTypeGraphSelfPointer.md). The graph
  attaches context-compatible scalar and pointee-use facts by model-local provenance handles, and the diagram shows
  these as machine evidence annotations rather than source declarations. A synthetic query independently checks
  edge-budget and type-evidence-budget frontiers plus zero-budget rejection. A second Low-P-code integration invokes
  one guarded helper from two independent callers, verifies zero-adjustment field projection, and checks that caller
  and helper contexts remain separate while the graph attaches the helper's exact local pointee-use route. A synthetic
  pointer-slot fixture verifies read covariance, write contravariance, open-target certainty weakening, sibling-context
  rejection, upper-bound/capability filtering, separate provenance handles, OTel output counts, and the explicit type-
  constraint work budget. Opposing read/write requirements are also classified as a recursive SCC in the directed
  constraint graph, while a one-way covariance edge stays acyclic and neither is confused with recursive object layout;
  span and structured-log counters expose that distinction. A further synthetic case composes a contravariant parent
  with nested read and write requirements, checking that the nested read preserves the reversed endpoints and the
  nested write reverses them again; the graph query reports separate counts for both variance directions. These
  shape constraints never become points-to or identity edges. Recursive common-field projection now has a synthetic
  nested pointer pair whose regular equation self-closes;
  the test checks the parent-to-child and self-dependency provenance, recursive equation SCC labeling, and absence of
  `SameType`/`ExactBits` fabrication. A packed decoy maps equal-width values to different physical lanes and must not
  decompose, while a six-by-six points-to alternative fixture proves the recursive work cap returns a partial prefix
  with every retained proof edge. Affine slots remain outside this decomposition. A sibling-edge case confirms
  that identical guard display text cannot bypass typed CFG-edge matching; see the paired
  [semantic-model report](reports/semantic_model/RegularTypeGraphGuardedSharedHelperProjection.md) and
  [raw Global DFG report](reports/global_dfg/control_flow/RegularTypeGraphGuardedSharedHelperProjection.md). A
  three-function A -> B -> C -> A fixture then verifies that a field view crosses two callsites, keeps one ordered
  provenance link per hop, survives snapshot reload, and stops when a projected row re-enters its recursive call SCC;
  its telemetry also verifies that the three call edges, DFS finish order, and visitation rows release only after SCC
  membership has been retained for the bounded field walk. The post-worklist release span/log then verifies that all
  three function labels and the single recursive component were used through the cycle cutoff and reclaimed with zero
  remaining rows. Its paired reports are
  [semantic](reports/semantic_model/RegularTypeGraphTransitiveCycleSafeFieldProjection.md) and
  [raw Global DFG](reports/global_dfg/interprocedural/RegularTypeGraphTransitiveCycleSafeFieldProjection.md). A
  computed `base + index * 0x20` receiver then proves a callee's `+0x08` field projects with the caller's exact RDX
  occurrence and stride, without asserting that the base and selected element are the same value or object. The public
  regular type-shape graph and snapshot codec retain this affine coordinate. It also proves that the temporary
  call-binding receiver-address map is populated for this route, reports its nested index-term payload and a zero
  remainder at its last-consumer boundary, and mirrors the release counts in a structured log; the projected field
  and snapshot retain the same coordinate after that map is gone. The same case confirms the actual field-projection
  work queue and scheduled-pair dedup set contain matching nonempty rows, record that the work budget was not hit,
  and release to zero with matching span/log counts after the field and snapshot have been checked. Additional lifecycle
  assertions verify that all three per-field hop/original-row vectors covered every durable field before release, that
  each vector is empty afterward, and that span/log counts agree. See its paired
  [semantic report](reports/semantic_model/RegularTypeGraphAffineCallReceiverProjection.md) and
  [raw Global DFG report](reports/global_dfg/control_flow/RegularTypeGraphAffineCallReceiverProjection.md).
  `ClassRecoveryRegularTypeGraph.RebasesScalarIndexArgumentForAffineFieldProjectionPerCallsite` exercises a helper
  that computes `base + index * 0x20 + 8` from separate pointer and scalar arguments. Two calls pass distinct index
  values; the caller projections must substitute the exact callsite actuals independently, retain the 0x20 stride and
  +0x08 field offset, and avoid `ExactBits` across the two indexes. The test also checks the bounded relation-handle
  index's substitution counts and OTel/log release evidence. Its paired reports are
  [semantic](reports/semantic_model/RegularTypeGraphScalarIndexCallArgumentProjection.md) and
  [raw Global DFG](reports/global_dfg/control_flow/RegularTypeGraphScalarIndexCallArgumentProjection.md).
  `ClassRecoveryRegularTypeGraph.RebasesComputedScalarIndexArgumentForAffineFieldProjectionPerCallsite` exercises a
  helper that zero-extends its 32-bit formal before computing `index + 1` in 64 bits and then applies `PTRADD` with
  stride 0x20. The field view must rebase the formal to each exact caller actual, add one stride to the field offset,
  and preserve the two callsite coordinates independently. The paired reports visualize both routes and the derived
  +0x28 field offset:
  [semantic](reports/semantic_model/RegularTypeGraphComputedScalarIndexCallArgumentProjection.md) and
  [raw Global DFG](reports/global_dfg/control_flow/RegularTypeGraphComputedScalarIndexCallArgumentProjection.md).
  `ClassRecoveryRegularTypeGraph.ProjectsIndexedCallerGuardOntoExactSharedElement` extends the caller-side case to
  `items[(uint64_t)index + 1]`: the 32-bit index is zero-extended before increment, then used by `PTRADD` with a
  0x20-byte stride. Two callers guard the selected element's discriminator with different constants and pass that
  same computed element to one shared helper. The invocation route must stop at the already indexed object root,
  retain the exact caller COPY and call binding at MAY certainty, and avoid treating PTRADD base/index/stride as
  competing pointer aliases. Assertions and reports check the matching `+0x28` caller guard and `+0x30` projected
  helper field, distinct caller contexts/index identities, and computed-address provenance. See the paired
  [semantic report](reports/semantic_model/IndexedCallerGuardsProjectToExactSharedElement.md) and
  [raw Global DFG report](reports/global_dfg/control_flow/IndexedCallerGuardsProjectToExactSharedElement.md).
  `ClassRecoveryRegularTypeGraph.ProjectsAffineArrayGuardOnlyToMatchingCallsiteIndex` guards and writes `base[i]`,
  then calls one helper with `i` and again with a distinct `j`. The callee checks `base[index].tag` before reading its
  payload. The test requires exact per-call affine-index substitution, allows the caller's guarded STORE-to-LOAD
  MAY type relation only for the matching `i` call, and keeps the `j` route explicit as a guarded-projection
  frontier without inventing value/object identity. OTel span attributes and the aggregate structured log verify
  both the accepted guarded candidate and rejected route; paired reports include traversal diagrams from `i` and
  `j`:
  [semantic](reports/semantic_model/RegularTypeGraphGuardedAffineArrayCallProjection.md) and
  [raw Global DFG](reports/global_dfg/control_flow/RegularTypeGraphGuardedAffineArrayCallProjection.md).
  `ClassRecoveryRegularTypeGraph.ComposesAffineArrayGuardAcrossTwoCallsiteHopsWithoutCrossIndexLeakage` adds a
  call-only relay whose RDX index exists only as a symbolic implicit-entry port. It proves that the exact `i` guard
  and affine selection compose through relay to reader, while the separate `j` route receives no STORE-to-LOAD type
  relation. The shared relay projection remains an explicit frontier because the relay itself has no local guard.
  Assertions check MAY certainty, both call-boundary provenance handles, no fabricated identity, rejection counters,
  and forward traversals from both indexes. Paired reports are
  [semantic](reports/semantic_model/RegularTypeGraphGuardedAffineArrayTwoHopCallProjection.md) and
  [raw Global DFG](reports/global_dfg/control_flow/RegularTypeGraphGuardedAffineArrayTwoHopCallProjection.md).
  The focused `ClassRecoveryTypeCapabilityConstraints.KeepsGuardedFieldSlotTypeUseWithinTheExactContext` contract
  regression also includes an implicit ABI entry port as a second conjunct beside the object discriminator. This
  ensures a local guard route is not discarded merely because its scalar operand has no local DFG entry node.
  `ClassRecoveryTypeCapabilityIntegration.RebasesScalarGuardAcrossCallOnlyRelayByExactAndAffineActuals` extends that
  case across a call-only relay. The reader checks `object->tag == 1` and `selector == 7`; callers cover an unchanged
  full-width `COPY`, an overwritten actual, a byte-one `SUBPIECE`/`INT_ZEXT`, `selector + 1`, wrapping
  `UINT32_MAX + 8`, same-width `selector - 1`, and deliberately unsupported `1 - selector` (which also evaluates to
  7 modulo 2^32 for the selected input). Only the exact alias and supported same-width affine equality routes receive
  MAY STORE-to-LOAD type constraints. Computed results remain outside the selector's exact-value group; their
  arithmetic operations and source values are retained as proof provenance while equality is normalized modulo the
  operand width. Overwritten, partial-width, and reversed-subtraction routes receive no relation, and unsupported
  transformations remain explicit frontiers.
  The fixture also exercises structurally equivalent guard contexts with
  different IDs, deduplicated call/formal provenance, and OTel/log counters for lookup rows, context aliases, hops,
  affine expression depth, missing bindings, and ambiguity. Its paired reports are
  [semantic](reports/semantic_model/ScalarGuardRebasesAcrossCallOnlyRelay.md) and
  [raw Global DFG with traversal](reports/global_dfg/interprocedural/ScalarGuardRebasesAcrossCallOnlyRelay.md).
  `ClassRecoveryRegularTypeGraph.RebasesComputedIndexAcrossTransitiveCallProjectionHops` composes a 16-bit caller
  formal through a relay that zero-extends and increments it before calling the field-reading leaf. The report checks
  that the final field equation is `base + 0x28 + index * 0x20`, retains both immediate projection-parent links, and
  traverses from the caller and relay values through the CFG/DFG call path. OTel span and structured-log assertions
  cover the affine expansion count and zero overflow/frontier count. Its paired reports are
  [semantic](reports/semantic_model/RegularTypeGraphTransitiveComputedIndexCallProjection.md) and
  [raw Global DFG](reports/global_dfg/interprocedural/RegularTypeGraphTransitiveComputedIndexCallProjection.md).
  `ClassRecoveryRegularTypeGraph.CompactIncomingIndexesPreserveCopyAndAdjustorTraversal` follows a call receiver
  backward through an exact register COPY and a contextual `+0x08` address adjustment, then checks the projected field
  at `+0x10`. It verifies that computed address arithmetic remains distinct from exact/same-object identity and that
  the compact incoming-relation range indexes preserve candidate order, exercise both lookup paths, report their
  temporary capacity/release, and emit matching structured-log counters. The same route exercises the formal pointer
  width index, checks its first-evidence deduplication arithmetic and successful width lookup, and verifies its release
  telemetry and lifecycle-log parity. Its formal field and call-binding ranges retain their row counts and successful
  range-query order, then prove that the seed-field range is released before receiver traversal and the binding range
  is released after the transitive worklist.
- [class_recovery_packed_demand_integration_tests.cppm](class_recovery_packed_demand_integration_tests.cppm)
  verifies that packed-value demand is propagated backward through width-preserving copies before Class Recovery
  selects memory reads for transparent range-flow queries. Its single eight-byte read feeds independent floating and
  integer SUBPIECE lanes, with paired semantic and raw value-flow reports at
  [PackedDemandAcrossExactCopyBeforeSubpiece](reports/semantic_model/PackedDemandAcrossExactCopyBeforeSubpiece.md)
  and [the bitfield Global DFG report](reports/global_dfg/bitfields/PackedDemandAcrossExactCopyBeforeSubpiece.md).
- [class_recovery_packed_integration_tests.cppm](class_recovery_packed_integration_tests.cppm) also verifies endian-
  aware packed ranges: big-endian byte lanes reverse physical byte position but preserve bit numbering inside each
  byte, while missing endian metadata keeps the physical LOAD and withholds a guessed logical field range. Fields
  retain paired coordinates even when one logical lane maps to one different physical interval, and schema-v31
  migration drops those unavailable mappings. Paired
  reports are [here](reports/semantic_model/PackedBigEndianAndUnknownEndianProjection.md) and
  [here](reports/global_dfg/bitfields/PackedBigEndianAndUnknownEndianProjection.md).
  Its scatter/gather update fixture increments a field extracted from value bits [4,12), then uses INSERT and STORE
  to write it back. Both semantic rows retain value-to-memory segment pairs; the raw report traverses from the lane
  backward to LOAD and forward through the computed INT_ADD, INSERT, and STORE. See the paired
  [semantic report](reports/semantic_model/PackedBigEndianScatteredReadAndWriteRanges.md) and
  [raw bitfield report](reports/global_dfg/bitfields/PackedBigEndianScatteredReadAndWriteRanges.md).
- [class_recovery_dispatch_integration_tests.cppm](class_recovery_dispatch_integration_tests.cppm) verifies a
  covariant pointer return through a secondary-base thunk. The non-null path receives the `+0x10` view adjustment,
  the null path reaches the merge unchanged, and the caller's `+0x08` field read is traced from the thunk result.
  See [the semantic-model report](reports/semantic_model/CovariantPointerReturnPreservesNullBeforeSecondaryBaseAdjustment.md)
  and its paired [raw Global DFG report](reports/global_dfg/memory/CovariantPointerReturnPreservesNullBeforeSecondaryBaseAdjustment.md).
  It also installs two independent vbptr relocations and signed i32 vbtable entries whose `+0x38` and `-0x18`
  adjustments resolve to one virtual-base address. Before semantic construction, the raw oracle reads both encoded
  table entries, checks their signed little-endian bytes, and pins each four-byte LOAD to its exact Low P-code ordinal;
  the same case proves that each displacement is sign-extended before address arithmetic. It then changes only one
  table entry to prove the new model splits the views while the prior immutable model stays intact. A missing external table entry retains the exact local field
  `+0x08` while leaving its pointer origin and relation to the complete object unresolved. These cases assert image
  read provenance, field ownership, same-object and subobject relations, frontiers, and build telemetry; each emits a
  semantic-model report and a paired raw Global DFG report with backward and forward traversals. The same raw stage
  also checks the vptr and method-slot relocations and the final LOAD-to-CALLIND operand path.
- [class_recovery_target_overlay_integration_tests.cppm](class_recovery_target_overlay_integration_tests.cppm)
  implements S3.1 by rebuilding seven fresh semantic models from one unchanged set of four local graphs while the
  initial immutable CALLIND target overlay advances through T0-T6. It verifies candidate and call-argument support
  replacement, open-residual uncertainty, current `kind == 3` only for closed preserving/mutating candidate sets,
  stable independent `+0x00` evidence, unchanged graph/target revisions, and persistence of each selected target fact.
  Every stage writes a semantic-model report and a matching raw Global DFG report under the existing report
  categories, making target additions, removals, closure, and reopening directly comparable.
  `ClassRecoveryStaticDispatchIntegration.DiscoversAndRetractsRelocationBackedVirtualTargets` also checks that
  recursive CALLIND-expression evaluation uses dense value/operation/memory row views instead of per-query pointer
  maps; its build-span and completion-log row counters must all be nonzero for the image-backed fixture.
  `ClassRecoveryStaticDispatchIntegration.ExternalObjectDispatchShapeRemainsUnknown` closes S3.13 with an externally
  supplied receiver, dependent `LOAD [p+0]` / `LOAD [vfptr+8]` operations, and one unresolved `CALLIND`. It verifies
  both exact field offsets and code-pointer use while requiring an empty candidate set, residual unknown target
  state, no invented image/table/constructor facts, and paired reports with backward and forward slices from both
  loaded values.
  `ClassRecoveryCloneProvenanceIntegration.ClonesWrapperAndInlineLoweringKeepDistinctEvidence` closes S3.14's
  provenance and field-shape case: two address-distinct cloned readers, one direct wrapper, and one inline-expanded
  LOAD retain three independent field rows while sharing one observed layout shape. It rejects SameType/SameObject
  conclusions for independent caller inputs and verifies every real call edge. Its paired [semantic-model report](reports/semantic_model/S3_14CloneInlineWrapperProvenance.md)
  and [raw Global DFG report](reports/global_dfg/control_flow/S3_14CloneInlineWrapperProvenance.md) show the call
  graph, three field accesses, and backward/forward traversals. `ClassRecoveryScale.LongCopyAddChainRetainsFieldRoute`
  sends a pointer through 1,024 alternating COPY/ADD operations and requires both class recovery and Global DFG
  traversal to retain the exact +0x10 LOAD; aggregate operation telemetry is checked without per-operation spans.
  The canonical positive-route test fixes the image layout to the plan's left/right vbptr slots at `+0x08` and `+0x20`,
  uses signed table entries `+0x38` and `+0x20`, and emits the right-hand route first in Low P-code. It requires both
  `SubobjectAt(+0x40)` relations to cite their own table LOADs, one shared field owner, and a separate right-base
  view at `+0x18`. Its paired [semantic-model report](reports/semantic_model/VbtableCanonicalPositiveRoutesConverge.md)
  and [raw Global DFG report](reports/global_dfg/control_flow/VbtableCanonicalPositiveRoutesConverge.md) show the
  table bytes, address routes, and backward/forward traversals. It also confirms the consumed address-support rows
  are released while their MUST SameObject relation and both LOAD supports remain durable. The backward raw traversal
  is explicitly partial at
  the image-backed memory boundary; exact image bytes are rendered separately and the semantic model is complete.
  The original negative-offset route, table-only mutation, and unknown-table frontier have their own paired reports:
  [shared virtual base](reports/semantic_model/VbtableRoutesResolveOneSharedVirtualBase.md),
  [table mutation](reports/semantic_model/VbtableDataMutationRetractsSharedVirtualBase.md), and
  [unmapped entry](reports/semantic_model/UnmappedVbtableEntryRemainsUnresolved.md), with raw graphs under
  [reports/global_dfg/control_flow/](reports/global_dfg/control_flow/).
  `CallsThroughEachDiamondViewKeepDistinctReceivers` adds three calls to one method through the complete `VLeft*`,
  `VRight*` at `+0x18`, and vbtable-resolved `VBase*` at `+0x40` views. It computes all three table targets before the
  calls, checks each distinct receiver-to-`RCX` candidate relation and exact vbtable-LOAD provenance, and retains the
  residual unknown target alternative. Its paired [semantic-model report](reports/semantic_model/DiamondDispatchKeepsThreeReceiverViewsDistinct.md)
  and [raw Global DFG report](reports/global_dfg/control_flow/DiamondDispatchKeepsThreeReceiverViewsDistinct.md)
  show the call routes and traversals. Raw backward traversal from the virtual-base receiver remains explicitly
  partial at the image-backed LOAD boundary; the semantic model records the supported `+0x40` view, and the report
  keeps the two levels distinct. `TracksVbptrTableSelectionAcrossConstructionPhases` closes the remaining S2.8
  construction-phase vbptr case: two exact vbptr STORE/LOAD routes select separate vbtable and vtable candidates,
  and the first route proves `SubobjectAt(+0x40)` from its signed table LOAD. After the first `CALLIND`, the second
  candidate is retained but no second MUST layout relation is claimed because the call leaves memory effects open.
  The fixture also requires the first table-backed relation to remain durable while the relation-key sets and pending
  relation buffer report a zero-row release boundary through span and structured-log telemetry.
  Its paired [semantic-model report](reports/semantic_model/VbptrConstructionPhaseTableSelection.md) and
  [raw Global DFG report](reports/global_dfg/control_flow/VbptrConstructionPhaseTableSelection.md) show both phases,
  traversals, and the unresolved boundary. The same phase
  fixture now dispatches through the Entity table before the derived Vehicle vptr store and through the
  Vehicle table after it, pinning base-to-derived chronology without carrying both candidates into one call. This
  covers S2.2 while retaining a residual unknown alternative at every dispatch. The
  `VtableDiscoveryUnlocksMoreDiscovery` scenario separately proves the initial image relocation, initially empty
  writable slot, raw CALLIND operands, and reader field access before accepting later semantic feedback rounds. The
  PHI-owner stress case validates each raw SSA input against its exact CFG edge occurrence before asserting prohibited
  SameObject/SameType claims. The S2.9 phase case
  orders base/derived vptr stores, derived/base destructor-slot calls, a two-function direct-call wrapper chain to an
  unresolved external deallocator, and a Ped vptr at the reused address. It checks the current table slot and reaching
  STORE for every CALLIND, keeps incomplete target sets explicit after earlier calls, and splits the later field view
  when the callee's possible lifetime effect propagates through both wrappers.
  `JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder` adds a branch where only one predecessor crosses an
  unresolved call and the lower-address merge block appears before the call block in the raw graph. The semantic view
  is computed from reachable CFG predecessors, gives the post-merge access a separate lifetime key, marks it
  incomplete, and records a `lifetime_history_join_is_ambiguous` frontier. Its semantic and raw graph reports include
  forward and backward traversals from both field reads. It also checks that the uncertainty-operation membership,
  emitted-frontier deduplication keys, and address-support staging are released after object-view projection while the
  durable frontier remains present, and that this release precedes compact field-index construction.
  Together these cases close the S2.9 fixture gate: constructor/destructor chronology and address reuse are checked
  against exact STORE/LOAD/relocation routes, while unresolved deallocation remains a possible lifetime end and never
  becomes an unsupported must-destroy or universal destructor claim.
  `MarksLoopCarriedLifetimeHistoryIncomplete` sends an opaque call around a self-loop while the same stable pointer is
  read on both sides of the call. The finite static boundary set converges without unrolling iterations, and the
  shared abstract view remains incomplete with an explicit lifetime-history frontier.
  `ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct` now checks explicit
  PointsTo and Escape facts: the global pointer slot has an absolute-storage region, the published pointer reaches
  the publisher's stack-frame region at entry-RSP-0x20, and the escape row retains that coordinate. Its snapshot
  round-trip preserves the coordinate; the schema-v28 compatibility path leaves the unavailable offset unknown.
  Aggregate spans report coordinate-bearing PointsTo counts. See the paired
  [semantic report](reports/semantic_model/S1_15StackEscapePointerSlotReuse.md) and
  [raw Global DFG report](reports/global_dfg/memory/S1_15StackEscapePointerSlotReuse.md).
  `RecursiveStackFramesKeepAliasCertaintyOpen` exercises an iterative call-graph SCC pass on one self-recursive
  function and one mutually recursive pair. Exact stack access coordinates for all four fixtures enter the memory
  overlay with their owning function retained; recursive aliases remain MAY across potentially distinct activations,
  while the acyclic control proves exact same-slot alias and adjacent-slot disjointness. A recursive coordinate is
  usable in a root query but does not identify a deeper frame. Schema-v38 round-trip preserves the explicit ambiguity
  marker, and the paired reports show query results beside each raw function graph. The same fixture checks the post-
  SCC scratch release, the exact three forward/reverse call edges released after effect propagation, release ordering
  before local CFG epoch rows, zero remainders, and matching lifecycle logs.
  `AppliesExternalLifetimeEffectContracts` builds the same graph with exact-address external summaries that forbid
  or permit lifetime termination, verifies the resulting shared versus split field views and boundary frontier,
   round-trips the contract through current schema-v58 persistence, checks span attributes, and emits paired semantic/raw
  reports for both interpretations. It also reverses provider order for multiple lifetime/no-write contracts and checks
  canonical compact-row ordering, stable model identity, and handoff span/log accounting. The handoff metrics
  distinguish the no-write ordinal directory released after insertion from the lifetime lookup directory retained
  through epoch assignment; its later release span verifies the last consumer and zero remaining bytes. Unit tests
  reject duplicate IDs and duplicate exact targets in both contract families after ordinal sorting.
  `ClassRecoveryOpaqueCallbackIntegration.KeepsRegistryUnknownUntilOneScopedRelationIsInstalled` registers one
  callback with two different captured contexts, proves that the default graph leaves all opaque effects unknown, and
  applies a contract to only the first registration plus one later dispatcher. It checks the callback pointer,
  captured context and event-value source ranges, the guarded callback field read, hypothesis strength, exact callsite
  provenance, schema-v51 round-trip, structured span/log counters, and paired categorized reports. The diagrams keep
  asynchronous context/event relations separate from synchronous call edges.
  `ClassRecoveryVirtualFamilyIntegration.ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown`
  starts from each CALLIND's exact object-vptr relocation, distinguishes its table address point from the selected
  method slot, validates the Itanium `type_info` and MSVC x64 Complete Object Locator shapes, and keeps mapped arbitrary
  bytes unresolved. It checks digest-only provenance, query explanations, current schema-v51 persistence and schema-v23
  migration, structured spans/logs, and emits paired semantic-model and raw Global DFG reports. See
  [the metadata report](reports/semantic_model/S2_10OptionalVtableMetadataSchemas.md) and its paired
  [raw graph report](reports/global_dfg/control_flow/S2_10OptionalVtableMetadataSchemas.md).
  `ClassRecoveryVirtualFamilyIntegration.EquivalentFieldEvidenceSurvivesDirectIndirectAndInlineLowering` compares
  three exact +0x10/8-byte LOADs from a direct helper, a real vptr-backed CALLIND target, and an inline-expanded body.
  It requires exactly the two source call boundaries, preserves the unrelated inline object view, and rejects a
  declared but unread +0x18 field. Its paired [semantic-model report](reports/semantic_model/S2_11DirectIndirectInlineFieldEquivalence.md)
  and [raw graph report](reports/global_dfg/control_flow/S2_11DirectIndirectInlineFieldEquivalence.md) render all
  three field-value traversals and the actual vptr/slot path.
  `ClassRecoveryPoolLifetimeIntegration.KeepsReusedPoolSlotVptrViewsInSeparateLifetimeEpochs` selects a pool slot
  with `PTRADD(index, 0x20)`, resolves Vehicle and Ped dispatch from separate relocation-backed tables, and checks
  that field groups and receiver interpretations stay distinct after an opaque possible lifetime end. Its
  [semantic-model report](reports/semantic_model/PoolPointerVptrLifetimeEpochs.md) and paired
  [raw Global DFG report](reports/global_dfg/memory/PoolPointerVptrLifetimeEpochs.md) show the affine slot path,
  phase-specific target provenance, lifetime frontier, and traversals.
  `PersistsAndValidatesBuildPolicyManifest` round-trips deterministic work/query controls, rejects a changed policy
  row whose digest was not updated, and confirms schema-v15 migration leaves unavailable build settings unspecified.
  `VtableDiscoveryUnlocksMoreDiscovery` first resolves an image-relocated CALLIND to a writer callee, then uses the
  callee's interprocedural global STORE to discover a second CALLIND target in a later immutable overlay epoch. It
  verifies that the second callee's +0x20 field is included, that residual unknown remains open, and that no derived
  target is published to shared Global DFG state; it emits paired semantic-model and raw graph reports. The test also
  proves all durable machine-read facts remain after the static-dispatch interning map is released before metadata
  probing, with matching span/log row counts and a zero remaining entry count.
  `ClassRecoveryVirtualFamilyIntegration.ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown`
  additionally checks that the relocation-by-place map is released after its metadata-probe loop and before memory
  state projection, while both supported schemas, the unresolved decoy fact, and snapshot metadata remain intact.
  Its release span/log agree on populated map entries, relocation-source count, scoped byte estimate, last consumer,
  and zero residual entries. The same case verifies `metadata_rows_by_identity` has exactly one entry per durable
  metadata fact before release, then checks its zero remainder and span/log parity while the metadata snapshot still
  round-trips unchanged.
- ClassRecoveryDispatchIntegration.NewMayTargetInvalidatesGuarantee uses one loop-carried CALLIND whose canonical
  RAX PHI joins a read-only image relocation with a backedge reload. The initially discovered preserving target writes
  a mutator address into the shared slot; feedback then adds the mutator as a MAY candidate at the same static callsite.
  The fixture proves that the historical tag guard and payload field remain visible, while no complete must-current
  tag fact crosses the open call effect. It emits paired semantic-model/raw-DFG reports and traverses both the tag
  value and indirect-target PHI.
- `ClassRecoveryStaticDispatchIntegration.KnownTableAndExternalVptrAlternativeRemainOpen` joins two branch-local
  stores to one active vptr slot before a single CALLIND. A read-only table relocation yields one known installed
  method while an unmapped external table slot remains unresolved. Assertions require both image-read records, the
  known method's +0x20/8 field, an explicit residual target frontier, and the bounded build-span candidate count.
  Its paired reports preserve the CFG split, target-expression flow, exact relocation, unresolved read, and open target
  remainder.
- ClassRecoveryControlTransferIntegration.ExceptionalAndNoReturnTransfersKeepPathsSeparate supplies a typed exception
  handler edge beside a normal call return, then calls a callee whose `FunctionSnapshot::no_return` fact is true while
  the machine `FlowInfo` still permits fallthrough. It checks the exception predicate remains unknown, the graph
  derives a typed no-return edge and stops the normal path, and the post-call read cannot be promoted beyond
  unreachable/unknown evidence. It also verifies the handler's unresolved guard does not contaminate the known normal
  continuation. Its paired reports show both routes and the dead block explicitly.
- `ClassRecoveryControlTransferIntegration.UnsupportedTerminalTransferRemainsAnOpenFrontier` supplies a provider-
  terminal CALLOTHER whose transfer destination is unsupported, then includes a later decoded field read. It requires
  an explicit unresolved CFG edge and telemetry count, keeps the later read unknown rather than unreachable, and
  preserves the exact earlier +0x08 MUST read without a stale opaque-unwind guard. Its paired reports show the open
  CFG route and backward/forward data slices.
- `ClassRecoveryGuardContextIntegration.KeepsPacketOverlayLayoutsConditionalAndNonHierarchical` reads a 16-bit
  opcode followed by overlapping four-byte and eight-byte payload LOADs at the same offset under opcodes 5 and 6.
  It checks that public object queries retain the separate exact guard contexts, raw discriminator evidence maps each
  branch to its own access, and the aggregate observed shape is treated as an evidence envelope rather than one
  simultaneous layout. The paired report preserves the packet, tagged-union, and network-buffer alternatives without
  inferring inheritance, a vptr, allocation bounds, or SameType.
- `ClassRecoveryPointerViewIntegration.SeparatesEmbeddedSubobjectFromPointerDereferenceAndCallAdjustment` distinguishes
  an inline access at owner `+0x1c`, a pointer slot at `+0x28` whose child is read at child `+0x14`, and a direct-call
  receiver adjustment of `+0x08` that projects the callee's local `+0x10` read to owner `+0x18`. It checks the public
  call-input resolver, reversible address and projection evidence, distinct owner/pointee views, and both directions
  of the DFG traversal. The paired report sketches match the actual Low P-code and do not claim source nesting solely
  from pointer arithmetic.
- [class_recovery_shared_handler_integration_tests.cppm](class_recovery_shared_handler_integration_tests.cppm)
  implements S3.2 with one shared handler reached through an ordinary callback field and a virtual table slot. The
  paired reports keep the Task callback read, VirtualEntity vfptr read, table-slot read, and both callsite receiver
  bindings separate; assertions reject callback-as-vfptr classification and SameType/SameObject conclusions from
  shared code identity. See the [semantic-model report](reports/semantic_model/S3_2SharedHandlerCallbackAndVirtualReceivers.md)
  and its paired [raw Global DFG report](reports/global_dfg/interprocedural/S3_2SharedHandlerCallbackAndVirtualReceivers.md).
- `ClassRecoveryStress.LinkedNodeCycleKeepsPointerViewsSeparateAndTerminates` follows nullable `World.head` and
  `World.last` roots through a bounded loop-carried `FxLink` PHI. It checks the exact `+0x00`/`+0x08` World slots,
  recursive `next` at `+0x00`, scalar `value` at `+0x10`, and a separate `next->value` owner reached only on the
  `next != nullptr` branch. A reciprocal-link helper and same-pointer splice call exercise pointer stores and
  callsite-specific exact actuals without asserting that the static list nodes are one runtime allocation. Both
  [semantic-model](reports/semantic_model/S1_10LinkedNodeCycleKeepsObjectViewsSeparate.md) and [raw Global DFG](reports/global_dfg/control_flow/S1_10LinkedNodeCycleKeepsObjectViewsSeparate.md)
  reports show traversal routes.
- [class_recovery_stress_tests.cppm](class_recovery_stress_tests.cppm) verifies that edge-specific PHI alternatives
  retain two distinct object sources and two distinct contexts when both alternatives reach the same field offset.
  It rejects unsupported same-object and same-type conclusions, checks a loop-carried object pointer with a bounded
  back-edge PHI, preserves duplicate parallel PHI edge slots without inventing extra objects, and follows a pointer
  stored in an absolute global slot from one function to a pointee field read in another. The global-slot case keeps
  storage identity separate from pointee identity; a companion case keeps two unrelated writers as distinct may
  alternatives when a third function reads the shared slot. A loaded pointer-slot fixture proves the second LOAD's
  +0x08 field has a distinct pointee owner and renders the forward path from pointer contents through address
  arithmetic to the child LOAD. `ClassRecoveryStress.MultipleBackedgePointerPhiPreservesEveryEdgeAlternative` adds
  an entry value plus two separate loop back-edge inputs to one receiver PHI, verifies their +0x10/+0x20 pointer
  updates and post-exit-guard +0x08 read, rejects false must-same-object conclusions, and writes paired raw-DFG and
  semantic-model traversal reports. Identity tests verify insertion-order and unrelated image-revision stability, plus
  invalidation after Low P-code, ABI-profile, or machine-effect-profile changes. Tag propagation also checks that a
  later stronger alternative proof reaches downstream bindings. Both global-slot cases write explicit cross-function
  traversals in the semantic-model and raw Global DFG reports. A scalar typing fixture keeps float/integer comparison
  inputs distinct from Boolean results and verifies Boolean operator outputs. The unresolved-CFG fixture also checks
  that a field-coverage frontier retains its unique guard context without claiming complete execution coverage. A
  body-replacement mutation checks that unique stale field evidence is retracted from the new model generation while
  the previously published snapshot stays immutable. A second mutation removes one of two independent supports and
  verifies that the remaining field observation survives alongside the newly added range. M14 also changes a real
  two-function ABI adjustor from -0x10 to -0x18, checking callsite-scoped receiver arithmetic, separate related pointer
  views, the callee's +0x20 field row, materialized caller-owned +0x10/+0x08 rows, snapshot provenance, and retraction
  after body replacement. The fixture also checks that pointer-formal call-input cache hits preserve those relations
  while cache rows are released before memory-state projection, with span and structured-log lifecycle metrics. The
  same fixture now checks the formal-directory release after prepass construction and that every interprocedural
  address root transfers to its owning function's worklist before the address-value index stage. The M13 recursive-support
  replay removes the sole external caller from an A-to-B-to-C-to-A component and checks that its call-input fact is
  retracted while direct SCC transfers remain only as possible flow; cycle closure cannot promote same-object identity
  to must evidence. The mutation also checks the earlier immutable model still owns its original seed fact, and compares
  the final model against an independent cold rebuild. A third mutation installs and removes the body for a
  previously known CALLIND entry, checking pending-target wakeup, field-evidence retraction, and unchanged caller
  graph identity. The cancellation mutation cancels a rebuild after the first graph enters the staging node scan,
  re-enters the paged Global DFG inventory from the caller-owned callback, checks the typed failure and stage span,
  and proves a held prior generation still answers queries and serializes
  byte-for-byte identically. A large-function cancellation case also stops semantic use-role extraction after its
  first 256-operation batch and verifies the bounded stage counters, callback re-entry, and unchanged prior snapshot.
  A 257-function inventory case cancels after 256 metadata rows, re-enters the page API from the callback, verifies
  the inventory-stage telemetry, and checks the prior semantic generation remains byte-for-byte unchanged.
  It intentionally omits a full DFG Mermaid report because the stress graph exceeds the validator's 500-edge limit;
  this test checks cancellation lifecycle rather than graph semantics. The cache-reload mutation restores both portable source graphs and the semantic snapshot
  in fresh services, checks stable-content identity and lookup, then replaces one body to prove the old handle does not
  bind to recycled local IDs. The mutation-order replay installs caller and target in opposite orders, adds and removes
  the same caller and target graphs, removes the target, and reloads the final source snapshot before comparing canonical
  model identities. A separate bounded replay replaces two independent reader bodies in opposite orders and compares
  both results with a cold reconstruction while checking the exact per-function read-support counts. The S1.11 array
  fixture combines a `ParticleBatch` AoS whose 32-bit index is zero-extended before `i << 4`, a 20-byte record whose
  `((i << 2) + i) * 4` chain must normalize to stride 20, a negative same-width wrapping shift, a two-dimensional
  grid with independent row/column strides, and three count-guarded SOA pointer lanes. It verifies the AoS `z` field
  at `+0x18` and flags at `+0x1c`, preserves both `i < count` and `i < 32`, keeps grid bounds conjunctive, and rejects
  merging the AoS, grid, and three SOA array owners. The flags read-modify-write retains its physical four-byte row
  beside any machine-level bit-range projections; those projections do not establish a source-level C bitfield. The
  wrapping shift stays an opaque pointer view with no inferred stride. Traversals begin at exact and wrapped shift
  results, the strength-reduced multiply, grid field address, and SOA scale. See the paired
  [semantic-model report](reports/semantic_model/MultidimensionalGridAndSoaUseIndependentAffinePaths.md) and
  [raw Global DFG report](reports/global_dfg/control_flow/MultidimensionalGridAndSoaUseIndependentAffinePaths.md).
  Mutation stages write paired semantic-model and raw Global DFG reports. Every scenario writes both report views.
  Its S1.16 fixture uses a typed
  independent oracle to check the installed Win64 profile, exact Low P-code memory-operation anchors, recovered
  `+0x20/4` rows, and forbidden `SameType`/`SameObject` conclusions for equal-shaped but separately rooted values.
  The report keeps the source sketch explanatory and shows the shared observed-layout candidate with separate object
  groups and provenance rows. Its S3.5 tagged-pointer fixture anchors the raw eight-byte slot read and separate
  four-byte pointee read, verifies the exact `[3,64)` bit mapping left by `INT_AND` while forbidding whole-pointer
  identity, and requires an `opaque_address_root` frontier for the unresolved relation between the transformed pointer
  and its owner. Both report views include the forward route through the mask, address calculation, and child `LOAD`; the
  raw graph view is under [reports/global_dfg/memory/](reports/global_dfg/memory/). The relative-pointer and compressed-
  handle S3.5 variants keep their four-byte encoded fields as scalars, report sign/zero-extension routes, and preserve
  either the opaque relative target or the pool's sixteen-byte affine index stride. The compressed-handle assertions
  also distinguish the zero-extended handle and scaled offset from the pool-slot and payload addresses, so pointer
  role appears only after the pool base is combined with the index. Their raw reports are categorized with the memory
  cases. The S3.10 non-first-argument fixture places a scalar in RCX and the observed object pointer in
  RDX; its typed manifest verifies ABI argument ordinal 1 and requires the `+0x20/4` field owner to retain the RDX
  entry value. The hidden-sret variant passes a caller stack buffer in RCX and the independent receiver in RDX,
  checks both access ordinals, requires separate field-owner groups, forbids swapped call bindings, and records the
  caller's exact post-call stack-buffer LOAD at current RSP+0x28 (entry-RSP-0x10), and records the Global DFG's MAY
  confidence instead of upgrading it to an exact ABI proof. Both scenarios produce paired reports.
- `ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins` reads and writes one exact absolute process-global
  address from different functions, repeats the numeric address in a distinct explicit TLS space, and accesses the
  same entry-SP-relative local slot from separate stack activations. A fourth stack path rounds a temporary base down
  to 16-byte alignment, so the test requires a useful local `+0x20` field view and an explicit opaque-origin frontier.
  It requires global roots to share their static storage view, keeps TLS and global address spaces separate without
  claiming thread-independent object identity, and rejects stack-to-global object relations. The bounded Global DFG
  overlay exports exact owner-bound stack accesses, including recursive static layouts, while the owner prevents a
  reader's same-offset frame slot from inheriting the writer's STORE. A nested query may cross a known call only after
  Global DFG translates the same physical address through each exact stack-pointer transform; distinct callee-local
  slots remain separate. Resolver-created bindings include the full call path and account for each normal CALL's
  return-address width. Dynamic alignment, non-affine frames, and context-conflicting stack coordinates remain open. Its
  semantic-model and categorized raw Global DFG reports preserve the distinct origins and remaining frontiers.
  Schema-v13 reload preserves exact global/TLS addresses and function-scoped stack origins, while schema-v12 migration
  omits origin facts.
- `ClassRecoveryStress.KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate` implements S3.12 with an actual
  pre-STORE `kind == 1` LOAD, an exact `kind = 2` STORE, a field read under the historical branch, and a nested field
  read guarded by a distinct post-STORE LOAD equal to 2. It verifies exact SSA value subjects so contradictory tag
  values are never conflated, queries and round-trips current-state facts, checks telemetry, and writes paired
  semantic-model/raw-DFG reports. The direct `GlobalDfgDiscriminator.ExactStoreReplacementEstablishesCurrentTagAtLocalAccess`,
  `UnknownStoreValueKeepsCurrentTagFrontierOpen`, and `ReassignedObjectRegisterDoesNotProveSameObject` tests separately
  check the exact-store positive case and two conservative negative cases.
- `ClassRecoveryStress.PartialTagStoreKeepsCurrentDiscriminatorUncertain` and
  `ClassRecoveryStress.OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen` exercise S3.9/S3.12 invalidation:
  an unaligned one-byte overwrite cannot synthesize a complete four-byte tag, and an unresolved direct call after an
  exact tag STORE keeps branch history but prevents that pre-call value from being claimed as current. Both retain
  payload field observations, assert an explicit uncertainty frontier and telemetry counts, and generate paired
  semantic-model/raw Global DFG reports under the control-flow report categories.
- `ClassRecoveryStress.ConditionalAliasRetainsCompetingTagStoreAlternatives` adds the S3.9 conditional `q = p`
  path. The Global DFG memory resolver keeps the prior tag value as a may alternative and attaches the possible `q`
  STORE to the unresolved alias route's provenance; class recovery keeps the known value as a partial MAY memory-state
  fact, preserves the payload field, and exposes the `may_alias_write` frontier. Its paired report makes the two
  pointer routes and incomplete memory state inspectable.
- `ClassRecoveryStress.PartialTagOverlapWidthsKeepCurrentDiscriminatorOpen` compares unaligned one-, two-, and
  four-byte STOREs beginning at tag byte +1. All three retain their actual width, invalidate a unique current tag,
  and preserve the historical branch and both payload reads in a paired semantic/raw-DFG report.
- `ClassRecoveryStress.VolatileAndAtomicTagStoresKeepCurrentStateOpen` compares a volatile STORE with a provider-marked
  atomic STORE of the same known value. The memory resolver returns the corresponding open-state reason, the model
  refuses a must-current tag, and the paired raw report labels the access semantics. Atomic annotations round-trip in
  Global DFG schema v6; schema-v5 operations default to non-atomic.
- `ClassRecoveryStress.PackedCurrentMemoryAlternativesRetainBitRanges` builds two guarded CFG read-modify-write routes
  to one joined packed LOAD. It records the selected physical bits `[3,6)`, preserves each reaching STORE and its exact
  value-to-byte mapping, traverses the producer without flattening `INT_OR` into a whole-value copy, and checks schema-v51
  round-trip plus rejection of out-of-range or incomplete mappings. A fragmented-map codec case proves adjacent STORE
  fragments may jointly cover a selected lane. The paired semantic report shows current-memory alternatives and packed
  provenance; the categorized raw report shows the CFG and value-flow routes.
- The S1.2 scalar repeated-call fixture invokes one `x + 1` callee with `0x111` and `0x222`, checks both resolved RCX
  inputs and RAX outputs, and traverses each route to ensure one callsite's input cannot reach the other callsite's
  result effect. It writes paired semantic-model and raw Global DFG reports.
- `ClassRecoveryTypeConstraintIntegration.KeepsScalarAlternativesContextualAcrossSharedHelper` sends integer and
  floating-point values through exact COPY and call-argument relations into a shared helper with an integer-use
  requirement. It verifies lower alternatives flow into the formal, the upper requirement flows backward to each
  actual, the floating actual retains its incompatible produced alternative, and no type fact leaks between
  invocation contexts or creates a nominal `SameType` claim. It also downgrades the snapshot to schema v29 and checks
  that missing polarity metadata reloads as legacy symmetric evidence. Its paired report shows Low P-code, bound
  direction, and call routes for all three functions.
- `ClassRecoveryScale.TenThousandFunctionRelayUsesIterativePointerTransfer` batch-publishes a 10,000-function chain,
  verifies every adjacent RCX argument binding, checks leaf-to-root pointer typing beyond the nested-field limit,
  validates the root call's exact RCX local-entry binding with the resolver, and generates paired semantic-model/raw-
  graph reports. It also checks the compact function-work lookup telemetry: all graph-backed functions are indexed,
  lookups are observed, binary comparisons stay within a bounded logarithmic-search budget, and functions with no
  preserved stack-pointer effect do not allocate an empty hash map. Its semantic report
  evenly samples detail sections at 128 rows while preserving whole-model counts and full-model test assertions. The
  acceptance check deliberately measures iterative semantic propagation; materializing every context-expanded slice
  edge across the entire chain is a separate Global DFG query scalability case.
- `ClassRecoveryScale.HundredThousandCallerSitesFeedSharedHandler` publishes 100,000 direct callsites from 1,000
  caller bodies into one shared handler. It checks one static callee RCX occurrence, a call-argument relation and
  typed invocation context per callsite, a bounded tail query over the full fan-in posting, and that this fixture
  contributes no field observations. Separate smaller tests cover field-memory routes. The standard CTest suite runs
  this scale gate; its paired reports render one handler graph and sample the full semantic model without expanding
  the 100,000-call fan-in into a giant diagram. The complete model has 1,001 functions, 202,005 operations, 301,007
  relations, and zero frontiers; assertions require 100,000 distinct boundary identities and invocation contexts at
  the single static callee entry, proving per-callsite context without cloning the handler graph. Its latest VERIFY
  run passed in 41.18 seconds; the semantic/raw reports are 565,182 / 13,186 bytes.
- `ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` reaches the configured 200,000-function
  admission limit using bounded publication batches: 199,999 callers each perform an identity `COPY RCX, RCX` and pass
  the unchanged value to one shared handler. It checks exact operation and function coverage, every RCX call-argument
  relation, distinct callsite contexts, a bounded tail query, and the absence of synthetic fields. Its paired reports
  render two callers and the handler while sampling semantic details and retaining whole-model counts; the DFG
  traversal follows RCX through the call into the handler without expanding the full fan-in. Deep interprocedural
  relay depth is measured separately by the 10,000-function relay test. This gate measures function count and high
  callsite density; it does not claim the separate 10-million-instruction/500,000-reference workload until that
  denser workload is measured. The fixture uses a test-owned append-only body-store spool and the production 512 MiB
  Global DFG body-cache limit, so the 200k memory sample exercises graph-body eviction rather than no-store compatibility
  retention. Its generated performance report records process RSS, encoded body-store bytes, and the detached graph
  projection's tracked row/vector/string estimate (excluding allocator slack and shared guard payloads). The handoff
  also asserts and reports how many P-code input/output storage descriptors were omitted only after exact SSA-storage
  equivalence, including avoided input-vector capacity. It also verifies that the single-input operation rows use the
  projection's contiguous SSA-ID arena, reports removed per-operation heap vectors and row-size reduction, and records
  the retained arena capacity. It records point-in-time memory samples after selected aggregate stages (excluding
  per-batch spans) to help attribute retained working data.
- `ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` is an opt-in scale/stress
  test excluded from ordinary CTest runs. Run it with
  `build.bat class_recovery --test --include-stress-tests --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity`.
  It complements the sparse 200k
  inventory with 10,000 independent functions containing 50 ordered Low P-code operations each (500,000 total),
  published in batches of 256. Each function now includes a four-byte LOAD from `p + 0x20` and a four-byte STORE to
  `p + 0x28`, so the fixture has 20,000 memory accesses and exact field facts at four percent of its operation rows.
  It asserts whole-model function/operation/occurrence counts, both field offsets/directions/widths, per-function
  Global DFG address normalization, and exact repeated-COPY relations, while a 128-row report cap keeps the sampled
  semantic relation diagram under Mermaid's parser limit. The telemetry capture uses an exact allowlist for aggregate
  class-recovery spans, including the bounded fact-page-copy span; otherwise the report's many bounded query spans
  would exhaust the test capture before the
  handoff and type-transfer summaries complete.
  Its captured graph-handoff span also verifies every source operation guard is retained as one exact guard per
  nonempty block (10,000 rows instead of 500,000 for this one-block-per-function fixture), with no fallback rows.
  The fixture additionally checks all 550,000 ordered SSA inputs survive in flat graph-owned arenas, confirms the
  per-operation input allocations are removed, and reports compact-row savings and arena capacity in the generated
  performance artifact. It verifies the validated shared function address-space strategy used by compact operation
  addresses, then records 288-byte source rows versus 96-byte compact rows and 96,000,000 fewer fixed row bytes;
  sparse P-code output descriptors, interned memory-space identities, and omission of provider-only sequence/operand
  annotations avoid retaining unused per-operation state in this analysis projection; the canonical Global DFG still
  retains its original P-code records. Operation identity and query answers are checked across exact source reload. It also asserts
  source and compact SSA value-row sizes (288 bytes versus 104 bytes in the density fixture), the exact
  97,520,000-byte fixed-row savings equation, and the capacities of the flattened value-input and PHI-edge arenas.
  It also checks the number of value rows with
  storage, the exact per-range fixed-byte reduction from non-owning interned storage views, the bounded count and
  payload of shared address-space descriptors, and that the descriptor pool is released after graph projections are
  consumed. This workload contains no PHI input payload, so
  [`PhiEdgeAlternativesDoNotMergeObjects`](class_recovery_stress_tests.cppm) separately validates preservation of
  nonempty PHI value and incoming-edge spans. The performance artifact also records final semantic fixed-table,
  occurrence-table, and query-index capacities from the build span; this lower-bound accounting excludes nested
  payload allocations and allocator metadata, helping distinguish retained model facts from transient build staging.
  The memory-state projection span records candidate/query/fact counts and temporary flat store-address directory
  bytes plus the one-function sort-scratch high-water, store-context, and call-site index capacities before release,
  so the measured memory-access density also exposes its main build
  scratch families. The performance artifact also samples process memory after selected aggregate semantic-build
  spans and records active type-transfer worklist counts plus direct-evidence rows/states, pruned seeds, and pruning
  relation checks. These point samples accompany the phase-wide peak sampler and distinguish retained table growth
  from temporary propagation state; they are not per-span peak
  measurements.
- `ClassRecoveryScale.ThousandFunctionInventoryEncodesCompactSnapshot` is a separate opt-in snapshot-size/cost probe.
  It uses 1,000 functions and 50,000 Low P-code operations, then serializes the built model with the compact codec
  used by runtime publication. Its generated performance artifact records exact encoded bytes, serialization time,
  sampled process-memory growth, and node-anchor validation span duration. The 10,000-function density lane currently
  reports snapshot encoding as not measured. A pre-optimization 1-million-row compact-snapshot probe exceeded a
  20-minute diagnostic bound on the current host without returning; the codec now uses sorted fixed-width digest
  probes instead of a per-node ordered map, but that 10,000-function snapshot lane still needs a fresh measurement.
  `ClassRecoveryGuardContextIntegration.PreservesDisjunctiveGuardRoutesAndTheirConjunctiveAtoms` separately exercises
  compact lookup on guarded operations and verifies that the disjunctive route and conjunctive atom semantics survive.
  Its paired [semantic model report](reports/semantic_model/TenThousandFunctionInventoryKeepsRepresentativeOperationDensity.md)
  and [raw Global DFG report](reports/global_dfg/control_flow/TenThousandFunctionInventoryKeepsRepresentativeOperationDensity.md)
  show the first, middle, and last graph. The generated performance artifact measures publication and model-build
  memory separately. It now also records compressed semantic fact-page storage: this VERIFY measured 361,765,936
  logical bytes as 68,591,319 physical bytes (293,174,617 bytes saved), across 5,543 compressed extents with a
  194,208-byte directory. It also captures every `global_dfg.service.build_functions` batch span and requires the call-free
  density fixture to use the append-only function-entry path with zero no-return eligibility changes; the performance
  artifact records batch count and accumulated span duration. This 10k-density sample complements but does not satisfy
  the 200k-function/10-million-operation gate. The generated performance artifact also records the eight-family
  detached projection breakdown; the latest
  VERIFY measured 183,488,890 tracked bytes, including 72,080,000 value bytes, 61,540,000 operation bytes,
  24,000,000 call/local-input bytes, and 2,640,000 memory-access bytes. `ClassRecoveryMutationTest.GraphHandoffCancellationReportsProjectionFamilyBytes`
  verifies the same telemetry on a partial handoff and checks that family totals sum exactly to the cancellation total.
  The profile/guard family includes retained typed-guard alternative and atom-vector capacities; the separate typed-
  guard metric is a subset rather than an additional family. `ClassRecoveryResidencyTest.ProjectionPayloadBudgetIncludesPinnedTypedGuardRoutes`
  proves a strict byte budget rejects a function when that shared route payload is the only amount that exceeds it.
  If the 200k system-commit guard stops graph publication, its skip diagnostic now records process-private and working-set
  high-water deltas, sample count, published operation/value/access counts, and compressed body-store bytes. This helps
  distinguish external system pressure from graph-publication residency before the semantic phase starts.
  The density artifact separately reports operation-type and pointer-access seeding durations. Its test also checks
  that selected sequential stage spans, including machine-data capture, graph handoff, identity indexing, CFG release,
  and both seed passes, sum to less than the enclosing build span; this catches spans accidentally left open through
  later model stages. Durable identity indexing reserves its fixed rows from the exact accepted occurrence count; the
  test asserts the reservation strategy and reports its row/byte capacity. A guarded 200k skip also prints identity
  scan progress and row/text/collision-index capacities, separating identity-table growth from retained graph
  projection residency when diagnosing an interrupted dense run.
  Detached local-input reads now retain only their storage slice because ABI-formal discovery is the sole consumer of
  those rows; the canonical Global DFG keeps the operation and operand ordinal. The density fixture has 500,000 such
  rows and checks the 64-byte source / 16-byte compact row widths and 24,000,000-byte fixed-row reduction; compact
  rows use a checked 32-bit build-local space index.
  `ClassRecoveryRegularTypeGraph.DiscoversImplicitAbiFormalForCallOnlyRelay` covers the behavior that consumes these
  compact rows.
- `ClassRecoveryScale.OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance` is the routine L7 companion: 100
  functions each read the same `+0x20` four-byte field from ten independent pointer inputs. It checks all 1,000 field
  rows, LOAD identities, and object groups against one shared layout candidate. Its paired reports retain complete
  machine tables, cap oversized per-function Mermaid DFGs, and show first/middle/last paths through backward and
  forward traversal. The semantic shape row reports the full object-group and support-row counts while sampling 16 IDs.
  `DISABLED_OneMillionRepeatedSameShapeLoadsKeepDistinctProvenance` scales this to 100,000 functions and ten accesses
  per function (one million LOADs). Its complete model contains 1,000,000 field rows, 2,000,000 object groups,
  8,300,000 relations, one shared shape, and no frontiers; full-model assertions verify unique owners and source
  operation provenance, no cross-function relations, and indexed first/middle/last shape pages. The disabled test is
  invoked directly because the normal aggregate CTest timeout is 1,500 seconds. The final run passed in 2,676.17
  seconds: semantic build 2,010.29 seconds, full-inventory validation 310.29 seconds, and paired report/traversal
  generation 25.12 seconds. Sampled peak memory during semantic build was 14.85 GB private and 12.25 GB working set.
  Its semantic report is 43,066 bytes and the raw Global DFG report is 58,439 bytes; the performance artifact records
  phase memory and timing in the build tree. A 4 MiB semantic-report ceiling and exact count/sample markers prevent
  regression to unbounded nested shape rows. The measured L7 query-index mapping requirement is 4,805,801,128 bytes.
  The process-wide temporary spill-file cap is 16 GiB so the separately guarded dense L11 tier can admit its projected
  16 GiB per-model spill allowance; the 200k fixture preflights 20 GiB of free temporary-disk space and 24 GiB of
  available system commit. Immutable
  fact-page cache payload remains capped separately at 64 MiB across live providers. Whole-model type-use scans scale
  to current relation/evidence inventories
  under explicit caps of 25,000,000 relation rows and 15,000,000 seed rows; transfer adjacency is bounded by the same
  25,000,000 eligible-relation cap and certainty-aware states by two million. At these hard caps, the relation-ID
  staging vector and two-endpoint CSR adjacency use at most about 300 MB of 32-bit handle payload together, while
  15,000,000 direct-seed handles use 60 MB plus their occurrence offsets. The L11 hard-cap regression checks that
  these bounds exceed the 20x projection of the measured 10k inventory (20.8 million relation rows and 10.2 million
  type-evidence rows). Evidence with no transfer edge is retained in the canonical model but excluded from
  propagation worklists, and local-only inventories skip the call-projection binding
  scan. The routine case also checks the ordered immediate memory-predecessor chain and verifies handoff telemetry for
  the compact memory-access representation. Its 1,000 accesses carry 900 predecessor IDs; the detached projection
  uses 200-byte public rows versus 128-byte compact rows, saves 72,000 fixed row bytes, records the shared intern-pool
  estimate, and keeps the exact 7,200-byte predecessor arena while avoiding 900 per-access vector allocations. The
  64-byte improvement over the prior detached row comes from interning the access-space and normalized-base
  descriptors. These are bounded payload/allocation measurements, not a whole-build RSS claim. The routine and full L7
  cases, paired reports, and Mermaid validation now pass.
- `ClassRecoveryScale.PointerTransferDepthOneHundredHonorsPathBudget` builds a 100-hop exact-width pointer-value chain
  ending at a four-byte `+0x20` LOAD. With a 128-hop budget, type evidence reaches the start without a pointer-depth
  frontier; with a 16-hop budget, the model records `pointer_transfer_depth` at the cap and keeps the leaf access.
  The test checks the budget/frontier OTel attributes and generates paired [semantic](reports/semantic_model/PointerTransferDepthOneHundredHonorsPathBudget.md)
  and [raw Global DFG](reports/global_dfg/memory/PointerTransferDepthOneHundredHonorsPathBudget.md) reports. Its forward
  traversal reaches the leaf LOAD in 203 states / 202 edges; backward traversal remains honestly partial at the
  implicit entry. `PointerPropagationDepthLimitProducesFrontier` covers a one-hop budget, and
  `LinkedNodeCycleKeepsPointerViewsSeparateAndTerminates` covers loop-PHI cycle convergence and object separation.
- `ClassRecoveryScale.OneThousandGuardedReadsInternTypedPathAlternativesAndWiden` builds one thousand independent
  complete two-route guard contexts, then reads a shared field one thousand times under one complete 64-route
  discriminator DNF. It verifies that each independent context remains distinct, all repeated observations reuse one
  context identity, and each wide route carries a distinct equality-selected CFG edge. A 65-route companion must stop
  at the 64-route cap and preserve an incomplete route plus a semantic frontier. The
  Global DFG guard span reports the cap, maximum alternatives, and widening count. The legacy expression renderer may
  still say `unknown(join_budget)` for a large OR; class recovery now trusts a fully mapped typed DNF and avoids false
  `field_guard_unresolved` rows. Its paired [semantic report](reports/semantic_model/OneThousandGuardedReadsInternTypedPathAlternativesAndWiden.md)
  and [raw CFG report](reports/global_dfg/control_flow/OneThousandGuardedReadsInternTypedPathAlternativesAndWiden.md)
  show the exact and widened boundaries while capping the repeated local DFG diagram.
- `ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity` is the
  explicitly invoked L11 dense tier: 200,000 independent functions × 50 ordered Low P-code operations, published in
  batches of 256, with paired reports sampling the first, middle, and last graph. It checks the full 10-million
  operation and semantic-index counts and records process memory at graph publication, model construction, and report
  generation. It uses a test-specific 16 GiB semantic spill allowance and requires 24 GiB of available system commit
  plus 20 GiB of free space on the temporary volume. Its test-only append-only body store flushes once per graph batch, avoiding a forced stream flush for
  every one of the 200,000 function records. The default CTest suite leaves this high-memory, long-running tier
  opt-in. It requires 24 GiB of available system commit at startup, rechecks every 4,096 functions and before the
  semantic-model phase, rechecks the temporary-volume budget before model construction, and skips with an explicit
  reason if either resource is insufficient. Run it with
  `build.bat class_recovery --test --run-disabled
  --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity`.
  The wrapper runs this explicitly selected disabled case directly (CTest does not discover disabled GoogleTests),
  fails if the filter selects no test, and then runs the loader-identity and Mermaid-validation CTest entries.
  Its measured linear estimate from the 10k sample is about 20 GiB, so the actual run records rather than assumes the
  resulting peak. The 10k and 200k cases share one fixture implementation, keeping their operation shape and report
  assertions identical. The test-only append-only body spool losslessly compresses each canonical graph record when
  that reduces its size, stores incompressible records raw, and reports logical versus physical spool bytes; cold reads
  restore the exact canonical record before graph reload.
- The unaligned packed-bitfield fixture uses one 16-bit LOAD/STORE at byte offset `+3`, extracts adjacent 3-, 7-, and
  6-bit lanes with shifts and masks, increments two lanes, then rebuilds the value with INSERT. It checks backward and
  forward value-flow maps, composed field ranges, computed-versus-exact relations, and that read/write observations
  point to the extracted and updated lane SSA values. Its semantic report lists lanes from low to high and separates
  logical widths from 16-bit carrier widths; its raw Global DFG report includes both traversal directions.
- `ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins` also checks the session-overlay exporter: exact
  global/TLS accesses and bounded owner-local stack accesses receive coordinates, while dynamic-alignment
  stack evidence stays omitted. It passes the exported global and stack STORE coordinates into Global DFG with
  synthetic query storage and resolves the stored `0x2a` value at the valid owner-local query. Reusing the stack
  coordinate from a different function, or resolving the caller's stack slot through a nested call, returns explicit
  Unknown. This exercises the producer/consumer contracts end to end without treating static function identity as a
  dynamic frame token. The Global DFG's own
  regressions verify composition across distinct pointer SSA bases and preservation of Unknown for open points-to sets.
  `ClassRecoveryStackMemoryIntegration.ResolvesPassedStackObjectThroughDirectLeafCall` passes a caller's local stack
  object in RCX to a direct leaf helper; the caller's post-call LOAD resolves the exact constant with STORE and CALL
  provenance. `ResolvesPassedStackObjectThroughClosedIndirectLeafCall` covers both an exhaustive singleton and a
  closed two-writer CALLIND target set. Each candidate's unique RCX binding resolves the same caller-owned stack
  object, and the two values remain separate under target guards with their own STORE provenance. Its paired
  `OpenIndirectStackTargetRemainsUnknown` report adds a residual target and verifies that known candidates cannot
  discharge the owner or produce a complete MUST result. Candidates without exact base mappings and open target
  sets remain Unknown. `ClosedIndirectDisjointWritePreservesCallerStackValue` seeds object+8 before an exhaustive
  three-target CALLIND: one target overwrites object+8, one writes only object+12, and one performs no memory
  access. The result retains three target-guarded MUST alternatives: `0x7c` from the exact overwrite and two
  separate `0x4a` routes from the disjoint-store and body-proven no-write targets. Both preserving routes retain the
  caller STORE/CALL provenance; only the disjoint-store route carries an exact callee memory-base mapping because
  the no-write body has no memory access to bind. The test also checks that Class Recovery emits no stale
  invocation-binding frontier and the paired report distinguishes all three effects.
  The binder resolves the no-write leaf from the exact `target(entity@space:offset)` alternative and verifies that
  key against the CALLIND's installed candidate set; it never selects a body by name prefix. The temporary target
  directory stores two 32-bit indexes per indirect-call fact (8 bytes per row), is built linearly, sorted only if the
  canonical occurrence order is not already sorted, and serves each proof lookup with binary search. OTel span and
  log fields expose its row count and capacity plus successful direct and indirect no-write proofs.
  `SharedCalleeKeepsDistinctCallerStackObjectsAndValues` calls one memory-writing helper twice from caller A and once from caller B. A's second call rewrites the same `entry RSP-0x18` field with a different RDX value; its later LOAD must retain the second CALL/STORE route and exclude the first call's superseded memory epoch. Caller B uses an equal frame-relative offset in its own stack object and must retain a distinct region identity. Per-callsite `resolve_call_input` queries bind the helper's RCX/RDX formals to each actual pointer and constant. The semantic report shows all three call routes and their memory epochs; both categorized semantic-model and raw Global DFG reports are snapshotted.
  `RecursiveStackStoreDoesNotCrossActivationBoundary` adds the resolver-level recursion check: a recursive function stores its depth in an RSP-relative slot and has a different base-case STORE at the same static offset. Class Recovery exports an exact root-frame coordinate with its static owner attached; Global DFG translates the address through the recursive call but keeps incomplete recursive memory history open and never promotes the nested `0x22` STORE to a root MUST value. `StackActivationBindingComposesAcrossTwoCalls` adds an A-to-B-to-C route with different stack allocations, verifies the path-depth-2 binding and live-RSP/entry-RSP distinction, and proves Leaf's `0x33` STORE reaches the root LOAD as MUST. The paired reports include the call graph, local DFGs, and a Mermaid diagram of the coordinate transitions.
  `OpenIndirectNoWriteCandidateRetainsUnknown` adds a residual target beside those known candidates. The exact local
  stack coordinate remains exported even though the semantic group is incomplete from call-effect uncertainty; the
  no-write target retains the prior `0x4a` value under its target guard, while the aggregate result keeps Unknown and
  stays partial. The report separates this guarded known route from the unresolved residual frontier, and the overlay
  span counts stack coordinates admitted from incomplete groups. See the paired semantic-model and raw Global DFG
  reports in the adjacent categorized report directories.
  `ResolvesPassedStackObjectThroughDirectRelayToLeaf` extends the proof through a pointer-only relay:
  the owner call binds caller `RSP-0x18` to relay `RCX+8`, then the relay's call independently binds that range to
  leaf `RCX+8`. The relay owns no memory access, and the result preserves both calls and the leaf STORE. Span
  assertions check caller/callee identities, call-site identity, exact offsets, nested-call status, and query-local
  owner discharge. Foreign-frame and unbound nested-call routes remain negative cases. Both byte-order metadata and
  the local frame origin are explicit. See the generated semantic and raw Global DFG reports under
  [reports/semantic_model](reports/semantic_model) and
  [reports/global_dfg/control_flow](reports/global_dfg/control_flow).
  `RecursiveCallPreservesEscapedCallerStackObjectBinding` passes one caller-owned stack object through a self-
  recursive helper, which forwards RCX and decrements RDX until its base case stores `0x5a` at object+8. In that
  same base case, the helper writes `0xe1` to its own RSP-0x18 local, deliberately matching the caller field's
  numeric displacement. The test requires the caller LOAD to keep the escaped-object route and exclude the
  helper-local STORE, while preserving caller and recursive CALL/STORE provenance, query-local owner discharge,
  invocation-context records, OTel span/log evidence, and the whole-query Unknown frontier. The paired reports show
  the two stores as distinct activation-owned objects and keep the concrete route separate from the partial
  recursion result. Reused `RDX` text is function-local across recursive activations, and the callsite records do not
  create an unbounded dynamic activation token. This is a positive escaped-object route with an equal-offset
  negative control; recursive-frame identity, termination proof, and full G07 remain open.
  `MutualRecursionPreservesEscapedCallerStackObjectBinding` extends the positive path to A -> B -> A: A decrements
  the recursion counter, B forwards the same RCX pointer, and A's base case stores `0x5a` into the caller object.
  Both recursive functions also write their own RSP-0x18 locals. The test requires the concrete value route to retain
  the outer call and both SCC callsites, excludes the two activation-local stores, checks the exact stack-owner
  binding telemetry, and keeps the memory result partial with its recursive frontier. Its semantic Mermaid diagram
  shows the terminating guard and the repeated A/B cycle; paired reports are under
  [reports/semantic_model](reports/semantic_model) and
  [reports/global_dfg/interprocedural](reports/global_dfg/interprocedural). It validates one bounded mutual-cycle
  candidate, not an unbounded activation identity or a general recursive-memory fixed point.
  It also proves the static absolute-address index has entries at its release boundary, while
  `ReleasesAbsoluteStorageLifetimeIndexAfterProjection` uses an unknown call followed by an absolute RAM LOAD to cover
  a populated lifetime-qualified index. Both check zero released rows, structured-log parity, and retained model
  origins; the vbtable reverse-order dispatch regression covers the resolved-runtime-address directory.
  `ClassRecoveryDispatchIntegration.JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder` also exercises and
  measures the first-root lifetime-epoch index with two accesses to one receiver around a CFG-joined unknown call.
- [reports/README.md](reports/README.md) describes generated semantic-model report snapshots. Field tables now show
  type-use candidates for the exact logical contents occurrence after composing packed read and write ranges, while
  leaving untyped or ambiguous accesses explicit. Uncertain machine-derived evidence is labeled with its strength and
  retains operation provenance; no client-authored type proposal is accepted by the service.
- [mermaid_validation/README.md](mermaid_validation/README.md) documents the pinned Mermaid parser used to validate
  every Mermaid fence in generated class-recovery, class-recovery baseline, Global DFG, and simple class-recovery
  reports. Install its test-only dependencies with `npm ci` in that directory; CTest runs the parser after the C++
  report-generating test.
- [fixtures/README.md](fixtures/README.md) describes the fixture-only source oracle and Low P-code ownership.
- [Parent service](../README.md) and [implementation sources](../src/README.md) provide module navigation.
- [Mandatory scenarios](../../../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md) define the
  interprocedural, virtual-dispatch, packed-field, mutation, and scale gates.

## Running the tests

Run build.bat class_recovery --test from the repository root. During iteration, use the wrapper's
--gtest_filter=ClassRecovery.* option to run only the model contract suite.
