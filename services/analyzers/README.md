# Analyzer Services

Analyzer services implement business algorithms behind [`../../core/contracts/analyzer.cppm`](../../core/contracts/analyzer.cppm). Runtime scheduling, trigger coalescing, dependency ordering, and commit serialization live under [`../../runtime/analysis`](../../runtime/analysis/README.md).

- [`entry_materialization.cppm`](entry_materialization.cppm) verifies the real loader/Sleigh materialization used by the project path. It reads the function total from a one-row page and counts chunk-backed instruction candidates from the bounded listing provider, falling back to the legacy instruction page when needed. It does not copy complete collections or fail when a binary has more than 4,096 instructions.
- The entry-materialization analyzer emits only an empty-state diagnostic and declares no reusable content fingerprint; complete model tokens remain reserved for analyzers whose outputs depend on the full collection contents.
- The migrated analyzer directories under this directory retain their original algorithms, fixtures, and tests; runtime scheduling is supplied through canonical snapshots and mutation proposals.

## Implementation Reviews

- [Default analyzer comparison with original Ghidra Java](review/2026-10-15_10-32-44_default_java_compatibility.md) covers all 23 enabled phases, shared body/flow contracts, measured GTA5 oracle symptoms, and a prioritized repair plan. The review distinguishes confirmed source differences from unverified causal attribution.
