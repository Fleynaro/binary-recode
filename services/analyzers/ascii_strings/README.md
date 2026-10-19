# ASCII Strings

This directory ports `StringsAnalyzer` and its ASCII `StringSearcher` path. The independent
library is [`src/ascii_strings.cppm`](src/ascii_strings.cppm), the sparse n-gram scorer is
[`src/ascii_string_model.cppm`](src/ascii_string_model.cppm), and focused tests are in
[`tests/ascii_strings_tests.cppm`](tests/ascii_strings_tests.cppm). The executable fixture and
PyGhidra evidence are under [`tests/data/`](tests/data/).

[`CMakeLists.txt`](CMakeLists.txt) builds `analyzer_ascii_strings` and registers its GoogleTest
target. The module consumes only [`../shared/`](../shared/) and [`../../pe_loader/`](../../pe_loader/);
it does not duplicate PE parsing or instruction decoding.

The tests include a small function-boundary regression: after the fixture's exported entry function
is established, the whole-image string scan must leave its body ranges and instruction starts
unchanged. When `GHIDRA_INSTALL_DIR` provides `StringModel.sng`, the fixture asserts three ASCII user
strings, one UTF-16 string, eight PE export-name strings that Ghidra already defines before analysis,
and three linker section-name strings added by Ghidra 12.1.3's n-gram model. Existing import data
explains why native's raw empty-list string count differs from Ghidra's analyzer-added count. If the
model is unavailable, the analyzer logs this and uses its conservative legacy spelling filter. The
six-analyzer Stage 4 function oracle is
[`tests/data/test_ascii_strings_functions.json`](tests/data/test_ascii_strings_functions.json).

The fixture has two end-alignment checks. In the default run, `ascii_alignment_probe` has one zero byte after its
terminator and `ascii_protocol` has three; Ghidra and native include those complete runs so each reported extent
respects the default end alignment of four. Native also replaces explicit undefined data units when they occupy only
otherwise-valid zero padding, matching Ghidra's `getValidPadLength()` Listing gate. Pass
`--define-alignment-barrier` to the Ghidra fixture runner to place defined data in `ascii_protocol`'s candidate
padding; both engines then stop at the terminator and preserve that data.
The string's visible value still ends at its terminator even when its data extent includes alignment zeros.

The model-candidate fixture also isolates the GTA5 spelling `33s?33s?33s?33s?`. Running only Java `ASCII Strings`
rejects it even though the full GTA5 oracle contains a row at those bytes. The native focused test keeps it as a
negative control, so any future explanation of that row must account for the earlier Reference or imported Listing
state instead of attributing it to the Java string scanner.

The standalone pass also follows Ghidra's `Create Strings Containing Existing Strings` rule: it may replace one
strictly contained same-type string when that earlier Listing unit ends at the parent's unpadded terminator. This is
how the `ASCII Strings` pass consumes a suffix that `Reference` created after an interior operand reference. The
focused regression reuses the overlapping literal in the [Reference PE fixture](../reference/tests/data/test_reference.md),
then checks that the native final row begins at the parent and includes the same accepted end padding as Ghidra.
Same-start Reference strings and unrelated defined data remain protected.

Instruction conflicts use `AnalysisContext::instruction_range_overlaps`, which probes ordered neighbors for normal
disassembly and the exact page index for permissively overlapping code units. The analyzer also publishes periodic
initialized-byte scan progress through the shared analyzer work-progress callback; this is diagnostic state and does
not change string acceptance rules. After one complete scan, later data-listing events reuse its result because the PE
image's initialized bytes are immutable and the later events cannot reveal new byte candidates.
The analyzer span also records aggregate end-alignment decisions (accepted padding, missing/undefined listing units,
instruction barriers, and defined-data barriers) so full-image extent differences can be traced without per-string events.
PE resource payloads are a separate Listing barrier: Ghidra's PE importer creates typed data or a byte array for every
resource leaf, while the native Listing does not mirror those import-only units. The ASCII and UTF-16 scans therefore
index resource leaf ranges once and reject candidates that intersect them, including end-alignment padding. The focused
`test_ascii_resource.exe` fixture verifies this with an RCDATA payload that otherwise decodes as the model-valid UTF-16
string `Unknown`.

Porting boundaries and source-to-source evidence are recorded in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
