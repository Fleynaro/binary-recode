# Ghidra Port Evidence

This document records the native port of **Condense Filler Bytes** and links
the implementation, tests, configuration, and fixture evidence.

The native source is [`src/condense_filler_bytes.cppm`](src/condense_filler_bytes.cppm),
the target is [`CMakeLists.txt`](CMakeLists.txt), the wrapper is [`build.bat`](build.bat),
and the focused tests are [`tests/condense_filler_bytes_tests.cppm`](tests/condense_filler_bytes_tests.cppm).
Shared dependencies are documented in [`../shared/README.md`](../shared/README.md).

## Original Source

- [`CondenseFillerBytesAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/analyzers/CondenseFillerBytesAnalyzer.java)
  supplies `determineFillerValue()`, `added()`, `countUndefineds()`, option
  defaults, and `replaceFillerBytes()`.
- [`AlignmentDataType.java`](../../../../Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/AlignmentDataType.java)
  supplies the alignment datatype represented by the native `alignment` data
  object.
- [`AnalysisContext`](../shared/src/analyzer_context.cppm) supplies function,
  instruction, data, and mapped-memory state without introducing a second PE or
  Sleigh implementation.

## Transferred Behavior

- Every function contributes only its immediately following undefined byte to
  Auto-mode frequency detection.
- The native descriptor follows Ghidra's `BYTE_ANALYZER` event routing:
  `AutoAnalysisManager.blockAdded()` and `externalAdded()` schedule byte
  analyzers, while `dataDefined()` and `functionDefined()` schedule separate
  task lists. The native analyzer therefore listens only for new memory and
  external additions; its own alignment-data writes cannot recursively trigger
  another full-function scan.
- Auto mode selects the byte with the greatest boundary-sample count; the
  native helper keeps the result deterministic by selecting the lowest byte on
  a tie, while Java's `HashMap` iteration leaves ties unspecified.
- The winning byte is used to count a contiguous undefined run, and the run is
  ignored when it is shorter than the configured minimum. Native
  handles unowned mapped bytes, which Ghidra's Listing virtualizes as undefined
  `DefaultDataType` units through `CodeManager.getCodeUnitContaining()` and
  `instantiateUndefinedOrExternalData()`. Native also accepts explicitly stored
  `DefaultDataType` (`undefined`) objects during boundary sampling and run
  counting, then uses `AnalysisContext::add_alignment_data()` to replace only
  those undefined units. Sized types such as `undefined8` are defined Data and
  remain barriers.
- Explicit filler selection bypasses frequency detection.
- Alignment data is add-only, overlap-safe, and idempotent under repeated event
  scheduling.
- Native membership checks use the shared exact instruction-range query and the nearest preceding non-overlapping data unit. Only explicit `DefaultDataType` objects (`undefined`) remain eligible; `undefined1`/`undefined8` sized data types, pointers, arrays, `alignment`, and instructions are defined barriers.
- Alignment data is defined under Ghidra's `DataDB.isDefined()` contract because its datatype is not `DefaultDataType`; on a repeated analysis pass it is therefore not reused as an Auto boundary sample. This follows `getUndefinedDataAt()` rather than retaining a native-only historical-sample exception.
- Auto filler is recomputed on every `added()` callback. A second explicit call can choose a different still-undefined boundary pattern after first-pass AlignmentDataType objects become defined; this is Java behavior, not an idempotence defect. The global pipeline stability test pins the first-pass value, and a focused CFB regression demonstrates the Auto reselection separately.
- The full-function sampling pass retains each usable boundary. Materialization visits only samples equal to the selected filler and rechecks whether earlier alignment writes claimed the address; this removes redundant boundary reads while preserving Java's live listing checks and output order. Both phases publish bounded work progress, and filler-byte counting periodically checks cancellation. These runtime diagnostics and cancellation points do not change the selected filler or alignment ranges.
- The native default minimum remains the shared model's configured value; the
  fixture explicitly sets the original report's value of one.

## Differences and Risks

- The Java listing can expose a one-byte virtual `DefaultDataType` code unit
  for unowned mapped memory. Native's absent `DataObject` is equivalent. Stored
  `DefaultDataType` units use type `undefined` and can be replaced through the
  shared alignment API. Ghidra's `DataDB.isDefined()` treats sized types such as
  `undefined8` as defined; native preserves those and all unaffected defined
  prefix/suffix records.
- Java `Options` registration is represented by existing `AnalysisOptions`
  fields; this module does not add a separate option registry.
- The native result records alignment semantics but does not provide GUI
  datatype rendering such as `align(1)`.

## Verification

[`tests/condense_filler_bytes_tests.cppm`](tests/condense_filler_bytes_tests.cppm)
uses the real fixture and hardcodes the `0x1400002B9`/one-byte result from
[`tests/data/test_condense_filler_bytes.md`](tests/data/test_condense_filler_bytes.md).
It verifies a majority choice across three distinct observed bytes, Auto
selection on the fixture, matching explicit-byte selection, a two-byte minimum
against a one-byte run, preservation of preexisting data at the boundary, and
idempotent reruns. It never reads the Markdown file at runtime. PyGhidra fixture
scripts must be launched via
[`scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat).
