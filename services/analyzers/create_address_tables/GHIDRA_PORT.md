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
- `Ghidra/Features/Base/src/test/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzerTest.java`
  supplies the undefined pointer-run, reference-split, minimum-size, and bookmark test contracts.

## Transferred Behavior

- PE32 and PE32+ pointer widths are selected from the loader's optional header.
- Four-byte pointer cells apply the configured compiler data-organization shift before
  mapped-memory validation; eight-byte cells retain the original unshifted value.
- Search is restricted to initialized regions having at least one read/write/
  execute permission, with table-start and pointer-target alignment enforced.
- Zero, non-absolute or unmapped, too-small, too-distant, relocation-inconsistent, and
  disallowed offcut targets terminate a candidate table.
- An incoming reference to a pointer cell after the first two entries terminates the
  candidate, matching `AddressTable.getEntry()`'s interior-reference guard.
- Existing targets reached by fall-through are rejected, and function-interior targets
  are rejected unless a data or direct-jump reference marks a possible shared routine.
- A zero minimum uses the one-in-a-billion probability threshold computed from mapped bytes and pointer width, with a two-entry lower bound. An explicit positive minimum overrides it; a sentinel terminates the run.
- A table record retains all resolved targets, while listing materialization creates one pointer data object per table entry, matching Ghidra's pointer code-unit shape.
- Bookmarks use category `Address Table` and the original `Address table[N]
  created` comment. Optional deterministic analysis symbols represent
  `autoLabelTable`.
- When all targets are executable, `AnalysisContext::disassemble_flow()` is
  scheduled only when every target is an instruction start or passes a native
  one-instruction decode, and no target overlaps defined data or the interior
  of an existing instruction. This follows `getFunctionEntries()`'s all-target
  gate; existing instruction starts count as valid but are not disassembled a
  second time.

## Differences and Risks

- The native adapter must explicitly supply `address_table_pointer_shift`; automatic
  discovery from `DataTypeManager.getDataOrganization().getPointerShift()` is pending.
  The Java `AddressTable` also handles secondary index arrays, switch-table labels,
  and function-body repairs. The current shared model exposes one `AddressTableRecord`;
  index-table and switch-specific behavior remains pending because no corresponding
  native model fields exist.
- Java's relocation table abstraction is mapped to parsed PE relocation entries.
  Relocation guidance is enforced only when the image contains relocation
  entries, matching the Java relocatable/non-empty guard.
- Full Unicode-string and low-bit processor-mode heuristics are not reimplemented
  in this PE-focused port; instruction offcuts are conservatively rejected unless
  the shared option allows them.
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
checks both truncation after two entries and acceptance when that reference is
the second entry of a later candidate, and checks the fall-through collision and
direct-jump shared-routine exception. It also asserts that a defined-data target
suppresses batch disassembly for the table while an all-decodable fixture still
disassembles its destinations. Tests never read Markdown at runtime.
PyGhidra scripts use the required
[`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat) wrapper.
