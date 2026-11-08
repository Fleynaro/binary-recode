# Plan: Unify Decompilation and Source Refresh Coordination

## Goal

Make the durable queue describe three kinds of real work, with one coordinator state machine:

1. `decompile_function`: produce or refresh one native decompilation artifact and its function dependency snapshot.
2. `regenerate_source_file`: rebuild and publish one typed physical `.h` or `.cpp` file from the current project state.
3. `source_refresh`: coordinate either an all-functions run or one logical impact refresh. It first completes required function tasks, then schedules each distinct affected physical source file once.

All three work items are project-global: their queue rows have no parent task. The coordinator waits for shared function/file tasks by their stable identities. “Child” describes orchestration only; it is not a parent link in the queue.

The key behavior change is that decompilation stops writing generated source. It owns native work and the artifact/dependency snapshot only. Materialization has one owner and one task kind: `regenerate_source_file`. Include changes, namespace changes, type/global/function changes, and file moves are inputs to the same `source_refresh` coordinator and the same deduplicated file worklist.

This is a scheduling and ownership plan. The existing Source Impact Index remains the lookup source; this plan does not propose replacing it with a new index design.

## Current behavior found in the code

### The task queue already supports global work

- `make_decompile_function_task_request` creates a stable request keyed by function identity with `parent_task_id = nullopt` in [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm).
- `make_regenerate_source_file_task_request` creates one stable request per typed source-file identity. The publisher resolves the current owner and path when it runs, so the path is not the queue identity.
- The task queue coalesces matching pending/running requests and creates a successor when a newer generation arrives. Coordinators query bounded pages of those shared rows; they do not need parent/child task relations.
- `decompile_all_functions` and `source_impact_fanout` are currently separate task kinds and handlers. `dependency_fanout` is still accepted as an older handler kind.

### `decompile_function` currently does two jobs

The backend sets `publish_decompilation_source_files = true` in [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm). That setting and the per-task `publishGeneratedSource` option cause `execute_durable_task` in [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) to keep a function task leased while it calls the generated-source publisher. Artifact publication and queue completion are also coupled to successful file publication.

Consequences:

- Ten functions in one grouped physical file can each call the publisher for that same file.
- A coordinator can later enqueue `regenerate_source_file` for the same physical file, doing the composition and write again.
- “Decompile all” currently has no distinct final file phase: it waits for function tasks whose handlers publish source individually.
- The boolean option and runtime config make it difficult to reason about whether a function task is artifact-only or also a source write.

### Fan-out is partly unified, but its admissions are still split

`execute_dependency_fanout_task` already handles both semantic entity dependencies and include-only seeds. `Refresh source includes` is therefore not a different file publisher: it enters the same `source_impact_fanout` handler with `include_file_seed` set and skips the function walk. It is shown as a separate history row because mutation admission creates separate coordinator requests for semantic keys, include-seed batches, and direct source-file regeneration seeds.

For a semantic key, the handler pages dependent functions, queues/waits for them, then pages dependent source files and queues/waits for per-file regeneration. Include-only requests skip the function stage and query direct includers. The index correctly keeps `entity` edges distinct from `included_file` edges because they have different targets and lookup indexes; the distinction is currently reflected too strongly in queue admission.

Mutation admission in `project_session.cppm` can currently enqueue:

- direct function tasks;
- one persistent fan-out coordinator per semantic dependency key;
- one include-only coordinator for each bounded batch of include target identities;
- direct `regenerate_source_file` tasks for explicit file seeds.

There is therefore more than one coordinator for one logical mutation, and each semantic key runs its own file walk. Current include seed batching reduces the count for layout preparation, but does not combine these work streams or stop a function task from publishing the same output first.

### The existing source index is the right lookup foundation

[`runtime/decompilation_index/dependency_index.cppm`](../runtime/decompilation_index/dependency_index.cppm) stores function-to-entity dependencies plus physical-file semantic and direct-include edges. Both file edge types are written when a materialized file is published. Typed `SourceFileIdentity` is used for file owners and include targets. Namespace paths are ordinary semantic dependency keys in both function and source-file snapshots, including namespace paths observed through qualified functions and types.

Keep those facts. A type use, namespace use, global use, and direct include should enter one coordinator, but the index should retain the edge type so the coordinator can ask the correct indexed question.

## Proposed task model

### 1. `decompile_function` means artifact work only

The function task should:

1. Read the current function snapshot and perform native decompilation when its artifact is missing or stale (or when an explicit forced run asks for it).
2. Persist the artifact, extracted semantic dependency keys, coverage state, and completion result.
3. Complete its own queue row once those writes succeed.

