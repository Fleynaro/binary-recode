# Analyzer Name
Reference

## Purpose
Exercise instruction references plus pointer-table references sourced by data code units.

## Original Ghidra Implementation
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java` and `DataOperandReferenceAnalyzer.java`.

## Test Scenario
The script disassembles first, snapshots the resulting references and string units, then enables `Create Address Tables` and `Reference`. It compares final reference rows with the baseline, records each pointer-table cell and target extent, and verifies that Ghidra rejects the overlapping table destination while retaining the independent interior string candidate.

## Why This C++ Code Was Chosen
Real strings, values, a four-entry pointer table whose targets have no instruction references, direct calls, and a
branch-selected multi-read helper provide multiple reference classes. A separate mixed table targets both code and a
string that the code reads at its base and at offset ten. The before/after Ghidra snapshot records that the Reference
callback defines the full table string before its deferred code-target disassembly adds those reads. This is the
observed Java ordering for this fixture, rather than a claim that future interior reads veto earlier candidates.

## Required Compiler Options
MSVC x64 and the deterministic linker configuration in `build.bat`.

## Required Auxiliary Files
The PE loader, disassembler, and `scripts/run_ghidra_python.bat` are required; no manual symbol database is used.

## Ghidra Analysis Options
Enable `Create Address Tables` and `Reference` after the script's explicit disassembly prerequisite.

## Expected Results
References that satisfy memory, symbol, relocation, offcut, and existing-reference checks should appear in the report. The four pointer-table-only strings and the mixed-table string should have exact NUL-inclusive extents. In the mixed-table case, the deferred code target eventually contributes reads to the base and interior, but those later reads do not retroactively change the Reference candidate decision. A reference present in the disassembly snapshot is not misreported as analyzer-created merely because it remains listed after analysis.

## Generated Markdown
`test_reference.md` is generated from Ghidra's reference manager by `run_ghidra.py`.

## Before target analysis
The report snapshots relevant non-flow memory and operand references after the deliberate disassembly prerequisite and before `project.analyze(program)`.

## After target analysis
The report snapshots the same references after the Reference target, retaining their Ghidra source and provenance.

## Delta
The report shows exact added, removed, and changed reference rows; persistent `DEFAULT` rows remain classified as loader/disassembler artifacts.

## Notes / Limitations
Instruction encodings, relocations, and addresses vary by compiler/linker version. The existing sections below retain reproduction details.

This MSVC x64 PE fixture exercises the ordinary `Reference` analyzer. It contains
real pointer-bearing data, ASCII and UTF-16 strings, and calls whose operand and
data references are discovered from the loaded bytes. Volatile reads keep both
literal references in the Listing. The report records Ghidra's before/after
reference rows and exact string Listing extents rather than hand-writing addresses.

With the current MSVC/Ghidra combination, all nine eligible instruction rows are already present as `DEFAULT`
disassembler references. The pointer-table cells are separately recorded as data-source references; Reference creates
the four target strings from those Data CodeUnits. The report preserves the before/after evidence and distinguishes the
existing instruction rows from the newly observed data-source string behavior.

## Navigation

- [`test_reference.cpp`](test_reference.cpp) defines the referenced data and code.
- [`build.bat`](build.bat) builds a deterministic CRT-free MSVC x64 executable.
- [`run_ghidra.py`](run_ghidra.py) reopens the executable with `project.openProgram(...)`, snapshots the deliberate disassembly prerequisite, configures `Create Address Tables` and `Reference`, and extracts before/after reference rows, pointer cells, and string extents.
- The same script captures `reference_text`, `reference_unicode_text`, and four pointer-table-only string ranges before and after the target analyzers, proving ASCII/Unicode string side effects independently of the standalone ASCII Strings pass.
- A second four-entry pointer run resides in writable `.data` memory. Its strings test whether Ghidra's `codeDefined` callback after `Create Address Tables` and native `address_table_added` handling agree while `Data Reference` is disabled.
- [`test_reference.exe`](test_reference.exe) and [`test_reference.md`](test_reference.md) are generated artifacts when the local toolchain and Ghidra environment are available.
- [`reference_discovered_calls.cpp`](reference_discovered_calls.cpp), [`reference_discovered_calls.asm`](reference_discovered_calls.asm), and [`build_discovered_calls.bat`](build_discovered_calls.bat) build an anchored PE for a Ghidra-specific discovery boundary. Its entry function contains an LEA to a hidden prologue-free CALL sequence but has no control-flow edge to it. Ghidra leaves the LEA without a Listing reference and reports only the entry and its ordinary call anchor; the native Reference analyzer must not synthesize a pointer relation that makes the hidden sequence reachable.
- [`test_reference_discovered_calls.exe`](test_reference_discovered_calls.exe) is the checked-in deterministic output of that builder. Its checked-in Ghidra 12.1.3 oracle is [`reference_discovered_calls_functions.json`](reference_discovered_calls_functions.json), which contains exactly `0x140001000` and `0x14000101C`.
- [`reference_table_code_target.cpp`](reference_table_code_target.cpp) and [`build_table_code_target.bat`](build_table_code_target.bat) build a two-entry mixed pointer table containing one executable target and one string. The table is deliberately not all-code, so the Reference callback from `Create Address Tables` must discover and disassemble the code target; the fixture keeps `Data Reference` disabled.
- [`reference_pointer_cell.cpp`](reference_pointer_cell.cpp), [`build_pointer_cell.bat`](build_pointer_cell.bat), and [`run_ghidra_pointer_cell.py`](run_ghidra_pointer_cell.py) isolate Reference's relocation-guided pointer CodeUnit creation from an ordinary instruction read; the native regression also verifies undefined-range replacement.
- [`run_ghidra_table_code_target.py`](run_ghidra_table_code_target.py) runs exactly `Create Address Tables`, `Reference`, and `ASCII Strings` without preparing code first, then records the table cells, code instructions, function status, and exact string extent. The string's explicit three zero padding bytes expose whether the ASCII pass widens a same-start Reference string. Its observed output is retained under the build tree.
- [`test_reference_table_code_target.exe`](test_reference_table_code_target.exe) is the deterministic output for the mixed-table callback regression.
- [`reference_shared_return.cpp`](reference_shared_return.cpp), [`reference_shared_return.asm`](reference_shared_return.asm), and [`build_shared_return.bat`](build_shared_return.bat) build a mixed pointer table that exposes a hidden tail-jump source to Reference; the target has a loader-visible runtime-function entry while the source has no unwind row.
- [`run_ghidra_shared_return.py`](run_ghidra_shared_return.py) runs the matched six-analyzer profile and records the hidden jump's final flow override, target function, and function-count delta. The Ghidra 12.1.3 run converts the Reference-discovered jump to `CALL_RETURN` and reports two local functions.
- [`test_reference_shared_return.exe`](test_reference_shared_return.exe) is the deterministic output used by [`AppliesSharedReturnToReferenceDiscoveredTailJump`](../reference_tests.cppm), which runs the native Create Address Tables, Disassemble Entry Points, Reference, and Shared Return Calls path.
- [`reference_shared_return_gap.cpp`](reference_shared_return_gap.cpp), [`reference_shared_return_gap.asm`](reference_shared_return_gap.asm), and [`build_shared_return_gap.bat`](build_shared_return_gap.bat) build a companion fixture whose hidden jump target has no export, `.pdata` row, or recognizable prologue. The same Ghidra runner accepts this executable and shows that Shared Return Calls leaves the target as code without making a function.
- [`test_reference_shared_return_gap.exe`](test_reference_shared_return_gap.exe) is used by [`KeepsReferenceOnlyUnknownJumpTargetUnpromoted`](../reference_tests.cppm) to assert the same native behavior through the analyzer manager.
- [`reference_pdata_code_target.cpp`](reference_pdata_code_target.cpp) and [`build_pdata_code_target.bat`](build_pdata_code_target.bat) create an unwind-backed exported target and a mixed code/string pointer table. Ghidra starts with a one-byte `.pdata` function placeholder, then `Reference` decodes twelve Listing instructions from the CTA pointer while preserving the one-byte function body.
- [`run_ghidra_pdata_code_target.py`](run_ghidra_pdata_code_target.py) runs exactly `Create Address Tables`, `Reference`, and `ASCII Strings`; before analysis it records the imported 12-byte `_IMAGE_RUNTIME_FUNCTION_ENTRY` and the `DEFAULT DATA` references emitted by its IBO32 fields at offsets 0 and 8. It then verifies that the mixed table points to the provider target and that Ghidra decodes its body. [`ImportsPdataFunctionReferencesBeforeAnalyzerCallbacks`](../reference_tests.cppm) checks the loader-owned Listing facts in native before any analyzer callback, while [`DiscoversUnwindBackedCodeFromCreateAddressTablePointerCell`](../reference_tests.cppm) checks the later instruction discovery with `Data Reference` disabled.
- [`test_reference_pdata_code_target.exe`](test_reference_pdata_code_target.exe) is the deterministic executable used by the provider-stub regression.
- [`reference_callback_order.cpp`](reference_callback_order.cpp) and [`build_callback_order.bat`](build_callback_order.bat) produce two distinct relocatable tables: the first reaches a code reader and the second reaches the bytes it reads. This distinguishes Ghidra's per-table `codeDefined` callbacks from the native manager's initially coalesced CTA event.
- [`run_ghidra_callback_order.py`](run_ghidra_callback_order.py) runs exactly `Create Address Tables`, `Reference`, and `ASCII Strings`, then records both tables, reader instructions, and the string extent. The resulting 24-byte extent is asserted by [`ProcessesSeparateCtaCallbacksBeforeTheLaterStringTable`](../reference_tests.cppm).
- [`test_reference_callback_order.exe`](test_reference_callback_order.exe) is the deterministic executable used by the separate-table callback regression.
- [`reference_table_interior_read.cpp`](reference_table_interior_read.cpp) and [`build_table_interior_read.bat`](build_table_interior_read.bat) build a mixed pointer table whose code target reads the pointed-to string at its base and at offset ten. The fixture isolates whether those reads exist before Reference evaluates the table's string target.
- [`run_ghidra_table_interior_read.py`](run_ghidra_table_interior_read.py) records the undefined Listing and incoming references before analysis, then the final string extent, code instructions, and base/interior references after exactly `Create Address Tables` and `Reference`. The pre-state has no interior instruction reference; Ghidra creates the full string, then the deferred code target contributes both reads.
- The same runner's `preseed_code_target` mode disassembles the fixture's base/interior reader before the analyzer schedule, then runs exactly `Create Address Tables`, `Reference`, and `ASCII Strings`. This checks that an already-listed interior READ prevents Reference from claiming the CTA string and lets the standalone string analyzer create the padded extent; its JSON output belongs under `build/`.
- Its `isolated_phases` mode runs `Create Address Tables`, then replays `AutoAnalysisManager.codeDefined(tableRange)` after enabling Reference. This is the exact scheduling notification emitted by `AddressTableAnalyzer`, so the normal instruction callback is exercised without relying on a second `project.analyze()` call.
- [`test_reference_table_interior_read.exe`](test_reference_table_interior_read.exe) is the deterministic executable used by the Ghidra probe and the native `CreatesTableStringBeforeDiscoveredCodeInteriorRead` regression.
- [`run_ghidra_incremental_reference_callbacks.py`](run_ghidra_incremental_reference_callbacks.py) directly calls the Java `Reference` analyzer after the fixture's base-read instruction and later interior-read instruction. Its optional `batched` mode disassembles both first and invokes one callback, exposing how the same references interact with callback grouping.
- [`inspect_gta5_reference_cells.py`](inspect_gta5_reference_cells.py) imports GTA5 without running analysis and records loader-time ReferenceManager edges, relocation rows, Listing owners, and memory-block facts at selected cells and code seeds. This distinguishes import-time pointer evidence from edges produced by CTA or Reference; output belongs under `build/`.
- [`inspect_gta5_function_listing_deltas.py`](inspect_gta5_function_listing_deltas.py) runs exactly `Create Address Tables`, `Reference`, and `ASCII Strings`, then records before/after Listing instructions, containing functions, incoming references, and overlapping program-change events. Optional positional addresses select the sampled locations; without them the two historical instruction-count examples are used.
- [`../../README.md`](../../README.md) describes the fixture collection boundary.

## Java contract

The implementation is
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java`.
It examines existing instructions, data, relocations, and operand objects, rejecting
references outside memory or inside offcut functions and preserving stronger existing
references. This fixture explicitly disassembles executable bytes, then enables
`Create Address Tables` and `Reference`; the script reports actual instruction and
data-source references, pointer cells, and string ranges while preserving the distinction
between `DEFAULT` disassembler relations and the target analyzers' listing effects.

