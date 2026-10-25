# Core Domain

This module directory owns portable immutable values shared by backend services, event persistence, and frontends. Its
types describe program addresses and ranges, decoded instructions, functions, decompiler output, data types, and
content-addressed hypotheses. The domain does not own project lifecycle, persistence, native decompiler execution, or
UI state.

## Hypothesis Values

- [`hypothesis.cppm`](hypothesis.cppm) defines immutable proposition and derivation records, identity hashing,
  activation identifiers, and bounded payload-page values. It also names retired durable kinds so replay can retain old
  event history without exposing removed workflows through current queries.
- [`function_candidates.cppm`](function_candidates.cppm) defines body, name, and selection-preference records used by
  candidate lifecycle operations.
- [`call_target.cppm`](call_target.cppm) defines the retained direct and indirect call-target record codec. A producer
  needs exact native graph evidence, so current writers reject new rows while old records remain replayable.
- [`struct_field.cppm`](struct_field.cppm) retains the historical scalar field payload codec and validation helpers.
  `StructFieldHypothesis.v1` is retired for durable writes; old rows replay opaquely so their identities remain
  available to event history.
- [`type_aggregate.cppm`](type_aggregate.cppm) and [`type_aggregate_materializer.cppm`](type_aggregate_materializer.cppm)
  retain domain-level layout validation helpers. `TypeAggregateHypothesis.v1` is retired with its field dependency;
  historical records replay opaquely and remain hidden from current queries.

## Native Results and Memory Values

- [`decompilation.cppm`](decompilation.cppm) stores native C, High P-Code, instruction provenance, prototype queries,
  and native High control-flow blocks and edges. These are task results, not persisted graph hypotheses.
- [`abi_register_evidence.cppm`](abi_register_evidence.cppm) retains storage-level entry and call-boundary evidence.
- [`reference.cppm`](reference.cppm) defines persisted flow, data, scalar, stack, external, and Ghidra-compatible
  parameter reference kinds. Parameter references preserve the propagated argument-to-target relation emitted by
  constant propagation; event encoding uses stable text names instead of enum ordinals.
- [`pcode_opcode.cppm`](pcode_opcode.cppm) defines the portable P-Code operation vocabulary and conservative effect
  classifications.
- [`test_snapshot_schema.cppm`](test_snapshot_schema.cppm) defines caller-prepared object paths, ABI bindings, arrays,
  access roles, imported callee identities, and invocation limits; [`schema_function_snapshot.cppm`](schema_function_snapshot.cppm)
  defines the address-free BASE/call-delta/LEAVE record returned by the schema-driven service.

Addresses, functions, instructions, storage locations, and type descriptors are defined in their corresponding
`*.cppm` modules. [`domain.cppm`](domain.cppm) exports the public aggregate module, and
[`../CMakeLists.txt`](../CMakeLists.txt) registers the sources and dependencies.

[`address_space.cppm`](address_space.cppm) interns address-space names and stores only a canonical name pointer in each
`AddressSpaceId`. This keeps the millions of addresses and p-code varnodes in large native analyses compact while
preserving lexical ordering, equality, hashing, and the public `name()` value.

Codec and validation coverage lives in [`../tests/README.md`](../tests/README.md). The tests use
[`../tests/CMakeLists.txt`](../tests/CMakeLists.txt) and are built with the root [`../../build.bat`](../../build.bat)
wrapper.
