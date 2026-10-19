# Call-Fixup Installer

**Implementation status: original analyzer methods translated; native dependency integration, compilation, and execution validation pending. No equivalence claim.**

Install compiler fixups and repair no-return/fixup callers, bodies and event feedback for both function trigger categories.

See the [parent port](../README.md), [execution plan](../PLAN.md), [dependency ledger](../DEPENDENCIES.md), [method-by-method port ledger](GHIDRA_PORT.md), and [source directory](src/README.md). The local [CMake configuration](CMakeLists.txt) lists the actual class modules. Parent integration waits for the independent model, commands, and scheduler APIs; no successful placeholder target is used.

Dependencies include the independent Program/listing/function/reference/address model and original command/scheduler behavior; their closure remains open. The implementation must use the [shared translated types](../shared/README.md), retain original class/method names and source-path comments, and avoid old analyzer algorithms. Per-analyzer unit tests are intentionally deferred; [integration CLI validation](../tests/cli/README.md) is required after the class and its dependencies execute.

Native classes: [CallFixupAnalyzer](src/CallFixupAnalyzer.cppm), [CallFixupChangeAnalyzer](src/CallFixupChangeAnalyzer.cppm). The analyzer imports the structural `ClearFlowAndRepairCmd` and shared `DataUtilities` dependencies directly; its existing model import also requires the complete `InjectPayloadCallfixup` contract, with concrete cspec loading owned by the compiler-injection integration path.
