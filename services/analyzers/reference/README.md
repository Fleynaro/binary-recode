# Reference

Ports selected instruction- and data-source behavior of `OperandReferenceAnalyzer` from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java`.

## Contract

- Required state: Sleigh p-code, mapped PE regions, instruction references, and the PE relocation index used by the nested pointer probe.
- Pointer-to-code discovery honors `AnalysisOptions::respect_execute_flag`; mapped non-executable data is not scheduled for code decoding when the flag is enabled.
- CTA-owned pointer cells can seed bounded code validation and flow disassembly from `Reference`, even when their table also contains non-code targets and therefore is not an all-code table.
- Consumes: `code_added`, `address_table_added`, `constant_added`, and `external_added`.
- Produces: analysis-source DATA references, referenced ASCII/UTF-16 strings, and pointer CodeUnits with automatic DEFAULT DATA relations.
- Priority: `600`.
- Consumers: data references and downstream state observers.

External-call classification queries `AnalysisContext`'s loader-built IAT address set. This keeps the hot per-operand
check constant-time even when a PE has hundreds of imports; the full symbol records remain available for names and
other metadata. Relocation-guided pointer creation checks for an existing source-to-target relation through the
context's incoming-reference index, so a pointer callback does not rescan the full reference vector per cell.

LOAD/STORE memory operations and RAM COPY input/output varnodes are resolved only when their p-code values are
concrete and mapped. Address-valued operands also retain a data reference when they are not control-flow operands,
except for LEA effective-address operands that Ghidra does not represent as Listing references. References retain
their read/write direction, operand index, and existing stronger provenance. Unspecified-access references to
executable bytes pass a bounded Ghidra-style pseudo-subroutine check and may trigger flow disassembly; the Reference
analyzer deliberately leaves function creation to later code-added consumers.

The nested `reference_pointer_references` and `reference_relocation_guide` options default to Ghidra's enabled state.
When relocation guidance is enabled and a PE contains relocation entries, Reference checks candidate cells against a
sorted per-context relocation index before decoding the pointer-width value. Accepted mapped cells replace only
undefined Listing placeholders, retain their exact pointer width, and emit the ordinary DATA relation that Ghidra
creates for a pointer CodeUnit. `reference_pointer_alignment` defaults to one byte and is independent of Create
Address Tables' table-start alignment. Valid executable destinations enter the same bounded code proof as other
unspecified-access references; pointer evidence still does not create a function.

Pointer cells created by `Create Address Tables` keep their per-table callback order and pass through Reference's
ASCII/Unicode probes and bounded code-target validation only when the matching `address_table_added` event supplies
the table range, matching Ghidra's `codeDefined()` callback. Reference is an instruction-phase analyzer and does not
subscribe to `data_added` or `reference_added`; it does not scan arbitrary data units as new pointer sources. A
relocation-backed pointer discovered directly from an instruction reference is handled inside that same callback,
including its synthesized second-hop DATA relation, rather than by enabling the separate `Data Reference` analyzer.
CTA source processing remains part of `OperandReferenceAnalyzer`, not the separate data analyzer, and its telemetry is
reported under `cta_pointer_*`.
When the target is exactly an unexpanded PE unwind-backed function stub, Reference may validate and decode its Listing
instructions while preserving the stub's one-byte function body, matching Ghidra's `OperandReferenceAnalyzer`. This
exception requires provider-end metadata, an exact entry match, a one-byte body, and no existing instruction; ordinary
function bodies and interior addresses remain ineligible.
By default, Reference independently probes eligible instruction and CTA-table destinations for NUL-terminated ASCII
and UTF-16 strings before the standalone ASCII Strings analyzer runs. ASCII uses the configurable five-character
default and has no end padding; Unicode follows Ghidra's fixed four-visible-unit threshold. String creation replaces
only overlapping undefined code units and preserves exact same-start extents against later candidates. Constant and
external changes currently refresh instruction references broadly.

## Distinguishing the analyzer from reference relations

`Reference` is Ghidra's instruction analyzer `OperandReferenceAnalyzer`. `Data Reference` is the separate analyzer
`DataOperandReferenceAnalyzer`, which subclasses that Java implementation but is registered as a data analyzer with its
own enablement and scheduling. The native module in this directory ports selected `Reference` behavior; it does not
turn on the separate [`Data Reference` analyzer](../data_reference/README.md). A relation whose kind is `DATA` is also
distinct from the `Data Reference` analyzer: this analyzer may emit a data-kind relation while the latter is disabled.
The current CTA/Reference/ASCII GTA5 differential explicitly disables `Data Reference`.

This remains a partial port: arbitrary multi-reference Data code units, recursive pointer chains, address and
switch-table discovery inside Reference, external-flow repair, and Ghidra's full pseudo-disassembler context behavior
are not transferred. Address-table pointer data itself remains owned by the separate Create Address Tables analyzer.

The focused tests cover exact operand references, strings and code targets sourced by CTA and non-CTA DATA references,
event scope, validated address-target disassembly without premature function creation, execute-flag filtering,
reference-free LEA handling, read-access rejection, ASCII and UTF-16 string materialization, undefined-unit
replacement, same-start extent stability across the Reference then ASCII Strings sequence, callback-grouping
sensitivity for base/interior reads and separately discovered tables, provider-stub code discovery, and repeat-analysis idempotence. The mixed-table fixture also includes a NUL plus
three zero padding bytes to pin that contract against Ghidra's default Reference string alignment. The dedicated
[Java callback probe](tests/data/run_ghidra_incremental_reference_callbacks.py) runs the same two source instructions
incrementally and in one batch against the original analyzer. Run the focused suite with
`build.bat reference --test --gtest_filter=ReferenceAnalyzerTest.*:AnalyzerPipelineTest.MaterializesMemoryReferences:AnalyzerPipelineTest.ReAnalyzeAllIsIdempotentForExistingListing`.

The [`reference_shared_return` fixture](tests/data/reference_shared_return.cpp) adds a cross-analyzer case: its mixed
pointer table reveals an otherwise hidden `JMP`, and the six-analyzer Ghidra run ultimately changes that flow to
`CALL_RETURN` while producing two local functions. The native regression registers Reference and Shared Return Calls
together, so callback effects are checked through `AutoAnalysisManager` rather than by invoking either analyzer alone.
Its [`reference_shared_return_gap` companion](tests/data/reference_shared_return_gap.cpp) removes the target's export,
unwind row, and recognizable prologue; both engines leave the decoded jump unchanged and do not create a target
function. Together, the fixtures show that Reference's inline native decode and Ghidra's deferred command can still
produce equal final SRA results in both seeded and unseeded cases.

The relocation-backed [`reference_pointer_cell.cpp`](tests/data/reference_pointer_cell.cpp) fixture compares native and
Ghidra pointer CodeUnit creation from one prelisted instruction. It checks the pointer's exact eight-byte extent,
automatic DATA relation, bounded destination disassembly without function creation, and preservation of undefined bytes
after the cell. Its probe is [`run_ghidra_pointer_cell.py`](tests/data/run_ghidra_pointer_cell.py).

## Module navigation

- [`src/reference.cppm`](src/reference.cppm) implements the native analyzer and its bounded pseudo-subroutine proof.
- [`tests/reference_tests.cppm`](tests/reference_tests.cppm) owns exact behavior and regression assertions.
- [`tests/data/`](tests/data/README.md) contains native PE fixtures and PyGhidra evidence. The
  [mixed pointer table fixture](tests/data/reference_table_code_target.cpp) and its
  [Ghidra runner](tests/data/run_ghidra_table_code_target.py) cover code-target discovery and same-start string extents.
- [`tests/data/reference_shared_return.cpp`](tests/data/reference_shared_return.cpp), its MASM companion and builder,
  and [`tests/data/run_ghidra_shared_return.py`](tests/data/run_ghidra_shared_return.py) capture a six-analyzer
  Reference-to-Shared-Return flow transition. [`AppliesSharedReturnToReferenceDiscoveredTailJump`](tests/reference_tests.cppm)
  asserts that native also preserves the `JMP` original kind and applies the `CALL_RETURN` override.
- [`tests/data/reference_shared_return_gap.cpp`](tests/data/reference_shared_return_gap.cpp) and its MASM companion
  exercise an unknown target without export or unwind metadata; [`KeepsReferenceOnlyUnknownJumpTargetUnpromoted`](tests/reference_tests.cppm)
  checks that the manager leaves the jump and target function state aligned with Ghidra.
- [`tests/data/run_ghidra_incremental_reference_callbacks.py`](tests/data/run_ghidra_incremental_reference_callbacks.py)
  contrasts the exact Java `Reference` result when the fixture's base and interior reads arrive incrementally or batched.
- [`tests/data/reference_pdata_code_target.cpp`](tests/data/reference_pdata_code_target.cpp), its builder, and
  [`tests/data/run_ghidra_pdata_code_target.py`](tests/data/run_ghidra_pdata_code_target.py) prove that a mixed CTA
  pointer can make Ghidra decode a `.pdata`-backed target without expanding its one-byte function body; the native
  regression checks the same listing/function distinction.
- [`tests/data/reference_callback_order.cpp`](tests/data/reference_callback_order.cpp), its builder, and
  [`tests/data/run_ghidra_callback_order.py`](tests/data/run_ghidra_callback_order.py) cover two CTA tables where the
  first table discovers a code reader and the later table points to its string. Reference replays the intervening
  code-added sources before probing the later table, matching the separate Java `codeDefined(tableRange)` callbacks.
- [`CMakeLists.txt`](CMakeLists.txt) declares the native module and focused test dependencies, including ASCII Strings
  for listing transitions and Shared Return Calls for the paired tail-jump scheduling tests.
- [`../shared/`](../shared/README.md) supplies analyzer contracts, PE-backed state, and listing mutations; the parent
  [`../README.md`](../README.md) describes analyzer scheduling and neighboring modules.
- The root [`build.bat`](../../../build.bat) supports the focused `reference` mode and its tests.
- The separate [`Data Reference` module](../data_reference/README.md) documents the distinct data-phase analyzer.
- Port comparison and remaining gaps: [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
