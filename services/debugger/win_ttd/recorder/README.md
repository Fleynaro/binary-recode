# Windows TTD Recorder

[`win_ttd.cppm`](win_ttd.cppm) implements the provider-neutral
[`ITraceRecorder`](../../../../core/contracts/trace_recorder.cppm) contract for
Microsoft Time Travel Debugging. It translates launch/attach targets, retention,
file-size limits, children, module filters, replay CPU support, and virtual CPU
configuration into TTD.exe process arguments. The generic request and lifecycle
vocabulary is defined in
[`core/domain/trace_recording.cppm`](../../../../core/domain/trace_recording.cppm)
and coordinated by
[`runtime/rpc/trace_recording.cppm`](../../../../runtime/rpc/trace_recording.cppm).

## Executable Selection and Invocation

The provider does not bundle or copy TTD.exe. The ReCode setting
`recode.traceRecorder.ttdExecutable` selects a custom executable when set; that
path is validated and used exactly as configured. An empty setting resolves
`TTD.exe` through the process `PATH`. The existing `TTD_EXE` environment variable
remains an explicit legacy override for command-line and integration-test use.
The provider checks that the selected file exists and has an `.exe` extension
before recording. It does not silently accept the Microsoft license.

The Windows implementation uses `CreateProcessW` with a correctly quoted
argument vector, `CREATE_NO_WINDOW`, a noninteractive standard input, bounded
diagnostic capture, and a unique `-onInitCompleteEvent`. Launch mode places
`-launch` last among TTD's mode options so the target and its arguments follow
it. Attach stop requests use TTD's `-stop <PID>` and never terminate the target.
An initialization timeout, access denial, missing executable, nonzero exit, or
missing `.run` artifact returns an actionable diagnostic with bounded recorder
output. TTD attach can leave injected recorder components in the process after
capture stops; users should not treat stop as a full detach.

The generic coordinator emulates maximum duration in the backend. TTD-native
settings remain behind capability metadata: maximum file size, rolling buffer,
child-process traces, module filters, replay CPU requirements, and virtual CPU
count. TTD child processes produce separate `.run` artifacts. TTD also creates a
`.out` diagnostic log beside each trace; the Output checkbox controls whether the
primary log is retained after capture, and an unchecked option removes it after
TTD has exited. The backend reserves both `.run` and `.out` names so a capture
never overwrites an existing sidecar. Ring buffer size is validated against Microsoft's documented 1–32,768 MB range. Virtual CPU
count defaults to TTD's default and is never silently lowered.

## Tests and Build

[`tests/win_ttd_tests.cppm`](tests/win_ttd_tests.cppm) covers command
translation/quoting, launch and attach modes, path resolution, provider health,
option validation, and unsupported platforms. The tests are registered in
[`tests/CMakeLists.txt`](tests/CMakeLists.txt); the provider target and
`ReCode::TtdRecorder` alias are defined in [`CMakeLists.txt`](CMakeLists.txt),
included by [`../CMakeLists.txt`](../CMakeLists.txt), and wired into the runtime
in [`../../../../runtime/rpc/CMakeLists.txt`](../../../../runtime/rpc/CMakeLists.txt).
Run `build.bat trace_recorder --test` for the focused provider suite. The opt-in
real-recorder path requires a test program and an installed TTD runtime; most
tests use no TTD.exe.

## Microsoft Reference

Invocation behavior follows Microsoft's [TTD.exe command-line documentation](https://learn.microsoft.com/en-us/windows-hardware/drivers/debuggercmds/time-travel-debugging-ttd-exe-command-line-util).
The service is Windows-only; non-Windows builds report an unsupported provider
state while preserving the generic contract for other recorder implementations.
