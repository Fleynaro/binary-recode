# Ghidra Port Evidence: Known No-Return Functions

## Original sources studied

Source paths below are relative to `GHIDRA_SOURCE_DIR`.

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/NoReturnFunctionAnalyzer.java` owns the early known-name analyzer, its priority, `canAnalyze()`, primary-symbol scan, local/external marking, bookmark option, and option registration.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/NonReturningFunctionNames.java` selects no-return name files using program/format constraints.
- `Ghidra/Features/Base/data/noReturnFunctionConstraints.xml` and `Ghidra/Features/Base/data/PEFunctionsThatDoNotReturn` define the PE database and its applicability.

The corresponding native implementation is [`src/non_returning_functions_known.cppm`](src/non_returning_functions_known.cppm), with shared mechanics in [`../shared/src/non_returning_support.cppm`](../shared/src/non_returning_support.cppm). Tests and the Ghidra-generated fixture report are under [`tests/`](tests/README.md) and [`tests/data/`](tests/data/README.md); target registration is in [`CMakeLists.txt`](CMakeLists.txt).

- Ghidra caller repair is implemented by FindNoReturnFunctionsAnalyzer.java through setNoFallThru(), which changes references only when Ghidra classifies their type as a call.

## Transferred behavior

- **Complete within the native symbol model:** the analyzer keeps Ghidra priority 97, exact and trailing-wildcard name matching, leading-underscore normalization, optional bookmarks for local functions, no-return metadata for local and external functions, flow overrides for local call references, and affected-caller body rebuilding.
- **Native event adaptation:** the descriptor is driven only by `memory_added`, matching Ghidra's `BYTE_ANALYZER.added(Program, AddressSetView, ...)` callback. The memory pass scans available PE exports, COFF symbols, already-materialized functions, and imports loaded before analysis. Ghidra's incoming address set includes external space; the native PE model stores imports separately, so it adapts that scan by reading the loaded import list during the memory callback. A later `function_name_changed` event is not equivalent to a new byte-range callback and must not requeue this analyzer. The matched default oracle run confirms that Function ID renaming `_invoke_watson` does not make the known-name analyzer run again.
- **Bookmark boundary:** local matches may receive the configured analysis bookmark. Ghidra's external branch marks the external function no-return and returns before local bookmark creation, so native external matches intentionally create no bookmark.
- **External-function conversion:** when a known imported label matches the catalog, native now creates the equivalent external function at the import's Ghidra external-space ID, emits the label removal/addition and function-added/changed events, and counts that function in invocation artifact totals. External IDs follow PE import-location creation order and reuse duplicate library/name locations. This matches Ghidra's `ExternalManagerDB` behavior for the fixture; unusual imports omitted by Ghidra's loader or non-PE external namespaces still need dedicated coverage.
- **IAT operand boundary:** Native Reference preserves the import operand as an external pseudo-reference to the IAT slot, with `READ` access, and leaves the instruction as a computed call. Ghidra `CallFixupAnalyzer.setNoFallThru()` and `FindNoReturnFunctionsAnalyzer.setNoFallThru()` only apply `CALL_RETURN` to references whose `ReferenceType.isCall()` is true; the IAT `READ` operand is not such an edge. The Ghidra 12.3 `body_ranges` fixture keeps the final `INT3` inside `body_known_noreturn_provider_tail` after the imported `ExitProcess` call. Native therefore stores the external function no-return metadata but does not use an IAT `READ` to trim or rebuild the caller body. Local direct-call references to no-return functions still use the ordinary flow-repair path.
- **Separate analyzer identity:** the runtime descriptor is `Non-Returning Functions - Known`; `KnownNoReturnFunctionsAnalyzer` is compiled in this module and does not own discovered evidence or its threshold.
- **Defaults:** analysis bookmarks are enabled by default, matching Ghidra's `Create Analysis Bookmarks` option.

## Differences and limitations

- **Partial catalog applicability:** Java calls `NonReturningFunctionNames.hasDataFiles(program)` and selects files through format constraints. Native accepts an explicit `no_return_names_file`, searches a repository-relative PE catalog, and falls back to a built-in list when no file exists. It does not evaluate Ghidra's constraint XML or choose ELF/Mach-O/Rust catalogs by language.
- **Partial symbol semantics:** Java iterates primary symbols in the incoming address set, rejects most non-global/non-library namespaces, validates function creation for labels, and redirects pointer labels that reference external symbols. Native now maps PE imports to Ghidra-style external IDs and models known imports as external functions, but it does not represent the full Ghidra namespace/primary-symbol contract or every pointer-label association. A symbol renamed after its address range has already been processed is not revisited unless Ghidra schedules another `memory_added` range.
- **Partial COFF parity:** native COFF addresses are derived from the row value as an RVA when the section number is positive. Ghidra consumes the already-resolved primary symbol address; unusual object/symbol layouts may therefore differ.
- **Not transferred:** Ghidra's `canAnalyze()` data-file gating and `MessageLog` diagnostics are not represented as a separate runtime result. The native fallback deliberately keeps the analyzer usable without an installed Ghidra tree.

These differences remain explicit; the port is not described as fully equivalent. The matched fixture run and any full oracle comparison must record whether a configured PE catalog was supplied.

## Build and tests

- Focused build/test: run the known analyzer wrapper with `--test`. `KnownNoReturnImportsAreScannedFromMemoryAdded` requires the imported `ExitProcess` symbol to be ignored on an external-only event and converted to external function ID `1` on a memory event, with Ghidra symbol/function mutation ordering. `KeepsKnownExternalIatCallFallthroughInTheBody` and `CallFixupLeavesKnownExternalIatCallFallthroughInTheBody` verify that the IAT `READ` relation and `FlowOverride::none` remain intact without suppressing computed-call fall-through. `RechecksKnownNoReturnNamesAfterFunctionIdRenames` verifies that one address-scoped callback applies a late catalog match.
- Fixture source and reproducible PE build: [`tests/data/test_non_returning_functions_known.cpp`](tests/data/test_non_returning_functions_known.cpp) and [`tests/data/build.bat`](tests/data/build.bat).
- Ghidra expected behavior: [`tests/data/test_non_returning_functions_known.md`](tests/data/test_non_returning_functions_known.md), generated by [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py) through `scripts/run_ghidra_python.bat`.
- Shared support target configuration: [`../shared/CMakeLists.txt`](../shared/CMakeLists.txt); package dependencies remain those of the parent analyzer runtime.

## Follow-up

Use the exact Ghidra PE catalog in matched runs, then add symbol/namespace and external-pointer fixtures before changing catalog eligibility. Keep the known phase independent from heuristic threshold and damage-repair behavior.
