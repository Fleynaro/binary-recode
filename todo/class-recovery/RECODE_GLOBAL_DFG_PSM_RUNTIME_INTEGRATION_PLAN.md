# Global DFG + Program Semantic Model — Runtime Integration Plan

**Status:** revised integration design; implementation gates remain open until independently verified in the repository.  
**Revision:** 2026-11-14; replaces the earlier runtime-integration proposal.  
**Owning boundaries:** `services/global_dfg` (canonical machine graph), `services/class-recovery` (PSM derivation), `runtime` (project source, lifecycle, durable artifacts, query API), frontend (presentation).  
**Normative semantic reference:** [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).  
**Mandatory semantic test specification:** [`RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`](RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md) as referenced by the normative design; that fixture file was not supplied with this review.  
**Verification boundary:** this revision is based on the two supplied Markdown documents. Repository paths and implementation-progress claims cited from them have **not** been independently verified against a checkout. Validate each integration point in Phase 0; do not mark a gate complete on the strength of prose alone.

> **Intent.** Make Global DFG and PSM usable, durable, bounded, and inspectable within a real ReCode project without changing their semantic meaning, baking in source-type guesses, or coupling binary analysis to the High P-code decompiler/UI.

---

## 1. Executive decision

Adopt a **project-local, immutable, generation-pinned analysis store** with an indexed SQLite catalog and checked ObjectStore payloads. Keep local Global DFG graphs, analysis-owned indirect-call overlays, the derived PSM and optional semantic-tag overlays as **separate versioned products** linked by one published analysis manifest. Run one **durable logical build task** per requested project analysis, with bounded work units and explicit recovery semantics. Offer **indexed local pages and bounded continuation queries**, not a download of an entire program graph/model. Reuse the existing High P-code viewer's *interaction primitives*, not its graph DTO or semantics.

The original proposal was directionally sound, but several proposed guarantees were stronger than the evidence in the source design. This revision makes them implementable:

1. **No fake PSM resume.** Function-page checkpoints are sufficient for DFG enumeration, **not** for a fixed-point PSM solver. Initially, a stopped PSM stage restarts deterministically from a sealed DFG input while reusing durable immutable products. Resuming mid-PSM is an optional later optimization requiring a complete solver-state checkpoint protocol.
2. **No RAM guarantee from cache sizes alone.** An LRU controls *its own* pages, not source snapshots, detached `FunctionWork`, call contexts, mappings, object decoding, SQLite caches or pending responses. A total-memory admission ledger and a P2 whole-build residency gate precede large-program certification.
3. **Do not rewrite a working PSM engine prematurely.** The normative design's 2026-11-02 notes mark the P10 authoritative-table page-working-set gate complete, and its P10 checklist records compact generation serialization/reload. First benchmark a thin **persistent indexed reader/materializer** over the existing compact generation; refactor the engine into a new streaming fact writer only if the measured access path cannot meet bounded query/build requirements. Existing temporary spill files are not automatically production-durable pages.
4. **Separate four identities:** source epoch, canonical DFG graph set, PSM solver/target-overlay result, and published analysis bundle. Target-only changes must not rebuild unchanged local SSA graphs.
5. **Recover against the projection commit, not task status.** Queue completion, SQLite projection updates and filesystem object writes cannot share one transaction. Publish through a single fenced analysis-projection pointer swap, then reconcile task completion idempotently.
6. **Do not hide missing semantic capabilities.** Open targets, unsupported effects, absent bytes, incomplete functions, budgets and unresolved may/must certificates remain typed frontiers and explicit coverage counters.

### 1.1 Explicit priority and delivery shape

- **Initial vertical slice:** project Low P-code provider -> one persisted local DFG -> restart/reopen -> bounded DFG query -> source navigation. This de-risks input and storage without committing to a complete PSM backend rewrite.
- **Second slice:** whole-program DFG manifest -> existing PSM engine on the sealed graph view -> durable PSM generation -> indexed function/group/node/evidence queries, backed by validated page access.
- **Third slice:** durable task orchestration, source-change handling, recoverability, RPC and UI.
- **Production certification:** only after P2 whole-build memory, full semantic tests, crash/recovery, and representative 200k-function scale gates pass.

A development build may expose DFG or PSM as **experimental/partial** before all advanced G06/G07/G10 semantic gates are complete; the UI/API must tell the truth about those limitations. An incomplete output is *not* automatically a task or storage failure.

## 2. Scope and invariants inherited from PSM

### 2.1 Source of truth and ownership

**Global DFG** constructs canonical **Low P-code** function-local operations, values, SSA/CFG, memory/call/effect facts and transparent bit-range movements. It supports matched interprocedural queries across isolated function graphs. Canonical graph contents are independent of High P-code and of inferred object/class proposals. Call targets carry evidence, guard, residual-unknown and call-site identity. A source-to-result bit-range transformation must not be mislabeled exact identity merely because it is modeled precisely.

**PSM** consumes that graph service and automatically scans the *complete paged function inventory* to discover machine-backed interpretations. It indexes: contextual value occurrences and exact-bit groups; abstract objects and object paths; points-to/may-alias relations; type constraints; field and bit-range observations; guards/memory epochs; dispatch evidence; proof DAGs; frontiers; and semantic-domain/tag projections. It does **not** merge all connected nodes into one universal union-find and must distinguish value identity, object identity, type compatibility and semantic meaning.

**Runtime** owns project source acquisition, reproducible input views, scheduling, durable catalogs/objects, admission control, leases, lifecycle and read APIs. The **frontend** displays results and requests pages; it neither computes authoritative facts nor silently upgrades MAY evidence to MUST.

### 2.2 Non-negotiable semantic guarantees

- One static DFG node may have multiple **context-, call-site-, bit-range-, and interpretation-qualified views**. Two calls of a polymorphic helper must not merge their concrete caller objects or cross-match returns.
- The shared callee accumulates guarded alternatives. A branch predicate on `q.kind` must not refine `p.kind` without a proved same-subject mapping. Guard history is distinct from the currently valid state after stores/clobbers.
- A new CALLIND target or alias possibility can invalidate prior **MUST certifications**. Re-run the affected certification strata for the new overlay epoch; never publish an irreversible equivalence based on a provisional must claim.
- Preserve half-open **bit** intervals, signed subobject offsets, address spaces, alias uncertainty, array affine terms, SIMD lanes and source-operation evidence. Do not round packed fields to bytes or convert influence into exact equality.
- PSM class/field outputs are evidence-qualified candidates or supported constraints, not guessed original source declarations. Distinguish unsupported, inconclusive, absent, unreachable and stopped-by-budget cases.
- Scan all catalogued functions, including disconnected ones, accounting separately for unavailable/imported/unsupported bodies. **Inventory coverage** is not **invocation reachability**, and **solver termination** is not **semantic certainty**.
- PSM builds remain coherent **full rebuilds** after source or relevant rule changes for v1. Reuse unchanged local graph objects; defer incremental PSM dependency invalidation. A target-only change must not rebuild unchanged local DFG bodies.
- An immutable PSM and a separately fingerprinted immutable **TagOverlay** are distinct products. Computed tags and future user assignments must not mutate machine facts; no event-log write is required merely to compute semantic output.

### 2.3 Scope exclusions for this release

No project-event rewriting; no automatic structural hypotheses committed into user project state; no replacement of the native decompiler; no universal promise to recover erased C++ source types; no huge whole-program SVG; no automatic whole-program build during project open; no per-function durable queue task explosion; no live incremental PSM splitting/retraction; no new SAT/SMT/database dependency without a measured case.

## 3. Review findings against the earlier integration plan

| ID | Priority | Finding in earlier proposal | Corrective decision / gate |
|---|---|---|---|
| R01 | **Blocking** | Proposed page cursors/checkpoints also suggest restartable PSM fixed-point progress; only DFG page cursors are described. | Distinguish `checkpointable_dfg` from `restart_psm_stage`. Solver resume needs all fact/interner tables, deltas, watcher/worklist state, versions, certified strata, overlay and source pins. |
| R02 | **Blocking** | 512 MiB cache + 512 MiB spill workspace is presented like a whole-build memory limit. | Treat as **candidate sub-budgets** pending measurements. P2 notes explicitly say detached per-function projections can grow with corpus. Budget all owned/transient buffers; block large-scale claim until peak RSS is measured and bounded. |
| R03 | **High** | Mandating a fresh streaming PSM writer could duplicate P10 compact serialization/page-cache work. | Reuse/benchmark the existing compact generation, then add a local indexed reader or projection. Change the solver core only on demonstrated need; keep wire/semantic equivalence. |
| R04 | **Blocking** | Source manifest is revision-checked but immutable read ownership, ABA and changing external image bytes are underspecified. | Capture immutable canonical inputs or validate an immutable pinned source view, with dependency-set fingerprint and publish-time CAS. If unverifiable, reject the build rather than mix epochs. |
| R05 | **Blocking** | `active_generation_id` is swapped atomically, but there is no explicit **writer fencing** or project source recheck at commit. | Fence every stage write and publication by build attempt/claim token; commit only if current source revision and ownership match. Prevent stale workers publishing after lease loss. |
| R06 | **High** | One ID conflates local graph content, overlay target revisions, PSM policy and published bundle. | Immutable **DFG set**, **PSM**, **target overlay** and **bundle** identities, with cross-references and separate reuse rules. |
| R07 | **High** | Opaque traversal cursor is assumed to contain an arbitrary pending worklist. | Two kinds: stateless indexed keyset pages and **server-side bounded continuation state** for DFG worklists; TTL/quotas/restart semantics are explicit. |
| R08 | **High** | ObjectStore GC is mentioned, but crash orphan windows, pack-level deletion, borrowed objects and in-flight readers need protocol. | Immutable objects first, catalog journal/ref tracking, generation pins, conservative mark/sweep with grace periods and recoverable tombstones; never delete shared pack bytes on a mere page refcount decrement. |
| R09 | **Medium** | `current`, `stale`, `partial`, `failed` are mixed as one status enum. | Separate **published freshness**, **completeness**, **attempt lifecycle** and **verification confidence**; a failed replacement leaves a stale/current last-good read view. |
| R10 | **High** | Hard 3 s RPC deadline could force a long cold traversal or proof search to pretend it is complete. | Enforce page/time/byte/work limits and return `partial` + bounded continuation/frontiers, or typed timeout with unchanged state; never return an empty result as proof of no path. |
| R11 | **Medium** | SQLite/ObjectStore is prescribed without concrete key/index relationships or alternatives measurement. | Define minimal schema/indexes and benchmark against SQLite BLOB page storage; keep the design reversible where the existing ObjectStore API is a poor fit. |
| R12 | **Medium** | Project-open freshness assumes perfect incremental fingerprint/event integration. | Use trusted compact revision metadata; if changes can bypass the hook, report `freshness=unknown` and schedule async verification, not `current`. |
| R13 | **Medium** | The PSM panel mentions a free-form confidence field, although the semantic design rejects unsupported percentages. | Display `MUST`/`MAY`/`HYPOTHESIS`/`UNKNOWN`, evidence count, guards and contradictions; no fabricated numeric confidence. |
| R14 | **High** | The earlier plan understates unfinished normative service gates. | Explicitly depend on P2 whole-build residency, unfinished relevant G06/G07/G10 routes, P11 full fixture and P12 scale gates. Do not turn unchecked design milestones into integration sign-off. |
| R15 | **Medium** | Repeated full-build requests after source changes could induce starvation and unbounded staging. | Coalesce latest desired revision, one staging writer/project, bounded retries/backoff, manual override and fair concurrency; auto-rebuild policy is configurable. |
| R16 | **Medium** | Repository-path claims were taken from a textual plan without local verification. | Phase 0 verifies actual contracts, signatures, ObjectStore semantics, native decode path, RPC names, task queue behavior and source-change hooks before adapting code. |

