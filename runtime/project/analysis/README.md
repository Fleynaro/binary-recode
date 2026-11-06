# Project Analysis

This package adapts legacy analyzers and native scheduler results to the project's event-backed model. `LegacyAnalysisAdapter` owns a temporary [`AnalysisContext`](../../../services/analyzers/shared/README.md) for one run and returns direct instruction, function, and reference facts for the coordinator to validate and commit.

## Navigation

- [`legacy_analysis_adapter.cppm`](legacy_analysis_adapter.cppm) runs the configured legacy analyzer profile and translates its direct project facts into typed event drafts.
- [`analysis_coordinator.cppm`](analysis_coordinator.cppm) owns run markers, immutable input snapshots, native scheduler execution, result validation, and durable event commits.
- Parent project package: [`runtime/project`](../README.md).
- Project lifecycle and serialized commit lane: [`project_session.cppm`](../project_session.cppm).
- Project policy and input values: [`project_config.cppm`](../project_config.cppm).
- Lifecycle, real-binary, replay, and analysis tests: [`runtime/project/tests/project_tests.cppm`](../tests/project_tests.cppm), [`runtime/project/tests/analysis_coordinator_retry_tests.cppm`](../tests/analysis_coordinator_retry_tests.cppm), and [`runtime/project/tests/software_model_reference_tests.cppm`](../tests/software_model_reference_tests.cppm).
- Legacy analyzer implementation: [`services/analyzers`](../../../services/analyzers/README.md).

## Ownership and invariants

`LegacyAnalysisAdapter` owns its temporary analysis context and manager only for the duration of `run`. It does not append to the event log or update a projection. A complete profile reads the same pinned PE and compiled SLA as `PrimaryBinaryLoader`, so its 16 KiB instruction chunks publish under the canonical `sleigh` / `primary-binary` owner and update that exact candidate/scope instead of creating a duplicate candidate. It withdraws stale `legacy-analyzer` / `legacy-profile` scopes left by earlier versions. Caller-selected partial profiles remain under their isolated legacy candidate because they cannot safely replace a complete canonical scope. In both cases, the adapter publishes the immutable chunk object first and returns event drafts; `AnalysisCoordinator` commits them through the session's serialized lane. `ProjectSession` retains lifecycle locking and service ownership. Incomplete or failed runs do not replace a complete analyzer-owned reference set.

Before scheduler execution, the coordinator captures one immutable `IProjectQuery` snapshot and verifies its revision against the lifecycle revision. Native analyzers read functions, instructions, references, and types from that revision while the project lane is released. Publication-time checks compare typed read sets, artifact digests, and decoder identity with current providers; stale inputs trigger a bounded retry from fresh state.

`AnalysisContext` stamps accepted data objects, strings, and generic symbols with the active analyzer name. The adapter uses that producer identity to reconcile only the scopes that executed during a selected partial profile; omitted outputs from other analyzers remain current. A complete profile additionally sweeps the older unscoped data/symbol IDs so removed or renamed producers do not leave searchable stale entities. Data scopes use the indexed `(provenance,entity_id)` keyset query, and symbol scopes use the symbol primary-key prefix range, each with pages capped at 512 rows.

PDB-backed signatures map supported CodeView spellings into canonical `FunctionSignature` values before function-state publication. Existing user-authored prototypes take precedence. Parameter storage follows the target calling convention because PDB procedure records provide types and convention but do not recover project storage locations.

Qualified PDB global data symbols are committed with their normalized basename and namespace as separate `Symbol` fields. Their original qualified spelling remains in the temporary analyzer record, while the canonical project name stays suitable for indexed search, generated declarations, and source navigation.

Explicit partial profiles start from fresh legacy PE state, which can contain one-byte seed functions outside the selected analyzer's scope. When a durable function already exists, the adapter merges imported names and signatures while retaining the richer canonical body, instruction starts, and blocks unless the result adds stronger body evidence. A profile that runs function-start discovery can revalidate body ranges, including narrower ranges; a symbol-only targeted PDB profile cannot and therefore preserves unrelated SQLite bodies. This keeps partial PDB imports from shrinking unrelated analyzed functions without changing complete portable analyzer output.

Run `build.bat project --test` from the repository root to validate compilation, real executable analysis, direct entity persistence, and replay behavior.