It must not:

- call `GeneratedSourceTaskPublisher`;
- write, delete, or regenerate `.h`/`.cpp` files;
- update the physical source-file dependency snapshot;
- require `publishGeneratedSource` or consult `publish_decompilation_source_files`.

Remove the source-publication flag from the decompile task payload and remove the config switch once every call site has been redirected. `materialize_durable_artifact` should mean “make the native artifact available”; it must not bypass a valid artifact cache only to trigger a source write.

Keep artifact and task completion atomic/fenced through the artifact index as today. Replace the source-specific `publish_before_output_completion` / `complete_after_output_publication` path with the ordinary artifact-persist-and-complete path for all function tasks. A source publication failure must no longer make a successful native decompilation appear failed.

### 2. `regenerate_source_file` means one physical output only

This remains a global, parentless, one-file task identified by the typed owner identity, such as `(generated_layout, id)` or `(data_type_binding, id)`. It should:

1. Resolve the identity to its current owner and path.
2. Read the current membership and current artifacts for every member of that physical file.
3. Render the entire `.h` or `.cpp` file once, including all current member entities.
4. Publish the bytes and replace that file's complete semantic and direct-include dependency snapshot together.
5. Remove an obsolete old path/file when its typed owner has moved or disappeared, using the existing file-publication fencing and cleanup behavior.

It must not run native decompilation or create additional task kinds. If a required function artifact is unavailable or does not match current inputs, the task must report that condition instead of silently presenting stale source as current. The coordinator should normally prevent that condition by waiting for required decompilation first.

Keep one queue row per distinct file that needs work. Repeated requests for the same file and same effective input generation should coalesce or become a cheap current-generation no-op. Do not use project revision alone as proof that file inputs changed: a source task fingerprint/currentness check must account for the file's current membership and the artifact generations that feed it. A changed artifact or source layout must still admit one successor generation even when its project revision is unchanged.

### 3. One `source_refresh` coordinator handler with two scopes

Replace the separate `decompile_all_functions`, `dependency_fanout`, and `source_impact_fanout` implementations with one handler and one durable task kind: `source_refresh`. Keep user-facing RPC methods and task titles where useful, but map them onto the common handler.

Use an explicit stable scope in task parameters:

- `all_functions`: the permanent project-wide scan used by “Decompile all functions.”
- `impact`: one logical mutation batch, with its semantic keys, direct function seeds if any, include target identities, and explicit source owner identities.

The modes share this state machine:

1. **Discover function work.** For `all_functions`, page the indexed function registry for missing/stale artifacts. For `impact`, query dependent functions for the batch of semantic keys and include any direct function seeds. An include seed alone does not imply native decompilation.
2. **Run function tasks.** Enqueue bounded pages of the stable, parentless `decompile_function` rows. Wait for the page to become terminal before advancing. Do not publish source during this phase.
3. **Build the affected-file set.** After all required function tasks have settled, collect physical files from the applicable sources: owner files of successfully refreshed functions, semantic source-file dependents of changed entity keys, direct includers of changed typed file identities/paths, and explicit owner-file regeneration seeds. Insert each typed file identity once into a coordinator-run worklist.
4. **Run file tasks.** Page the distinct worklist and enqueue/wait for the stable, parentless `regenerate_source_file` row for each file. Do not start this phase until function work for this coordinator run is complete.
5. **Finish with coverage.** Complete with a clear result: all work current, partial because some function/file work failed or index coverage was incomplete, or cancelled. Preserve failed items for retry/restart behavior; do not claim source is current when a required function artifact failed.

Before treating an empty reverse-index result as proof that nothing depends on a changed entity, check the relevant index coverage/revision. If coverage is still being built or is partial, continue the existing bounded backfill/recovery path or report the impact run as incomplete; do not silently treat unknown coverage as no dependents and do not start a project-wide synchronous scan from mutation admission.

For an all-functions run, the affected-file set is the union of the current output files for functions whose artifacts were processed. Ten functions in one grouped `.h`/`.cpp` therefore add one typed file identity per physical file. Type/global-only files are not needlessly regenerated by an all-functions run unless they are explicitly affected by the selected source layouts.

For an impact run, all reverse lookups are seed batches for one coordinator, not separate queue coordinators per key or include batch. Keep separate index edge types, but feed their returned file identities into the same worklist.

## Bounded durable deduplication

### Why a coordinator worklist is needed

A single mutation can produce files from several overlapping routes. For example, after a type rename, `x.h` may be returned by the type reverse index, be the owner file of an affected function, and also include a moved type header. Deduplicating only the current in-memory page is insufficient: the duplicate may be discovered on a later index page, after the first file task has completed.

