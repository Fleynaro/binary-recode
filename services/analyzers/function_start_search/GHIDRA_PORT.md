# Ghidra Port Evidence

This document records the port of Ghidra's five Function Start Search phase
analyzers. It supplements the module [README](README.md), the implementation in
[`src/function_start_search.cppm`](src/function_start_search.cppm), and the
fixture tests in [`tests/function_start_search_tests.cppm`](tests/function_start_search_tests.cppm).

## Original Sources

- [`FunctionStartAnalyzer.java`](../../../../Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java)
  owns pattern loading, executable-memory search, prerequisite validation,
  disassembly scheduling, delayed candidate handling, and function creation.
- [`FunctionStartPreFuncAnalyzer.java`](../../../../Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPreFuncAnalyzer.java)
  selects the separate `prepatternconstraints.xml` decision tree and runs before
  ordinary block analysis.
- [`FunctionStartFuncAnalyzer.java`](../../../../Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartFuncAnalyzer.java)
  rechecks only candidates whose actions require an existing function.
- [`FunctionStartPostAnalyzer.java`](../../../../Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartPostAnalyzer.java)
  rechecks delayed candidates after code analysis.
- [`FunctionStartDataPostAnalyzer.java`](../../../../Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartDataPostAnalyzer.java)
  rechecks delayed candidates after data analysis.
- [`Pattern.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/Pattern.java),
  [`DittedBitSequence.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/DittedBitSequence.java),
  [`PatternPairSet.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/PatternPairSet.java),
  and [`AlignRule.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/AlignRule.java)
  define byte masks, marker offsets, pair thresholds, action attachment, and raw-match alignment.
- [`MemoryBytePatternSearcher.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/MemoryBytePatternSearcher.java)
  runs post-rules against the raw pattern start and invokes each action for every surviving match;
  [`ProgramMemorySearcher.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/util/bytesearch/ProgramMemorySearcher.java)
  bounds search to each memory block and the selected address set while permitting bounded pattern overlap.
- [`Patterns.java`](../../../../Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/Patterns.java)
  loads language and compiler-specific pattern constraints.
- [`x86-64win_patterns.xml`](../../../../Ghidra/Processors/x86/data/patterns/x86-64win_patterns.xml),
  [`patternconstraints.xml`](../../../../Ghidra/Processors/x86/data/patterns/patternconstraints.xml),
  and [`prepatternconstraints.xml`](../../../../Ghidra/Processors/x86/data/patterns/prepatternconstraints.xml)
  define the source corpus selection for x86 PE programs.
- Native implementation: [`function_start_search.cppm`](src/function_start_search.cppm).
- Native fixture: [`test_function_start_search.cpp`](tests/data/test_function_start_search.cpp),
  generated report [`test_function_start_search.md`](tests/data/test_function_start_search.md),
  and assertions [`function_start_search_tests.cppm`](tests/function_start_search_tests.cppm).
- Build configuration: [`CMakeLists.txt`](CMakeLists.txt) and [`build.bat`](build.bat).

## Behavior Transferred

- The analyzer keeps delayed pattern candidates and action attributes in
  `AnalysisContext`, mirroring Ghidra's address-set property breadcrumbs.
- Pre-function and ordinary pattern matching are independent passes. Each pass
  runs its own corpus search even when the shared candidate map already has
  entries; duplicate mark addresses remain deduplicated.
- The local XML matcher counts fixed mask bits and enforces paired `postbits`
  and `totalbits` thresholds, parses complete hexadecimal/binary byte tokens
  with nibble/bit masks and `#` line comments, and honors a standalone XML
  `mark` attribute unless `<data>` supplies its own `*` marker.
- Paired patterns are combined in pre-pattern/post-pattern order. The paired
  action and alignment tags are read from their containing `<postpatterns>`
  element, and alignment tests use the raw pattern start plus the XML `mark`
  offset, matching `AlignRule` rather than the effective function mark.
