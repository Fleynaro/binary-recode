# Runtime Source Materialization Providers

This module implements the runtime side of the source-materialization service
boundary. It resolves bounded, revision-pinned project facts through the
existing project query and dependency index, then delegates deterministic file
rendering to `ISourceMaterializationService`. It has no JSON-RPC DTOs and does
not own canonical project mutations or task scheduling.

## Contents and navigation

- Parent runtime: [runtime README](../README.md), [runtime module build
  configuration](../CMakeLists.txt), and [runtime tests](../tests/README.md).
- Child directories: none.
- [`providers.cppm`](providers.cppm) defines
  `ProjectSourceMaterializationInputProvider`, the
  `source_map_signature_type_closure` query used for function declaration maps,
  plus the request-scoped provider factories exposed through `ProjectFacade`.
  It also defines `ProjectSourceMaterializationQueryProvider`, the runtime query adapter used by
  function and PE data-section MASM capture. The adapter streams validated
  Listing pages to a callback and owns reference-page capture, so RPC does not
  own those query loops or retain whole Listing/reference collections. Source
  map identity, generated-file membership, function snapshot, namespace, and
  bounded type-descriptor reads also pass through this adapter.
  Structure-method candidate capture now runs through the same provider: it
  pages the indexed type-use relation, fences all pages to the pinned project
  revision and consistent coverage, then hydrates candidate signatures and
  their first-parameter type descriptors in bounded batches. The RPC handler
  keeps selection/rendering and mutation sequencing, while it no longer owns
  the entity-query loop for this workflow.
Implicit generated-document maps select function identities from the selected
file's persisted membership and load snapshots in batches of at most 64. For a
`.cpp` request filtered to source lines, the runtime reads only the indexed file
summary, streams the file through the bounded service marker scanner, validates
the selected function IDs through one set-oriented membership query, and loads
only functions whose marker blocks contain those lines. The scan is capped at
16 MiB, 250,000 lines, 128 requested lines, and 128 selected functions. An
unfiltered document map still has a 512-function cap until full source-map
pagination is implemented. The RPC map path no longer falls back to the
project-wide function snapshot list.
  `ProjectSourceMaterializationFileIndexProvider` owns the SQLite source-file
  generation operations used by publication: current-state lookup, pending
  generation preparation, committed snapshot replacement, and index removal.
  Its `publish_materialized_file` operation coordinates the bounded write
  transaction: it serializes one path, rejects a superseded generation, marks
  the source pending, atomically writes the file, then commits dependencies and
  source-map rows at the prepared generation. It passes the committed generation
  separately into the SQLite index, avoiding a copy of up to 250,000 map entries
  just to update per-entry generation fields that are not stored. The facade
  exposes this operation to RPC. After optional MASM companion publication,
  `ProjectFacade::complete_materialized_source_file_publication` checks prior-path
  owners, removes unowned old C++/MASM outputs through the runtime publisher, and
  admits the bounded direct-include refresh. MASM capture/render coordination remains
  higher-level task behavior.
  `GeneratedSourceFileReader` and `ProjectGeneratedArtifactProvider` also live
  in this runtime provider module. The reader owns bounded, symlink-rejecting
  file reads/scans; the artifact provider resolves only paths relative to the
  selected project's `recode/` root and coordinates directory creation,
  existence checks, publication, removal, and filtered stale cleanup.
  The service's cursor operation uses runtime access to read at most 64 indexed
  candidates for the selected physical file and generation, then applies the
  service's most-specific-range policy. The runtime reads indexed payload slices
  instead of decoding the complete map. Ordinal source-map pages are capped at
  256 entries and carry source generation/digest plus an exclusive continuation
  ordinal; the service also owns that page call boundary.
