# Generated Source Support

This package contains runtime-owned generated-source orchestration and RPC
adapters. Pure identifier, type, declaration, include-planning, and typed
source-range algorithms live in
[services/source_materialization](../../../../services/source_materialization/README.md).

The artifact builder associates register copies with their global RAM origin through the native HighSymbol identity. Its per-function index holds one entry per named RAM identity and rejects conflicting origins. Source call resolution can also follow one typed read from a decoded indirect call to its pointer cell. Both that cell and the native call-target address are resolved through bounded indexed reference pages. The final external function lookup uses the migrated external key. [Artifact builder](function_artifact_builder.cppm) and [call resolution](../../backend_source_rpc_project_catalog.cppm).

Ordinary function artifacts pass effective parameter IDs and the exact emitted names and type IDs of resolved globals into [source composition](../../../../services/source_materialization/README.md). A named symbol's declared type remains valid at its exact address even when its archived extent is unknown; no interior address is inferred from that symbol alone. Its transfer is scoped to the function and uses the existing bounded descriptor cache; only a source path requiring proof traverses the type graph. This lets queued publication write the same type-verified pointer conversions as grouped publication without loading neighboring functions or changing the stored types. Stale generated text is regenerated from native builder inputs through the existing presentation-version check.
The `BackendService` composition root constructs one `ISourceMaterializationService`
implementation and injects the contract into `BackendSourceRpcService` and
source-map adaptation. Runtime source RPC modules do not import or instantiate
the concrete renderer or its private `SourceMapBuilder` implementation.
The runtime-owned [provider module](../../../source_materialization/README.md)
implements the service's input-provider port for implementation files. It reads
native dependency rows in batches of at most 500 function IDs, resolves only
exact memory-region addresses through indexed data/label range queries, and
stops after 16,384 unique addresses. The runtime adapter constructs the provider
for the pinned request and delegates to the service; captured query revision
must equal the input revision. Provider work observes the task cancellation
token and reports batch/address counts in spans. Header generation does not
load body dependencies. `BackendSourceRpcService` captures the bounded file
layout and delegates selected
type-declaration rendering, mixed type/global/function header composition, and
grouped function implementation composition to that service. Function/global implementation-file merging also runs there: the service checks shared identity/revision, bounds combined bytes and metadata, merges includes/dependencies/link identities, rebases maps to the final generation, and recomputes the content digest. Runtime still captures each render output and owns repository publication. Function markup mapping, operation-to-instruction range choice, branch-predicate widening, debugger coverage, and batched local/parameter token mapping also run in the service; runtime resolves candidates and serializes typed results to the established JSON shape, then adds global/call symbols. Generated-source ABI parsing and recovery policy, address-based global declaration selection, and deterministic append-only global-shard assignment also live in the service; runtime supplies bounded indexed callbacks and retains recovered signatures and alias indexes in its revision-scoped state. This package owns function-artifact construction, project and task orchestration, persistence,
and RPC wire adaptation. Function prototype, signature-type, parameter-name,
and comment ranges are built by the service from a bounded batch of signature
types; runtime only converts those typed entries to the established JSON shape.
Function declaration signature types are loaded by
`source_map_signature_type_closure` in bounded 400-ID SQLite batches, capped at
4,096 distinct identities and instrumented with a provider span. The function
artifact builder captures the exact ABI from native decompiler input once;
durable generated-function presentation schema 29 preserves the full signature,
including parameter storage and calling-convention facts. Source-map requests use
that persisted signature and do not reparse the generated C++ document. Missing
signature metadata leaves optional type-token mappings absent rather than
inventing a signature from emitted bytes.
Function/type/global source-map paths also use the runtime query provider for
indexed file membership, selected function snapshots, namespace mapping, and
bounded type-descriptor reads. RPC retains query pinning, path and file-byte
validation, source-map orchestration, and the existing JSON response shape.
Source resolution also routes address containment, function ownership, selected
function identity, and cursor type fallback reads through that provider. The
resolver retains the bounded candidate priority rules and response conversion.
RPC source partitions obtain file-index and materialization-input providers from
`ProjectFacade`; they do not call `dependency_index()` or touch the concrete
SQLite index directly.
Address-backed globals are declared `extern` in their assigned generated
header. The owning global-definition companion `.cpp` reads the bounded mapped
bytes captured by runtime, uses the current type graph to form initializers,
and includes generated declarations for resolved pointer targets. This gives
each global one definition while allowing function implementations to include
the declaration header.
Local declaration lookup, local type-token range discovery, balanced array
declarator handling, local type replacement, identifier rewriting, namespace
call qualification, and MSVC scoped-name cleanup are also service-owned;
runtime keeps only per-function context resolution and JSON entry adaptation.
`GeneratedSourceRepository` owns the
process-local function-artifact cache, a source-versioned on-disk completion
manifest, its derived global-symbol snapshot, stable function-path rules,
temporary-file publication, permission restoration, and explicit generated-root cleanup. Normal project close releases
process-local state but preserves durable function source files for later workspace reopen.
[`generated_header_manifest.cppm`](generated_header_manifest.cppm) owns freshness manifests for materialized header
outputs, renderer-version checks, and bounded file-inventory fingerprints. These manifests track rendered bytes and do
not define a separate ownership model for type, function, or global declarations. It hashes ordered project snapshots and
readonly filesystem metadata without reading complete generated files; `BackendSourceRpcService` decides when to reuse
or refresh headers and supplies the selected project revision and ABI widths. On open, it can also reuse a manifest at
an older revision when the trigger-maintained source-index summary reports zero pending or incomplete files and the
indexed per-file watermark covers that manifest revision. This uses bounded SQLite index reads and small marker files;
it avoids rebuilding the project metadata snapshot or scanning the generated tree. Missing, stale, incompatible, or
incomplete index state retains the existing repair path.
Default function output keeps one directory per function directly below `functions/` while the project has at most
1,000 functions. Only larger inventories enable the address-prefix hierarchy. The threshold uses the already-known
project function count and adds no project-wide path scan. During a function's next source publication, a singleton
legacy automatic assignment is moved to the new flat path; custom or shared file assignments remain intact.
Clean generated-source reads validate the current native artifact through the
durable sidecar before consulting the process-local cache. A cached handle is
therefore only a presentation optimization and cannot bypass a newer task
generation published by another backend process. Process-local source/type
overlays remain scoped to their owning backend session.
`GeneratedSourceTextBuilder` is now a compatibility re-export of the service
renderer. Selected-type, mixed-header, and grouped implementation publishers
construct bounded domain inputs and call `SourceMaterializationService`. The
service also owns the pure source-line transform used to map a standalone
function artifact into a grouped file after includes and namespace wrappers are
removed, plus bounded marker parsing and function-definition line matching.
Runtime retains file opening, physical path resolution, and RPC map adaptation;
for ordinary files the scanner anchors to the emitted definition, and for
grouped files it uses the selected member marker.
Local-variable/global/call symbol mapping and High-Pcode presentation DTO assembly plus broader tree,
function-artifact, and publication orchestration remain in runtime. Generated
identifiers preserve safe names and
encode invalid or keyword names injectively. Imported type and global-variable
declarations preserve their source names and sanitized namespace paths; stable
IDs remain in source markers and source-map entries instead of being appended
to ordinary declarations. Global references use the same imported spelling as
their declaration. Generated function scopes retain a separate reserved
namespace domain so class scopes cannot collide with type namespaces. Invalid
callable names, including class-scoped operators emitted as namespace
functions, are encoded into legal C++ identifiers. Function declarations use
the canonical project function name even when native output falls back to an
address-derived label,
including when a long native declaration wraps across lines;
when a snapshot contains only its generated address label, an existing native
semantic name is preserved. Without a recovered signature the renderer keeps
native ABI text while still correcting a known project name. Function headers
omit the decompiler's `default` label when it represents an unknown calling
convention, keeping declarations valid C++ while the native ABI model remains
responsible for call behavior.
Generated structure fields are emitted as direct members when their recovered
storage extent matches the member's natural target C++ size. Runtime supplies
the target pointer and wchar widths, and the type renderer resolves pointer, array, and
typedef extents when imported descriptors omit their size. Byte overlays remain
when that natural size cannot be determined or differs from the recovered
extent; anonymous unions are inferred from recovered field overlaps.
`GeneratedFunctionArtifactBuilder` turns a completed
decompilation into generated source and mapping values. Backend
`decompile_function` tasks persist only the native artifact and dependency rows
to `runtime.sqlite`. The `source_refresh` coordinator waits for its function
phase to settle, then admits one `regenerate_source_file` task for each distinct
physical file; a function task never writes its `.cpp` or `.h` file.
Queue publication and source-text RPC reads use the builder's `source_text`
mode: it creates the finalized C/C++ translation-unit text, ABI signature, and
global context needed by that source without materializing the High-Pcode graph
or source-navigation maps.
This keeps a large function's source publication working set proportional to
its generated text and required type/global context instead of retaining a
second copy of its debugger graph. Interactive High-Pcode and source-map RPCs
continue to request the complete artifact; source-only cache entries use a
separate key, and a persisted source-only presentation is rebuilt from retained
native input before a graph request can use it. Durable source-only reads copy
the source and signature directly rather than reconstructing graph DTO arrays
they do not consume.
Source-only presentations also retain a deduplicated list of the function's local type IDs and native spellings,
bounded to 8,192 roots per function. Grouped implementation publication uses those roots to load the owning headers and
type closure without reconstructing debugger locals or losing types that appear only in local declarations. Older
presentations can fall back to their retained High-Pcode local-variable list.
The builder resolves namespaced globals from the current function's bounded
varnode provenance as well as selectable markup nodes. When native C has a
global token without a markup node, it rewrites that token only if the name
maps to one global identity and no local varnode uses the same spelling; the
resolved global also contributes its assigned header dependency.
Address constants in `const` space are checked at their exact RAM offsets when
they fall inside a mapped memory region. They join the same batched indexed
symbol and data-object lookup, capped by its 128-address-range contract. A
persisted project symbol must exist there before the constant can become a
global reference; ordinary constants remain unchanged.
Function-scoped renames, local type bindings, and local symbol names are stored
in ordered maps shared across generated functions. The builder locates each
function's contiguous key-prefix range with `lower_bound`, so these lookups cost
O(log M + K) for M project entries and K entries owned by this function instead
of scanning unrelated functions on every source publication. This adds no
project-sized temporary index or persistent storage.
When a direct callee's indexed function snapshot has no explicit ABI signature,
source construction reuses a signature already recovered for that callee from
durable native output. This avoids emitting integer call results for a callee
whose recovered prototype returns a pointer. The enrichment reads only the
bounded direct-callee page and copies at most 256 cached signatures and 2 MiB
per generated function artifact; concurrent workers remain bounded by their
existing lane/report limits. It performs no project-wide scan and retains no
additional cache or persistent data.
Dependency-index backfill records function fingerprints and a compact materialization summary without queueing decompilation. On-demand source requests use the durable queue and promote a matching pending function task to interactive priority. Project-wide generation is started explicitly through the persistent task-queue coordinator.
An indexed mutation admits one `source_refresh` coordinator for its bounded
batch of semantic entity keys, direct include targets, function seeds, and
explicit file seeds. The coordinator reads function reverse-index pages of at
most 500 identities and waits for global `decompile_function` artifact tasks.
It then combines owner files, semantic file dependents, direct includers, and
explicit file seeds in one SQLite worklist. Each distinct physical file identity
gets one global `regenerate_source_file` task. Include edges still use their
dedicated reverse index, but include-only refresh follows the same coordinator
and file phase without decompiling functions. Mutations do not enumerate
dependents or uncovered project functions synchronously. If the dependency
registry is not initialized yet, the resumable backfill records current
function inputs without admitting decompilation. Requests with identical task
parameters reuse one stable row. A new project/input generation supersedes an
older run under that row. A function task completes when its native artifact
and dependency snapshot are committed; it never writes `.h` or `.cpp` files.
File tasks render one current physical file and replace its complete semantic
and direct-include snapshots. The coordinator starts file publication only
after required function tasks settle. Failed file identities remain in the
worklist for retry; retries coalesce already completed same-generation file
tasks and restart only failed ones. Pending publications are recovered from
the indexed `pending` file rows in bounded pages. Background recovery keeps up
to the configured lane concurrency in flight instead of waiting for each
function before queuing the next.
`SourceMappingService` owns source-map DTO assembly and delegates type-declaration
cursor range selection to `SourceMaterializationService` over its typed map
entries. `SourceResolutionService` owns path validation, function/global
resolution, and instruction-address resolution, while adapting the selected
type entry to its existing RPC shape. `GeneratedSourceTreeService`
owns staged generated-file publication and stale-path reconciliation. Workspace-open tree requests publish shared headers and
bounded inventory only; they do not schedule function decompilation. The
explicit coordinator admits missing or stale internal functions in bounded
pages. The `source_refresh` coordinator waits for all required function artifact
tasks, then queues one globally deduplicated `regenerate_source_file` task per
affected physical file. `decompile_function` itself never publishes generated
`.h` or `.cpp` files. A durable file-regeneration task may reuse a current native
artifact to rebuild missing or updated outputs without repeating native
decompilation. If a layout change exposes a function whose native source input
is missing, the file worker queues that function and retries the selected file
after its durable artifact is ready. A newer completed publication supersedes
an older in-flight render for the same path. Presentation schema upgrades also
rebuild from retained native input, so updated source rendering takes effect without rerunning native
decompilation. Header tasks obtain the shared project type metadata snapshot
before rendering so their include-cycle plan covers headers beyond the selected
file's local dependency closure. The snapshot is built or reused in the durable
worker lane and cached by project revision; user-facing RPC requests still only
admit bounded queue work. The status bar and Task Queue UI expose coordinator
progress and lifecycle.
GZF migration publishes the shared type and global headers before its RPC
completes, creates the stable `types`, `functions`, and `globals` roots, and
stages the project-local Patch SDK. It does not enable or queue function
decompilation. Project opening uses a compact indexed summary; users opt into
project-wide work with the persistent task-queue coordinator or request one
function interactively.
Default global shards emit one declaration per address-backed global storage
location while retaining each durable symbol identity for lookup. This also
collapses GZF's demangled primary symbol and decorated non-primary alias at the
same address. An explicit project data type wins first; primary and source
priority select among equally typed identities. Existing shard memberships are
normalized during header repair, and the global-header manifest schema changes
to republish files created by older renderers.
When rendering a selected shard, runtime omits global declarations whose exact
address is also a local function entry. It resolves only the addresses in that
shard through bounded batches of the indexed function-entry query, preventing
misclassified code/data overlaps from redeclaring a function while preserving
the original symbol records and identities in the project.
Types, globals, and functions share one generated-source file catalog and one
ordered membership relation. A header can contain declarations of any of those
entity kinds; a file's extension determines only whether it is a header or an
implementation. Cross-file type includes resolve through generic type-member
owners. Pointer and array declarations retain their canonical entity identity
in the shared file membership and source maps. Ghidra import seeds the fixed
native built-in descriptors through exact ID lookups and publishes their
`types/builtins.h` generic file membership before other headers, so
primitive aliases and their source-map targets are available to migrated
projects without enumerating the imported type catalog. GZF built-in integer,
floating-point, void, and undefined aliases that match those descriptors share their canonical
IDs during migration, so imported fields and globals include and navigate to
the single declaration in `types/builtins.h`. Distinct Ghidra built-ins remain
in their category-grouped headers.
Imported aggregate and alias type names keep their source spelling without an
identity-derived suffix. Their stable identities stay in marker comments,
generated-file bindings, and editor mappings. Type headers forward-declare
referenced aggregates before includes, order same-file
aliases and by-value dependencies, and model overlapping field ranges with
union storage. Unresolved, void-by-value, and flexible-array members use their
recorded byte extent as opaque storage so partial type recovery does not emit
invalid C++. Cross-header dependencies are indexed once per shared-header
publication pass; cyclic components retain a deterministic acyclic subset of
their real include edges, and only fields requiring a cut definition fall back
to byte storage. This keeps dependency scratch space proportional to headers
and dependency edges and avoids copying a whole cycle into each member header.
GZF function-definition aliases use a callable pointer declarator.
`SourceMutationCoordinator`
owns source edit validation, canonical write sequencing, and process-local
rename and local-type overlays. Function-scoped parameter and local edits
invalidate their affected function and rely on the durable mutation hook to queue
its source output, so the RPC does not wait while project-wide generation remains
an explicit user action. Native local source-map IDs use function scope
and HighSymbol storage identity: mapped storage includes size and first use,
while dynamic storage uses its first-use PC and DynamicHash. Function-scoped
body, signature, comment, and symbol edits
preserve cached artifacts for unrelated functions and invalidate the edited
function so its generated files can be refreshed without rebuilding unrelated
functions. Local type assignment persists the selected storage/type facts and
queues the edited function through the normal durable task lane. Broader
project/type mutations retain their dependency-indexed invalidation scope, and a canonical type edit queues
only the generated header bound to that type instead of invoking the full source-tree publisher or waiting for
materialization in the RPC. Type child edits use the owner identity returned by `source/resolveSymbol` to load one
descriptor rather than enumerating unrelated project types. `BackendService` retains
canonical query adaptation, decompiler scheduling, resource ownership, and the
lock-scoped callbacks consumed by these services.

