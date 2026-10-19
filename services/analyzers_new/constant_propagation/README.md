# Constant Propagation

**Implementation status: top-level analyzer bodies and a real direct p-code propagation/evaluator slice are implemented; target compilation and PE-backed analyzer execution remain pending root validation. Partial port only; no equivalence claim.**

Preserve symbolic p-code flow, architecture-specific evaluation, function-body restrictions and reference production.

See the [parent port](../README.md), [execution plan](../PLAN.md), [dependency ledger](../DEPENDENCIES.md), [method-by-method port ledger](GHIDRA_PORT.md), and [source directory](src/README.md). The [local CMake configuration](CMakeLists.txt) lists the real analyzer sources and their [executable dependency closure](dependencies/README.md). No successful placeholder analyzer is provided.

The direct symbolic engine uses the independent Program/listing/function/reference/address model; a concrete PE-backed runtime and root target activation remain separately owned integration dependencies. The implementation uses [shared translated types](../shared/README.md), retains original class/method names and source-path comments, and avoids old analyzer algorithms. Per-analyzer unit tests are intentionally deferred; [integration CLI validation](../tests/cli/README.md) is required after root compiles and runs the integrated class.

Native source: [ConstantPropagationAnalyzer](src/ConstantPropagationAnalyzer.cppm), [X86Analyzer](src/X86Analyzer.cppm).

The [direct call-path and reuse audit](DIRECT_PATH_AUDIT.md) records the narrowed implementation boundary and confirmed differences from the older analyzers. Broad dependency expansion is held for root review.
