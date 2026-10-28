# ASCII Strings

This directory ports `StringsAnalyzer` and its ASCII `StringSearcher` path. The independent
library is [`src/ascii_strings.cppm`](src/ascii_strings.cppm), the sparse n-gram scorer is
[`src/ascii_string_model.cppm`](src/ascii_string_model.cppm), and focused tests are in
[`tests/ascii_strings_tests.cppm`](tests/ascii_strings_tests.cppm). The executable fixture and
PyGhidra evidence are under [`tests/data/`](tests/data/).

The analyzer follows Ghidra's one-time BYTE contract at priority 905: it scans initial `memory_added` and
`external_added` input once, and does not rescan after later `data_added` mutations. Shared
`AnalyzerDescriptor::one_time` state preserves this across repeated manager analysis calls and cache restoration.

[`CMakeLists.txt`](CMakeLists.txt) builds `analyzer_ascii_strings` and registers its GoogleTest
target. The module consumes only [`../shared/`](../shared/) and [`../../pe_loader/`](../../pe_loader/);
it does not duplicate PE parsing or instruction decoding.

The tests include a small function-boundary regression: after the fixture's exported entry function
is established, the whole-image string scan must leave its body ranges and instruction starts
unchanged. A valid Ghidra `StringModel.sng` is required for any candidate decision. When loading fails,
the analyzer emits a structured `model_unavailable` outcome and leaves existing strings/data unchanged;
configure `GHIDRA_INSTALL_DIR` or an explicit `ascii_model_file` instead of relying on a non-parity
fallback. The internal model-backed fixture asserts its 16 candidate strings; loader-imported header Data
and the separate Ghidra Stage 4 inventory are tracked independently. The six-analyzer Stage 4 function
oracle is
[`tests/data/test_ascii_strings_functions.json`](tests/data/test_ascii_strings_functions.json).

The fixture has end-alignment checks. In the default run, `ascii_alignment_probe` has one zero byte after its
terminator and `ascii_protocol` has three; Ghidra and native include those runs only when null termination is required
and each byte is mapped, zero-filled, and free of instruction, defined-data, or PE resource conflicts. Ghidra's Listing
returns a virtual undefined `DefaultDataType` code unit for mapped memory without stored instruction/data records, so
the native fixture's absent `DataObject` is equivalent to that implicit Listing unit. Native also replaces explicitly
modeled undefined data units when they occupy otherwise-valid padding. A zero end-alignment option is normalized to
one, as in Ghidra. Pass
`--define-alignment-barrier` to the Ghidra fixture runner to place defined data in `ascii_protocol`'s candidate
padding; both engines then stop at the terminator and preserve that data.
The string's visible value still ends at its terminator even when its data extent includes alignment zeros.

Initialized PE header regions are searched under the same option-dependent rule as other loaded memory: disabling
“Search Only in Accessible Memory Blocks” includes them, while enabling it requires at least one R/W/X permission.
Ghidra's PE importer also defines typed DOS, NT, and section-header Listing data within that readable block; the native
PE context imports those structures as `IMAGE_DOS_HEADER`, `IMAGE_RICH_HEADER`, `IMAGE_NT_HEADERS32/64`, and
`IMAGE_SECTION_HEADER` DataObjects. Header memory still passes the normal initialized/permission search filter, while
the shared string-creation conflict check rejects candidates that overlap these defined Listing units. The
model-backed diagnostic identified the DOS-stub text and a backtick-prefixed `.rdata` candidate; both overlap
imported header Data and are not new strings in Ghidra. The exact internal model-backed fixture total is 16. When
the model is unavailable, tests assert unchanged pre-run Listing counts rather than a guessed fallback count.

The model-candidate fixture also isolates the GTA5 spelling `33s?33s?33s?33s?` and a private punctuation-only
`!!!!!` candidate scored using a valid custom sparse model. Running only Java `ASCII Strings`
rejects it even though the full GTA5 oracle contains a row at those bytes. The native focused test keeps it as a
negative control, so any future explanation of that row must account for the earlier Reference or imported Listing
state instead of attributing it to the Java string scanner. The punctuation test verifies the model's score is the
candidate-quality decision even when the text contains no alphanumeric bytes.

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
