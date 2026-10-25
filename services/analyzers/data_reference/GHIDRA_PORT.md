# Data Reference Ghidra Port Evidence

Original Ghidra source paths are relative to `GHIDRA_SOURCE_DIR`.

## Scope and Sources

- [`DataOperandReferenceAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java) registers the separate `Data Reference` analyzer as a data analyzer, wraps the inherited callback, and overrides `createFunctions()` as a no-op.
- [`OperandReferenceAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java) owns the shared reference-source iteration, executable-target checks, bounded `PseudoDisassembler.isValidSubroutine()` probe, delayed disassembly command, and pointer/string handling.
- [`ConstantPropagationAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java) supplies the processor-specific reference-analysis priority used to replay code analysis after the delayed decode.
- [`src/data_reference.cppm`](src/data_reference.cppm) owns the native data-phase implementation and cached relocation scan.
- [`../reference/src/reference.cppm`](../reference/src/reference.cppm) exports the inherited ASCII/Unicode string probe and bounded Ghidra-style code-target proof shared by instruction- and data-origin callbacks.
- [`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm) owns the indexed source-reference lookup and delayed flow-disassembly queue.
- [`tests/data_reference_tests.cppm`](tests/data_reference_tests.cppm) contains relocation and data-to-code callback regressions.
- [`tests/data/test_data_reference.cpp`](tests/data/test_data_reference.cpp), [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py), and [`tests/data/test_data_reference.md`](tests/data/test_data_reference.md) provide the original pointer-to-pointer fixture evidence.
- [`../tests/data/test_analyzers_integration.exe`](../tests/data/test_analyzers_integration.exe) is the small PE used to probe Ghidra's `0x14000C320 -> 0x140002090` data-to-code path and the `Entity` LEA.
- [`CMakeLists.txt`](CMakeLists.txt), [`build.bat`](build.bat), and [`README.md`](README.md) define and document the module build, dependencies, and focused validation.

## Port Status

The port is **partial**. The data-origin callback follows validated executable destinations and recognizes referenced ASCII/Unicode strings without creating a function. The source-reference scan is currently indexed at the start address of each explicit native data object; Ghidra's `ReferenceSourceIterator` can expose a broader set of addresses inside a changed range, so aggregate structures with interior source offsets remain a compatibility gap.

## Transferred and Tested

- The analyzer remains a `DATA_ANALYZER` equivalent at priority `602` and consumes `data_added` and `memory_added` events.
- Relocation-backed non-executable cells and pointer-width values continue to produce data-origin `DATA` edges. The normalized relocation index is reused across callbacks; later `data_added` events inspect only relocation cells covered by the newly defined object.
- A relocation record alone is not treated as an existing Ghidra Listing reference. Native follows a source only while its bytes belong to a defined data object (`undefined*` placeholders do not establish ownership), and revisits cells when a prerequisite such as `Reference` materializes pointer data after the initial relocation pass.
- [`DoesNotFollowUnownedRelocationCell`](tests/data_reference_tests.cppm) protects the integration PE case `0x140013960 -> 0x14000C1F8`: an isolated Ghidra probe found no Listing references at either address, so native must not create the relocation-derived edge or target data. [`FollowsDataSectionPointers`](tests/data_reference_tests.cppm) verifies the positive case with its `Reference` prerequisite enabled.
- When an explicit data CodeUnit owns an outgoing `DATA` reference to executable memory, the native pass now checks the destination with the same bounded pseudo-flow proof used by `Reference`. It honors existing ownership, Listing-code, data-access, executable-memory, flow, and offcut guards before accepting a target.
- Accepted code addresses are deferred through the analysis manager. The event priority floor is set so the processor-specific x86 reference callback and the ordinary `Reference` callback observe the decoded code, matching Ghidra's scheduler restart behavior after its one-time disassembly command.
- Data-source memory references reuse `probe_referenced_string()` from the native `Reference` module. That shared helper applies Ghidra's ASCII-first and UTF-16-second recognition rules, records the accepted string and its data object, and avoids independent analyzer-specific string logic.
- The callback deduplicates string targets and tracks visited DataObject ranges as intervals. This preserves Ghidra's `ignoreNewPointers` ownership rule without allocating one entry per address in a large data block.
- Disassembly adds Listing instructions only; the data analyzer does not create a function from a pointer target, matching `DataOperandReferenceAnalyzer.createFunctions()`.
- [`FollowsDataSectionPointers`](tests/data_reference_tests.cppm) verifies two pointer-data rows and a data-only UTF-16 target (`ja-JP`, 12 bytes). The paired Ghidra fixture reports the same three source/target/data-type rows when `Unicode String References` is explicitly enabled.
- [`DisassemblesExecutableTargetReachedFromDataReference`](tests/data_reference_tests.cppm) verifies the integration fixture's pointer cell, decoded unowned LEA, x86-created `DATA` edge to `Entity`, and absence of a function. A Ghidra probe with `Create Address Tables`, `Data Reference`, and `x86 Constant Reference Analyzer` selected observes the same edge.

