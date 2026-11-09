# Execution Report: Plan Stable Namespace Identities

## Task Statement

Analyze the current namespace rename and rendering implementation, then produce a concrete migration plan to stable namespace IDs that allows a former spelling to be reused without aliasing it to the renamed namespace. Cover the data model, persistence and event history, RPCs and extension clients, decompiler and source materialization consumers, dependency refresh, compatibility, migration, collision rules, validation, and rollout risks. This is an investigation and planning task; do not implement the migration.

## Execution Timeline

- 2026-11-09 11:40:28 UTC - Created this report before inspecting the implementation.
- 2026-11-09 11:40-11:42 UTC - Traced the namespace mapping type, rename RPC, event, ProjectSession command, SQLite projection and path-based collision behavior.
- 2026-11-09 11:42-11:45 UTC - Inspected entity DTOs, exact type lookup, source maps, dependency indexing, API contracts, and the VS Code extension caller.
- 2026-11-09 11:50:15 UTC - Completed the static audit and recorded the staged migration plan.

## Implementation Details

### Current design

- Namespace identity is currently a path string. NamespacePathMapping stores original_path/current_path in [source_materialization.cppm](../core/domain/source_materialization.cppm). NamespacePathRenamed uses original_path as its event aggregate ID in [namespace_events.cppm](../core/events/namespace_events.cppm); the projection stores the mapping in project_namespace_paths with primary key (project_id, original_path) in [sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm).
- DataTypeDescriptor, FunctionSnapshot, Symbol, and GeneratedGlobalSymbol carry namespace_name strings but no namespace ID. Type creation accepts namespaceName as a string. Exact type resolution queries by (namespace string, type name) in [project_query.cppm](../core/contracts/project_query.cppm) and [sqlite_entity_query.cppm](../runtime/storage/sqlite_entity_query.cppm).
- The current namespace-path overlay is consumed by source rendering and source maps in [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), the native QueryTypeProvider in [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm), and the bounded source materializer in [materialization_service.cppm](../services/source_materialization/src/materialization_service.cppm). Source and native dependency indexes use namespace_path string keys in [source_materialization.cppm](../core/domain/source_materialization.cppm) and [decompilation_snapshot.cppm](../runtime/decompilation_index/decompilation_snapshot.cppm). Generated file layouts also persist namespace_order as strings in [generated_source.cppm](../core/domain/generated_source.cppm).
- A generated namespace source-map entry currently uses a path as its entity identity and reports namespacePath. The extension sends that path back in source/renameNamespace; see [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts), and [extension.ts](../../re-vscode/extension/src/extension.ts).
- The SQLite mapping table has a primary key on original_path and a non-unique index on current_path. ProjectSession checks malformed and recursive paths, but the rename RPC/projection does not enforce current-path uniqueness. The reverse in-memory map uses insert_or_assign, so two imported paths mapped to one current path would make reverse name resolution select one mapping silently.
- Consequently, after engine -> eng, a new entity written with canonical namespace_name=engine is still caught by the old path mapping and renders as eng. The current model cannot express that entity as a distinct current engine namespace. The sparse map limit of 4,096 rows / 16 MiB bounds edited paths; it is not a suitable cap for a full namespace catalog.

### Target invariants

1. Give each logical namespace a stable, project-scoped NamespaceId. A rename changes its current name/path, never its identity.
2. Represent hierarchy explicitly: namespace_id, parent_namespace_id, current segment name. Use a stable root identity for the global namespace. Resolve the current full C++ path from the node and its ancestors.
3. Enforce one active namespace per current (parent ID, segment) pair. Reusing engine after the original namespace moves to eng is allowed by creating a new ID under the same parent. Renaming another namespace onto an occupied current path is rejected unless a separate explicit merge operation is designed.
4. Keep source spelling as presentation. C++ still emits eng::Type or engine::Type, but storage lookup, decompiler type resolution, source maps, and dependency edges use NamespaceId.
5. Do not load the entire namespace catalog on project open. Resolve IDs and paths through indexed SQLite reads, batched for the selected source closure, and cache only bounded per-request results.

### Recommended migration plan

1. **Add the stable namespace model and API additively.**
   - Add a strong NamespaceId type and NamespaceSnapshot/catalog contract. Add namespace_id to namespace-bearing DTOs and new event schemas for namespace creation and rename. Keep namespace_name as a compatibility/import spelling during transition, not as the identity.
   - Add a normalized SQLite namespace table keyed by (project_id, namespace_id), with parent ID and current segment, plus a unique index on (project_id, parent ID, current segment). Add a non-unique legacy-alias table for imported/historical paths; never use aliases as identity.
   - Add indexed queries for namespace_by_id, current-path-to-ID resolution, and batch current-path rendering for selected IDs. Add exact type lookup by (namespace_id, type name). Prefer parent/child indexes and bounded ancestor resolution over a process-wide path map.
   - Add new NamespaceCreated and NamespaceRenamed events whose aggregate identity is NamespaceId. A rename event carries namespace_id, new segment, and expected revision. Keep decoders for NamespacePathRenamed v1 so old event logs still replay.

