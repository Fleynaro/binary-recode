# Ghidra Port Evidence

## Sources and Tests

- Original analyzer: [`Ghidra/Features/MicrosoftCodeAnalyzer/src/main/java/ghidra/app/plugin/prototype/MicrosoftCodeAnalyzerPlugin/PropagateExternalParametersAnalyzer.java`](../../../../Ghidra/Features/MicrosoftCodeAnalyzer/src/main/java/ghidra/app/plugin/prototype/MicrosoftCodeAnalyzerPlugin/PropagateExternalParametersAnalyzer.java).
- Original eligibility helper: `Ghidra/Features/MicrosoftCodeAnalyzer/src/main/java/ghidra/app/plugin/prototype/MicrosoftCodeAnalyzerPlugin/PEUtil.java`.
- Native implementation: [`src/params.cppm`](src/params.cppm).
- Focused native regressions: [`tests/params_tests.cppm`](tests/params_tests.cppm).
- Ghidra-generated behavior and signature order: [`tests/data/test_windows_pe_x86_propagate_external_parameters.md`](tests/data/test_windows_pe_x86_propagate_external_parameters.md).
- Fixture source: [`tests/data/test_windows_pe_x86_propagate_external_parameters.cpp`](tests/data/test_windows_pe_x86_propagate_external_parameters.cpp).
- Module build registration: [`CMakeLists.txt`](CMakeLists.txt), unchanged by this fix.
- Related native function/reference services: [`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm) and [`../reference/`](../reference/).

## Behavior and Status

- **Complete:** The descriptor uses the original analyzer name and priority 905. Java declares a one-time BYTE analyzer at `DATA_TYPE_PROPOGATION.after()`; the native descriptor maps this into the repository's event-driven analysis lifecycle.
- **Complete for parsed PE projects:** `PEUtil.canAnalyze()` accepts any PE executable format without testing the COFF machine. Native `AnalysisContext` is constructed only from an already parsed PE image, so the native analyzer no longer adds an x86/AMD64 machine gate. Java also accepts raw `BinaryLoader` programs whose bytes have valid DOS/NT signatures; native raw-binary projects are not represented by this context and remain outside this module's eligibility surface.
- **Partial:** Existing external signatures are used as the formal parameter source; absent/empty signatures are not guessed. Native identifies a usable import signature through a `Function` at the IAT with parameters because `ExternalSymbol.function` is not populated for ordinary PE imports in the current shared model. Java additionally rejects external symbols that are not `SymbolType.FUNCTION` (`PropagateExternalParametersAnalyzer.java:261-268`); native cannot express that gate without shared import-kind metadata, and checking the current false-default flag would suppress ordinary imports.
- **Complete:** A direct external `CALL` is processed only when its source instruction is contained in a function. For an external `JMP` whose containing function is marked as a thunk, the analyzer follows indexed references to the thunk entry and processes only caller `CALL` instructions. No unowned/global PUSH fallback remains.
- **Complete:** Backtracking visits the caller's instruction starts in descending address order, making formal parameter zero correspond to the closest eligible PUSH. The preflight expands the required PUSH total by known parameter counts of intervening CALLs, and the assignment pass skips those nested-call PUSHes. This mirrors the original helper's behavior, including its preflight `numSkips` variable never being incremented.
- **Complete for native instruction records:** The Java helper processes a code unit and then stops when that unit's primary label is non-null. Native uses sorted primary-symbol addresses and stops after processing a labeled instruction. The native `Function` model stores instruction starts rather than every Ghidra CodeUnit, so labeled data code units inside a function are not represented by this traversal and remain a parity limitation.
- **Pending (WPEP-004):** Java writes EOL comments on PUSH instructions. For address/data operands, it adds a user-defined target label, conditionally adds/appends a plate comment, clears only undefined data at the starting address, and attempts `CreateDataCmd` only for wholly undefined extents. The Java analyzer does not create bookmarks. Native currently exposes neither EOL/plate comment storage nor the complete typed-data mutation contract. The port returns only transient `ParameterPushAssignment` values for regression testing and telemetry; it does not create substitute `SymbolRecord` comment symbols or bookmarks and does not claim to perform the omitted data mutations.

## Java Control-Flow Evidence

- `canAnalyze()` delegates to `PEUtil.canAnalyze()` (`PropagateExternalParametersAnalyzer.java:235-238`); that helper accepts PE executable format and raw PE signatures without a COFF-machine restriction (`PEUtil.java:31-55`).
- `processExternalFunction()` filters for function symbols, reads the external function parameters, processes a source `JMP` through `processThunkReference()` only when its containing function is a thunk, and otherwise processes source `CALL`s (`PropagateExternalParametersAnalyzer.java:53-77`).
- `processThunkReference()` queries references to the thunk entry, retains only caller `CALL` instructions, and invokes call-site processing (`:80-101`). Native maps both incoming queries to `reference_indices_to()` rather than scanning the full project reference vector.
- `hasEnoughPushes()` walks backward (`getCodeUnits(..., false)`), counts PUSHes, and increases the required count by each preceding CALL's referenced function parameter count (`:117-130, 132-181`). Its local `numSkips` is never incremented in this preflight, so native deliberately counts all pushes there while expanding the required count.
- `propogateParams()` walks backward a second time; it adds each preceding CALL's parameter count to `numSkips`, skips that many nested-call PUSHes, maps remaining PUSHes to formal parameters in order, processes the current code unit before stopping when `getLabel()` is non-null (`:183-226`). Ghidra `CodeUnitDB.getLabel()` returns the primary symbol name (`CodeUnitDB.java:241-255`). Native's compact sorted address vector is one temporary address per primary symbol and is released after analysis.
- Java's emitted EOL comment is `type + " " + parameterName + " for " + externalFunctionName` (`:202-219`). Its optional second stage only considers qualifying address/data operand references, does not create a duplicate label for string data, adds USER_DEFINED labels and plate comments, clears undefined code units, and checks `CreateDataCmd.applyTo()` status (`:280-318, 326-410`). The current shared model cannot represent these exact operations, so none is emulated with a different object type.

## Pending Shared API Request

WPEP-004 should remain pending until the shared model supports both:

- Address- and comment-kind-keyed EOL/plate comment reads and writes, including replacement of the PUSH EOL text and Java's plate-comment append rule (append only when the existing text does not already contain the external function name).
- An atomic bounded data-definition operation that clears only undefined code units at the starting address, creates a named typed `DataObject` only when the full requested extent is undefined, preserves unaffected prefix/suffix portions of larger undefined placeholders, never overwrites code or defined data/strings, and returns a failure/result status for analyzer diagnostics.
- Independent PE import function-vs-data classification, populated from the loader and available to analyzers as `ExternalSymbol` kind metadata. Do not reuse the existing no-return-only `ExternalSymbol.function` state unless import initialization also sets it correctly for ordinary function imports.

No shared model, registry, CLI, CMake, or dependency file was changed by this local port update.

## Regression Coverage and Validation

- [`tests/params_tests.cppm`](tests/params_tests.cppm) now checks the fixture's formal signature order against the four Ghidra PUSH addresses, traces an imported JMP thunk back to its CALL caller, and covers nested-call skips and stop-after-labeled-instruction behavior.
- The previous four-bookmark assertion was removed after coordinator notification: the original Java analyzer does not create bookmarks; it creates EOL comments. Missing-signature coverage remains and the focused tests assert no fake parameter symbols/bookmarks are generated.
- No alternate-machine fixture is registered in this module; WPEP-005 is source-backed by removing the unsupported gate but was not covered with an ARM/other-PE runtime fixture.
- No C++ build, test, formatter, or tidy command was run for this change, as requested. The regression assertions are source-reviewed only.
