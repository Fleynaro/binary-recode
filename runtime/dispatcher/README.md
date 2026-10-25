# Command Dispatcher

`runtime/dispatcher` routes typed application commands. It is separate from [`../task_queue/README.md`](../task_queue/README.md), which persists restartable background tasks in SQLite. The command dispatcher executes immediate requests through the project session or submits asynchronous command work to the shared worker pool; it does not claim durable task rows or own queue leases.

## Structure and navigation

- [`dispatcher.cppm`](dispatcher.cppm) exports the public `recode.runtime.dispatcher` aggregate.
- [`command_dispatcher.cppm`](command_dispatcher.cppm) exports `CommandDispatcher`, the synchronous/asynchronous routing boundary for typed command requests.
- [`handlers.cppm`](handlers.cppm) contains a named command-handler wrapper around `ProjectSession::handle`.
- [`command_contract.cppm`](command_contract.cppm) re-exports the core command DTO module as a runtime-facing import.
- [`../project/project_session.cppm`](../project/project_session.cppm) owns command effects and project commit ordering; [`../project/README.md`](../project/README.md) documents that lifecycle.
- [`../workers/README.md`](../workers/README.md) documents the process-wide bounded worker pool used for asynchronous command execution.
- [`../project/CMakeLists.txt`](../project/CMakeLists.txt) registers command-routing modules in the project target; [`../CMakeLists.txt`](../CMakeLists.txt) registers the runtime-facing command contract module.
- Runtime test registration is in [`../tests/CMakeLists.txt`](../tests/CMakeLists.txt). There is no dedicated `CommandDispatcher` test module; project command/session behavior is exercised by project and RPC integration tests. Use [`../../build.bat`](../../build.bat) with the focused `rpc --test` mode when changing command-facing behavior.

## Ownership boundary

This package is not decompilation work dispatch. Durable queue claims, state transitions, retries, and queue history belong to `runtime/task_queue`; decompilation artifacts and dependency lookup belong to `runtime/decompilation_index`. Keep application command routing here so task persistence does not acquire typed command/session dependencies.