### 3.1 Evidence on current standalone service progress

The normative PSM design describes **P10** compact/table/working-set progress (including the 2026-11-02 authoritative-table gate), while **P2** still flags whole-build residency and some cold-query lock/ownership audits as open. **P11** (complete stress corpus) and **P12** (representative release-scale/resource audit) are unchecked; portions of G06/G07/G10 are also explicitly limited. These are **documented claims, not a fresh code audit**. The integration must not undo verified standalone behavior or claim P12 simply because the page cache is capped.

## 4. Architecture and product graph

```mermaid
flowchart TB
    SRC["Pinned project source view\ncanonical Low P-code + image/data/ABI"]
    INV["Paged function inventory\nbody availability + fingerprints"]
    Q["Durable logical build task\nlease fencing + stage journal"]
    DFG["Global DFG builder / graph repository"]
    DFGSET["Sealed immutable DFG graph set"]
    OV["PSM-owned target-overlay epochs"]
    PSM["Existing PSM fact engine\nfixed-point and may/must strata"]
    MODEL["Compact semantic generation\nindexed projection"]
    STORE["ObjectStore immutable payloads"]
    DB[("projection.sqlite\nanalysis manifest + posting/index tables")]
    PUB["Atomically published analysis bundle"]
    API["Generation-pinned bounded query service"]
    GVIEW["Global DFG graph UI adapter"]
    PVIEW["PSM inspector"]
    SRC --> INV --> Q
    Q --> DFG --> DFGSET
    DFGSET --> OV --> PSM --> MODEL
    DFGSET --> STORE
    MODEL --> STORE
    OV --> STORE
    STORE --> DB
    Q --> DB
    DB --> PUB --> API
    API --> GVIEW
    API --> PVIEW
```

Graph/object pages are not copied into SQLite. Catalog metadata is not treated as authoritative source binary truth. `ProjectSession` wires providers/lifetimes; it must not become a 10,000-line builder or solver implementation.

### 4.1 Runtime module sketch (subject to Phase 0 repo audit)

```text
runtime/program_analysis/
  README.md
  source_provider.cppm         # immutable source view; canonical Low P-code/ABI/image
  generation_catalog.cppm      # SQLite projection tables, indexed manifests, publication
  graph_repository.cppm        # checked local DFG object/page access + leases
  semantic_repository.cppm     # compact PSM generations + indexed read projection
  object_reachability.cppm     # journal, generation pins, safe retention and cleanup
  budget_manager.cppm         # resident/build/query/object I/O admission
  build_coordinator.cppm       # task stages, fencing, checkpoints and recovery
  query_service.cppm          # pinned, paginated DFG/PSM query orchestration
  tests/...
```

Use existing module capabilities first. Add a new file/module only where ownership is real; one primary class per module where consistent with project conventions. Keep interfaces in `core/contracts` independent of Runtime, SQLite, filesystems, and High P-code types. README, build registration and tests belong with each new module.

## 5. Source acquisition and coherent input identity

### 5.1 Mandatory source-provider spike (**Phase 0 blocker**)

Find the **lowest available project-owned native decode/Sleigh path** that returns canonical Low P-code for a function without running user-facing High P-code decompilation or generating C source. Verify its current callers, ownership and behavior on unresolved/noncontiguous functions. If the only available API is embedded in a decompiler action, extract the **Low P-code construction capability**, not a dependency on a completed High P-code result.

Produce a small executable integration test taking a genuine project-derived function inventory and verifying:

1. Entry/body ranges, instruction bytes, instruction addresses and original per-instruction P-code ordinals match the canonical builder input.
2. CFG successors include duplicate/special edges and function-body irregularities; no synthetic PHI/High-P-code oracle is passed to the source provider.
3. Architecture/language ID, endianness, address spaces, compiler specification, calling convention/effects, exception/noreturn data, relocations, static image permissions and image revision are explicit where available.
4. Imports, thunks, external declarations, missing body ranges, decode errors and unsupported instructions are distinguishable; no empty successful graph is fabricated.
5. Cancellation and a source revision change during enumeration produce a typed outcome.

Do not assume the provider can enumerate everything cheaply until measured on a large binary. Decide how it obtains instruction/P-code snapshots without opening large mutable process-owned decode caches.

### 5.2 Immutable source views, not just a counter

The **source input manifest** has a deterministic inventory order and a dependency-set fingerprint. At minimum capture:

- loaded modules/images and architecture, address space/ABI/compiler/decoder/lifter versions;
- stable module-relative function anchors, overlapping-entry/body ownership discriminator, body-availability reason and per-function canonical Low P-code/CFG digest;
- source code/data image bytes or immutable checked references to them, loader sections/permissions, relocations, TLS and relevant machine effect contracts;
- rule/config/policy fingerprints and a source-provider schema version;
- exact source revision tokens that every read can validate, plus immutable object locators if source cannot be held in place.

**Preferred protocol:** capture a durable immutable canonical source view (versioned function/input objects and machine-image/data dependencies), then build DFG/PSM only from that view. **Permitted fallback:** obtain revision-checked pages with a strict no-mixed-epoch contract; retry/cancel as soon as drift is detected, and verify every input dependency at seal/commit. A global revision number alone is insufficient if changes can bypass it or ABA is possible. A hash of only function P-code is insufficient when static image bytes, relocations, ABI or call effects changed.

Do not keep a long `projection.sqlite`/project SQLite reader transaction open across a whole-program build: pinning a WAL snapshot can prevent checkpointing and cause uncontrolled WAL growth. Source object snapshots or short revision-validated transactions are preferable.

### 5.3 Fingerprint scopes for reuse

Use **different dependency closures** for different products:

| Product | Identity depends on | Can reuse when |
|---|---|---|
| Local DFG function object | Function anchor/content, canonical Low P-code/CFG, target machine/lifter/DFG codec, relevant ABI/effect facts and local memory decode dependencies | All these inputs match; changes in inferred target overlay alone do not invalidate it |
| DFG graph set | Ordered function records, unavailable/external coverage, local graph object IDs, body-derived callsite/return directories, base target inventory and source inputs | Complete manifest digest matches |
| Target overlay / query session | DFG set, contextual CALLIND evidence, exhaustive/residual state, overlay algorithm/epoch | Evidence and qualifier set match |
| PSM generation | DFG set, pinned machine-image/data, target environment/base target revision, PSM rules/config/budgets, derived overlay trace/final fixed-point support | Its entire semantic dependency fingerprint matches |
| TagOverlay | PSM generation + explicit tag assignments + tag-propagation policy | These inputs match; DFG need not rebuild |
| Published bundle | Exact IDs of compatible products and their source fingerprint | Every dependency resolves to sealed validated objects |

For v1, make conservative invalidation decisions when a dependency cannot be classified. An uncertain change may cause extra rebuilding, **never** unsound reuse. A symbol rename or UI-only project event must not force a local DFG rebuild unless explicitly read by the source adapter as analysis evidence.

### 5.4 Stable anchors versus generation handles

Define canonical anchors in the sense of normative design §5:

```text
ProgramImageId = canonical module set + target identity
FunctionAnchor = module/address-space + entry RVA + body discriminator
FunctionContentId = canonical body/CFG + profile/lifter/schema fingerprint
OperationAnchor = FunctionAnchor/ContentId + instruction RVA + P-code ordinal + kind/fingerprint
ValueAnchor = defining operation/port/slice OR qualified entry/constant/PHI/effect role
EdgeAnchor = source/target occurrence anchors + edge kind and ordinals
GlobalStorageAnchor = address space/module/interval or TLS/frame/lifetime identity
```

Never use `std::hash`, a raw pointer, process-local `graph_version`, a dense operation ID without node kind or a naked PSM vector index as a public persistent identity. Collision-check canonical material; ensure PHI/edge identity is nonrecursive and preserves parallel edge occurrences. Use checked 64-bit/segmented handles when row counts overflow 32-bit.

**Important distinction:** an underlying stable local **source anchor** is content qualified but is **not inherently tied to a publication generation**. An RPC `NodeRef` wraps `(bundleGenerationId, FunctionContentId, stableNodeAnchor, nodeKind, optional context/bit range)`. It is valid only while the referenced generation is retained. Cross-generation navigation may explicitly re-resolve a source anchor and report `changed`/`ambiguous`/`missing`; it must not silently interpret a previous dense handle in a new model.

## 6. Persistent artifacts and catalog schema

### 6.1 Storage policy and evidence gate

**Repository-instruction adjustment:** keep queryable analysis catalogs and postings in the existing project `projection.sqlite`, as required by the current root `AGENTS.md`. Do not add a second analysis catalog database. `runtime.sqlite` remains the independent task-queue sidecar. Store large immutable local graph pages, canonical source inputs, compact PSM tables and proof payloads in the ObjectStore under separated namespaces. The projection tables are derived/indexed views over those durable analysis artifacts; they must not be confused with event-sourced program truth.

Because `projection.sqlite` can be rebuilt from the event log, define its analysis-table lifecycle explicitly. A normal open reuses the current projection and its analysis rows. If projection recovery/rebuild discards derived analysis rows, do not enumerate or rehydrate the complete model synchronously during project open: report analysis as unavailable/stale, then enqueue bounded background restoration from durable analysis manifests or a rebuild task. If reliable restoration is not available for a schema version, invalidate the derived bundle and rebuild it asynchronously. No legacy analysis-data migration is required solely for development projects.

Put small analysis metadata, indexes, source/manifests, build journal and publication pointers into namespaced tables in `projection.sqlite`; keep the task queue in `runtime.sqlite`. **Do not assume** the ObjectStore's existing segment/range-read API is ideal without a Phase 0 benchmark against SQLite page BLOBs: object packs may win throughput, while indexed SQLite BLOB pages may simplify smaller random accesses. The chosen production implementation must meet the same checked, immutable and paged interface.

Do **not** store every machine operation as a JSON SQLite row, cache an entire program in RAM, serialize a single whole-program snapshot for each query, or store these derived artifacts in an event-log projection. JSON/CBOR diagnostics remain useful; the runtime hot path should use typed versioned binary records and deterministic order.

### 6.2 Suggested catalog entities (logical schema, not final SQL)

| Table / key | Minimum content | Required index/access path |
|---|---|---|
| `program_analysis_meta(id=1)` | analysis table/codec versions, project image identity, maintenance epoch | singleton primary key; versioned with the projection schema |
| `source_epoch(source_id)` | canonical manifest object/digest, source revision, dependencies, completeness of source capture | source identity unique |
| `dfg_set(dfg_id)` | source ID, builder/codec profile, sealed status, function/graph coverage counts, call directory manifest | `(source_id, builder_fingerprint)` |
| `dfg_function(dfg_id, function_id)` | stable function anchor/content ID, availability/frontier, object/page directory ID, graph stats | PK by `(dfg_id,function_id)`; unique stable anchor where unambiguous |
| `dfg_node_page(dfg_id, function_id, local_anchor_range)` | indexed adjacency/CFG/value/object extents, codec/checksum/locator | covering range lookup, keyed by graph and node/operation kind |
| `dfg_callsite(dfg_id, callsite_anchor, candidate_ordinal)` | source function/anchor, base candidates, guard, completeness/residual, arg/return/effect bridge and evidence pointer | callsite -> candidates; callee -> callsites |
| `target_overlay(overlay_id)` | parent DFG set, base target epoch, deterministic target evidence/guards/residuals, result digest | `(dfg_id, overlay_fingerprint)` |
| `psm_generation(psm_id)` | DFG set, source data, PSM rule/policy fingerprint, overlay ID/epoch, sealed fact table directory, coverage and frontiers | `(dfg_id, rules_fingerprint, overlay_id)` |
| `psm_page(psm_id, table_kind, page_key)` | immutable page locator, row extents, type/schema, checksum, dictionary references | `(psm_id,table_kind,page_key)` |
| `psm_posting(psm_id, posting_kind, key, sort_key)` | compact ranges/page locators for function/group/node/field/tag/context/proof lookups | leading query predicate + `(sort_key)` for keyset pagination |
| `analysis_bundle(bundle_id)` | compatible `source_id`, `dfg_id`, `psm_id?`, `tag_overlay_id?`, manifest/checksums, flags | sealed bundle lookup |
| `active_bundle(project_id)` | active bundle ID and publication counter | singleton project pointer; transactional CAS |
| `build_attempt(attempt_id)` | task ID, source/policy, writer fencing token, phase, committed cursor, errors, policy, progress counters | `(task_id,attempt_id)` + active source/request identity |
| `staged_object(attempt_id, object_id)` | object state, safe locator, recorded checksum, stage/ownership | ownership/recovery enumeration |
| `object_reachability(object_id, owner_kind, owner_id)` | references from sealed or staged manifest, with pack/segment accounting where applicable | `object_id`, `(owner_kind,owner_id)` |
| `generation_pin(pin_id)` | generation, owner/process/incarnation, expiry/heartbeat, read role | generation and expiry indexes |
| `cleanup_journal(id)` | mark/sweep epoch, candidate tombstone, physical pack state and retry status | incremental bounded scans |

