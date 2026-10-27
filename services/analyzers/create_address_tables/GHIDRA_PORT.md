# Ghidra Port Evidence

This document records the port of **Create Address Tables** and links its
source, build target, tests, fixture, and shared model boundary.

The native source is [`src/create_address_tables.cppm`](src/create_address_tables.cppm),
the target is [`CMakeLists.txt`](CMakeLists.txt), the wrapper is [`build.bat`](build.bat),
and the focused tests are [`tests/create_address_tables_tests.cppm`](tests/create_address_tables_tests.cppm).
Shared dependencies are documented in [`../shared/README.md`](../shared/README.md).

## Original Sources

Original source paths below are relative to `GHIDRA_SOURCE_DIR`.

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java`
  supplies `canAnalyze()`, searchable-memory filtering, defined-code filtering,
  option defaults, table iteration, table processing, bookmarks, and valid-code
  disassembly.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java`
  supplies pointer decoding, alignment, minimum-address, memory, relocation,
  collision, distance, table truncation, and function-entry rules.
- `Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/LoadConfigDirectory.java`
  supplies the versioned Load Config size and pointer-field layout imported
  before byte analyzers run.
- `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/util/PseudoInstruction.java`
  supplies `getOperandReferences()`, which materializes a concrete decoded
  operand target as a default-source memory reference when the instruction is
  committed to the Listing.
- `Ghidra/Features/Base/src/test/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzerTest.java`
  supplies the undefined pointer-run, reference-split, minimum-size, and bookmark test contracts.

## Transferred Behavior

- PE32 and PE32+ pointer widths are selected from the loader's optional header.
- Four-byte pointer cells apply the configured compiler data-organization shift before
  mapped-memory validation; eight-byte cells retain the original unshifted value.
- Search is restricted to initialized regions having at least one read/write/
  execute permission, with table-start and pointer-target alignment enforced.
- When relocation guidance is enabled and parsed relocations are present, candidate
  table starts are enumerated from the relocation-cell index. This is equivalent
  to the Java `isValidRelocationAddress()` gate: every accepted table entry must
  occupy a relocation cell. The same sorted index also makes each per-cell guard
  logarithmic instead of rescanning all relocation blocks.
- Incoming reference destinations are kept as an incrementally refreshed sorted
  index. `AddressTable.getEntry()` asks for the next reference after each table
  start; binary-searching that index preserves the same boundary while avoiding a
  full reference-list scan per candidate.
- Ghidra's PE import exposes default data references from full-width relocation
  fields before analyzers run. Native `Data Reference` may not have materialized
  those edges yet, so CTA adds the resolved DIR64/HIGHLOW targets to its private
  boundary index. It does not create or persist extra reference entities. This
  prevents a candidate from crossing a loader reference into one of its cells.
- A bounded start log and 30-second aggregate progress logs expose candidate,
  reference-boundary, and accepted-table counts in Loki. This keeps evidence
  available if the analyzer span cannot be flushed before a watchdog termination.
- Repeated instruction and data listing checks use sorted address ranges with
  prefix maximum ends, preserving overlap detection while avoiding a full listing
  scan for each candidate cell. The initial instruction and reference snapshots are
  retained across event-scoped callbacks within one manager run. New instruction
  ranges are appended from code events and CTA's own flow-disassembly observer;
  newly emitted references are indexed once as the context grows. Mutable data and
  address-table ranges are refreshed for each callback so table/string replacements
  remain visible. Direct full-image scans and code/memory removal notifications
  discard the cache, and `analysis_ended()` releases it at the manager lifecycle
  boundary. This changes index lifetime only; table acceptance and commit order
  remain unchanged.
- Nonempty scheduler events constrain candidate checks to their affected addresses;
  a `memory_added` event at a mapped block start scans that block. Direct calls with
  no events retain a whole-image scan for focused tests and explicit callers.
- Full-image analysis can coalesce adjacent initialized PE sections into one bulk
  `memory_added` range. CTA intersects every supplied range with every initialized
  memory region before scanning, because the range start alone may identify only
  the first section (for example `.text`) while the same range also covers later
  read-only data such as `.rdata`. This preserves the full changed `AddressSet`
  scope while clamping pointer reads to each region's actual initialized extent.
- CTA can discover an all-code pointer table after higher-priority reference
  analyzers have already run. Ghidra then schedules the new Listing instructions
  through those earlier analyzers. The native pass temporarily lowers the event
  priority floor to zero while decoding those targets, and restores the enclosing
  CTA floor afterward; this lets `Reference` and `Data Reference` consume late
  code without changing unrelated CTA callback scheduling. Small table/code-target
  fixtures cover both the coalesced-range scan and the late callback.
