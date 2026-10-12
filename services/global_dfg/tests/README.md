# Global DFG Tests

This directory contains contract tests for sparse local graphs, CFG edge identity, SSA values, conservative effects,
late target links, profile-driven partial-register composition, stack-boundary conservatism, memory candidates,
telemetry, and report output.

- [CMakeLists.txt](CMakeLists.txt) creates global_dfg_tests, links the service and GoogleTest, and supplies generated
  and checked-in report roots.
- [global_dfg_tests.cppm](global_dfg_tests.cppm) covers the portable core contract and service/query behaviors.
- [global_dfg_integration_tests.cppm](global_dfg_integration_tests.cppm) adapts the irreducible-loop and overlapping-
  subregister Low P-code fixtures from the decompiler integration suite and adds a separate three-function transit
  case. The inputs are rebuilt as portable service fixtures; no decompiler state or recovered type metadata is used.
- [global_dfg_report_generator.cppm](global_dfg_report_generator.cppm) implements verify_function_report, which
  renders complete graph data, Mermaid CFG/DFG views, inputs, call boundaries, guards, and selected resolution traces.
- [reports/](reports/) stores deterministic Markdown goldens; generated copies are written below the build directory.
- Parent build and module registration are in [../CMakeLists.txt](../CMakeLists.txt). Tests use the existing
  ReCode::Core, ReCode::RuntimeTelemetry, GoogleTest, and ReCode::GlobalDfg dependencies.

Each test and helper documents the contract it verifies and why its assertions protect the graph or query semantics.
The focused suite verifies checked-in reports byte-for-byte. Its current tests do not yet cover every mandatory case in
the design matrix; known acceptance gaps are listed in the service README and task execution report.
