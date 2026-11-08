# Plan: Source Impact Index and Regeneration Fan-Out

## Status and recommendation

This document records the design and acceptance criteria for the Source Impact Index. The implementation is now present in this worktree: it adds the indexed file relation, file-only regeneration tasks, the `source_impact_fanout` coordinator, legacy queue-row dispatch, typed file-move/include fan-out, and indexed pending-file recovery. The sections below remain the design record; the execution report in [`../tasks/2026-11-07_21-29-24_source-impact-index-implementation.md`](../tasks/2026-11-07_21-29-24_source-impact-index-implementation.md) records the implementation and validation results.

Name the generalized capability the **Source Impact Index**. Keep two kinds of reverse lookup because they trigger different work:

1. **Dependent functions** come from native decompilation dependencies and need a `decompile_function` task. That task can reuse or recreate the native artifact, then publishes the function's current source files.
2. **Dependent source files** come from dependencies of a materialized physical `.h` or `.cpp` file and need a file regeneration task. They do not, by themselves, require native decompilation.

Use the existing project-local `runtime.sqlite` owner for both indexes at first. Keep the existing per-function artifact/dependency records intact, add a file-level reverse index beside them, and let one durable **`source_impact_fanout`** task coordinate both streams. This shares storage, stable entity keys, paging, queue recovery, and mutation admission without forcing a broad package/table rename in the same change.

The task that performs the second operation should be **`regenerate_source_file`**. It should regenerate one stable source-file identity from its current bounded inputs. `decompile_function` keeps its existing meaning and remains responsible for native work and that function's materialization.

## What the code does today

### 1. Function dependencies and mutation fan-out

- [`runtime/decompilation_index/dependency_index.cppm`](../runtime/decompilation_index/dependency_index.cppm) persists function artifacts, function-to-entity dependency rows, extraction coverage, and reverse/forward indexes in `runtime.sqlite`. `query_dependents` returns distinct function identities from `function_dependencies` in bounded keyset pages of at most 500.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) prepares mutation work before appending events. It creates a gated durable queue batch, enqueues direct function refreshes and one `dependency_fanout` row per changed dependency key, then releases the gate only after the mutation is visible. The coordinator reads one reverse-index page, enqueues globally coalesced `decompile_function` rows, waits for that page to finish, and continues from its cursor.
- A decompilation task stores its artifact and function dependency rows before source publication. If source output is requested, the queue task remains running until the source publisher succeeds. A current cached native artifact can be reused when only source output needs repair.
- The fan-out page invalidates source state for its dependent function IDs, marks their dependency coverage pending, and queues only those functions. It has no source-file cursor or file-regeneration operation today.

### 2. Generated-file membership and file composition