Add one small domain-owned SQLite worklist in the existing `runtime.sqlite` sidecar, keyed by coordinator task ID and active run ID. It stores typed physical source-file identities and a state such as `pending`, `enqueued`, `complete`, or `failed`. Its unique key is `(project_id, coordinator_task_id, coordinator_run_id, source_kind, source_id)`. Add an index that reads the next bounded state/file-identity page. Use `INSERT OR IGNORE` so discoveries from different entity/include/function routes converge on one row.

The coordinator payload should hold only its phase, bounded cursors/page state, current project revision, and bounded mutation seeds. The worklist is the durable set for file deduplication and crash recovery. It is not a new global in-memory index and must not be loaded in full.

Keep mutation seeds bounded in task payloads. If one logical bulk mutation exceeds the payload limit, stage its typed semantic/include seeds in SQLite under the same coordinator run rather than creating a coordinator task for each seed. Query dependent functions/files for a bounded set of seeds with set-oriented indexed SQL, deduplicating by function identity/file identity. Do not replace current per-key coordinator rows with one SQL query per key inside one handler; that would only hide the same fan-out overhead as N+1 database work.

### Worklist lifecycle and concurrency

- Scope every worklist row to the coordinator's active run ID. A restarted/superseded coordinator must not consume rows from an older run.
- Insert all source-file discoveries for the coordinator phase before draining the worklist in sorted/keyset pages. This avoids advancing a cursor past an identity that a later seed discovers.
- Mark task admission and completion idempotently. If the process stops between queue admission and the worklist update, retrying the same global file request must coalesce with the existing task.
- Retain failed rows until the coordinator reports partial completion and the task's retry/restart policy has made the outcome visible. Delete successful run rows in bounded batches; clean stale rows from terminal/superseded runs during bounded coordinator startup/cleanup.
- Keep existing global queue rows parentless. The worklist associates work with a coordinator run for progress only; it does not set `parent_task_id` or grant the coordinator ownership of the shared task.
- Two independent coordinators may discover the same file. The global file task identity and effective-input currentness check must coalesce same-generation work across them. If a newer artifact/layout arrives while a file task is active, retain one successor for that newer generation; do not drop the update or replay every duplicate request.

### Storage and working-set estimate

At the planning baseline, 200,000 functions can contribute at most roughly 400,000 distinct function-owned output identities if every function has separate header and implementation files; grouping reduces this count. A worklist has one temporary row per distinct affected file, rather than retaining those identities in RAM. The exact temporary SQLite size depends on identity lengths, row/index overhead, and affected-file count; measure it during implementation and delete/checkpoint rows after completion. The worklist adds no project-open scan and retains no project-wide RAM set. The coordinator keeps only the existing bounded function/file pages and seed batches in memory.

The expected speed benefit is removing repeated whole-file composition/publication from function tasks and removing coordinator/task churn per dependency seed. The additional disk cost is an indexed temporary row per unique file in the active coordinator run. At 200,000 functions, queue traffic remains one task per function that truly needs native work plus one task per unique physical file that truly needs regeneration; those distinct outputs are required work, while duplicate function-to-file task requests disappear. Measure task rows, file publications, wall time, peak RAM, and temporary sidecar growth for shared-file and one-file-per-function layouts before declaring the gain.

## How one type rename should run

Suppose type `T` is used by `x.h` and `y.h`; function `Z` also depends on it and is defined in `z.cpp` with a declaration in `x.h`.

1. The rename commits its project event behind the normal dispatch gate and enqueues one `source_refresh(scope=impact)` request containing the `T` key plus any old/new source-file identity or path seeds from the move.
2. The coordinator queries the function reverse index for `T`. It finds `Z` and enqueues/waits for the global `decompile_function(Z)` task. That task updates only the native artifact and dependency snapshot.
3. After the function phase, the coordinator adds `Z`'s current owner files and queries semantic source-file dependents for `T`. It also queries direct includers for any old/new file identity whose include path changed.
4. If `x.h` appears through all three routes, its worklist unique key keeps one row. `y.h`, `z.cpp`, and any direct includer each have one row if they are distinct physical files.
5. The coordinator enqueues one global `regenerate_source_file` task per remaining file identity. Each file task renders all current members and replaces that file's semantic/include index snapshot.
6. The coordinator completes only after those file tasks settle. If `Z` failed to decompile, files requiring its new artifact are left incomplete and reported partial; the system does not publish an apparently current file from an old artifact.

