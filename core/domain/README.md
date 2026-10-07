# Core Domain

This directory contains immutable, serializable vocabulary shared by the C++23 services and runtime.

- [`domain.cppm`](domain.cppm) re-exports the individual value modules.
- Address identity and arithmetic are defined by [`address_space.cppm`](address_space.cppm), [`address.cppm`](address.cppm), [`address_range.cppm`](address_range.cppm), and [`address_factory.cppm`](address_factory.cppm).
- Decoded machine data is represented by [`instruction.cppm`](instruction.cppm), [`operand.cppm`](operand.cppm), [`pcode.cppm`](pcode.cppm), and [`flow.cppm`](flow.cppm).
- Hand-authored Low P-Code uses the concise operation and varnode factories in [`low_pcode.cppm`](low_pcode.cppm), which produce the same `PcodeOp` and `StorageLocation` values used at provider boundaries. `LOAD` and `STORE` keep their address-space selector in the canonical metadata field, while operation names such as `INT_ADD`, `COPY`, and `RETURN` mirror the Low P-Code listing.
- Portable decoder snapshots shared by Sleigh and decompiler adapters are represented by [`decoded_instruction.cppm`](decoded_instruction.cppm). The native runtime and frontend expose aliases to these values rather than defining parallel DTOs.
- `DecodedInstruction` is the transient numeric-address boundary; [`instruction.cppm`](instruction.cppm) remains the space-aware listing/persistence snapshot. [`services/sleigh/sleigh_runtime.cppm`](../../services/sleigh/sleigh_runtime.cppm) and [`services/decompiler/src/decompiler.cppm`](../../services/decompiler/src/decompiler.cppm) must alias the transient values instead of declaring service DTOs.
- [`instruction.cppm`](instruction.cppm) owns `materialize_decoded_instruction()`, the only raw-decoder-to-listing promotion boundary. Runtime ingestion uses it before emitting listing events; contracts keep raw decoder results separate from persisted identity-bearing instructions.
- Project snapshots are represented by [`memory_region.cppm`](memory_region.cppm), [`function.cppm`](function.cppm), [`reference.cppm`](reference.cppm), [`symbol.cppm`](symbol.cppm), and the data-type modules.
- [`function.cppm`](function.cppm) also builds deterministic basic-block leaders and directed target/fallthrough links from decoded instruction flow when no canonical CFG is available. The behavior is covered by [`../tests/domain_tests.cppm`](../tests/domain_tests.cppm), and persisted CFG snapshots are checked in [`../tests/event_codec_tests.cppm`](../tests/event_codec_tests.cppm).
- Decompiler output and exact native provenance are represented by [`decompilation.cppm`](decompilation.cppm). Its debugger-only instruction map adds SSA/storage data-flow associations and a separate nearest-source coverage layer without changing the exact Clang operation index. Functions without statement markup use their function declaration as the debugger source anchor.
- Strong identities, including [`OperationId`](identifiers.cppm), are defined in [`identifiers.cppm`](identifiers.cppm); operation identity is distinct from a trace ID, request ID, and project revision.
- [`data_type.cppm`](data_type.cppm) contains stable-ID fields, structure bit-field storage and bit ranges, enum members,
  function-signature parameters, and generated-file bindings. Complete event
  encoding is implemented by [`../events/type_events.cppm`](../events/type_events.cppm)
  and verified by [`../tests/data_type_tests.cppm`](../tests/data_type_tests.cppm).
- [`function_signature.cppm`](function_signature.cppm) is the canonical return,
  ordered-parameter, calling-convention, and ABI-storage model shared by analyzed
  functions and signature type application. It also carries the function-level
  documentation and parameter comments rendered in generated source. Function
  prototypes remain attached to their function unless an explicit signature data
  type is created.
- Debugger snapshots and transient stop/event values are represented by [`debugger.cppm`](debugger.cppm). They describe target semantics only and contain no DbgEng, Windows, GDB, LLDB, or remote-protocol types.
- [`runtime_library.cppm`](runtime_library.cppm) describes portable runtime-library initialization policies, target session/process identity, success results, and structured load failures without operating-system handle or loader types.
- Replay timeline values are represented by [`replay.cppm`](replay.cppm); positions are opaque sequence/step pairs because recorded timelines may contain gaps.
- Recorder requests/results are represented by [`trace_recording.cppm`](trace_recording.cppm): launch/attach targets, provider health and capabilities, opaque provider settings, generic full/rolling retention and duration/size limits, lifecycle events, completion reasons, and child artifact paths. These values intentionally contain no TTD command-line or operating-system concepts; provider translation is implemented in [`../../services/debugger/win_ttd/recorder/win_ttd.cppm`](../../services/debugger/win_ttd/recorder/win_ttd.cppm).
- [`address_factory.cppm`](address_factory.cppm) accepts the `space:0xHEX` representation emitted by [`address.cppm`](address.cppm), preserving round-trip parsing for service diagnostics.

The module is compiled by [`../CMakeLists.txt`](../CMakeLists.txt), re-exported by [`domain.cppm`](domain.cppm), and validated by [`../tests/domain_tests.cppm`](../tests/domain_tests.cppm). Runtime promotion into the listing snapshot is covered by [`../../services/sleigh/sleigh_service.cppm`](../../services/sleigh/sleigh_service.cppm); native frontend materialization is covered by [`../../services/decompiler/src/decompiler_impl.cppm`](../../services/decompiler/src/decompiler_impl.cppm) and its provider tests.

The types are adapted from the Java SoftwareModeling address/listing/p-code contracts and the native Ghidra `address.hh`, `pcoderaw.hh`, and `translate.hh` values. Domain code does not own a project, service, file, native engine, or database.

## Isolated Function Test Snapshots

[function_test_snapshot.cppm](function_test_snapshot.cppm) owns the portable schema for one observed invocation. It separates read-before-definition inputs, target-owned final outputs, call-attached mock effects, stable object aliases, ABI fingerprints, and completion status. Executable function-pointer slots are represented as object ID/offset relocations to stable module/RVA targets, allowing the SDK to install runtime trampolines without changing generated call expressions. Each mock call also records whether its source arguments are reliable enough to compare; this matters when a decompiler's indirect-call expression omits values left in volatile registers. The validate_function_test_snapshot() helper checks schema, object-graph, and executable-slot invariants before serialization or replay. The JSON reader, relocation materializer, and memory arena belong to the standalone patch SDK rather than core.

The request/response and extraction boundary are declared in [../contracts/trace_test_snapshot.cppm](../contracts/trace_test_snapshot.cppm). Tests in [../tests/function_test_snapshot_tests.cppm](../tests/function_test_snapshot_tests.cppm) cover schema-version rejection, object identities, pointer edges, call order, stable roots, nonempty ranges, and exception metadata. The module is registered in [../CMakeLists.txt](../CMakeLists.txt) and re-exported through [domain.cppm](domain.cppm).
