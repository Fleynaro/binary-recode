# Data Reference

**Implementation status: all explicit original analyzer methods have native source bodies; dependency closure, compilation and runtime equivalence remain pending.**

Reuse the exact operand-reference algorithm with DATA_ANALYZER routing and the original createFunctions override.

See the [parent port](../README.md), [execution plan](../PLAN.md), [dependency ledger](../DEPENDENCIES.md), [method-by-method port ledger](GHIDRA_PORT.md), and [source directory](src/README.md). The [local CMake configuration](CMakeLists.txt) lists the actual translated class. Parent integration must wait for shared model, command, pseudo-disassembly and scheduler dependencies to compile.

The companion reuses `OperandReferenceAnalyzer` and inherits its explicit string datatype, `Undefined`, and segmented-space imports; it retains the original DATA_ANALYZER registration and no-function-creation override. Shared model and command/scheduler/runtime closure remain coordinated with root; per-analyzer unit tests are intentionally deferred, with [integration CLI validation](../tests/cli/README.md) required after execution becomes available.

