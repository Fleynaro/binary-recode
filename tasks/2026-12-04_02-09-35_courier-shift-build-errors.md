# CourierShift MASM Compile and Link Error Ledger

This ledger tracks unresolved compiler/linker diagnostics from the single existing CourierShift materialized-source project. Resolved errors are removed after artifact regeneration and a full manifest-driven build confirms the fix.

## Active Errors

None. The latest full build compiled and linked all 6,310 selected `.asm` artifacts and produced `ReCodeMaterializedSources.exe`.

## Resolved Errors

The following build issues are resolved and therefore are no longer active ledger entries. Their detailed history remains in the main execution report.

- Bare `UNKNOWN` mnemonic (`A2008`) in generated function companions: source capture now re-decodes complete instruction bytes from the original executable image when listing text is `UNKNOWN`; the MASM renderer rejects any remaining placeholder. A scan after targeted regeneration found no remaining bare `UNKNOWN` among the function companions.
- High-byte register tokens (`A2070`) in `FUN_14021DFB0.asm`: MASM hexadecimal-literal normalization now preserves `AH`, `BH`, `CH`, and `DH`, instead of rewriting them as numeric literals. Full rebuild passed after the fix.
- Missing switch dispatch globals (`LNK2001`): MASM materialization now emits address-backed globals whose PE storage is in executable regions as linker-visible data definitions in their owning companion. The corresponding 21 source owners were refreshed; the next full build linked successfully.
- Bounded memory-region query rejection during targeted refresh: the RPC provider query now uses the supported maximum page size of 512 instead of 4,096. Targeted regeneration then completed successfully.

## Latest Validation

- Command: `C:\RE\projects\courier-shift\recode\build\build_materialized_sources.bat`
- Build log: `C:\RE\temp\courier_shift_masm_build_20261204_0458.log`
- Selection: 6,310 read-only source files in selected mode; MASM-only selection confirmed, with no `.h` or `.cpp` compiled.
- Result: passed; output `C:\RE\projects\courier-shift\recode\build\bin\ReCodeMaterializedSources.exe` was produced (3,132,416 bytes).
- Active `.ERR` / `ASSERT_ERROR` directives in the project MASM artifacts: 0 before execution.
- Duration: approximately 11m40s, estimated from the command start and build log timestamp.

## Earlier Validation Runs

- Initial full build: stopped on a bare `UNKNOWN` mnemonic (`A2008`); resolved by executable-byte re-decode and targeted regeneration.
- Full build after the `UNKNOWN` fix: failed after 508.59 seconds with four `A2070` invalid-operand errors from `AH` being normalized as `0Ah`; resolved by the high-byte-register fix.
- Full link before global definitions were emitted: failed with 24 unresolved switchdata symbols. After one owner was regenerated, 23 remained; after refreshing all 21 source owners, all 23 definitions were found and the full link passed.
- Full build after the first executable-global emission: compiled but still reported 23 unresolved globals; resolved by regenerating the remaining owners and including the refreshed artifacts in the next full build.
- RPC backend compile and source-materialization tests passed after the implementation changes. See the execution report for exact focused validation commands and historical retries.
