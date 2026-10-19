# ASCII Strings: Ghidra Port Ledger

## Status and boundaries

**Partial:** analyzer filtering/materialization, candidate scoring/model parsing, candidate decoding, byte-width matching, and range scanning now have source-backed C++23 implementations. The structural peer has implemented `DataUtilities`; root-owned CMake activation/build and concrete runtime execution remain. Compilation and differential behavior remain unverified; no equivalence claim is made.

Preserve n-gram scoring, candidate filtering, offcut/substring rules and null-padding decisions.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

No fake successful analyzer path is used. String model I/O requires a real `.sng` resource, the local native loader accepts either an explicit path or finds a basename under `GHIDRA_INSTALL_DIR/Ghidra/Features/Base/data/stringngrams`, and malformed/missing models fail. Model-option enum choices are transported through the available typed `Options` integer API using their original numeric values; the abstract model currently has no enum GUI/storage interface. All runtime outputs and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Original method ledger

### StringsAnalyzer.java

Original source path in `GHIDRA_SOURCE_DIR`: `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java`. Its revision and file/method SHA-256 values are in the [locked source inventory](../SOURCE_LOCK.json); file SHA-256 (LF): `7f0762f46264f2526dce8d879707cd64cd31b392bdf5a286ad9602c0beddaee1`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `StringsAnalyzer.Alignment` | `<init>(int alignment)` | 115?117 | Translated; dependencies pending |
| `StringsAnalyzer.Alignment` | `int getAlignment()` | 119?121 | Translated; dependencies pending |
| `StringsAnalyzer.MinStringLen` | `<init>(int minLength)` | 150?152 | Translated; dependencies pending |
| `StringsAnalyzer.MinStringLen` | `int getMinLength()` | 154?156 | Translated; dependencies pending |
| `StringsAnalyzer` | `<init>()` | 191?196 | Translated; dependencies pending |
| `StringsAnalyzer` | `boolean canAnalyze(Program program)` | 198?202 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setCreateStringOverExistingString(boolean b)` | 204?206 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setCreateStringOverExistingReference(boolean b)` | 208?210 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setMinStringLength(int length)` | 212?214 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setRequireNullTermination(boolean b)` | 216?218 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setStringStartAlignment(int alignment)` | 220?241 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setModelName(String name)` | 249?252 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setForceModelReload(boolean b)` | 259?261 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setStringEndAlignment(int alignment)` | 268?270 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setSearchAccessibleMemoryBlocks(boolean b)` | 278?280 | Translated; dependencies pending |
| `StringsAnalyzer` | `boolean added(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 282?347 | Translated; dependencies pending |
| `StringsAnalyzer` | `AddressSet getMemoryBlockAddresses(MemoryBlock[] blocks)` | 349?361 | Translated; dependencies pending |
| `StringsAnalyzer` | `void createStringIfValid(FoundString foundString, Program program, AddressSetView addressSet, TaskMonitor monitor)` | 382?464 | Translated; dependencies pending |
| `StringsAnalyzer` | `int getStringPadLength(Program program, Address endAddress)` | 469?498 | Translated; dependencies pending |
| `StringsAnalyzer` | `int getValidPadLength(Program program, Address stringEndAddress, int padLength)` | 509?530 | Translated; dependencies pending |
| `StringsAnalyzer` | `boolean hasOffcut(Address startAddress, Address endAddress, Program program)` | 532?545 | Translated; dependencies pending |
| `StringsAnalyzer` | `void registerOptions(Options options, Program program)` | 547?580 | Translated; dependencies pending |
| `StringsAnalyzer` | `void optionsChanged(Options options, Program program)` | 582?619 | Translated; dependencies pending |
| `StringsAnalyzer` | `void setTrigramFileName(String name)` | 621?623 | Translated; dependencies pending |
| `StringsAnalyzer` | `void findStrings(final Program program, AddressSetView addressSet, int minimumStringLength, int alignVal, boolean requireNullTermination, boolean includeAllCharWidths, TaskMonitor monitor)` | 640?651 | Translated; now wired to local source-backed StringSearcher; runtime pending |

### StringSearcher.java and AbstractStringSearcher.java

Original source paths in `GHIDRA_SOURCE_DIR`: `Ghidra/Features/Base/src/main/java/ghidra/program/util/string/StringSearcher.java` and `.../AbstractStringSearcher.java`. Matching shared character helpers are listed in [SOURCES.txt](../SOURCES.txt), and source revision evidence is in [SOURCE_LOCK.json](../SOURCE_LOCK.json).

| Original class/method | Native transfer | Preserved source behavior |
|---|---|---|
| `StringSearcher` constructors and width selection | [StringSearcher.cppm](src/StringSearcher.cppm) | UTF-8 always; UTF-16/UTF-32 selected from `wideCharSize` unless all widths are requested; source endian retained. |
| `AbstractStringSearcher.addUTF16Matchers` / `addUTF32Matchers` | [StringSearcher.cppm](src/StringSearcher.cppm) | Source offset set for each alignment, including overlapping offset 1/2/3 candidates. |
| `AbstractStringSearcher.search` / `updateAddressesToSearch` | [StringSearcher.cppm](src/StringSearcher.cppm) | Nullable input fallback, initialized-memory intersection, source progress maximum, per-range cancellation. |
| `AbstractStringSearcher.searchRange` / `adjustRangeForAlignment` | [StringSearcher.cppm](src/StringSearcher.cppm) | Matcher reset per contiguous range, aligned start trimming, 1000-byte progress updates, inaccessible-byte value `-1`, and final unterminated sequence flush. |
| `StringSearcher.processSequence` | [StringSearcher.cppm](src/StringSearcher.cppm) | Required-terminator filtering and byte-inclusive FoundString extent, including terminator units. |
| `MultiByteCharMatcher` constructor / `add` / `getSequence` / `reset` | [MultiByteCharMatcher.cppm](src/MultiByteCharMatcher.cppm) | Source endian conversion, width grouping, offset overlap, signed UTF-16/UTF-32 code-unit handling, and byte-bound conversion. |
| `MinLengthCharSequenceMatcher` | [shared implementation](../shared/semantics/MinLengthCharSequenceMatcher.cppm) | Reused source state machine; minimum counts characters excluding terminator and retains the original reset/index behavior. |
| `FoundString` constructors / `getString` / accessors | [FoundString.cppm](src/FoundString.cppm) | Byte extent/type retained; ASCII-compatible decoded content excludes only final zero code unit. |
| `StringAndScores` normalization / score accessors | [StringAndScores.cppm](src/StringAndScores.cppm) | Original/lowercase strings, ASCII replacement, Java trim boundary, repeated-space/tab collapse, score and strict threshold comparison. |
| `NGramUtils.startNewSession` / parser / `scoreString` | [NGramUtils.cppm](src/NGramUtils.cppm) | Exact threshold table, model marker/count grammar, add-one smoothing, base-10 log probabilities, mean score, and process-level same-name cache. |

Scoring/model source paths in `GHIDRA_SOURCE_DIR`: `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java` and `StringAndScores.java`; candidate source: `Ghidra/Features/Base/src/main/java/ghidra/program/util/string/FoundString.java`; width-matcher source: `Ghidra/Features/Base/src/main/java/ghidra/util/ascii/MultiByteCharMatcher.java`. The sibling string-matcher files are accessed directly in the configured source tree because those helper files are not part of the analyzer inventory lock. Their matching translated matcher sources are registered in [CMakeLists.txt](CMakeLists.txt), reusing [MinLengthCharSequenceMatcher.cppm](../shared/semantics/MinLengthCharSequenceMatcher.cppm), [Sequence.cppm](../shared/semantics/Sequence.cppm), and [ByteStreamCharMatcher.cppm](../shared/semantics/ByteStreamCharMatcher.cppm).

### String datatype identities

The matcher-produced fixed built-ins and command-selected terminated type are local [StringDataTypes.cppm](src/StringDataTypes.cppm) types with source widths, runtime type distinction, and source value decoding. `TerminatedStringDataType` preserves the original type name `TerminatedCString`, terminated layout, and default dynamic size `-1`; it does not alias to fixed `string`. Original source paths in `GHIDRA_SOURCE_DIR` are `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/StringDataType.java`, `UnicodeDataType.java`, `Unicode32DataType.java`, `TerminatedStringDataType.java`, and `AbstractStringDataType.java`.

`AbstractStringDataType::getLength(MemBuffer&, int)` ports the Java dynamic-length entry point. Its native `getLength(Memory&, AddressPtr, int maxLength)` adapter clamps the requested scan to the containing block end, scans only complete encoded code units, returns a byte extent including the null unit, and returns `-1` if no terminator is found within the bound. Root-side `DataUtilities` must call this for nonpositive CreateStringCmd lengths and pass the resolved extent to Listing; that integration is outside the ASCII folder. This bounded behavior intentionally prevents a terminated string from extending into an adjacent block.

## Risks, unsupported cases and follow-up

All native cases are unsupported until the implementation and required engine dependencies exist. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Compile the real target, execute the matched integration PE, then compare complete GTA V entities and semantic scheduling events before declaring completion.

## Transfer details and unresolved direct dependencies

[StringsAnalyzer](src/StringsAnalyzer.cppm) retains model session ordering, every original option value, class-initialized absolute minimum capture, per-space state reset, existing-substring/offcut checks, partial-read padding behavior, insertion mode, and source error categories. The searcher includes UTF-16 when data-organization `wideCharSize` is two despite `allCharWidths=false`, and analogously includes UTF-32 at width four. `Options` currently exposes typed integer/string/boolean operations but no enum operations, so the source alignment and minimum choices are stored as original integer values; minimum values outside 4..25 fall back to the source default and invalid start alignment uses the original setter fallback. This preserves effective option semantics but not a future enum-specific GUI representation.

Candidate contents are not emitted in telemetry; actual string values must remain in canonical entity output. The runtime must provide readable initialized bytes, loaded/access flags, the compiler `wideCharSize`, listing data lookup/mutation, reference existence, and the installed `.sng` resource. The structural peer's `DataUtilities` provides `isUndefinedRange(Program&, AddressPtr, AddressPtr)` and `createData(Program&, AddressPtr, DataTypePtr, int, ClearDataMode)`; root must still activate `shared/disassembly` in CMake. `StringAndScores` lowercasing uses locale-independent ASCII folding; Java's default-locale `String.toLowerCase()` differs for a small set of characters under locales such as Turkish, but matcher-produced candidates contain only ASCII characters. Runtime logs/candidate events and full Java/native comparisons remain unvalidated.
