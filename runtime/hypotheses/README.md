# Runtime Hypothesis Registry

The registry keeps immutable proposition records, mandatory owner references, sufficient derivation recipes, and
independently withdrawable support activations separate. [`hypothesis_store.cppm`](hypothesis_store.cppm) validates
canonical identities, ownership closure, recipe cycles, activation lifecycle, and grounded eligibility. Stable IDs are
used across events and restart boundaries; dense handles are scoped to one registry epoch.

Rows of the eight removed kinds remain decodable only so immutable event logs from older projects can replay. The
projection stores those rows as compatibility history, while current writers reject new rows. The same replay-only
rule applies to retained CallTarget records because their stable payload requires the removed caller graph. Public
hypothesis, payload, dependency, and support queries omit retired rows and recipes that depend on them.

[`../projections/software_model_projection.cppm`](../projections/software_model_projection.cppm) rebuilds registry
state from durable events and publishes pinned query snapshots. [`hypothesis_resolver.cppm`](hypothesis_resolver.cppm)
selects compatible supported candidates under explicit search limits. The project commit lane lives in
[`../project/project_session.cppm`](../project/project_session.cppm), while generic bounded payload, dependency,
candidate, explanation, and provenance reads are served by [`../rpc/service/functions.cppm`](../rpc/service/functions.cppm).

Typed proposal validation remains available for function candidates, call targets, scalar structure fields, and
aggregate layouts. Call-target records remain representable, but native publication requires graph evidence that is not
persisted by this worktree. Structure-member records retain only their subject, byte offset, width, and optional type.
Aggregate validation therefore accepts only direct members on one exact subject and scope.

## Observability

The registry, resolver, event projection, project commit lane, and hypothesis RPC handlers emit structured telemetry.
Use `RECODE_LOG_LEVELS='hypothesis=TRACE,analysis=DEBUG'` to inspect bounded candidate and lifecycle events. Logs omit
serialized payloads and complete RPC requests. See [`../../docs/OBSERVABILITY.md`](../../docs/OBSERVABILITY.md).

## Navigation

- [`hypothesis_store.cppm`](hypothesis_store.cppm) owns indexes, support propagation, cycle checks, and read views.
- [`hypothesis_resolver.cppm`](hypothesis_resolver.cppm) owns bounded candidate resolution.
- [`../projections/software_model_projection.cppm`](../projections/software_model_projection.cppm) applies events and
  creates pinned query snapshots.
- [`../../core/contracts/project_query.cppm`](../../core/contracts/project_query.cppm) defines portable query values.
- [`../../core/events/hypothesis_events.cppm`](../../core/events/hypothesis_events.cppm) defines durable record,
  derivation, activation, withdrawal, and producer-publication events.
- [`../../core/domain/hypothesis.cppm`](../../core/domain/hypothesis.cppm) defines canonical record and recipe IDs.
- [`../tests/runtime_tests.cppm`](../tests/runtime_tests.cppm) and
  [`../tests/hypothesis_durability_tests.cppm`](../tests/hypothesis_durability_tests.cppm) cover registry and replay
  behavior; tests are registered by [`../tests/CMakeLists.txt`](../tests/CMakeLists.txt).
- [`../README.md`](../README.md) documents the parent runtime layer.

Core values have no database, worker-pool, or telemetry dependency. The runtime registry stores propositions densely
and indexes stable IDs separately. Required owners must be eligible for any proof recipe; evidence premises form an AND
set and active recipes provide OR alternatives. Grounded support starts from active root recipes and cannot be justified
by a proof cycle. `HypothesisReadView` keeps multi-query consumers on one registry state while the lease is held.

Build and test this area through the root [`../../build.bat`](../../build.bat) wrapper using `runtime --test`. The CMake
module list is maintained in [`../CMakeLists.txt`](../CMakeLists.txt).
