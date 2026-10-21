# Reference Ghidra Port Evidence

Original Ghidra source paths below are relative to `GHIDRA_SOURCE_DIR`.

## Scope and Sources

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java` — the full instruction-reference analyzer, its option families, reference filtering, string/pointer/table probes, subroutine checks, and one-time disassembly scheduling.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java` — `processAddressTable()` calls `AutoAnalysisManager.codeDefined(tableRange)` for each accepted table before scheduling that table's eligible code targets for disassembly.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java` — the separate **Data Reference** analyzer. It subclasses `OperandReferenceAnalyzer` but registers as `DATA_ANALYZER` with independent enablement and scheduling; it is not the analyzer named **Reference**.
- [`src/reference.cppm`](src/reference.cppm) — current native analyzer.
- [`tests/reference_tests.cppm`](tests/reference_tests.cppm) — focused p-code/reference, referenced-string, undefined-range replacement, scheduler-scope, and reference-free LEA regression tests.
- [`tests/data/test_reference.cpp`](tests/data/test_reference.cpp), [`tests/data/test_reference.md`](tests/data/test_reference.md), and [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py) — ASCII/UTF-16 native fixture, checked-in Java observation, and regeneration script.
- [`tests/data/reference_discovered_calls.cpp`](tests/data/reference_discovered_calls.cpp), [`tests/data/reference_discovered_calls.asm`](tests/data/reference_discovered_calls.asm), [`tests/data/build_discovered_calls.bat`](tests/data/build_discovered_calls.bat), [`tests/data/test_reference_discovered_calls.exe`](tests/data/test_reference_discovered_calls.exe), and [`tests/data/reference_discovered_calls_functions.json`](tests/data/reference_discovered_calls_functions.json) — anchored PE fixture and checked-in Ghidra function oracle proving that an unreferenced LEA must not expose a hidden call chain.
- [`CMakeLists.txt`](CMakeLists.txt), [`build.bat`](build.bat), and [`README.md`](README.md) — feature build and navigation.
- Shared state contracts: [`../shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm) and [`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm).

## Port Status

The port is **partial**. Ghidra's **Reference** analyzer is `OperandReferenceAnalyzer`; Ghidra's **Data Reference** analyzer is a separate data-phase subclass named `DataOperandReferenceAnalyzer`. A `DATA` reference relation is a relationship kind and does not mean the separate Data Reference analyzer ran. The native analyzer in this module ports selected Reference behavior: it resolves instruction references from decoded p-code and selected typed operands and probes CTA table sources in table order. The separate native Data Reference analyzer is not enabled by the current matched CTA/Reference/ASCII profile.

### Transferred and tested