Local declaration maps keep the identifier as a rename target and expose the
leading type/pointer tokens plus all trailing array or pointer-to-array
dimensions as type targets. Balanced suffix parsing preserves arbitrary
dimension counts and prevents a type replacement from leaving old extents in
the generated declaration.

Committed local-type bindings are visible to the durable decompilation worker,
and source presentation overlays are applied while the queue publisher rebuilds
the C artifact from saved native provenance. For selected stack arrays whose
native mapping has no first-use PC, the decompiler installs an address-tied
HighSymbol so indexed stores receive the selected element type and render the
corresponding conversion. Ordinary inferred stack locals keep the
recommendation path because distinct locals can reuse overlapping byte ranges
at different points. The expanded qsort fixture
checks array edits through `source/setSymbolType`, while the snapshot pointer
fixture verifies that an int8-selected local still gets a pointer cast at its
LOAD use.

For Listing and Global Search navigation, `BackendService` handles
`source/refreshEntity` for a function directly: it resolves one analyzed
function and queues the `source_refresh` impact coordinator, which refreshes the
function artifact and its current owner files. Listing and deferred-source opens
set `ensureOnly`; the backend checks only the selected `.cpp` path and preserves
an already published file instead of invalidating or duplicating its task.
Direct `decompile_function` queue requests write only native artifacts and their
dependency snapshots. The coordinator regenerates the function's `.h` and
`.cpp` once after the function phase settles. An identical source request joins
the stable coordinator; a new input revision or event-gated mutation advances
its execution run. Non-function source edits retain their request/response
contract through `SourceMutationCoordinator`, while derived dependent refreshes
use the common impact coordinator.