- [`file_publisher.cppm`](file_publisher.cppm) provides atomic generated-file
  publication and single-file removal primitives to runtime-owned materialization adapters.
  It serializes writes through a fixed 128-stripe path mutex table plus a
  Windows named mutex keyed by normalized destination path, with a 1-second
  acquisition bound and no per-artifact lock files. It writes to a
  sibling `.tmp` file, skips replacement when existing bytes match, and makes
  published files read-only. Comparisons use two 64 KiB buffers (128 KiB per
  active comparison); concurrent memory follows active publisher calls and
  does not grow with project size. Stream producers write directly to the
  temporary file and do not retain a second complete artifact in RAM. Temporary
  disk use is one candidate artifact per active writer until rename or cleanup.
  It emits `source.runtime.file.publish` spans with output size, change status,
  retry count, failure stage, and elapsed time, plus required structured error
  logs for failed writes. A span attribute records cross-process lock wait time.
  Stale-tree traversal and project-root validation belong to
  `ProjectGeneratedArtifactProvider` in `providers.cppm`; this writer module
  remains the atomic I/O mechanism used by that provider and the indexed
  source-file publication path.
- The provider consumes the backend-independent contract in
  [`core/contracts/source_materialization.cppm`](../../core/contracts/source_materialization.cppm)
  and calls the pure service in
  [`services/source_materialization/src/cpp/materialization_service.cppm`](../../services/source_materialization/src/cpp/materialization_service.cppm).
- The RPC adapters call this runtime module from
  [`runtime/rpc/backend_source_rpc_function_artifacts.cppm`](../rpc/backend_source_rpc_function_artifacts.cppm).
  Other source RPC metadata and file orchestration remains under
  [`runtime/rpc/service/source`](../rpc/service/source/README.md) and is still
  scheduled for extraction.

## Provider behavior and limits

For implementation files, dependency snapshots are read in batches of at most
500 function identities. Exact memory-region dependency addresses are
deduplicated and capped at 16,384 before indexed data/label lookups. The
provider does not enumerate the symbol catalog. Signature-map type closure uses
batches of 400 IDs and caps the distinct closure at 4,096 types. Both paths
check cancellation between batches, pin reads to the request revision where
applicable, and emit bounded telemetry counts instead of source payloads.
Header inputs do not load function-body dependencies.

Generated-header source maps resolve descriptor batches (up to the shared
400-identity query cap) through `ProjectSourceMaterializationQueryProvider`;
single-record compatibility lookups also stay in this adapter. Each batch emits
a span with requested/result counts and failure stage. The service continues to
own the 50,000-identity dependency walk and validates returned identities before
using them. This keeps SQLite reads out of the RPC mapping helper while allowing
the existing metadata cache to supply already-loaded descriptors without a
database query.

The same adapter owns bounded path/identity lookups for generated-file layouts,
selected function snapshots, namespace mappings, and exact global type ranges.
Implicit generated-document selection is scoped to the selected physical file,
with a 512-function request cap and 64-identity query batches. The source-map
RPC keeps query pinning, file-byte admission, on-demand publication, line
alignment, and the established JSON response conversion.

Address-to-function candidate selection and function-to-generated-file ownership
used by source resolution also pass through this runtime adapter. It records the
address space and bounded candidate count in provider spans; resolution still
owns the editor-facing candidate priority and JSON response policy.

Incoming-reference fallback for source-location moves is also coordinated here:
`function_users_from_reference_targets` reads exact target-reference pages in
64-row pages and 512-target batches, deduplicates source addresses, then resolves
function owners in 512-address batches. The call caps both targets and examined
reference rows at 50,000, rejects incomplete or inconsistent page snapshots, and
emits counters for page and owner-query work. Its indexed cost is proportional to
the selected target references and returned source addresses; it does not scan
unrelated functions or references. RPC now adapts this provider result to the
existing error and response contract instead of owning the page loop.

Source mutation helpers use the same adapter for selected data-type descriptors,
function/global identities, generated-file owners, current namespace paths, and
per-entity modification timestamps. The RPC module still owns mutation validation
and event/task decisions, but it no longer issues those indexed entity queries
directly. These reads are scoped to the identities in the mutation and use the
project query's existing primary-key, membership, namespace-path, or recent-event
indexes.

