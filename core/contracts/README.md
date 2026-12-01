# Core Contracts

The contract modules define service, provider, operation, command, persistence, projection, and event-bus boundaries.

- [`contracts.cppm`](contracts.cppm) is the public aggregate module.
- [`operation.cppm`](operation.cppm) defines cancellation, operation ownership, priorities, task results, and [`OperationContext`](operation.cppm) identity propagated into asynchronous work.
- [`analyzer.cppm`](analyzer.cppm) defines analyzer descriptors, revision-pinned snapshots, input read sets, and typed model/artifact/decoder currentness tokens. Scheduling and publication remain in runtime.
- [`project_query.cppm`](project_query.cppm) defines immutable, revision-stamped reads for functions, instructions, references, memory, symbols, types, and bounded normalized migration-entity pages. Pinned snapshots keep multi-read analyzer work at one project revision; bounded pages validate query family, offset, total, row type, page length, and newest-first function substring-search cursors. Source references can also be paged by an inclusive address range for section-scoped materialization. Bounded batched type and symbol name queries expose readable generated-layout labels without requiring a project-wide symbol/type enumeration; global-name collision members and owner probes include their C++ namespace.
- [`pcode_decoder.cppm`](pcode_decoder.cppm), [`pe_loader.cppm`](pe_loader.cppm), [`decompiler.cppm`](decompiler.cppm), and [`function_id.cppm`](function_id.cppm) define analysis services.
- [`command.cppm`](command.cppm), [`event_store.cppm`](event_store.cppm), [`projection.cppm`](projection.cppm), and [`event_bus.cppm`](event_bus.cppm) define runtime infrastructure boundaries without naming SQLite or native Ghidra classes.
- [`debugger.cppm`](debugger.cppm), [`debugger_execution.cppm`](debugger_execution.cppm), and [`trace_recorder.cppm`](trace_recorder.cppm) define portable live/replay debugging and recording interfaces.
- [`runtime_library_loader.cppm`](runtime_library_loader.cppm) and [`test_snapshot_recorder.cppm`](test_snapshot_recorder.cppm) provide provider-neutral runtime-library and test-snapshot entrypoints.
- [`trace_analysis.cppm`](trace_analysis.cppm) separates the format-neutral analyzer from trace providers that stream bounded batches of executed instruction addresses.
- [`source_materialization.cppm`](source_materialization.cppm) defines service-facing materialization input and runtime-access ports, including bounded persisted-map reads and stable-generation owner-page selection, generated ABI linkage lookup, native memory/decode access, indexed reverse-dependency pages used by structure-method planning, and a revision-pinned namespace-subtree context used to plan namespace-rename refresh seeds.
- [`migration.cppm`](migration.cppm) defines a format-neutral source path, format validation result, normalized entity envelope, progress snapshot, and streaming migration-provider interface for files and folders.

Implementations live under [`../../services`](../../services) and [`../../runtime`](../../runtime); this layer remains independent of those concrete components.
- [virtual_machine.cppm](virtual_machine.cppm) defines processor-neutral programs, process/thread state, execution observation, call hooks, and bounded stepping without naming a concrete instruction set.