The project-wide dependency backfill indexes internal functions in bounded keyset pages and records current input identity. It never queues decompilation. The VS Code status bar and Command Palette explicitly start the stable `source_refresh(scope=all_functions)` task when the indexed summary finds missing or stale artifacts. That coordinator admits at most 2,000 parentless `decompile_function` tasks per page and waits for their completion before advancing. It retains only one page of identities at a time. After all required function artifacts settle, it stages each current owner file once and regenerates unique `.h`/`.cpp` files in pages of at most 1,000. Failed or cancelled function work does not block later discovery, but files that require a missing artifact are not published as current. The coordinator reports partial completion, and a retry preserves failed file identities while coalescing completed same-generation file tasks. Pause, resume, stop, and restart apply to the same stable coordinator entity. `source/tree` only publishes and inventories generated files; it does not schedule project-wide function work. Direct function reads still queue artifact work through the same durable lane at interactive priority.

Namespace rename uses `plan_namespace_rename_refresh` to validate emitted identifier spelling and build stable namespace dependency seeds from a revision-pinned runtime provider context. The provider resolves at most 4,096 namespace identities through the current-path index and attaches dependency-coverage evidence; the service adds the selected physical header seed. `ProjectSession` now validates the plan revision and seed vocabulary, then commits the event and those bounded seeds without enumerating the namespace subtree itself. RPC retains selected-header/map membership checks, response adaptation, and optimistic-conflict retry orchestration; on retry it asks the service for a fresh plan after confirming the namespace and file identities. Unchanged renames skip the subtree query. Structure-method grouping also delegates relative header path validation and normalization to `StructureMethodPlanner`; runtime RPC keeps only the canonical filesystem containment check needed to reject symlink escapes before changing ownership.