Large postings should **not** necessarily be represented as a SQLite row per node/occurrence: the preferred implementation stores sorted page ranges and small index keys in SQLite, with compact postings in immutable payload pages. Materialize only the indexes needed by actual API endpoints and prove index-selectivity with `EXPLAIN QUERY PLAN`. Index updates occur outside publication-critical transactions.

A concrete projection schema change must define foreign-key/unique checks, prepared statements, SQLite busy timeouts, WAL checkpoint behavior, corruption handling, checked integer multiplication/offsets, encoding version and migration/rebuild tests. The object manifests are durable artifact truth; projection rows are their indexed query view. Corrupt or missing projection analysis rows must be surfaced and restored/rebuilt deliberately, never silently populated by an unbounded project-open scan.

### 6.3 Graph object format and bounded access

Per-function **sealed** local graphs contain canonical operations/values, CFG blocks/parallel edges, entry/exit storage, memory/call effects, typed guards and frontiers. Store independently versioned page directories and typed pages (operations, values, adjacency, CFG, boundary, selected bit-range metadata), with checksums and defensive size bounds. A small function may occupy one page; large functions must support selected adjacency/neighbor reads without loading the entire body. A codec is *not* a durable query solution unless it has an indexed read path.

Required graph repository interface (conceptual):

```cpp
// Interfaces and names are illustrative; adapt to existing Core contracts.
GraphDirectory get_directory(DfgSetId, FunctionAnchor);
Result<GraphPageLease> lease_page(DfgSetId, GraphPageKey, BudgetToken);
Result<NodeNeighborsPage> read_neighbors(StableNodeRef, Direction, Cursor, Limits);
Result<CallBoundaryPage> read_callsite(CallsiteAnchor, ContextFilter, Limits);
```

Refactor the existing Global DFG **query implementation** to acquire pages/leases through this boundary. Do **not** implement a second approximate bit-flow or interprocedural resolver in Runtime. Preserve a test-only/in-memory repository for differential comparison with the persistent implementation. A hard function-size guard before graph construction is necessary if the current builder needs a complete function input/body in memory; either support streaming construction or issue a typed `function_over_budget` frontier (if policy allows partial) rather than an OOM or silent truncation.

Reuse identical local DFG objects across PSM rebuilds. Graph eviction unloads cached bytes, **not** the function's existence, target directory, graph generation, or source inputs. Store/reload canonical inputs separately when necessary for a legal recompilation or source-equivalent comparison.

### 6.4 PSM durable storage: migration rather than wholesale redesign

The PSM design already records extensive P10 work: bounded page-backed fact families, compact snapshot codec, deterministic postings and reload tests. Reuse their **storage-neutral Core contracts** (including `ISemanticRowPageStore`/`SemanticPagedRowView`) where viable. But distinguish:

1. **Temporary spill** used during a build: may be local/process-owned and invalid after restart.
2. **Portable compact generation**: stable and serializable, but potentially expensive to decode for one query.
3. **Runtime indexed read generation**: persisted, sealed, query-selective and self-contained for group/field/relations/explain without materializing the entire program.

Adopt this decision sequence:

- **Approach A (preferred initial spike):** persist the existing compact PSM generation and build a deterministic, page-readable **read projection** and its indexes from its canonical rows. Retain stable/rebased semantic handles and shared dictionaries; production API reads only requested page extents. Prefer a one-time post-build conversion on staged files if the existing codec is not natively random-access. This limits solver changes.
- **Approach B (only if A fails measured gates):** add a storage-neutral typed page writer/sink consumed directly by the PSM fixed-point engine, plus immutable page reader. Preserve the existing `ProgramSemanticModel` and snapshot interfaces for standalone/fixture compatibility. Do not let the engine depend on SQLite or ObjectStore.
- Both approaches must support **atomic snapshot publication**, sorted canonical identities, versioned codecs, stale/corrupt rejection, dense-handle validation, proof DAG reference closure, context/guard/epoch round-trip and exact `may/must` alternatives.

Maintain one static source observation with separately interned contextual bindings; do not deduplicate independent LOAD/STORE source operations merely because their offsets match. Store proof summaries/explanations in PSM pages; load original DFG only when the user opens a source-level operation. Preserve semantics for object versus pointee, history versus current state, type interpretation and semantic-tag policy. A `get_group` must not chase through all source graphs to synthesize what PSM was supposed to index.

**Gate:** compare the existing standalone `find_node_views`, `get_group`, `get_type`, `query_fields`, `query_dispatch`, `explain` and tags/overlay behavior with the persisted reader after a fresh process start and **forced graph + PSM page eviction**. Compare canonical typed facts, support counts, contexts, guards, signed byte offsets, exact bit intervals, frontiers and proofs, not only pretty printed text.

### 6.5 A staged generation is not an active generation

All object/page outputs belong to a **staging attempt** until verified. Verify object checksums, manifest cross-references, row and bit-range bounds, source dependency digests, dangling handles, duplicate conflicting IDs, proof grounding, canonical indexes and source/revision consistency. Only a sealed PSM/DFG bundle can become active. If policy permits a **partial** model, partiality is an explicit content property with detailed reasons and coverage, never the result of accidentally skipping a stage.

## 7. Bounded memory, I/O and concurrency

### 7.1 Resource classes and hard/soft limits

Track and admit separately:

| Class | What counts | Enforced by |
|---|---|---|
| DFG decoded graph/page cache | resident decoded operations/values, adjacency and dependent buffers | byte-limited shared cache and scoped move-only leases |
| PSM read-page cache | mapped/read/decoded fact and proof pages, dictionaries | model/process page cache; no reference escaping an evictable frame |
| Build engine working set | `FunctionWork`, detached graph projections, rule/worklists, interner tables, solver SCCs and certification state | streaming/partitioning/spill, stage-local ownership and per-run admission |
| Source acquisition | canonical Low P-code input buffers, static image window, decoder work buffers | bounded source pages/leases and cancellation |
| Serialization/SQLite/OS | codec scratch, uncompressed page, SQLite cache and mapping, decompression and write queues | explicit per-request/per-writer allocations, connection/page-cache configuration |
| RPC and cursors | serialized response, pending continuation states, concurrent leased pages, frontend expansion | per-query work/byte/time limits and process/global quotas |
| Disk and objects | active+staging+retained graph/fact pages, spill, WAL, orphan grace window | disk preflight, per-attempt quotas and bounded maintenance GC |

**Candidate starting values, not proven capacity guarantees:** shared analysis read cache 512 MiB (up to 384 MiB DFG + 128 MiB PSM), initial one active whole-program PSM builder per backend process, at most one active staging attempt per project. The previous 512 MiB build-spill proposal can be a **target configuration**, not an enforceable total RSS promise until P2's unbounded detached work is removed and measured. Count pinned bytes and temporary peak **in addition** to cache resident bytes. A previously documented L2-scale PSM run reported ~14.85 GB private memory, despite bounded page-cache payloads; this illustrates why P12 cannot be inferred from a cache cap.

Declare a configurable **total process analysis admission envelope**, separate from OS baseline/UI/non-analysis allocations. Reject or queue work whose reserved peak cannot be safely admitted, or explicitly label an unaccounted stage as experimental. A cache must refuse pin admission if all frames are leased; callers receive typed `resource_exhausted`, not a dangling view. Never evict objects held by active graph leases/query pages. Avoid holding a Global DFG publication lock while waiting for cold object I/O; verify identity again after reacquisition.

### 7.2 P2 dependency and pathological single-function handling

A cold PSM whole-program scan may build detached projections proportional to the total corpus even if the original DFG service evicts bodies. **Closing this is a prerequisite for production scale.** Options, selected only after profiling:

- release per-function observation/projection families immediately after their last consumer;
- move canonical intermediate facts to sorted spillable tables and compact directories;
- recompute cheap derived views on demand rather than retaining every projection;
- process dependency SCCs/partitions and retain only bounded active state while preserving stable worklist keys;
- keep graph leases short and avoid unbounded parallel query/call-summary ownership.

A single huge function can defeat an otherwise bounded per-function pipeline. Assert a decoded-input/body/adjacency upper bound before allocation, with a streaming path where feasible. A per-function resource frontier must include the impacted function anchor and actual limit, and remain visible in PSM coverage. Do not silently drop all operations after the budget threshold.

**Implementation progress (2026-11-17):** Runtime checks the sampled PSM memory envelope at bounded checkpoints while materializing function, group, context, relation, proof, frontier, field, dispatch, and tag query-index rows, and again before sealing the index. A breach caused by the adaptive host-headroom limit aborts the prepublication callback and yields the task without marking the index complete; crossing the fixed 6 GiB private-growth ceiling now fails the attempt with an explicit resource diagnostic instead of retrying an identical over-budget build indefinitely. `ClassRecoveryBuildPolicy::on_stage` reports stable stage boundaries to runtime; the process sampler attributes sampled private-growth high-water marks and absolute process working-set high-water marks to inventory, graph handoff, global/current-memory and interprocedural type-transfer passes, use-observation derivation, projection release, query-index materialization, snapshot encoding, and publication in addition to admission/source capture. Working-set values are process-wide samples rather than stage-only allocations, and can include concurrent work. This improves stage diagnosis and retry behavior but does not close P2: detached semantic work remains corpus-proportional, sampling is not allocator enforcement, and representative whole-process dense-workload measurements are still required.

### 7.3 Fair scheduling and admission

A **logical** `build_program_semantics` run is one project-level durable task, not 200,000 independently enqueued tasks. Internally it can use bounded function batches and small short-lived parallel workers. One source-affecting edit should not trigger an uncontrolled series of complete builds: keep **one latest desired source revision** per project and coalesce/supersede older queued attempts; apply debounce/backoff/permission policy as appropriate. Per-project and process-wide memory/CPU/disk limits prevent multi-project starvation.

Work at page boundaries must cooperate with interactive queries. Query admission has its own smaller, reserved budget so a full PSM build cannot starve the user's currently selected function. Expose `queued_for_resources`/`budget_exhausted` instead of hanging RPCs.

## 8. Durable task protocol and real checkpoint semantics

### 8.1 Task identity and stages

Add `build_program_semantics` to the existing durable queue **after Phase 0 confirms task identity, lease, cancellation and retry contracts**. A request is identified by project, desired source fingerprint, DFG/PSM product selection, algorithm/policy fingerprints and caller-controlled build policy. Identical active requests coalesce. Build stages:

