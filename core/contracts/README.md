# Core Contracts

The contract modules define service, provider, operation, command, persistence, projection, and event-bus boundaries.

- [`contracts.cppm`](contracts.cppm) is the public aggregate module.
- [`operation.cppm`](operation.cppm) defines cancellation, operation ownership, priorities, task results, and [`OperationContext`](operation.cppm) identity propagated into asynchronous work.
- [`project_query.cppm`](project_query.cppm) is the revision-stamped read-only project view and defines the portable `IHypothesisQuery` interface for immutable hypothesis/support reads, bounded opaque-payload and conclusion-index recipe pages, typed High CFG/DFG section pages, endpoint-rooted access-only observations, scoped `struct_fields` queries by type occurrence/ABI endpoint/exact DFG `NodeRef` with active proof recipes and SameType routes, stable owner/premise/dependent pages, filtered subject candidate summaries, exact-entry candidate enumeration, durable function-body selection/conflict explanations, and per-resource authority by semantic kind.
- [`pcode_decoder.cppm`](pcode_decoder.cppm), [`pe_loader.cppm`](pe_loader.cppm), [`decompiler.cppm`](decompiler.cppm), and [`function_id.cppm`](function_id.cppm) define feature services.
- [`command.cppm`](command.cppm), [`event_store.cppm`](event_store.cppm), [`projection.cppm`](projection.cppm), and [`event_bus.cppm`](event_bus.cppm) define runtime infrastructure boundaries without naming SQLite or native Ghidra classes. Projection batches preserve the prior read head on rejection; event-bus delivery is at least once and can report incomplete notification after commit.
- [`debugger.cppm`](debugger.cppm) defines backend-independent session, execution, process-selection, thread, register, memory-transfer, stack, module, breakpoint, watchpoint, and event operations. Waiting operations return the established [`Task`](operation.cppm) type.
- [`runtime_library_loader.cppm`](runtime_library_loader.cppm) defines the portable [`IRuntimeLibraryLoader`](runtime_library_loader.cppm) used by live debugger sessions to load a native runtime library and apply a generic initializer policy.
- [`debugger.cppm`](debugger.cppm) separates [`IBaseDebugSession`](debugger.cppm) inspection from [`ILiveDebugSession`](debugger.cppm) lifecycle/mutation and [`IReplayDebugSession`](debugger.cppm) trace navigation, including selected-thread call-aware Step Over and call-return-event Step Out; `IDebugSession` remains a live compatibility alias.
- [`trace_recorder.cppm`](trace_recorder.cppm) defines the provider-neutral
  [`ITraceRecorder`](trace_recorder.cppm) boundary: metadata/capabilities,
  request validation, process discovery, asynchronous start/event delivery, and
  stop/cancel. Provider settings are opaque key/value data; OS process APIs and
  TTD command syntax stay outside core. Generic request/result values live in
  [`../domain/trace_recording.cppm`](../domain/trace_recording.cppm), while
  session lifecycle and duration enforcement live in
  [`../../runtime/rpc/trace_recording.cppm`](../../runtime/rpc/trace_recording.cppm).

Implementations live under [`../../services`](../../services) and [`../../runtime`](../../runtime); this layer remains independent of those concrete components.
