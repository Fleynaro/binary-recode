# Decompiler Switch Analysis

This analyzer runs the native decompiler's jump-table pipeline for every listed
indirect branch in an owning function. It persists only structured table targets
associated with that exact branch, adds computed-jump references, and rebuilds
the owner body after each table. Textual switch labels are not used as target
evidence because they can belong to another dispatch in the same function.
The analyzer does not infer targets from ABI conventions or a hardcoded fixture table.
If a recovered table includes executable destinations outside the owner's body envelope, the analyzer rejects the whole
table; otherwise plausible local destinations from a speculative table walk could merge unrelated body ranges.

It uses Ghidra's `CODE_ANALYSIS` scheduling priority (`400`). This lets switch recovery inspect established function
bodies before late speculative analyzers such as Aggressive Instruction Finder.

`AnalysisContext` incrementally maintains a sparse address-sorted index of indirect-branch instructions as code is
inserted or removed; this avoids rescanning the multi-million-instruction Listing on each callback. Context checkpoints
persist the index (schema 10), so restoring a GTA-sized analysis does not rebuild it. The index retains at most two
million branch addresses (about 160 MiB conservative node budget); if insertion allocation fails or the bound is
reached, it is marked incomplete and the analyzer falls back to exact Listing traversal rather than missing targets.
For normal complete indexes, switch analysis queries only branches inside each candidate function's body ranges.
Newly decoded switch cases update the index at insertion time. Bounded progress snapshots count candidate functions,
queried branches and rare fallback Listing visits separately.

The analyzer uses Ghidra's INSTRUCTION contract: `code_added` and `flow_changed` events at priority 400. It checks only
BRANCHIND starts present in the event's address set, then maps those starts to owning functions; a function-added event
alone is not switch-analysis input. Branches without an existing native owner are still a known partial gap versus
Ghidra's temporary `UndefinedFunction`/SimpleBlock handling.

The exact range and checkpoint regressions, the focused DSA executable, and the complete 33-executable analyzer suite
pass with this index. A post-fix GTA5 runtime measurement remains pending; the previous 38-minute scan is pre-fix.

- [`src/decompiler_switch_analysis.cppm`](src/decompiler_switch_analysis.cppm) contains the declaration and implementation.
- [`tests/decompiler_switch_analysis_tests.cppm`](tests/decompiler_switch_analysis_tests.cppm) covers parser behavior, dense and fragmented-body switch fixtures, an eight-case and a 127-entry call-bearing switch, both recovered `memset` tables, exact Ghidra body ranges for integration switch functions, and a GTA5-shaped malformed-map regression.
- [`tests/data/`](tests/data/) contains native/Ghidra fixtures for ordinary dispatch, a 127-entry call-bearing table in executable memory, and incomplete GTA5-shaped selector maps.
- [`CMakeLists.txt`](CMakeLists.txt) defines the library and test target.
- [`build.bat`](build.bat) selects the focused build from `build.bat`.
- [`../../decompiler/README.md`](../../decompiler/README.md) documents the frontend.
- [`../../sleigh_runtime/README.md`](../../sleigh_runtime/README.md) documents the decoder dependency.
- [`../README.md`](../README.md) documents analyzer integration.