If `Z` is defined in `x.h`, its owner identity is the same identity already found through the type-use index. It still receives one file task. If `T` moves from `old.h` to `new.h`, add both the old and new owner identities as required, and query direct includers of the old/new typed identity when the include path/identity changed. Only direct includers are queried: content changes at a stable include identity/path do not invalidate every file that includes it.

## Include and entity treatment

Unify orchestration, not the meaning of index edges:

- A namespace/type/global/function key queries semantic source-file uses and, where relevant, dependent functions.
- A changed generated-file identity/path queries direct `included_file` dependents.
- Include-only impact does not enqueue decompilation by itself.
- A source file that includes a type header and also semantically uses the type is returned through two routes but remains one worklist item.
- Keep typed file identities so a type-binding owner and a generated-layout owner with similar string IDs cannot collide.
- A path/content update at the same file identity regenerates that owner. Fan out to includers only if the emitted include path or target identity changed; a content-only change behind the same include is visible through the existing include and does not require rewriting every includer.
- Do not compute a transitive include closure. Regenerate direct includers of a moved/renamed include target, and let each regenerated file publish its exact direct include snapshot.

Namespace renames continue to seed old/current namespace dependency keys according to the current prefix behavior. Function dependency extraction must retain namespace uses in qualified function names, return/parameter/local types, nested/derived types, globals, and resolved callees. The common coordinator must not narrow this existing coverage.

## Movement, stale output, and failure cases

### Moving an entity or file

Treat the event's previous and new bindings as explicit seeds. Regenerate the surviving old owner so it no longer contains the moved entity, regenerate the new owner so it contains the entity, and remove the old physical path if the old owner is empty. If the move changes a source identity or include path, query direct includers using the old and new typed identities as applicable. Deduplicate overlapping old/new, semantic, and function-owner results in the worklist.

The file task resolves current ownership at execution time. It must be fenced against an older revision so a stale task cannot recreate the old path after the move. Source-index replacement is a whole-file snapshot update, not incremental edge deletion by one changed member.

### Failed or superseded function work

Function page completion must distinguish success/current artifact from failed, cancelled, or superseded work. A source file that needs an artifact that is still stale must not be marked complete. Report partial results and preserve enough pending state for an explicit retry or the next coordinator run. Do not retry a stable native failure forever just to unblock file regeneration.

If a function task is superseded by a newer generation, recheck the latest global function row/artifact and wait for the winning generation if it is still required. Do not treat `superseded` as success merely because the old run stopped.

### Revision changes during coordination

Keep the mutation event gate and revision fencing. If the project changes while a coordinator is paging, discard/restart its cursors and worklist run against the new visible revision; do not mix file identities or dependency results from two revisions. An old running worker may finish, but artifact/file publication must fail its normal lease/revision fence if a newer generation owns the output.

### Recovery after interruption

The task queue already recovers abandoned leases. The coordinator additionally resumes from its persisted phase/cursors and worklist state. If file publication wrote bytes but did not commit its new source dependency snapshot, existing pending-file recovery should re-enqueue that one global file task. Recovery stays indexed and bounded; it must not scan every function or generated file at project open.

## Implementation sequence

1. **Lock down contracts and call sites.** Enumerate every `publish_queued_function_source`, direct generated-file publisher, `publishGeneratedSource`, and `publish_decompilation_source_files` use. Classify explicit source edits versus derived refreshes. Keep existing direct editing RPC behavior only where its response contract requires immediate output; route its follow-on affected files through the common coordinator.
2. **Make function tasks artifact-only.** Remove source publication from the handler and payload, decouple artifact completion from file publication, and make direct artifact reads use the cache normally. Preserve extraction coverage and dependency-index writes.
3. **Add the source-file worklist.** Add typed unique identity rows, bounded insertion/query/state transitions, run fencing, cleanup, and query-plan checks. Reuse `runtime.sqlite`; do not add an in-memory project-sized map.
4. **Implement one coordinator state machine.** Introduce `source_refresh` with the `all_functions` and `impact` scopes. Use bounded set-oriented reverse lookups for batched semantic/include seeds, deduplicate file identities in SQLite, and wait on pages of global function/file tasks.
5. **Route every derived source refresh through it.** Combine semantic keys, include identities, direct function seeds, and direct owner-file seeds from one mutation batch into one coordinator request. Keep the mutation gate around event visibility. Avoid separate include-only coordinators and direct per-seed regeneration admissions.
6. **Move all-functions materialization to the final phase.** Preserve indexed missing/stale function selection and layout preparation, but make preparation record owner identities only. After the last function page settles, regenerate each unique function-containing physical file once.
7. **Remove superseded task variants.** Delete `dependency_fanout` and `source_impact_fanout` task paths and the separate `decompile_all_functions` handler after confirming the no-old-project constraint means legacy durable task payloads do not need support. Keep the public start/status APIs and clear task display names. If an existing runtime database can survive an application update despite that constraint, retain only a narrowly bounded startup conversion for active rows; do not build a broad archive migration.
8. **Update docs and telemetry.** Document the three task kinds and two coordinator scopes. Record counts for required function tasks, unique file rows, coalesced discoveries, actual file publications, failed/blocked outputs, worklist rows, and phase durations. Avoid reporting “functions materialized” at the end of the function phase; report artifacts and files separately.

