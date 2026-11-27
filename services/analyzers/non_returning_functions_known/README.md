# Non-Returning Functions - Known

This analyzer applies authoritative no-return names from Ghidra's PE catalog to primary local functions and imported symbols during its early `memory_added` pass. Its priority is intentionally early so call-flow analysis sees these facts before disassembly work accumulates. Like Ghidra's byte analyzer, it is driven by address ranges; a later symbol rename alone does not rerun the catalog check. Heuristic evidence and discovered no-return state belong to the sibling [Discovered analyzer](../non_returning_functions_discovered/README.md).

An imported no-return symbol may still be called indirectly through its IAT slot. Ghidra records that operand as a READ reference and leaves the instruction as a computed call; because the IAT operand is not a call reference, the caller's fall-through remains in its body. Native analysis keeps the external symbol's no-return metadata without treating that READ operand as a terminal call edge.

## Navigation

- [`CMakeLists.txt`](CMakeLists.txt) defines the `analyzer_non_returning_functions_known` library and its focused test target.
- [`build.bat`](build.bat) delegates to the root build wrapper for this analyzer only.
- [`src/`](src/README.md) contains the production module `analyzer_non_returning_functions_known`.
- [`tests/`](tests/README.md) contains known-name and option-isolation tests.
- [`tests/data/`](tests/data/README.md) contains the CRT-free PE fixture and its Ghidra report.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the Java source review, transferred behavior, deviations, and remaining parity work.
- The parent [analyzers module](../ANALYZER_ARCHITECTURE.md) documents scheduler order and analyzer interactions. Shared runtime types and indexing support are in [`../shared/`](../shared/README.md).

## Inputs and behavior

The analyzer listens for `memory_added`. It reads `AnalysisOptions::no_return_names_file` when configured, otherwise it searches for the PE name catalog and uses a bounded native fallback catalog if no file is available. During the initial memory pass it scans already-loaded imports as an adaptation of Ghidra's address set, which includes external space. A matching import is converted from an external label to a function using its Ghidra-compatible external-space ID, then marked no-return; local functions receive optional analysis bookmarks while external functions do not. A later Function ID rename does not trigger this byte analyzer, matching Ghidra's address-set callback contract. The no-return flag remains metadata on the imported function. An IAT operand on an indirect call remains an external `READ` reference, not a flow reference to that function, so it does not suppress body fall-through or trigger caller-body rebuilding. The shared bookmark setting defaults to enabled, matching the known-analyzer option.

The implementation depends on `ReCode::AnalyzerShared` and the sibling call-fixup, disassembly, and subroutine-reference modules in tests. The project uses the vcpkg-managed C++23/MSVC toolchain described in the root [`AGENTS.md`](../../../AGENTS.md); this analyzer adds no third-party dependency.

## Focused validation

Run `.\build.bat non_returning_functions_known --test` from the repository root or this directory. The generated PE under [`tests/data/`](tests/data/) covers exact and normalized local names plus an imported API; focused tests verify that imports are scanned from `memory_added`, external function IDs and symbol/function events match Ghidra, the IAT `READ` reference remains unchanged and computed-call fall-through stays in the body, imports do not receive bookmarks, and a late Function ID rename does not requeue the address-set-driven byte analyzer.
