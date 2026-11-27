# Ghidra Port Evidence

This file records the native port of **Embedded Media**. It complements
[`README.md`](README.md), [`src/embedded_media.cppm`](src/embedded_media.cppm),
[`tests/embedded_media_tests.cppm`](tests/embedded_media_tests.cppm), and
[`CMakeLists.txt`](CMakeLists.txt).

## Original Sources

- [`EmbeddedMediaAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/EmbeddedMediaAnalyzer.java)
  supplies the analyzer name, block-analysis scheduling, byte-pattern list,
  undefined-listing guard, CreateData behavior, and bookmark option.
- [`GifDataType.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/GifDataType.java)
  and its `GIFResource` parser supply GIF dynamic lengths.
- [`PngDataType.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PngDataType.java)
  and [`PngResource.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/PngResource.java)
  supply PNG signature, CRC, chunk, and dynamic-length behavior, including the
  10 MiB maximum for an individual chunk.
- [`JPEGDataType.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/JPEGDataType.java),
  [`WAVEDataType.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/WAVEDataType.java),
  [`MIDIDataType.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/MIDIDataType.java),
  [`AUDataType.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AUDataType.java),
  and [`AIFFDataType.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AIFFDataType.java)
  supply the remaining magic and length rules.
- `CreateDataCmd.applyTo()` calls `DataUtilities.createData()`, then `ListingDB.createData()` delegates
  to `CodeManager.createCodeUnit()`. For `JPEGDataType`, `CodeManager` invokes the dynamic
  `getLength(MemBuffer, maxLength)` method; `JPEGDataType.getLength()` itself calls `ImageIO.read()`
  and returns a consumed length only for a decoded image. The analyzer does not call `getValue()`.
- `AIFFDataType.java` obtains the four-byte `FORM` length through
  `MemBuffer.getInt()`. For the PE programs handled by this port, that getter
  follows the little-endian program language, even though AIFF conventionally
  stores this field in big-endian order.
- `PngResource.scanContents()` rejects both CRC mismatches and missing chunk bytes.
  The fixture now contains an IEND chunk with an invalid CRC and a truncated IEND
  chunk; Ghidra and native analysis each retain only the separate CRC-valid PNG.

## Transferred Behavior

- Search is limited to initialized mapped memory and never overwrites an
  existing native instruction or data object.
- All media signatures from the Java analyzer are covered, including both GIF
  revisions and both AIFF form types.
- Dynamic lengths are bounded by the containing mapped region. PNG's 10 MiB
  per-chunk limit and CRCs, GIF sub-blocks, MIDI tracks, and RIFF/FORM lengths
  are checked before mutation. AIFF's raw FORM size is interpreted as the
  signed little-endian Java int used by the PE language, and total-length
  addition is rejected when Java's positive int range would be exceeded.
- Search prefilter minima now match the original registered byte patterns:
  GIF 6, PNG 8, masked JPEG/JFIF 11, WAVE 15, MIDI 18, AU 4, and AIFF/AIFC 12
  bytes. In particular, the JPEG mask ignores bytes 2 through 5 and WAVE does
  not require a sixteenth byte merely to match its signature.
- MIDI length traversal follows `MIDIDataType.getLength()`: it counts the
  declared `MTrk` chunks and includes bounded intervening chunks in the dynamic
  length. The fixture's two-track case includes a `JUNK` chunk between tracks
  and produces the same 48-byte object in Ghidra and native tests. The analyzer's
  18-byte search pattern requires the first `MTrk` immediately after the header;
  the native length validator preserves that boundary and rejects a pre-track
  chunk as the Ghidra analyzer does. A truncated file that declares two tracks
  but contains one is rejected by both implementations.
- AIFF/AIFC `FORM` lengths match the original program-endian `getInt()` behavior:
  the fixture's little-endian PE accepts both matching form tags and rejects a
  standards-order big-endian length and a little-endian length that exceeds the
  mapped region.
- Successful matches create the model record/data object and the exact
  `Embedded Media` bookmark wording when bookmarks are enabled.
- Repeated event scheduling is idempotent through `AnalysisContext` duplicate
  and overlap checks.

## Native Boundary and Differences

- [`AnalysisContext`](../shared/src/analyzer_context.cppm) owns mapped PE memory
  and listing artifacts; this module does not parse PE headers or decode Sleigh.
- Java Swing/audio value objects are intentionally not represented. The native
  observable contract is the validated type, length, data object, and bookmark.
- **Partial, not equivalent: JPEG acceptance.** `JPEGDataType.getLength()` calls
  `ImageIO.read()` from the analyzer's `CreateDataCmd` path via
  `CodeManager.createCodeUnit()`. Native `jpeg_length()` currently accepts a
  JFIF-prefixed stream after observing SOS and a later EOI marker; it does not
  decode the image or fully validate segment lengths and entropy coding. The
  existing real fixture proves one valid JPEG succeeds in both implementations,
  but does not establish malformed-input parity. No decoder/dependency was
  added: a compatible implementation requires an explicitly approved runtime
  integration and differential tests for valid and malformed JPEGs.
- The Java searcher receives a caller `AddressSetView`; the event-driven native
  pass still scans all initialized regions because exact callback-set handling
  is a shared scheduler/context follow-up. Native `is_defined()` also performs
  full instruction/data map scans for each signature candidate pending bounded
  shared listing queries.

## Verification and Status

[`tests/embedded_media_tests.cppm`](tests/embedded_media_tests.cppm) hardcodes
the ten supported fixture rows from [`tests/data/test_embedded_media.md`](tests/data/test_embedded_media.md)
and never reads Markdown at runtime. The executable fixture and its generator
are in [`tests/data/`](tests/data/), which includes both malformed PNG negatives,
with PyGhidra execution required through
[`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat).

The new focused parser tests cover exact search signature minimums and masks,
AIFF signed length conversion/overflow, and WAVE signed addition boundaries.
They were added during the parity follow-up but were not run in that read-only/
restricted implementation environment. Event-scope and overlap findings are
deferred to shared infrastructure; JPEG decoder-equivalent acceptance remains
unverified and is an open parity gap rather than a claimed port equivalence.
