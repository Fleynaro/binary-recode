# Propagation Source Modules

- [VarnodeValue.cppm](VarnodeValue.cppm): fixed-width constant/unknown fact representation backed by `BigInteger`.
- [VarnodeContext.cppm](VarnodeContext.cppm): current-path register, unique and memory values; width handling and flow snapshots.
- [ContextEvaluator.cppm](ContextEvaluator.cppm) and [ContextEvaluatorAdapter.cppm](ContextEvaluatorAdapter.cppm): source callback contract and default adapter behavior.
- [ConstantPropagationContextEvaluator.cppm](ConstantPropagationContextEvaluator.cppm): speculative-reference decisions and reference mutation policy.
- [SymbolicPropogator.cppm](SymbolicPropogator.cppm): instruction p-code interpreter and flow worklist.

The parent [dependency directory](../README.md) documents the source mapping and current unsupported mechanisms. Modules are listed in dependency order by [CMakeLists.txt](../CMakeLists.txt).
