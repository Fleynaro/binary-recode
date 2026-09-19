# Ghidra Port Evidence

The canonical values in [`domain`](domain/README.md) consolidate behavior studied in Ghidra Java `ghidra.program.model.address`, `ghidra.program.model.listing`, `ghidra.program.model.pcode`, and native decompiler `address.hh`, `pcoderaw.hh`, and `translate.hh`. The event payload helpers preserve the source/priority/provenance distinctions used by `Symbol`, `Function`, `Reference`, `MemoryBlock`, and analyzer result objects.

This is an independent C++23 value layer, not a runtime wrapper around Java objects or the old mutable `AnalysisContext`. All values are copyable snapshots or explicit non-owning views; persistence and native engine ownership remain outside core.

## Data-Type Port Status

`domain/data_type.cppm` transfers the identity, layout, child ordering, enum,
typedef, and function-signature snapshot concepts from
`Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java`,
`Structure.java`, `Composite.java`, `Enum.java`, `TypedefDataType.java`, and
`FunctionDefinition.java`. `events/type_events.cppm` provides a deterministic
snapshot encoding and generated-header binding corresponding to the durable
change boundary represented by Ghidra's `DataTypeManager`.

Complete immutable DTO coverage and codec tests are present in
[`domain/data_type.cppm`](domain/data_type.cppm) and
[`tests/data_type_tests.cppm`](tests/data_type_tests.cppm). Mutable manager
transactions, conflict resolution/source archives/universal IDs, normalized
child SQLite indexes, and analyzer-provider promotion remain partial and are
implemented by the runtime layers documented in
[`../runtime/README.md`](../runtime/README.md). The C++ layer has no runtime
dependency on those Java classes.