- Pattern search is clipped to the callback's selected address set by effective
  mark. It scans only the corresponding raw-start windows, with bounded pattern
  look-behind/look-ahead, and does not match across a PE memory-region boundary.
- Candidate validation checks executable memory, parsed post-rule alignment,
  section-name and valid-code constraints, existing-function conditions,
  instruction overlap, and delayed phase eligibility before creating a function.
- Function bodies are materialized through the shared flow-based disassembler
  and `AnalysisContext::create_function()`. Optional analyzer bookmarks retain
  the matched pattern index.
- If a matched candidate decodes across a later existing Listing instruction,
  the shared disassembler refuses that impossible overlapping code unit and
  the analyzer retains a one-byte function placeholder with no instruction.
  This matches `FunctionStartAction.applyActionToSet()`, which independently
  schedules disassembly for undefined data and function creation for the
  accepted pattern address. The shared [`body_ranges` fixture](../shared/tests/data/test_body_ranges.asm)
  and the focused analyzer regression cover the REX-prefix overlap seen in the
  GTA5 differential.
- PE patterns follow the architecture/compiler metadata selected by the PE
  loader. The current PE loader uses the Windows compiler specification, so
  AMD64 selects `x86-64win_patterns.xml` with no pre-pattern corpus; i386 selects
  the `x86win` ordinary and pre-pattern files.
- The main search and each delayed phase report scoped progress, elapsed stage
  time, candidate counts, and resulting functions through the existing analyzer
  telemetry and work-progress hooks.

## Differences and Limitations

- The native loader currently exposes PE machine type to this analyzer but not
  a user-selectable compiler specification. Therefore the corpus selection
  matches the PE loader's current Windows ABI default; GCC or Delphi PE compiler
  specs are not independently selectable yet.
- The parser remains a narrow repository-corpus reader, not Ghidra's strict XML
  pull-parser implementation. Malformed/incomplete byte tokens are skipped
  locally rather than aborting pattern-file initialization, and generic XML
  entity/quoting behavior is not claimed equivalent.
- Ghidra invokes every post-rule and every ordered match action on each pattern
  match. The native delayed-candidate map is still address-keyed with one
  `FunctionStartProperties` value, so multiple matching actions, `codeboundary`,
  and `setcontext` are not represented faithfully. The exact shared action-list,
  context-register overlay, pseudo-validation, protected-code, and deferred
  disassembly APIs were requested from the coordinator; no shared files were
  changed here.
- Ghidra uses `BulkPatternSearcher`, `ProgramDecisionTree`, and
  `PseudoDisassembler`. The port validates code through the available mutating
  Sleigh disassembly path instead of Ghidra's non-mutating pseudo-disassembler.
  Delay slots and architecture-specific instruction-alignment metadata are not
  fully modeled.
- Ghidra schedules explicit disassembly and delayed one-time analyzers through
  its analysis manager. The port represents these stages as ordered native
  analyzer callbacks and retains candidate state in the analysis context.
- Search-time candidate discovery now respects the current memory callback
  address set. The separate In Functions/After Code/After Data callbacks still
  retry the whole retained candidate map; their event-set intersections remain
  pending coordinator-owned scheduling/context API work.
- Existing behavior outside the bundled x86 PE corpora and the compiled SLA
  architectures remains pending. The port is not claimed equivalent for every
  Ghidra language, compiler spec, or dynamic pattern source.

## Regression Evidence

The x64 fixture contains two raw byte sequences matching the Ghidra Windows
function-start corpus and retains ordinary compiler-generated functions as
negative controls. Focused regressions cover paired fixed-bit thresholds,
post-bit masks, raw-start alignment, callback-set clipping, and standalone XML
marks. The pre-existing pipeline assertion still seeds a harmless earlier-phase
candidate to ensure it does not suppress the ordinary corpus scan. The
coordinator should validate with the focused filter
`FunctionStartSearchAnalyzerTest.*:AnalyzerPipelineTest.PatternSearchCreatesPositiveCandidate`;
no build or test was run during this local implementation.
