# WinDbgEng Debugger Service

This directory contains the Windows DbgEng implementation of the generic debugger contract.

- [`win_dbg_eng.cppm`](win_dbg_eng.cppm) owns the DbgEng client, engine-thread command queue, callback translation, target queries, execution operations, and breakpoint/watchpoint mapping. Module snapshots resolve a basename-only main executable module to the selected process's full image path when Windows permits that query, so runtime-to-PE mapping can use exact image identity. Live launch uses `IDebugClient5::CreateProcess2Wide` so UTF-8 arguments, a requested working directory, and inherited or overridden environment entries reach the target through Windows UTF-16 process creation.
- [`tests`](tests) contains generic-contract integration tests and the symbolized MSVC debuggee under [`tests/data`](tests/data). The debuggee includes a deterministic noinline caller/callee pair so the integration suite verifies that Step Over completes the call without stopping inside the callee.
- [`CMakeLists.txt`](CMakeLists.txt) builds the backend as `ReCode::WinDbgEng` and links the Windows-provided `dbgeng` library only for MSVC builds.
- The parent [`../CMakeLists.txt`](../CMakeLists.txt) registers this backend with the service graph; [`../../CMakeLists.txt`](../../CMakeLists.txt) aggregates it with the other services.
- The backend uses [`../../../runtime/telemetry.cppm`](../../../runtime/telemetry.cppm) to retain explicit operation/trace snapshots across engine-thread commands and stop callbacks; it remains independent of the project/runtime lifecycle APIs.

`core/contracts/debugger.cppm` and `core/domain/debugger.cppm` are backend-independent. This service is the adapter that maps DbgEng's `IDebugClient`, `IDebugControl`, `IDebugRegisters`, `IDebugDataSpaces`, `IDebugSymbols`, `IDebugSystemObjects`, and callbacks to those values.