## Navigation

- [`type_rendering.cppm`](type_rendering.cppm) re-exports the implementation in
  [`services/source_materialization/src/type_rendering.cppm`](../../../../services/source_materialization/src/type_rendering.cppm), which maps canonical type kinds to
  frontend spellings and renders pointer/array names and C++ declarators through
  a caller-provided type lookup. Generated declarations keep imported type,
  namespace, and global-variable spellings when they are valid C++ identifiers;
  stable project IDs remain in source markers and mapping entries instead of
  being appended to ordinary names. Invalid identifiers still use a reversible
  encoded spelling, and anonymous GZF function-signature aliases retain an
  identity-derived name because the archive provides no distinct declaration
  name for them.
- [`generated_global_symbol.cppm`](generated_global_symbol.cppm) and
  [`generated_function_artifact.cppm`](generated_function_artifact.cppm) hold
  stable source and mapping snapshots used by tree, map, and symbol-resolution
  views.
- [`generated_source_repository.cppm`](generated_source_repository.cppm) owns
  cached artifacts, derived global-symbol snapshots, stable function source
  paths, the versioned function-completion manifest, and remaining generated-tree
  write and cleanup operations. Primary function-file publication and MASM
  companion/data-section writes now use the runtime
  [`GeneratedSourceFilePublisher`](../../../source_materialization/file_publisher.cppm).
  Artifact and global-symbol
  views carry shared budget leases through immutable handles, so LRU eviction
  and invalidation remove only the repository's reference while active readers
  keep both bytes and accounting alive. The composing RPC service serializes
  repository access under its request/state locks.
