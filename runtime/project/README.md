# Project Runtime

The project runtime owns event-backed session state, project lifecycle, command commits, analysis scheduling, and replay.
[`project_session.cppm`](project_session.cppm) coordinates the append-only event store with the materialized software
model and publishes pinned query views through [`../api/project_facade.cppm`](../api/project_facade.cppm). The command
dispatcher is in [`../dispatcher/command_dispatcher.cppm`](../dispatcher/command_dispatcher.cppm), and session
construction is owned by [`project_manager.cppm`](project_manager.cppm).

Function body, name, and user-selection proposals remain part of the event-backed lifecycle. The generic registry also
retains typed call-target, scalar field, and aggregate records. Producers that need persisted CFG/DFG hypothesis owners
are disabled; native CFG and High P-Code queries continue to read native decompilation results directly through the RPC
services.

`ProjectSession::publish_hypothesis_events` and
[`ProjectFacade::publish_hypothesis_events`](../api/project_facade.cppm) validate ordered record, recipe, activation,
and withdrawal batches before they enter project history. Event replay rebuilds the query projection without changing
authoritative event payloads. The analysis coordinator lives in
[`analysis/analysis_coordinator.cppm`](analysis/analysis_coordinator.cppm); it schedules the native analyzer registry
and preserves optimistic project revisions around publication.

After recovery, a bounded EventBus subscription coalesces relevant committed events into native refresh work. Fresh
onboarding configurations keep that subscriber idle until the initial full analysis completes. Queue limits, worker-pool
ownership, and retry behavior remain in the project and analysis modules rather than in core domain values.

Project integration coverage lives in [`tests/README.md`](tests/README.md), with target registration in
[`tests/CMakeLists.txt`](tests/CMakeLists.txt). The parent runtime and its build workflow are documented in
[`../README.md`](../README.md) and [`../../build.bat`](../../build.bat).
Markdown contract reports use the shared snapshot policy described in [`../../tests/README.md`](../../tests/README.md).
