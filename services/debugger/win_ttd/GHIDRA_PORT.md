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
- **Fallback only:** when the optional API package is not discoverable, CMake can still build a portability fallback that returns a clear `unsupported` diagnostic. Native replay cases skip when the API is unavailable; run `build.bat ttd_setup` before focused TTD testing to provision the pinned Microsoft SDK and runtime.

## ReCode trace-analysis extension (not a Ghidra feature port)

The Microsoft Replay API's execute watchpoint, segment-continuity, and progress callbacks described in the external [`TraceAnalysis.cpp` sample](https://raw.githubusercontent.com/microsoft/WinDbg-Samples/master/TTD/ReplayApi/TraceAnalysis/TraceAnalysis.cpp) are used by [`trace_analysis_provider.cppm`](trace_analysis_provider.cppm) to stream bounded batches of raw executed instruction addresses on a dedicated cursor. This is a ReCode trace-analysis extension, not behavior ported from Ghidra.

The adapter does not map addresses to functions or blocks, count hits, serialize statistics, or perform set operations. Those responsibilities belong to the trace-format-independent [`services/trace_analysis` module](../../trace_analysis/README.md), which consumes [`core/contracts/trace_analysis.cppm`](../../../core/contracts/trace_analysis.cppm). The generic tests are in [`services/trace_analysis/tests`](../../trace_analysis/tests/README.md); the real TTD provider tests are in [`tests/trace_analysis_provider_tests.cppm`](tests/trace_analysis_provider_tests.cppm). Both suites are selected by [`build.bat trace_analysis --test`](../../../build.bat) and [`build.bat ttd_replay --test`](../../../build.bat).

Function statistics count hits to the supplied function-entry instruction addresses; basic-block statistics count hits to supplied block leaders. TTD currently emits every executed instruction in the requested executable ranges, so callback work grows with matching trace instructions. The generic service discards non-catalog addresses using a page-bucket lookup capped at 32 MiB. A future provider may use a more selective native query while preserving the same generic service contract.
