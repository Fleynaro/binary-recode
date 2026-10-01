# Project Runtime

Project runtime composes core contracts, services, event history, projections, and workers into one real lifecycle.

- [`project_config.cppm`](project_config.cppm) defines project paths, artifacts, resources, and load options.
- [`project_state.cppm`](project_state.cppm) defines lifecycle/result values, including the preferred PE image base retained for runtime-to-image debugger address mapping.
- [`loading/`](loading/README.md) owns the primary PE load, seed ordering, entry/export decode, and initial fact commit algorithm through `ProjectSession` callbacks.
- [`analysis/`](analysis/README.md) coordinates native/legacy project analysis and isolates complete-profile verification, provider repair, and optional canonical fact promotion.
- [`project_session.cppm`](project_session.cppm) opens/replays `events.log`, retains the commit lane and project lock, delegates primary binary loading, and queues decompilation.
- `AssignFunctionSignature` applies an ordinary function's editable prototype to
  the canonical function snapshot and synchronizes its no-return fact for replay
  and subsequent decompilation.
- `ProjectSession::analyze` holds the lifecycle lock and delegates to [`AnalysisCoordinator`](analysis/analysis_coordinator.cppm); it retains the serialized event commit callback. The coordinator runs the native scheduler and [`LegacyAnalysisAdapter`](analysis/legacy_analysis_adapter.cppm), which keeps the complete 34-analyzer default profile, diagnostics, provider repair, and optional canonical fact promotion explicit.
- [`project_manager.cppm`](project_manager.cppm) owns project sessions.
- [`runtime_core.cppm`](runtime_core.cppm) owns one shared worker pool and event bus.

The public native facade is [`../api/project_facade.cppm`](../api/project_facade.cppm). Commands are routed by [`../dispatcher/command_dispatcher.cppm`](../dispatcher/command_dispatcher.cppm).
