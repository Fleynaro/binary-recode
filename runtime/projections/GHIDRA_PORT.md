# Ghidra Reference Architecture Port Notes

## Status

This is a **partial, intentionally architecture-adapted port** of Ghidra's reference model. ReCode now has one typed
reference row shape, event-backed producers, deterministic projection ownership, fast address indexes in both
directions, paged project queries, Listing XREFs, and jump/call edges derived from that same model. It does not yet expose
the complete mutable `ReferenceManager` API or every specialized Ghidra reference subtype.

## Original Ghidra Sources Studied

The source paths below are relative to `GHIDRA_SOURCE_DIR`:

- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/RefType.java` defines the reference
  taxonomy and the distinction between data relations, calls, jumps, indirections, and override references.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/Reference.java` defines source, target,
  operand, type, primary/source-reference, external/entry-point, and provenance-related reference facts.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/ReferenceManager.java` defines the
  program-scoped reference lookup and mutation boundary, including queries by source and destination.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/OffsetReference.java`,
  `ShiftedReference.java`, `StackReference.java`, `ExternalReference.java`, and `ThunkReference.java` describe specialized
  reference locations or semantic relationships represented in ReCode as typed fields on a common row.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/symbol/DataRefType.java` documents access and
  indirection flags used by Ghidra data references.

The user-provided `GHIDRA_REFERENCES_ARCHITECTURE.md` informed the manager/index comparison. ReCode keeps the
authoritative mutation boundary in its append-only project events and materializes current rows in the software-model
projection instead of adding a mutable manager beside that projection.

## ReCode Mapping

- [`../../core/domain/reference.cppm`](../../core/domain/reference.cppm) contains `Reference`, `ReferenceKind`, origin,
  location subtype, access direction, bounded page results, and shared kind classification helpers. Existing enum values
  remain in their original order; newly mapped kinds are appended so SQLite's numeric `kind` values remain stable.
- [`../storage/sqlite_reference_query.cppm`](../storage/sqlite_reference_query.cppm) reads rows from one SQLite table
  through composite source and target address indexes. It returns bounded pages and batch target pages without keeping
  reference payloads or address buckets in process memory.
- [`software_model_projection.cppm`](software_model_projection.cppm) applies listing-derived direct control-flow rows
  to the SQLite projection transaction and advances only non-reference in-memory state. Ordinary sequential
  fallthrough is not materialized unless a user-defined reference explicitly overrides it. Replay reconstructs all
  current rows in SQLite from durable events.
- [`software_model/query.cppm`](software_model/query.cppm) owns non-reference copies, while
  [`../../core/contracts/project_query.cppm`](../../core/contracts/project_query.cppm) exposes checked source/target
  reads, counts, bounded pages, and one-query target batches.
- [`../../core/events/reference_events_impl.cpp`](../../core/events/reference_events_impl.cpp) writes and reads only
  the active analyzer reference-set schema 2 with typed origin/location/offset/shift metadata. Superseded schema 1
  histories are rejected; this project is in initial development and does not upcast old storage formats.
- [`../storage/reference_projection.cppm`](../storage/reference_projection.cppm) materializes analyzer-owned and
  listing-derived call/jump rows in one SQLite table. The append-only event stream remains authoritative, and indexed
  address keys support both directions without a parallel RAM index.
- [`../rpc/service/listing.cppm`](../rpc/service/listing.cppm) reads incoming references for instruction, data, and
  function-header XREFs, and obtains call/jump edges through indexed source and target pages. Listing ranges include at
  most eight XREF preview rows per entry; `listing/xrefs` pages the complete incoming set in batches of at most 64.
  Edge responses remain capped at 512 rows per request while retaining total XREF counts.
- [`../../../re-vscode/contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts) carries the typed JSON-RPC
  reference shape. [`../../../re-vscode/webview/src/components/CodeDataListing.tsx`](../../../re-vscode/webview/src/components/CodeDataListing.tsx)
  displays a compact count at instruction, data, and function-header rows, with a paginated detail popup whose source
  actions resolve exact addresses.

## Transferred Behavior

- **Complete:** durable source and optional address target, optional target entity and operand index, relationship kind,
  access direction, primary/source-reference flags, flow override, origin, location kind, signed location offset, shift,
  stack offset, external/entry-point flags, location name, and provenance are represented by one project reference row.
- **Complete:** address-based references can be enumerated in stable order from either endpoint, counted without copying,
  or read through bounded pages. Analyzer set replacement and listing instruction replacement remove only rows owned by
  the replaced event scope/source.
- **Complete:** direct branch and call facts generated from listing events are stored in the same projection as analyzer
  references. The default next-instruction relation is intentionally omitted because adjacent listing order already
  expresses it; this prevents redundant per-instruction rows and XREFs. Explicit independently owned reference rows keep
  their own IDs when listing rows are replaced. Listing arrows filter stored transfer rows by semantic kind.
- **Complete:** incoming address references are returned as XREF data for instruction and data rows with source
  navigation identity, kind, origin, access, operand, location subtype, and optional location details.
