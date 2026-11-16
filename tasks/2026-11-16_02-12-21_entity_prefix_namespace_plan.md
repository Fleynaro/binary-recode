# Entity Prefix Namespace Inference Plan

## Goal

Infer a small, stable namespace hierarchy from repeated source-name prefixes while entities are imported. Apply the same rules during GZF migration and PDB analysis so database records and generated source files receive the organized names on their first materialization.

This feature covers **types, functions, globals, and namespaces**. A namespace record is a real member of the population; it is not merely metadata. Distinct namespace path nodes should be counted once, while a function row that is also represented by a symbol row must not be counted twice.

## Current Import Boundaries

- GZF extraction stages its dependency tables in the disk-backed `SourceRecordIndex` in `services/migrators/ghidra/gzf/gzf_entity_extractor.cppm`. It completes the source index before it streams the normalized entities to the migration sink. This is the safe point to discover all source names and finalize one immutable naming plan without rereading the GZF archive or retroactively changing emitted entities.
- PDB analysis retains parsed `PdbTypeRecord`, `PdbSymbolRecord`, and function records in the legacy analysis context before `LegacyAnalysisAdapter` promotes descriptors, function snapshots, and symbols. Build the plan at that boundary, before `import_pdb_type_graph` and before promotion.
- `LegacyAnalysisAdapter::import_pdb_type_graph` derives canonical PDB type IDs from the original qualified source spelling and also prepares generated headers. Preserve those IDs; only the displayed namespace/name and generated file grouping should use the inferred spelling.

## Inference Rules

