# Project Analysis Compatibility

This package isolates the legacy analyzer pipeline used by `ProjectSession`
while the native scheduler and legacy analyzer implementations coexist. It
owns the complete default analyzer profile, verifies its expected coverage,
repairs provider-bounded PE function bodies before promotion, and translates
legacy function and instruction facts plus pre-carving body/name proposals into
canonical event drafts when the project configuration enables promotion. A
successful complete profile also publishes its complete analyzer-owned
reference set with exact PE/Sleigh read-set provenance; partial profiles never
retire rows from that completed set.

## Navigation

- [`legacy_analysis_adapter.cppm`](legacy_analysis_adapter.cppm) runs one
  temporary legacy context, translates candidate bodies and names into
  independently supported shadow hypotheses, returns event drafts, and
  exposes a deterministic adapter for importing only current replayed legacy
  function snapshots. The importer preserves exact instruction bytes and
  explicitly skips unsupported address spaces or missing evidence.
- [`analysis_coordinator.cppm`](analysis_coordinator.cppm) owns run markers,
  snapshot construction, native scheduler execution, typed hypothesis and
  legacy result aggregation, and durable event commit callbacks.
- Parent project package: [`runtime/project`](../README.md).
- Project lifecycle and serialized event commit lane:
  [`project_session.cppm`](../project_session.cppm).
- Project policy and input values: [`project_config.cppm`](../project_config.cppm).
- Project module file set: [`runtime/project/CMakeLists.txt`](../CMakeLists.txt).
- Lifecycle, real-binary, replay, and analysis tests:
  [`runtime/project/tests/project_tests.cppm`](../tests/project_tests.cppm) and
  [`runtime/project/tests/project_migration_tests.cppm`](../tests/project_migration_tests.cppm).
- Legacy analyzer implementation: [`services/analyzers`](../../../services/analyzers/README.md).

## Ownership and invariants

`LegacyAnalysisAdapter` owns the temporary `AnalysisContext` and manager only
for the duration of `run`. It never appends to the event log or updates a
projection. `AnalysisCoordinator` owns run-marker ordering and merges the
legacy analyzer identities, scheduler commands, and scheduler hypothesis
proposals. It commits drafts through a callback into the session's serialized
commit lane. `ProjectSession`
retains lifecycle locking and service ownership. A user-selected option
profile bypasses the complete-default-profile count check; the default profile
must still execute 34 unique analyzers. Provider-bounded one-byte PE bodies are
rebuilt only when canonical promotion is enabled. The event IDs, `ram` address
space, block edge mapping, and `legacy-analyzer` provenance remain stable.
Analyzer-discovered references use a separate typed event and stable
producer/resource provenance so an empty successful full run withdraws only
its own prior rows, never listing flow or another resource's results.

When PDB Universal commits an imported procedure signature, the adapter maps
the supported CodeView spelling into the canonical `FunctionSignature` before
publishing its function event. It reuses the existing primitive IDs, including
the project's intentional `int4` and `uint8` aliases, and publishes stable
pointer descriptors for pointer arguments. A named pointee without available
layout is represented as an opaque zero-sized structure; unsupported by-value
spellings leave the whole prototype unpublished. Existing user-authored
prototypes take precedence. Parameter storage remains derived from the target
calling convention, because PDB procedure records provide types and convention
but not recovered project storage locations.

The pure conversion seam is exercised by the focused project unit test, and the
RPC report-generation integration verifies the three CRT import wrappers
against their PDB-backed signatures. The canonical query remains the source of
truth for decompiler prototype and type providers.

Before scheduler execution, `AnalysisCoordinator` captures one immutable
`IProjectQuery` snapshot and verifies its revision against the lifecycle
revision. Native analyzers and the legacy adapter then read functions,
instructions, semantic authority, and hypotheses from that same projected
revision. The memory and decoder providers are retained through shared
read-only interfaces while the project lane is released around analysis;
typed read-set validation checks the current query plus loaded artifact and
decoder identities before output can be merged.

