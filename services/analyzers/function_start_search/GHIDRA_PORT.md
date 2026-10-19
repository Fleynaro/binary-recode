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
- Candidate validation checks executable memory, alignment, section-name and
  valid-code constraints, existing-function conditions, instruction overlap,
  and delayed phase eligibility before creating a function.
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
- Ghidra uses `BulkPatternSearcher`, `ProgramDecisionTree`, and
  `PseudoDisassembler`. The port parses the repository-local XML corpus and
  validates code through the available Sleigh decoder. Delay slots and
  architecture-specific register context prerequisites are not fully modeled.
- Ghidra schedules explicit disassembly and delayed one-time analyzers through
  its analysis manager. The port represents these stages as ordered native
  analyzer callbacks and retains candidate state in the analysis context.
- Existing behavior outside the bundled x86 PE corpora and the compiled SLA
  architectures remains pending. The port is not claimed equivalent for every
  Ghidra language, compiler spec, or dynamic pattern source.

## Regression Evidence

The x64 fixture contains two raw byte sequences matching the Ghidra Windows
function-start corpus and retains ordinary compiler-generated functions as
negative controls. The focused regression also seeds a harmless candidate from
an earlier phase before the main search, so it fails if nonempty pre-search
state suppresses the ordinary corpus scan. Run the focused check with
`services/analyzers/function_start_search/build.bat --test`.
