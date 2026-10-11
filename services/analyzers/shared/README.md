# Shared Analyzer Runtime

This module owns the common analysis model and event-driven scheduler used by every analyzer submodule. The historical [`analyzer`](src/analyzer.cppm) module is a compatibility umbrella that re-exports the split modules below; each runtime class keeps its declaration and implementation together in one `.cppm` file.

## Navigation

- [`CMakeLists.txt`](CMakeLists.txt) contributes all shared modules to `ReCode::AnalyzerShared` and includes [`test_support/`](test_support/) and [`tests/`](tests/).
- [`src/analyzer_types.cppm`](src/analyzer_types.cppm) defines the observable address, listing (including pointer targets and read/write reference access), function (including namespace-aware primary labels, pre-carving `FunctionCandidateProposal` evidence, call-fixup identity/fall-through metadata, and symbol/signature source priority), exact decoded-byte evidence, machine-independent decoder identity, event, option, and result value types; it re-exports [`../../pe_loader`](../../pe_loader) and [`../../sleigh_runtime`](../../sleigh_runtime).
- [`src/analyzer_cancellation_token.cppm`](src/analyzer_cancellation_token.cppm) defines `CancellationToken` with atomic cooperative cancellation state.
- [`src/analyzer_base.cppm`](src/analyzer_base.cppm) defines the abstract `Analyzer` callback contract.
- [`src/analyzer_context.cppm`](src/analyzer_context.cppm) defines `AnalysisContext`, including PE/Sleigh ownership, disassembly, references, the legacy selected function map, and a separate proposal list captured before duplicate-entry rejection and overlap carving with the exact decoded bytes for each instruction start, plus CFGs, strings, symbols, datatype archives, address tables, embedded media, PDB records, signatures, and observable state mutation. Provider function seeding folds AMD64 chained unwind fragments into their exact root entry and widens the root traversal bound through its linked fragments.
- [`src/analyzer_registry.cppm`](src/analyzer_registry.cppm) defines `AnalyzerRegistry` and duplicate-name validation.
- [`src/analyzer_manager.cppm`](src/analyzer_manager.cppm) defines `AutoAnalysisManager` and its deterministic event scheduler. Initial memory seeds include every initialized mapped region so data analyzers receive read-only and non-executable storage as well as code. Built-in feature registration is supplied by [`../analyzer_builtin.cpp`](../analyzer_builtin.cpp) through the aggregate target adapter to avoid a module import cycle.
- The shared analyzer target uses [`../../../runtime/telemetry.cppm`](../../../runtime/telemetry.cppm) for aggregate profile and per-analyzer spans; hot event/address loops are represented by counts rather than per-item spans.
- [`test_support/analyzer_test_support.cppm`](test_support/analyzer_test_support.cppm) contains shared GoogleTest fixture helpers and test analyzers.
- [`tests/function_body_tests.cppm`](tests/function_body_tests.cppm) verifies shared `AnalysisContext` body and CFG behavior, candidate survival and producer provenance before overlap carving, duplicate-entry and overlap handling, thunk and flow repair, AMD64 chained runtime-function seeding, source priority, strings, signatures, and shared returns; its dedicated PE/oracle is under [`tests/data/`](tests/data/).
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the original Java behavior, transferred contracts, deviations, risks, and validation for the shared listing/function model.

Feature-specific implementations are sibling directories under [`../`](../), and their tests and fixture data remain isolated from this shared runtime.
