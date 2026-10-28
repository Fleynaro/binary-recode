# Embedded Media

Ports `EmbeddedMediaAnalyzer.added()` and its bookmark option from
[`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/EmbeddedMediaAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/EmbeddedMediaAnalyzer.java).

The analyzer scans initialized mapped PE regions and parses GIF87a/GIF89a,
PNG, JPEG/JFIF, WAVE, MIDI, AU, and AIFF/AIFC candidates before adding an
`EmbeddedMediaRecord` and a corresponding `DataObject`. Media lengths preserve
the dynamic datatype contracts used by the original media datatypes, including
signed AIFF `FORM` lengths read according to the PE program's little-endian
language, checked Java-int header addition, and the original masked signature
minimum lengths. Analysis bookmarks use the original category and comment
strings.

JPEG parity is partial: Ghidra's analyzer reaches `JPEGDataType.getLength()`
through `CreateDataCmd` and `CodeManager.createCodeUnit()`, and that method calls
`ImageIO.read()` before accepting a dynamic length. Native code currently checks
JFIF signature/marker termination only; it does not claim ImageIO-equivalent
acceptance. Event-scoped scanning and indexed listing-overlap checks also remain
shared-infrastructure follow-ups, as recorded in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).

The declaration and implementation are in [`src/embedded_media.cppm`](src/embedded_media.cppm),
the target and test registration are in [`CMakeLists.txt`](CMakeLists.txt), the
incremental wrapper is [`build.bat`](build.bat), and the fixture-backed
GoogleTests are in [`tests/embedded_media_tests.cppm`](tests/embedded_media_tests.cppm).
Human-readable fixture evidence is under [`tests/data/`](tests/data/), and shared
model dependencies are under [`../shared/`](../shared/).

Porting decisions and known differences are recorded in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
