# Core Tests

[`CMakeLists.txt`](CMakeLists.txt) registers one `core_domain_tests` GoogleTest executable. The root
[`../../build.bat`](../../build.bat) wrapper provides the full C++ build and test workflow.

- [`domain_tests.cppm`](domain_tests.cppm), [`function_test_snapshot_tests.cppm`](function_test_snapshot_tests.cppm),
  [`abi_calling_convention_tests.cppm`](abi_calling_convention_tests.cppm), and
  [`contract_value_tests.cppm`](contract_value_tests.cppm) cover portable addresses, functions, ABI values, and
  contracts.
- [`event_codec_tests.cppm`](event_codec_tests.cppm) checks typed event construction, canonical event payloads, and
  durable record ownership.
- [`call_target_tests.cppm`](call_target_tests.cppm) protects the retained call-target codec and required-owner
  identity independently of native graph publication.
- [`struct_field_tests.cppm`](struct_field_tests.cppm) and [`struct_field_record_tests.cpp`](struct_field_record_tests.cpp)
  check the scalar field proposal codec, validation, and stable identity.
- [`type_aggregate_tests.cppm`](type_aggregate_tests.cppm) and
  [`type_aggregate_materializer_tests.cppm`](type_aggregate_materializer_tests.cppm) validate exact field membership,
  explicit overlap groups, completeness tokens, and user-selected materialization constraints.
- [`pcode_semantics_tests.cppm`](pcode_semantics_tests.cppm) covers the portable P-Code operation vocabulary and
  conservative effect classifications.
- [`data_type_tests.cppm`](data_type_tests.cppm) covers canonical data-type descriptors.

Reviewed deterministic outputs that remain part of these tests are listed in
[`reports/README.md`](reports/README.md). Native CFG and High P-Code behavior is exercised at the decompiler and RPC
boundaries rather than through persisted graph-hypothesis codecs.
