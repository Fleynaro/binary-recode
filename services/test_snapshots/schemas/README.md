# Snapshot JSON Schemas

This directory publishes the two versioned JSON contracts used by the provider-independent recorder. The capture schema
describes upstream supplied roots, objects, bindings, memory cells, array counts, and access roles. The recorded snapshot
schema describes the canonical BASE, caller/callee boundary states, deltas, normalized references, and target LEAVE.

- [capture-schema.schema.json](capture-schema.schema.json) is Draft 2020-12 input documentation for one
  SnapshotCaptureSchema; cross-schema IDs and boundary lifetimes are validated by the typed core request validator.
- [function-snapshot.schema.json](function-snapshot.schema.json) is the complete Draft 2020-12 structural contract for
  the emitted recode.schema_function_snapshot version 1 document. The serializer also validates relational invariants
  such as object references, cell roles, patch bounds, and contiguous mock ordinals.
- The source definitions and examples are in
  [the provider-independent snapshot plan](../../../tasks/2026-10-14_15-36-11_provider-independent-snapshot-plan.md).

The tests parse both files as JSON and compare full generated output with reviewed fixed text baselines. No raw process
addresses, trace positions, operation IDs, or host paths belong in the persisted snapshot format.
