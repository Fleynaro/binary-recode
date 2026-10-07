# Decompiler Parameter ID

Decompiler Parameter ID analyzes bounded function bodies with the native decompiler and commits structured parameter measurements when the result is usable. It consumes native `ParamIDAnalysis` input varnodes as well as final prototype facts, preserves existing ABI storage and types when measurements are only width-based, and records completion atomically with the signature update.

- [`src/decompiler_parameter_id.cppm`](src/decompiler_parameter_id.cppm) contains the analyzer and its memory, p-code, and committed-callee-prototype providers.
- [`tests/decompiler_parameter_id_tests.cppm`](tests/decompiler_parameter_id_tests.cppm) covers storage/type preservation, source priority, and completion state.
- [`tests/data/`](tests/data/) contains the PE fixture, source, and original Ghidra report.
- [`CMakeLists.txt`](CMakeLists.txt) defines the library and CTest target; [`build.bat`](build.bat) selects the focused build.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) documents the Java/native comparison and the remaining call-graph, return, option, architecture, and split-storage gaps.
- [`../../decompiler/README.md`](../../decompiler/README.md) documents the frontend's structured prototype and ParamID result fields.
- [`../../sleigh_runtime/README.md`](../../sleigh_runtime/README.md) documents the decoder dependency.
- [`../README.md`](../README.md) documents analyzer-family integration.
