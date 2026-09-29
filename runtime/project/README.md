# Project Runtime

Project runtime composes core contracts, services, event history, projections, and workers into one real lifecycle.

- [`project_config.cppm`](project_config.cppm) defines project paths, artifacts, resources, and load options.
- [`project_state.cppm`](project_state.cppm) defines lifecycle/result values, including the preferred PE image base retained for runtime-to-image debugger address mapping.
- [`project_session.cppm`](project_session.cppm) opens/replays `events.log`, loads PE regions/imports/exports, emits memory/symbol/listing/function events for decoded entry/export seeds, constructs their initial CFG from decoded flow, records PE preferred-image metadata in [`LoadSummary`](project_state.cppm), and queues decompilation.
- `AssignFunctionSignature` applies an ordinary function's editable prototype to
  the canonical function snapshot and synchronizes its no-return fact for replay
  and subsequent decompilation.
- `ProjectSession::analyze` runs the facade scheduler plus the complete aggregate C++ analyzer profile (34 built-ins), records unique analyzer names in the public summary, and preserves the legacy profile's diagnostics. When legacy analysis promotion is enabled, it completes one-byte PE unwind-function placeholders and preserves no-return facts plus both directions of basic-block edges before publishing canonical project state. Artifact mutation adapters into the new event model remain tracked separately in the integration review.
- [`project_manager.cppm`](project_manager.cppm) owns project sessions.
- [`runtime_core.cppm`](runtime_core.cppm) owns one shared worker pool and event bus.

The public native facade is [`../api/project_facade.cppm`](../api/project_facade.cppm). Commands are routed by [`../dispatcher/command_dispatcher.cppm`](../dispatcher/command_dispatcher.cppm).