Type metadata's generated-file owner capture also uses
`generated_source_files_for_types`: it resolves declaration ownership in
bounded membership batches, deduplicates physical files, hydrates each owner
once, splits only batches rejected by the existing 50,000-member file hydration
limit, and returns stable path/identity order. The provider rejects empty or
over-limit type identity requests and emits requested identity, owner batch,
distinct file, result, and failure telemetry. Its work follows the requested
type IDs and their indexed file owners; it does not enumerate unrelated project
files.

The RPC project-metadata snapshot adapter now routes its revision checks,
bounded project-model enumeration pages, indexed data-symbol classification
pages, exact-address data-object reads, and type-descriptor hydration through
this runtime query provider. The snapshot cache and the policy deciding which
metadata families to build still reside in RPC; this change removes direct
`IProjectQuery` method calls from that metadata module, but does not yet move
the cache or broad-snapshot policy into the materialization service.

The source-mutation adapter also routes selected function, symbol, type,
namespace, and revision reads through the same runtime query provider after it
pins a project snapshot. Snapshot acquisition and the mutation's validation,
canonical commit, invalidation, and refresh/task decisions remain in the RPC
service and are still part of the extraction plan.

Structure-method grouping now uses the provider for its selected structure,
candidate function/type batches, existing generated-file owner/path membership,
revision fence, and post-commit file reads. The RPC handler retains orchestration,
lock/commit timing, and wire diagnostics while project entity lookup stays behind
the runtime adapter.

Structure grouping and project-header repair also remove stale generated files
through this provider. Single-file removal emits
`source.runtime.artifact.remove` with the relative path, duration, and whether a
file was removed or was already absent.

Generated C++ publication, function-source ownership publication, source-file
regeneration, MASM companion regeneration, and standalone MASM data-section
capture now route project-revision fences through the same provider as their
other selected project reads. RPC still acquires a live or pinned project query
from the facade to establish snapshot lifetime; the indexed revision read itself
is behind the provider.

The RPC type catalog/CRUD/impact adapter now obtains descriptor pages, type
names, indexed type-reference owners, generated-file ownership, and entity
timestamps through the runtime provider. Type-dependent lookups emit a bounded
span with owner kind, cursor/limit, selected row count, and failure stage.

Listing RPC reference and function-owner callbacks now call the runtime provider
for bounded source/target pages, batched source/target references, control-flow
pages, address-to-instruction lookup, and containing-function candidates. The
provider spans record page/address counts, limits, result counts, and failures;
the listing service still owns row decoration and response formatting.

Type-change refresh planning also uses this provider boundary: runtime resolves
the type identity and its current generated declaration owner through indexed
queries and emits `source.provider.data_type_refresh_context`; the facade adds
the O(1) dependency-index coverage summary. The
materialization service turns that context into semantic and physical-file
seeds; `ProjectFacade::enqueue_source_materialization_refresh_plan` performs
bounded seed validation, dependency-kind translation, and durable queue
admission. RPC supplies the queue priority, restart and overlay policy plus
selected cache-invalidation callback, but no longer builds runtime dependency
keys itself. The context includes a prior indexed owner even when the type descriptor is
already deleted, preserving old-header refresh. The queue still owns dependency
expansion, bounded admission, and invalidation of partial/unknown coverage.

Global generated-file owner fallback is also runtime-owned: it checks the
requested typed global ID first, then its caller-resolved canonical alias, and
returns the selected owner/member identity from bounded indexed lookups. The
`source.provider.generated_global_file_owner` span records requested/canonical
identity sizes and the selected outcome; RPC retains alias selection policy and
response construction.

MASM function Listing capture accepts at most 25,000 instructions and 2 MiB of
instruction bytes per file. It retains one query page (up to the shared 512-row
cap) at a time, validates page sequence and every instruction's address, length,
and bytes, then invokes the consumer before releasing that page. Its span records
function, range, page, instruction, and byte counts. MASM reference capture
accepts at most 25,000 source addresses, reads addresses in batches of 64 and
pages at most 64 references per address, caps the returned working set at 8,192
references total and 256 per source address, and retains no project-wide
reference index. Its span records requested and unique address counts, page and
reference counts, and distinct target-entity count. Invalid pages or exceeded
bounds return typed diagnostics before rendering proceeds.

