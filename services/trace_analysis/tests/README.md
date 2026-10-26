# Trace Analysis Service Tests

This child module validates the provider-independent trace-analysis service without requiring any trace SDK. Its parent is [`../README.md`](../README.md); the containing service index is [`../../README.md`](../../README.md).

- [`trace_analysis_tests.cppm`](trace_analysis_tests.cppm) supplies synthetic absolute instruction batches and checks function/BB entry hits, duplicate catalog normalization, shared function/BB addresses, unknown-address filtering, executable ranges, no-target fast return, concurrent delivery, cancellation, and provider errors. It also exercises cross-origin difference/intersection/union, same-image validation, canonical-row validation, and a one-million-row merge.
- The JSON cases check exact compact output, full-analysis and generic-set round trips, stream APIs, malformed versions/types/ordering/duplicates, numeric overflow, leading zeros, trailing content, whitespace and field reordering, escaped ASCII digest input, and 100,000-row streaming input.
- [`CMakeLists.txt`](CMakeLists.txt) defines `trace_analysis_tests`, links the service/core modules and GoogleTest, and registers the executable with CTest.
- The parent [`../CMakeLists.txt`](../CMakeLists.txt) registers the service module sources and includes this test directory when `BUILD_TESTING` is enabled. The repository root [`../../../build.bat`](../../../build.bat) provides the focused command `build.bat trace_analysis --test`.
- This suite does not use TTD; native-provider coverage is in [`../../debugger/win_ttd/tests/trace_analysis_provider_tests.cppm`](../../debugger/win_ttd/tests/trace_analysis_provider_tests.cppm) and runs through `build.bat ttd_replay --test` when the pinned SDK/runtime is available.

The tests intentionally use an in-memory fake provider rather than a fixture event log, keeping the batch contract and the analysis service independently testable. The one-million-row operation exercises scale-shaped complexity in `RelWithDebInfo`; it is a correctness/load-shape check, not a published benchmark or a large-binary latency claim.
