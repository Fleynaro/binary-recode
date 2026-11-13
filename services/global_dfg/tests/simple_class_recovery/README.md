# Simple Class Recovery Applied Example

This directory contains a test-only analysis client built on the public Global DFG service. It demonstrates how local
memory facts, interprocedural discriminator queries, bounded address reasoning, and evidence aggregation can support
a small class-like layout recovery experiment, including packed bitfields derived from Transparent value-flow routes.
The analyzer is intentionally not part of `ReCode::GlobalDfg`, is not
exported through Core contracts, and does not define the production type-recovery direction for the project.

## Contents

- [class_recovery.cppm](class_recovery.cppm) implements the bounded sample analyzer over immutable Global DFG graphs.
- [class_recovery_contracts.cppm](class_recovery_contracts.cppm) defines example-local candidate, policy, evidence, and
  recovered-layout records. This module is compiled only by the test target.
- [class_recovery_integration_tests.cppm](class_recovery_integration_tests.cppm) owns the large Low P-code program,
  packed-structure fixture, independent source-layout oracles, traversal assertions, telemetry assertions, and report
  renderers for both ordinary graph behavior and recovered byte/bit layouts.
- [class_recovery_boundary_integration_tests.cppm](class_recovery_boundary_integration_tests.cppm) covers overwritten
  self-pointer provenance and incompatible nested layouts reached through one allocator.
- [CLASS_RECOVERY.md](CLASS_RECOVERY.md) documents the sample algorithm, evidence model, precision limits, and reports.
- [reports/class_recovery/PackedStructBitFieldClassRecovery.md](reports/class_recovery/PackedStructBitFieldClassRecovery.md)
  compares the three recovered ranges `[0,3)`, `[3,10)`, and `[10,16)` against the fixture-only packed declaration
  and visualizes their exact extraction and computed update routes.
- [reports/class_recovery/PackedStructBitFieldClassRecoveryGlobalDfg.md](reports/class_recovery/PackedStructBitFieldClassRecoveryGlobalDfg.md)
  shows the full two-byte LOAD/STORE graph plus forward extraction and backward update value-flow diagrams.
- [reports/class_recovery/](reports/class_recovery/) contains the checked-in class and companion DFG snapshots owned
  by this example.
- [../README.md](../README.md) describes the complete Global DFG service test suite and its ordinary reports.
- [../../src/](../../src/) contains the production graph builder, query engine, and portable snapshot codec consumed
  by this example.
- [../../CMakeLists.txt](../../CMakeLists.txt) builds the production `ReCode::GlobalDfg` library; the parent
  [tests/CMakeLists.txt](../CMakeLists.txt) compiles this example into the test-only `global_dfg_tests` executable.
- [../../build.bat](../../build.bat) is the focused service build wrapper. Its `global_dfg` mode builds the library and
  test target; add `--test` and `--gtest_filter=GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.*` to run
  these tests.

## Build and dependencies

The example uses the existing C++23 module toolchain, `ReCode::GlobalDfg`, `ReCode::Core`, runtime telemetry,
GoogleTest, and the shared report-snapshot helper. It adds no package dependency. The integration executable uses the
same focused CMake/CTest registration as the Global DFG service suite, so the example is validated alongside the
graph contract it consumes while remaining absent from the production library artifact.

Class-focused and ordinary DFG reports for these fixtures are generated beneath
`build/test-reports/simple_class_recovery/` and compared against the goldens beside this module. Other Global DFG
fixtures continue to use `tests/reports/` and `build/test-reports/global_dfg/`.