```text
capturing_source_epoch
  -> inventory_snapshot
  -> building_dfg_batches
  -> validating_and_sealing_dfg_set
  -> building_psm_from_sealed_dfg
  -> materializing_psm_index_pages
  -> validating_and_sealing_psm
  -> publishing_bundle
  -> settling_queue_task
  -> completed | completed_partial

Exceptional attempt outcomes:
  cancelled | failed | source_changed | lease_lost | quota_exhausted
```

`completed_partial` means analysis reached its configured terminal work policy with **declared** incomplete inputs/frontiers. `cancelled`/`failed` never publishes an unvalidated partial staging model. If the requested products are DFG-only, publishing a **DFG-only bundle** is permitted; it must be explicitly typed as such and never masquerade as a finished PSM result.

### 8.2 Checkpoint payloads and stage-specific restart policy

- **Inventory/DFG batches:** checkpoint durable source ID, stage, stable page cursor, function ordinal range, verified function-graph manifest IDs, output object references, counters, schema/version and attempt token. Re-execution of a batch must be idempotent and validate object fingerprints. Increment only after page/catalog commits.
- **Sealed DFG:** canonical immutable `dfg_id` can be reused after a crash, or for a later identical rebuild, without rerunning local builders.
- **PSM v1:** **restart this stage** from the sealed DFG after an eligible process-crash/lease-loss retry, unless a complete PSM checkpoint mechanism is already independently proven. An explicit **user cancellation terminates the attempt**; a later user-requested rebuild can reuse the sealed DFG but does not silently resume a cancelled task. Reuse immutable supporting source objects; discard or GC abandoned solver scratch. Do not report “resumed from N%” when that fixed-point state was not durably restored.
- **Optional true PSM continuation:** checkpoint all authoritative tables/dictionaries/handle directories, delta and dependent-rule queues, SCC/summary state, guards/contexts/memory epochs, overlay target epoch, may and must-certification dependency versions, pending graph demands, deterministic policy, proof roots and source pin. Resume only if all fingerprint/ownership checks pass. Show that interrupted and uninterrupted runs are canonically equivalent. Checkpoint at solver-consistent barriers, not arbitrary memory snapshots.
- **PSM index conversion:** a deterministic page materializer may checkpoint its own sorted output/input cursors if partial index pages are not exposed to queries. Make conversion idempotent and checksum-verified.

A queue `yield` is not a failure retry; if the existing queue has no yield API, introduce an explicit domain continuation mechanism with the same safety properties rather than marking normal timeslices failed. Lease renewal, cancellation polls and time-sliced worker scheduling occur outside catalog write transactions.

### 8.3 Single-writer fencing

On each queue claim, issue a **monotonic, durable writer epoch/fence token** (`task_id`, `attempt_id`, `writer_epoch`) and store it in the analysis tables of `projection.sqlite`. Stage commits and final publish require the same owner epoch. A worker whose lease expires or whose attempt is superseded may finish an immutable ObjectStore write, but it **cannot** advance a checkpoint or active pointer. Reconcile queue claims and analysis writer ownership without assuming cross-database atomicity.

Explicitly test: worker A loses lease, worker B resumes, A finishes an object write late, B publishes; A's stale catalog transaction must be rejected. Retries use bounded backoff and preserve failure reasons. No two attempts may mutate the same staging manifest concurrently.

## 9. Atomic publication, retention and crash recovery

### 9.1 Publication protocol (ObjectStore + runtime queue DB + projection DB)

The queue's `runtime.sqlite`, `projection.sqlite` and ObjectStore are separate durability domains. **There is no global ACID commit.** The active pointer transaction in the projection's analysis tables is the publication linearization point while that projection generation remains valid.

1. Capture/pin source identity and create a durable `build_attempt` / `staging` record with a fencing epoch and initial catalog journal entry.
2. Write immutable source/DFG/PSM/overlay objects to temporary ObjectStore locations, `fsync`/publish/validate according to the actual ObjectStore durability API, and then register their stable object IDs under the staging attempt. The operation is repeatable: same content must return the same identity, not duplicate an inconsistent payload.
3. Write stage checkpoints and complete page/index manifests in short catalog transactions; periodically seal staging subproducts. **A staged object is not visible as a published generation.**
4. Validate every referenced object and its schema/checksum/extent, every directory/posting/handle/proof closure, coverage counters and all mandatory source/overlay/rule dependencies. Require final source-epoch validation against the project source revision (or a pinned immutable source proof), and verify that the writer still owns its fence.
5. In **one short projection transaction**: recheck fence + source/desired revision, mark bundle `sealed`, link any retained product references, update monotonic publication revision and swap `active_bundle_id`. This transaction is the commit point. Do not hold it while hashing entire source files or loading any DFG body.
6. Settle the queue task and notify subscribers **after** publication. If the process dies in this gap, restart observes the already committed bundle and idempotently settles the queue attempt. Never publish another bundle just to repair task status.
7. On failure before step 5, keep the last-good pointer untouched. Mark attempt failed/cancelled/superseded when possible, and reclaim unreferenced staged objects only after the safe GC protocol.

For a publish-time source race, a source revision must be checked **under an enforceable compare-and-swap relationship** to the source writer protocol. Merely comparing a mutable source value before the transaction is insufficient if it can change independently between that check and commit. Preferred solution: a source-revision fence/validation token coordinated with source mutation, or immutable source-generation identity adopted by the same project-side commit owner. If no atomic handshake exists across source/catalog, publish the immutable generation as `stale/verification_required` and do not call it `current` until the source revision is confirmed; document this limitation.

### 9.2 Readers and pinning

Every read begins by acquiring a **bundle generation pin** (or validating an explicit retained generation). A read uses only DFG/PSM/overlay IDs declared by that bundle, never “current DFG plus last PSM”. The read pin protects all referenced objects and directories while a query/continuation owns them. Page leases are short-lived and independently byte-budgeted. For crash recovery, process-incarnation/heartbeat/expiry or equivalent lease epoch distinguishes dead reader pins; generation retention has a conservative grace window for inactive clients and filesystem cleanup.

Keep the active bundle and configurable last-good history, plus explicitly pinned or still-building products. Retention is **dependency-aware**: a DFG object reused by multiple PSM generations cannot be reclaimed while *any* retained bundle references it. Old source anchors remain navigable only if their bundles are retained; otherwise return `generation_expired` and offer re-resolution against the active bundle.

### 9.3 Conservative object GC, including segment packs

Never do project-wide object enumeration or checksum scans during open. A background maintenance worker:

1. Computes reachability from published bundles, active stages, explicit pins and grace-period/retention records.
2. Marks unreferenced **logical objects** after a safe epoch barrier and journal replay; objects written before their catalog registration may become **orphans** and need age-based reconciliation.
3. Separates logical object references from **physical ObjectStore pack/segment ownership**. Deleting an unreferenced page ID must not remove a segment containing still-referenced pages. Apply the ObjectStore's actual segment reclamation/compaction semantics (verify in Phase 0).
4. Rechecks absence of new pins/references immediately before physical deletion; uses tombstone/retry records for interrupted cleanup and disk-full outcomes.
5. Limits bytes/objects/time per maintenance iteration and reports reclaimed versus retained bytes.

If the store lacks safe selective reclamation, do not ship repeated multi-gigabyte builds with an imaginary GC: first add the needed pack reachability/compaction interface or choose a storage backend with proven deletion behavior.

### 9.4 Opening, migrations, corruption and last-good

Project opening must be cheap: verify the projection schema, read one analysis-summary row if available, and register services. No function enumeration, PSM hydration, graph decoding or GC sweep. Recovery of big interrupted builds is a **background task**, not startup latency. Missing/corrupt analysis projection rows must **not** prevent the project itself from opening; expose `analysis_unavailable` with a diagnostic/rebuild option and preserve durable object files for inspection.

Schema/codec migrations must be versioned and testable. Immutable stored generations with incompatible semantics can remain stale/read-only if supported, or become `rebuild_required`; never silently reinterpret binary rows with a new layout. Do not auto-delete the analysis sidecar on unknown schema.

## 10. Status and freshness model

Do not use one mutually exclusive enum to represent both an ongoing attempt and a readable artifact. Return orthogonal fields:

```json
{
  "attempt": { "state": "queued|building|paused|failed|cancelled|completed", "phase": "...", "taskId": "...", "progress": {} },
  "published": {
    "bundleId": "...",
    "products": ["global_dfg", "program_semantic_model"],
    "freshness": "current|stale|unknown|verification_required",
    "coverage": "complete_inventory|partial_inventory|unavailable",
    "algorithm": "fixed_point|budget_partial|unknown",
    "semanticCertainty": "evidence_qualified",
    "frontierCounts": {},
    "sourceFingerprint": "..."
  }
}
```

The above is **illustrative JSON**, not an existing RPC contract. An absent bundle is `not_built`; a failed successor does **not** erase or relabel an otherwise valid last-good artifact as `failed`. If source-change hooks are comprehensive and trusted, `current` is an O(1) comparison of compact revisions. If binary/project input mutations can bypass those hooks, status is `unknown/verification_required` until background fingerprint reconciliation. Manual build and inspect must remain possible while a previous generation is stale.

Report at least: inventoried internal/external/missing functions, attempted/built DFG bodies, scanned PSM functions, operations/occurrences covered, incomplete bodies, candidate targets/residual open calls, alias/memory/frontier counts, budget stops, rule/overlay/schema versions, and provenance resolution failures. Keep separate `source coverage`, `work termination`, `semantic certainty`, and `availability of each product`.

## 11. Bounded RPC/query API

### 11.1 Query contract rules

All read APIs require an explicit or resolved **published bundle ID**. Responses include its actual DFG/PSM/overlay IDs as appropriate, freshness/coverage and an evidence/frontier summary. Server-side page/byte/work limits are applied **before allocation**. They must be independent of the total number of unrelated functions. An expensive traversal returns a bounded continuation or a typed limit error with retained partial evidence; it never returns success-with-no-edges after silently giving up.

Proposed standard query fields:

```text
request:
  bundleId?                 # omitted -> pin current active bundle at request start
  stableAnchor / groupId / functionId
  contextFilter?, bitRange?, direction?, queryMode?
  pageSize?, byteLimit?, continuation?

response:
  bundleId, dfgId?, psmId?, overlayId?
  items[], nextCursor?, hasMore, completed
  certainty, coverage, frontiers[], truncatedBy?
  diagnostics?              # stale / invalid / unavailable / resource limit
```

`completed=true` applies to **that query's specified scope**, not an assertion that the semantic model knows every possible runtime path. Every continuation must be bound to generation, query kind, parameter digest, user/session permission and codec version. Validate them on every call. Never rely on stable numeric PSM handles after changing generations.

### 11.2 Two different continuation mechanisms

**Indexed keyset pages:** for function lists, group lists, field observations, contexts, frontiers, tag overlays and postings. Token contains the immutable bundle, filter digest and last stable sort key (authenticated/opaque as appropriate). The server recomputes the next bounded page using an index, not an offset into millions of rows. Independent pages remain valid while the generation is retained.

**Stateful DFG traversal continuations:** transparent `value_flow_page` and raw slices already have standalone cursor/worklist machinery described by the design's G05 work. Runtime should **adapt** those cursors to generation-pinned repositories, preserving call-route, matched return frame, bit-range mappings, guard, certainty and visited-state identity. An arbitrary pending graph search may be far larger than a safe opaque URL token: hold it in a **bounded server-side cursor store**, with a small opaque client handle. Track worklist bytes/frames, expiry, lease owner and admission, per-process global budget, cancellation and explicit release. On backend restart, either (a) restore a validated durable cursor state **if implemented and tested**, or (b) return `cursor_expired` so the user can restart traversal from the same stable query root. Never claim a process-local cursor survives restart without such persistence.

