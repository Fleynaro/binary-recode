# Non-Returning Functions - Known

This analyzer applies authoritative no-return names from Ghidra's PE catalog to local functions, imported symbols, and late-renamed functions. Its priority is intentionally early so call-flow analysis sees these facts before disassembly work accumulates. Heuristic evidence and discovered no-return state belong to the sibling [Discovered analyzer](../non_returning_functions_discovered/README.md).

## Navigation

- [`CMakeLists.txt`](CMakeLists.txt) defines the `analyzer_non_returning_functions_known` library and its focused test target.
- [`build.bat`](build.bat) delegates to the root build wrapper for this analyzer only.
- [`src/`](src/README.md) contains the production module `analyzer_non_returning_functions_known`.
- [`tests/`](tests/README.md) contains known-name and option-isolation tests.
- [`tests/data/`](tests/data/README.md) contains the CRT-free PE fixture and its Ghidra report.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the Java source review, transferred behavior, deviations, and remaining parity work.
- The parent [analyzers module](../ANALYZER_ARCHITECTURE.md) documents scheduler order and analyzer interactions. Shared runtime types and indexing support are in [`../shared/`](../shared/README.md).

## Inputs and behavior

The analyzer listens for memory, external-symbol, and function-name changes. It reads `AnalysisOptions::no_return_names_file` when configured, otherwise it searches for the PE name catalog and uses a bounded native fallback catalog if no file is available. Matching names mark functions or imports as non-returning, optionally create bookmarks, set incoming call overrides, and rebuild affected callers. The shared bookmark setting defaults to enabled, matching Ghidra's known-analyzer option.

The implementation depends on `ReCode::AnalyzerShared` and the sibling call-fixup, disassembly, and subroutine-reference modules in tests. The project uses the vcpkg-managed C++23/MSVC toolchain described in the root [`AGENTS.md`](../../../AGENTS.md); this analyzer adds no third-party dependency.

## Focused validation

Run `.\build.bat non_returning_functions_known --test` from the repository root or this directory. The two known-name cases use the generated PE under [`tests/data/`](tests/data/), and the option-isolation regression verifies that the two phases remain independently selectable.