Standalone MASM data-section capture also streams selected DataObject roots
through `capture_masm_data_objects`: it keeps one 512-root indexed page alive at
a time, validates section containment and monotonic cursor progress, caps the
capture at 131,072 roots, clamps annotation extents to the section boundary, and
reports page, clipped-root, and total-root counts. The RPC callback converts
each validated root to the service's MASM input and truncates comments before
retaining them. `capture_masm_section_symbols` reads data/label symbols in the
same section through indexed pages of at most 512 rows, validates page shape and
cursor progress, applies the same 131,072-row cap, and returns sorted unique
symbol identities with page/count telemetry. It also retains bounded names and
identities for import-source data symbols named `__imp_<API>`. Section rendering
uses these facts to annotate and group each original-width IAT byte sequence
without changing its bytes or adding linker declarations. RPC no longer owns
either database cursor loop. `capture_masm_references_in_range` streams an inclusive
address range through bounded keyset pages (up to 8,192 rows, with smaller pages
available for tight working sets), checks range/order/cursor integrity, honors
cancellation, and stops after 1,048,576 examined rows. `has_masm_references_in_range`
uses a single indexed row to answer an existence probe. The capture operation invokes a caller
for each row without retaining query pages or a whole reference result; the RPC
adapter keeps only service-policy-selected compact candidates, capped at
262,144. MASM type capture supplies initial symbol/object/function-signature IDs
to the service `TypeDependencyClosure`; its batch callback reads through this
provider, while the service owns deduplication, recursive traversal, the
16,384-descriptor budget, and cancellation.

MASM file-member selection is strict: every selected definition ID must resolve
to a function snapshot. Reference IDs use a separate bounded batch operation
that returns only function snapshots, because the reference set legitimately
contains global and symbol identities as well. These distinct contracts prevent
mixed reference targets from being mistaken for missing source definitions.

`ProjectSourceMaterializationQueryProvider` uses the backend-independent
`ISourceMaterializationRuntimeAccess` port implemented by `ProjectFacade` for
bounded project-memory, instruction-decode, and persisted ABI reads. It has no
dependency on the RPC module or concrete facade type. The two MASM RPC adapters
route indexed entity/reference reads through this runtime provider. Generated-
global recovery first queries selected typed `DataObject` roots for exact
missing-type addresses in batches of at most 128. This uses the indexed
address-to-data-object path and selected type-size lookup; current global names,
namespaces, and identities remain authoritative. If no typed root is available,
artifact-only recovery walks reverse-use pages in round-robin order across the
requested IDs. That fallback reads at most 128 distinct function artifacts and
parses at most 64 MiB cumulatively per request, using at most 16 identities per
dependency page. One serialized artifact and its parsed JSON are live at a time;
the existing durable-artifact decoder limits a single artifact to 512 MiB. At
most 500 requested IDs are retained, plus at most 8,000 candidate identities and
their page metadata. The round-robin order prevents one high-fanout global from
consuming the entire artifact budget before later globals are considered.
Remaining unresolved type facts and budget exhaustion are reported through
provider telemetry. Generated
C++ function/generated-file publication and MASM companion/data-section publication
use runtime filesystem providers. MASM RPC constructs a
`ProjectGeneratedArtifactProvider` with the active project root and supplies only
paths relative to `recode/`; the provider validates lexical traversal, rejects
symlinked roots/directories/leaves, enforces canonical containment, and delegates
atomic or streaming writes to `GeneratedSourceFilePublisher`. Its bounded
`regular_file_exists` check applies the same containment and symlink validation
before a caller treats an existing path as a managed-artifact collision; the
subsequent publication revalidates the path. Stale-file reconciliation also
accepts a `recode/`-relative directory, resolves it through the provider's
containment checks, and records an operation span before delegating traversal
and deletion. The provider can create generated directories through the same
path checks, and stale cleanup accepts a caller ownership predicate so reserved
generated shards can be removed without scanning unrelated user files. RPC no
longer constructs absolute MASM output paths or calls the low-level publisher
directly.

