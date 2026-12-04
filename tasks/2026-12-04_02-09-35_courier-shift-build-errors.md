# CourierShift MASM Compile and Link Error Ledger

This file tracks compiler and linker errors from the single existing CourierShift materialized-source project. Resolved errors are removed from the active list after the generated artifacts are refreshed and the full manifest-driven build passes.

## Active Errors

None. The full manifest-driven build and link now pass.

## Resolved Errors

- `A2008` (`UNKNOWN` mnemonic): generated instruction text could be truncated by the listing. Source capture now re-decodes complete instructions from mapped executable bytes; the renderer rejects any remaining placeholder. A targeted scan found no bare `UNKNOWN` in function companions.
- `A2070` (high-byte register interpreted as a literal): the generic H-suffix literal normalization now preserves `AH`, `BH`, `CH`, and `DH`. `FUN_14021DFB0.asm` then compiled.
- `LNK2001` (unresolved switch-dispatch globals): MASM materialization now emits address-backed globals whose PE storage is in executable regions in their owning companion. The 21 source owners were refreshed; all 23 missing linker names were present afterward.
- `LNK1223` (invalid copied `.pdata` contributions) and `LNK4078` (copied `.reloc` attributes conflict): data-section materialization now maps linker-managed PE payload section names to ordinary custom COFF aliases, preserving data bytes without triggering link.exe's generated-metadata handling. The `.pdata` and `.reloc` artifacts were regenerated after bumping both render and inventory fingerprints. A clean full build passed.
- Targeted refresh rejected an oversized region query: the memory-region query now uses the provider-supported page size of 512, and the affected sources regenerated successfully.
- `A2070` in `FUN_140109010.asm` at lines 136, 145, 390, 396, 435, 441, 480, and 486: recovered switch-gap instructions had raw 64-bit addresses because the bounded decoder did not create references for numeric bracketed memory operands. Common decoded-operand reference capture now resolves direct static operands against mapped VA/RVA regions. The function companion was regenerated through `rpc-agent.bat`, direct `ml64` assembly passed, and the full manifest target rebuilt and linked successfully.

## Latest Validation

- Command: `cmake --build C:\RE\projects\courier-shift\recode\build\.cmake-readonly-sources --config Release --target ReCodeMaterializedSources --parallel 4 -- /verbosity:quiet`
- Log: `C:\RE\temp\courier_shift_masm_static_operand_full_build.log`
- Result: exit code 0. The full target selected all 6,310 unique source artifacts in MASM-only mode. All 6,310 hashed MASM object files are present, including the refreshed `FUN_140109010` object; no `.h` or `.cpp` files were compiled.
- Output: `C:\RE\projects\courier-shift\recode\build\bin\ReCodeMaterializedSources.exe`, 3,128,320 bytes (2026-12-04 18:12:36 local). `dumpbin /headers` confirms an x64 PE with entry point RVA `0x1E6FB0`.
- No active `.ERR` or `ASSERT_ERROR` resolution placeholders were found. Nine active `.ERRNZ` offset assertions remain in section-level MASM sources; they are intentional layout checks and passed this build. Commented unresolved-reference notes remain in some companions for runtime-stage investigation.

## Earlier Failures and Timing

- The first full build stopped at `A2008` on a bare `UNKNOWN` mnemonic.
- The second full build took 508.59 seconds and failed on four `A2070` high-byte-register operands.
- Link attempts before executable-region global emission reported 24 missing switch globals; after one owner refresh, 23 remained. Refreshing all 21 source owners supplied all unresolved names.
- The first full build after retaining original PE section aliases failed during link with `LNK1223` and `LNK4078` in about 89 seconds.
- An earlier clean full build stopped at eight `A2070` instances in `FUN_140109010.asm`; log: `C:\RE\temp\courier_shift_masm_owner_fix_full_clean.log`. The shared reference fix was applied, the companion was regenerated and assembled directly, and the latest full manifest target then compiled and linked successfully.
- A linker-managed-section alias test initially failed because its fixture used `.gehcont$y`, longer than the PE section-name limit. The corrected test passed all 621 tests (24.1 seconds wall time; CTest 0.27 seconds).
- `build.bat source_materialization --test` passed after the section-alias changes. RPC backend builds also passed after the relocation and inventory-fingerprint changes.