- The analyzer subscribes to `code_added`, `address_table_added`, `constant_added`, and `external_added` events. Ghidra registers `OperandReferenceAnalyzer` as an `INSTRUCTION_ANALYZER`; native Reference therefore does not subscribe to `data_added` or `reference_added`. Exact code-event addresses bound instruction scans. CTA pointer cells retain their separate `codeDefined(tableRange)` callback sequence. Constant/external changes refresh instruction references broadly because the native model has no reverse dependency index yet.
- Concrete absolute VAs and PE RVAs are accepted only when they resolve into mapped image memory. Register-relative text alone is rejected.
- LOAD/STORE p-code memory operations and RAM COPY input/output varnodes produce DATA references with explicit read, write, or read/write direction. Operand index is retained where the decoded instruction exposes it. External-call classification queries the PE loader's prebuilt IAT-address set instead of linearly scanning all imported symbol records for each operand. Relocation-guided pointer edge checks query the shared incoming-reference index for one destination instead of rescanning the full reference vector for every pointer cell.
- Existing non-analysis references retain their original provenance and relation kind when analysis adds access-direction evidence; duplicate relations merge read/write access.
- Duplicate references are not emitted twice. A focused fixture compares thirteen exact `(source, target, operand, access)` rows, including ASCII and UTF-16 literal reads. Scope tests prove that an empty callback cannot scan unrelated pointer data and that data-phase events do not schedule the instruction-phase Reference analyzer.
- Repeat analysis is tested for idempotence on the loaded fixture.
- Address-valued operands on non-flow instructions retain an unspecified-access DATA relation when the operand corresponds to a Ghidra Listing reference. LEA effective-address operands are explicitly excluded: Ghidra does not create a Listing reference for the LEA in the focused fixture, so synthesizing one incorrectly exposes an otherwise undisassembled CALL and creates a false target function.
- The anchored `reference_discovered_calls` fixture is exact under Ghidra 12.1.3 with the matched five-analyzer set: both runtimes report only `0x140001000` and `0x14000101C`. Ghidra's Listing has no reference at the LEA `0x140001025`; the hidden CALL at `0x140001040` and its target function at `0x140001046` remain undisassembled. The native regression asserts all three facts.
- Unspecified-access references into executable memory pass source-flow, p-code-calculation, incoming-read/write, ownership, and bounded pseudo-flow checks before the target is flow-disassembled. The analysis emits normal `code_added` events and deliberately does not create a function from the pointer.
- The pseudo-flow check follows direct branches and fall-throughs, rejects zero-filled entries, decode conflicts, body-data overlap, and offcut references, and caps its walk at 4,000 instructions to match Ghidra's default safety bound.
- Reference now honors Ghidra's nested ASCII and Unicode string probe defaults. ASCII scans at most 1,000 bytes, requires the configurable visible minimum (five by default), allows TAB/LF/CR, requires a terminator, and leaves end alignment disabled. Unicode scans little-endian ASCII code units, requires more than three visible units, applies the preceding-wide-string heuristic, and creates a width-two terminated data object. Both probes check for interior references before creating data; the focused PE fixture records both exact extents.
- CTA pointer data follows the callback contract above: a four-entry pointer table whose targets are otherwise unreferenced produces four exact unaligned string ranges in Ghidra before any standalone ASCII Strings pass, and the native manager test asserts the same table targets, addresses, values, and extents. Neither path runs the separate Data Reference analyzer.
- Native scheduler coalescing can place several `address_table_added` mutations in one Reference invocation. The port retains their first-seen order, reproduces one table callback at a time, and replays references from code decoded for one table before probing the next table. [`reference_callback_order.cpp`](tests/data/reference_callback_order.cpp) proves this against Ghidra: an early table's code reader adds an interior string read that must be visible when a later table's string target is considered. The paired [`ProcessesSeparateCtaCallbacksBeforeTheLaterStringTable`](tests/reference_tests.cppm) regression asserts the same 24-byte extent as the Java run. Within one table, its string targets are still examined before the code target's deferred decode, preserving the separate same-table ordering fixture.
- Reference also validates executable targets reached from pointer cells in that same CTA callback range. The [`reference_table_code_target.cpp`](tests/data/reference_table_code_target.cpp) fixture contains a mixed table with one code pointer and one string pointer: CTA defines the cells but does not take its all-code disassembly path, while Ghidra Reference pseudo-validates and disassembles the code target without creating a function. Its string has three zero bytes after the NUL so the same [`DiscoversCodeFromCreateAddressTablePointerCell`](tests/reference_tests.cppm) regression checks the full CTA, Reference, and ASCII Strings order and the exact retained extent. The test links the ASCII Strings module and keeps `Data Reference` disabled. This is scoped behavior from `OperandReferenceAnalyzer.added()` and remains distinct from the separate data analyzer.
- Reference now ports the nested `References to Pointers` and `Relocation Table Guide` defaults for instruction-reference targets. It builds one sorted PE relocation index per context, checks the pointer-width value and default one-byte target alignment, replaces only undefined pointer-cell placeholders, and creates the pointer CodeUnit's ordinary DEFAULT DATA relation. A validated executable pointee is fed into the same bounded code-candidate path, without promoting the pointer destination to a function. The [`reference_pointer_cell.cpp`](tests/data/reference_pointer_cell.cpp), [`build_pointer_cell.bat`](tests/data/build_pointer_cell.bat), and [`run_ghidra_pointer_cell.py`](tests/data/run_ghidra_pointer_cell.py) fixture compares this behavior with the original Java analyzer; [`CreatesRelocationGuidedPointerFromAnInstructionReference`](tests/reference_tests.cppm) also checks exact width and undefined suffix preservation.
- Ghidra also permits CTA-scoped listing discovery when the exact target already has a one-byte function created from PE `.pdata`. The [`reference_pdata_code_target.cpp`](tests/data/reference_pdata_code_target.cpp) fixture combines an unwind-backed entry with a mixed pointer table; before analysis the body contains zero Listing instructions, and Reference later adds twelve global Listing instructions while the body remains one byte (therefore one instruction start is counted by Ghidra inside that body). Native Reference allows an exact, undecoded function entry only when it has provider-end metadata and a one-byte body. Ordinary function owners and addresses inside other bodies remain rejected. [`DiscoversUnwindBackedCodeFromCreateAddressTablePointerCell`](tests/reference_tests.cppm) checks the initial zero instruction count, post-analysis body-range count, and global Listing coverage. This is an evidence-based exception to the native existing-function filter, not a general permission to decode through function ownership.
- `AnalysisContext::add_string()` models `clearAllUndefined()`: it replaces only intersecting undefined units, preserves unaffected prefix/suffix placeholders, and rejects defined-data or instruction conflicts. It never widens an already defined string at the same start address.