- Zero, non-absolute or unmapped, too-small, too-distant, relocation-inconsistent, and
  disallowed offcut targets terminate a candidate table.
- An incoming reference to a pointer cell after the first two entries terminates the
  candidate, matching `AddressTable.getEntry()`'s interior-reference guard.
- After scanning a candidate, the first reference or symbol strictly after its start
  truncates the accepted prefix using the original pointer-stride division. Analysis
  can then recognize a later aligned table beginning at the boundary. Tests cover both
  a reference and an existing label that split the fixture into two exact two-entry tables.
- Existing undefined listing ranges, including an undefined pointer-array range, may
  supply table bytes. Materialization replaces only accepted pointer bytes and retains
  any undefined suffix outside that range, matching the original undefined-data and
  `CLEAR_ALL_UNDEFINED_CONFLICT_DATA` behavior.
- Already accepted primary and secondary ranges are excluded from subsequent candidate
  scans, preventing data-added reanalysis from rediscovering a shifted overlapping table.
- Existing targets reached by fall-through are rejected, and function-interior targets
  are rejected unless a data or direct-jump reference marks a possible shared routine.
- A zero minimum uses the one-in-a-billion probability threshold computed from mapped bytes and pointer width, with a two-entry lower bound. An explicit positive minimum overrides it; a sentinel terminates the run.
- A table record retains all resolved targets, while listing materialization creates one pointer data object per table entry, stores each resolved address on that object, and emits the corresponding source-cell data reference, matching the reference side effect of Ghidra pointer data.
- For tables shorter than 128 entries, the analyzer checks the contiguous bytes after the pointer run against `AddressTable.getEntry()`'s index constraints: each byte must be below the entry count, the run must be at least as long as the table, and fewer than 100 bytes may be zero. Accepted index start and bytes are retained in `AddressTableRecord` for downstream switch work.
- `AddressTableAnalyzer.checkTable()`'s possible-Unicode-string filter is ported for PE memory: native scans byte starts in the primary table and recognized index, accepts UTF-16 little-endian values in the original printable ASCII/tab/CR/LF set, requires the original `strLen > 4` boundary, includes the extra endpoint byte, and trims before an entry when its first or fourth byte overlaps the range. Read-ahead is clamped to the containing mapped region.
- With offcuts disabled, `checkTable()` rejects a destination contained inside an existing data `CodeUnit`, even though `AddressTable.getEntry()` can first produce a longer raw pointer candidate. The native listing snapshot now checks `range.start < target` and truncates at that cell; pointer units materialized earlier in the same scan retain per-cell starts so only their interiors count as offcuts. The paired offcut fixture confirms Ghidra recognizes four raw candidate entries but materializes exactly the first two by default, while native regression tests cover both default truncation and the allow-offcuts setting.
- Ghidra 12.3 imports the Load Config structure as a parent CodeUnit before analysis. In the integration fixture the PE record is `0x140` bytes, and the exact-profile listing probe confirms that address `0x140013958` is inside the structure beginning at `0x140013840`. Native PE loading decodes selected CFG fields but does not retain the parent CodeUnit; CTA therefore adds the parsed, bounded `available_size` to its private collision index. The regression test verifies that the complete extent, including `+0x118`, is excluded. Other analyzers still see the native context's partial Load Config representation, so this compatibility range is intentionally local to CTA.
- `AddressTable.getEntry()` queries the live `ReferenceManager` as it visits each later pointer cell. Since materializing a native table emits one data reference per pointer, the incoming-reference index must refresh after every accepted table, before the next candidate is scanned. The reference-boundary fixture points the first table into the third cell of a later table; Ghidra and native must split the later run into a two-entry prefix and a separate two-entry tail.
- Ghidra's committed instructions expose concrete memory-operand references immediately through `PseudoInstruction.getOperandReferences()`. CTA can decode more instructions while it is scanning an earlier all-code table, so the native pass now adds concrete memory/address operand destinations from those newly decoded instructions to its private live boundary index before scanning later tables. It deliberately does not add `Reference` entities there; the native `Reference` analyzer remains the owner of instruction-reference output, and the separate `Data Reference` analyzer is not run by this fixture. The instruction-reference fixture checks that a reached volatile table read splits a later run in Ghidra and native.
- A preexisting `Address Table` bookmark at a candidate start suppresses duplicate recognition, as in `processAddressTable()`; a regression test covers a bookmarked candidate without an in-memory record.
- Bookmarks use category `Address Table` and the original `Address table[N]
  created` comment. When `autoLabelTable` is enabled, the native analyzer creates
  an `AddrTable<address>` name and an `IndexToAddrTable<address>` name for a
  retained secondary index, and refreshes only its own generated prefixes. It
  preserves imported/user primary names. As in `AddressTable.setLabels()`, labels
  for each pointed-to table element remain disabled; a regression test verifies
  no element names are produced.
