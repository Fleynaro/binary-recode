# Stack Analyzer

This C++23 analyzer infers stack-frame metadata, stack variables, and typed stack references from decoded function instructions. Its responsibility is limited to stack artifacts in the shared analysis context; it does not own disassembly, function discovery, or persistent result storage.

## In-place navigation

- Parent analyzer collection: [`../README.md`](../README.md)
- Port behavior and known gaps: [`GHIDRA_PORT.md`](GHIDRA_PORT.md)
- Analyzer implementation: [`src/stack.cppm`](src/stack.cppm)
- Focused native tests: [`tests/stack_tests.cppm`](tests/stack_tests.cppm)
- Behavioral fixture and Ghidra instructions: [`tests/data/README.md`](tests/data/README.md)
- C++ fixture source: [`tests/data/test_stack.cpp`](tests/data/test_stack.cpp)
- Saved-register assembly case: [`tests/data/test_stack_asm.asm`](tests/data/test_stack_asm.asm)
- Fixture build script: [`tests/data/build.bat`](tests/data/build.bat)
- Ghidra oracle/report script: [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py)
- Analyzer build wrapper: [`build.bat`](build.bat)
- Build and test target registration: [`CMakeLists.txt`](CMakeLists.txt)

The module has one implementation source under `src/` and one focused test module under `tests/`. The `tests/data/` child directory owns the reproducible PE fixture, its assembler source, and the script that snapshots the corresponding Ghidra artifacts.

## Runtime contract

- Analyzer descriptor name: `Stack`.
- Priority: `903`.
- Consumes newly added or changed functions after their instruction bodies are available.
- Produces stack variables, stack references, and stack-frame updates in the in-memory `AnalysisContext`.
- The `stack` option enables the analyzer. `create_stack_parameters` controls whether positive stack offsets may be added as parameters; it defaults to disabled.
- The analyzer has no independent database writer. Normal event persistence belongs to the application pipeline, while the CLI benchmark uses only its transient context.

The implementation parses stack-relative operands and tracks stack-pointer changes caused by stack allocation/deallocation and x86 `PUSH`/`POP` instructions. Explicit operand qualifiers determine access width; x64 and x86 PE machine types supply the default stack-transfer width.

## Dependencies and validation

`analyzer_stack` links to `ReCode::AnalyzerShared`, which supplies the analysis context, decoded instruction records, PE machine metadata, and shared telemetry API. The test executable also links the disassembly and subroutine-reference analyzers plus `ReCode::AnalyzerTestSupport` and GoogleTest. CMake defines the C++ module dependency graph in [`CMakeLists.txt`](CMakeLists.txt).

Build and run only this module's tests with:

```powershell
.\services\analyzers\stack\build.bat --test --gtest_filter=AnalyzerPipelineTest.FindsStackVariablesAndReferences
```

Rebuild the native PE fixture and generate a Ghidra snapshot with:

```powershell
.\services\analyzers\stack\tests\data\build.bat
.\scripts\run_ghidra_python.bat services\analyzers\stack\tests\data\run_ghidra.py
```

The Ghidra script uses the repository wrapper to select the configured PyGhidra environment. The exact Java source comparison is documented in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
