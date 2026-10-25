# Data Reference

Ports `DataOperandReferenceAnalyzer` from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java`.
The implementation shares the Ghidra-compatible string probe and bounded pseudo-subroutine proof with the neighboring
[`Reference`](../reference/README.md) module when a changed data CodeUnit exposes memory references.

## Contract

- Required state: defined pointer-sized data objects and PE mapped memory.
- Consumes: `data_added`.
- Produces: data-origin DATA references, referenced ASCII/Unicode strings, and Listing instructions discovered from
  validated executable destinations.
- Priority: `602`.
- Consumer: state/reporting clients; it never creates functions.

Pointer width follows PE32 versus PE32+. Relocation-bearing non-executable
cells are used as loader evidence for pointer data; arbitrary section bytes are
not automatically promoted to data. Values are read from the loader's mapped
image and accepted only when the complete target is mapped.

For data CodeUnits with an outgoing DATA relation, the analyzer follows an executable destination only after the
Reference module's bounded Ghidra-style subroutine proof accepts it. The target is queued for code decoding at the
processor-constant-reference priority so newly decoded instructions reach both the x86 LEA reference pass and the
ordinary Reference callback. Data-origin pointers still never create functions. The focused callback regression uses
the integration PE's Ghidra-observed `0x14000C320 -> 0x140002090` pointer and checks the outgoing LEA reference to
`Entity`.

The inherited Java callback also checks memory references from changed data CodeUnits for referenced strings. Native
Data Reference calls the same `probe_referenced_string()` implementation used by Reference, so its ASCII and UTF-16
character rules, interior-reference handling, and Listing conflict behavior stay shared. It deduplicates target probes
per callback and keeps visited source ranges as intervals, avoiding a byte-per-address ignore set on large images.
`FollowsDataSectionPointers` checks a data-only pointer to the UTF-16 `ja-JP` string; the paired Ghidra fixture enables
the nested `Unicode String References` option explicitly and records the resulting 12-byte string.

Relocation-backed cell locations and their first pointer-to-pointer results are cached for the lifetime of one analysis
manager because the PE relocation table and mapped image are immutable. A relocation cell is followed only after a
native data CodeUnit owns its source bytes; raw relocation metadata alone does not create a Listing reference. If
`Reference` defines that data after the initial relocation pass, the resulting `data_added` callback looks up only
relocation cells within the new object's range and processes them. Undefined placeholders do not qualify as source
ownership; a defined DataObject is required. Later callbacks also scan only newly added or extended explicit data
objects, resuming at the next uninspected pointer-sized offset. This preserves worklist incrementality without
rescanning the full relocation table or previously processed data.

The integration regression [`DoesNotFollowUnownedRelocationCell`](tests/data_reference_tests.cppm) protects this
boundary: the PE contains a relocation at `0x140013960` pointing into an address table, but Ghidra's Listing probe sees
no source CodeUnit reference there. Native must not invent that edge before another analyzer establishes source data.

The native target depends on the [`Reference` module](../reference/README.md) for executable-target validation and on
the shared [analysis context](../shared/README.md) for ordered references, Listing mutations, and deferred disassembly.
See [`GHIDRA_PORT.md`](GHIDRA_PORT.md) for the compared Java callback path and remaining limits.

Golden evidence: [`tests/data/`](tests/data/).
