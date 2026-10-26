# Windows TTD Replay Service

This module adapts Microsoft's standalone TTD Replay API to the portable replay contract.

- [`win_ttd.cppm`](win_ttd.cppm) owns `IReplayEngine`, `ICursor`, native register contexts, cursor navigation, memory queries, thread/module snapshots, code-breakpoint continuation, DbgHelp stack walking, and optional PDB symbol resolution.
- [`trace_analysis_provider.cppm`](trace_analysis_provider.cppm) implements only the provider contract for offline trace analysis: a dedicated cursor, executable-range watchpoints, bounded concurrent raw-address batches, cancellation, and error/timing translation. Address-to-function/BB mapping, counting, JSON, and set operations live in [`../../trace_analysis/README.md`](../../trace_analysis/README.md).
- [`tests`](tests) validates the factory, lifecycle errors, and real `.run` replay against the checked-in fixture when the Microsoft Replay runtime is available.
- [`tests/trace_analysis_provider_tests.cppm`](tests/trace_analysis_provider_tests.cppm) verifies bounded raw instruction delivery, direct filtered scans, replay-session reuse after image-base resolution, event totals, and preflight cancellation using the same fixture.
- [`tests/data`](tests/data) owns the multi-thread debuggee and its checked-in `debugger_debuggee.run` recording, shared by native replay and RPC replay-session tests; it is independent of the live-debugger fixture tree.
- [`recorder`](recorder) contains the Windows `ITraceRecorder` adapter and its focused tests; it shares this service's TTD dependency/bootstrap boundary while keeping recording separate from replay contracts.
- Trace recording preserves operation and trace context across background work and exposes lifecycle, completion, cancellation, and result-count telemetry.
- [`CMakeLists.txt`](CMakeLists.txt) optionally discovers `Microsoft.TimeTravelDebugging.Apis`; the service remains buildable without the package and reports a structured unsupported diagnostic.
- [`setup_dependencies.bat`](setup_dependencies.bat) is the provisioning implementation; the recommended single entry point is `build.bat ttd_setup`, which invokes it through the CMake target `recode_win_ttd_setup`.
- `TTD_APIS_PACKAGE_DIR` selects the restored NuGet API package and `TTD_RUNTIME_DIR` optionally supplies `TTDReplay.dll` and `TTDReplayCPU.dll` for test/runtime output.
- [`../../../core/contracts/debugger.cppm`](../../../core/contracts/debugger.cppm) defines `IReplayDebugSession` and the shared `IBaseDebugSession` boundary.
- [`dependencies`](dependencies) contains the pinned API manifest, copied CMake package/import library inputs, and runtime staging script owned by this service.

Replay is read-only with respect to the recorded process. Cursor position and replay stepping are mutable session state, while memory, registers, modules, and threads are snapshots at that position. Code breakpoints are session-owned logical entries; directional continue installs them as temporary TTD execute watchpoints on a private cursor, then updates the user's cursor at the next hit or trace boundary. Step Over tracks call/return callbacks on the selected thread from the exact starting CALL and waits for that activation's nested-call depth to return to zero; repeated function addresses and return PCs inside recursive callees do not complete the step early. A non-CALL instruction advances by one selected-thread instruction, and an unfinished call reports its trace boundary or replay limit without claiming completion. Step Out uses the same thread-local call-return evidence to finish at the current frame's return and does not depend on DbgHelp stack unwinding. The pinned SDK callback contract is documented in [`dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5/sdk/include/TTD/IReplayEngine.h`](dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5/sdk/include/TTD/IReplayEngine.h). Stack frames use DbgHelp with the current TTD register context, a registered `CBA_READ_MEMORY` callback, and cursor-backed reads. If DbgHelp returns only the current frame, a bounded 64 KiB stack scan adds caller frames only when the saved address belongs to a loaded module and recorded instruction bytes encode a CALL ending at that address. Module/PDB symbols are optional; unresolved frame names fall back to module names. The bounded fallback cannot recover tail calls or callers whose return addresses are not saved in the scanned range. Persistent data breakpoints and memory writes remain live-only.

The real backend has been compiled and exercised against the pinned Microsoft.TimeTravelDebugging.Apis 0.9.5 inputs and runtime DLLs owned by this service. Run `build.bat ttd_setup` to restore/update dependencies, then `build.bat ttd_replay --test` for native replay contract coverage. Run `build.bat test_snapshots --test` for provider-independent snapshot schema and recorder coverage. The native replay suite opens the checked-in `tests/data/debugger_debuggee.run`; normal test runs do not launch the trace recorder. The fixture includes a finite exported `ttd_mutual_alpha`/`ttd_mutual_beta` cycle so Step Over coverage verifies return to the original stack activation even when an inner return has the same PC. For the complete CTest suite, use `build.bat ttd_all --test` or `build.bat all --test`; both consume the same checked-in trace. The executable and trace are refreshed together only when the fixture behavior changes. `TTD_APIS_PACKAGE_DIR` and `TTD_RUNTIME_DIR` remain explicit overrides for external installations.

Snapshot capture uses the provider-independent recorder in [`../../test_snapshots/README.md`](../../test_snapshots/README.md). This service supplies trace replay and exact register/memory reads through the shared debugger contract; schema derivation, call-boundary recording, and portable JSON persistence belong to the snapshot service. Run `build.bat test_snapshots --test` for provider-independent recorder coverage and `build.bat ttd_replay --test` for this service's native replay contracts.

To reproduce the dependency setup without any external repository path:

```powershell
build.bat ttd_setup
$env:TTD_APIS_PACKAGE_DIR = (Resolve-Path services\debugger\win_ttd\dependencies\Microsoft.TimeTravelDebugging.Apis.0.9.5).Path
$env:TTD_RUNTIME_DIR = (Resolve-Path services\debugger\win_ttd\dependencies\runtime\x64).Path
build.bat ttd_replay
```

The normal `build.bat all` remains a non-recording full build. `ttd_all --test` is a focused alias for the full build and test pass; it does not launch `ttd.exe`.
