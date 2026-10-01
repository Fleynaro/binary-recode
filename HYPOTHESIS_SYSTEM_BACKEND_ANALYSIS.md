# Backend Architecture and Integration Plan for a Hypothesis-Centered ReCode

**Investigation date:** 2026-10-01

**Scope:** Native C++ backend, project persistence, analyzer model, type model, and decompiler-facing queries.
**Mode:** Read-only source investigation. No backend code, database, or project data was changed.

## Executive Summary

ReCode already has an event log and rebuildable projections, but the events currently describe changes to a single canonical state. They do not represent competing hypotheses. Replaying the log rebuilds the latest function or type descriptor; earlier versions remain in history but are not exposed as live alternatives and do not carry general confidence, evidence, author, or branch semantics.

For functions, the practical limit is imposed before SQLite. The analyzer context stores functions in a map keyed by entry address and refuses to create a second function at an existing entry. The runtime query projection also stores one FunctionSnapshot per entry address. Decompiler services call function_at(address), which returns one snapshot. SQLite's functions table is keyed by entity_id, not by entry address, so its schema can physically contain two rows with the same entry address if their IDs differ. That does not make them two supported candidates: the active in-memory projection replaces one at that address, and the decompiler reads that projection.

For types, SQLite stores one row per type ID and puts the full type snapshot in a payload column. Structure fields are inside that snapshot, not normalized into an independent field table. A DataTypeDescriptor contains a vector of fields, but it represents one current layout. The structure validator rejects overlapping regular fields, so competing interpretations of one offset cannot be stored as two ordinary members in that canonical structure. A union can intentionally contain overlapping alternatives at offset zero; that is union semantics, not a set of unresolved structure hypotheses.

The best starting point is to keep the append-only log and replay architecture, while changing what the log means: persist proposals, evidence, endorsements/refutations, and explicit selection decisions as durable events. Reduce those events into a branch-aware candidate graph, then produce separate projections for browsing all candidates and for selecting one coherent program view. Existing IProjectQuery calls can initially keep returning the selected candidate so the decompiler and C source generator continue to consume one usable model. Candidate multiplicity must be introduced in the analyzer context as well as the runtime projection and SQLite indexes.

## Current Backend Architecture

### State flow

Today the main project path is:

1. ProjectSession opens a project directory and its events.log append-only history.
2. It opens projection.sqlite, creates a SoftwareModelProjection, and asks ProjectionCoordinator to replay the event history.
3. Services and user commands produce EventDraft values such as FunctionStateChanged and TypeStateChanged.
4. ProjectionCoordinator checks the expected project revision, appends the drafts to events.log, applies the committed events to the in-memory projection, persists event identities and materialized rows to SQLite, flushes SQLite, then publishes committed events on the event bus.
5. Consumers query the current in-memory IProjectQuery. The decompiler resolves functions through function_at(address) and reads projected type descriptors. RPC code builds generated C artifacts from the resulting single model.

