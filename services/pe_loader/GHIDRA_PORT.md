# Ghidra Port Evidence

The service preserves behavior from `Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/PeLoader.java`, `PortableExecutable.java`, `NTHeader.java`, `OptionalHeader.java`, and the PE directory classes. The checked parser/value model remains in [`../../services/pe_loader/src/pe_loader.cppm`](../../services/pe_loader/src/pe_loader.cppm) and is not simplified.

This adapter intentionally separates parser facts from original `Program`/`MemoryBlock` side effects. Function and symbol creation is represented by runtime events and projection commands instead of hidden mutation during parsing.

## Native mapped-region lookup index

The native [`LoadedPeImage`](src/pe_loader.cppm) retains memory regions in their original header and section-table order
and builds a separate address-sorted index after the validated image is mapped. Point lookups, execute checks, and
bounded byte reads use binary search instead of rescanning every region for each decoded instruction. PE virtual
overlap validation guarantees one owner for every non-empty mapped range; zero-length boundary queries retain the
original first-match rule. This is an internal performance mechanism and does not alter Ghidra compatibility behavior.
Coverage compares indexed results with the ordered region contract in [`pe_loader_tests.cpp`](tests/pe_loader_tests.cpp).

Named imports/exports and base-relocation entries are promoted into canonical `core::Symbol` and `core::Relocation` values in the `PeLoadResult` contract. Parser-specific ordinal/hint and directory diagnostics remain in the native detail model because those fields have no direct domain equivalent yet.

## Section block alignment and `SizeOfImage`

**Status: source-aligned mapping implemented and PE tests pass.** The original behavior is in
`GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/PeLoader.java`, method
`processMemoryBlocks`, and `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/SectionHeader.java`,
methods `getAlignedVirtualSize` and `getAlignedSizeOfRawData`. Ghidra rounds nonzero virtual sizes to
`SectionAlignment`; when `VirtualSize` is zero it falls back to the file-aligned raw size. Raw data is rounded to
`FileAlignment`, capped by the mapped virtual size, and truncated at the available file bytes. Any remaining block
tail is zero-filled. A section can consequently map beyond optional-header `SizeOfImage`; this is source behavior, not
an analyzer-specific heuristic.

`DataDirectory.parsed_successfully` now mirrors Java `DataDirectory.hasParsedCorrectly()`: the flag is set only after
the corresponding directory parser accepts its record and is left clear for absent, unsupported, or tolerated-invalid
slots. Runtime import code consumes this status before materializing directory bookmarks, avoiding annotations for
directories the Java loader would skip.

Resource leaves now retain the complete ordered identifier path rather than only the type/name/language convenience
tuple. This supports source `ResourceDirectoryEntry.getResources()` labels at arbitrary depth. Runtime markup consumes the
validated tree and leaves in [`InMemoryProgram.cppm`](../analyzers_new/shared/runtime/InMemoryProgram.cppm); its current
core-fixture resource records match Java exactly, while less-common payload datatypes and GUI comments remain partial.

The native [`LoadedPeImage`](src/pe_loader.cppm) now keeps declared `SizeOfImage` as format metadata while sizing its
zero-filled backing store to the largest Ghidra-visible section end. `maximum_image_size` bounds both the declaration
and actual allocation, so source-compatible trailing padding cannot trigger unbounded memory use. Regions without
file-backed bytes retain readable zero-fill but are marked uninitialized, matching Ghidra's uninitialized-block path.
The focused regressions are [`AlignsMappedSectionAndFileBackedExtents`](tests/pe_loader_tests.cpp),
[`MapsZeroVirtualSizeFromAlignedRawSize`](tests/pe_loader_tests.cpp),
[`KeepsVirtualOnlySectionUninitialized`](tests/pe_loader_tests.cpp), and
[`MapsFinalSectionAlignmentPaddingBeyondSizeOfImage`](tests/pe_loader_tests.cpp); they are registered by
[`tests/CMakeLists.txt`](tests/CMakeLists.txt) and run through [`build.bat pe`](../../build.bat).

The Ghidra 12.3 core-PE differential fixture additionally verifies all seven initial memory-block entities, including
their byte hashes, match after this change. The comparator report is the ignored build-tree artifact
[`import-after-memory-alignment-20261019-2318.json`](../../build/analyzers_new/import-after-memory-alignment-20261019-2318.json).
The later [`import-after-resource-markup-20261020-0003.json`](../../build/analyzers_new/import-after-resource-markup-20261020-0003.json)
shows all core resource rows match. The core AMD64 exception/unwind rows and base-relocation table data have since been
matched by the analyzer runtime; debug/CodeView data and unusual handler/packed-architecture payloads remain partial.