- [`project_metadata.cppm`](project_metadata.cppm) owns the revision-keyed source catalog snapshot, bounded SQLite
  paging for source types and globals, derived type-name and generated-owner indexes plus selected string-global
  addresses, approximate heap accounting, and its
  single-entry 256 MiB cache. It never retains a project query or reads the filesystem; `BackendSourceRpcService`
  supplies the pinned query plus current project/session identity and keeps request orchestration.
- [`text_builder.cppm`](text_builder.cppm) re-exports the implementation in
  [`services/source_materialization/src/text_builder.cppm`](../../../../services/source_materialization/src/text_builder.cppm), which owns deterministic type-declaration and
  C++ declaration text generation for types and globals. Adjacent nested global namespaces retain
  their common open parent scopes. Its context borrows generic file-membership
  records and type-resolution/rendering callbacks for one synchronous call;
  the builder owns no project, cache, or filesystem state.
- [`function_artifact_builder.cppm`](function_artifact_builder.cppm) converts
  one completed native decompilation into generated C text, High P-Code values
  and operations, instruction/source mappings, and editable symbol entries.
  Its context borrows query snapshots and process-local name/type overlays; the
  builder does not queue decompilation or own artifact-cache lifetime. Local
  type overlays replace the generated declaration declarator after a stable
  local ID has been resolved, preserving its initializer. Local declaration
  tokens receive the same source-map ID as their P-Code uses so F2 and context
  actions work on the declaration line as well; every local array extent is a
  type-edit range, and retyping replaces the complete prior array declarator.
  The builder supplies local declaration candidates, emitted parameter/local
  type spellings, markup nodes, and effective varnode types to the materialization
  service. The service follows markup parents and resolves exact field-token
  ranges through typed varnodes, then runtime adapts typed ranges into the
  existing RPC artifact schema. High-Pcode SSA labels, reverse use lists,
  operation categories, and display expressions are projected by the
  materialization service into compact typed ranges; this builder still resolves
  symbol/type/register metadata and serializes the High-Pcode RPC DTOs.