## Not Transferred and Remaining Risks

- Ghidra's inherited analyzer iterates all references from every CodeUnit in the changed address set. Native currently checks indexed outgoing edges only at each changed data object's start address; references whose source is an interior field of a larger data object are not yet visited.
- Data-origin ASCII/Unicode string probes are now transferred. The base Java callback also contains pointer-data recognition and address-table handling; this native module models those side effects through its PE relocation and explicit pointer-cell passes rather than the complete Java Listing walk. Compare remaining pointer/data side effects against a matched profile before claiming full equivalence.
- Native approximates Ghidra's source iterator with defined `DataObject` ranges. A Ghidra reference source that remains undefined in native state is not followed; add a targeted differential fixture before broadening this gate.
- Ghidra validates candidates through `PseudoDisassembler`; native reuses its bounded reference pseudo-flow approximation. Processor context, delay slots, and uncommon flow types remain limitations shared with the instruction-side implementation.
- The `596` native callback floor is derived from the local processor-constant-reference analyzer descriptor. It is required so generated code can produce downstream LEA references before priority `602`; future analyzer-priority changes must keep this callback contract synchronized.
- Ghidra can repair thunks, add bookmarks, and create analyzer-specific Listing references while processing the same source set. The focused regression covers the known integration PE case and does not claim full equivalence for those side effects.

## Focused Validation

- The dedicated Ghidra fixture runner explicitly enables its nested `Unicode String References` option and completed with three matching data-origin rows, including the 12-byte `unicode` locale. Omitting this option caused a false negative in the initial harness run.
- `services\analyzers\data_reference\build.bat --test` passed all registered Data Reference tests, including the UTF-16 assertion.
- `services\analyzers\reference\build.bat --test` passed the shared Reference regression suite after the string probe became a module export.
- The exact selected full-profile integration run reports 342/342 exact functions, zero body mismatches, and zero string mismatches across 196 expected added/changed strings. See [`native-summary.json`](../../../build/default_profile_fixture_20261024/fixed/native-summary.json).
- The integration fixture was run through `scripts/run_ghidra_python.bat` with the exact selected analyzers `Create Address Tables,Data Reference,x86 Constant Reference Analyzer`. Ghidra decoded `0x140002090` from the pointer cell at `0x14000C320`, emitted a `DATA` relation from the LEA to `0x14000C328`, and did not create a function at the code target.
- The native regression is registered in `analyzer_data_reference_tests`; run it with `build.bat analyzer --test --gtest_filter=AnalyzerPipelineTest.DisassemblesExecutableTargetReachedFromDataReference`.
- Full GTA5 revalidation remains pending. The canonical GTA5 strings oracle is absent, and the available 99.7 MB functions oracle was generated with additional analyzers; use it only for matched-function body comparison, not as an exact full-profile oracle.
