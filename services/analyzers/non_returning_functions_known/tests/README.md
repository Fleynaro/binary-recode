# Known Analyzer Tests

This directory holds the focused tests for the early name-catalog analyzer. The test executable is registered by the parent [`CMakeLists.txt`](../CMakeLists.txt) as `analyzer_non_returning_functions_known_tests`.

- [`non_returning_functions_known_tests.cppm`](non_returning_functions_known_tests.cppm) checks catalogued names, late Function ID rename handling, bookmark creation, independent Known/Discovered option gates, computed-call fall-through for known no-return IAT operands while preserving their external `READ` references, and manager rescheduling after a higher-priority name producer.
- [`data/`](data/README.md) contains the native fixture source, build script, generated executable, Ghidra runner, and expected report.
- [`../src/`](../src/README.md) links these tests to the production implementation.
- [`../../shared/tests/`](../../shared/tests/) and [`../../tests/`](../../tests/) contain broader shared-context and aggregate analyzer coverage.

Run the target through `.\build.bat non_returning_functions_known --test` from the repository root. Fixture generation uses the Windows MSVC linker; Ghidra Python scripts must be started through [`../../../../scripts/run_ghidra_python.bat`](../../../../scripts/run_ghidra_python.bat).
