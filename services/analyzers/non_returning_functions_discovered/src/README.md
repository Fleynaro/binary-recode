# Discovered Analyzer Source

This source directory implements the heuristic `Non-Returning Functions - Discovered` analyzer. Its parent module directory owns CMake registration, the build wrapper, tests, fixture data, and Java port evidence. The separate [Known module](../../non_returning_functions_known/README.md) owns catalog matching.

- [`non_returning_functions_discovered.cppm`](non_returning_functions_discovered.cppm) contains the analyzer interface, persistent evidence state, Ghidra-inspired post-call checks, target-only fallback, state reconciliation, and telemetry.
- [`../../shared/src/non_returning_support.cppm`](../../shared/src/non_returning_support.cppm) contains shared body ownership lookup, reference indexing, no-return catalog normalization, and caller-flow repair mechanics.
- [`../CMakeLists.txt`](../CMakeLists.txt) defines the production target and focused test executable.
- [`../tests/`](../tests/README.md) documents the regression suite and its PE oracle.

The module imports the analyzer runtime, the shared no-return support module, and OpenTelemetry. C++23 and the repository's MSVC/vcpkg toolchain are configured by the parent build; no new package is introduced.
