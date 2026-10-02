# Core and Runtime Comment Coverage Plan

## Task scope

In the repository-root backend trees `core/` and `runtime/`, add English parameter comments for every function and method and English field comments for every field in every struct and class. Include source and test modules stored under those trees; do not alter behavior.

## Module responsibility map

### `core/`

- [`domain/`](../core/domain/README.md) defines immutable, serializable program vocabulary: address identity/ranges, instructions and p-code, functions/CFG, symbols, types, decompilation, diagnostics, debugger snapshots, replay and recording values.
- [`contracts/`](../core/contracts/README.md) defines service/provider interfaces and infrastructure boundaries: analysis, architecture, BSim, commands, debugger, decompiler, persistence, operations/tasks, projections, queries, resource management and trace services.
- [`events/`](../core/events/README.md) defines the committed event envelope and typed draft builders for project, memory, code, function, symbol, type, and analysis changes.
- [`tests/`](../core/tests/README.md) verifies the domain/contract value rules and event/type serialization contracts.

### `runtime/`

- [`analysis/`](../runtime/analysis/README.md) registers analyzers, coalesces and indexes triggers, orders dependencies, and schedules analyzer work.
- [`api/`](../runtime/api/README.md) exposes project operations through a facade.
- [`dispatcher/`](../runtime/dispatcher/README.md) routes commands and composes runtime handlers.
- [`event_bus/`](../runtime/event_bus/README.md) publishes committed event batches to subscribers.
- [`event_store/`](../runtime/event_store/README.md) owns append-only framed event persistence, encoding, and replay.
- [`project/`](../runtime/project/README.md) composes project lifecycle and commit state; its `analysis/` coordinates analyzers and adapts legacy analysis, while `loading/` loads the primary binary and its resource set.
- [`projections/`](../runtime/projections/README.md) applies events into current software, analysis, and diagnostics views; `software_model/` provides focused read/query operations.
- [`resources/`](../runtime/resources/README.md) caches and leases compiler specs, Sleigh specs, and function-ID databases.
- [`rpc/`](../runtime/rpc/README.md) implements JSON-RPC transport, protocol DTOs, service endpoints, debugger session/worker flow, HTTP authentication/parsing, and generated-source/type operations; nested `service/source/` builds and tracks generated-source artifacts.
- [`storage/`](../runtime/storage/README.md) persists replaceable SQLite projections; `storage/sqlite/` owns low-level connection/statement helpers.
- [`telemetry/`](../runtime/telemetry/README.md) defines and exports structured logs, spans, context propagation, and telemetry value types.
- [`workers/`](../runtime/workers/README.md) provides bounded worker execution, cancellation, operation state, and progress reporting.
- Root `runtime.cppm` and `telemetry.cppm` expose the runtime and telemetry aggregate APIs; root `tests/` covers runtime contracts.

## Checklist

- [x] Inventory source files and inspect repository/local instructions and module documentation.
- [x] Map the responsibilities of the `core/` and `runtime/` modules.
- [x] Document all function and method parameters in `core/`, including its tests.
- [x] Document every struct/class field in `core/`, including its tests.
- [x] Document all function and method parameters in `runtime/`, including nested RPC and tests.
- [x] Document every struct/class field in `runtime/`, including nested RPC and tests.
- [x] Audit declarations and definitions for missed or stale comments, including overloads, operators, constructors, and private members.
- [x] Format affected C++ modules, run read-only static analysis, and review final diff.
- [x] Update the execution report with outcome, limitations, elapsed-time/process reflection, and exact validation results.