- **Complete:** active schema-2 analyzer reference events retain typed metadata in the SQLite materialization and
  bounded event-history detail. Superseded schema-1 events fail with a recreate-from-primary-inputs diagnostic.
- **Partial:** `ReferenceKind` includes Ghidra's principal flow, access, indirection, parameter, external, thunk, and
  override categories, including deprecated `DATA_IND` compatibility. Ghidra `FlowType` terminal variants are not
  reference kinds here: terminal and fallthrough behavior remains in ReCode's instruction flow facts because Ghidra also
  describes those variants as instruction/block flow classifications that generally should not be attached to a
  `Reference`.

## Intentional Differences and Omitted Functionality

- ReCode mutations are committed as project events and reduced into a revisioned projection. There is no independent
  mutable per-program manager; this protects replay, transactional publication, and analyzer read-set currentness.
- The SQLite `references_projection` table stores analyzer references staged by bounded part events and activated by a
  digest-verified scope manifest, alongside direct flow references derived from listing events. Both are rebuildable
  projections of authoritative events, so no second reference store or in-memory index needs to be reconciled.
- ReCode uses one `Reference` value instead of Ghidra's specialized Java implementations and address object hierarchy.
  Stack, shifted, offset, register, and external locations are represented by typed location fields and optional address
  or entity targets. ReCode does not yet create a separate register-location index.
- There is no general user-facing reference mutation event/API, no operand-level reference editor, no reference history
  or provenance-priority resolution policy, and no enumeration over all references or address ranges. Analyzer
  producers can replace complete scoped sets; listing events produce flow references.
- References whose only destination is `target_entity` are retained in the row but are not currently address-indexed or
  shown as Listing XREFs. A separate entity-destination query/index can be added when such references are produced.
- Listing range responses show at most eight XREF previews per entry; the compact popup fetches all incoming references
  through `listing/xrefs` pages. It currently displays relationship kind and source address, while full operand/location
  metadata remains available in the typed RPC DTO but does not yet have dedicated popup actions or filters.
- Imported, user-defined, and AI origins are represented in the contract, but this change does not add producers or
  mutation workflows for those origins.

## Preserved Invariants, Limits, and Risks

- Event payloads remain authoritative. SQLite reference rows are a derived view and can be rebuilt from committed
  history; query snapshots hold a read transaction only for the snapshot lifetime.
- Stable row identity includes reference semantics. Schema-1 IDs are decoded with the legacy identity recipe; new
  schema-2 identities include origin and location metadata so semantically distinct references cannot collide.
- Address query pages preserve event sequence and payload order. SQLite source and destination indexes are updated in
  the same event transaction on analyzer-scope replacement, listing-source replacement, rollback, and replay.
- Listing RPC output remains bounded: eight XREF previews per range entry, 64 rows per `listing/xrefs` page, 512 flow
  edges, and an 8,192-row reference scan budget per edge request. `xrefCount` exposes omitted inbound rows so the compact
  popup can fetch the rest on demand.
- The SQLite reverse index is keyed by named address and exact decimal offset, matching Ghidra's address-based
  destination queries. Target-entity-only
  links and external relationships without a concrete ReCode address need a follow-up entity index and DTO contract.
- `origin` defaults to analysis for existing analyzer events. User/import/AI precedence semantics and mutation conflict
  resolution remain unspecified until those producer paths exist.

## Validation References

- [`../project/tests/software_model_reference_tests.cppm`](../project/tests/software_model_reference_tests.cppm) verifies
  outgoing/incoming queries, bounded pages, flow replacement, analyzer replacement, and deterministic replay.
- [`../tests/project_model_runtime_tests.cppm`](../tests/project_model_runtime_tests.cppm) verifies oversized scoped
  reference pages reject before copying and that indexed rows feed currentness partitions.
- [`../tests/event_history_description_tests.cppm`](../tests/event_history_description_tests.cppm) verifies additive
  SQLite migration, persisted typed metadata, and bounded history-inspector fields.
- [`../rpc/tests/integration/backend_service_query_tests.cppm`](../rpc/tests/integration/backend_service_query_tests.cppm)
  verifies Listing XREF and edge response shapes against the analyzed test project.
- [`../../runtime/CMakeLists.txt`](../../runtime/CMakeLists.txt), [`../rpc/CMakeLists.txt`](../rpc/CMakeLists.txt), and
  [`../../build.bat`](../../build.bat) register the modules and focused build modes.
- [`../rpc/API.md`](../rpc/API.md), [`../storage/EVENTS_AND_SQLITE_PROJECTION.md`](../storage/EVENTS_AND_SQLITE_PROJECTION.md),
  and [`README.md`](README.md) describe the event, projection, persistence, and RPC contracts.

## Follow-up Work

1. Add an address-independent target-entity index and query when producers begin emitting entity-only targets.
2. Add explicit event-backed user/imported reference creation, deletion, primary selection, and conflict handling.
3. Add operand-level reference actions and popup filters for access direction and specialized location metadata.
4. Extend producers to populate specialized register, external-program, shifted, and offset locations from analyzed
   instructions and imported program metadata.
5. Add focused regression coverage for each new producer and for multi-page XREF browsing.
