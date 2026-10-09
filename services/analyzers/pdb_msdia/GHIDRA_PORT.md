# Ghidra Port Evidence

The source traces [`PdbMsdiaAnalyzer.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbMsdiaAnalyzer.java),
[`PdbAnalyzer.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbAnalyzer.java),
and [`PdbAnalyzerCommon.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbAnalyzerCommon.java).
The native provider is [`src/pdb_msdia.cppm`](src/pdb_msdia.cppm), its checked-in
fixture contract is tested by [`tests/pdb_msdia_tests.cppm`](tests/pdb_msdia_tests.cppm),
and [`CMakeLists.txt`](CMakeLists.txt) binds the Windows DIA SDK and COM libraries.

## Status

- **Complete:** Windows COM initialization, `DiaSource` creation, supported RSDS/NB10 identity extraction from the loaded PE, GUID/signature-and-age validation through `IDiaDataSource::loadAndValidateDataFromPdb`, `openSession`, global-scope function/data enumeration, BSTR conversion, and deterministic COM teardown.
- **Complete:** Function and data symbols are applied to the native model with real DIA virtual addresses and lengths.
- **Complete:** Non-Windows builds return a deterministic error explaining the missing Windows DIA provider.
- **Complete:** The analyzer rejects a missing, malformed, unsupported, or mismatched CodeView identity before symbol enumeration; there is no interactive override in the native workflow.
- **Partial:** The current native model has no DIA type graph, line-table, source-file, or PDB identity property APIs. Those records are not fabricated or silently represented as function names.
- **Pending:** Type and source application require new model boundaries before exact Ghidra DIA parity is possible.

## Behavior and Compatibility Decisions

The selected PDB is checked against the exact immutable PE loaded by the
analysis context. RSDS records provide the GUID and age; NB10 records provide
the timestamp signature and age. The DIA API is asked to validate this tuple
while loading the PDB, before an `IDiaSession` or any symbol records are
exposed. Unsupported or absent identities fail closed. This matches the
fail-closed native PDB Universal behavior and is intentionally stricter than
interactive Ghidra flows that can offer a mismatch override.

The implementation uses DIA's validated-load API rather than parsing the DIA
provider's PDB identity independently. The Windows fixture test verifies a
matching PE/PDB pair and a different-PDB rejection when the DIA COM provider is
available; hosts without the registered provider report a test skip. The PDB
Universal provider has portable RSDS, NB10, mismatch, missing-identity, and
pre-mutation coverage, so the compatibility gate remains testable without DIA.
Source-line tables, type graphs, locals, FPO records, PDB options, and the
original analyzer enablement workflow remain partial or pending as described
above.

## References

- Original analyzer sources: [`PdbMsdiaAnalyzer.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbMsdiaAnalyzer.java), [`PdbAnalyzer.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbAnalyzer.java), and [`PdbAnalyzerCommon.java`](../../../../Ghidra/Features/PDB/src/main/java/ghidra/app/plugin/core/analysis/PdbAnalyzerCommon.java).
- DIA SDK declarations are provided by the `dia2.h` selected through [`CMakeLists.txt`](CMakeLists.txt); the validated-load API contract is documented by [Microsoft Learn](https://learn.microsoft.com/en-us/visualstudio/debugger/debug-interface-access/idiadatasource-loadandvalidatedatafrompdb?view=vs-2022).
- [`../pdb_universal/src/pdb_universal.cppm`](../pdb_universal/src/pdb_universal.cppm) performs portable identity parsing and exact matching before raw PDB application.
- [`../../pe_loader/src/pe_loader.cppm`](../../pe_loader/src/pe_loader.cppm) retains the validated image's CodeView debug entries.
- [`tests/pdb_msdia_tests.cppm`](tests/pdb_msdia_tests.cppm), [`CMakeLists.txt`](CMakeLists.txt), [`build.bat`](build.bat), and [`README.md`](README.md) contain focused coverage and build/navigation information.