- Ghidra's per-analyzer `Create Analysis Bookmarks` option is represented by
  `address_table_create_bookmarks` and defaults to enabled. The shared
  `create_analysis_bookmarks` preference can additionally suppress bookmarks
  across analyzers. A regression test confirms disabling the address-table
  option does not disable table or pointer-data materialization.
- When all targets are executable, `AnalysisContext::disassemble_flow()` is
  scheduled only when every target is an instruction start or passes a native
  one-instruction decode, and no target overlaps defined data or the interior
  of an existing instruction. This follows `getFunctionEntries()`'s all-target
  gate; existing instruction starts count as valid but are not disassembled a
  second time.
- The scheduler event ranges and relocation index are checked before native
  whole-program reference/listing snapshots are built. When no candidate start
  can exist inside a changed range, the analyzer returns the same no-match result
  without those indexes. For the first nonempty scan, reference and listing
  snapshots may be built concurrently from const context views; their results are
  sorted or address-indexed before the existing ordered validation and serial
  mutations. Later callbacks reuse immutable instruction/reference indexes and
  refresh only mutable data/table ranges. Cache invalidation is tied to
  context/image identity, removal notifications, direct full-scan calls, and the
  analyzer end-of-run callback.
  `address_table_index_workers` defaults to one, and two is the only concurrent
  setting because there are two independent snapshot builders. This is a native
  scheduling optimization, not a change to the Java acceptance rules.

## Differences and Risks

- The native adapter must explicitly supply `address_table_pointer_shift`; automatic
  discovery from `DataTypeManager.getDataOrganization().getPointerShift()` is pending.
  Secondary-index recognition and metadata retention are implemented, but the native
  switch analyzer does not yet consume the index to create case labels, references, or
  function-body repairs. The current shared model retains the index but does not provide
  Ghidra's complete `AddressTable` lifecycle or switch-table mutation API.
- Java's relocation table abstraction is mapped to parsed PE relocation entries.
  Relocation guidance is enforced only when the image contains relocation
  entries, matching the Java relocatable/non-empty guard.
- Ghidra's low-bit processor-mode heuristic is not reimplemented in this PE-focused port;
  instruction offcuts are conservatively rejected unless the shared option allows them.
- `PseudoDisassembler.isValidCode()` receives Ghidra's program context and language
  state. The current check uses the native decoder's default context and does not
  model language context registers, so context-dependent instruction validity can
  still differ. Existing defined data and instruction containment are checked
  against the native listing before decode.

## Verification

[`tests/create_address_tables_tests.cppm`](tests/create_address_tables_tests.cppm)
checks the default threshold and absolute-address rule, hardcodes the four
pointer rows at `0x140002038` through `0x140002050` from
[`tests/data/test_create_address_tables.md`](tests/data/test_create_address_tables.md),
checks shifted PE32 pointer resolution and verifies that eight-byte values are not shifted,
  checks reference and symbol splitting into two later table records, and checks the fall-through collision and
direct-jump shared-routine exception. It also asserts that a defined-data target
suppresses batch disassembly for the table while an all-decodable fixture still
disassembles its destinations. Per-cell assertions compare the pointer's resolved
target and emitted data reference with the Java-derived table target. A fixture byte array verifies that secondary
index bytes `0, 1, 2, 3` immediately after the four entries are retained, and that
an existing undefined range is replaced only over the pointer cells. Rule tests
cover too-short, out-of-range, zero-filled, and 128-entry rejection. A Java-derived
UTF-16 boundary test asserts trimming at the first cell whose fourth byte overlaps a
five-code-unit string; a four-code-unit run does not trigger trimming. Scheduler-scope
coverage verifies an unrelated code event cannot discover the fixture table and a
data event at the table address can. A separate test verifies an existing Address Table bookmark suppresses duplicate materialization.
Event-scoped repeated callbacks also verify that a source table's newly created
reference is visible when a later callback splits a downstream candidate into the
same two-entry head and tail that Ghidra reports.
The listing-range index is covered by regressions for a candidate inside overlapping
instruction units and a candidate inside defined non-pointer data.
Tests never read Markdown at runtime.
PyGhidra scripts use the required
[`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat) wrapper.
