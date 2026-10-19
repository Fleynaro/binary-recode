# Shared Return Calls

**Implementation status: original analyzer methods translated; native dependency integration, compilation, and execution validation pending. No equivalence claim.**

Preserve incoming-jump checks, contiguous-body scanning, cold-entry exclusions and CALL_RETURN override commands.

See the [parent port](../README.md), [execution plan](../PLAN.md), [dependency ledger](../DEPENDENCIES.md), [method-by-method port ledger](GHIDRA_PORT.md), [source directory](src/README.md), and [local dependencies](dependencies/README.md). The local [CMake configuration](CMakeLists.txt) lists the analyzer modules and registers its direct Go eligibility dependency. Parent integration waits for the independent model, commands, and scheduler APIs; no successful placeholder target is used.

Dependencies include the independent Program/listing/function/reference/address model and original command/scheduler behavior; their closure remains open. The implementation must use the [shared translated types](../shared/README.md), retain original class/method names and source-path comments, and avoid old analyzer algorithms. The local [GoRttiMapper predicate](dependencies/GoRttiMapper.cppm) checks the source compiler-spec description marker, so the Windows PE runtime profile is not mistaken for Go and remains enabled by default. Per-analyzer unit tests are intentionally deferred; [integration CLI validation](../tests/cli/README.md) is required after the class and its dependencies execute.

Native classes: [SharedReturnAnalyzer](src/SharedReturnAnalyzer.cppm), [SharedReturnAnalysisCmd](src/SharedReturnAnalysisCmd.cppm). Its registration imports are explicit and its source callback continues to invoke the command with the original command-local monitor boundary.
