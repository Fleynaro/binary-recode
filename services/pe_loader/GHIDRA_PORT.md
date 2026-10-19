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

## Final-section alignment padding and `SizeOfImage`

**Status: partial compatibility, with bounded final-section acceptance implemented.** Ghidra's
`GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/PeLoader.java` maps sections using
`SectionHeader.getAlignedVirtualSize()`, while `OptionalHeader.java` records the declared `SizeOfImage` without
rejecting a final section solely because its alignment padding crosses that value. The original section alignment
rules are in `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/SectionHeader.java`.

The native parser in [`src/pe_loader.cppm`](src/pe_loader.cppm) keeps the `SizeOfImage` allocation and address bounds
strict. It now uses each section's unrounded mapped size (`max(VirtualSize, SizeOfRawData)`) for the image-bound
check, while the SectionAlignment-rounded `virtual_extent` remains active for overlap detection. This accepts the
GTA5 image used by [`gta5_minimal_smoke.json`](../analyzers/tests/cli/gta5_minimal_smoke.json): its last `.text`
section ends exactly at `SizeOfImage`, while its unused rounded tail extends 0xC00 bytes farther. The native loader
does not expose that trailing alignment padding as readable image bytes, so exact Ghidra memory-block parity remains
partial. The focused regression is
[`AcceptsFinalSectionEndingAtUnalignedSizeOfImage`](tests/pe_loader_tests.cpp), registered by
[`tests/CMakeLists.txt`](tests/CMakeLists.txt) and run through [`build.bat pe`](../../build.bat).

The service now classifies named PE exports by mapped section permissions: executable targets and forwarded exports are functions, while targets in non-executable sections are data symbols. This preserves exported global variables for downstream search. The mapping is intentionally a loader-level heuristic because PE export records do not carry a function-versus-object discriminator; an unusual function exported from a non-executable section can therefore be classified as data. Coverage uses both the parser fixture and the analyzer integration executable in [`tests`](tests/README.md).

The native `LoadedPeImage::read_memory_window` API provides a checked borrowed span for repeated small reads such as the analyzer's 16-byte Sleigh decode window. It uses the same image/region bounds as `read_memory`, can stop at a section boundary, and may enforce execute permission in the same lookup; the caller must keep the image alive and unmoved while using the span. This is a performance API only and does not extend Ghidra's compatibility boundary or expose bytes outside mapped regions.

## AMD64 chained unwind rows

File-based [loader](src/pe_loader.cppm) loads retain a normalized origin as native metadata for adjacent-artifact resolution; byte-span loads retain no path. This adds no parsing or analysis behavior, no file reopening, and no raw path telemetry. [Parser tests](tests/pe_loader_tests.cpp) cover both origin cases.

**Status: partial, with chained-entry ownership implemented.** The original Ghidra sources studied for this behavior are `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java` and `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/PEx64UnwindInfo.java`. The PE directory dispatch is in `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ExceptionDataDirectory.java`.

Ghidra reads each AMD64 `RUNTIME_FUNCTION`, parses its `UNWIND_INFO`, and follows `UNW_FLAG_CHAININFO` recursively with cycle protection. During markup it creates a function only for a row without chained unwind information. The native parser now retains the referenced parent tuple (`begin_rva`, `end_rva`, and `unwind_info_rva`) as [`ChainedRuntimeFunction`](src/pe_loader.cppm); it reads the aligned fixed tuple but does not decode unwind opcodes, exception handlers, or language-specific handler data. Invalid or unmapped chain tuples remain unclassified instead of making an otherwise loadable image fail.

The shared analyzer maps valid chained rows back to their exact parent table row, suppresses fragment entries, and extends the parent's provider end bound through the greatest linked fragment end. Control-flow traversal still determines which instruction bytes enter the body, so unreachable padding remains excluded. The focused fixture regression is [`FoldsChainedRuntimeRowsIntoTheirParent`](../analyzers/shared/tests/function_body_tests.cppm), parser-format coverage is in [`pe_loader_tests.cpp`](tests/pe_loader_tests.cpp), and the end-to-end oracle comparison is in [`FunctionReportGenerationWritesAllOracleStyleFiles`](../../runtime/rpc/tests/integration/backend_service_integration_tests.cppm).

The preserved invariants are that independent runtime rows remain independent functions, only a chain tuple that exactly identifies a non-chained parent row is merged, and AMD64 parsing remains metadata-only with respect to code bytes. ARM-family packed records and other architectures do not use this chain decoder. A malformed chain that cannot be resolved may still appear as a standalone provider function; a valid chained fragment whose parent is absent from the table is likewise retained conservatively. The main risk is incomplete handling of unusual or nested unwind chains; the analyzer resolves nested references only when every referenced table tuple matches and the chain terminates without a cycle. Broader unwind opcode and exception-handler interpretation remains follow-up work.

Implementation and tests are wired through [`CMakeLists.txt`](CMakeLists.txt), [`tests/CMakeLists.txt`](tests/CMakeLists.txt), and the root [`build.bat pe` wrapper](../../build.bat). The module overview and ownership boundaries are in [`README.md`](README.md); the shared provider-boundary logic and its dedicated port evidence are in [`../analyzers/shared/src/analyzer_context.cppm`](../analyzers/shared/src/analyzer_context.cppm) and [`../analyzers/shared/GHIDRA_PORT.md`](../analyzers/shared/GHIDRA_PORT.md).