Project opening and replay are visible in [ProjectSession::open](runtime/project/project_session.cppm#L86); the commit sequence is in [ProjectionCoordinator::commit](runtime/projections/projection_coordinator.cppm#L25). The append-only file implementation is [AppendOnlyLog](runtime/event_store/append_only_log.cppm#L14). SQLite is opened as a replaceable projection store in [SqliteProjectionStore::open](runtime/storage/sqlite_projection_store.cppm#L19).

### What the event log means today

The event envelope stores a project ID, aggregate kind and ID, event type and schema version, event ID, global sequence, creation time, correlation and optional causation IDs, source service, idempotency key, payload length, and checksum. It does not contain a branch ID, worktree ID, human or agent identity, general confidence, or evidence links. See [EventEnvelope and EventDraft](core/events/event.cppm#L22).

Function and type events carry complete state snapshots. FunctionStateChanged serializes a function's identity, entry, name, body bounds, analysis status, no-return flag, CFG, and optional complete signature. TypeStateChanged serializes the complete type descriptor, including every field. See [function event encoding](core/events/function_events.cppm#L63) and [type event encoding](core/events/type_events.cppm#L44).

This is event-sourced persistence in the sense that history is append-only and a projection can be rebuilt from it. It is not yet hypothesis persistence: the state reducer treats a later snapshot as the current value. The existence of older snapshots in events.log does not cause the current query API to return them as active alternatives.

### SQLite: functions

The functions table has entity_id as its primary key and stores space, entry_address, end_address, name, status, and source_service. It has no uniqueness constraint on space plus entry_address. The write path uses an upsert keyed by entity_id. Therefore SQLite itself could contain multiple rows at the same address if they had different entity IDs. See the [function table schema and upsert](runtime/storage/sqlite_projection_store.cppm#L38).

That physical possibility is not supported by the live model:

- The analyzer context uses std::map<Address, Function> and create_function returns false when the entry already exists. It also repairs or carves overlapping bodies while constructing the active analysis view. See [AnalyzerContext storage](services/analyzers/shared/src/analyzer_context.cppm#L441) and [function creation](services/analyzers/shared/src/analyzer_context.cppm#L648).
- SoftwareModelProjection uses std::map<Address, FunctionSnapshot>; applying FunctionStateChanged assigns to functions_[entry], replacing the previous snapshot for that address. See [projection query methods](runtime/projections/software_model_projection.cppm#L181), [function event reducer](runtime/projections/software_model_projection.cppm#L596), and [projection indexes](runtime/projections/software_model_projection.cppm#L789).
- IProjectQuery::function_at returns an optional single FunctionSnapshot. function_containing also returns at most one. See [IProjectQuery](core/contracts/project_query.cppm#L18).
- DecompilerService uses function_at for the root function and call targets. A downstream change must provide a selected function consistently at both points. See [decompiler function resolution](services/decompiler/decompiler_service.cppm#L128).

So the precise answer is: SQLite does not enforce one function per address, but the analyzer and canonical runtime projection do. The backend behaves as though there is one current function per entry.

### SQLite: types and structure fields

The data_types table has entity_id as its primary key, with name, kind, size, payload, and revision columns. TypeStateChanged writes one full payload per type ID, upserting by that ID. There is no data_type_fields table in this schema. The payload contains the encoded DataTypeDescriptor snapshot, including its field vector. See [the type table schema](runtime/storage/sqlite_projection_store.cppm#L52) and [the type upsert](runtime/storage/sqlite_projection_store.cppm#L191). The storage README also states that type children remain in snapshot payloads: [runtime/storage/README.md](runtime/storage/README.md).

In memory, types are keyed by type ID and a later TypeStateChanged event replaces the descriptor at that ID. See [type query methods](runtime/projections/software_model_projection.cppm#L266) and [type reducer](runtime/projections/software_model_projection.cppm#L344). The domain descriptor has a vector of DataTypeField values; each field already has a stable ID intended to survive rename and reorder. See [DataTypeField and DataTypeDescriptor](core/domain/data_type.cppm#L29).

The layout rules matter for the proposed model:

- Structure field names must be unique, each field must have positive storage length, and ordinary overlapping fields are rejected.
- Compatible non-overlapping bit fields can share a storage unit under specific offset, length, and type constraints.
- Union fields must begin at offset zero and may overlap as members of one union.

These checks are in [validate_data_type_layout](core/domain/data_type.cppm#L138). A list of competing field meanings should therefore live in the hypothesis layer, not be forced into one currently valid C structure layout.

### Other current multiplicity and evidence patterns

The existing model is not uniformly single-valued. Symbols are indexed by entity ID and can represent distinct symbols at the same address. FunctionIdResult contains multiple scored Function ID candidates and an optional selected match, while AnalysisEvidence has a confidence value, source service, revision, evidence entity IDs, and explanation. See [FunctionIdResult](core/domain/function_id.cppm#L37) and [AnalysisEvidence](core/domain/analysis_fact.cppm#L11).

Those types are useful precedents, but they do not form a project-wide hypothesis store. The Function ID result is documented as a structured result that does not directly rename a project function. The general project event and projection path does not retain all of these candidates as durable, queryable alternatives.

Some current user-facing edits also live outside the canonical event projection. Function renames and prototype assignments are routed through project commands and create function state events. In contrast, BackendService keeps some variable and parameter renames, global renames, and global type overrides in process-local maps that are cleared when the service resets its project view. See [model refresh and overlay application](runtime/rpc/backend_service.cppm#L803), [overlay reset](runtime/rpc/backend_service.cppm#L975), and [overlay mutation examples](runtime/rpc/backend_service.cppm#L5419). A hypothesis-centered architecture should audit all state that affects generated output and decide which claims are durable project knowledge versus presentation-only state.

### Concurrency and branches today

ProjectSession and ProjectionCoordinator serialize commits in one running backend. A commit can compare an expected project revision and fail if another write advanced it. AppendOnlyLog also uses an in-process mutex. The event sequence is linear within the log and the projection selects state by replay order. The current event and project configuration models contain no branch identity or fork parent.

This provides a useful single-writer event history, not Git-style branching. A stale write is currently a generic revision conflict that tells the caller to capture a current snapshot; it does not preserve both values as competing claims. Independent worktrees, branch heads, common ancestors, three-way merge, and semantic merge conflicts are not represented in the backend persistence contracts.

## Recommended Hypothesis Model

### Keep the event log, change the event meaning

The existing append/replay path is a good foundation. New writes should record epistemic actions rather than replacing the canonical state directly:

- Propose a hypothesis with a stable HypothesisId, subject identity, typed claim, origin, and branch.
- Record evidence that supports, refutes, or qualifies a hypothesis. Give each piece of evidence its own stable ID so replay or retry cannot count it twice.
- Record a human or agent assessment as a distinct event. Keep explicit acceptance, rejection, withdrawal, and supersession decisions in history instead of deleting alternatives.
- Record a projection preference or pin when someone deliberately chooses a candidate for output. A user pin is a selection decision; it should not be disguised as a 100% probability.

The event should identify who or what made the claim, which analysis run and tool/model version produced it, which binary artifact and byte/address range it concerns, and which event/evidence caused it. The current source_service field is not an adequate human/agent author identity.

### Separate subject, candidate, evidence, and projection

Use independent stable identities:

- A subject names the question being answered. A function subject should include the binary/build identity, address space, and entry address. A structure subject should identify the type lineage or imported archive identity.
- A hypothesis is one proposed answer for a subject. Its identity is not the address, name, or type path.
- Evidence is a linked observation with provenance, polarity, and a documented confidence interpretation.
- A branch is a named reference to an event-history head. A worktree is a local checkout/session of a branch; several worktrees may use the same branch or one agent may create a private branch.
- A selection is a policy result or an explicit user pin. It includes the selected hypothesis ID, policy/version, event-history watermark, score or reason, and whether unresolved alternatives remain.

For function candidates, several hypothesis IDs may share one function subject at the same entry address. For a structure field, an initial subject can be the structure hypothesis plus a field identity or slot. Offset alone is too weak as a universal identity: fields can have different widths, bit ranges, or overlapping union meanings. Preserve stable field IDs when a branch edits the same known field; use explicit lineage or a conflict group when independently inferred fields need to be associated as alternatives.

### Use two projection layers

The proposed read path should expose both epistemic state and a usable current program:

1. The hypothesis projection reduces history into all known candidates, evidence links, assessments, supersession relationships, and branch visibility. It answers queries such as “show all field candidates at this structure location and why each exists.”
2. A selector evaluates a named policy over a consistent candidate set and creates a selected-program projection. It returns the chosen candidate plus selection metadata for consumers that require a single answer, such as C decompilation and type generation.

Keep the old IProjectQuery methods as a compatibility facade initially: function_at(address) and data_type(id) can read from the selected-program projection. Add separate query methods for all hypotheses and their provenance. This lets candidate browsing work without forcing the decompiler to accept multiple functions at once.

The full flow becomes: durable proposal/evidence/decision events → branch-aware hypothesis graph → one or more versioned selectors → consumer-specific projections. The candidate graph is a durable, queryable derived model; the selector output is also derived and rebuildable. Neither projection replaces the event history as source of truth.

### Store function alternatives end to end

Do not begin at SQLite alone. The analyzer's mutable AnalysisContext is also keyed by entry address and currently refuses a duplicate entry. A first implementation could preserve the existing analyzer behavior while introducing a parallel collection of candidate FunctionSnapshots for selected high-value discovery cases. A later design can make analyzers emit function hypotheses/facts instead of mutating one shared function map.

At the runtime projection boundary, index candidates by subject and hypothesis ID, for example subject → candidate IDs → candidate payloads. A secondary index from entry address to candidate IDs supports listing alternatives. Do not make entry address the hypothesis primary key. The selected-program projection can retain an address-to-one-function index for existing decompiler calls.

At the SQLite materialization boundary, use hypothesis ID as the candidate key and index subject kind/key, branch visibility, and event watermark. A function_subjects or equivalent index may link binary identity plus address to candidates. The current functions table may remain a compact selected view during migration, but it must not become the only copy of candidates.

### Store type and field alternatives without creating invalid C

For the first type implementation, store alternative complete DataTypeDescriptor snapshots under distinct hypothesis IDs for one stable type subject. This is simpler and safer than selecting each field independently: size, alignment, field offsets, and nested type references are coupled, and independently choosing the highest score for each field can create an impossible layout. Once conflict and layout constraints are understood, field-level hypotheses can be added for independent facts such as a rename or comment.

A materialized SQLite design could use a hypotheses table keyed by hypothesis ID with subject, claim kind, payload, branch/event provenance, and lifecycle state; evidence and hypothesis relationships in separate indexed tables; and optional selected-hypothesis rows keyed by branch, policy version, and subject. These rows should be rebuildable from events. The existing data_types table can remain a selected descriptor view. If candidate fields need efficient lookup, index them under the owning hypothesis ID, not only under the canonical type ID, so two versions cannot overwrite one another.

### Make branch merges produce hypotheses, not destructive conflicts

Model branches as references into a causal event graph:

- BranchCreated records a parent branch and fork head.
- Each branch appends new immutable events after that common base.
- Merge records both parent heads and imports or references both event histories.
- Branch/worktree references may move, but events and evidence never disappear.

For two different names proposed for the same stable field ID, the merge keeps both rename claims. If neither researcher resolves the disagreement, the candidate projection reports the conflict and the selected-program policy still chooses one candidate for C output. A later resolution appends a pin or assessment event that prefers one claim; it does not erase the other.

Do not compare wall-clock timestamps across independent branches as if they were a reliable causal sequence. Clock skew and equal timestamps make “latest event wins” unstable. A latest-wins policy can still be offered, but define “latest” using branch ancestry and merge order, then add a stable tie-breaker. Prefer transparent precedence such as explicit user pin, explicit accepted assessment, calibrated evidence score, a domain-specific rule, and a documented deterministic tie-break. Keep the result and reason visible to callers.

The event-store contract will need a branch-aware head/read/compare-and-swap model. A single global sequence and an in-process mutex cannot by themselves safely coordinate writes from multiple processes or represent branch ancestry.

## Integration Plan

### Phase 1: Establish the core vocabulary

Add project-wide IDs and domain values for subjects, hypotheses, evidence, assessments, branch references, selection policies, and selection results. Define which subject kinds are in scope first. Keep function, type, symbol, variable, and memory facts typed; avoid an unvalidated string-only “claim” API. Specify whether a confidence is an ordinal score, ranking score, or calibrated probability.

### Phase 2: Add append-only hypothesis events

Add versioned events and codecs for proposal, evidence, assessment, and selection changes. Preserve the current event-log framing and replay model. Add branch metadata before claiming worktree or merge support. Ensure idempotency keys identify the action or evidence item, not merely the latest selected snapshot.

For existing projects, treat the latest canonical function/type snapshots as a migration baseline candidate. Do not blindly reinterpret every historical state-change snapshot as a simultaneously active hypothesis: those older events were usually edits or revisions, not explicit competing alternatives. Preserve the old event IDs as provenance where useful, and do not manufacture confidence or authorship fields that are absent.

### Phase 3: Build the hypothesis projection and candidate queries

Replay the new events into candidate and evidence indexes. Provide queries for candidates by subject, evidence by candidate, and history at a branch head. Add projection checkpoint/version metadata so indexes can be rebuilt and compared against a known event watermark.

### Phase 4: Add one deterministic selected-program projection

Implement one default selector policy and a selected view that reports candidate ID, score/reason, policy version, and unresolved status. Adapt current query methods to this view. Make policy and selection inputs part of decompiler/source-artifact cache keys so a candidate switch invalidates the right generated output.

The resolver must check cross-subject compatibility, not just pick the top score independently everywhere. Two selected functions may claim overlapping ownership of code; a type field choice may exceed the type size; a signature may disagree with call-site or ABI constraints. The initial full-structure hypothesis approach reduces some composition risk, but function-body and call-graph constraints still need a consistent-set policy.

### Phase 5: Introduce branch/worktree lifecycle and semantic merge

Add branch creation, branch-head updates, ancestry queries, merge commits, and semantic conflict listings. Make stale writes branch-local compare-and-swap failures. A merge should expose the two or more hypotheses for each conflict subject even when the default selector has already chosen an output value. Test same-field rename conflicts, same-offset type/layout conflicts, same-entry function conflicts, and independent edits that should merge cleanly.

### Phase 6: Move producers and consumers to the new core

Change user edits and analyzer results to add or assess hypotheses instead of directly replacing canonical snapshots. Audit process-local overlays in BackendService and decide which should become durable hypotheses, which are temporary display state, and which belong in a separate user-preference layer. Change function discovery/creation in AnalysisContext so it can retain competing candidates before selection. Continue using selected projections in the decompiler, RPC source generation, type header generation, and navigation until those consumers explicitly support candidate-aware behavior.

## Main Risks and Design Questions

- **“Probability” may be misread as a calibrated truth probability.** Do not add or sum confidence values without a model. Independent evidence can be correlated, and repeated copies of one observation must not increase confidence. Use “score” unless values are calibrated and explain calibration data.
- **Not every hypothesis is mutually exclusive.** Two observations at different field offsets may both be true. Use conflict groups or contradiction relations only for incompatible claims. Do not normalize every candidate group to sum to one.
- **Independent winners can make an invalid program.** Selection must account for layout, function-body overlap, address-space identity, ABI, and dependency constraints. Preserve complete structure candidates at first.
- **Time order is not truth or cross-branch causality.** Use event ancestry and deterministic policy. Retain a forced human choice separately from evidence score.
- **Stable identity is foundational.** Names, offsets, and type paths can change. Use immutable hypothesis and field IDs plus explicit lineage for split, merge, rebase, and duplicate detections.
- **Derived hypotheses can become stale.** Store analyzer name/version, parameters, binary identity, input revisions, and source evidence. When a parent claim changes, mark dependent candidates stale or recompute them.
- **Candidate growth can be large.** Keep event history compact and durable, but design subject/evidence indexes, retention policy for derived caches, and bounded candidate queries before storing a full descriptor copy for every tiny score change.
- **Generated artifacts must explain which view produced them.** Tie a C file or source artifact to the branch head, selected hypothesis IDs, selector policy/version, and projection watermark. Otherwise identical file paths can silently change meaning as the winner changes.
- **Existing revisions are project-global.** A branch-aware design needs branch heads or causal tokens; a single integer revision does not express two divergent descendants.
- **All state that affects consumers must be accounted for.** Persistent type/function events coexist with process-local source overlays. A hypothesis core that records only current projection writes would leave some user choices outside provenance and merge behavior.

## Suggested MVP Acceptance Criteria

A focused first implementation should demonstrate these behaviors before broadening the model:

1. Two function candidates at one binary/address subject survive event replay and can both be queried.
2. Two alternative whole-structure descriptors at the same type subject survive replay, even when they would overlap if combined into one structure.
3. The selected-program query returns exactly one deterministic candidate and identifies the candidate and policy that selected it.
4. A decompiler request uses that same selected function view for the requested function and its callees.
5. A branch merge retains conflicting hypotheses; unresolved conflict is visible in candidate queries and does not delete either candidate.
6. An explicit user choice changes the selected view while leaving both historical candidates available.
7. Replaying the event log reconstructs the same candidate graph, branch visibility, and selected view.
8. Retried duplicate proposal/evidence events do not inflate scores or create duplicate candidates.
9. Existing project snapshots migrate as one baseline candidate each without fabricating missing evidence or confidence.
10. Tests cover same-entry functions, structure-field overlaps, branch-order ties, stale branch heads, and selector cache invalidation.

## Source Map

- [Project lifecycle and event commit](runtime/project/project_session.cppm#L86)
- [Event store contract](core/contracts/event_store.cppm)
- [Event envelope schema](core/events/event.cppm#L22)
- [Append-only log and recovery](runtime/event_store/append_only_log.cppm#L14)
- [Commit and replayable projection coordination](runtime/projections/projection_coordinator.cppm#L14)
- [SQLite schema and materialized rows](runtime/storage/sqlite_projection_store.cppm#L19)
- [Current function/type query model](core/contracts/project_query.cppm#L18)
- [Function/type projection indexes and reducers](runtime/projections/software_model_projection.cppm#L181)
- [Analyzer function storage and creation](services/analyzers/shared/src/analyzer_context.cppm#L441)
- [Type descriptor and layout constraints](core/domain/data_type.cppm#L29)
- [Function/type event encoders](core/events/function_events.cppm#L63) and [type_events.cppm](core/events/type_events.cppm#L44)
- [Decompiler function and type lookups](services/decompiler/decompiler_service.cppm#L128)
- [Local evidence/confidence precedents](core/domain/analysis_fact.cppm#L11) and [Function ID candidate result](core/domain/function_id.cppm#L37)
- [RPC output overlays and generated type files](runtime/rpc/backend_service.cppm#L803)
