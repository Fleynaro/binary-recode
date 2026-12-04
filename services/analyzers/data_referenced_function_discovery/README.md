# Data Referenced Function Discovery

This native analyzer creates **undefined** function snapshots for unowned executable code targeted by data
references from mapped non-executable memory (for example, pointer cells in `.rdata`). It runs late in the legacy
analyzer schedule, after the reference, data-reference, and function-start passes have contributed their results.
It does not implement a second decoder or CFG walk: all candidate creation is delegated to the shared
`AnalysisContext::create_function` workflow, which validates/disassembles the entry, follows its control flow, builds
the body, applies existing ownership rules, and emits the normal analyzer events. Newly created records carry the
undefined flag and `undefined_function_data_referenced` provenance.

The behavior is intentionally separate from [Undefined Function Coverage](../undefined_function/README.md): this
analyzer promotes only already-established non-executable-memory data references into executable unowned entries;
the coverage analyzer remains responsible for its reference-supported block-model candidates and residual decoded-code
coverage policy.

## Module navigation

- Parent analyzer index and built-in registration: [`../CMakeLists.txt`](../CMakeLists.txt) and
  [`../analyzer_builtin.cpp`](../analyzer_builtin.cpp).
- This module's build target and focused CTest target: [`CMakeLists.txt`](CMakeLists.txt).
- Analyzer implementation, scheduling priority, bounded project-reference scan, and shared function-creation call:
  [`src/data_referenced_function_discovery.cppm`](src/data_referenced_function_discovery.cppm).
- Unit tests: [`tests/data_referenced_function_discovery_tests.cppm`](tests/data_referenced_function_discovery_tests.cppm).
- Shared `AnalysisContext`, code-flow creation, reference pages, and telemetry dependency:
  [`../shared/README.md`](../shared/README.md), [`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm),
  and [`../shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm).
- Backend analyzer catalog and settings dispatch: [`../../../runtime/rpc/service/analysis.cppm`](../../../runtime/rpc/service/analysis.cppm).
- Ghidra source notes: `OperandReferenceAnalyzer.createFunctions()` explicitly declines to create functions merely from
  pointed-to code; `AddressTableAnalyzer` likewise leaves function creation disabled for address tables. ReCode adds a
  separate opt-in-selectable analyzer because its binary-lifting workflow needs durable owners for code reached by
  non-executable data references. The analyzer uses the shared native creation semantics rather than claiming exact
  behavioral parity with either disabled Ghidra code path.

The analyzer streams persisted references and overlays the references already present in the current analysis context.
It retains at most 512 distinct candidate addresses at a time (a 4 KiB address vector plus a fixed-size hash set whose
storage is implementation-dependent), queries ownership for that batch, and then calls shared function creation.
The batch containers are cleared and reused, so retained candidate memory does not grow with project reference count.
The local overlay is scanned by index over its original length; this avoids copying the whole reference vector and
remains stable when function creation appends newly discovered references. Project reference rows are consumed in the
bounded batches supplied by the existing project query.

The analyzer depends on `ReCode::AnalyzerShared`, which supplies the analysis context, project query and memory model,
event flow, cancellation, and observability. Configure the root CMake project with tests enabled, build
`analyzer_data_referenced_function_discovery_tests`, and run
`ctest --test-dir build -R "^analyzer_data_referenced_function_discovery_tests$" --output-on-failure`.
