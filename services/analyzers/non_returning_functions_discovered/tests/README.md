# Discovered Analyzer Tests

This directory holds small behavioral regressions for `Non-Returning Functions - Discovered`. The parent [`CMakeLists.txt`](../CMakeLists.txt) registers them as `analyzer_non_returning_functions_discovered_tests`.

- [`non_returning_functions_discovered_tests.cppm`](non_returning_functions_discovered_tests.cppm) verifies repeated-caller thresholds, sequential fall-through indicators, target-only reachability, imported-call exclusions (including computed IAT edges), call-fixup precedence, late evidence, cancellation, no-return retraction, and removal of unreachable PE provider entries during damaged-flow repair.
- [`data/`](data/README.md) contains the C++ and MASM fixtures, MSVC build wrappers, Ghidra analysis script, executables, and expected reports.
- [`../src/`](../src/README.md) links these tests to the production module.
- [`../../shared/tests/`](../../shared/tests/) covers the context and scheduler contracts used by this analyzer; aggregate analyzer checks live in [`../../tests/`](../../tests/).

Run `.\build.bat non_returning_functions_discovered --test` from the repository root. Generate PyGhidra evidence only through [`../../../../scripts/run_ghidra_python.bat`](../../../../scripts/run_ghidra_python.bat).
