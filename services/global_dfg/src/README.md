# Global DFG Source Modules

The source modules implement a Low P-code-only function graph builder and a read/write-locked project-local service.

- [global_dfg_builder.cppm](global_dfg_builder.cppm) validates and orders the function input, constructs basic blocks
  and exact edge occurrences, snapshots operations, places sparse entries, edge-indexed PHIs and explicitly profiled
  partial-register compositions lazily, traces local input reads back to original entry slices, marks demanded call
  effects, and indexes memory facts and local guards.
- [global_dfg_service.cppm](global_dfg_service.cppm) publishes immutable local graphs, stores versioned call-target
  sets, maintains reverse caller indexes, and implements register, stack, memory, summary, slice, context, and
  discriminator queries. Stack queries can normalize real Low P-code SP-relative LOAD/STORE addresses, while
  finite input-summary worklists treat closed call-cycle revisits as the no-consumer base state and preserve Unknown
  for incomplete targets or exhausted budgets. Register-preservation summaries use a descending worklist over the
  reachable call graph, with bounded cache entries keyed by transitive graph and target revisions; recursive cycles
  converge unless a member writes the queried storage. Value-specific output and MemorySSA still use bounded
  recursive queries. Global slices preserve storage/call/guard context and return typed dependency edges. Its
  `backward_value_flow` and `forward_value_flow` queries additionally propagate selected bit intervals through
  reviewed P-code transfer rules, range-projected memory components, and resolver-proven call argument/return links.
  They keep arithmetic influence separate from bit equality, preserve P-code/memory/call witnesses, and use the
  explicit function-input data byte order for partial memory-fragment projections; absent layout facts remain
  unresolved. Unequal-width call effects stay unresolved without an explicit ABI bit-range rule. Nested
  context queries carry object bindings and supported tag predicates across caller edges without cloning local
  graphs.
- [class_recovery.cppm](class_recovery.cppm) consumes graph and discriminator queries to recover generic object and
  nested-layout fields from bounded pointer-address expressions, machine reads/writes, and caller guards. It tracks
  exact array strides, groups tag-specific ranges into variants, shares nested targets only when pointer paths and
  structural byte ranges agree across candidate families, and emits partial reasons, spans, and structured logs.
- [global_dfg_snapshot_codec.cppm](global_dfg_snapshot_codec.cppm) owns schema-versioned JSON encoding and decoding
  for portable source snapshots and call-target overlays; it deliberately serializes canonical Low P-code inputs,
  optional data byte order, and call targets, then rebuilds derived graph IDs on load.
- The graph service contract is [../../../core/contracts/global_dfg.cppm](../../../core/contracts/global_dfg.cppm); the
  recovery request/result contract is
  [../../../core/contracts/global_dfg_class_recovery.cppm](../../../core/contracts/global_dfg_class_recovery.cppm).
- Parent configuration is [../CMakeLists.txt](../CMakeLists.txt); the source files are exported through the
  recode_global_dfg CMake module file set.
- Dependencies are the core domain/contracts, runtime telemetry API, project standard module target, and the existing
  vcpkg `nlohmann-json` package. The service has no direct decompiler link or Ghidra native pointer dependency.
- Focused tests and report generation are in [../tests/README.md](../tests/README.md).

Every source module begins with an in-file purpose comment and keeps its public and private declarations documented
near the code that owns each behavior.
