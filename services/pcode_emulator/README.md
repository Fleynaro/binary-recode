# P-Code Emulator

The P-Code emulator executes the Low P-Code already attached to ReCode decoded machine instructions. It owns a concrete, bounded VM session and exposes it through generic virtual-machine contracts. Snapshot verification and the live-debug adapter use the same execution state.

This implementation is a partial, ReCode-owned emulator. It does not claim parity with Ghidra's emulator or a complete guest operating system.

## Module Map

| Path | Responsibility |
| --- | --- |
| [../README.md](../README.md) | Parent service catalog and service ownership boundary. |
| [../../core/contracts/virtual_machine.cppm](../../core/contracts/virtual_machine.cppm) | Architecture-neutral program, process/thread, memory, stepping, hook, observer, and execution contracts. |
| [CMakeLists.txt](CMakeLists.txt) | C++23 emulator library and conditional test registration. |
| [pcode_machine.cppm](pcode_machine.cppm) | Converts decoded instruction operands into generic VM instructions and creates sessions. |
| [pcode_session.cppm](pcode_session.cppm) | Executes operations, manages process and thread state, enforces limits, and emits observations and telemetry. |
| [pcode_debug_session.cppm](pcode_debug_session.cppm) | Adapts VM state to the common live debugger contract. |
| [tests/CMakeLists.txt](tests/CMakeLists.txt) | Declares the test module and registers its executable with CTest. |
| [tests/pcode_emulator_tests.cppm](tests/pcode_emulator_tests.cppm) | Eleven focused cases for arithmetic, branches, memory, loops, calls, recursion, structures, arrays, hooks, isolation, observations, and stepping. |
| [../../runtime/rpc/service/pcode_snapshot_rpc.cppm](../../runtime/rpc/service/pcode_snapshot_rpc.cppm) | Reconstructs snapshot state and schema, runs the oracle comparison, and creates snapshot-backed debugger sessions. |
| [../../runtime/rpc/debugger_sessions.cppm](../../runtime/rpc/debugger_sessions.cppm) | Shared session registry that adopts VM-backed live sessions. |
| [../../services/decompiler/src/interface_pcode.cppm](../../services/decompiler/src/interface_pcode.cppm) | Imported scalar P-Code operation behavior used by the service. |
| [../../observability/cpp/telemetry.cppm](../../observability/cpp/telemetry.cppm) | Shared structured logs, spans, and operation context. |
| [../../build.bat](../../build.bat) | Supported focused build entry point and target selection. |

The tests child directory owns only the emulator test module and its CMake registration. The service has no child runtime or platform-specific implementation directory.

## Dependencies and Composition

The library target is ReCode::PcodeEmulator. It links ReCode::Core for generic VM contracts and decoded instructions, ReCode::Decompiler for imported scalar operation behaviors, and ReCode::Observability for bounded telemetry. The test executable is built only when BUILD_TESTING is enabled and links GoogleTest through vcpkg's GTest::gtest_main.

The RPC target links this library and owns project snapshot parsing and session registry integration. The service itself does not depend on RPC, VS Code, or the snapshot JSON schema.

## Build and Tests

Run the focused module build from the repository root:

- build.bat pcode_emulator builds the emulator library.
- build.bat pcode_emulator --test builds it and runs pcode_emulator_tests.
- build.bat rpc incrementally builds the snapshot RPC and the existing runtime RPC target.

CMake configuration is owned by the root project and services/CMakeLists.txt. Dependencies are installed and resolved through vcpkg. No service-specific environment variable is required.

## Current Behavior and Limits

The program adapter preserves each original machine instruction address and ordered Low P-Code operations. VM memory belongs to a process; registers, temporaries, stacks, and call frames belong to a thread. Runs are bounded by operation, call-depth, memory, and retained-diagnostic limits. Undefined data reads yield zero and add a warning event.

Scalar operations use the imported behavior table where the service has a concrete path. `SUBPIECE` accepts its byte-offset input at a different width from the value being sliced, matching Low P-Code's operand contract. The current scalar evaluator is limited to 64-bit values. Floating-point operations, several special P-Code operations, architecture-specific user operations, and unsupported operand shapes return explicit errors. The snapshot ABI adapter currently targets the Windows x64 snapshot format. Snapshot child calls are intercepted from recorded call data; this is deterministic hook replay, not execution of the callee body. Unknown external calls do not gain host operating-system behavior.

Source-line stepping needs source locations on the VM program. When a program has no source mapping, stepping advances through an original instruction boundary. The DAP adapter does not offer reverse execution for snapshot VM sessions.

See [GHIDRA_PORT.md](GHIDRA_PORT.md) for the reviewed Ghidra behavior, compatibility decisions, and feature-by-feature port status.
