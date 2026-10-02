# Ghidra Port Status

## Port Status

This recorder is a new ReCode feature and does **not** port a Ghidra Java or C++
implementation. No Ghidra source is claimed as its behavior source. This file is
retained beside the module so the repository's port-status documentation does
not imply that trace recording came from Ghidra. The provider is an adapter for
Microsoft TTD.exe, based on Microsoft's published command-line behavior.

## ReCode Design and Evidence

- The portable value model and completion vocabulary are in
  [`../../../../core/domain/trace_recording.cppm`](../../../../core/domain/trace_recording.cppm).
- The provider boundary is
  [`../../../../core/contracts/trace_recorder.cppm`](../../../../core/contracts/trace_recorder.cppm).
- Generic session ownership, safe file naming, duration enforcement, and
  shutdown behavior are in
  [`../../../../runtime/rpc/trace_recording.cppm`](../../../../runtime/rpc/trace_recording.cppm).
- The Windows implementation and TTD argument mapping are in
  [`win_ttd.cppm`](win_ttd.cppm); command and provider tests are in
  [`tests/win_ttd_tests.cppm`](tests/win_ttd_tests.cppm).
- Target registration is in [`CMakeLists.txt`](CMakeLists.txt), with parent
  composition in [`../CMakeLists.txt`](../CMakeLists.txt), and focused test
  registration in [`tests/CMakeLists.txt`](tests/CMakeLists.txt).
- Runtime RPC methods and DTO details are documented in
  [`../../../../runtime/rpc/API.md`](../../../../runtime/rpc/API.md), and the
  provider workflow is described in [`README.md`](README.md).

## Compatibility and Limitations

The portable core exposes launch/attach targets, provider capabilities, opaque
provider configuration, limits, retention, events, results, and child trace
paths. TTD flags, process creation, PATH lookup, and the TTD initialization event
remain provider-specific. Maximum duration is emulated by the generic runtime
coordinator; maximum size, rolling capture, children, module selection, replay
CPU support, and virtual CPU count are advertised by the current provider.

The provider does not auto-accept TTD's license and does not terminate the target
when capture stops. Microsoft documents that an attached target may retain
injected TTD components after the stop operation. TTD creates its diagnostic
`.out` log automatically; the generic `keepDiagnosticLog` request controls
retention, and the Windows adapter removes the generated sidecar when retention
is disabled because the documented TTD CLI has no switch to suppress log creation.
Process discovery omits PID zero because Windows reports the System Idle Process
with an identifier that the attach contract cannot represent. This implementation
requires Windows and a separately installed TTD.exe. Future providers such as rr or Intel
PT should implement the same generic contract and advertise their own
capabilities; no cross-platform provider has been implemented here.

## Authoritative External Reference

[Microsoft: Time Travel Debugging - TTD.exe command line utility](https://learn.microsoft.com/en-us/windows-hardware/drivers/debuggercmds/time-travel-debugging-ttd-exe-command-line-util)
