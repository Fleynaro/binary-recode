# Active MASM Compile and Link Errors

## Task Statement

Track unresolved MASM compilation and linking blockers while validating the `masm-data-sections-20261202` worktree. Keep only current unresolved issues here; remove each issue after regeneration and compilation confirm it is fixed. The complete task history is in [the main execution report](2026-12-03_02-32-39_masm-worktree-compile-runtime-validation.md).

## Current Status

The first Courier ASM-only build selected 6,012 paths and stopped at a real MASM compilation error before the link step. The updated backend builds and the focused MASM service suite passes. The previously missing function companion and `.rdata` part 15 are generated. Existing function artifacts were mostly emitted under non-strict mode, so a full strict regeneration is needed before the next complete build.

## Open Compiler Errors

### C-1 — Invalid absolute `LEA` operand from unresolved reference

- **File / location:** `recode/functions/_global/FUN_14/FUN_1400/FUN_140001/FUN_1400011B/FUN_1400011B0.asm`, line 35.
- **Compiler diagnostic:** `A2070: invalid instruction operands` for `LEA RCX, [140228010h]`.
- **Related source:** The preceding line is the commented diagnostic `;.ERR <Unresolved MASM reference at 0x1400011ca to 0x140228010>`. The generated C++ shows the address used as an `atexit` callback; this MASM file predates strict republishing.
- **Status:** Open pending strict regeneration and full build retry. A targeted republish was accepted for `FUN_1400011B0`; no linker diagnostics have been reached.

## Open Generation Blockers

### G-1 — Unowned executable target `0x1401a88a0`

- **Observed:** Strict MASM data-section task 28008 failed after five attempts while rendering `asm/rdata_part_15.inc`: `.ERR <Unresolved MASM reference at 0x1401ae2c4 to 0x1401a88a0>`.
- **Scope:** The same target is referenced from 11 generated function companions, including `FUN_1401AE260.asm`; current non-strict companions contain the diagnostic as a comment. Ghidra reports data references from those functions to this address.
- **Target evidence:** Ghidra disassembles `0x1401a88a0` as a valid short thunk: `TEST RCX,RCX; JZ 0x1401a88ac; JMP qword ptr [0x14028f958]`; the branch target contains `RET`. It is not functionized as a project function. Thus the address is executable code, not a stack/global reference.
- **Cause / fix:** The terminal `JMP qword ptr [0x14028f958]` is `FlowKind::indirect_branch` with a memory operand target. The shared body validator rejected any non-direct branch kind with a populated `flow.target`, even though the flow classifier already marked it as a valid terminal. Updated the general MASM capture rule to accept this indirect terminal without creating a direct control reference; added a service regression.
- **Status:** Fixed for strict regenerated section part 15 and `FUN_1401AE260.asm`. Tempo shows four captured instructions for the function target with zero rejected decode; `asm/rdata_part_15.inc` was regenerated successfully. Remaining function callers are still non-strict artifacts and are included in the pending strict refresh. Remove this issue after complete refresh and full compilation confirm it is gone.

### G-3 — Parent data-section task has incomplete part snapshots

- **Observed:** MASM-generation parent task 5 failed with `verified_end=0` for a 369,664-byte section; it had accumulated 410 attempts. Its child section chain contains stale failed records.
- **Cause:** The parent ran against an incomplete/failed section-part snapshot chain. A new inventory is required after restarting the backend with strict errors and refreshing artifacts.
- **Status:** The missing part was repaired: task 28070 completed with `masm_data_section_part_regenerated` and published `asm/rdata_part_15.inc`. The 62-part `.rdata` assembly is `rdata.asm` plus its 61 included parts. Remaining section artifacts will be refreshed after strict function republishing.

## Resolved Since the Last Refresh

The previous unresolved targets `0x1400083c0`, `0x1400fa960`, and `0x1401f2624` no longer occur in the current generated function/data-section artifacts (zero exact matches each). Their old failed task records are stale and are not active blockers.

The missing FUN_1400E0310.asm companion is now present: restarting companion task 18264 against the rebuilt backend completed successfully. It is no longer an open blocker.

## Validation

- Latest inventory before the diagnostic rerun: 5,558 function `.cpp` files and 5,558 function `.asm` companions; task 18264 published the previously missing `FUN_1400E0310.asm`. Root section inventory: 9 `.asm` and 135 `.inc` files. The ASM-only manifest selects `.asm` paths and excludes `.h`/`.cpp`; eight `.def` files are present for import-library generation.
- The first current Courier build ran and failed at a real `ml64` error; earlier successful no-PDB compilation is a separate project and does not validate Courier.
- `cmd /c build_materialized_sources.bat` selected 6,012 paths, confirmed `.h`/`.cpp` were excluded, and invoked Visual Studio 18 `ml64`; it stopped at `FUN_1400011B0.asm:35` with A2070, so no `lib.exe` or `link.exe` diagnostics exist yet.
- The paired worktree `.env` contains `RECODE_MASM_NON_STRICT_ERRORS=1`. Strict data-section address-taken code generation currently forces `non_strict_errors=false`; most existing function companions were generated non-strict and therefore show commented diagnostics. The `.env` remains untouched. Full strict source republishing and another compile/link are pending.
- Built the shared code-target capture changes with `cmd /c build.bat source_materialization --test` (22.4 s, 1/1 CTest target passed) and `cmd /c build.bat rpc` (initial 0.4 s file-lock failure; retry succeeded in about 84 s, 218/218 steps). Reopened the existing project under process override `RECODE_MASM_NON_STRICT_ERRORS=0`; task 18264 regenerated the missing companion successfully, while section task 28070 still failed with the same target after the conditional-flow change. Tempo confirmed 56 missing-start bodies decoded, zero decoded-body rejections, and 54 service capture rejections for the failed section. Added a 16-sample bounded address/reason diagnostic attribute to existing function/section spans; rebuilt the RPC backend (21.7 s, incremental 9-step link) and restarted parent task 5 plus companion 22893. Those latest runs are pending; no Courier `ml64`, `lib.exe`, or `link.exe` build has run.
- Under strict `RECODE_MASM_NON_STRICT_ERRORS=0`, the focused test passed, `FUN_1401AE260.asm` captured the four-instruction thunk, and task 28070 published `asm/rdata_part_15.inc`. The active unresolved `.ERR` scan returned zero, but most function companions are older non-strict output; regenerate them all before treating zero as complete validation.
- Courier executable remains unrun, as required.
