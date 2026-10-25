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

For large programs, the analyzer builds one address-sorted index of listed indirect-branch instructions, then selects
only the entries inside each candidate function's exact body ranges. A newly decoded switch case refreshes that index
before the analyzer checks the function's remaining dispatches. Bounded progress snapshots report the indexed
instruction count and candidate functions examined, so the CLI remains informative during large passes.

- [`src/decompiler_switch_analysis.cppm`](src/decompiler_switch_analysis.cppm) contains the declaration and implementation.
- [`tests/decompiler_switch_analysis_tests.cppm`](tests/decompiler_switch_analysis_tests.cppm) covers parser behavior, dense and fragmented-body switch fixtures, an eight-case and a 127-entry call-bearing switch, both recovered `memset` tables, exact Ghidra body ranges for integration switch functions, and a GTA5-shaped malformed-map regression.
- [`tests/data/`](tests/data/) contains native/Ghidra fixtures for ordinary dispatch, a 127-entry call-bearing table in executable memory, and incomplete GTA5-shaped selector maps.
- [`CMakeLists.txt`](CMakeLists.txt) defines the library and test target.
- [`build.bat`](build.bat) selects the focused build from `build.bat`.
- [`../../decompiler/README.md`](../../decompiler/README.md) documents the frontend.
- [`../../sleigh_runtime/README.md`](../../sleigh_runtime/README.md) documents the decoder dependency.
- [`../README.md`](../README.md) documents analyzer integration.
