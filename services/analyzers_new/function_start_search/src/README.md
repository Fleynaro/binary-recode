# Native Source Modules

All listed files contain source-derived method bodies with original-source references. Pattern discovery and memory matching now have concrete dependency implementations; compilation in the activated shared graph and runtime equivalence remain unverified because the scheduler, pseudo-disassembler, and concrete Program integration are still being completed outside this folder.

- [FunctionStartAnalyzer.cppm](FunctionStartAnalyzer.cppm)
- [PossibleDelayedFunctionCreator.cppm](PossibleDelayedFunctionCreator.cppm)
- [FunctionStartPreFuncAnalyzer.cppm](FunctionStartPreFuncAnalyzer.cppm)
- [FunctionStartFuncAnalyzer.cppm](FunctionStartFuncAnalyzer.cppm)
- [FunctionStartPostAnalyzer.cppm](FunctionStartPostAnalyzer.cppm)
- [FunctionStartDataPostAnalyzer.cppm](FunctionStartDataPostAnalyzer.cppm)

Navigate to the [owning module](../README.md), [port evidence and original method ledger](../GHIDRA_PORT.md), [CMake source list](../CMakeLists.txt), [parent analyzer port](../../README.md), and [integration CLI](../../tests/cli/README.md). No separate per-analyzer tests are introduced.

