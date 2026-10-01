# Project Analysis Compatibility

This package isolates the legacy analyzer pipeline used by `ProjectSession`
while the native scheduler and legacy analyzer implementations coexist. It
owns the complete default analyzer profile, verifies its expected coverage,
repairs provider-bounded PE function bodies before promotion, and translates
legacy function and instruction facts into canonical event drafts when the
project configuration enables promotion.

## Navigation

- [`legacy_analysis_adapter.cppm`](legacy_analysis_adapter.cppm) runs one
  temporary legacy context and returns owned analyzer names and event drafts.
- [`analysis_coordinator.cppm`](analysis_coordinator.cppm) owns run markers,
  snapshot construction, native scheduler execution, legacy result aggregation,
  and durable event commit callbacks.
- Parent project package: [`runtime/project`](../README.md).
- Project lifecycle and serialized event commit lane:
  [`project_session.cppm`](../project_session.cppm).
- Project policy and input values: [`project_config.cppm`](../project_config.cppm).
- Project module file set: [`runtime/project/CMakeLists.txt`](../CMakeLists.txt).
- Lifecycle, real-binary, replay, and analysis tests:
  [`runtime/project/tests/project_tests.cppm`](../tests/project_tests.cppm).
- Legacy analyzer implementation: [`services/analyzers`](../../../services/analyzers/README.md).

## Ownership and invariants

`LegacyAnalysisAdapter` owns the temporary `AnalysisContext` and manager only
for the duration of `run`. It never appends to the event log or updates a
projection. `AnalysisCoordinator` owns run-marker ordering and merges the
legacy analyzer identities with the native scheduler report. It commits drafts
through a callback into the session's serialized commit lane. `ProjectSession`
retains lifecycle locking and service ownership. A user-selected option
profile bypasses the complete-default-profile count check; the default profile
must still execute 34 unique analyzers. Provider-bounded one-byte PE bodies are
rebuilt only when canonical promotion is enabled. The event IDs, `ram` address
space, block edge mapping, and `legacy-analyzer` provenance remain stable.

## Dependencies and validation

The module depends on core event contracts, project configuration, OpenTelemetry
span/logging, the legacy analyzer module, and its PE loader module. The project
target already owns these implementation dependencies. Run
`build.bat project --test` from the repository root to validate compilation,
real executable analysis, durable promotion, and replay behavior.
