# Project Runtime

The project runtime owns event-backed session state, project lifecycle, command commits, analysis scheduling, and replay. [`project_session.cppm`](project_session.cppm) coordinates the append-only event store with the materialized software model and publishes pinned query views through [`../api/project_facade.cppm`](../api/project_facade.cppm). The command dispatcher is in [`../dispatcher/command_dispatcher.cppm`](../dispatcher/command_dispatcher.cppm), and session construction is owned by [`project_manager.cppm`](project_manager.cppm).

Project commands mutate direct function snapshots, references, symbols, and types through typed event batches. The analysis coordinator in [`analysis/analysis_coordinator.cppm`](analysis/analysis_coordinator.cppm) schedules native analyzers and validates results against current project inputs before commit. A bounded EventBus subscription coalesces relevant committed events into native refresh work after project recovery.

Primary-binary listings and analysis-result publications are split into bounded event-log frames by the project commit coordinator. Each frame is visible and atomic. If a later frame fails, the error identifies that a prefix committed; retry the complete operation with its original idempotency keys so completed frames are recognized and only unfinished events are added. On project reopen, the event store validates complete frames and the session streams them into the projection, which restores the visible prefix.

Queue limits, worker-pool ownership, and retry behavior remain in project and analysis modules rather than in core domain values. Project integration coverage lives in [`tests/README.md`](tests/README.md), with target registration in [`tests/CMakeLists.txt`](tests/CMakeLists.txt).

The parent runtime and build workflow are documented in [`../README.md`](../README.md) and [`../../build.bat`](../../build.bat). Markdown contract reports use the shared policy in [`../../tests/README.md`](../../tests/README.md).