For large results, use a short-work-quantum/continuation pattern. A successful HTTP/RPC reply under the time limit may legitimately say `completed=false, hasMore=true` with a retained traversal frontier. A cancelled or quota-exhausted continuation must release page leases and claim bytes. Prevent cross-project/cross-user cursor reuse.

### 11.3 Proposed endpoints and indexed access paths

Names are proposals and must be reconciled with actual Runtime RPC conventions during Phase 0.

| Method | Input scope | Required bounded output/index |
|---|---|---|
| `programAnalysis/status` | project | active bundle + attempt + stale/source summary by primary key; O(1) catalog metadata, no corpus hash |
| `programAnalysis/build` | project + optional policy | enqueue/coalesce, return durable `taskId` and request identity immediately |
| existing `taskQueue/control`, `taskQueue/list`, `taskQueue/runs` | task ID + bounded filter | stop/pause/resume/restart and task progress; reuse actual queue semantics |
| `globalDfg/functionGraphPage` | bundle, function, block/anchor/page | selected CFG/DFG nodes and edges; adjacency directory and single/multiple bounded page reads |
| `globalDfg/crossCallExpansion` | callsite + optional context | candidate target alternatives + guards/evidence/residual; matching arg/return/effect bridge and callee locator |
| `globalDfg/valueFlowPage` | source node/range, direction, context, cursor | canonical transparent bit movement and computed influence, matched call paths, typed guards and frontiers |
| `globalDfg/sourceAnchor` | stable local node/operation ID | function source location and canonical P-code ordinal for source navigation |
| `programSemantics/functionGroups` | one function, optional context/tag/type filter | page **relevant** group postings; include cross-function contributor counts without fetching all members |
| `programSemantics/nodeViews` | qualified node anchor/range/context | all applicable contextual occurrence/group/type/semantic-domain views; no arbitrary single interpretation |
| `programSemantics/group` | group ID | compact summary; bounded neighboring relations, type/layout candidates, contexts and unresolved prerequisites |
| `programSemantics/fields` | group/type view + offset/range filter | page static access observations, byte/bit ranges, array strides, exact/may roles, guards and support anchors |
| `programSemantics/relations` | subject + kind/direction filter | adjacency/posting pages preserving ExactBits versus SameObject/MayAlias/TypeRelation distinction |
| `programSemantics/dispatch` | callsite/context | overlay targets, vtable/table-slot proof, exhaustion/residual and pending-body reasons |
| `programSemantics/explain` | claim/observation ID, bounded depth/work | parent-linked AND/OR proof slice, machine witnesses, contradiction and unmet-prerequisite frontiers |
| `programSemantics/frontiers` | function/group/reason filter | paged open dependency reasons and affected context/range |
| `programSemantics/tags` | subject/context + overlay ID | separate computed versus explicitly assigned tags; policy/provenance and conflict diagnostics |

For every endpoint, define `maxItems`, `maxUncompressedBytes`, `maxCursorBytes`, `maxWorkStates`, `maxGraphPages`, deadline and worst-case temporary allocation. Use an admission token that covers both repository I/O and response serialization. Document selected SQL indexes, expected page reads and an `EXPLAIN QUERY PLAN` test. **No endpoint scans all 200,000 functions or hydrates the entire PSM to display one function's metadata.**

### 11.4 Latency policy and uncertainty

Retain the earlier **target** of <1 s average server latency for normal indexed reads and a **server processing deadline** near 3 s for interactive RPC, but do **not** promise that cold disk/network/large proof traversal always finishes within that wall time. For incomplete work: paginate/continue, return `resource_frontier`/`deadline_exceeded` with safe partial semantics, or schedule a separate bounded analysis operation if genuinely necessary. Measure P50/P95/P99 both warm and cold and whether responses are complete versus continued. An endpoint that returns in 3 s only because it omits needed evidence fails the correctness gate.

## 12. Frontend: two graph models, one interaction foundation

### 12.1 Preserve High P-code viewer compatibility

The earlier plan identifies `re-vscode/webview/src/components/DfgViewer.tsx` and `webview/src/lib/highPcode.ts` as High-P-code-specific. Verify their current paths and props before modifying them. Extract only graph-agnostic primitives: viewport/pan/zoom, selection, search, focus, bounded layout/virtualization, edge routing, keyboard navigation and loader/error states. Keep explicit typed adapters:

```text
GraphViewModel (canvas interaction only)
  |- HighPcodeGraphAdapter   # existing High P-code semantics/DTOs unchanged
  `- GlobalDfgGraphAdapter  # Low P-code, CFG, value, memory, call, effect,
                           # bit transition, may/unknown and provenance
```

Do not cast Low P-code operations into High P-code DTOs. The Global DFG adapter must represent multiple call edges to the same callee with distinct callsite contexts; resolved and unresolved target alternatives; exact copies versus computed bit influence; and source graph/body state (missing/partial/unavailable).

### 12.2 Global DFG explorer

Open **one function** by default and page its selected CFG/DFG neighborhood. A selected direct/indirect call shows a **callsite bridge** with target alternatives, evidence/guards, arg->formal substitutions, return->caller mapping, effects and residual unknown. “Open callee” loads that function in a separate pane/tab/card, preserving a visible path back to the caller and highlighting the corresponding callsite. Recursive revisits become a cycle indicator/stack entry, not infinite expansion. Never render the entire program into one SVG.

The edge inspector displays precise source/destination half-open bit ranges, mapping type (identity/extract/compose/influence), MAY/MUST and source operation anchor. Dense graph expansion uses server cursors and hard node/edge caps. An unreturned page is an unresolved/loading state, **not** evidence that no flow exists.

### 12.3 Program Semantic Inspector

Provide a function-first semantic browser with server-paged group/type candidate rows. A selected group shows: alternative contextual views, observation-backed fields with signed offsets and bit intervals, array stride, scalar/pointer/pointee relations, applicable typed guard/discriminator, state epoch, read/write evidence, support count, contradictions, semantic domains/tags and unresolved dependencies. Link source evidence to the appropriate Global DFG operation, never to a guessed High P-code node.

The right-hand explanation panel displays an AND/OR proof slice plus frontiers; separate current state from historical observations and separate machine proof from inferred layout interpretation. Show explicit **MUST**, **MAY**, **HYPOTHESIS** or **UNKNOWN** labels as supported by the model. Do **not** invent confidence percentages; evidence count is not a calibrated probability. Clearly mark stale/partial generations, expired anchors and unsupported codec/schema.

### 12.4 UI navigation and consistency

Navigation preserves `(bundleId, functionAnchor, nodeKind, nodeAnchor, optional bitRange/context)` across panels. A PSM row and a DFG pane must never silently refer to different published generations. Provide “switch to newest generation” as a deliberate re-resolution that can report missing/changed/ambiguous evidence. Place progress/status behind a lightweight subscription or bounded polling of status, not a full model refresh.

## 13. Telemetry and explanation

Use bounded OTel spans at **task/stage/batch/page/query** granularity. The standalone design already has detailed `global_dfg.*` and `class_recovery.*` spans: reuse naming and parent-child conventions rather than creating a duplicate telemetry vocabulary. Do not emit full stage spans or INFO logs per instruction/function during large batch builds.

Recommended parent shape:

```text
program_analysis.build
  program_analysis.pin_source
  program_analysis.inventory_page
  global_dfg.build_batch
  global_dfg.persist_graph_pages
  program_analysis.seal_dfg_set
  class_recovery.build_psm
    class_recovery.fact_extraction_batch
    class_recovery.fixed_point_epoch
    class_recovery.certification_epoch
  program_analysis.materialize_psm_index
  program_analysis.validate_bundle
  program_analysis.publish_bundle
program_analysis.query
  program_analysis.acquire_bundle_pin
  global_dfg.page_read | class_recovery.fact_page_read
  program_analysis.encode_response
program_analysis.gc_cycle
```

Metrics/counters include source revision/fingerprint *category*, eligible/missing function counts, graph build bytes and time, low P-code operations, node/edge and bit-flow page counts, PSM occurrences/facts/relations/proofs/contexts, call-target/residual changes, fixed-point iterations/certification invalidations, DFG/PSM page cache hit/miss/pinned/reject bytes, **detached `FunctionWork`/solver RSS and stage high-water**, active worklist/continuation bytes, SQLite query plan/timing, ObjectStore logical/physical/storage bytes and corruption, staged/retained/orphan/GC objects, query P50/P95/P99, frontiers and disk failures.

Avoid high-cardinality labels containing binary contents, function names, raw addresses, paths or arbitrary IDs. Put selected identities in sampled traces/log attributes. Error logs must distinguish invalid source input, ambiguous/missing target, budget frontier, source-changed, lease-lost, code/schema mismatch, missing object and checksum failure. “Explain why absent?” returns the correct missing prerequisite/frontier (owner, call/alias, guard subject, memory clobber, missing image byte, unreachable route, precision/widening limit), not an empty output.

## 14. Correctness and acceptance tests

### 14.1 Unit/integration matrix

| Area | Required tests | Gate |
|---|---|---|
| Source provider | real project-derived Low P-code, deterministic ordered pages, missing/import bodies, noncontiguous CFG, changed instruction/data/ABI mid-build, image relocation/TLS/endianness, cancellation | no High P-code dependency; no mixed-epoch publish; missing inputs have typed reasons |
| Stable identities | process restart, stable synthetic/PHI/parallel edges, node kind collision, 32-bit handle overflow, digest preimage check, relocation/rebased module | source anchors resolve exactly or explicitly changed/ambiguous, never silently to another node |
| DFG graph pages | multi-page value/CFG/adjacency, call-bridge metadata, packed/SIMD mappings, small and giant functions, corruption/short read, cold-cache eviction, two concurrent readers | equal canonical query results before/after restart and cache eviction; bounded read allocations |
| Global DFG interprocedural | direct call, CALLIND multiple target/residual, recursion/10k-deep relay, matched caller returns, memory fragments/opaque clobber, typed guards, partial frontier continuation | no callsite conflation, no lost transform/guard/unknown, standalone oracle equivalence |
| PSM persisted reader | occurrence->context->group and reverse, signed bit spans, independent operation support, type/object/tag distinctions, proof AND/OR, open frontiers, pointer/array/vtable, tag overlay | every supported semantic query equals standalone in-memory oracle after forced eviction/restart |
| PSM fixed point | target/alias may growth invalidates must; no cyclic self-support; separate callers; shared-helper polymorphism; memory epoch/guard subject; no source-type leakage | same canonical facts as independent test oracle with no may-to-must leak |
| PSM stage restart | terminate at each stage; restart from sealed DFG; deliberately fail when staged solver tables are incomplete; optional real checkpoint differential | resumed/restarted end result canonically equals clean run; no fake partial publish |
| Queue fencing | two claims/stale writer, lease expiry, yield, cancellation, duplicates, policy/source changes, backoff, disk-full and resource queueing | one active writer and no stale pointer overwrite; eventual idempotent settlement |
| Publication/GC | crash before/after object write, catalog journal commit, DFG seal, PSM/index seal, active swap, queue settlement; shared pack refs, reader pin versus sweep, orphan grace | last-good always valid, no live object deleted, eventual bounded cleanup/recovery |
| RPC/cursors | query filters/anchors, page/byte/time limits, stale generation and foreign token, cursor expiry/release, cold traversal continuation and resolver version pin | bounded memory, no full scan; partial completion explicitly signaled |
| Frontend | High P-code baseline unchanged, global DFG Low P-code/bit labels, callsite bridge, recursion, stale/partial errors, PSM guard/field/proof -> DFG navigation | no backend graph hydration for unselected functions; no misleading `MUST`/class display |
| Project opening | absent/corrupt/stale/newer schema/partial analysis, large old history, interrupted GC/build | project still opens; metadata-only path under agreed threshold; recovery asynchronous |
| Budget/adversarial | giant function, huge context fanout, indirect target explosion, deep pointer chains, tiny resident cache, multiple projects, low disk | scoped frontier/error; no unbounded worklist/proof/context or analysis-memory growth |

### 14.2 Required semantic fixture obligations

The normative `RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` requires the S1/S2/S3 variants, canonical Low P-code mini-fixtures, M0–M21 rebuild/mutation results and L-scale/ABI lanes specified by `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. **Do not downgrade that mandatory oracle to an optional smoke test.** The design reports a typed catalog of 73 mandatory cases, but not all execution/release gates are marked complete. The fixture specification itself was **not** attached to this review; inspect the real file and test harness before certifying the gate.

