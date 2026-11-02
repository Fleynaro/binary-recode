# Generated Source Support

This package contains values and collaborators shared by generated-source
production and source-map consumers. `GeneratedSourceRepository` owns the
process-local function-artifact cache, a source-versioned on-disk completion
manifest, its derived global-symbol snapshot, stable function-path rules,
temporary-file publication, permission restoration, and explicit generated-root cleanup. Normal project close releases
process-local state but preserves durable function source files for later workspace reopen.
Default function output keeps one directory per function directly below `functions/` while the project has at most
1,000 functions. Only larger inventories enable the address-prefix hierarchy. The threshold uses the already-known
project function count and adds no project-wide path scan. During a function's next source publication, a singleton
legacy automatic assignment is moved to the new flat path; custom or shared file assignments remain intact.
Clean generated-source reads validate the current native artifact through the
durable sidecar before consulting the process-local cache. A cached handle is
therefore only a presentation optimization and cannot bypass a newer task
generation published by another backend process. Process-local source/type
overlays remain scoped to their owning backend session.
`GeneratedSourceTextBuilder` owns type, global, and
function-header rendering. Generated identifiers preserve safe names and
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
storage extent matches the member type's declared size. Byte overlays remain
only for size mismatches; anonymous unions remain for recovered field overlaps
and union types.
`GeneratedFunctionArtifactBuilder` turns a completed
decompilation into generated source and mapping values. Backend
`decompile_function` tasks keep their queue row running after the native artifact
and dependency rows are committed to `runtime.sqlite`; the source callback then
writes the matching function `.cpp` and `.h` files before task completion.
Function-scoped renames, local type bindings, and local symbol names are stored
in ordered maps shared across generated functions. The builder locates each
function's contiguous key-prefix range with `lower_bound`, so these lookups cost
O(log M + K) for M project entries and K entries owned by this function instead
of scanning unrelated functions on every source publication. This adds no
project-sized temporary index or persistent storage.
Dependency-index backfill records function fingerprints and a compact materialization summary without queueing decompilation. On-demand source requests use the durable queue and promote a matching pending function task to interactive priority. Project-wide generation is started explicitly through the persistent task-queue coordinator.
An indexed entity mutation first admits one durable `dependency_fanout` task per
changed dependency key; the worker walks reverse-index pages of at most 500
function IDs and atomically admits each page plus its continuation. Mutations do
not enumerate dependents or uncovered project functions synchronously. If the
dependency registry is not initialized yet, the resumable backfill records
current function inputs without admitting decompilation. Requests with identical
task parameters reuse one stable task row. Changed project/global inputs create
a new execution run under that row; an older active run is fenced and releases
the task for its newest input when it settles. Missing files for an already-
current SQLite generation are repaired by a durable publication task that can
reuse saved native builder input without rerunning the decompiler. If a queued
task fails to publish either output, the queue retries it and does not report it
as completed. Background recovery keeps up to the configured lane concurrency
in flight instead of waiting for each function before queuing the next.
`SourceMappingService` owns source-map DTO assembly, `SourceResolutionService`
owns editor cursor and instruction-address resolution, and
`GeneratedSourceTreeService` owns staged generated-file publication and stale-
path reconciliation. Workspace-open tree requests publish shared headers and
bounded inventory only; they do not schedule function decompilation. The
explicit coordinator admits missing or stale internal functions in bounded
pages, and each function task publishes its `.cpp` and `.h` files before
completion. The status bar and Task Queue UI expose the coordinator's progress
and lifecycle.
When a current SQLite generation already has reusable native builder input, a
durable publication task reconstructs missing `.cpp` or `.h` outputs from that
input without repeating native decompilation. Presentation schema upgrades also
rebuild from retained native input, so updated source rendering takes effect
without rerunning native decompilation.
GZF migration publishes the shared type and global headers before its RPC
completes, creates the stable `types`, `functions`, and `globals` roots, and
stages the project-local Patch SDK. It does not enable or queue function
decompilation. Project opening uses a compact indexed summary; users opt into
project-wide work with the persistent task-queue coordinator or request one
function interactively.
Each datatype binding renders to its own category-preserving header; a shared
identity-to-header index keeps cross-type include resolution bounded as the type
catalog grows. Pointer and array wrapper headers document their canonical type
identity so every imported type-file navigation path resolves to a real file.
Migration seeds the fixed native primitive descriptors through exact ID lookups
and publishes their `types/primitives.h` binding before shared headers, so
primitive aliases and their source-map targets are available to migrated
projects without enumerating the imported type catalog.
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
project/type mutations retain their dependency-indexed invalidation scope, and a canonical type edit republishes
only the generated header bound to that type instead of invoking the full source-tree publisher. `BackendService` retains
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
function, queues its durable `decompile_function` task, and returns invalidation
paths without waiting. Listing and deferred-source opens set `ensureOnly`; the
backend checks only the selected `.cpp` path and preserves an already published
file instead of invalidating or duplicating its task. The queue publishes that
function's `.cpp` and `.h` before task completion. Dependency backfill and direct
source requests use the `decompile_function` task kind; indexed mutation
refreshes use the preceding durable fan-out chain to queue only dependent
functions. An identical source request joins the stable task; a new input
revision or event-gated mutation advances its execution run. Non-function refreshes continue through
`SourceMutationCoordinator`.