## Validation and acceptance criteria for implementation

### Correctness

- A single function decompilation updates its native artifact/dependency index and creates no `.h`/`.cpp` write or source-index generation.
- A single `regenerate_source_file` task writes/removes exactly its current typed owner file, renders all current members, and refreshes complete semantic and include snapshots.
- Ten affected functions sharing one `.h` and one `.cpp` produce ten global decompile tasks but at most two file regeneration tasks for that coordinator run.
- A function whose header is also returned by a type/namespace source dependency and include reverse lookup is regenerated once.
- Type rename/move refreshes semantic consumers, old/new owners, dependent functions, and only direct includers whose identity/path changed.
- Namespace rename finds dependent functions and source files for qualified names and type positions; global/type changes behave through the same impact scope.
- Include-only path change schedules no function task; content-only update at a stable include path does not rewrite its direct includers.
- A function/file move removes stale output and replaces old dependency edges; no old edge remains after the new whole-file snapshot commits.
- Failed, cancelled, superseded, and interrupted work cannot be reported as fully current or publish an old artifact as current source.
- Restart/recovery does not duplicate completed same-generation file writes and does not strand pending worklist/file-publication rows.

### Queue shape

- Queue history contains only `decompile_function`, `regenerate_source_file`, and `source_refresh` task kinds for this workflow.
- Every function and file task is global/parentless. Coordinators never attach ownership/cancellation to those shared tasks.
- One logical mutation batch creates one impact coordinator, regardless of the number of semantic keys or include targets. One all-functions run uses the same handler under the permanent `all_functions` scope.
- Number of file tasks equals distinct physical files that need output for the run, not function count multiplied by files per function or the number of dependency routes.
- Same effective file generation requested by overlapping coordinators is coalesced; a changed input retains one successor generation.

### Performance and resource bounds

- Exercise the planning baseline (about 200,000 functions, 10 million instructions, 500,000 references) or a representative synthetic/project fixture with the same indexed cardinalities.
- Function discovery/admission stays in pages no larger than the existing 2,000-function all-functions page; dependent function pages remain bounded (target 500, subject to existing queue set-query limits). File discovery, worklist reads, task admission, and completion checks remain at most 500 identities per page. Seed batches remain explicitly bounded.
- No handler materializes all affected functions/files in RAM. The only broad durable collection is the temporary indexed SQLite worklist, proportional to unique affected files and deleted after completion.
- Inspect `EXPLAIN QUERY PLAN` for batched reverse lookups and worklist paging; they must seek on the intended entity/include/source indexes and must not scan unrelated project rows.
- Measure mutation RPC admission against the under-1-second average / 3-second hard bound; heavy fan-out remains asynchronous. Measure coordinator wall time, native-decompilation time, file composition time, output writes, queue task count, peak memory, and temporary SQLite growth.
- Compare a shared-file fixture (many functions in a few grouped files) and a one-file-per-function fixture. The shared-file case must demonstrate one publication per distinct file; the separate-file case should show no avoidable dedup overhead beyond indexed worklist writes.

## Scope and migration assumptions

The user confirmed that old projects do not need support. Do not build a backfill that traverses historical project outputs to populate this coordinator worklist or a broad migration of old project archives. Add only the schema lifecycle needed for newly opened/current `runtime.sqlite` databases. Before removing old task handlers, verify whether an already-created queue sidecar can persist across a binary update; if it can, either reject an unsupported old sidecar clearly or provide a small bounded conversion for active rows. Do not retain legacy task kinds solely to support nonexistent old projects.

## Final recommendation

Use exactly three queue task kinds for this work: one function artifact task, one physical source-file task, and one coordinator kind with two scopes. Keep dependency semantics in the existing typed SQLite indexes, stage unique physical files in a bounded, durable SQLite worklist, and run all required decompilation before any coordinator-driven source regeneration. This removes repeated file writes from function tasks, removes include-only coordinator special cases, and makes a grouped file a unit of materialization exactly once per effective generation.
