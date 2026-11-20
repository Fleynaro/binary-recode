# Core Tests

[`CMakeLists.txt`](CMakeLists.txt) registers the `core_domain_tests` GoogleTest executable. The root [`../../build.bat`](../../build.bat) wrapper provides the complete C++ build and test workflow.

- [`domain_tests.cppm`](domain_tests.cppm), [`event_codec_tests.cppm`](event_codec_tests.cppm), and [`contract_value_tests.cppm`](contract_value_tests.cppm) cover portable addresses, functions, events, and contracts. Domain tests also verify shared entity namespace inference for underscore, camel-case, acronym, and namespace-node prefixes, the six-entity support threshold, the two-character minimum namespace-component length, and that one namespace or its fields cannot multiply prefix support.
- [`event_codec_tests.cppm`](event_codec_tests.cppm) checks typed event construction, canonical event payloads, and durable record ownership.
- [`data_type_tests.cppm`](data_type_tests.cppm) covers canonical data-type descriptors.
- [`pcode_semantics_tests.cppm`](pcode_semantics_tests.cppm) covers the portable P-Code operation vocabulary and conservative effect classifications; its reviewed output is in [`reports/pcode-semantics.md`](reports/pcode-semantics.md).

Native CFG and High P-Code behavior is exercised at decompiler and RPC boundaries.
