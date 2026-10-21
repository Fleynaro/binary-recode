# Known Analyzer Source

This source directory implements the catalog-driven `Non-Returning Functions - Known` phase. Its parent module directory contains the CMake target, build wrapper, fixture tests, and Ghidra port record; the sibling [Discovered module](../../non_returning_functions_discovered/README.md) owns heuristic evidence.

- [`non_returning_functions_known.cppm`](non_returning_functions_known.cppm) declares and implements `KnownNoReturnFunctionsAnalyzer`, including the early priority, catalog matching, symbol eligibility, event handling, and telemetry.
- [`../../shared/src/non_returning_support.cppm`](../../shared/src/non_returning_support.cppm) provides shared reference indexes, the configured catalog reader, and caller-repair helpers used by both phases.
- [`../CMakeLists.txt`](../CMakeLists.txt) adds this module to `analyzer_non_returning_functions_known` and builds its focused tests.
- [`../tests/`](../tests/README.md) verifies the module against its Ghidra-generated PE fixture.

The module imports the existing analyzer runtime and observability facade. It uses only the standard library and the shared analyzer target; there is no new package configuration.