`BaseRelocationDataDirectory.markup` is now represented by `seedPeRelocationMarkup`: each validated block creates an
8-byte `/PE/IMAGE_BASE_RELOCATION` unit followed by one `/word` unit per encoded TypeOffset, advancing by SizeOfBlock.
This is metadata only; the parser's relocation-fixup/application operation remains independent. The post-fix core
comparison is in [`import-after-relocation-markup-20261020-0020.json`](../../build/analyzers_new/import-after-relocation-markup-20261020-0020.json).

The service now classifies named PE exports by mapped section permissions: executable targets and forwarded exports are functions, while targets in non-executable sections are data symbols. This preserves exported global variables for downstream search. The mapping is intentionally a loader-level heuristic because PE export records do not carry a function-versus-object discriminator; an unusual function exported from a non-executable section can therefore be classified as data. Coverage uses both the parser fixture and the analyzer integration executable in [`tests`](tests/README.md).

The native `LoadedPeImage::read_memory_window` API provides a checked borrowed span for repeated small reads such as the analyzer's 16-byte Sleigh decode window. It uses the same image/region bounds as `read_memory`, can stop at a section boundary, and may enforce execute permission in the same lookup; the caller must keep the image alive and unmoved while using the span. This is a performance API only and does not extend Ghidra's compatibility boundary or expose bytes outside mapped regions.

## AMD64 chained unwind rows

File-based [loader](src/pe_loader.cppm) loads retain a normalized origin as native metadata for adjacent-artifact resolution; byte-span loads retain no path. This adds no parsing or analysis behavior, no file reopening, and no raw path telemetry. [Parser tests](tests/pe_loader_tests.cpp) cover both origin cases.

**Status: partial, with chained-entry ownership implemented.** The original Ghidra sources studied for this behavior are `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java` and `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/PEx64UnwindInfo.java`. The PE directory dispatch is in `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ExceptionDataDirectory.java`.

Ghidra reads each AMD64 `RUNTIME_FUNCTION`, parses its `UNWIND_INFO`, and follows `UNW_FLAG_CHAININFO` recursively with cycle protection. During markup it creates a function only for a row without chained unwind information. The native parser now retains the referenced parent tuple (`begin_rva`, `end_rva`, and `unwind_info_rva`) as [`ChainedRuntimeFunction`](src/pe_loader.cppm); it reads the aligned fixed tuple but does not decode unwind opcodes, exception handlers, or language-specific handler data. Invalid or unmapped chain tuples remain unclassified instead of making an otherwise loadable image fail.

The analyzer runtime consumes the validated parser rows in `seedPeExceptionMarkup`, creating `/PE/_IMAGE_RUNTIME_FUNCTION_ENTRY` records and deduplicated `/PEx64_UnwindInfo` units. The dynamic extent follows the source header/code-count/handler/chain component layout; the core PE initial snapshot matches all 23 function records and its AMD64 unwind units. This preserves data-unit presence and boundaries only: nested unwind-code interpretation and handler-specific language data remain explicitly partial.

The shared analyzer maps valid chained rows back to their exact parent table row, suppresses fragment entries, and extends the parent's provider end bound through the greatest linked fragment end. Control-flow traversal still determines which instruction bytes enter the body, so unreachable padding remains excluded. The focused fixture regression is [`FoldsChainedRuntimeRowsIntoTheirParent`](../analyzers/shared/tests/function_body_tests.cppm), parser-format coverage is in [`pe_loader_tests.cpp`](tests/pe_loader_tests.cpp), and the end-to-end oracle comparison is in [`FunctionReportGenerationWritesAllOracleStyleFiles`](../../runtime/rpc/tests/integration/backend_service_integration_tests.cppm).

The preserved invariants are that independent runtime rows remain independent functions, only a chain tuple that exactly identifies a non-chained parent row is merged, and AMD64 parsing remains metadata-only with respect to code bytes. ARM-family packed records and other architectures do not use this chain decoder. A malformed chain that cannot be resolved may still appear as a standalone provider function; a valid chained fragment whose parent is absent from the table is likewise retained conservatively. The main risk is incomplete handling of unusual or nested unwind chains; the analyzer resolves nested references only when every referenced table tuple matches and the chain terminates without a cycle. Broader unwind opcode and exception-handler interpretation remains follow-up work.

Implementation and tests are wired through [`CMakeLists.txt`](CMakeLists.txt), [`tests/CMakeLists.txt`](tests/CMakeLists.txt), and the root [`build.bat pe` wrapper](../../build.bat). The module overview and ownership boundaries are in [`README.md`](README.md); the shared provider-boundary logic and its dedicated port evidence are in [`../analyzers/shared/src/analyzer_context.cppm`](../analyzers/shared/src/analyzer_context.cppm) and [`../analyzers/shared/GHIDRA_PORT.md`](../analyzers/shared/GHIDRA_PORT.md).
