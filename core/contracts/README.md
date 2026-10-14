# Core Contracts

The contract modules define service, provider, operation, command, persistence, projection, and event-bus boundaries.

- [`contracts.cppm`](contracts.cppm) is the public aggregate module.
- [`operation.cppm`](operation.cppm) defines cancellation, operation ownership, priorities, task results, and [`OperationContext`](operation.cppm) identity propagated into asynchronous work.
- [`analyzer.cppm`](analyzer.cppm) defines analyzer descriptors, revision-pinned snapshots, and typed analyzer read sets containing exact hypothesis IDs plus semantic partitions. A descriptor can declare its stable producer namespace/version. The canonical read-set helper sorts and hashes hypothesis IDs and complete partition keys/content tokens with bounded length-prefix framing. Active partition families cover project-model rows, hypothesis subjects, function candidate sets, scoped CallTarget sets, artifact bytes, and decoder configuration. The runtime requires a complete partition for producer-set output and recomputes the digest before accepting it. Scheduling and durable publication remain in runtime.
- [`project_query.cppm`](project_query.cppm) is the revision-stamped read-only project view. It defines immutable hypothesis and support reads, bounded opaque-payload and conclusion-index recipe pages, stable owner/premise/dependent pages, filtered subject candidate summaries, exact-entry candidate enumeration, durable function-body selection/conflict explanations, and per-resource authority by semantic kind. It also defines canonical function-entry/instruction-address keys, normalized instruction-range and source-address reference keys, bounded 64-row pages with a 4,096-row cap, whole-collection currentness, and exact subject/scope CallTarget query keys. Page validation checks query family, exact offset, stable total, row variant, and complete page length. `IProjectQuery::pinned_snapshot` captures project rows and the hypothesis registry at one matching revision for multi-read analyzer work. Reference reads currently have no event publisher in the software-model projection, so populated-row currentness awaits that producer path.
- [`pcode_decoder.cppm`](pcode_decoder.cppm), [`pe_loader.cppm`](pe_loader.cppm), [`decompiler.cppm`](decompiler.cppm), and [`function_id.cppm`](function_id.cppm) define feature services.
- [`command.cppm`](command.cppm), [`event_store.cppm`](event_store.cppm), [`projection.cppm`](projection.cppm), and [`event_bus.cppm`](event_bus.cppm) define runtime infrastructure boundaries without naming SQLite or native Ghidra classes. Projection batches preserve the prior read head on rejection; event-bus delivery is at least once and can report incomplete notification after commit.
- [`debugger.cppm`](debugger.cppm) defines backend-independent session, execution, process-selection, thread, register, memory-transfer, stack, module, breakpoint, watchpoint, and event operations. Waiting operations return the established [`Task`](operation.cppm) type.
- [`debugger_execution.cppm`](debugger_execution.cppm) defines the optional activation-aware execution lease and exact entry/CALL/RET boundary facet; [`test_snapshot_recorder.cppm`](test_snapshot_recorder.cppm) defines the provider-neutral recorder entrypoint for caller-prepared schemas.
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

## Trace-Derived Function Snapshot Contract

[trace_test_snapshot.cppm](trace_test_snapshot.cppm) defines the portable request for extracting one or many analyzed test targets from a finalized trace, per-target partial results, and bounded aggregate counts, including the number of executable function-pointer slots captured for trampoline relocation. The provider receives function signatures and decoded Sleigh instruction/p-code snapshots; it owns trace replay, backend path validation, cancellation, and atomic per-invocation file creation. The contract is re-exported by [contracts.cppm](contracts.cppm) and compiled in [../CMakeLists.txt](../CMakeLists.txt). Its value model and invariants are defined in [../domain/function_test_snapshot.cppm](../domain/function_test_snapshot.cppm).