Retain independent machine/prerequisite oracles, source reports, snapshot `VERIFY/REWRITE` workflow and Mermaid validation. Verify raw Low P-code semantics and typed PSM results separately. No fixture family ID, source prototype, PDB/DWARF type or expected structure name may be injected into production inference. Compare full-rebuild mutations including **disappearance** of unsupported old facts and no local-DFG SSA rebuild for target-only overlay changes.

### 14.3 Scale and query workloads

Measure a tiered workload (small project fixture; 10k-function relay/recursion; large synthetic graph; 200k-function / ~10m-instruction / ~500k-reference planning tier; representative real binaries). Function count alone is inadequate: record operations, occurrences per function, context/field/target density, graph/PSM compressed and uncompressed bytes, actual call cycles and bitmap complexity. The normative design explicitly warns that 100m occurrences imply **400 MB for one 4-byte column alone**.

Record peak **private/RSS + mapped working set**, detached projections, active worklist, spill, cache/lease, disk+WAL+orphan bytes, build throughput, warm/cold/page-miss latency P50/P95/P99, object GC throughput, source capture time, project open and resume/restart durations. Include cold reopen, forced cache eviction, concurrent interactive queries and a fail/rebuild/GC cycle. Stress tests remain opt-in using the repository's existing mechanism (the earlier plan cites `RECODE_ENABLE_STRESS_TESTS` / `build.bat --include-stress-tests`; verify actual flags).

Do not declare success solely because resident cache rows fit in 512 MiB if overall build process still consumes multi-gigabyte per-corpus projections. Performance claims must state hardware and memory-policy settings. The previous plan's **<10 s project-open** target is an acceptance target, not a replacement for a measured p95 on the representative project. Failure/partiality behavior under constrained resources is part of scale correctness, not a separate “nice-to-have”.

### 14.4 Test ownership and CI workflow

- `services/global_dfg/tests`: canonical anchor, codec, page/lease repository boundary, original transparent/resolver semantics and differential cases.
- `services/class-recovery/tests`: fixed point, PSM compact/read projection parity, proofs/context/tag/guard, mutation and stress semantic oracle.
- `runtime/program_analysis/tests` and `runtime/rpc/tests`: source adapter, actual project lifecycle, ObjectStore/catalog, task fencing/recovery, indexed queries, corruption and admission.
- Frontend checkout tests: adapters, state, callsite bridges, paging, error handling and High P-code regression.

Use focused changes/tests during development and the existing `build.bat class_recovery --test --gtest_filter=... --snapshot-mode=verify` workflow where applicable. Full release gate includes dependent DFG tests, PSM full fixture, new Runtime suites, compiler lanes, frontend suites, regression reports and opt-in scale certification.

## 15. Delivery milestones (ordered by dependency, not by UI convenience)

Every phase ends with code, tests, checked documentation and **an observable gate**. Phases are not considered complete merely because a class/interface compiles.

### Phase 0 — Reality check / dependency audit (**must run first**)

- [x] Trace the real native Low P-code path and source invalidation hooks. Build one actual project-derived function without High P-code.
- [x] Confirm current Global DFG graph inventory/leases/page cursors, body-store and target-overlay interfaces; audit remaining cold-query lock and revision paths.
- [x] Inspect the current PSM snapshot format and compact table codec, snapshot/read/index APIs, and the P2 detached whole-build memory issue in actual code; compare them to design checkbox claims.
- [x] Verify project session, task queue claim/lease/yield/retry semantics, ObjectStore atomic write/range read/pack GC capabilities, RPC DTO/client generation, and the current High P-code viewer.
- [x] Capture a **baseline report** of current tests, memory and source-input correctness. Record changed repository paths/interfaces as deviations from this document.

**Gate:** real Low P-code adapter feasibility demonstrated; integration proof-of-concept runs with existing service APIs; no unresolved architectural assumption is silently treated as implemented.

### Phase 1 — Coherent source and identity

- [ ] Implement source manifest capture or strict immutable/revision-checked provider; cover machine-data and effect dependencies, not only function bodies.
- [ ] Implement deterministic stable function/operation/value/edge anchors and reused graph fingerprint scope.
- [ ] Add source-change notification/freshness metadata with `unknown` fallback; do not block project open.

**Gate:** source edited concurrently -> no mixed-epoch artifact; unchanged target-only overlay -> same local graph identity; anchor resolves after restart and collision/parallel-edge tests pass.

**Implementation progress (2026-11-17):** the runtime DFG profile now derives its default body-codec epoch from the
canonical `GlobalDfgLocalGraph` schema constant instead of duplicating the numeric version. Focused source-identity
coverage asserts that every artifact, architecture, compiler, algorithm, codec, and provider-schema input fences graph
reuse. This closes one version-drift path only; coherent whole-source manifests, freshness metadata, and the full Phase 1
gate remain open.

**Additional implementation progress (2026-11-17):** the runtime source profile now hashes the exact resolved default
ABI/call-effect profile, including argument/return register mappings, preserved ranges, stack layout, and variadic float
mirroring. The project session uses the same captured profile both to configure Global DFG and to form the generation
identity, so a changed register map cannot reuse a graph under an unchanged compiler-spec label. Focused fingerprint
tests cover register/stack changes and the resolved-to-unresolved transition. This closes the explicit ABI/effect
dependency portion of Phase 1; project-wide immutable capture, revision freshness reporting, and stable anchor
verification remain open.

**Additional verification (2026-11-17):** source-identity tests now explicitly verify that changing a callee-preserved
register range changes the ABI/effect fingerprint. The first ordering experiment used an invalid profile: the shared
ABI contract requires preserved ranges to be uniquely sorted, so that profile is rejected before fingerprinting. No
runtime behavior was changed for that rejected input; the corrected test covers a valid one-range mutation.

### Phase 2 — Persistent Global DFG vertical slice

- [ ] Persist one actual project DFG, then whole-program manifest as bounded batches using a graph page codec and checked ObjectStore/catalog.
- [ ] Add indexed `GraphRepository` and scoped lease interface to the *existing* DFG resolver; no duplicate traversal engine.
- [ ] Preserve base calls, multi-target residuals, typed guards, CFG/PHI edge occurrence and bit mappings after eviction/reload.
- [ ] Handle missing/imported/over-budget bodies and object corruption explicitly; add first tested retention/protection primitives.

**Gate:** close/reopen -> same canonical local and cross-call query results; selected page read does not require entire program; peak memory and giant-function case accounted for.

### Phase 3 — PSM persistent query compatibility spike

- [ ] Benchmark **Approach A** existing compact PSM generation + staged indexed read projection before choosing a direct streaming sink.
- [ ] Persist typed fact/dictionary/proof/context pages and keyset indexes with a pinned source/DFG/overlay manifest.
- [ ] Query node views, contextual groups, fields, relations, dispatch, tags, frontiers and explanations without hydrating the full PSM.
- [ ] Keep the standalone in-memory model and snapshot API as the oracle. If and only if A fails measured gates, implement Approach B typed writer interface.

**Gate:** full typed query equivalence before/after restart, cold query with forced page eviction and capped resident read state. **Do not label this a whole-build RAM gate.**

### Phase 4 — Whole-program memory and solver correctness (**production blocker**)

- [ ] Close the PSM design's **P2 whole-build residency** issue: eliminate or bound remaining corpus-proportional detached projections and long-held DFG ownership; audit cold-query locks/cancellation.
- [ ] Demonstrate may/certification invalidation under changing targets and aliases and handle relevant G06/G07/G10 incomplete machine capabilities as explicit frontiers until individually closed.
- [ ] Verify deterministic fixed-point behavior with sealed DFG and target-overlay epoch changes; no self-supported must facts or caller-context conflation.

**Gate:** measured total (not just cache) memory behavior on dense scaling workloads, no loss of semantic oracle results, and explicit resource frontiers. A P2 incomplete state prevents final scale sign-off, not early limited inspection.

**Implementation audit (2026-11-17):** the runtime currently streams the *derived SQLite query projection* in bounded batches, but the Class Recovery callback still receives one fully materialized `ProgramSemanticModel` from `build_and_publish_snapshot`. The full model remains the input to function/group/node/field/relation/context/frontier index generation, so bounded SQL writes do not establish bounded solver or model residency. The analyzer's `maximum_estimated_graph_projection_bytes` limits detached graph projections only; it does not cap all PSM occurrence, proof, context, worklist, or snapshot-model allocations. Phase 3's Approach A compatibility/read spike therefore cannot be treated as satisfying P2. A spillable or typed streaming model/index writer remains required if measured whole-build growth exceeds the supported envelope.

**Projection-lifetime follow-up (2026-11-17):** source review confirms the handoff budget bounds the *sum of estimated detached graph payloads*, but `FunctionWork` retains a graph projection for every admitted function until the later `graph_projection_release` stage. The same large build routine has dozens of direct graph-projection accesses, including interprocedural paths, so replacing those pointers with an on-demand bounded cache requires a deliberate access/lifetime refactor rather than only changing the repository loader. This preserves a concrete next P2 task: add scoped projection acquisition and a measured bounded cache, then differential-test every graph-dependent pass before claiming lower peak residency. Current memory telemetry is useful for measuring stages but does not substitute for this refactor.

**P2 implementation update (2026-11-17):** `SemanticMappedScratchArena` now backs the detached projection's operation rows, flattened operation inputs, value rows, flattened value inputs, and PHI incoming-edge IDs whenever `maximum_estimated_graph_projection_bytes` is nonzero. The arena is build-scoped, receives that same strict aggregate byte cap, uses the configured semantic spill directory, reports allocation/mapped extent metrics, and is released after all graph projections have been destroyed. A parity test compares the heap compatibility path with mapped storage for operations, values, stable occurrences, fields, relations, type evidence, and use observations; the focused case and complete Class Recovery and spill suites passed. This narrows one large detached heap allocation family but does not close P2: other per-function vectors, access/CFG data, worklists, model tables, and the fully materialized PSM remain. Mapped pages are still subject to OS working-set behavior, and storage cost can grow to the configured cap. Measure total RSS/private bytes, page faults, and temporary-disk usage on dense fixtures before expanding this approach or claiming whole-build bounded residency.

**P2 projection-arena expansion (2026-11-17):** the mapped arena now owns the outer row buffers for detached CFG blocks/edges, P-code descriptors, operations, SSA values and their range directories, register-composition descriptors, memory accesses and predecessor IDs, call boundaries/proofs, local entry reads, and compact block guards. This moves fixed-size per-record buffers and flat arrays under the configured projection cap. Nested `std::string`/`std::vector` allocations inside copied CFG/call/storage/guard records, the fallback operation-guard map, the `FunctionWork` inventory/worklists, derived semantic model tables, and the final materialized PSM are still outside the arena. A fresh dense 10,000-function run passed with 500,000 operations: semantic model build took 137,284 ms; peak process-private growth was 922,054,656 bytes and peak working-set growth was 1,150,894,080 bytes. These are useful 10k observations but not proof of a fixed total-memory bound or a substitute for the required 200k representative-density run; P2 remains open.