2. **Backfill existing projects as a resumable background migration.**
   - First create an identity for each distinct legacy canonical path. For an existing engine -> eng override, the old path identity becomes one NamespaceId whose current segment/path is eng. Keep imported path aliases for compatibility.
   - Discover namespace-bearing rows only: types, functions, and symbols. Do not scan instructions or references. Page through current projection data by stable entity key, resolve distinct paths, persist progress/cursor, and process small batches. Do not run this work on the project-open path.
   - Persist the assigned IDs in migration events or an equally replayable durable migration record. Projection rebuild must reproduce the exact same IDs and current names; random IDs generated only in RAM are not acceptable.
   - Make new or updated entity events carry namespace_id. For legacy events without it, resolve through the backfilled legacy-path table. If a later entity intentionally reuses engine, its new event must carry the new NamespaceId so it cannot be captured by the old path alias.
   - Detect ambiguous legacy data before switching reads. If pre-migration entities already attempted to reuse the same canonical path, current snapshots may not contain enough information to infer which identity was intended. Use source provenance only when it is reliable; otherwise report the rows and require explicit reconciliation rather than silently assigning them.

3. **Move writers to IDs, retaining path input as a compatibility adapter.**
   - Add namespaceId to type/create and other namespace-bearing mutations, analyzer/import write contracts, function/type/symbol snapshots, and generated-source layout ordering. Add explicit namespace creation for a new same-spelling namespace. Resolve namespaceName only at API boundaries.
   - For legacy path-only writes, resolve an exact current path first. If it is not current, accept a historical alias only when it maps to exactly one ID; return an ambiguity error otherwise. Never silently choose an alias when a current path with the same spelling exists.
   - Use namespaceId in the new rename request and return both namespaceId and the current path. Update the extension's rename command, generated-source contracts, backend mock, and tests to consume the ID. Keep namespacePath as a display field during transition.
   - Keep IDs stable during re-analysis and re-import. Define provider-specific identity keys where import formats expose stable namespace identities; otherwise reuse an existing namespace by explicit import context and require a collision policy instead of inferring identity from the path alone.

4. **Switch read/render and native decompiler paths.**
   - Add namespaceId to source-map namespace entries; retain namespacePath for display. Resolve the clicked token to the ID and invoke rename by ID.
   - Change QueryTypeProvider to receive/return namespace IDs for type identity and lookup. It should render the current path only for C++ output. Resolve a textual qualified spelling by first resolving its exact current path to one NamespaceId, then query the type by (NamespaceId, name); do not reverse-map strings to canonical IDs.
   - Update summaries, search, type-owner collision resolution, grouped source layouts, address/source resolution, function metadata, and generated source ordering to join selected entity IDs to the current namespace path. Keep the path purely as a rendered value.
   - Replace source/decompilation dependency keys from namespace_path to NamespaceId. Parent-namespace use records dependencies on the namespace ID and its ancestors, so a parent rename invalidates the correct files/functions. Keep the existing bounded task queue and page the affected-file regeneration asynchronously.

5. **Handle old function artifacts and source-map data safely.**
   - New decompilations should preserve typed namespace IDs in artifacts/dependency metadata and ask the provider to render current names. The existing lexical engine:: -> eng:: rewrite may remain as a temporary compatibility pass only when the token maps unambiguously to one legacy NamespaceId.
   - If old body text is ambiguous because a path has been reused, do not guess. Re-decompile from stable semantic references where possible or surface a migration diagnostic. Regenerate source maps from the final emitted text and stable namespace IDs.
   - Convert persisted namespace_order paths to namespace IDs with a versioned generated-layout event; continue rendering their current paths when publishing.

6. **Cut over, then retire path identity.**
   - Shadow-read both the old path overlay and new ID catalog; compare current paths, type resolutions, dependency fan-out, and source-map entries. Emit mismatch counts without logging full source or sensitive project data.
   - After migration completes and the frontend uses IDs, make stable-ID reads authoritative. Preserve old event replay support; deprecate path-based mutation requests. Retain only an explicit, ambiguous-safe path lookup adapter, then remove NamespacePathMappingIndex and the path-keyed rename projection after old projects and clients have a migration path.

### Collision and correctness policy

