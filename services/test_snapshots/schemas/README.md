# Snapshot JSON Schemas

This directory publishes the versioned JSON contracts used by the provider-independent recorder. The capture schema
describes roots, objects, bindings, memory cells, array counts, and access roles. The prepared recording schema adds the
target identity, ABI, limits, call/return selectors, and every target/callee capture route. The recorded snapshot schema
describes the canonical BASE, caller/callee boundary states, deltas, normalized references, and target LEAVE.

- [capture-schema.schema.json](capture-schema.schema.json) is Draft 2020-12 input documentation for one
  SnapshotCaptureSchema; cross-schema IDs and boundary lifetimes are validated by the typed core request validator.
- [function-snapshot.schema.json](function-snapshot.schema.json) is the complete Draft 2020-12 structural contract for
  the emitted recode.schema_function_snapshot version 1 document. The serializer also validates relational invariants
  such as object references, cell roles, patch bounds, and contiguous mock ordinals. Persisted RPC snapshots include a
  relative `schemaPath` into their sibling `schemas/` directory; the property remains optional for in-memory recorder
  serialization.
- [recording-schema.schema.json](recording-schema.schema.json) describes the separate address-free schema artifact
  exported under `build/tests/snapshots/schemas`. Its module symbol/RVA roots, pointer steps, cell extents, read/write
  roles, and callee boundary mappings explain how the recorder formed the observed state. The snapshot service parses
  this same version-one contract for user-selected schemas and applies the typed request validator before execution.
- The source definitions and examples are in
  [the provider-independent snapshot plan](../../../tasks/2026-10-14_15-36-11_provider-independent-snapshot-plan.md).

Tests parse the published contracts and compare complete generated snapshot/schema text with reviewed fixed baselines.
Schema references are relative `schemas/<filename>` paths. No raw process addresses, trace positions, operation IDs, or
host paths belong in either persisted artifact.