**Post-expansion 10k measurement (2026-11-17):** the same 10,000-function/500,000-operation case passed after moving the additional projection row families into the mapped arena. Semantic build time was 116,343 ms; sampled private growth was 895,787,008 bytes and working-set growth was 1,126,494,208 bytes. The 20–26 MB lower sampled growth versus the prior sample is not a controlled performance comparison; the measured difference is small relative to whole-model residency and run-to-run variation. The stress report now records scratch strategy, allocated/mapped byte counts, extent count, and successful release after consumers. It remains a 10k sample only and does not close P2 or P12.

**Scratch-metric assertion run (2026-11-17):** the dense fixture passed with explicit report/test evidence of 122,320,000 allocated bytes, 134,283,264 mapped bytes, three extents, and release after graph consumers. That run sampled 919,945,216 bytes of private growth and 1,160,392,704 bytes of working-set growth, with a 98,263 ms semantic build. The variation from the previous 10k sample reinforces that these sampled deltas are diagnostic, not hard resource bounds; the full-model memory requirement and 200k scale gate remain open.

**Sparse 200k scale gate (2026-11-17):** `ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` passed with 200,000 functions and 199,999 call boundaries. The PSM completed in 119,075 ms under a 1.5 GiB estimated graph-projection policy and proved every caller's symbolic RCX entry reaches the shared handler. Whole process high-water was 3,311,792,128 private bytes and 3,442,823,168 working-set bytes during semantic build; the DFG publication phase peaked at 2,410,168,320 private bytes. The test emitted 712,866,681 encoded body bytes (212,961,083 compressed), built a complete model, and wrote `TwoHundredThousandFunctionInventory.performance.md` under the ignored build report directory. This closes the sparse 200k high-fan-in case only; 200k representative-density, real-program, reopen/GC/concurrent-read, and full P2 certification remain open.

