# Reference

**Implementation status: all explicit original analyzer methods have native source bodies; dependency closure, compilation and runtime equivalence remain pending.**

Process existing instruction operand references and retain original pointer/string/code/table and thunk decisions.

See the [parent port](../README.md), [execution plan](../PLAN.md), [dependency ledger](../DEPENDENCIES.md), [method-by-method port ledger](GHIDRA_PORT.md), and [source directory](src/README.md). The [local CMake configuration](CMakeLists.txt) lists the actual translated class. Parent integration must wait for shared model, command, pseudo-disassembly and scheduler dependencies to compile.

The analyzer explicitly imports `StringDataTypes` for the original string-datatype type check and standalone `PcodeOp` for instruction p-code inspection. Its primary model import provides the exported `Undefined` and `SegmentedAddressSpace` types used by the undefined-data and segmented-space gates. Command/scheduler/runtime closure remains coordinated with root; per-analyzer unit tests remain deferred, and [integration CLI validation](../tests/cli/README.md) is required after execution becomes available.

