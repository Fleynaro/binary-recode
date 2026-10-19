# Constant Propagation Dependencies

This directory contains the executable p-code propagation closure required by [ConstantPropagationAnalyzer](../src/ConstantPropagationAnalyzer.cppm) and [X86Analyzer](../src/X86Analyzer.cppm). It is registered by [CMakeLists.txt](CMakeLists.txt) into the `analyzers_new_shared` C++ module target.

The `src` modules provide sized constant values, register/temporary/memory state, the callback contract and adapter, the default constant-reference evaluator, and the symbolic flow engine. The engine consumes [shared model contracts](../../shared/model/README.md), [raw PcodeOp](../../shared/README.md), `TaskMonitor`, and program-owned Listing/Function/Memory/reference data. It deliberately does not import the legacy `services/analyzers` algorithms.

See the [method-by-method port evidence](GHIDRA_PORT.md) and [module directory index](src/README.md). The implementation is a real but partial source transfer: the documented unsupported mechanisms are not represented as successful no-ops.