**Latest resource observation (2026-11-17):** the 10k opt-in density fixture has a recorded peak sampled private-byte value of 1,117,851,648 bytes above baseline and 582,443,064 bytes of fixed-table payload spilled; the selected 200k dense fixture exited at its preflight because available system commit was below 24 GiB. These results do not certify the 200k baseline. During the latest RPC latency test attempt, host available physical memory was about 2.36 GiB (below the runtime's 4 GiB admission reserve), and C: had about 0.39 GiB free; the PSM RPC task correctly stayed in `retry_wait`. No production reserve was lowered to force that test.

**Resource-limit settlement correction (2026-11-17):** sampled host-headroom pressure still yields the durable task without consuming a failure attempt. A deterministic crossing of the configured fixed process-private ceiling now returns the append-only `resource_limit_exceeded` diagnostic, which the task dispatcher settles as terminal on its first attempt; it no longer spends the general retry budget repeating the same oversized build. This does not close P2: sampling can overshoot between checkpoints, and total solver/model residency remains unbounded by the detached-projection estimate. Focused dispatcher and process-memory tests passed after the change.

### Phase 5 — Durable task, bundles, restart, GC

- [ ] Register `build_program_semantics` and source-change coalescing with bounded internal batches.
- [ ] Implement writer fencing, source validation/CAS, checkpointable DFG, restartable PSM **stage** (without unproven mid-solver resume), idempotent publication and queue reconciliation.
- [ ] Implement generation pinning, last-good, stale/readable bundle state, conservative object/pack GC and bounded restart recovery.
- [ ] Support PSM-only rebuild from unchanged DFG/target-only changes; prove old facts do not leak into new bundle.

**Gate:** fault injection at every publication boundary, late stale writer, reader-vs-GC and disk-full cases preserve valid last-good and cleanly converge on restart.

**Implementation progress (2026-11-17):** a deterministic catalog test now drives SQLite `SQLITE_FULL` from inside the
active-bundle publication transaction and checks rollback of the staged generation row, preservation of the last-good
bundle, and a successful retry after capacity is restored. This closes one publication-boundary fault case; physical
filesystem exhaustion and the remaining crash combinations are still open. The retirement test also now drives
`SQLITE_FULL` while inserting the durable cleanup journal: the transaction preserves the candidate bundle and
publication-order row, leaves no journal or trigger payload, and succeeds on the existing retirement path after
capacity is restored. This closes deterministic SQLite page-limit failure coverage for the catalog detach transaction;
it does not simulate physical filesystem exhaustion in the ObjectStore or PSM snapshot store.

### Phase 6 — RPC and backend performance

- [x] Implement typed DTOs and query service with keyset pages, bounded G05 traversal continuations, explicit generation/overlay pinning and errors.
- [x] Define per-method SQL index/cost plans and hard byte/row/work/admission limits; verify `EXPLAIN QUERY PLAN` and cold-path behavior.
- [x] Exercise status/task controls with stale, partial and missing products; revalidate actual RPC names/client schemas.

**Implementation evidence (2026-11-17):** the backend RPC surface is documented in [`../../runtime/rpc/API.md`](../../runtime/rpc/API.md), including bounded DFG section/value-flow pages, generation-bound reader pins, PSM node/group/field/relation/proof/context/dispatch/tag/frontier pages, response/work limits, and the SQL access paths. [`../../runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../../runtime/program_analysis/tests/analysis_catalog_tests.cppm) asserts indexed query plans for the PSM page families and reader-pin paths. [`../../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm`](../../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) exercises published DFG reads after reopen, transparent traversal, persisted CALLIND resolution, and PSM publication/queries; [`../../runtime/project/tests/project_tests.cppm`](../../runtime/project/tests/project_tests.cppm) covers durable DFG paging, source-change coalescing during a deferred PSM build, and snapshot retirement. This closes the implementation and focused correctness bullets, not the performance gate: representative cold/warm P50/P95/P99 latency measurements and a full large-binary deadline run remain outstanding.

**Latency-test progress (2026-11-17):** the PSM RPC integration fixture now collects request-span durations and asserts each selected page call is below 3 seconds and their mean is below 1 second. The modified test compiled, but its current execution could not reach the PSM query assertions: its durable PSM task remained in `retry_wait` because the host had about 1.55 GiB available while runtime admission requires a 4 GiB reserve. The request-latency assertion therefore remains unverified until the same focused test can run with adequate host headroom; large-binary P50/P95/P99 measurements remain open.

**Updated focused validation (2026-11-17):** after host headroom recovered to about 8.46 GiB available physical memory, the PSM publication/query RPC test ran without a skip and passed, including the per-request 3-second and mean-under-1-second assertions. All four focused Program Analysis RPC cases passed: DFG publication, value-flow after reopen, persisted CALLIND resolution, and PSM publication/query. The project source-change/coalescing test also ran without a skip and passed. These are small checked-in fixtures, so they close the focused latency assertions only; they do not establish representative large-project P50/P95/P99 or the 200k-function resource gate. The previous low-memory retry remains valid as evidence that admission defers work correctly.

**Service regression and scale preflight (2026-11-17):** the full registered `recode_project_tests` executable passed, including the analysis catalog, body/page stores, source identity, process memory sampler, and PSM admission cases. The default Global DFG suite passed, and Class Recovery passed its main, loader-identity, and Mermaid-report checks. Opt-in scale tiers were not run in these default suites. The latest host sample was about 6.59 GiB available physical memory with roughly 5 GiB available on the task volume, below the dense 200k fixture's 24 GiB commit and 20 GiB temporary-disk preflight. This leaves P2/P12 evidence open; it is not a product-test failure.

**Full RPC regression run (2026-11-17):** `build.bat rpc_tests --test --snapshot-mode=VERIFY` passed all 12 registered RPC executables, including the unsplit RPC suite, three parallel shards, and dedicated DFG, transparent value-flow, persisted CALLIND, PSM, debugger, project-migration, Listing, and function-layout targets. CTest completed in 527.28 seconds. This verifies the current backend RPC contract/test surface; it does not close representative large-project P50/P95/P99 latency or P12 scale gates.

**Dense-scale preflight recheck (2026-11-17):** after the full RPC run, the host had 9.62 GiB available physical memory, 10.84 GiB available commit, and 36.89 GiB free on C:. The 200k dense fixture requires at least 24 GiB available commit and 20 GiB free scratch space, so disk headroom is sufficient but memory preflight is not. The dense fixture was not started and its admission threshold was not overridden; P2/P12 remain open.

**Gate:** no whole-model hydration and no unrelated-corpus scan for local queries; lossless interprocedural semantics across pages; measured P50/P95/P99 and safe deadline continuation.

### Phase 7 — Frontend integration

- [x] Extract shared canvas interaction layer only after its typed API is tested; preserve existing High P-code viewer goldens.
- [x] Add Global DFG function-local paging, CALL/CALLIND bridge, two-pane caller/callee navigation, recursion/unknown and bit-range explanations.
- [x] Add PSM function-first group/field/context/proof inspector and source/DFG anchor navigation.

**Gate:** no High P-code regression, no unsupported numeric confidence/must labels, no eager program-wide fetch, correct stale-generation navigation.

### Phase 8 — Full fixture and release-scale audit

- [ ] Complete/verify all outstanding P11 mandatory source/semantic stress cases and compiler lanes.
- [ ] Run P12 real-program and 200k-function representative scale plus runtime reopen/GC/concurrent-read tests.
- [ ] Tune cache/scratch/process limits from measurements, document storage cost, partial policy, schema migrations and operational rebuild/reset tools.
- [ ] Decide whether to enable automatic rebuild-by-default only after cost and starvation behavior are known.

**Gate:** all normative semantic gates relevant to claimed capabilities, all Runtime/UI gates, resource budgets and independent source oracles pass. Otherwise ship as **experimental/limited** with specific unclosed gates listed in release status.

## 16. Review and implementation risks

| Risk | Mitigation / observable rejection criterion |
|---|---|
| “We already have a compact snapshot” is confused with an indexed runtime store | Query one group after a clean restart and forced eviction; inspect actual bytes allocated and pages read. If it hydrates all rows, add projection/indexing. |
| Replacing PSM output API destabilizes a mature solver | Benchmark thin reader first; separate storage contract changes from rule-engine modifications; differential test all fact families. |
| DFG is bounded but PSM `FunctionWork` still grows with the corpus | Measure whole process RSS and stage high-water; close P2 before scale certification. |
| Stage checkpoint exists, so mid-fixed-point state is assumed recoverable | Explicit v1 PSM stage restart; only claim mid-PSM resume after complete, validated solver checkpoint and mutation/overlay differential tests. |
| A late worker publishes after lease loss | Catalog writer fence + publication CAS; crash/retry and two-worker test. |
| Project source changes between source check and active pointer swap | Coordinated source writer revision fence, immutable snapshot or publish `verification_required`; never unconditionally label current. |
| Aggressive GC deletes ObjectStore pack bytes still referenced elsewhere | Pack-aware reachability and pin/grace protocol; fault-inject concurrent reader/build/cleanup. |
| Query cursors become huge/permanent or cross generations | Quota/TTL/release for bounded server worklist continuations; keyset tokens for indexed collections; generation/parameter validation. |
| Incomplete machine capability is promoted to inferred source truth | Typed frontiers and may/must certification, independent oracle and explicit UI status. |
| Different Global DFG and PSM revisions are accidentally paired | One sealed bundle manifest is the sole query entry; all product refs come from it. |
| Target-only change rebuilds all local DFGs | Reuse local content fingerprints and test zero local graph rebuild spans for target-only sequence. |
| Global project event revision invalidates unrelated machine graphs | Product-scoped dependency hashes; verify symbol-only edit does not rebuild DFG unless it changes an actual machine input. |
| Interactive UI triggers expensive whole-program enumeration | Query costs/index proofs and page limits; function-first inspector with explicit expansion. |
| Development docs are mistaken for verified current repo state | Phase 0 source audit, code/test evidence, README updates and explicit unverified status until checked. |

## 17. Recommended defaults and deferred work

**Recommended v1 defaults:** one active staging attempt per project; one whole-program PSM builder per backend process; immutable DFG set reused on target-only changes; current plus last-good retained bundles (with reader-pin grace); source changes mark old bundle stale and **coalesce** latest desired rebuild; bounded interactive query and small keyed page defaults; strict byte+work limits; conservative incomplete semantics. The 512 MiB analysis read cache split is only a starting benchmark setting. Disable automatic expensive whole-program rebuild on every edit until end-to-end costs have been measured; manual initiation and optional coalesced auto mode should both be supported.

**Defer:** fully incremental PSM dependency invalidation; long-lived durable mid-solver checkpointing; cross-project global content deduplication; automatic project-hypothesis/event writes from recovered layouts; whole-program graph rendering; speculative remote graph services; PSM-SMT dependency; free-form numeric type confidence; aggressive GC before pack-awareness; high-concurrency PSM builds before memory admission is proven.

## 18. Final completion checklist

- [ ] Actual project Low P-code is available without High P-code artifacts; every inventoried function is accounted for.
- [ ] Canonical DFG bodies and machine dependencies are source-coherent, stable-anchor addressed and persist/reload with bounded leases/pages.
- [ ] PSM keeps contextual value/object/type/tag distinctions, may/must, bit ranges, call matches, evidence and frontiers unchanged by Runtime persistence.
- [ ] A production query reads one local graph, group or proof page without all DFG bodies or the entire PSM in memory.
- [ ] DFG set, PSM, target overlay and published bundle IDs are linked by a validated immutable manifest; target-only changes reuse local graphs.
- [ ] A fenced durable task can restart DFG work and safely restart the PSM **stage**; no unverified claim of solver-state resumption.
- [ ] Atomic catalog publication, failure recovery, source-change CAS, last-good isolation and pin/pack-aware GC pass crash/fault tests.
- [ ] Status separates attempt state, source freshness, inventory coverage, algorithm termination, product presence and semantic uncertainty.
- [ ] RPC pages/cursors are generation-pinned, memory/time/byte-bounded and preserve guards, callsite correlation and exact bit semantics.
- [ ] Existing High P-code viewer remains intact; Global DFG explorer and PSM inspector page only relevant objects and explain evidence.
- [ ] Observability captures actual peak whole-build RSS, detached solver work, stage costs, cache/GC/DB and source/semantic frontiers.
- [ ] Mandatory PSM fixture/ABI gates, P2 whole-build memory, P11 completeness, P12 scale, and new runtime/frontend tests pass for the advertised support level.
- [ ] Project opens without enumerating/decoding/hydrating analysis; missing/corrupt/stale sidecars are isolated from normal project use.

---

## Appendix A. Source/design traceability

This is a **mapping to the supplied documents**, not a claim that code was freshly inspected.

| Source | Constrains this revision |
|---|---|
| `RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` §1–5 | Global DFG authority, four distinct relations, result records, stable anchors, dense-handle safety |
| §6–8 | whole inventory coverage, subject-bound contexts, memory epochs, typed addresses and packed/SIMD precision |
| §9–12 | type/hierarchy constraints, overlay CALLIND targets, fixed-point may/certification strata, tag overlays |
| §13–15 | dependency ownership, artifact-store independence, memory/cache/compact format, fresh PSM rebuild and machine-oracle fixtures |
| §17–20 (P0–P12) | mandatory test gates, semantic progress claims, scale/release audit; P10 page-working-set progress and outstanding P2/P11/P12 |
| Earlier `RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md` §§3–15 | retained one logical project task, indexed SQLite catalog, immutable ObjectStore pages, frontend adapter split, typed RPC paging and separate status UI; catalog now follows the current root instruction and lives in `projection.sqlite` |

**What is not independently established by this review:** actual current repository APIs/paths; whether ObjectStore supports pack-safe reclamation; whether project source writes can be fenced atomically against analysis publication; whether the existing PSM compact codec is natively random-access; whether the native Low P-code provider is already available; and current performance after the design document's last update. Those become explicit Phase 0 engineering findings, not assumptions hidden in implementation.

## Appendix B. Decision records to keep beside implementation

For each major choice, record a short ADR/test artifact with: **choice, verified existing API, alternatives tried, source dependency fingerprint, benchmark corpus, memory/cold-query result, failure behavior, new schema/version, rollback path**. The first required ADRs are:

1. Native Low P-code acquisition and immutable source epoch.
2. DFG object-page directory and page codec versus SQLite indexed BLOB pages.
3. PSM compact read projection (Approach A) versus streaming sink (Approach B).
4. Task fencing/source publication handshake and PSM stage-restart semantics.
5. Physical ObjectStore segment reclamation, reader generation pins and retention.
6. Resident + whole-build memory admission policy and release-scale evidence.

The architecture is accepted **by observable correctness and resource gates**, not by selecting a particular class/interface name in advance.

**P2 compact CFG-row refinement and revalidation (2026-11-17):** detached CFG rows now use a compact block ID/loop flag and spans into shared PMR arenas for function-relative instruction offsets and operation IDs. Construction reserves exact arena totals first and validates each retained instruction belongs to its function address space. Compact verified rows keep the block head plus the function-entry coordinate only when distinct; fallback rows retain all operation memberships. This removes nested per-block vector headers and heap allocations from the detached projection and charges the row/coordinate capacity to the mapped graph-projection arena limit. The CFG consumer stage clears row references after their final use; telemetry and tests explicitly state that the monotonic arena remains mapped until the enclosing graph-projection release boundary.

The focused Class Recovery residency filter passed after the final telemetry change, and the full registered Class Recovery CTest suite passed 3/3 before that metadata-only wording/assertion update. The opt-in 10,000-function, 500,000-operation representative-density test passed: semantic build 109,032 ms; sampled private-memory delta 915,726,336 bytes; sampled working-set delta 1,147,535,360 bytes; scratch allocated/mapped 121,840,000/134,283,264 bytes. These are one machine-dependent sample, not controlled evidence of lower total memory.

The 200,000-function representative-density tier remains unvalidated. Its correct opt-in disabled-test invocation selected one case but the safety guard skipped it because Windows reported 10,538,999,808 bytes of available system commit, below the unchanged 24 GiB floor. A preceding CTest invocation used a filter without the DISABLED_ prefix and therefore selected zero GoogleTests despite CTest returning success; the empty selection was caught in LastTest.log, recorded, and corrected. No resource threshold was overridden. The sparse 200,000-function tier and 10,000-function density tier remain distinct coverage and do not substitute for this skipped dense tier.

**Projection-release telemetry correction and P-code handoff refinement (2026-11-17):** lifecycle review found that the early local-entry-read and memory-access stages call `clear()` on PMR vectors backed by the shared monotonic graph arena. Those calls clear row references but do not return their capacity to the OS or mapped scratch file. Their spans/logs now report `logical_references_cleared=true`, `physical_release_completed=false`, zero remaining rows, and estimated retained vector capacity; the actual backing is released only at graph-projection teardown. Residency tests assert this distinction for both row families. The detached P-code operation descriptor also now carries its own storage-elision bit, replacing a retained byte-per-operation FunctionWork side vector; one reusable byte scratch buffer is released at the end of handoff. This reduces per-operation side allocations without changing semantic facts. The focused residency validation passed all 10 `ClassRecoveryResidencyTest` cases; the full Class Recovery suite was not repeated for this instrumentation and descriptor-layout slice. The 200k representative-density safety gate remains open as recorded above.

**Post-P-code-row density sample (2026-11-17):** after inlining storage-elision state into operation rows, the opt-in 10,000-function/500,000-operation test passed. Its semantic build measured 96,361 ms, sampled private-memory growth of 893,079,552 bytes, working-set growth of 1,125,543,936 bytes, and graph scratch of 121,840,000 allocated / 134,283,264 mapped bytes. The same continuation passed the full Class Recovery CTest suite 3/3 in 90.02 seconds. These runs verify parity and current behavior but are not controlled before/after measurements; observed memory variation cannot be attributed to the one-byte row flag or scratch reuse. The run is not a dense 200k certification.

**P2 single-owner work-row refinement (2026-11-17):** each detached `FunctionWorkGraphProjection` is referenced only by its owning `FunctionWork`; callbacks and cross-function indexes retain function indexes/local IDs and re-resolve the graph, not a second graph owner. The owner changed from `shared_ptr` to `unique_ptr`, with a compile-time noncopyable/single-owner invariant and residency telemetry/test coverage. On a 64-bit build this reduces the fixed owner slot from 16 to 8 bytes per function, or 1.6 MB at 200,000 functions, and removes each shared control block. Avoiding shared-reference bookkeeping may slightly reduce CPU work, but no speedup is claimed because this was not benchmarked. It does not change temporary-disk usage. The full Class Recovery suite and Mermaid verifier pass after the change; this bounded row reduction does not resolve the P2 whole-build memory gate or dense 200k validation.

**Collector documentation consistency (2026-11-17):** `runtime/rpc/API.md` incorrectly described DFG/PSM reader pins as protection for a future collector and claimed physical generation/ObjectStore GC was not implemented. Source review confirmed the durable `reclaim_program_analysis` worker retires bundles and reclaims unshared PSM snapshots, normalized PSM rows, and DFG body/page packs through bounded restartable journal steps; bounded orphan reconcilers are also present. The API description now matches those implemented protections and lists the actual remaining validation gaps: physical filesystem exhaustion, `SQLITE_FULL` during publication/retirement, cross-process stress, and scale measurements. No code behavior changed.

**Representative-density rerun after single-owner projection change (2026-11-17):** explicitly enabled `ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` passed on 10,000 functions and 500,000 Low P-code operations. The generated performance report records 121,840,000 allocated / 134,283,264 mapped projection-scratch bytes, semantic build time 163,767 ms, peak sampled private growth 894,885,888 bytes, and peak sampled working-set growth 1,132,797,952 bytes. CTest completed in 198.43 seconds. The numbers confirm the checked-in density lane and scratch release behavior on this sample; they are not a controlled comparison and do not establish a 200,000-function bound or close P2/P12. The same opt-in test remains excluded from default Class Recovery/full-backend test runs.

**Snapshot validation optimization review (2026-11-17):** The 1k compact snapshot measured 61.2 MB and 5.15 s, while the 10k encode diagnostic exceeded its 20-minute cap. Review found per-node anchor collision validation retaining an allocating ordered-map entry with two strings for each occurrence. The implementation now uses a 32-byte digest-key vector sorted once and preserves exact duplicate/collision checks by reacquiring rows only for equal digests. This is an implementation hypothesis, not a closed performance gate; focused validation is pending. The 10k probe remains terminated at the documented cap and no encoded-size result was produced.

**Implementation checkpoint (2026-11-17):** Compact-snapshot node-anchor validation now uses sorted 32-byte SHA-256 keys with exact canonical-material rechecks only for digest matches, and emits a child span with row count and duration. This removes the previous per-occurrence `std::map<string,string>` tree allocation pattern. The 1,000-function probe passed with 103,000 occurrences, 104,000 relations, 61,229,545 encoded bytes, 1,802.5 ms node-anchor validation, and 6,629 ms total compact encoding. Focused snapshot codec/publication tests passed 7/7; full Class Recovery and Mermaid validation passed 3/3 CTest targets; Global DFG passed 1/1; project/program-analysis storage tests passed 1/1. A fresh 10k snapshot probe remains outstanding; the previous pre-optimization attempt was stopped at 20 minutes. The program-analysis RPC build was paused by user request at 418/420 compile steps before CTest began.

**Goal status: paused by user request (2026-11-17).** Remaining work includes the isolated program-analysis RPC tests, a fresh 10k snapshot/storage measurement, any fixes they reveal, the remaining integration acceptance gates, and final report reconciliation. This checkpoint does not claim full plan completion.