Enabled adjacent/configured PDB inputs and explicitly configured data archives
are hashed into the compatibility read set. The adapter verifies a private
staged copy against the captured digest before use and removes that copy on all
exit paths. Publication-time validation rehashes the original runtime-only
managed location; file paths are not included in durable resource tokens.
Installed/default FID databases and other analyzer model/configuration files
are not captured yet.
When promotion is enabled, pre-carving proposals are published in the same
commit batch as compatibility facts. Candidate body identity omits the
discovered name and producer; separate name hypotheses require their exact body
candidate, while producer and recipe-version provenance live in independent
derivation recipes. Stable artifact-scoped candidate content keeps an unchanged
analysis rerun idempotent even as run-lifecycle events advance project history.
The versioned body payload stores half-open address ranges and the exact bytes
for each decoded instruction start; derivation provenance uses the SHA-256
digest of the resolved compiled SLA plus the PE machine without retaining a
machine-local path. Pinned hypothesis reads can enumerate candidates at an
exact entry or any address covered by their body intervals. Legacy function
queries and decompilation remain the selected authority until a later explicit
cut. Candidate-specific decompilation and exact source artifacts remain
pending. `LegacyAnalysisAdapter::candidate_events` provides a pure
proposal-to-event seam for deterministic tests without loading a PE or running
the legacy analyzer profile.

The project-open shadow importer consumes only the latest projection row per
live function entity; older FunctionStateChanged events stay historical and
are not imported as simultaneous body/name/prototype alternatives. A manifest
maps each representable source entity and each descriptor reachable from the
current signature through element, field, or nested function-signature edges
to deterministic hypothesis IDs and records every skip or unresolved type ID.
Prototype payloads preserve the complete ordered signature, comments, flags,
calling convention, compiler-spec identity, and ABI storage. The prototype has
the exact body candidate and each available return/parameter type hypothesis as
mandatory references. Missing descriptor rows remain explicitly marked as
unresolved and keep the migration manifest partial.

DataType hypotheses retain the complete current descriptor payload. The v4
importer walks element, field, and function-signature references iteratively so
shared or cyclic descriptor graphs terminate and each reachable row is mapped
once; absent nested IDs remain explicit in the manifest and keep its status
partial. The previous manifest's type map lets a later signature edit withdraw
only this importer's no-longer-reachable activations while preserving unrelated
support. These are descriptor-closure and lifecycle guarantees; source
descriptors are not treated as inferred structure layouts or resolved
prototypes. Projection replay tracks
function, listing, and DataType source sequences; a new row triggers a retry.
Reducer v4 upgrades v1/v2/v3 manifests and keeps immutable old claims queryable
as unsupported history. The importer supports `ram` bodies with complete
decoded-byte evidence.
The first body authority cut is recorded with the explicit user candidate selection.
The selected compatibility adapter uses one pinned candidate view for
`function_at`, `function_containing`, and `functions`; a unique supported body
can resolve even without a legacy function row, while ambiguous or unsupported
body partitions stay absent and candidate queries retain their explanations.
After the cut, the legacy analyzer adapter and primary loader publish body
proposals through hypothesis events. User `CreateFunction`, selection, rename,
and signature commands likewise use a hypothesis body proposal plus
`FunctionMetadataStateChanged`, whose projection merge preserves selected body
and CFG facts. Candidate creation requires exact instruction bytes from the
committed listing or retained supported body evidence and fails before commit
when any requested start has no bytes. Name, prototype, and type authority
remain legacy; other command/RPC writers and shadow retirement are still
pending. The focused command test covers history shape and reopen replay, but
loader/analyzer after-cut execution and all external RPC write paths do not yet
have dedicated after-cut integration tests.

Successful scheduler results contribute typed hypothesis events to the same
mixed project batch as compatibility facts and any completed legacy candidate
publication set. The coordinator consumes only a successful report:
cooperative cancellation, analyzer failure, a thrown task exception, or a
result revision mismatch returns before accumulated result proposals are
published. The start marker remains a separate lifecycle event.

## Dependencies and validation

The module depends on core event contracts, project configuration, OpenTelemetry
span/logging, the legacy analyzer module, and its PE loader module. The project
target already owns these implementation dependencies. Run
`build.bat project --test` from the repository root to validate compilation,
real executable analysis, durable promotion, and replay behavior.

When compatibility analysis observes a project revision or typed legacy input change after releasing the project lane, `analysis_coordinator.cppm` durably marks the incomplete run superseded and restarts native plus legacy analysis from fresh full history. At most two restarts are allowed; a continued conflict remains fail-closed. This preserves one current trigger/input epoch across the combined publication batch.