1. Count distinct logical entities together across the four supported kinds. A prefix is eligible at **six entities** (strictly more than five).
2. Consider only the leading one or two underscore-delimited name components. This supports `physics_xxx -> physics::xxx`, `rage_physics_xxx -> rage::physics::xxx`, and `__crt_simd_xxx -> crt::simd::xxx`, while preventing long identifiers such as `__crt_simd_element_traits_...` from being fragmented into arbitrary namespace depth.
3. For an existing namespace path, examine each component independently. If a component such as `rage_graphics` or `crt_simd` has six distinct entities in its namespace group, split that component into at most two namespace components (`rage::graphics`, `crt::simd`). Leave less-supported components intact. Count explicit namespace records and inferred path nodes once by qualified source path.
4. Normalize any leading run of underscores when forming an inferred candidate (`__acrt_get_*` can become `acrt::get::*`, `_vendor_codec_*` can become `vendor::codec::*`, and `___project_plugin_*` can become `project::plugin::*`). Do not maintain a prefix-family allow-list: frequency and valid emitted identifiers determine eligibility. Preserve the original spelling when no candidate qualifies. In GZF, persisted SymbolType `NAMESPACE` (ID 3) is a namespace entity; `CLASS` (ID 4) and `LIBRARY` (ID 1) retain their distinct entity kinds. PDB class scopes are retained as class scopes while namespace components outside them may be inferred.
5. Require every emitted inferred component to be a valid, non-keyword C++ identifier. A leading underscore run may be removed only as part of a supported prefix transformation; otherwise preserve the source spelling. Do not infer runtime-owned `std` / `stdext` namespaces, arbitrary punctuation, empty tokens, or a prefix that consumes the complete entity name.
6. Select the longest supported leading prefix, up to two components. Append inferred components to the entity's existing namespace after first normalizing supported existing namespace components. Keep the remaining name unchanged.
7. Apply one deterministic transformation function to types, functions, globals, explicit namespace records, and namespace path components. Preserve stable source IDs and symbol addresses.
8. Do not use default-generated symbol labels (such as Ghidra's `FUN_*` and `DAT_*`) or synthetic fallback names for prefix evidence. Their existing namespace path can still contribute to scope grouping. This prevents ubiquitous placeholders from manufacturing namespaces such as `FUN` or `DAT`.
9. Preserve Ghidra PE export marker labels spelled `Ordinal_*`: the current export classifier uses this exact label convention as metadata, so splitting those labels would change function categories.
10. Normalize each qualified namespace path as one unit. If two equal components occur and inference introduced at least one of them, emit that component once; preserve repeated components when every occurrence came explicitly from the source. This avoids repeated inferred scopes such as `output::output` without rewriting an intentional source path such as `explicit::explicit`.

The plan is immutable once finalized. Importers must not change a naming decision based on stream order.

## Shared Implementation

Add a small pure domain helper in `core/domain/entity_namespace_inference.cppm`, export it through `core/domain/domain.cppm`, list it in `core/CMakeLists.txt`, and add it to the existing core domain test module. The helper should provide:

- a bounded candidate-prefix enumerator for one entity spelling and namespace path;
- a finalized plan containing only supported normalized prefixes;
- deterministic functions to transform an entity `(name, namespace)` pair and a namespace path;
- the shared six-entity threshold and two-component inference limit.

The path builder tracks whether each emitted component came from inference so duplicate removal is provenance-aware. Keep the common short-path metadata in a fixed stack buffer; only exceptionally deep paths should allocate spill storage. GZF and PDB must pass each namespace run through this builder once, stopping before any PDB composite/class scope and preserving that scope and its descendants verbatim.

Keep it independent of GZF/PDB parsing and of SQLite. The GZF and PDB adapters will use the same candidate and transform rules while choosing an appropriate counting strategy for their existing data sources.

## GZF Counting and Application

1. During the existing GZF source-index preflight, after source rows and resolver indexes are ready but before any migration entities are emitted, scan only named entity tables: Ghidra `Symbols`, named datatype declaration rows, and namespace/category records that define type or symbol scope. Do not scan instructions, references, comments, or fields/parameters for this feature.
2. Treat a `Symbols` row as one function, global, class/type-like entity, or explicit namespace according to its source kind. Only Ghidra `NAMESPACE` rows are transformed as namespace declarations; class and library rows keep their own symbol meaning. Do not separately count the corresponding `Function Data` row. Treat each named datatype row as one type. Exclude default-generated symbol spellings and unnamed-type fallback labels from name-prefix evidence while retaining namespace-path evidence. Deduplicate path nodes by qualified source path across symbol and category sources.
3. For every logical entity, create a small set of candidate keys from its name and existing namespace components. The provider-side candidate enumerator removes duplicates within one observation, each source entity is considered once for frequency evidence, and namespace path nodes are separately deduplicated. Upsert each candidate into a temporary SQLite frequency table keyed by candidate, incrementing its support count. Select candidates whose support reaches six. This avoids storing a large `(candidate, logical_entity)` posting list. The table lives and is deleted with `SourceRecordIndex`; it does not enter the project database.
4. Load only the qualifying candidates into the immutable shared plan. During normal entity extraction, apply it before emission to type payloads, function payloads, symbol payloads, and namespace records. Because a type's own name can add an inferred namespace, perform a second bounded scan over staged datatype rows after the plan is ready; count the final `(transformed name, transformed namespace)` groups exactly as type emission will. Use this count for the manual generated-header groups. The extra pass reads the already staged SQLite rows and never reopens or reparses the GZF archive.
5. Avoid another archive extraction pass and avoid retaining all GZF entity names or candidate singletons in RAM. Temporary disk use is proportional to named entities and their bounded candidate count; memory is proportional to qualifying prefixes only.

## PDB Counting and Application

1. Before `import_pdb_type_graph`, gather candidates from named PDB type records, non-default named functions, PDB global symbols, and PDB namespace/scope records. Deduplicate named types by qualified source name (the canonical descriptor-selection key, so forward declarations do not inflate support), functions by entry address, globals by address plus source name, and namespace nodes by qualified scope path. Do not count procedure type records again as function entities. Generic default-source `FUN_*` / `DAT_*` labels do not provide name-prefix evidence, but their namespace paths remain eligible.
2. Reuse the parsed PDB and legacy-context storage; do not reopen or reparse the PDB. Use references/string views to source names while building the frequency plan, retaining owned strings only for prefixes that pass the threshold. Deduplicate an explicit namespace record against the same `(component, parent path)` observed in a type or symbol namespace path.
3. Apply the plan consistently while building PDB descriptors, manual generated-source-file groups, function snapshots, PDB globals, and promoted symbols. Preserve original type IDs and address-derived IDs. Ensure duplicate PDB/generic symbol promotion checks still match the source identity after display names change.
4. Keep the `__crt` system-header exclusion based on the original PDB path as well as the transformed path; normalizing an original `__crt` scope must not accidentally make a previously excluded type source-declarable. Preserve other system-header exclusions and avoid broadening declaration emission for unmatched source names.

## Streaming, Performance, and Resource Budget

- No project-wide pass over instructions or references is added. GZF adds one candidate-evidence pass over the already staged named entity rows and one bounded datatype-only SQLite pass to count post-inference header groups; PDB adds one pass over names already parsed into memory.
- Candidate count is bounded to two name prefixes, at most eight existing namespace path components, and one whole namespace-entity candidate per observation. GZF upserts candidate frequencies and unique path nodes in its existing temporary SQLite index, then reads back only qualifying prefixes. PDB uses non-owning string views while collecting the bounded observation set and sorting candidate views; the shared planner first counts the exact number of candidate views, reserves exactly that many entries, and then fills/sorts the array. Only accepted prefixes become owned strings in the finalized plan.
- At the planning baseline of 200,000 functions, 10 million instructions, and 500,000 references, instructions and references contribute zero work. The count of inference observations includes primary entities plus unique namespace path nodes, so resource estimates must be based on that combined count rather than only function/type/global rows. For 500,000 total observations, GZF produces at most 5.5 million candidate upsert operations, but the frequency table retains one row per distinct candidate (not one row per entity posting); namespace nodes also retain one row per distinct path. RAM use stays with the existing SQLite cache and accepted prefix set. In PDB, each observation is approximately 40 bytes and each candidate view is 16 bytes: with three candidates per observation, the observation and candidate arrays use about 19 MiB and 23 MiB respectively; the eleven-view maximum uses about 84 MiB for the candidate-view array. The exact reserve avoids geometric vector-growth overhead. These figures exclude existing context storage and deduplication sets. Scope-path observations inspect at most eight components per source path. The temporary observation vector and frequency-only deduplication sets are released after plan construction; class-scope and PDB duplicate-name indexes needed by later materialization remain alive until import completes. This is a finite source-size-linear preflight working set rather than project-open state; inference telemetry reports the actual observation count and elapsed time.
- Expected cost is one indexed/staged-source scan plus one lightweight SQLite upsert per candidate observation for GZF, followed by one extra scan bounded by the existing 131,072-row datatype prepass limit to compute exact transformed header groups. This extra scan retains only the distinct output-group counter map, not entity names. PDB uses one in-memory sort/count pass; prefix selection is `O(C log C)` in candidate views, and GZF reads the temporary frequency table once. Path de-duplication compares a bounded/small component list (common paths use stack storage for up to 64 components; only deeper paths spill to a temporary vector), so normal entity transforms add no heap allocation for provenance metadata. No per-entity database lookup is added to the GZF emit loop beyond the lookups it already performs.
- Instrument candidate rows, qualifying groups, preflight elapsed time, and accepted entity counts in existing migration/analysis spans so the cost is observable. Do not introduce environment-variable tuning for a fixed, deterministic heuristic.

## Validation Plan

Add focused coverage for:

- the six-entity threshold and the five-entity boundary, including a namespace record contributing as the sixth entity;
- shared support across types, functions, globals, and namespace records;
- one- and two-component inferred prefixes with no family allow-list, including `rage_physics`, `rage_graphics`, `__crt_simd`, `__crt_seh`, `__acrt_get`, and arbitrary underscore-prefixed families;
- existing namespace segments such as `rage_graphics::Thing` becoming `rage::graphics::Thing` only when supported;
- repeated inferred path components collapsing once while repeated explicit source components remain unchanged, including a deep multi-component GZF/PDB regression path;
- preserving unmatched names and namespaces, capping inference depth, and rejecting invalid tokens;
- stable PDB type IDs and no duplicate function-symbol counting;
- PDB type graph materialization applying one finalized plan without changing stable IDs or flattening class scopes;
- GZF finalized-plan application through the requested migration profile before project entities are emitted.

After implementation, follow the requested final validation order: run only `pnpm run dev:extension:migration` for profile validation, fix any failures, then run the full backend test suite and fix any failures. Do not launch another profile. Review generated changes, update this plan and the task execution report with actual results, and commit the backend/frontend worktree pair.

## Main Files Expected to Change

- `core/domain/entity_namespace_inference.cppm`
- `core/domain/domain.cppm`
- `core/CMakeLists.txt`
- `core/tests/domain_tests.cppm`
- `services/migrators/ghidra/gzf/gzf_entity_extractor.cppm`
- `runtime/project/analysis/legacy_analysis_adapter.cppm`
- `runtime/project/tests/project_tests.cppm`
- `tasks/2026-11-16_02-12-21_entity_prefix_namespaces.md`
