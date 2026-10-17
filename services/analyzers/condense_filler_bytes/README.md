# Condense Filler Bytes

Ports [`CondenseFillerBytesAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/analyzers/CondenseFillerBytesAnalyzer.java).
The analyzer samples the first undefined byte after each known function,
selects the most frequent value in Auto mode, counts contiguous undefined bytes,
and records matching runs as `alignment` data objects.

The scheduling contract mirrors Ghidra's `BYTE_ANALYZER`: new memory blocks and
external addresses trigger the pass. Function and data listing changes use
separate Ghidra task lists, so alignment data created by this pass cannot
schedule another whole-program boundary scan.

Boundary membership checks use the shared exact instruction-range query and a lower-bound lookup in the ordered data
map, so scanning each function does not traverse the full instruction and data listings. The first pass samples every
function; the materialization pass reuses those saved boundaries and visits only samples matching the selected filler
byte. It rechecks data ownership before counting each run because an earlier alignment object can cover a later saved
boundary. Both phases publish bounded work snapshots, and long filler runs check cooperative cancellation every
256 bytes.

The native declaration and implementation are in
[`src/condense_filler_bytes.cppm`](src/condense_filler_bytes.cppm). Build and
CTest registration are in [`CMakeLists.txt`](CMakeLists.txt); the incremental
wrapper is [`build.bat`](build.bat); focused tests are in
[`tests/condense_filler_bytes_tests.cppm`](tests/condense_filler_bytes_tests.cppm).
The executable fixture and PyGhidra evidence are under [`tests/data/`](tests/data/),
and shared model dependencies are under [`../shared/`](../shared/).
Porting details are in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