- The intended case is unambiguous: old ID N1 changes from engine to eng; new ID N2 can take engine. N1's entities render under eng and N2's entities render under engine.
- Same current path for two different IDs is rejected. If a user wants to combine them, design an explicit NamespaceMerged event and define how entity references, source dependencies, and files move.
- A legacy alias may equal a current path after reuse. Exact current-path lookup wins; otherwise aliases are usable only when unique. Path-only requests that cannot distinguish identities return a clear ambiguity error and require NamespaceId.
- A path-based body token alone does not contain enough information to disambiguate an old namespace after spelling reuse. Do not use textual replacement as the long-term identity mechanism.

### Validation gates for implementation

- Unit/model: rename preserves NamespaceId; old path reuse creates a second ID; nested parent rename preserves child IDs; duplicate current siblings reject; explicit merge is separate; global namespace behavior is defined.
- Event/projection: replay old NamespacePathRenamed v1, apply identity-backfill batches, replay new ID-based events, and rebuild SQLite with identical IDs. Test interrupted/resumed migration and path alias reuse.
- Backend integration: source map returns namespaceId; rename by ID updates the displayed path; create type/function in reused engine resolves to N2 while old types stay N1; native type lookup and generated declarations render each namespace correctly.
- Cross-repository extension: rename command sends namespaceId; old path-only response/request tests cover current-path precedence and ambiguity errors. Update backend mock and contract tests.
- Dependency/materialization: a parent rename refreshes only files/functions indexed under that namespace ID and descendants; regenerated source maps match emitted bytes; ambiguous legacy body text reports a diagnostic rather than rewriting the wrong namespace.
- Performance: at the 200,000-function / 10-million-instruction / 500,000-reference planning baseline, measure migration throughput and SQLite growth. Inspect query plans for namespace ID lookup, path resolution, and dependency pages. Existing-project open must remain under 10 seconds and must not build an in-memory catalog. Rename RPC work should be one indexed namespace mutation plus bounded collision checks; broader file refresh remains asynchronous.

## Problems and Resolutions

- The first frontend search used a top-level src path; this checkout stores extension code under extension/src. Re-ran against the correct path.
- One mixed search was launched from the frontend checkout while naming backend-relative paths, and another referenced a nonexistent runtime/projections/decompilation_index_projection.cppm. Re-ran backend searches from the backend checkout and used runtime/decompilation_index/decompilation_snapshot.cppm. These were command-scope errors, not source or environment failures; each failed in under one second.
- Static inspection found a genuine migration caveat: any existing entities already written under a reused path are indistinguishable in the current string-only model unless reliable source provenance exists. The plan requires surfacing that case for reconciliation.

## Validation

- Static inspection only; no source files or tests were changed.
- Successful searches and reads covered NamespacePathMapping, NamespacePathRenamed, project_namespace_paths, all namespace_name DTO fields, data_type_by_name, source map generation, dependency extraction, and the extension rename request.
- No build or test was run because the requested deliverable is an architecture plan, not an implementation. Implementation validation gates are listed above.

## Performance and Process Reflection

- Total wall-clock analysis was approximately 10 minutes from 11:40:28 UTC to 2026-11-09 11:50:15 UTC. Most time went to tracing consumers and the project/event model; no build or test wait was incurred.
- Static searches were run in small targeted batches. Three searches initially failed due to incorrect relative roots/file paths and were corrected immediately; each failed in less than one second. No agents or worktrees were used and no code build was necessary.
- The recommended catalog is O(N_namespace) on disk plus O(E_namespace) references or compatibility sidecar rows; a path-ID payload adds roughly 36-40 raw bytes per namespace-bearing entity (about 7-8 MB for 200,000 functions before event/SQLite/index overhead). Budget tens of MB for a first large-project pilot and measure actual SQLite/event-log growth. Keep RAM at project open O(1) for namespace metadata; resolve IDs by indexed lookup and materialize paths only for bounded selected rows. Migration work is O(E_namespace) once, in checkpointed background batches, and must not scan instructions or references.
- For future implementation, first build and benchmark the catalog/backfill on a representative project before switching consumers; this separates data-model risk from broad C++ module rebuild costs.

## Final Outcome

- The current implementation is path-based from event identity through storage, source maps, decompiler lookup, and dependency indexing. A stable namespace identity migration is feasible as an additive, replayable catalog plus ID-bearing entity events and API contracts.
- The plan allows old engine to become eng while a new NamespaceId takes engine, enforces unique active C++ paths, preserves old event replay, and avoids project-open scans or unbounded in-memory namespace maps.
- No implementation was made. Main unresolved migration risk is ambiguity in legacy records that may already have reused one canonical path before IDs were recorded; those require provenance-backed assignment or explicit reconciliation.
