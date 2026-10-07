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
With `address_table_auto_label` enabled, only the table start and a retained
secondary index are named; pointed-to element labels remain disabled as in
Ghidra's `AddressTable.setLabels()` implementation. Imported/user table names
remain primary.
The Ghidra `Create Analysis Bookmarks` option maps to
`address_table_create_bookmarks` and defaults to enabled; the shared
`create_analysis_bookmarks` preference remains an additional global gate.
Nonempty scheduler events restrict scans to changed code/data addresses; a
memory-added event at a mapped block start scans that block. Reanalysis skips
accepted table and index ranges so it does not create shifted overlapping
records. The analyzer also skips candidate starts carrying an existing `Address Table` bookmark,
matching the original duplicate-detection guard. Association with a switch instruction and case-label/body repair
remain pending.

Implementation: [`src/create_address_tables.cppm`](src/create_address_tables.cppm)
Build/tests: [`CMakeLists.txt`](CMakeLists.txt)
Build wrapper: [`build.bat`](build.bat)
Focused tests: [`tests/create_address_tables_tests.cppm`](tests/create_address_tables_tests.cppm)
Fixture evidence: [`tests/data/`](tests/data/)
Shared parent APIs: [`../shared/`](../shared/)
Port evidence: [`GHIDRA_PORT.md`](GHIDRA_PORT.md)