### Not transferred and remaining risks

- Relocation-guided pointer creation from an instruction-reference destination is covered by the fixture above, but recursive pointer chains, address-table candidates, switch tables, and full `ReferenceManager` source/kind iteration remain incomplete. Arbitrary non-CTA Data CodeUnits in an instruction analyzer's callback set are not enumerated as new sources.
- Native currently supports PE x86/x64. The `reference_align_strings` option is present, but both supported PE language providers have one-byte instruction alignment, so enabling it does not add ASCII extent bytes; other architectures would need their provider's instruction-alignment value.
- The pseudo-subroutine check is a native approximation of Ghidra's `PseudoDisassembler`: it uses the current Sleigh decode context, handles one decoded flow destination per instruction, and calls synchronous `AnalysisContext::disassemble_flow()` instead of a delayed `DisassembleCommand`. Architecture-specific context changes, delay slots, external-memory blocks, and all Java `FlowType` cases remain compatibility risks.
- `respect_execute_flag` is now enforced both when a Reference operand first proposes a code target and while the pseudo-subroutine proof follows control flow. This matches `OperandReferenceAnalyzer`'s executable-block gate and `PseudoDisassembler` policy for this instruction-side native path. Java's typed function-pointer exception is not represented in native listing metadata.
- Operand-only pointer/string references, offcut functions, recursive relocation-derived pointer chains, external jumps, thunk repair, and code-found bookmarks remain incomplete. Address-valued references are retained as analyzer-source relations even though Ghidra may already have attached them as DEFAULT disassembler rows.
- Porting Ghidra's separate `Data Reference` analyzer remains incomplete. The native `data_reference` module and this Reference module are independently selectable; neither the relation kind `DATA` nor Reference's CTA/non-CTA source callbacks imply that the separate analyzer ran. General multi-reference Data code units and Java's complete source filtering remain unsupported.
- The PE fixture's thirteen Ghidra rows are all pre-existing `DEFAULT` disassembler references, so they validate exact read/write semantics and no duplicate analyzer side effects. They do not demonstrate that Ghidra adds an `ANALYSIS` row on this particular compiler build.
- Constant and external symbol changes currently cause broad refreshes. This is intentionally conservative until the shared model can index references by their dependencies.

### Callback-order fixture evidence (2026-10-18)

