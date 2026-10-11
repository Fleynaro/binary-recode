# Decompiler Switch Analysis

This analyzer runs the native decompiler's jump-table pipeline for every listed
indirect branch in an owning function. It persists only structured table targets
associated with that exact branch, adds computed-jump references, and rebuilds
the owner body after each table. Textual switch labels are not used as target
evidence because they can belong to another dispatch in the same function.
The analyzer does not infer targets from ABI conventions or a hardcoded fixture table.

- [`src/decompiler_switch_analysis.cppm`](src/decompiler_switch_analysis.cppm) contains the declaration and implementation.
- [`tests/decompiler_switch_analysis_tests.cppm`](tests/decompiler_switch_analysis_tests.cppm) covers parser behavior, a dense switch fixture, and both recovered `memset` tables in the analyzer integration executable.
- [`tests/data/`](tests/data/) contains the original switch fixture and report.
- [`CMakeLists.txt`](CMakeLists.txt) defines the library and test target.
- [`build.bat`](build.bat) selects the focused build from `build.bat`.
- [`../../decompiler/README.md`](../../decompiler/README.md) documents the frontend.
- [`../../sleigh_runtime/README.md`](../../sleigh_runtime/README.md) documents the decoder dependency.
- [`../README.md`](../README.md) documents analyzer integration.