The project-wide dependency backfill indexes internal functions in bounded keyset pages and records current input identity. It never queues decompilation. The VS Code status bar and Command Palette explicitly start the stable `decompile_all_functions` task when the indexed summary finds missing or stale artifacts. That coordinator admits at most 2,000 `decompile_function` child tasks per page and waits for their completion before advancing. It retains only one page of identities at a time. Failed or cancelled children do not stop later pages; after the full scan, the parent reports any functions that still lack current source. Pause, resume, stop, and restart apply to the same stable task entity; restart selects missing or stale functions and retries their terminal child tasks. A task hash includes its handler kind and canonical explicit parameters, while project revision, fingerprints, cursor, and other mutable execution inputs are stored per run and do not change logical task identity. `source/tree` only publishes and inventories generated files; it does not schedule project-wide function work. Opening an individual function still queues that function through the same durable lane at interactive priority.

## Navigation

- [`type_rendering.cppm`](type_rendering.cppm) maps canonical type kinds to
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
  paths, the versioned function-completion manifest, generated-file write and
  permission helpers, and generated-root cleanup. Artifact and global-symbol
  views carry shared budget leases through immutable handles, so LRU eviction
  and invalidation remove only the repository's reference while active readers
  keep both bytes and accounting alive. The composing RPC service serializes
  repository access under its request/state locks.
- [`text_builder.cppm`](text_builder.cppm) owns deterministic type-header and
  global-header C++ text generation. Its context borrows canonical type-file
  bindings and type-resolution/rendering callbacks for one synchronous call;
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
- [`mutations.cppm`](mutations.cppm) owns source edit validation and applies
  type, bit-field, enum, comment, rename, and refresh operations. Canonical
  updates commit through `ProjectFacade`; short-lived callbacks preserve model
  refresh, type-impact response, generated-artifact, and cache-invalidation
  ordering under the backend request lock.
- [`mapping.cppm`](mapping.cppm) assembles source-map DTOs for generated global,
  type, and function documents. It receives canonical query spans and narrow
  callbacks for type/function rendering and cached global entries.
- [`resolution.cppm`](resolution.cppm) owns cursor-to-symbol and static
  instruction-to-generated-source resolution. It borrows project/function
  snapshots and uses callbacks for source maps, type rendering, and decompiler
  artifacts; type cursor resolution selects the current canonical query after
  edits even while Listing retains its earlier pin, while address resolution
  continues to use the request-pinned function view. The backend still owns
  those resources and the request lock.
- [`tree.cppm`](tree.cppm) owns generated tree file publication, stale path
  reconciliation, async generation status, and editor inventory DTOs.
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
does not query project state or produce source text. `GeneratedSourceTreeService`
owns ordered type/global/function publication and stale-file cleanup. Native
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
