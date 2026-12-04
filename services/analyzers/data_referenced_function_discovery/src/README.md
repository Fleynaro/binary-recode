# Analyzer implementation

[`data_referenced_function_discovery.cppm`](data_referenced_function_discovery.cppm) declares the late
`Data Referenced Function Discovery` callback, combines current-run references with bounded persisted memory-reference
pages, rejects non-mapped/executable-source and non-executable-target cases, and delegates function creation to the
shared `AnalysisContext::create_function` path with the undefined flag and stable provenance.

The module is compiled by the parent [`../CMakeLists.txt`](../CMakeLists.txt) into
`analyzer_data_referenced_function_discovery`. It depends on `ReCode::AnalyzerShared`, whose relevant implementation is
[`../../shared/src/analyzer_context.cppm`](../../shared/src/analyzer_context.cppm). The analyzer tests live in
[`../tests/`](../tests/); target and CTest details are documented in the parent
[`../README.md`](../README.md).
