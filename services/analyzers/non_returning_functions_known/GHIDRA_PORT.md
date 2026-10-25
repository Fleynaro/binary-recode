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
- **Native event adaptation:** initial memory events scan available PE exports, COFF symbols, and already-materialized functions; external events scan imported symbols. The descriptor does not subscribe to later function-name changes: Ghidra's byte analyzer runs on added memory ranges, so a catalog name assigned later by Function ID does not trigger another pass.
- **Bookmark boundary:** local matches may receive the configured analysis bookmark. Ghidra's external branch marks the external function no-return and returns before local bookmark creation, so native external matches intentionally create no bookmark.
- **IAT call boundary:** Native Reference records an indirect imported operand as an external pseudo-call so the IAT address retains import identity. repair_callers() does not convert that pseudo-call into CALL_RETURN: Ghidra reports only a READ reference to the IAT slot, and FindNoReturnFunctionsAnalyzer.setNoFallThru() changes only references whose type is a call. The ExitProcess IAT fixture checks the unchanged flow type and retained post-call body.
- **Separate analyzer identity:** the runtime descriptor is `Non-Returning Functions - Known`; `KnownNoReturnFunctionsAnalyzer` is compiled in this module and does not own discovered evidence or its threshold.
- **Defaults:** analysis bookmarks are enabled by default, matching Ghidra's `Create Analysis Bookmarks` option.

## Differences and limitations

- **Partial catalog applicability:** Java calls `NonReturningFunctionNames.hasDataFiles(program)` and selects files through format constraints. Native accepts an explicit `no_return_names_file`, searches a repository-relative PE catalog, and falls back to a built-in list when no file exists. It does not evaluate Ghidra's constraint XML or choose ELF/Mach-O/Rust catalogs by language.
- **Partial symbol semantics:** Java iterates primary symbols in the incoming address set, rejects most non-global/non-library namespaces, validates function creation for labels, and redirects pointer labels that reference external symbols. The native PE model has exports, COFF entries, and imported symbols but does not represent the full Ghidra namespace/primary-symbol contract or every pointer-label association. Later name changes are intentionally not revisited; this preserves the early-pass scheduling semantics observed in the matched full-profile fixture.
- **Partial COFF parity:** native COFF addresses are derived from the row value as an RVA when the section number is positive. Ghidra consumes the already-resolved primary symbol address; unusual object/symbol layouts may therefore differ.
- **Not transferred:** Ghidra's `canAnalyze()` data-file gating and `MessageLog` diagnostics are not represented as a separate runtime result. The native fallback deliberately keeps the analyzer usable without an installed Ghidra tree.

These differences remain explicit; the port is not described as fully equivalent. The matched fixture run and any full oracle comparison must record whether a configured PE catalog was supplied.

## Build and tests

- Focused build/test: run the known analyzer wrapper with --test. The KeepsKnownExternalIatCallFlowCompatibleWithGhidra regression uses an imported ExitProcess slot and requires its post-call instruction to remain in the caller body; it also checks that no external bookmark is created. DoesNotRecheckKnownNoReturnNamesAfterFunctionIdRenames protects the early Java byte-analyzer scan boundary.
- Fixture source and reproducible PE build: [`tests/data/test_non_returning_functions_known.cpp`](tests/data/test_non_returning_functions_known.cpp) and [`tests/data/build.bat`](tests/data/build.bat).
- Ghidra expected behavior: [`tests/data/test_non_returning_functions_known.md`](tests/data/test_non_returning_functions_known.md), generated by [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py) through `scripts/run_ghidra_python.bat`.
- Shared support target configuration: [`../shared/CMakeLists.txt`](../shared/CMakeLists.txt); package dependencies remain those of the parent analyzer runtime.

## Follow-up

Use the exact Ghidra PE catalog in matched runs, then add symbol/namespace and external-pointer fixtures before changing catalog eligibility. Keep the known phase independent from heuristic threshold and damage-repair behavior.
