# Ghidra Port Evidence

## Scope

The service ports the standalone Microsoft Replay API boundary, not WinDbg's live debugger. The required package headers/import library are pinned under [`dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5`](dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5), while the official API behavior is represented by the copied runtime/bootstrap workflow in [`dependencies`](dependencies) and the checked-in Microsoft API call mappings in this module.

The original Microsoft sample call sites studied for the port are external to this standalone repository; they are research references only, not build or runtime dependencies.

## Mapping

- `MakeReplayEngine` and `Initialize` map to `IReplayDebugSession::open_trace`.
- `NewCursor`, `SetPosition`, `ReplayForward`, and `ReplayBackward` map to the replay position and step methods.
- `QueryMemoryBuffer`, `GetCrossPlatformContext`, `GetThreadList`, and `GetModuleList` map to portable snapshots.
- `AddMemoryWatchpoint` supports both one-shot memory-access searches and the temporary execute-watchpoint set used by session-owned code breakpoints during forward/reverse continue.
- `GetCrossPlatformContext`, TTD module metadata, and cursor-backed guest reads feed a Windows `StackWalk64` unwinder. DbgHelp receives a registered `CBA_READ_MEMORY` callback for unwind metadata and process-memory requests. If it returns only the current frame, the adapter scans at most 64 KiB of recorded stack memory and accepts only saved addresses in loaded modules whose preceding instruction bytes encode an x64 CALL. DbgHelp names and symbol lookup remain optional when matching module images or PDBs are unavailable.

## Status and limitations

- **Real implemented and tested:** trace lifecycle, opaque positions, forward/backward stepping, selected-thread Step Over using TTD call-return callbacks and a return-address execute watchpoint, selected-thread Step Out by tracking nested call-return events, directional continue to code breakpoints or boundaries, memory reads, x64 scalar register reads including R8-R15, active thread snapshots, module snapshots, process metadata, stack frames, optional DbgHelp symbol resolution, and one-shot memory-access searches. The native behavior is covered in [`tests/replay_contract_tests.cppm`](tests/replay_contract_tests.cppm), exposed by [`../../../core/contracts/debugger.cppm`](../../../core/contracts/debugger.cppm) and [`../../../runtime/rpc/debugger_sessions.cppm`](../../../runtime/rpc/debugger_sessions.cppm), and built with [`../../../build.bat`](../../../build.bat). The native path is compiled against `Microsoft.TimeTravelDebugging.Apis` 0.9.5 and has been exercised against a recorded analyzer integration executable and the multi-thread fixture workflow.
- **Partial:** frame names depend on locally resolvable symbols. Deep stack reconstruction uses module unwind metadata when available and a bounded validated return-address scan when DbgHelp stops at the top frame; tail calls and callers outside the scanned saved-stack range can still be omitted. Decompiled local inspection reuses the VS Code adapter's existing High P-Code storage mapping and is available when the runtime frame maps to an analyzed function with storage metadata. Conditional/log breakpoints and DAP data breakpoints are not implemented for traces.
- **Intentionally unsupported:** process launch/attach, memory writes, persistent data watchpoints, x86/ARM/ARM64 contexts, vector register enumeration, and callback event polling. Replay event polling remains explicitly unsupported; stepping/continue results carry synchronous stop categories.
- **Fallback only:** when the optional API package is not discoverable, CMake can still build a portability fallback that returns a clear `unsupported` diagnostic. `build.bat ttd_replay` sets `RECODE_REQUIRE_TTD_REPLAY=ON` and refuses this fallback; ordinary aggregate builds may retain it for machines without the Microsoft SDK.

## Future instruction profiling

The API's memory watchpoint callback with `DataAccessMask::Execute`, together with replay segment continuity and progress callbacks documented in the original Microsoft `TraceAnalysis.cpp` sample, is the extension point for collecting executed instruction addresses and reducing them into basic blocks, edges, and functions. The session deliberately keeps cursor ownership private so a future analysis service can add a dedicated cursor rather than coupling profiling to debugger state.
