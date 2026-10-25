# P-Code Emulator Tests

This directory validates the public P-Code machine adapter and architecture-neutral VM contracts with deterministic instruction groups and synthetic process state. The tests protect the service's supported behavior and its explicit stop/error contracts.

## Module Map

- [../README.md](../README.md) describes the emulator service boundary, build configuration, runtime limits, and compatibility status.
- [../pcode_machine.cppm](../pcode_machine.cppm) is the concrete machine factory exercised by these cases.
- [../pcode_session.cppm](../pcode_session.cppm) contains the operation dispatcher and process/thread state under test.
- [../pcode_debug_session.cppm](../pcode_debug_session.cppm) exposes the VM through the common live-debugger contract.
- [../../../core/contracts/virtual_machine.cppm](../../../core/contracts/virtual_machine.cppm) defines the generic session state and stepping contract.
- [CMakeLists.txt](CMakeLists.txt) declares the C++ module test source and registers the CTest executable.
- [../../../build.bat](../../../build.bat) is the supported build and test entry point.
- Parent service catalog: [../../README.md](../../README.md).

## Coverage

The test module includes bounded arithmetic, signed branching, zero-filled undefined reads with warnings, loop budgets, direct and recursive calls, structure and array memory access, snapshot child-call hooks, process/thread isolation, observer ordering, and operation/instruction/source-line stepping.

The tests do not claim complete Ghidra opcode, floating-point, SIMD, system-call, loader, or Windows API emulation. Unsupported semantics are expected to return diagnostics rather than fabricate results.

## Build and Dependencies

The tests are registered by the parent service CMake target and use GoogleTest from vcpkg. From the repository root, run build.bat pcode_emulator --test. No separate build directory or additional environment variable is required.