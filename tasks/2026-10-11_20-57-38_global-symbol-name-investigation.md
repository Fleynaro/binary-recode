# Global Symbol Name Discrepancy Investigation

## Task Statement

Investigate why the generated ReCode report for `FUN_140003C30` names the global at address `0x14001a0d0` as `DAT_14001a0d0`, while the Ghidra oracle names it `function_pointers`. Determine whether this discrepancy comes from PDB symbol import or another stage, explain why ReCode does not display the name, and record the evidence and any remaining limitation.

## Execution Timeline

- 2026-10-11 20:57:38 UTC — Confirmed the selected worktree and created this report before inspecting implementation details.
- 20:58–21:00 UTC — Compared both function reports, inspected the adjacent PDB's data symbols and type records with `llvm-pdbutil`, and traced symbol application through the project model into decompiler symbol resolution.
- 21:00 UTC — Compared the corresponding Ghidra PDB data-symbol application path and recorded the diagnosis. No production code was changed.

## Implementation Details

- The generated report uses `DAT_14001a0d0`; the Ghidra report uses `function_pointers[0x1a]`. The instruction listing in both reports reads from `0x14001A0D0`.
- The fixture PDB does contain `function_pointers`. `llvm-pdbutil dump --globals --global-name=function_pointers` shows a data symbol at section 5, offset 0, with CodeView type index `0x1716`. PDB section headers identify section 5 as `.fptable` at RVA `0x1A000`; with the fixture image base `0x140000000`, the symbol begins at `0x14001A000`. Type `0x1716` is `LF_ARRAY`, 256 bytes, with `void*` elements. Thus `0x14001A0D0` is byte offset `0xD0`, or pointer slot `0x1a` in that 32-element array. The PDB also has another same-spelled data record at a different address/type; it does not explain the access at `0x14001A0D0`.
- The report-generation summary records the adjacent fixture PDB as the explicit `pdb-universal.pdbPath`. The Universal analyzer parses PDB data symbol names and CodeView type indices, and applies the symbol name at the symbol's own address. During promotion, the PDB data symbol becomes an address-backed project symbol. However, the project symbol model receives no data extent or type link for this symbol: `PdbSymbolRecord` stores a size but no type index, the CodeView `S_LDATA32` record has no explicit extent, and the application path passes size zero without resolving the record's array type into a data object.
- The decompiler builds named data-symbol descriptions from project symbols and currently resolves them at exact addresses. It only derives an extent from a `DataObject` beginning at that same symbol address. Therefore the imported label at `0x14001A000` cannot resolve the access at `0x14001A0D0`; the data-flow variable at that interior address retains its synthesized `DAT_14001a0d0` name.
- The Ghidra `DataSymbolApplier` path obtains the data symbol's CodeView type record and applies the completed datatype at the symbol address. In this case that supplies the array's type and extent, allowing the decompiler to express the interior slot as `function_pointers[0x1a]`.
- Diagnosis: the name is present in the PDB; this is an incomplete PDB data-symbol/type/extent integration and interior-address symbolization gap, not a missing name in the PDB. No code fix was requested or made. A focused follow-up should preserve a PDB data symbol's type association, materialize its bounded extent, and make array-backed interior accesses use the base name plus element offset. The regression should assert `function_pointers[0x1a]` for this function.

Relevant repository references:

- [`FUN_140003C30` ReCode report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003C30.md)
- [`FUN_140003C30` Ghidra oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C30.md)
- [`native-function-report-generation` summary](../runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md)
- [`pdb_universal.cppm`](../services/analyzers/pdb_universal/src/pdb_universal.cppm): parses CodeView data symbol type indices and applies the name record.
- [`analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm): `PdbSymbolRecord` has no type-index field.
- [`legacy_analysis_adapter.cppm`](../runtime/project/analysis/legacy_analysis_adapter.cppm): promotes PDB data names into address-backed project symbols.
- [`decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm): projects named data symbols and performs exact-address lookup.
- [`decompiler_impl.cppm`](../services/decompiler/src/decompiler_impl.cppm): installs provider data symbols with their supplied size/type.
- Original Ghidra reference: `${GHIDRA_SOURCE_DIR}/Ghidra/Features/PDB/src/main/java/ghidra/app/util/pdb/pdbapplicator/DataSymbolApplier.java` (`apply` and `createData`).

## Problems and Resolutions

- The first `llvm-pdbutil` query used the unsupported option `--name`; the tool help identified `--global-name`, and the corrected query returned the matching PDB records.
- One broad source search included a nonexistent repository directory named `features`; the search was rerun against the actual `services`, `runtime`, and `tests` directories. Neither issue affected the diagnosis.

## Validation

- Read-only report comparison: confirmed the ReCode and oracle pseudocode and the shared memory access address.
- PDB inspection: `llvm-pdbutil dump --globals --global-name=function_pointers services/analyzers/tests/data/test_analyzers_integration.pdb` — found the symbol at section 5 offset 0, type `0x1716`.
- PDB layout inspection: `llvm-pdbutil dump --section-headers --summary services/analyzers/tests/data/test_analyzers_integration.pdb` — section 5 is `.fptable`, RVA `0x1A000`.
- PDB type inspection: `llvm-pdbutil dump --types --type-index=0x1716 services/analyzers/tests/data/test_analyzers_integration.pdb` — `LF_ARRAY`, 256 bytes, `void*` element type.
- Source inspection confirmed the PDB type association is not carried into the project data-symbol projection, and decompiler symbol lookup is exact-address-based.
- No tests or builds were run: this was a read-only diagnosis, and runtime validation was not needed to establish the address/type mismatch from the checked-in PDB and source path.

## Performance and Process Reflection

- Total wall-clock duration: approximately 2 minutes 30 seconds (20:57:38–21:00:08 UTC).
- Time spent investigating: approximately 2 minutes 30 seconds. Report setup/editing was under 1 second; build/test time and waiting time were zero.
- PDB and repository inspection commands completed in approximately 0.2–0.8 seconds per invocation. Two short command retries were needed for option/path correction; together they cost under 1 second.
- No builds, tests, parallel agents, or worktree switches were used. The selected worktree had no pre-existing changes at task start.
- A similar investigation would be faster by first checking the PDB's exact symbol/type/address, then following that record through project promotion and `SymbolProvider::symbol_at`, before broad searches.

## Final Outcome

- Confirmed that `function_pointers` exists in the PDB and maps to the base of a 32-entry pointer array covering the referenced address.
- Explained why ReCode emits `DAT_14001a0d0`: the imported PDB name remains attached to the array base, while its type/extent is not preserved for decompiler global resolution at an interior element address.
- No production changes, test changes, or commits were made. The array-backed data-symbol/type/extent integration remains the concrete follow-up fix.

## Follow-up Update

- 2026-10-11 21:45 UTC — The follow-up fix was completed in [`pdb-global-array-symbolization`](2026-10-11_21-01-34_pdb-global-array-symbolization.md). It preserves the PDB array type and extent, prevents an unrelated global-size mismatch from forcing listing fallback, and changes the generated expression to `function_pointers[0x1a]`.