## Reproduction

Run `build.bat`, then
`scripts\\run_ghidra_python.bat \features\\analyzer\\test_data\\reference\\run_ghidra.py`
from the repository root.

To reproduce the CTA-scoped code-pointer case, run `build_table_code_target.bat`, then invoke
`scripts\\run_ghidra_python.bat services\\analyzers\\reference\\tests\\data\\run_ghidra_table_code_target.py services\\analyzers\\reference\\tests\\data\\test_reference_table_code_target.exe tests\\ghidra_analysis_oracle\\data\\run_ghidra.py build\\reference_table_code_target_ghidra.json`.

To reproduce the Reference-to-Shared-Return callback case, run `build_shared_return.bat`, then invoke
`scripts\\run_ghidra_python.bat services\\analyzers\\reference\\tests\\data\\run_ghidra_shared_return.py services\\analyzers\\reference\\tests\\data\\test_reference_shared_return.exe tests\\ghidra_analysis_oracle\\data\\run_ghidra.py build\\reference_shared_return_ghidra.json`.

To reproduce the unseeded-target companion, run `build_shared_return_gap.bat`, then invoke the same runner with
`services\\analyzers\\reference\\tests\\data\\test_reference_shared_return_gap.exe` and
`build\\reference_shared_return_gap_ghidra.json` as its input and output paths.

To inspect the GTA5 import-time reference/relocation state without running analyzers, invoke
`scripts\\run_ghidra_python.bat services\\analyzers\\reference\\tests\\data\\inspect_gta5_reference_cells.py "C:\\path\\to\\GTA5.exe" build\\gta5_reference_cells_import.json`.

To capture exact-three Listing and event state at differential string/code addresses, invoke
`scripts\\run_ghidra_python.bat services\\analyzers\\reference\\tests\\data\\inspect_gta5_function_listing_deltas.py "C:\\path\\to\\GTA5.exe" . build\\gta5_listing_delta_trace.json 0x14190D4C0 0x141461264 0x14146126F 0x14129C2C1`.
