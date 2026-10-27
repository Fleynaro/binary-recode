# Create Address Tables

Ports `AddressTableAnalyzer` and the pointer-run portion of `AddressTable` from
[`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java)
and [`AddressTable.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java).

The analyzer scans initialized, searchable PE regions for aligned contiguous
32-bit or 64-bit pointers. It applies minimum-address, target-memory,
offcut, relocation, and maximum-distance checks before recording an
`AddressTableRecord`, address-valued pointer data units with one matching data
reference per cell, optional labels, and bookmarks. Table-driven
disassembly runs only when every destination is executable, is an instruction
start or passes a native one-instruction decode, and does not overlap defined
data or an instruction interior. It also splits runs at referenced interior cells, rejects targets
with a fall-through predecessor, and preserves Ghidra's direct-jump exception
for shared function interiors. `AnalysisContext` remains the sole owner of PE
and Sleigh state. When supplied by the processor adapter, a nonzero pointer
shift is applied to four-byte pointer values before target validation. For
tables shorter than 128 entries, a Java-compatible byte index immediately
after the pointer cells is retained on `AddressTableRecord` for switch analysis.
Before materialization, candidate bytes are scanned for Ghidra's possible-string
pattern: more than four printable UTF-16 code units, including the permitted tab,
carriage-return, and line-feed values. A table is truncated before the first
pointer cell whose first or fourth byte overlaps such a string.
Candidate runs stop at the first interior symbol or reference and can resume at
a later aligned entry. Existing undefined pointer arrays can be replaced while
undefined bytes outside the accepted table remain represented in the listing.
With offcuts disabled, a pointer to the interior of an existing data CodeUnit
also truncates the table at that entry, following `AddressTableAnalyzer.checkTable()`;
the listing snapshot answers this through the same sorted range index used for
other overlap checks. Dynamically created pointer cells retain their individual
unit starts so later tables distinguish a pointer-cell start from its interior.
The PE Load Config directory is also treated as a defined Listing range during
candidate validation. The context imports selected CFG pointer fields but does
 not model Ghidra's parent `IMAGE_LOAD_CONFIG_DIRECTORY64` CodeUnit, so CTA adds
the parsed, bounded record extent to its private collision index. Ghidra 12.3
uses the full 0x140-byte record in the integration fixture; the prior 12.1.3
fixed 0x100-byte span exposed its final 0x40 bytes incorrectly. Ghidra's PE
import also exposes default references from full-width relocations before
analyzers run. CTA indexes resolved DIR64 and HIGHLOW destinations privately
until `Data Reference` creates native reference entities. Incoming reference
destinations are indexed in sorted order and extended after
each newly materialized table and any table-driven disassembly. This makes data
references created by an earlier table visible to later candidates in the same
callback, matching Ghidra's live `ReferenceManager` boundary check without
rescanning the full reference list for each candidate. The same-pass index also
includes concrete targets from direct memory/address operands on instructions CTA
decodes itself. Ghidra exposes those operand references as soon as the instruction
is defined; native `Reference` publishes its reference entities in a later
callback. CTA records only the boundary in its private index, leaving reference
entity creation to `Reference`.
The analyzer emits a bounded start record and 30-second aggregate scan checkpoints
to Loki, including candidate and acceptance counts, so a watchdog stop still leaves
progress evidence before its in-flight span can be closed.
Changed ranges with no eligible relocation-backed candidate return before building
whole-program reference and listing snapshots. For nonempty ranges, the independent
read-only reference and listing snapshots can be built concurrently with
`address_table_index_workers: 2`; table validation and all context mutations remain
on the analyzer thread in address order. The option defaults to `1` for a serial
baseline and is capped at two workers because the analyzer has two independent
snapshot builders. After the first eligible callback, the sorted reference index
and initial instruction-range snapshot are retained for the rest of that manager
run. Appended reference destinations are indexed once, and newly added instruction
ranges are added from their code events; mutable data and address-table ranges are
refreshed per callback so later Listing replacements remain visible. Direct full
scans and code/memory removal events rebuild the cache, and `analysis_ended` releases
it so analyzer reuse cannot leak one program's indexes into another.
With `address_table_auto_label` enabled, only the table start and a retained
secondary index are named; pointed-to element labels remain disabled as in
Ghidra's `AddressTable.setLabels()` implementation. Imported/user table names
remain primary.
The Ghidra `Create Analysis Bookmarks` option maps to
`address_table_create_bookmarks` and defaults to enabled; the shared
`create_analysis_bookmarks` preference remains an additional global gate.
When relocation guidance is enabled and the PE has relocation entries, candidate
table starts are drawn from the sorted relocation-cell index. Ghidra rejects any
unrelocated cell under those same conditions, so this skips starts that cannot
form a table while preserving the pointer-run result. Images without relocation
guidance retain the exhaustive aligned-address scan.
Nonempty scheduler events restrict scans to changed code/data addresses; a
memory-added event at a mapped block start scans that block. Reanalysis skips
accepted table and index ranges so it does not create shifted overlapping
records. The analyzer also skips candidate starts carrying an existing `Address Table` bookmark,
matching the original duplicate-detection guard. Association with a switch instruction and case-label/body repair
remain pending.

Full-image scheduling can combine adjacent PE sections into one changed memory
range. CTA intersects that range with every initialized PE region before scanning,
so a range beginning in `.text` still covers later `.rdata` bytes without reading
past a region's initialized boundary. When CTA decodes targets from an all-code
table, it also allows newly committed instructions to re-enter earlier
`Reference`/`Data Reference` callbacks, matching Ghidra's late Listing updates.
The focused regression fixture is [`test_reference_cta_late_reference.exe`](../reference/tests/data/test_reference_cta_late_reference.exe),
with its source and build instructions in that folder.

Implementation: [`src/create_address_tables.cppm`](src/create_address_tables.cppm)
Build/tests: [`CMakeLists.txt`](CMakeLists.txt)
Build wrapper: [`build.bat`](build.bat)
Focused tests: [`tests/create_address_tables_tests.cppm`](tests/create_address_tables_tests.cppm)
Fixture evidence: [`tests/data/`](tests/data/)
Shared parent APIs: [`../shared/`](../shared/)
Port evidence: [`GHIDRA_PORT.md`](GHIDRA_PORT.md)
