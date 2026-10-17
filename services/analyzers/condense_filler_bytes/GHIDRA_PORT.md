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
  ignored when it is shorter than the configured minimum.
- Explicit filler selection bypasses frequency detection.
- Alignment data is add-only, overlap-safe, and idempotent under repeated event
  scheduling.
- Native membership checks use the shared exact instruction-range query and the nearest preceding non-overlapping data unit. This changes lookup cost only; the undefined-byte predicate still rejects every byte already owned by code or data.
- On an explicit repeat-analysis pass, native Auto mode continues counting bytes at existing alignment boundaries as historical samples while refusing to rematerialize those defined bytes. This preserves the first pass's selected filler instead of letting each rerun promote the next less-frequent byte pattern. It is a native idempotence extension: Ghidra's `getUndefinedDataAt()` no longer reports an alignment code unit as undefined, and its normal byte-analyzer scheduling does not react to data-definition events.
- The full-function sampling pass retains each usable boundary. Materialization visits only samples equal to the selected filler and rechecks whether earlier alignment writes claimed the address; this removes redundant boundary reads while preserving Java's live listing checks and output order. Both phases publish bounded work progress, and filler-byte counting periodically checks cancellation. These runtime diagnostics and cancellation points do not change the selected filler or alignment ranges.
- The native default minimum remains the shared model's configured value; the
  fixture explicitly sets the original report's value of one.

## Differences and Risks

- The Java listing can expose a variable-length undefined `Data` code unit and
  its default representation. The native model has no undefined code-unit
  object, so the equivalent is an unowned mapped byte sequence.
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