- [`mutations.cppm`](mutations.cppm) owns source edit validation and applies
  type, bit-field, enum, comment, rename, and refresh operations. Canonical
  updates commit through `ProjectFacade`; short-lived callbacks preserve model
  refresh, type-impact response, generated-artifact, and cache-invalidation
  ordering under the backend request lock.

Global rename and global type-overlay edits now request a single service-planned
refresh containing the requested/canonical symbol dependency seeds and the
current generated declaration owner. Runtime admits those seeds together to the
durable coordinator and invalidates only the selected dependent function caches.
- [`mapping.cppm`](mapping.cppm) assembles source-map DTOs for generated files
  containing global, type, and function declarations. It receives canonical query spans and narrow
  callbacks for type/function rendering and cached global entries. Type declaration
  ranges are built from the exact current generated header bytes on disk under a
  16 MiB read cap, so editor cursor coordinates do not silently use a regenerated
  preview with different line layout or declaration text.
- [`resolution.cppm`](resolution.cppm) owns cursor-to-symbol and static
  instruction-to-generated-source resolution. It borrows project/function
  snapshots and uses callbacks for source maps, type rendering, and decompiler
  artifacts; type cursor resolution selects the current canonical query after
  edits even while Listing retains its earlier pin, while address resolution
  continues to use the request-pinned function view. The backend still owns
  those resources and the request lock.