- [`core/domain/generated_source.cppm`](../core/domain/generated_source.cppm) represents one physical file and any number of type, global, and function members. `current_generated_source_members` in [`runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm) and [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm) indexes which file owns each entity role.
- Membership answers **where an entity is declared or defined**. It does not answer **which files refer to an entity**. A grouped header can contain declarations for several entities, and a change to one member must ultimately publish a coherent file containing all members.
- Type-file rebinding in [`runtime/rpc/service/types.cppm`](../runtime/rpc/service/types.cppm) already captures previous binding IDs/paths, updates the type and generated-file ownership, republishes surviving old headers, and removes an emptied old header. Preserve that owner-file behavior and route its writes through the shared dependency-snapshot publisher; the missing capability is indexed fan-out to semantic and include consumers, not a second owner lookup.
- [`services/source_materialization/src/materialization_service.cppm`](../services/source_materialization/src/materialization_service.cppm) composes a selected physical file from bounded typed inputs and returns its bytes, digest, include identities, and optional source map. [`core/domain/source_materialized_file.cppm`](../core/domain/source_materialized_file.cppm) already gives the output a file identity and generation.
- `SourceMaterializedFile::included_file_ids` is currently derived by scanning that file's rendered direct `#include` lines and mapping known generated paths to file IDs. This is a per-output snapshot, not a persistent reverse lookup: current code can say which generated files this output includes, but cannot query every generated file that includes a changed file.
- Source maps are navigation data: their ranges are built for generated bytes and may be omitted on write-only paths. They are not a durable, complete reverse dependency index. Do not make fan-out depend on a later `source/map` request or persist every token range just to discover file dependencies.

### 3. Current behavior on a type or global change

Mutation handlers produce stable dependency keys, publish selected declaration/header output where required, and ask the project session to fan out dependent functions. In the type-rename path, the selected bound type header is published synchronously by the source mutation path ([`source/mutations.cppm`](../runtime/rpc/service/source/mutations.cppm), [`backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm)); the durable fan-out then finds function users through `FunctionDependency` rows. A later broad `source/tree` request has its own reconciliation behavior. Today the reverse index cannot directly return another type header, a global header, or a mixed `.h`/`.cpp` file that uses the entity but is not represented by one dependent function task. Tree reconciliation is not an indexed replacement for targeted mutation impact.

For an explicit type-file path reassignment, [`backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm) currently uses the function reverse dependency index, resolves those functions' declaration-header owners, and republishes the affected headers before retiring the old type header. This is a synchronous, bounded workaround (10,000 function candidates and 256 dependent header files), not a general include reverse index. It reaches function headers that use the type; it cannot enumerate type/global/mixed-file or include-only consumers as arbitrary physical files. The materializer's `included_file_ids` snapshot likewise has no persisted reverse query today. The new index should replace this kind of function-owner special case over time, while retaining any current RPC contract until the queued file workflow is wired.

The new file lookup should complement the current function lookup. It should not replace function dependency coverage or make a type/global edit synchronously traverse the project.

## Proposed model

### 1. One shared entity key, two reverse indexes

Reuse the stable identity model already present in `DependencyKey` (`entity_kind`, `entity_id`, optional `facet`) for both queries. Keep function dependencies as the source of truth for re-decompilation. Add a distinct physical-file dependency relation with one row per unique `(file, dependency key)`; do not store source text, line/column ranges, or one row per token occurrence.

A proposed sidecar shape is:

```text
source_file_dependencies(
  project_id, source_identity_kind, source_file_id,
  dependency_kind, dependency_target_kind, dependency_id, facet,
  source_generation, project_revision
)

source_file_dependency_state(
  project_id, source_identity_kind, source_file_id,
  source_generation, project_revision, content_digest,
  status, coverage, updated_at_ms
)

source_file_index_summary(
  project_id, pending_file_count, partial_file_count, unknown_file_count
)
```

`dependency_kind` distinguishes a semantic entity use from a direct include of another generated file. The summary is updated transactionally with per-file state so an empty reverse page can be checked without scanning every file.

Use a typed source identity so current file owners cannot collide if their string IDs happen to match. Cover all owners already in the source layer: `GeneratedSourceFile::id` for grouped layouts, `SourceTreeGlobalFile::file_id` for global shards, `DataTypeFileBinding` identity for bound type headers, and the stable function-layout identity for function files. Resolve the current relative path from its authoritative owner when a file task runs; do not make a mutable path the stable task identity. Ensure implicit/default function paths are assigned a stable file identity through the existing function-layout preparation path before they are indexed.

Create only the indexes needed by the two operations:

- Reverse lookup: `(project_id, dependency_kind, dependency_target_kind, dependency_id, facet, source_identity_kind, source_file_id)`. For `entity`, `dependency_target_kind` is the entity kind; for `included_file`, it is the target's tagged source identity kind. `dependency_kind` is the leading discriminator (`entity` or `included_file`), so a lookup for type `T` does not scan include-edge rows.
- Forward replacement/removal: `(project_id, source_identity_kind, source_file_id, dependency_kind, dependency_target_kind, dependency_id, facet)`.
- Pending-publication recovery: `(project_id, status, source_identity_kind, source_file_id)` on the per-file state table.

The file state row is required even when the dependency set is empty. Its coverage distinguishes a proven empty result from a file that has not been indexed, has partial inputs, or is being regenerated. Only materialized outputs enter this index; a file layout whose source has not yet been written will be generated from the then-current model and does not need a stale-use edge.

For example, if type `T` is used in `x.h`, `y.h`, and function `Z`'s generated file, the file table holds one `entity/data_type/T` edge for each distinct physical file. `Z` also remains in the existing function-to-entity table. If `T` occurs twice in `x.h`, the file table still has one edge for `x.h`; it answers which files to regenerate, not where every token occurs.

### 2. Record semantic dependencies with each materialized file

Have the file-materialization path produce a bounded, deduplicated list of semantic dependency keys alongside the exact bytes and digest. Keep this as typed domain data; do not add RPC JSON to the renderer. The runtime adapter can translate the neutral source dependency keys to the existing runtime `DependencyKey` representation.

Collect dependencies from structured inputs used to render the file, rather than scanning all project entities or enabling source maps on every write:

- Type headers: owned types and the complete bounded referenced-type closure used by the renderer, including field and signature types reached through pointer, array, and typedef wrappers.
- Global headers: selected global identities and their declared types.
- Function headers and implementations: the function/signature keys and the dependencies already extracted for each function. For a grouped physical file, union the keys of all members rendered into that file. A conservative union into both declaration and implementation files is acceptable for the first version; it may cause an extra refresh but avoids relation-specific routing logic initially.
- Mixed files: union dependencies for every selected type, global, and function member. Replacing the file's edge set must be a whole-file operation so removing or moving one member cannot leave old edges behind. Apply the same snapshot rule to the current global-shard publisher (`SourceTreeGlobalFile`), which is not represented by the generic mixed-file layout: extend that value or its preparation callback to carry semantic dependencies and include identities before its publisher writes the file. Every source-writing path that bypasses `SourceMaterializationService` must still supply this same metadata contract.
- All file kinds: extend `SourceMaterializedFile`'s current string-only `included_file_ids` output to preserve the tagged `SourceFileIdentity` for every direct generated-file include (for example, `included_source_files`). Prefer carrying identities from the same structured include plan that emits the include lines. If resolving the rendered lines, resolve normalized paths through the current path-to-owner metadata; never flatten a typed target identity to a bare string ID. Store one edge per including physical file and target typed file identity, regardless of repeated include directives. If a known generated include path has missing or ambiguous ownership, report partial coverage instead of silently dropping it or choosing an arbitrary owner. Do not persist a transitive include closure or treat external/system includes as project-file edges.

Use include edges only when the included file's identity or include path changes, or it is added/removed. A content-only change at a stable identity and path does not require regenerating its includers: they already include that same file and will see its new contents. A type move between two files whose identities and paths both remain valid is handled by the type's semantic entity fan-out; do not fan out every file that happens to include the old owner. If the old owner is removed/renamed, query its direct includers so include-only consumers can update even when they do not reference the moved entity. If an identity is replaced while its rendered path remains the same, refresh its direct includers' dependency snapshots too; the rendered bytes may be a digest no-op, but their stored edge must point to the current typed identity. Re-rendering an includer replaces its entire direct include set with the exact new `included_file_ids` snapshot.

Propagate `complete`, `partial`, or `unknown` dependency coverage. If any required member has incomplete dependency facts, the file must not be reported as fully indexed just because a renderer returned an empty vector. Prefer semantic keys from structured descriptors and function dependency snapshots. Source maps can remain an optional validation aid, not the persisted index format.

Treat output bytes and dependency rows as one fenced generation. Before writing, persist that file's state as `pending` and increment the project pending count. Capture the current layout and inputs after acquiring the per-file publication fence, render, atomically replace the file when its digest changed, then replace its dependency rows and mark the generation `complete` or `partial` in one SQLite transaction that decrements the pending count. A matching byte digest may skip the physical write, but it must never skip comparing/committing the dependency snapshot: an identity rebind can change a typed include edge while leaving the rendered `#include` spelling unchanged. If a process stops after the file write but before the index commit, a bounded recovery query over pending file identities requeues that one-file task. A mutation coordinator must not finalize an empty file page while pending generations exist. Delete a file's rows/state when its layout is removed, and replace all rows when membership or content changes.

### 3. Bounded lookup contract

Add a facade operation such as:

```text
query_dependent_source_files(key, after_source_identity, limit <= 500)
  -> file identities, next cursor, file-index coverage/version
```

For an entity query, filter `dependency_kind='entity'` plus the stable entity kind/ID and optional facet. For a moved-header query, use `dependency_kind='included_file'` plus its typed file identity. Both queries use the reverse composite index, return only stable file identities, order by that identity, and fetch at most `limit + 1`. Resolve paths for one bounded page with a set-oriented lookup, not one query per file. Check `EXPLAIN QUERY PLAN` for the exact query and keep the response independent of unrelated project entities.

Keep the current `query_dependents` API for function IDs. Give the combined abstraction the name **Source Impact Index**, while retaining the current `runtime/decompilation_index` package and artifact tables for the first implementation. The package still owns real decompilation artifacts; moving/renaming every module, SQLite table, and facade method would add migration risk without helping the new behavior.

## Mutation and task flow

### 1. Mutation admission stays small and gated

Keep mutation RPC work proportional to changed keys. The pre-append hook should continue to create a queue gate and enqueue one `source_impact_fanout` coordinator per changed key. It should not query all dependent functions/files, render sources, or enumerate generated files synchronously. The event append/projection visibility then releases the gate as it does now.

Treat an entity's owning file and files that depend on the entity as separate relations. The existing ownership projections (`DataTypeFileBinding` and generated-file membership) answer where the entity is declared or defined; `source_file_dependencies` answers which other files use it. Do not try to infer ownership from the dependency index or add a duplicate owner index.

For an ownership move, capture the old typed source-file identity and path, plus the target identity, before changing membership. Include this bounded move record in the same gated mutation work: after the mutation is visible, ensure both old and new owner files are regenerated from their current complete membership, and run the normal entity-key fan-out for the moved entity so its dependent files and functions are still found by stable entity ID. Reuse an existing direct publication path when it already refreshes an owner; admit a `regenerate_source_file` task for any owner the mutation path does not otherwise publish. If the old file still has members, regenerate it with those remaining members; if it became empty or was removed, clear its file state/dependency rows and remove its obsolete output. Regenerate the target as a whole file so its pre-existing members remain intact. If old and new typed identities are the same, publish only the latest generation once; an overlapping fan-out request can safely coalesce or become a digest no-op.

The old identity cannot reliably be rediscovered after the ownership update, so the mutation must preserve it in the gated work/outbox payload. If the move removes/replaces a file identity or changes its include path, seed `source_impact_fanout` with the old typed file identity to query direct `included_file` edges and regenerate those includers. If a replacement identity takes over the same rendered path, still refresh old-identity includers so their dependency snapshots point at the replacement; their bytes may remain unchanged. When both owner identities and include paths remain valid, semantic entity fan-out is sufficient; do not regenerate every includer just because membership changed. Deduplicate all direct-file and dependent-file requests by typed identity plus current revision/layout fingerprint. Keep admission bounded by the changed entity/file identities; never enumerate downstream users on the RPC path.

Audit all mutation-key producers, not just type rename: global rename/type changes, function names and signatures, fields, enum values, function parameters/return types, comments/other source-only facets, file membership moves/removals, and data-object/global address changes. Retain direct refresh of a directly changed function even when no reverse dependency edge exists. Do not enqueue a project-wide source-tree rebuild for a local edit.

### 2. Extend the coordinator, not the decompiler task

Rename new coordinator admissions to `source_impact_fanout` and change its display title to a clear label such as `Refresh source dependents: <entity>`. The coordinator owns two independent keyset cursors and bounded child pages:

1. Read up to 500 dependent functions from the existing reverse function index. Admit the same globally deduplicated `decompile_function` requests and wait for their page to reach a terminal result, preserving current priority, force-decompile, retry, source-publication, and generation-fencing behavior.
2. Read up to 500 dependent source-file identities from the new reverse file index. Admit `regenerate_source_file` tasks in the same durable queue/lane, with stable file-identity deduplication keys. Wait for or durably account for this child page before advancing, so progress, failure, cancellation, and restart remain visible.
3. Persist cursors, page contents/enqueued flags, and progress before yielding the coordinator. Retrying a page must be idempotent because child task identities are stable. Keep queueing and waiting bounded to the current page.

Run function pages before file-only pages for a dependency key. This lets function tasks publish fresh native artifacts first; a grouped-file task can then compose from current artifacts. If the file index also returns the same file that a function task published, a duplicate regeneration is acceptable in this version. Use the same per-file lock/generation fence and digest check so duplicate work is safe and may become a no-op. Do not add cross-page deduplication state yet.

Support a second, typed file-identity seed for include-contract changes. It pages only the reverse `included_file` edges and enqueues `regenerate_source_file` for those includers; it has no function cursor. Direct old/new owner-file tasks from an entity move are admitted in the same mutation gate. This keeps the common dependent-function flow unchanged while covering moved or removed files without a project-wide include scan.

The file task's stable logical identity is the typed file identity, while its run input includes the requested project revision and a fingerprint of the file layout/source overlay. The queue creates a new run for changed input under the same identity; an identity-only deduplication key must not let a completed older file task satisfy a later edit. Resolve the latest file layout, acquire the per-file publication fence, then capture only that file's members and required descriptors/artifacts. Before publishing, verify that the captured generation is still current; retry or supersede stale work so an older render cannot overwrite a newer file or dependency snapshot. If the file was removed, finish with a clear obsolete-file result. It must not call `source/tree` or load all source files. Add one source-layer publisher callback to the project-session composition root, analogous to the existing function-source publisher, and keep project/RPC types out of the generic task queue.

### 3. Coverage and concurrency

The user confirmed there are no legacy projects to migrate. Do not add a project-wide source-file backfill or reindex worker. Create the file-index schema for new projects and update it incrementally in every path that publishes a generated file. The current function dependency backfill remains responsible for functions whose native dependency artifacts have not yet been produced; it is not a source-file scan. Project open performs schema setup and essential metadata only.

An empty dependent-file page is conclusive only when the index summary reports no pending generations and no partial/unknown files. If a file generation is pending, keep the coordinator durable until its publisher/recovery task settles. A permanently `partial` or `unknown` file is different: process all known edges, finish the coordinator with an explicit partial-coverage result and diagnostic, and never retry forever or claim full impact coverage. Generated constructs supported by the typed renderer and dependency extractor should reach `complete`; add a precise diagnostic for unsupported/incomplete classes. If the project revision/layout changes during a cursor walk, restart the affected file cursor against the newly visible snapshot, as the current function fan-out restarts its cursor on a revision mismatch.

Serialize writes by physical file and fence them with file generation/content digest. The function publisher and `regenerate_source_file` must use the same publication path so two tasks cannot interleave bytes and index rows for a grouped `.h`/`.cpp` file. Invalidate only affected file IDs if a process-local source cache exists; never flush all generated-source caches for one entity edit.

When a membership move changes two files, replace each file's dependency snapshot only after publishing that file's current composition. The moved entity's semantic edges in consumer files remain keyed by the stable entity ID and are replaced as those consumers regenerate; moving its declaration alone must not erase or rewrite those consumer edges. If a former owner is deleted, remove that owner's file snapshot, but retain the captured old file identity long enough to fan out include-path changes to its includers.

## Schema rollout and durable queue compatibility

`runtime.sqlite` and its task rows survive backend restarts, so a coordinator rename is a data-format change, not just a string cleanup.

- Add the new `source_impact_fanout` task kind for newly admitted work.
- Continue dispatching the old `dependency_fanout` kind through the same upgraded coordinator/parser until old rows are terminal, or provide an explicit transactional migration. Keeping a small legacy dispatch alias is the simpler first step.
- Version the coordinator payload when adding the file cursor/page. Continue parsing currently supported `dependency-fanout-v1`, `v2`, and `v3` payloads, supplying empty file progress for old rows. Old cursors must not be interpreted as file cursors.
- Bump the additive SQLite schema version for the new tables. No old-project data migration or historical file-edge backfill is needed.
- Keep the old task-kind/payload alias because queue rows can outlive a backend restart or code rollout even when the project itself is new. This is queue recovery, not old-project compatibility.
- On file removal or identity/path reassignment, remove or replace only that file's forward/reverse dependency rows. Keep an indexed recovery path for interrupted file tasks.

## Implementation sequence

1. **Lock down contracts and current semantics.** Add `SourceFileDependency`/coverage values and a stable typed file identity to core contracts. Document which entity kinds/facets count as a source use and how a mixed file's dependencies are the union of its members. Define a bounded ownership-move record carrying old/new typed file identities and paths, captured before the mutation updates ownership. Keep navigation ranges separate and reuse existing ownership projections rather than adding a second owner index.
2. **Add the SQLite file index.** Add the forward/reverse tables, indexes, per-file state, bounded page API, atomic per-file replacement/removal, and additive schema migration in the current index owner. Add query-plan and paging tests before wiring mutations.
3. **Emit dependency snapshots.** Extend materialization output with bounded semantic dependency keys. Add function dependency keys from persisted artifacts when composing grouped function files. Populate/reconcile file edges after every successful file publication path: queued function publication, source-only file regeneration, selected type header publication, globals/mixed header publication, and layout/membership changes. For a move, publish the old and target owners from current membership; replace both snapshots after their bytes publish, or delete the old snapshot if the old file is removed. Use one shared writer helper to avoid a path that updates bytes but forgets the index.
4. **Add one-file durable regeneration.** Add `regenerate_source_file` in the existing task lane, a bounded file publisher callback in `ProjectSession`/`ProjectFacade`, and the source RPC implementation that renders one file from its current members. Add stable deduplication, retry, file-removal, stale-layout, and per-file generation handling.
5. **Upgrade the coordinator.** Implement `source_impact_fanout` with independent function/file cursors and bounded pages for entity seeds, plus a typed changed-file seed that pages include dependents only. Preserve current function task semantics; run those before entity-dependent file pages. Keep legacy `dependency_fanout` dispatch and payload parsing. Update task names, telemetry spans/attributes, queue documentation, and source-index README descriptions.
6. **Recover only interrupted file publications.** Use the indexed pending-generation rows to requeue the specific file tasks left incomplete by a crash. No inventory scan or historical reindex is required for new projects.
7. **Audit mutations and source publication.** Verify each source-affecting mutation supplies stable keys and each direct source publisher uses the shared file-index update helper. For type-file reassignment/deletion, verify the pre-mutation owner snapshot survives in the gated work, both owner files are refreshed, changed include identities are fanned out, and the current `DataTypeFileBinding` plus generated-file membership projections point to the target after commit. Cover generated layout files and the current binding path. Keep direct one-file publication behavior where it is part of the current RPC contract; the queued fan-out handles the remaining dependents.
8. **Validate end-to-end, then update docs.** Run the focused runtime/index, project queue, source-materialization, and source mutation integration suites; compile a representative generated target with its declared configuration; verify navigation against the actual generated files. Update `runtime/decompilation_index/README.md`, `runtime/project/README.md`, `runtime/task_queue/README.md`, source materialization docs, and RPC/task documentation. If implementation creates a new C++ module directory, add that directory's README as required by the repository rules.

## Tests and acceptance scenarios for implementation

- **Mixed-file dependency update:** put multiple types, globals, and functions in one `.h`/`.cpp`; rename a type used by a type header, a global declaration, and a function. Verify all dependent file tasks are admitted, the dependent function is decompiled, the shared file is coherent after whole-file composition, and unrelated files remain unchanged.
- **User's `x.h`/`y.h`/`z.h` example:** after renaming a type used in `x.h` and `y.h` plus function `Z` in `z.h`, verify `x.h` and `y.h` regenerate and `Z` receives a `decompile_function` task whose source publication updates `z.h`. If the file index also schedules `z.h`, verify the duplicate is serialized/idempotent and does not corrupt or multiply file membership.
- **Global/type-only change:** verify a global or type consumer with no dependent function is still regenerated without running native decompilation.
- **Minimal include fan-out:** changing a file's contents while its typed identity/path stays stable does not enqueue include-only dependents. Changing/removing its include path selects only direct includers from the reverse index, not all files in the transitive include closure. A type move with stable old/new file identities uses the type entity edges for semantic users. Replacing an include target identity at the same rendered path refreshes direct includer dependency snapshots even if the byte digest is unchanged.
- **Coverage:** empty index, pending publication, and permanently partial dependency extraction must be distinguishable. A pending generation resumes after restart; a partial result reports a diagnostic and does not leave a coordinator retrying forever.
- **Lifecycle:** replace a file's dependency set after membership changes; move a header and regenerate its include dependents; remove a file; retry after failed write/index update; restart with an old `dependency_fanout` task payload; supersede a task after a newer layout generation; enqueue a second task after a prior task completed and verify the newer revision creates a new run.
- **Entity ownership move:** move one type from a grouped header to another header. Verify the old header is rebuilt from its remaining members, the target header is rebuilt with all of its members, the stable type key still finds every semantic consumer file and dependent function, and the ownership projection points only to the new owner. Cover moving the last member (old file removal), same-identity path reassignment, include consumers of a removed/renamed old file, duplicate old/new identity coalescing, and replacement/removal of both files' dependency snapshots without stale edges.
- **Bounded SQL:** verify `EXPLAIN QUERY PLAN` uses the reverse index, keyset pages return at most 500 rows, and no per-file lookup loop appears in the coordinator/RPC path.
- **Generated-source quality:** compile a grouped output target where dependencies permit and check Go to Definition, Find All References, and type navigation resolve to real materialized `.h`/`.cpp` declarations/definitions.
- **Scale and latency:** at the planning baseline (about 200,000 functions, 10 million instructions, 500,000 references), measure cold project open under 10 seconds, peak RAM, added sidecar disk/WAL growth, initial index write cost, and indexed page latency. Mutation RPC admission should remain bounded by changed keys and under the existing 1-second average/3-second hard response limits; fan-out and file regeneration stay asynchronous.

## Cost and risks

- Lookup work becomes `O(log E + page)` for `E` indexed file/entity edges, with at most 500 identities retained per fan-out page. No project-wide index is hydrated into RAM on open.
- Disk grows with unique file/entity/facet relationships, not source bytes or token occurrences. At the 200,000-function baseline, if each function's dependency set is copied conservatively to both its declaration and implementation files, the function-related file-edge count has a first-order upper estimate near twice the existing function-edge count; grouped files and role-aware edges reduce it. Two file-edge indexes add write/disk overhead. Measure actual `runtime.sqlite` and WAL growth before finalizing the schema.
- Source-file extraction can miss dependencies if it relies only on text or incomplete function artifacts. Structured source inputs plus explicit coverage avoid claiming completeness; surface partial impact with a diagnostic instead of looping indefinitely or launching an unbounded fallback rebuild.
- A file task can race a function task or an older generation of itself when both publish the same grouped file. Acquire/recheck the per-file generation fence around input capture and final publication, and make dependency-row replacement correspond to the bytes that won. Duplicate scheduling is acceptable; stale bytes/index rows are not.
- Current `DataTypeFileBinding` identities and `GeneratedSourceFile` identities use different models. Use a tagged stable identity; no old-project data migration is required.
- An ownership move can be missed if the old owner is looked up only after the mutation, or if only dependent-use edges are updated. Capture old/new owner identities before the change, schedule both owner outputs directly, and keep semantic-use fan-out keyed by the stable entity ID. Include dependents are scheduled only when the typed file identity's existence or include path changes.
- Renaming task kinds can strand durable rows unless the old kind and payload versions remain readable through restart. Keep the compatibility alias until old rows are handled.
- Keep include-file edges distinct from semantic entity-use edges in the stored relation, even though both share the same reverse lookup and file task. This covers path moves without conflating a file include with a type/global/function use.

## Plain-language walkthrough

When a type changes, the index will answer two questions: “Which functions use it?” and “Which generated files contain code that uses it?” The system will queue function Z for decompilation, and it will queue each other affected file for regeneration. Each job handles a small page or one file, so the edit request does not walk the whole project. If several things share one file, the writer rebuilds that whole file together. Every new file is added to the index as it is published; pending work is recovered by file identity after a crash, and incomplete dependency facts are reported plainly.

If the type itself moves from `old.h` to `new.h`, the move record also schedules both owner files: `old.h` is composed from its remaining members, and `new.h` is composed with the moved type and its existing members. The type's stable ID still drives the usual search for user files and dependent functions. If the old header disappears or its include path changes, the index also finds files that include that header so they can refresh their include. The owner lookup and the “who uses this?” lookup are separate, so neither loses the move information.
