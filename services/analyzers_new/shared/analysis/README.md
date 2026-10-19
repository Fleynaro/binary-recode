# Headless Analysis Scheduling

[AnalysisScheduler](AnalysisScheduler.cppm) accumulates each registration's added/removed address sets. [AutoAnalysisManager](AutoAnalysisManager.cppm) routes the six source event categories and executes priority/FIFO commands synchronously. [CMake](CMakeLists.txt) registers the modules in the [parent shared target](../CMakeLists.txt); [port evidence](GHIDRA_PORT.md) records deviations.

Dependencies are the [model](../model/README.md), [analyzer contracts](../src/README.md), [commands](../commands/README.md), [disassembly](../disassembly/README.md), shared priority queue/concurrency and [telemetry](../../../../observability/README.md). The [CLI](../../tests/cli/README.md) owns Program and manager lifetime, explicit class selection, effective options and initial import-state notifications. No existing analyzer manager is used.

Focused validation uses `build.bat analyzers_new`; completion requires a drained queue, not a task limit or cancelled callback. Registered callbacks and commands produce real `analyzer.task` spans. Individual analyzer tests remain deferred; CLI integration exercises runtime scheduling.