Namespace rename planning uses the same runtime-access port: `ProjectFacade`
pins one query snapshot, verifies the stable namespace identity against its
current path, and reads the bounded descendant identity page through the
SQLite current-path index. The materialization service combines those IDs with
the requested namespace spelling and selected header seed. `ProjectSession`
only validates the revision and typed seeds before commit, so subtree discovery
does not live in the RPC or project-session mutation path.
Generated-file inspection and
reads for source mapping go through `GeneratedSourceFileReader`, which rejects
symlinks, enforces a caller-provided byte budget, distinguishes a missing file
from an I/O failure, and emits spans with byte count and duration. Metadata-only
inspection checks existence and size without loading the generated contents;
`source/map` uses it for its on-demand publication check. Tree reconciliation
passes relative directories, active path identities, and the default-global
ownership predicate to `ProjectGeneratedArtifactProvider`; RPC no longer walks
the generated global directory or invokes the low-level publisher. Type/global
rendering and source-change decisions remain in RPC and are tracked in the
overall materialization roadmap.

Published generated headers now include the service's typed entity ranges in the
same `SourceMaterializedFile` commit as their bytes, digest, and generation. A
`source/map` request with `entryLimit` from 1 through 256 reads those entries
through the runtime's indexed ordinal-page provider and returns `mapPage` metadata
(`fileGeneration`, `projectRevision`, `contentDigest`, and optional `nextCursor`).
Pass `mapPage.nextCursor` as `entryAfterOrdinal` to continue. This page mode returns
only persisted typed entity ranges; its instruction, coverage, and High P-Code
arrays are empty. The existing default request still builds the full editor map,
including artifact-derived mappings, and its end-to-end paging/consumer contract
remains to be completed.

`ProjectFacade::source_materialization_input_provider` and
`ProjectFacade::source_materialization_file_index_provider` create the
request-scoped runtime providers for service input capture and durable source
file operations. RPC receives those providers through the facade and does not
obtain or call `SqliteDependencyIndex` directly. The provider implementations
remain runtime-owned and emit bounded diagnostics and telemetry. The unused
helper that accepted a concrete SQL index and assembled the service call has
been removed; callers invoke the injected service with the facade-created
provider.

Structure-method grouping captures selected member owners and prior generated
file layouts through `capture_structure_method_file_owners`. The runtime batches
indexed owner and file-identity reads at the query contract limits, rejects
duplicate or out-of-batch rows and missing layouts, and caps affected prior
files at 256 before returning a snapshot to the service planner. RPC retains the
revision preflight and ownership commit sequence; the provider owns the bounded
read orchestration and records batch/file counts in
`source.provider.structure_method_file_owners`.

## Dependencies, configuration, build, and tests

The module is registered in [`runtime/CMakeLists.txt`](../CMakeLists.txt) and
is compiled as part of `recode_runtime`. It depends on `ReCode::Core`, the
runtime decompilation-index module, and shared OpenTelemetry instrumentation.
The RPC target receives it transitively through
[`runtime/project/CMakeLists.txt`](../project/CMakeLists.txt), which links
`ReCode::Runtime`.

Build through the repository wrapper from the backend root:

```powershell
.\build.bat runtime --test
.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes
```

The runtime suite is registered in [`runtime/tests/CMakeLists.txt`](../tests/CMakeLists.txt).
The focused RPC integration cases verify generated MASM companions and
standalone MASM data sections, while the source-map case verifies the indexed
signature-type provider, confirms generated function maps no longer recover
ABI facts by reparsing published C++, and asserts that an implicit header map
loads only its indexed function membership. Provider bounds and cancellation
are enforced in runtime; direct fake-query provider tests remain follow-up
work as the provider surface expands.
