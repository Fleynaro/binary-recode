# Windows TTD Replay Service

This module adapts Microsoft's standalone TTD Replay API to the portable replay contract.

- [`win_ttd.cppm`](win_ttd.cppm) owns `IReplayEngine`, `ICursor`, native register contexts, cursor navigation, memory queries, thread/module snapshots, code-breakpoint continuation, DbgHelp stack walking, and optional PDB symbol resolution.
- [`tests`](tests) validates the factory, lifecycle errors, and real `.run` replay when `TTD_TEST_TRACE` and the Microsoft runtime are available.
- [`tests/data`](tests/data) owns the multi-thread recording debuggee used by `ttd_all` and trace-analysis tests; it is independent of the live-debugger fixture tree.
- [`recorder`](recorder) contains the Windows `ITraceRecorder` adapter and its focused tests; it shares this service's TTD dependency/bootstrap boundary while keeping recording separate from replay contracts.
- Recorder and function-call analysis tasks retain operation/trace context explicitly across their background thread/future and expose lifecycle, completion, cancellation, and result-count spans.
- [`CMakeLists.txt`](CMakeLists.txt) optionally discovers `Microsoft.TimeTravelDebugging.Apis`; the service remains buildable without the package and reports a structured unsupported diagnostic.
- [`setup_dependencies.bat`](setup_dependencies.bat) is the provisioning implementation; the recommended single entry point is `build.bat ttd_setup`, which invokes it through the CMake target `recode_win_ttd_setup`.
- `TTD_APIS_PACKAGE_DIR` selects the restored NuGet API package and `TTD_RUNTIME_DIR` optionally supplies `TTDReplay.dll` and `TTDReplayCPU.dll` for test/runtime output.
- [`../../../core/contracts/debugger.cppm`](../../../core/contracts/debugger.cppm) defines `IReplayDebugSession` and the shared `IBaseDebugSession` boundary.
- [`dependencies`](dependencies) contains the pinned API manifest, copied CMake package/import library inputs, and runtime staging script owned by this service.

Replay is read-only with respect to the recorded process. Cursor position and replay stepping are mutable session state, while memory, registers, modules, and threads are snapshots at that position. Code breakpoints are session-owned logical entries; directional continue installs them as temporary TTD execute watchpoints on a private cursor, then updates the user's cursor at the next hit or trace boundary. Step Over advances the selected thread, observes its call callback, and uses a thread-filtered execute watchpoint at the call fall-through address. Step Out tracks nested calls through TTD call-return callbacks until the selected thread returns from its current frame; it does not depend on DbgHelp stack unwinding. Stack frames use DbgHelp with the current TTD register context, a registered `CBA_READ_MEMORY` callback, and cursor-backed reads. If DbgHelp returns only the current frame, a bounded 64 KiB stack scan adds caller frames only when the saved address belongs to a loaded module and recorded instruction bytes encode a CALL ending at that address. Module/PDB symbols are optional; unresolved frame names fall back to module names. The bounded fallback cannot recover tail calls or callers whose return addresses are not saved in the scanned range. Persistent data breakpoints and memory writes remain live-only.

The real backend has been compiled and exercised against the pinned Microsoft.TimeTravelDebugging.Apis 0.9.5 inputs and runtime DLLs owned by this service. Run `build.bat ttd_setup` to restore/update dependencies, then `build.bat ttd_replay` to require the real backend for an already prepared trace. Use `build.bat ttd_analysis` to compile the focused function-call and snapshot-analysis test executable, or add `--test` to prepare the fixture trace and run only that test executable. For a complete workflow, use `build.bat ttd_all`; it provisions missing dependencies, requires the prebuilt multi-thread debuggee in `tests/data`, records a temporary `.run`, and runs the full CTest suite through the real recorder and Replay API. It never rebuilds the fixture executable automatically. `TTD_APIS_PACKAGE_DIR` and `TTD_RUNTIME_DIR` remain explicit overrides for external installations.

The snapshot extractor currently creates runnable files only for its documented conservative Windows x64 subset in [`analysis/README.md`](analysis/README.md): register scalar arguments, scalar results, same-image scalar and pointer mocks, bounded straight-line accesses rooted at scalar pointer arguments or direct module-global addresses, and caller-observed pointer effects applied at mock boundaries. The focused test mode verifies real TTD callback pairing, pointer and global input/output bytes, write-before-read provenance, one observed pointer-mutation effect, and explicit unsupported results in the same trace pass.

To reproduce the dependency setup without any external repository path:

```powershell
build.bat ttd_setup
$env:TTD_APIS_PACKAGE_DIR = (Resolve-Path services\debugger\win_ttd\dependencies\Microsoft.TimeTravelDebugging.Apis.0.9.5).Path
$env:TTD_RUNTIME_DIR = (Resolve-Path services\debugger\win_ttd\dependencies\runtime\x64).Path
build.bat ttd_replay
```

The normal `build.bat all` remains the non-recording full build. `ttd_all` is intentionally explicit because it launches `ttd.exe` and records a temporary process execution.