- [`tree.cppm`](tree.cppm) owns generated tree reconciliation policy, async
  generation status, and editor inventory DTOs. Runtime's project-scoped
  generated-artifact provider owns safe directory creation, file checks,
  publication, and stale traversal/removal behind relative paths.
  `BackendService` supplies the canonical query and generated-artifact callbacks
  while retaining background scheduling and cache ownership. Missing function
  files are routed through the durable decompilation task publisher, so a returned
  completed task means its `.cpp` and `.h` already exist on disk; type/global
  headers and the source-tree manifest remain part of the enclosing tree pass.
- [`artifact_change_set.cppm`](artifact_change_set.cppm) owns changed, removed,
  and invalidated path values plus source/canonical revisions returned to RPC
  callers.
- Parent package: [`runtime/rpc/service`](../README.md).
- RPC build file set: [`runtime/rpc/CMakeLists.txt`](../../CMakeLists.txt).
- Backend composition and query adapter:
  [`runtime/rpc/backend_service.cppm`](../../backend_service.cppm).
- Type layout and generated-source integration tests:
  [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../../tests/integration/backend_service_integration_tests.cppm).
- Direct protocol and algorithm tests:
  [`runtime/rpc/tests/rpc_tests.cppm`](../../tests/unit/rpc_tests.cppm).

## Ownership and dependencies

`TypeRendering` is stateless. Its recursive operations borrow a resolver callback
for the duration of a call, retain no descriptors, and break cycles by stable
type identity. It also parses bounded generated-C prototype parameter lists,
respecting nested commas and preserving pointer-to-array declarators for transient
callee-signature recovery. `GeneratedSourceRepository` stores immutable artifact values and the
derived global-symbol map under the shared cache budget, defines address-stable function file paths, owns
temporary-file publication and permission transitions, and validates a
source-versioned manifest before reusing files from a prior editor session. It
does not query project state or produce source text. Artifacts above the 96 MiB
retained-category ceiling can still be published through the non-retained
transient category up to its 128 MiB aggregate cap; their leases last only while
active handles retain them, and they never enter the LRU. The process-wide
resident ceiling remains 512 MiB. `GeneratedSourceTreeService` owns ordered
type/global/function publication and stale-file cleanup. Native
decompilation runs outside the backend RPC request lock in low-priority batches;
the backend briefly reacquires that lock to publish each completed artifact.
`SourceResolutionService` resolves source cursors and instruction addresses from
those generated views without owning project state.

The process-local generated-global overlay keeps a three-byte substring index
with at most 4 million postings and a 32 MiB auxiliary-index cap. Its symbol map
and index share a 64 MiB category in the process-wide 256 MiB cache ledger. Text
queries of three or more bytes probe the rarest trigram and verify at most 50,000
candidates; one- and two-byte queries scan the cached declarations only when the
complete set is at most 50,000 entries. If an index or candidate bound is exceeded,
global search reports an incomplete derived overlay while its SQLite-backed
canonical result remains available. These bounds keep the retained and query-time
working sets independent of the full project symbol count.

The primitive header also carries a generated `code` function-type alias for the
decompiler's unprototyped indirect-call spelling. This keeps recovered expressions
such as `(**(code **)slot)()` valid C++ and preserves the full 64-bit Windows x64
return register for either integer or pointer results.

## Build and tests

The source modules are registered in the RPC CMake module file set. Run
`build.bat rpc --test` from the repository root to compile the modules with the
backend and run generated-layout, source-map, source-resolution, cache-ownership,
and non-blocking source-generation coverage. The generated-source integration test
verifies that tree requests return promptly, other RPCs remain responsive, files
materialize incrementally, and a completed manifest is reused.
