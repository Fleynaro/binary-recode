# Call Convention ID

Call Convention ID uses the native decompiler's structured prototype model to identify the convention of eligible functions. For Windows x64, the architecture reports the default register ABI as `__fastcall` even though the C printer suppresses the default token. The analyzer does not parse convention names from rendered C text.

- [`src/call_convention_id.cppm`](src/call_convention_id.cppm) contains the analyzer and its short-lived decompiler providers.
- [`tests/call_convention_id_tests.cppm`](tests/call_convention_id_tests.cppm) covers candidate filtering, signature preservation, and model recovery.
- [`tests/data/`](tests/data/) contains the original fixture and report.
- [`CMakeLists.txt`](CMakeLists.txt) defines the library and CTest target; [`build.bat`](build.bat) selects the focused build.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the Ghidra comparison and remaining model limits.
- [`../README.md`](../README.md) documents analyzer-family integration.
- [`../../decompiler/README.md`](../../decompiler/README.md) documents the structured frontend result.
- [`../../sleigh_runtime/README.md`](../../sleigh_runtime/README.md) documents the decoder dependency.

The current analyzer model does not expose all Ghidra eligibility inputs, including custom-storage and inline-function metadata. Its native provider is Windows x64-specific; other compiler models need architecture/compiler-spec context before their conventions can be inferred.
