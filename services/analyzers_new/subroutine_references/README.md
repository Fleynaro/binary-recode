# Subroutine References

**Implementation status: analyzer method bodies translated; native compilation and behavioral equivalence remain pending on the shared Program, disassembly, command and scheduler dependencies.**

Recover function definitions from call references and preserve the separate early-thunk registration sharing the same name.

See the [parent port](../README.md), [execution plan](../PLAN.md), [dependency ledger](../DEPENDENCIES.md), [method-by-method port ledger](GHIDRA_PORT.md), and [source directory](src/README.md). The [local CMake configuration](CMakeLists.txt) lists the real translated modules. The parent must enable this directory when its shared engine dependency graph compiles. No successful placeholder implementation is provided.

Dependencies include the independent Program/listing/function/reference/address model and original command/scheduler behavior; their closure remains open. The implementation must use the [shared translated types](../shared/README.md), retain original class/method names and source-path comments, and avoid old analyzer algorithms. Per-analyzer unit tests are intentionally deferred; [integration CLI validation](../tests/cli/README.md) is required after the class and its dependencies execute.

