# Analyzer tests

[`data_referenced_function_discovery_tests.cppm`](data_referenced_function_discovery_tests.cppm) verifies that a
non-executable-memory data reference creates an undefined function through the common context path, repeated callbacks
do not duplicate it, executable-code references are ignored, existing ordinary functions remain ordinary, and the
descriptor runs after the main reference/function-discovery work.

The tests use `ReCode::AnalyzerTestSupport` and GoogleTest. Build
`analyzer_data_referenced_function_discovery_tests` and run
`ctest --test-dir build -R "^analyzer_data_referenced_function_discovery_tests$" --output-on-failure` from the
repository root. The module target and source overview are in [`../README.md`](../README.md); the parent analyzer build
registration is [`../../CMakeLists.txt`](../../CMakeLists.txt).