The small [`test_reference_table_interior_read.exe`](tests/data/test_reference_table_interior_read.exe) fixture now
isolates callback grouping with two real source instructions: the first reads the string base and the next reads byte
ten. The new [`run_ghidra_incremental_reference_callbacks.py`](tests/data/run_ghidra_incremental_reference_callbacks.py)
invokes the original Java `Reference` analyzer directly in two arrangements. When the first instruction is analyzed
before the second is disassembled, Ghidra defines the full 31-byte string and retains it after the interior reference
arrives. When both instructions are disassembled before one callback, Ghidra sees the interior edge and leaves the
candidate undefined. Native regressions in [`tests/reference_tests.cppm`](tests/reference_tests.cppm) reproduce both
outcomes when `ReferenceAnalyzer` receives one source event at a time versus a single batched event.

This proves callback grouping can change this string decision in both implementations. It does **not** yet prove that
callback grouping alone explains the 15 GTA5 string deltas: the full GTA5 Ghidra probe captures import-time and final
phase state, but does not timestamp each Java `addedCore()` callback. Keep the batch-vs-incremental cause as a supported
investigation hypothesis until the real GTA5 scheduler trace confirms the source ordering.

### Reference-to-Shared-Return fixture evidence (2026-10-20)

The new [`test_reference_shared_return.exe`](tests/data/test_reference_shared_return.exe) fixture starts with no decoded
instructions or local functions. A mixed CTA table points to an assembly `JMP` source with no unwind row and to a
separate string; the jump target is a normal exported function. The Ghidra 12.1.3 runner
[`run_ghidra_shared_return.py`](tests/data/run_ghidra_shared_return.py) runs Create Address Tables, Disassemble Entry
Points, Function Start Search, Reference, Subroutine References, and Shared Return Calls. It decodes the source only
after Reference schedules its `CompoundBackgroundCommand` at `REFERENCE_ANALYSIS.after().after()` and ends with the
source relation converted to `UNCONDITIONAL_CALL` plus `CALL_RETURN`; the target function is present and there are two
local functions. The native regression [`AppliesSharedReturnToReferenceDiscoveredTailJump`](tests/reference_tests.cppm)
exercises the same table and target through the native manager with Create Address Tables, Disassemble Entry Points,
Reference, and Shared Return Calls enabled.

This fixture confirms that the final flow override can match even though Java defers the decode and native Reference
currently performs it inline. Therefore the scheduling difference alone is not evidence that the six GTA5 native-only
functions are caused by this path. Their remaining cause must be established from the address-specific scan scope,
function ownership, and target-creation decision; no fix is justified by this fixture alone.

The companion [`test_reference_shared_return_gap.exe`](tests/data/test_reference_shared_return_gap.exe) removes the
target export, `.pdata` row, and recognizable entry prologue. With the same six-analyzer Ghidra profile, it leaves the
decoded source as `UNCONDITIONAL_JUMP`, keeps the destination as Listing code, and creates no target function. The
native [`KeepsReferenceOnlyUnknownJumpTargetUnpromoted`](tests/reference_tests.cppm) manager-level test asserts the
same state with Create Address Tables, Disassemble Entry Points, Reference, and Shared Return Calls enabled. The two
fixtures together rule out a simple rule that every Reference-discovered jump must be deferred or promoted; the
remaining GTA5 difference likely depends on the exact callback scan set or body owner, which still needs runtime proof.

## Validation

`build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.*:AnalyzerPipelineTest.MaterializesMemoryReferences:AnalyzerPipelineTest.ReAnalyzeAllIsIdempotentForExistingListing` builds the analyzer targets and runs the focused contracts. The callback-order cases can be run directly with `build\services\analyzers\reference\analyzer_reference_tests.exe --gtest_filter=ReferenceAnalyzerTest.KeepsStringCreatedBeforeLaterInteriorReadCallback:ReferenceAnalyzerTest.BatchedCallbackRejectsBaseWithKnownInteriorRead`. PyGhidra fixture generation must use the repository wrapper [`../../../scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat); the original string fixture runs Create Address Tables and Reference after explicit disassembly, while `run_ghidra_table_code_target.py` runs only Create Address Tables, Reference, and ASCII Strings on an initially undecoded mixed table and records the discovered code path.
