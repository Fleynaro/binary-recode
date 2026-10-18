# ASCII Strings

This directory ports `StringsAnalyzer` and its ASCII `StringSearcher` path. The independent
library is [`src/ascii_strings.cppm`](src/ascii_strings.cppm), and focused tests are in
[`tests/ascii_strings_tests.cppm`](tests/ascii_strings_tests.cppm). The executable fixture and
PyGhidra evidence are under [`tests/data/`](tests/data/).

[`CMakeLists.txt`](CMakeLists.txt) builds `analyzer_ascii_strings` and registers its GoogleTest
target. The module consumes only [`../shared/`](../shared/) and [`../../pe_loader/`](../../pe_loader/);
it does not duplicate PE parsing or instruction decoding.

The tests include a small function-boundary regression: after the fixture's exported entry function
is established, the whole-image string scan must leave its body ranges and instruction starts
unchanged. The six-analyzer Stage 4 function oracle is [`tests/data/test_ascii_strings_functions.json`](tests/data/test_ascii_strings_functions.json).

Instruction conflicts use `AnalysisContext::instruction_range_overlaps`, which probes ordered neighbors for normal
disassembly and the exact page index for permissively overlapping code units. The analyzer also publishes periodic
initialized-byte scan progress through the shared analyzer work-progress callback; this is diagnostic state and does
not change string acceptance rules. After one complete scan, later data-listing events reuse its result because the PE
image's initialized bytes are immutable and the later events cannot reveal new byte candidates.

Porting boundaries and source-to-source evidence are recorded in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
