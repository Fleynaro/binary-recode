# CourierShift Runtime Failure and Artifact Fix Report

## Task Statement

Prepare a detailed English Markdown report for another agent explaining every runtime problem found while making the materialized CourierShift executable work. Group the issues by root cause. Base the report on `build/courier_shift_fixes` and `build/courier_shift_fixes/CourierShift_Runtime_Fixes.md`; identify specific `.asm`/`.inc` artifacts, observed symptoms, the underlying cause, exact correction, and available validation evidence. Include all artifact fixes that can be substantiated from the supplied directory and its source project. The purpose is to guide a correct general MASM-materializer fix in a later task; this report itself must not modify the materializer.

## Execution Timeline

- 2026-12-05 01:02 UTC — Started the report and inventoried the mirrored fixes, inline `COURIERSHIFT_FIX` markers, and runtime-fix log.
- 2026-12-05 01:03 UTC — Expanded the inventory to the nested `callback-global-resolution` and `shared-tail-entry` artifact snapshots. The fix folder contains 18 root-level ASM/INC artifacts plus nested project snapshots (506 ASM/INC files in total).
- 2026-12-05 01:04 UTC — Grouped confirmed edits by root cause and drafted this materializer-oriented handoff. No project source or materializer code was changed.

## Implementation Details

This is a forensic handoff, not a code change. Evidence was taken from the fix mirror and the runtime history. The primary evidence source is [CourierShift_Runtime_Fixes.md](../build/courier_shift_fixes/CourierShift_Runtime_Fixes.md). Each listed artifact is mirrored under `build/courier_shift_fixes`; its corresponding game-project source is under `C:/RE/projects/courier-shift/recode`.

### 1. Original-PE jump tables were left at stale RVAs after relinking

**Symptom and cause.** The recovered instructions read image-relative switch offsets from their original virtual addresses. The MASM link places code and data at new RVAs, and some original addresses overlap unrelated output sections. The jump dispatch then formed a target in data, unrelated code, or outside the image, causing execute access violations. Some table references were marked unresolved during materialization, and some target case blocks were absent from the emitted function body.

**General repair pattern visible in the artifacts.** Reconstruct each table in the owning `.asm` as `DD IMAGEREL <case-label>` entries, load it through `IMAGEREL <local-table>`, then add the runtime image base as the original dispatch sequence expects. Make table-targeted labels visible to the table (`::` where needed). If a case block was omitted from the recovered control-flow artifact, restore the original block and its edges from the original PE/Ghidra evidence before the table can target it. This preserves the RVA-table representation while binding entries to the linked addresses.

**Confirmed function artifacts.** The same failure family appears in:

- [`FUN_14002CF60.asm`](../build/courier_shift_fixes/FUN_14002CF60.asm): multiple local tables (`0x14002D21C`, `0x14002D244`, `0x14002D26C`, `0x14002D294`, `0x14002D2BC`, `0x14002D2E4`), a missing nested dispatch and a missing tag-2 case. The first table's old location overlapped relocated `.text`.
- [`FUN_1400587C0.asm`](../build/courier_shift_fixes/FUN_1400587C0.asm): source table at `0x1400589F8` plus adjacent tables at `0x140058A20` through `0x140058A98`.
- [`FUN_140058AC0.asm`](../build/courier_shift_fixes/FUN_140058AC0.asm): JSON value-type switch; ten original targets at source table RVA `0x58D28` were restored against the function's case labels.
- [`FUN_14008F830.asm`](../build/courier_shift_fixes/FUN_14008F830.asm): local table moved inside the `PROC` so MASM's local case labels resolve; table follows the final non-returning `__CxxThrowException` call.
- [`FUN_14008FB30.asm`](../build/courier_shift_fixes/FUN_14008FB30.asm): shared JSON value-type switch at `0x14008FD6C`; ten source RVAs are rebound to three extant case blocks (the default target repeats).
- [`FUN_14008FE40.asm`](../build/courier_shift_fixes/FUN_14008FE40.asm): table originally at `0x90090`; local relocated table and visible default case.
- [`FUN_1400946B0.asm`](../build/courier_shift_fixes/FUN_1400946B0.asm): 0..9 dispatch rebuilt with ten image-relative destinations.
- [`FUN_1400992A0.asm`](../build/courier_shift_fixes/FUN_1400992A0.asm): table at old RVA `0x99524`; table read redirected to its linked label and default target made visible.
- [`FUN_14009BE00.asm`](../build/courier_shift_fixes/FUN_14009BE00.asm): table at `0x14009C25C`; several non-default case labels were made visible to the rebuilt ten-entry table.
- [`FUN_1400F1130.asm`](../build/courier_shift_fixes/FUN_1400F1130.asm): switch targets reconstructed against relocated local labels.

**Validation evidence.** The two JSON value-kind tables in `FUN_140058AC0` and `FUN_14008FB30` were compared with the original PE/Ghidra. The first post-edit build initially caught a MASM visibility error (`A2006`) on a local default label; promoting the label fixed assembly. A fresh Ghidra import of the linked output confirmed the JSON table entries resolved to the expected output case RVAs. Subsequent full MASM-only builds selected 6,310 unique artifacts and linked. Runtime retries advanced past the repaired dispatches. These facts are recorded in the runtime log; the bad `0x7FF805DA0000` dispatch observed after early table fixes was not conclusively mapped to another one of these functions and should not be misreported as a confirmed extra patch.

### 2. A byte lookup table and executable-resident switch data were missing from emitted artifacts

**Symptom and cause.** Some original data was inside `.text` or another executable PE range and was not emitted as ordinary initialized data. Recovered code still indexed the old address, which after relinking could point into unrelated instructions. In the byte parser this silently supplied invalid classification/dispatch values and could lead to a bad indirect branch.

**Repairs.**

- [`FUN_14003D210.asm`](../build/courier_shift_fixes/FUN_14003D210.asm): restored the original `0xF6`-byte dispatch map at source RAM `0x14003DB04`. The `0x00..0xF5` guard is part of the same access contract and is documented beside the restored bytes.
- [`FUN_140060F70.asm`](../build/courier_shift_fixes/FUN_140060F70.asm): restored the 246-byte JSON byte-classification lookup table from source RAM `0x14006190C` and changed the lookup to use the table's relocated local label. At the old address in the output, the referenced location had become code.
- [`FUN_140070270.asm`](../build/courier_shift_fixes/FUN_140070270.asm): reconstructs several per-function JSON dispatch tables (value kind, nested value kind, numeric kind, floating number, conversion kind) from original PE RVAs; restores omitted JSON case bodies, including 64-bit numeric and byte-valued cases. The inline markers identify every table/case restoration.

**Materializer direction.** Preserve data that code indexes even when its source address is in an executable section. Emit captured bytes and relocations in a linked section, and update the code reference to that emitted symbol. Keep byte-table extent and bounds tied to evidence; a table copied without matching its original index range is still unsafe.

### 3. Image-relative references to neighboring data used the original output RVA

**Symptom and cause.** A reference to original `.data` remained based on the input image layout, while the linked output section had moved. In `FUN_14015D8C0`, the original `.data` base RVA was `0x284000`, but output `.data` began at `0x282000`, a `0x2000` delta. The function filled the guard-check fallback table at source address `0x1402A0D00`; using the old offset wrote 32 entries beyond the intended output table.

**Repair.** [`FUN_14015D8C0.asm`](../build/courier_shift_fixes/FUN_14015D8C0.asm) rewrites all 32 accesses using `IMAGEREL recode_data_virtual_start + 18B00h`, which addresses output RVA `0x29ED00`. The duplicate artifact SHA-256 recorded in the prior report was `407792B9B7B0FA8126BC69B3E77932D088665A5194B76EE1D9E8EFBDFDE980BE`.

**Validation evidence.** Direct `ml64` assembly and the full MASM-only CMake target passed. A CDB watchpoint verified the writes reached the intended output table and held the `_guard_check_icall` stub address. The game passed the earlier parser failure and continued into world streaming, pedestrian, traffic, and physics initialization.

**Materializer direction.** Base section-relative relocations on the output section symbol/RVA, not original preferred-image addresses. Apply the same rule to every read/write reference to data whose section layout changes; do not fix only the observed global or this one function.

### 4. Calls through the RTTI-derived fallback resolved callback-table references to the wrong slot

**Symptom and cause.** Materialized code used an RTTI-relative fallback address to reach callback-table slots. Under the linked layout this fallback denoted a different address from the exact callback slot. The copied artifacts mark the observed stable addresses as `0x14028F948`, `0x14028F950`, `0x14028F958`, and `0x14028F960` (the accompanying shared-tail snapshot also records a slot at `0x14028F968`). Multiple functions use these addresses.

**Repairs present in the nested snapshot.** `build/courier_shift_fixes/callback-global-resolution/` contains the data owner [`data_rva_140288200_part_8.inc`](../build/courier_shift_fixes/callback-global-resolution/recode/asm/data_rva_140288200_part_8.inc), which exports exact callback slots, and caller companions with inline comments replacing the RTTI-relative fallback by `CALL qword ptr [recode_dat_14028f948/950/958]`. Example callers include `FUN_14007E440.asm`, `FUN_14007EBE0.asm`, `FUN_140154240.asm`, `FUN_1401549D0.asm`, `FUN_1401A6920.asm`, `FUN_1401C6030.asm`, `FUN_1401E3840.asm`, `FUN_1401E3960.asm`, and many `FUN_14007E*` / `FUN_1401E*` companions. There are hundreds of files in this snapshot because it preserves a broad generated project slice; use the inline `COURIERSHIFT_FIX` markers to locate every replaced call and the exact slot used. This is a shared address-resolution failure family, not hundreds of distinct root causes.

**Materializer direction.** Resolve references to the exact data symbol/slot exposed by the owner artifact and use the same linker-visible symbol across objects. Do not compute a nearby global from RTTI displacement when the reference projection/data owner has the target slot. Keep slot identity and addend explicit.

### 5. A compiler-aligned SIMD operation was applied to an unaligned stack local

**Symptom and cause.** `MOVAPS` requires 16-byte alignment, but the stack-local address in the JSON parser was misaligned (the observed `RBP` low nibble was `9`). The instruction raised an access violation even though the operation was only a vector copy.

**Repair.** [`FUN_1400563C0.asm`](../build/courier_shift_fixes/FUN_1400563C0.asm) changes the affected load from `MOVAPS` to `MOVUPS`, which permits unaligned memory while preserving the 128-bit copy. Other aligned instructions should only be changed when their actual memory operand may be unaligned; do not globally rewrite all SIMD operations.

### 6. A tail-entry thunk was absent from the emitted function artifact

**Symptom and cause.** A control-flow edge targeted the original tail entry at RAM `0x1400F97C0`, but its thunk bytes were not included in the recovered owning body. The caller could therefore branch into missing or unrelated output bytes.

**Repair.** [`FUN_140156120.asm`](../build/courier_shift_fixes/FUN_140156120.asm) restores the original tail thunk at RAM `0x1400F97C0`, with an inline marker. The nested [`shared-tail-entry`](../build/courier_shift_fixes/shared-tail-entry) snapshot provides the broader ownership context for this shared-tail case. `FUN_140218EB0.asm` is present there without an inline fix marker; its presence alone is not evidence that it was modified.

**Materializer direction.** Make shared-tail code ownership/entry points explicit so tail bytes are emitted exactly once and every control-flow reference binds to the owning emitted label. Avoid adding duplicate implementations when multiple functions share a tail.

### 7. The existing TLS data was not exposed to the PE linker

**Symptom and cause.** Startup code reads `_tls_index` and accesses TLS slots. The original TLS directory/template bytes existed in the `.inc` artifact, but lacked the special `_tls_used` symbol; the linked executable consequently had no PE TLS data-directory entry. Earlier direct launches failed during startup (`0xC0000005`; another run reported `0xC0000374`). This is consistent with the missing loader setup and was confirmed by the linked PE header and the successful post-fix direct launch.

**Repair.** [`rdata_part_18.inc`](../build/courier_shift_fixes/rdata_part_18.inc) adds `PUBLIC _tls_used` and `_tls_used LABEL BYTE` before the existing 40-byte IMAGE_TLS_DIRECTORY. It exposes the existing structure and leaves its data layout intact.

**Validation evidence.** `llvm-readobj --coff-tls-directory` showed the linked output's raw TLS range, index address, and callback-array address. After rebuilding, the game was started with PowerShell `Start-Process`, with no debugger/AppVerifier; the output process remained responsive for several minutes. The user subsequently confirmed that the game fully works.

**Materializer direction.** When emitting TLS data, also emit the linker-recognized TLS directory symbol and the appropriate PE data-directory metadata. Materializing bytes alone does not make the Windows loader initialize TLS.

### 8. Build identification changed the existing title string

[`rdata_part_2.inc`](../build/courier_shift_fixes/rdata_part_2.inc) changes the existing UTF-16 title suffix from ` Westbridge` to ` ReCodeTest` in the same-sized slot. This is not a runtime correctness repair; it was an identification aid so the rebuilt executable could be distinguished from the original. It preserves the slot size and later data offsets. Do not fold this diagnostic title edit into a general materializer fix unless a renamed title is desired behavior.

## Problems and Resolutions

- Early diagnosis attributed an invalid indirect transfer to a general jump-table problem before the exact target was mapped. The runtime log explicitly marks that observation as unconfirmed. The confirmed table repairs above are backed by source bytes/Ghidra or explicit artifact restoration markers; the unresolved bad target must not be added as a proven root cause.
- A rebuild after the first switch-table rewrite failed with MASM `A2006` because a table referenced a procedure-local default label. The target label was made visible; the full manifest build then passed.
- Some earlier notes in `CourierShift_Runtime_Fixes.md` say a runtime retry is pending or describe later faults as unresolved. Those entries reflect intermediate checkpoints. The user's latest confirmation is that the game now fully works. This report treats that as the final runtime outcome and preserves the earlier evidence only as development history.
- There are several hundred nested snapshot files, especially under `callback-global-resolution`. Their root cause is one family: caller expressions were bound to the wrong RTTI-relative address instead of exact exported callback slots. The inline comments enumerate specific replaced calls. The report does not claim that every file in the snapshot was modified; unmarked files may be context or copied dependencies.

## Validation

- Inventory: enumerated all `.asm`/`.inc` files under `build/courier_shift_fixes`; the folder contains 506 files total, including two nested project snapshots. Root-level mirrors contain the specifically listed runtime repairs; nested snapshots preserve callback-global and shared-tail context.
- Runtime record: [CourierShift_Runtime_Fixes.md](../build/courier_shift_fixes/CourierShift_Runtime_Fixes.md), including CDB/Ghidra observations, table contents, linked addresses, build results, and the post-TLS direct-launch result.
- Build record: the MASM-only target selected 6,310 unique artifacts and passed after the fixes; `.h`/`.cpp` were not compiled. Specific direct `ml64` and full-target outcomes are noted above.
- Final runtime outcome: the user confirmed the game fully works. This report does not claim to have independently repeated a complete playthrough in this documentation-only task.
- No materializer code, game artifact, or mirror was changed while preparing this report.

## Performance and Process Reflection

This report took approximately 4 minutes from 01:02 to 01:06 UTC. Investigation consisted of three inventory/read commands and one failed PowerShell summary command (a variable interpolation syntax error, under one second; it made no changes). The broad `rg` search produced excessive output because it traversed the nested snapshots; the later inventory narrowed to marker counts. No build or runtime test was repeated because this task only catalogs existing evidence and the user has confirmed the game works. A more efficient handoff would maintain a machine-readable index alongside the runtime-fix log, since the current log omits many later mirrored files and intermediate status statements.

## Final Outcome

The report groups the substantiated runtime fixes by seven correctness causes—stale/unresolved relocated switch tables and omitted case blocks, missing indexed byte data, stale section-relative global offsets, wrong RTTI-derived callback slots, an alignment-sensitive SIMD load, an omitted shared tail thunk, and a missing linker-visible TLS directory—and separately identifies the title-string change as diagnostic only. It names representative concrete artifacts and provides links into the fix mirror. The later MASM-materializer implementation is intentionally outside this task; the handoff should guide that follow-up without copying per-function patches literally.

## Cause-Grouped Exhaustive File Analysis

This replaces the previous flat appendix. The exact marker search found 504 source `.asm`/`.inc` files. Files below are grouped by the mechanism indicated by their inline fix comments and contents. Callback counts overlap because one function can reference more than one exact slot. Paths are relative to the CourierShift project root.

### Stale or unresolved image-relative dispatch tables and omitted case blocks

Root cause: the function read original-PE RVAs after the linker changed section layout, or the emitted function omitted code targeted by the switch. Repairs bind local tables to emitted labels with `IMAGEREL`, expose table targets, and restore only substantiated missing case/control-flow blocks. The JSON switch table functions form a subset of the larger stale-RVA pattern.

- `recode/functions/_global/FUN_14/FUN_1400/FUN_14002C/FUN_14002CF6/FUN_14002CF60/FUN_14002CF60.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140058/FUN_1400587C/FUN_1400587C0/FUN_1400587C0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140058/FUN_140058AC/FUN_140058AC0/FUN_140058AC0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140070/FUN_14007027/FUN_140070270/FUN_140070270.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14008F/FUN_14008F83/FUN_14008F830/FUN_14008F830.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14008F/FUN_14008FB3/FUN_14008FB30/FUN_14008FB30.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14008F/FUN_14008FE4/FUN_14008FE40/FUN_14008FE40.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140094/FUN_1400946B/FUN_1400946B0/FUN_1400946B0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140099/FUN_1400992A/FUN_1400992A0/FUN_1400992A0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14009B/FUN_14009BE0/FUN_14009BE00/FUN_14009BE00.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F1/FUN_1400F113/FUN_1400F1130/FUN_1400F1130.asm`

### Missing byte lookup / dispatch data

Root cause: indexed data from executable PE ranges was absent or the old address now referred to code. These files restore bounded tables and make code index the relocated local data. `FUN_14003D210` and `FUN_140060F70` belong here, rather than in the general switch-table group.

- `recode/functions/_global/FUN_14/FUN_1400/FUN_14003D/FUN_14003D21/FUN_14003D210/FUN_14003D210.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140060/FUN_140060F7/FUN_140060F70/FUN_140060F70.asm`

### Global references not rebased to output section layout

Root cause: the reference retained an input-image offset while output `.data` moved. The corrected file maps the complete guard-table access set through the output data-section base.

- `recode/functions/_global/FUN_14/FUN_1401/FUN_14015D/FUN_14015D8C/FUN_14015D8C0/FUN_14015D8C0.asm`

### Callback calls resolved to the wrong RTTI-relative address

Root cause: callback references fell back to an RTTI-relative address that did not denote the intended callback slot after linking. The generated owner exports stable slot symbols; callers use the exact slot symbol. There are 486 marked source files in this family. Subgroups below are by exact target slot; a file may appear in multiple subgroups, so these counts are not additive.


#### Exact callback slot 0X14028F948 (228 marked files)

- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007F/FUN_14007F24/FUN_14007F240/FUN_14007F240.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140081/FUN_140081C2/FUN_140081C20/FUN_140081C20.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140082/FUN_14008211/FUN_140082110/FUN_140082110.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140082/FUN_1400828F/FUN_1400828F0/FUN_1400828F0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140084/FUN_14008483/FUN_140084830/FUN_140084830.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F7/FUN_1400F7B2/FUN_1400F7B20/FUN_1400F7B20.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F8/FUN_1400F81D/FUN_1400F81D0/FUN_1400F81D0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F8/FUN_1400F8E0/FUN_1400F8E00/FUN_1400F8E00.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F9/FUN_1400F970/FUN_1400F9700/FUN_1400F9700.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400FA/FUN_1400FA7D/FUN_1400FA7D0/FUN_1400FA7D0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400FC/FUN_1400FC08/FUN_1400FC080/FUN_1400FC080.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140100/FUN_14010003/FUN_140100030/FUN_140100030.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14010B/FUN_14010B0A/FUN_14010B0A0/FUN_14010B0A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140110/FUN_14011081/FUN_140110810/FUN_140110810.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140115/FUN_14011525/FUN_140115250/FUN_140115250.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140119/FUN_14011900/FUN_140119000/FUN_140119000.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140119/FUN_14011914/FUN_140119140/FUN_140119140.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140119/FUN_1401199F/FUN_1401199F0/FUN_1401199F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140119/FUN_140119A5/FUN_140119A50/FUN_140119A50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140119/FUN_140119E4/FUN_140119E40/FUN_140119E40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011A/FUN_14011AD9/FUN_14011AD90/FUN_14011AD90.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011B/FUN_14011B6C/FUN_14011B6C0/FUN_14011B6C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011B/FUN_14011B93/FUN_14011B930/FUN_14011B930.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011B/FUN_14011BEE/FUN_14011BEE0/FUN_14011BEE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011C/FUN_14011C0E/FUN_14011C0E0/FUN_14011C0E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011C/FUN_14011C13/FUN_14011C130/FUN_14011C130.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011C/FUN_14011C57/FUN_14011C570/FUN_14011C570.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011D/FUN_14011DA7/FUN_14011DA70/FUN_14011DA70.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011E/FUN_14011E0F/FUN_14011E0F0/FUN_14011E0F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011E/FUN_14011E14/FUN_14011E140/FUN_14011E140.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011F/FUN_14011F2D/FUN_14011F2D0/FUN_14011F2D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011F/FUN_14011F4A/FUN_14011F4A0/FUN_14011F4A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011F/FUN_14011F69/FUN_14011F690/FUN_14011F690.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_1401216E/FUN_1401216E0/FUN_1401216E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_14012173/FUN_140121730/FUN_140121730.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140122/FUN_1401221A/FUN_1401221A0/FUN_1401221A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140122/FUN_140122C8/FUN_140122C80/FUN_140122C80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140123/FUN_14012391/FUN_140123910/FUN_140123910.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140123/FUN_140123EB/FUN_140123EB0/FUN_140123EB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140137/FUN_14013751/FUN_140137510/FUN_140137510.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140137/FUN_140137EB/FUN_140137EB0/FUN_140137EB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140138/FUN_140138C6/FUN_140138C60/FUN_140138C60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140138/FUN_140138E4/FUN_140138E40/FUN_140138E40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14013E/FUN_14013E52/FUN_14013E520/FUN_14013E520.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140143/FUN_1401438B/FUN_1401438B0/FUN_1401438B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140143/FUN_14014390/FUN_140143900/FUN_140143900.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140144/FUN_140144BE/FUN_140144BE0/FUN_140144BE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140146/FUN_14014678/FUN_140146780/FUN_140146780.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140146/FUN_1401467D/FUN_1401467D0/FUN_1401467D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140146/FUN_140146B3/FUN_140146B30/FUN_140146B30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140147/FUN_14014788/FUN_140147880/FUN_140147880.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14014B/FUN_14014B14/FUN_14014B140/FUN_14014B140.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14014B/FUN_14014B33/FUN_14014B330/FUN_14014B330.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14014B/FUN_14014BDE/FUN_14014BDE0/FUN_14014BDE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140152/FUN_1401525D/FUN_1401525D0/FUN_1401525D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140152/FUN_1401526A/FUN_1401526A0/FUN_1401526A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140154/FUN_1401540A/FUN_1401540A0/FUN_1401540A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140154/FUN_1401545D/FUN_1401545D0/FUN_1401545D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140155/FUN_140155B5/FUN_140155B50/FUN_140155B50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140155/FUN_140155DD/FUN_140155DD0/FUN_140155DD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_14015655/FUN_140156550/FUN_140156550.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_1401566B/FUN_1401566B0/FUN_1401566B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_14015676/FUN_140156760/FUN_140156760.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_14015681/FUN_140156810/FUN_140156810.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_1401568C/FUN_1401568C0/FUN_1401568C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_14015697/FUN_140156970/FUN_140156970.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_140156E1/FUN_140156E10/FUN_140156E10.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_140156E6/FUN_140156E60/FUN_140156E60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140157/FUN_14015753/FUN_140157530/FUN_140157530.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140157/FUN_140157DC/FUN_140157DC0/FUN_140157DC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140157/FUN_140157E1/FUN_140157E10/FUN_140157E10.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140158/FUN_140158C2/FUN_140158C20/FUN_140158C20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140159/FUN_1401598C/FUN_1401598C0/FUN_1401598C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140159/FUN_140159CF/FUN_140159CF0/FUN_140159CF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14015A/FUN_14015AEC/FUN_14015AEC0/FUN_14015AEC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14015C/FUN_14015CD5/FUN_14015CD50/FUN_14015CD50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140160/FUN_1401605B/FUN_1401605B0/FUN_1401605B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_14016118/FUN_140161180/FUN_140161180.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_140161AA/FUN_140161AA0/FUN_140161AA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_140161DB/FUN_140161DB0/FUN_140161DB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140166/FUN_1401664A/FUN_1401664A0/FUN_1401664A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140166/FUN_1401666A/FUN_1401666A0/FUN_1401666A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140167/FUN_1401670E/FUN_1401670E0/FUN_1401670E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140168/FUN_1401686C/FUN_1401686C0/FUN_1401686C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140168/FUN_1401687E/FUN_1401687E0/FUN_1401687E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140169/FUN_14016906/FUN_140169060/FUN_140169060.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140169/FUN_140169BB/FUN_140169BB0/FUN_140169BB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016A/FUN_14016A7E/FUN_14016A7E0/FUN_14016A7E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016A/FUN_14016A83/FUN_14016A830/FUN_14016A830.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016B/FUN_14016B53/FUN_14016B530/FUN_14016B530.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016C/FUN_14016C9D/FUN_14016C9D0/FUN_14016C9D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016C/FUN_14016CA5/FUN_14016CA50/FUN_14016CA50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016C/FUN_14016CB3/FUN_14016CB30/FUN_14016CB30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016D/FUN_14016D43/FUN_14016D430/FUN_14016D430.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016E/FUN_14016E07/FUN_14016E070/FUN_14016E070.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016F/FUN_14016F2B/FUN_14016F2B0/FUN_14016F2B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016F/FUN_14016F31/FUN_14016F310/FUN_14016F310.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016F/FUN_14016F36/FUN_14016F360/FUN_14016F360.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016F/FUN_14016FDB/FUN_14016FDB0/FUN_14016FDB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140170/FUN_140170C8/FUN_140170C80/FUN_140170C80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140170/FUN_140170CD/FUN_140170CD0/FUN_140170CD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140170/FUN_140170D3/FUN_140170D30/FUN_140170D30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140171/FUN_1401717F/FUN_1401717F0/FUN_1401717F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140173/FUN_1401731F/FUN_1401731F0/FUN_1401731F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140173/FUN_1401735F/FUN_1401735F0/FUN_1401735F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140174/FUN_1401743A/FUN_1401743A0/FUN_1401743A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140179/FUN_140179E0/FUN_140179E00/FUN_140179E00.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14017C/FUN_14017CAA/FUN_14017CAA0/FUN_14017CAA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140181/FUN_1401816E/FUN_1401816E0/FUN_1401816E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140182/FUN_1401820E/FUN_1401820E0/FUN_1401820E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140182/FUN_14018232/FUN_140182320/FUN_140182320.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140183/FUN_140183D0/FUN_140183D00/FUN_140183D00.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140185/FUN_14018513/FUN_140185130/FUN_140185130.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140186/FUN_140186D6/FUN_140186D60/FUN_140186D60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140194/FUN_140194C2/FUN_140194C20/FUN_140194C20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140195/FUN_140195CE/FUN_140195CE0/FUN_140195CE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140195/FUN_140195EC/FUN_140195EC0/FUN_140195EC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140197/FUN_14019722/FUN_140197220/FUN_140197220.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14019A/FUN_14019ABF/FUN_14019ABF0/FUN_14019ABF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14019A/FUN_14019AC4/FUN_14019AC40/FUN_14019AC40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14019B/FUN_14019B90/FUN_14019B900/FUN_14019B900.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14019E/FUN_14019EFD/FUN_14019EFD0/FUN_14019EFD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A3/FUN_1401A311/FUN_1401A3110/FUN_1401A3110.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A3/FUN_1401A344/FUN_1401A3440/FUN_1401A3440.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A4/FUN_1401A413/FUN_1401A4130/FUN_1401A4130.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A4/FUN_1401A46D/FUN_1401A46D0/FUN_1401A46D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A4/FUN_1401A4AE/FUN_1401A4AE0/FUN_1401A4AE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A4/FUN_1401A4B6/FUN_1401A4B60/FUN_1401A4B60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A4/FUN_1401A4C4/FUN_1401A4C40/FUN_1401A4C40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A501/FUN_1401A5010/FUN_1401A5010.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A533/FUN_1401A5330/FUN_1401A5330.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A55E/FUN_1401A55E0/FUN_1401A55E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A575/FUN_1401A5750/FUN_1401A5750.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A5DC/FUN_1401A5DC0/FUN_1401A5DC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A600/FUN_1401A6000/FUN_1401A6000.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A604/FUN_1401A6040/FUN_1401A6040.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A616/FUN_1401A6160/FUN_1401A6160.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A62C/FUN_1401A62C0/FUN_1401A62C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A6B4/FUN_1401A6B40/FUN_1401A6B40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A7/FUN_1401A709/FUN_1401A7090/FUN_1401A7090.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A7/FUN_1401A716/FUN_1401A7160/FUN_1401A7160.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A7/FUN_1401A72F/FUN_1401A72F0/FUN_1401A72F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A8/FUN_1401A829/FUN_1401A8290/FUN_1401A8290.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A8/FUN_1401A845/FUN_1401A8450/FUN_1401A8450.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A8/FUN_1401A884/FUN_1401A8840/FUN_1401A8840.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A9/FUN_1401A94E/FUN_1401A94E0/FUN_1401A94E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A9/FUN_1401A954/FUN_1401A9540/FUN_1401A9540.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401AA/FUN_1401AA2D/FUN_1401AA2D0/FUN_1401AA2D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401AD/FUN_1401ADBD/FUN_1401ADBD0/FUN_1401ADBD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401AD/FUN_1401ADC3/FUN_1401ADC30/FUN_1401ADC30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B3/FUN_1401B375/FUN_1401B3750/FUN_1401B3750.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B4/FUN_1401B422/FUN_1401B4220/FUN_1401B4220.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B4/FUN_1401B428/FUN_1401B4280/FUN_1401B4280.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B8/FUN_1401B803/FUN_1401B8030/FUN_1401B8030.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B8/FUN_1401B820/FUN_1401B8200/FUN_1401B8200.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B8/FUN_1401B826/FUN_1401B8260/FUN_1401B8260.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BA/FUN_1401BA78/FUN_1401BA780/FUN_1401BA780.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BA/FUN_1401BAB8/FUN_1401BAB80/FUN_1401BAB80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BA/FUN_1401BABE/FUN_1401BABE0/FUN_1401BABE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BB/FUN_1401BB9A/FUN_1401BB9A0/FUN_1401BB9A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BC/FUN_1401BC96/FUN_1401BC960/FUN_1401BC960.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BC/FUN_1401BC9C/FUN_1401BC9C0/FUN_1401BC9C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BF/FUN_1401BF59/FUN_1401BF590/FUN_1401BF590.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BF/FUN_1401BFA4/FUN_1401BFA40/FUN_1401BFA40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BF/FUN_1401BFAA/FUN_1401BFAA0/FUN_1401BFAA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C1/FUN_1401C116/FUN_1401C1160/FUN_1401C1160.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C1/FUN_1401C13B/FUN_1401C13B0/FUN_1401C13B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C1/FUN_1401C141/FUN_1401C1410/FUN_1401C1410.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C2/FUN_1401C2F2/FUN_1401C2F20/FUN_1401C2F20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C3/FUN_1401C3F9/FUN_1401C3F90/FUN_1401C3F90.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C5/FUN_1401C587/FUN_1401C5870/FUN_1401C5870.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C5/FUN_1401C5C8/FUN_1401C5C80/FUN_1401C5C80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C5/FUN_1401C5E6/FUN_1401C5E60/FUN_1401C5E60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C6/FUN_1401C6B5/FUN_1401C6B50/FUN_1401C6B50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C6/FUN_1401C6FC/FUN_1401C6FC0/FUN_1401C6FC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C73C/FUN_1401C73C0/FUN_1401C73C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C787/FUN_1401C7870/FUN_1401C7870.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C78C/FUN_1401C78C0/FUN_1401C78C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C7AB/FUN_1401C7AB0/FUN_1401C7AB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C8/FUN_1401C8CD/FUN_1401C8CD0/FUN_1401C8CD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C9/FUN_1401C905/FUN_1401C9050/FUN_1401C9050.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C9/FUN_1401C91E/FUN_1401C91E0/FUN_1401C91E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CA/FUN_1401CA60/FUN_1401CA600/FUN_1401CA600.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CA/FUN_1401CAC3/FUN_1401CAC30/FUN_1401CAC30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CA/FUN_1401CAC9/FUN_1401CAC90/FUN_1401CAC90.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CB/FUN_1401CBED/FUN_1401CBED0/FUN_1401CBED0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CC/FUN_1401CC61/FUN_1401CC610/FUN_1401CC610.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CC/FUN_1401CC67/FUN_1401CC670/FUN_1401CC670.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CD/FUN_1401CD68/FUN_1401CD680/FUN_1401CD680.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CD/FUN_1401CDF4/FUN_1401CDF40/FUN_1401CDF40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CD/FUN_1401CDFA/FUN_1401CDFA0/FUN_1401CDFA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CE/FUN_1401CEC8/FUN_1401CEC80/FUN_1401CEC80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CF/FUN_1401CF19/FUN_1401CF190/FUN_1401CF190.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CF/FUN_1401CF1E/FUN_1401CF1E0/FUN_1401CF1E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D002/FUN_1401D0020/FUN_1401D0020.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D018/FUN_1401D0180/FUN_1401D0180.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D038/FUN_1401D0380/FUN_1401D0380.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D086/FUN_1401D0860/FUN_1401D0860.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D0BD/FUN_1401D0BD0/FUN_1401D0BD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D1/FUN_1401D1AF/FUN_1401D1AF0/FUN_1401D1AF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D2/FUN_1401D260/FUN_1401D2600/FUN_1401D2600.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D2/FUN_1401D2E4/FUN_1401D2E40/FUN_1401D2E40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D3/FUN_1401D378/FUN_1401D3780/FUN_1401D3780.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D3/FUN_1401D3EC/FUN_1401D3EC0/FUN_1401D3EC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D4/FUN_1401D479/FUN_1401D4790/FUN_1401D4790.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D6/FUN_1401D671/FUN_1401D6710/FUN_1401D6710.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D7/FUN_1401D743/FUN_1401D7430/FUN_1401D7430.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D7/FUN_1401D7BF/FUN_1401D7BF0/FUN_1401D7BF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E1/FUN_1401E1AA/FUN_1401E1AA0/FUN_1401E1AA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E1/FUN_1401E1B7/FUN_1401E1B70/FUN_1401E1B70.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E2/FUN_1401E25A/FUN_1401E25A0/FUN_1401E25A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E2/FUN_1401E271/FUN_1401E2710/FUN_1401E2710.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E2/FUN_1401E290/FUN_1401E2900/FUN_1401E2900.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E421/FUN_1401E4210/FUN_1401E4210.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E49B/FUN_1401E49B0/FUN_1401E49B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E4A3/FUN_1401E4A30/FUN_1401E4A30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E4AE/FUN_1401E4AE0/FUN_1401E4AE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E4BE/FUN_1401E4BE0/FUN_1401E4BE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E4C1/FUN_1401E4C10/FUN_1401E4C10.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E4CB/FUN_1401E4CB0/FUN_1401E4CB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E4E0/FUN_1401E4E00/FUN_1401E4E00.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E4E8/FUN_1401E4E80/FUN_1401E4E80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E4F5/FUN_1401E4F50/FUN_1401E4F50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E5/FUN_1401E505/FUN_1401E5050/FUN_1401E5050.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E5/FUN_1401E52B/FUN_1401E52B0/FUN_1401E52B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E5/FUN_1401E544/FUN_1401E5440/FUN_1401E5440.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E8/FUN_1401E887/FUN_1401E8870/FUN_1401E8870.asm`
- `recode/functions/undefined/_global/FUN_14/FUN_1401/FUN_140154/FUN_14015424/FUN_140154240/FUN_140154240.asm`

#### Exact callback slot 0X14028F950 (84 marked files)

- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007E44/FUN_14007E440/FUN_14007E440.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007E57/FUN_14007E570/FUN_14007E570.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007F/FUN_14007F24/FUN_14007F240/FUN_14007F240.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140080/FUN_140080FE/FUN_140080FE0/FUN_140080FE0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140081/FUN_1400811A/FUN_1400811A0/FUN_1400811A0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400FA/FUN_1400FA06/FUN_1400FA060/FUN_1400FA060.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400FA/FUN_1400FA13/FUN_1400FA130/FUN_1400FA130.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140100/FUN_14010015/FUN_140100150/FUN_140100150.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140110/FUN_1401104B/FUN_1401104B0/FUN_1401104B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140119/FUN_14011900/FUN_140119000/FUN_140119000.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011D/FUN_14011D9B/FUN_14011D9B0/FUN_14011D9B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011D/FUN_14011DA7/FUN_14011DA70/FUN_14011DA70.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011D/FUN_14011DB5/FUN_14011DB50/FUN_14011DB50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011E/FUN_14011E96/FUN_14011E960/FUN_14011E960.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011E/FUN_14011ECF/FUN_14011ECF0/FUN_14011ECF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011E/FUN_14011EDB/FUN_14011EDB0/FUN_14011EDB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011F/FUN_14011F69/FUN_14011F690/FUN_14011F690.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011F/FUN_14011F85/FUN_14011F850/FUN_14011F850.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140120/FUN_140120D4/FUN_140120D40/FUN_140120D40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_1401216E/FUN_1401216E0/FUN_1401216E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140123/FUN_14012373/FUN_140123730/FUN_140123730.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140123/FUN_140123CB/FUN_140123CB0/FUN_140123CB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140123/FUN_140123EB/FUN_140123EB0/FUN_140123EB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140124/FUN_1401243F/FUN_1401243F0/FUN_1401243F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14013E/FUN_14013EBC/FUN_14013EBC0/FUN_14013EBC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14013F/FUN_14013FBC/FUN_14013FBC0/FUN_14013FBC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140141/FUN_1401410C/FUN_1401410C0/FUN_1401410C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140152/FUN_1401526A/FUN_1401526A0/FUN_1401526A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140155/FUN_14015520/FUN_140155200/FUN_140155200.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140168/FUN_140168D3/FUN_140168D30/FUN_140168D30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140169/FUN_14016906/FUN_140169060/FUN_140169060.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140169/FUN_14016923/FUN_140169230/FUN_140169230.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140169/FUN_1401698E/FUN_1401698E0/FUN_1401698E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140173/FUN_1401735F/FUN_1401735F0/FUN_1401735F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140174/FUN_1401741E/FUN_1401741E0/FUN_1401741E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140174/FUN_1401742E/FUN_1401742E0/FUN_1401742E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140178/FUN_14017889/FUN_140178890/FUN_140178890.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140182/FUN_14018232/FUN_140182320/FUN_140182320.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140183/FUN_140183DD/FUN_140183DD0/FUN_140183DD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140186/FUN_140186F3/FUN_140186F30/FUN_140186F30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140194/FUN_140194C2/FUN_140194C20/FUN_140194C20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140195/FUN_140195E1/FUN_140195E10/FUN_140195E10.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140199/FUN_14019950/FUN_140199500/FUN_140199500.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14019A/FUN_14019A27/FUN_14019A270/FUN_14019A270.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14019A/FUN_14019A34/FUN_14019A340/FUN_14019A340.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A4/FUN_1401A41F/FUN_1401A41F0/FUN_1401A41F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A6C1/FUN_1401A6C10/FUN_1401A6C10.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C5/FUN_1401C5F6/FUN_1401C5F60/FUN_1401C5F60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C6/FUN_1401C6CB/FUN_1401C6CB0/FUN_1401C6CB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C705/FUN_1401C7050/FUN_1401C7050.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C7AB/FUN_1401C7AB0/FUN_1401C7AB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C8/FUN_1401C8D0/FUN_1401C8D00/FUN_1401C8D00.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D09A/FUN_1401D09A0/FUN_1401D09A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D2/FUN_1401D2E4/FUN_1401D2E40/FUN_1401D2E40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D3/FUN_1401D3EC/FUN_1401D3EC0/FUN_1401D3EC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D4/FUN_1401D479/FUN_1401D4790/FUN_1401D4790.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D6/FUN_1401D671/FUN_1401D6710/FUN_1401D6710.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D7/FUN_1401D743/FUN_1401D7430/FUN_1401D7430.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D7/FUN_1401D7BF/FUN_1401D7BF0/FUN_1401D7BF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401DF/FUN_1401DF55/FUN_1401DF550/FUN_1401DF550.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E0/FUN_1401E021/FUN_1401E0210/FUN_1401E0210.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E0/FUN_1401E048/FUN_1401E0480/FUN_1401E0480.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E0/FUN_1401E0B1/FUN_1401E0B10/FUN_1401E0B10.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E1/FUN_1401E108/FUN_1401E1080/FUN_1401E1080.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E1/FUN_1401E119/FUN_1401E1190/FUN_1401E1190.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E1/FUN_1401E16C/FUN_1401E16C0/FUN_1401E16C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E1/FUN_1401E1AA/FUN_1401E1AA0/FUN_1401E1AA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E1/FUN_1401E1F2/FUN_1401E1F20/FUN_1401E1F20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E2/FUN_1401E290/FUN_1401E2900/FUN_1401E2900.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E3/FUN_1401E3E9/FUN_1401E3E90/FUN_1401E3E90.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E42F/FUN_1401E42F0/FUN_1401E42F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E6/FUN_1401E6D9/FUN_1401E6D90/FUN_1401E6D90.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E6/FUN_1401E6E2/FUN_1401E6E20/FUN_1401E6E20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E6/FUN_1401E6EB/FUN_1401E6EB0/FUN_1401E6EB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E6/FUN_1401E6F4/FUN_1401E6F40/FUN_1401E6F40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E6/FUN_1401E6FD/FUN_1401E6FD0/FUN_1401E6FD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E7/FUN_1401E707/FUN_1401E7070/FUN_1401E7070.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E7/FUN_1401E711/FUN_1401E7110/FUN_1401E7110.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E7/FUN_1401E71A/FUN_1401E71A0/FUN_1401E71A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E7/FUN_1401E726/FUN_1401E7260/FUN_1401E7260.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E7/FUN_1401E72F/FUN_1401E72F0/FUN_1401E72F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E8/FUN_1401E83A/FUN_1401E83A0/FUN_1401E83A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E8/FUN_1401E865/FUN_1401E8650/FUN_1401E8650.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E8/FUN_1401E887/FUN_1401E8870/FUN_1401E8870.asm`

#### Exact callback slot 0X14028F958 (256 marked files)

- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007E6F/FUN_14007E6F0/FUN_14007E6F0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007E73/FUN_14007E730/FUN_14007E730.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007E7F/FUN_14007E7F0/FUN_14007E7F0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007E99/FUN_14007E990/FUN_14007E990.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EA1/FUN_14007EA10/FUN_14007EA10.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EB4/FUN_14007EB40/FUN_14007EB40.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EBE/FUN_14007EBE0/FUN_14007EBE0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EBF/FUN_14007EBF0/FUN_14007EBF0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EC7/FUN_14007EC70/FUN_14007EC70.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007ECB/FUN_14007ECB0/FUN_14007ECB0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007ED3/FUN_14007ED30/FUN_14007ED30.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007ED9/FUN_14007ED90/FUN_14007ED90.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EDF/FUN_14007EDF0/FUN_14007EDF0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EE3/FUN_14007EE30/FUN_14007EE30.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EE7/FUN_14007EE70/FUN_14007EE70.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EED/FUN_14007EED0/FUN_14007EED0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007EFB/FUN_14007EFB0/FUN_14007EFB0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_14007F/FUN_14007F24/FUN_14007F240/FUN_14007F240.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140081/FUN_14008180/FUN_140081800/FUN_140081800.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140081/FUN_14008189/FUN_140081890/FUN_140081890.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140081/FUN_140081BB/FUN_140081BB0/FUN_140081BB0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140082/FUN_1400828F/FUN_1400828F0/FUN_1400828F0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140084/FUN_14008423/FUN_140084230/FUN_140084230.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140084/FUN_14008430/FUN_140084300/FUN_140084300.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140084/FUN_14008438/FUN_140084380/FUN_140084380.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F7/FUN_1400F7BE/FUN_1400F7BE0/FUN_1400F7BE0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F7/FUN_1400F7CA/FUN_1400F7CA0/FUN_1400F7CA0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F7/FUN_1400F7D5/FUN_1400F7D50/FUN_1400F7D50.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F7/FUN_1400F7DD/FUN_1400F7DD0/FUN_1400F7DD0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F8/FUN_1400F81D/FUN_1400F81D0/FUN_1400F81D0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F8/FUN_1400F8E0/FUN_1400F8E00/FUN_1400F8E00.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400F9/FUN_1400F90E/FUN_1400F90E0/FUN_1400F90E0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400FA/FUN_1400FA49/FUN_1400FA490/FUN_1400FA490.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400FA/FUN_1400FA92/FUN_1400FA920/FUN_1400FA920.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_1400FA/FUN_1400FA96/FUN_1400FA960/FUN_1400FA960.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140100/FUN_14010003/FUN_140100030/FUN_140100030.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14010B/FUN_14010B0A/FUN_14010B0A0/FUN_14010B0A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14010E/FUN_14010EC8/FUN_14010EC80/FUN_14010EC80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14010E/FUN_14010ED0/FUN_14010ED00/FUN_14010ED00.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14010E/FUN_14010ED9/FUN_14010ED90/FUN_14010ED90.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140110/FUN_14011081/FUN_140110810/FUN_140110810.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140113/FUN_140113F7/FUN_140113F70/FUN_140113F70.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140115/FUN_14011525/FUN_140115250/FUN_140115250.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140119/FUN_1401194C/FUN_1401194C0/FUN_1401194C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140119/FUN_140119AA/FUN_140119AA0/FUN_140119AA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140119/FUN_140119E4/FUN_140119E40/FUN_140119E40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011A/FUN_14011A39/FUN_14011A390/FUN_14011A390.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011B/FUN_14011B93/FUN_14011B930/FUN_14011B930.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011B/FUN_14011BEE/FUN_14011BEE0/FUN_14011BEE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011C/FUN_14011C18/FUN_14011C180/FUN_14011C180.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011D/FUN_14011D90/FUN_14011D900/FUN_14011D900.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011E/FUN_14011EFC/FUN_14011EFC0/FUN_14011EFC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011F/FUN_14011F00/FUN_14011F000/FUN_14011F000.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011F/FUN_14011F0B/FUN_14011F0B0/FUN_14011F0B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011F/FUN_14011F13/FUN_14011F130/FUN_14011F130.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14011F/FUN_14011F85/FUN_14011F850/FUN_14011F850.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_1401216E/FUN_1401216E0/FUN_1401216E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_14012177/FUN_140121770/FUN_140121770.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_140121C2/FUN_140121C20/FUN_140121C20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_140121C9/FUN_140121C90/FUN_140121C90.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_140121DA/FUN_140121DA0/FUN_140121DA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140122/FUN_1401226D/FUN_1401226D0/FUN_1401226D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140122/FUN_140122C8/FUN_140122C80/FUN_140122C80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140122/FUN_140122D7/FUN_140122D70/FUN_140122D70.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140122/FUN_140122DE/FUN_140122DE0/FUN_140122DE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140122/FUN_140122E5/FUN_140122E50/FUN_140122E50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140122/FUN_140122EE/FUN_140122EE0/FUN_140122EE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140123/FUN_14012310/FUN_140123100/FUN_140123100.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140123/FUN_1401231E/FUN_1401231E0/FUN_1401231E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140123/FUN_140123B4/FUN_140123B40/FUN_140123B40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140124/FUN_14012447/FUN_140124470/FUN_140124470.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140125/FUN_14012518/FUN_140125180/FUN_140125180.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140136/FUN_1401366F/FUN_1401366F0/FUN_1401366F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140137/FUN_140137E2/FUN_140137E20/FUN_140137E20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140138/FUN_1401388E/FUN_1401388E0/FUN_1401388E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140138/FUN_140138C6/FUN_140138C60/FUN_140138C60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140138/FUN_140138E4/FUN_140138E40/FUN_140138E40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14013B/FUN_14013BD2/FUN_14013BD20/FUN_14013BD20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14013E/FUN_14013E52/FUN_14013E520/FUN_14013E520.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140144/FUN_14014416/FUN_140144160/FUN_140144160.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140144/FUN_140144BE/FUN_140144BE0/FUN_140144BE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140146/FUN_14014682/FUN_140146820/FUN_140146820.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140146/FUN_140146B3/FUN_140146B30/FUN_140146B30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140147/FUN_1401479B/FUN_1401479B0/FUN_1401479B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14014B/FUN_14014B14/FUN_14014B140/FUN_14014B140.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14014B/FUN_14014B33/FUN_14014B330/FUN_14014B330.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14014B/FUN_14014BE3/FUN_14014BE30/FUN_14014BE30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140152/FUN_1401526A/FUN_1401526A0/FUN_1401526A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140154/FUN_14015411/FUN_140154110/FUN_140154110.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140154/FUN_14015416/FUN_140154160/FUN_140154160.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140154/FUN_14015420/FUN_140154200/FUN_140154200.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140154/FUN_1401545D/FUN_1401545D0/FUN_1401545D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140154/FUN_1401549E/FUN_1401549E0/FUN_1401549E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140155/FUN_140155BF/FUN_140155BF0/FUN_140155BF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140155/FUN_140155DD/FUN_140155DD0/FUN_140155DD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_14015655/FUN_140156550/FUN_140156550.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_1401566B/FUN_1401566B0/FUN_1401566B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_14015676/FUN_140156760/FUN_140156760.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_14015681/FUN_140156810/FUN_140156810.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_1401568C/FUN_1401568C0/FUN_1401568C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_14015697/FUN_140156970/FUN_140156970.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140157/FUN_14015753/FUN_140157530/FUN_140157530.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140157/FUN_140157E6/FUN_140157E60/FUN_140157E60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140158/FUN_14015830/FUN_140158300/FUN_140158300.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140158/FUN_14015838/FUN_140158380/FUN_140158380.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140159/FUN_140159DA/FUN_140159DA0/FUN_140159DA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14015A/FUN_14015AAF/FUN_14015AAF0/FUN_14015AAF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14015C/FUN_14015C2A/FUN_14015C2A0/FUN_14015C2A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14015C/FUN_14015CCE/FUN_14015CCE0/FUN_14015CCE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140160/FUN_1401602D/FUN_1401602D0/FUN_1401602D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140160/FUN_1401603D/FUN_1401603D0/FUN_1401603D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140160/FUN_1401604A/FUN_1401604A0/FUN_1401604A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_14016118/FUN_140161180/FUN_140161180.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_14016157/FUN_140161570/FUN_140161570.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_140161AA/FUN_140161AA0/FUN_140161AA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_140161CA/FUN_140161CA0/FUN_140161CA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_140161D5/FUN_140161D50/FUN_140161D50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_140161DB/FUN_140161DB0/FUN_140161DB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140165/FUN_14016590/FUN_140165900/FUN_140165900.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140165/FUN_140165B0/FUN_140165B00/FUN_140165B00.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140166/FUN_1401661F/FUN_1401661F0/FUN_1401661F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140166/FUN_1401664A/FUN_1401664A0/FUN_1401664A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140166/FUN_1401666A/FUN_1401666A0/FUN_1401666A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140168/FUN_14016870/FUN_140168700/FUN_140168700.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140168/FUN_140168F6/FUN_140168F60/FUN_140168F60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016A/FUN_14016A9F/FUN_14016A9F0/FUN_14016A9F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016A/FUN_14016AA7/FUN_14016AA70/FUN_14016AA70.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016B/FUN_14016B53/FUN_14016B530/FUN_14016B530.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016C/FUN_14016CAA/FUN_14016CAA0/FUN_14016CAA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016C/FUN_14016CB3/FUN_14016CB30/FUN_14016CB30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016C/FUN_14016CCC/FUN_14016CCC0/FUN_14016CCC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016C/FUN_14016CD4/FUN_14016CD40/FUN_14016CD40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016E/FUN_14016E07/FUN_14016E070/FUN_14016E070.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016F/FUN_14016F36/FUN_14016F360/FUN_14016F360.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016F/FUN_14016F73/FUN_14016F730/FUN_14016F730.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016F/FUN_14016FDB/FUN_14016FDB0/FUN_14016FDB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140170/FUN_140170D3/FUN_140170D30/FUN_140170D30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140170/FUN_140170FA/FUN_140170FA0/FUN_140170FA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140173/FUN_1401735F/FUN_1401735F0/FUN_1401735F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140174/FUN_14017462/FUN_140174620/FUN_140174620.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140174/FUN_1401746C/FUN_1401746C0/FUN_1401746C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140174/FUN_14017475/FUN_140174750/FUN_140174750.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140178/FUN_14017889/FUN_140178890/FUN_140178890.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14017C/FUN_14017CAA/FUN_14017CAA0/FUN_14017CAA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140181/FUN_1401816E/FUN_1401816E0/FUN_1401816E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140181/FUN_140181FE/FUN_140181FE0/FUN_140181FE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140182/FUN_14018232/FUN_140182320/FUN_140182320.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140183/FUN_140183E9/FUN_140183E90/FUN_140183E90.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140183/FUN_140183FC/FUN_140183FC0/FUN_140183FC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140186/FUN_140186D6/FUN_140186D60/FUN_140186D60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140194/FUN_140194C2/FUN_140194C20/FUN_140194C20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140195/FUN_140195F8/FUN_140195F80/FUN_140195F80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140196/FUN_14019604/FUN_140196040/FUN_140196040.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140196/FUN_14019611/FUN_140196110/FUN_140196110.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14019A/FUN_14019ADB/FUN_14019ADB0/FUN_14019ADB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A3/FUN_1401A311/FUN_1401A3110/FUN_1401A3110.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A3/FUN_1401A34B/FUN_1401A34B0/FUN_1401A34B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A4/FUN_1401A46D/FUN_1401A46D0/FUN_1401A46D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A4/FUN_1401A4B3/FUN_1401A4B30/FUN_1401A4B30.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A4/FUN_1401A4BB/FUN_1401A4BB0/FUN_1401A4BB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A533/FUN_1401A5330/FUN_1401A5330.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A558/FUN_1401A5580/FUN_1401A5580.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A568/FUN_1401A5680/FUN_1401A5680.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A5AA/FUN_1401A5AA0/FUN_1401A5AA0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A5B5/FUN_1401A5B50/FUN_1401A5B50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A5/FUN_1401A5DC/FUN_1401A5DC0/FUN_1401A5DC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A60A/FUN_1401A60A0/FUN_1401A60A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A620/FUN_1401A6200/FUN_1401A6200.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A688/FUN_1401A6880/FUN_1401A6880.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A692/FUN_1401A6920/FUN_1401A6920.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A6B4/FUN_1401A6B40/FUN_1401A6B40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A6/FUN_1401A6FF/FUN_1401A6FF0/FUN_1401A6FF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A7/FUN_1401A720/FUN_1401A7200/FUN_1401A7200.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A7/FUN_1401A788/FUN_1401A7880/FUN_1401A7880.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A7/FUN_1401A790/FUN_1401A7900/FUN_1401A7900.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A7/FUN_1401A7C7/FUN_1401A7C70/FUN_1401A7C70.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A8/FUN_1401A829/FUN_1401A8290/FUN_1401A8290.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A8/FUN_1401A845/FUN_1401A8450/FUN_1401A8450.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A8/FUN_1401A8A0/FUN_1401A8A00/FUN_1401A8A00.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A8/FUN_1401A8A4/FUN_1401A8A40/FUN_1401A8A40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401A9/FUN_1401A96E/FUN_1401A96E0/FUN_1401A96E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401AB/FUN_1401AB23/FUN_1401AB230/FUN_1401AB230.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401AB/FUN_1401AB27/FUN_1401AB270/FUN_1401AB270.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401AE/FUN_1401AE26/FUN_1401AE260/FUN_1401AE260.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B3/FUN_1401B384/FUN_1401B3840/FUN_1401B3840.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B3/FUN_1401B388/FUN_1401B3880/FUN_1401B3880.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B4/FUN_1401B4C2/FUN_1401B4C20/FUN_1401B4C20.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B8/FUN_1401B815/FUN_1401B8150/FUN_1401B8150.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B8/FUN_1401B819/FUN_1401B8190/FUN_1401B8190.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401B8/FUN_1401B856/FUN_1401B8560/FUN_1401B8560.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BA/FUN_1401BA7F/FUN_1401BA7F0/FUN_1401BA7F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BA/FUN_1401BA83/FUN_1401BA830/FUN_1401BA830.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BA/FUN_1401BACD/FUN_1401BACD0/FUN_1401BACD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BD/FUN_1401BD10/FUN_1401BD100/FUN_1401BD100.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BF/FUN_1401BF99/FUN_1401BF990/FUN_1401BF990.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BF/FUN_1401BF9D/FUN_1401BF9D0/FUN_1401BF9D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401BF/FUN_1401BFDC/FUN_1401BFDC0/FUN_1401BFDC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C1/FUN_1401C11D/FUN_1401C11D0/FUN_1401C11D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C1/FUN_1401C121/FUN_1401C1210/FUN_1401C1210.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C1/FUN_1401C19A/FUN_1401C19A0/FUN_1401C19A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C2/FUN_1401C2BF/FUN_1401C2BF0/FUN_1401C2BF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C2/FUN_1401C2FC/FUN_1401C2FC0/FUN_1401C2FC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C3/FUN_1401C304/FUN_1401C3040/FUN_1401C3040.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C4/FUN_1401C42C/FUN_1401C42C0/FUN_1401C42C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C5/FUN_1401C587/FUN_1401C5870/FUN_1401C5870.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C5/FUN_1401C5A7/FUN_1401C5A70/FUN_1401C5A70.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C6/FUN_1401C603/FUN_1401C6030/FUN_1401C6030.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C6/FUN_1401C6B5/FUN_1401C6B50/FUN_1401C6B50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C757/FUN_1401C7570/FUN_1401C7570.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C766/FUN_1401C7660/FUN_1401C7660.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C775/FUN_1401C7750/FUN_1401C7750.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C7/FUN_1401C779/FUN_1401C7790/FUN_1401C7790.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C8/FUN_1401C8EB/FUN_1401C8EB0/FUN_1401C8EB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C8/FUN_1401C8F8/FUN_1401C8F80/FUN_1401C8F80.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401C8/FUN_1401C8FD/FUN_1401C8FD0/FUN_1401C8FD0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CA/FUN_1401CA80/FUN_1401CA800/FUN_1401CA800.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CA/FUN_1401CA8B/FUN_1401CA8B0/FUN_1401CA8B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CB/FUN_1401CB08/FUN_1401CB080/FUN_1401CB080.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CC/FUN_1401CC74/FUN_1401CC740/FUN_1401CC740.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CD/FUN_1401CD70/FUN_1401CD700/FUN_1401CD700.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CE/FUN_1401CE0A/FUN_1401CE0A0/FUN_1401CE0A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CF/FUN_1401CF31/FUN_1401CF310/FUN_1401CF310.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401CF/FUN_1401CF4B/FUN_1401CF4B0/FUN_1401CF4B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D002/FUN_1401D0020/FUN_1401D0020.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D018/FUN_1401D0180/FUN_1401D0180.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D038/FUN_1401D0380/FUN_1401D0380.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D081/FUN_1401D0810/FUN_1401D0810.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D0/FUN_1401D0CB/FUN_1401D0CB0/FUN_1401D0CB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D1/FUN_1401D101/FUN_1401D1010/FUN_1401D1010.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D1/FUN_1401D1A5/FUN_1401D1A50/FUN_1401D1A50.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D2/FUN_1401D238/FUN_1401D2380/FUN_1401D2380.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D2/FUN_1401D2E4/FUN_1401D2E40/FUN_1401D2E40.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D3/FUN_1401D378/FUN_1401D3780/FUN_1401D3780.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D3/FUN_1401D3EC/FUN_1401D3EC0/FUN_1401D3EC0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D4/FUN_1401D479/FUN_1401D4790/FUN_1401D4790.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D4/FUN_1401D4FE/FUN_1401D4FE0/FUN_1401D4FE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D5/FUN_1401D532/FUN_1401D5320/FUN_1401D5320.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D5/FUN_1401D5E6/FUN_1401D5E60/FUN_1401D5E60.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D6/FUN_1401D618/FUN_1401D6180/FUN_1401D6180.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D6/FUN_1401D671/FUN_1401D6710/FUN_1401D6710.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D7/FUN_1401D743/FUN_1401D7430/FUN_1401D7430.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401DF/FUN_1401DF63/FUN_1401DF630/FUN_1401DF630.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E0/FUN_1401E002/FUN_1401E0020/FUN_1401E0020.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E1/FUN_1401E119/FUN_1401E1190/FUN_1401E1190.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E2/FUN_1401E210/FUN_1401E2100/FUN_1401E2100.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E2/FUN_1401E25A/FUN_1401E25A0/FUN_1401E25A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E2/FUN_1401E271/FUN_1401E2710/FUN_1401E2710.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E2/FUN_1401E290/FUN_1401E2900/FUN_1401E2900.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E3/FUN_1401E384/FUN_1401E3840/FUN_1401E3840.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E3/FUN_1401E396/FUN_1401E3960/FUN_1401E3960.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E41B/FUN_1401E41B0/FUN_1401E41B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E4/FUN_1401E4EB/FUN_1401E4EB0/FUN_1401E4EB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E5/FUN_1401E544/FUN_1401E5440/FUN_1401E5440.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E8/FUN_1401E880/FUN_1401E8800/FUN_1401E8800.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401E8/FUN_1401E887/FUN_1401E8870/FUN_1401E8870.asm`
- `recode/functions/undefined/_global/FUN_14/FUN_1401/FUN_140154/FUN_1401549D/FUN_1401549D0/FUN_1401549D0.asm`

#### Exact callback slot 0X14028F960 (11 marked files)

- `recode/functions/_global/FUN_14/FUN_1400/FUN_140082/FUN_1400828F/FUN_1400828F0/FUN_1400828F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140111/FUN_1401115A/FUN_1401115A0/FUN_1401115A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_1401216E/FUN_1401216E0/FUN_1401216E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_140121DF/FUN_140121DF0/FUN_140121DF0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140123/FUN_140123EB/FUN_140123EB0/FUN_140123EB0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140161/FUN_14016118/FUN_140161180/FUN_140161180.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016A/FUN_14016A4B/FUN_14016A4B0/FUN_14016A4B0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140178/FUN_14017889/FUN_140178890/FUN_140178890.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14017D/FUN_14017D12/FUN_14017D120/FUN_14017D120.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140196/FUN_1401961F/FUN_1401961F0/FUN_1401961F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_1401D2/FUN_1401D2C1/FUN_1401D2C10/FUN_1401D2C10.asm`

#### Exact callback slot 0X14028F968 (16 marked files)

- `recode/functions/_global/FUN_14/FUN_1400/FUN_140081/FUN_14008189/FUN_140081890/FUN_140081890.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140081/FUN_140081AE/FUN_140081AE0/FUN_140081AE0.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140081/FUN_140081B2/FUN_140081B20/FUN_140081B20.asm`
- `recode/functions/_global/FUN_14/FUN_1400/FUN_140082/FUN_1400828F/FUN_1400828F0/FUN_1400828F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14010F/FUN_14010F2A/FUN_14010F2A0/FUN_14010F2A0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_1401216E/FUN_1401216E0/FUN_1401216E0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140121/FUN_140121C9/FUN_140121C90/FUN_140121C90.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140122/FUN_140122EE/FUN_140122EE0/FUN_140122EE0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140160/FUN_1401602D/FUN_1401602D0/FUN_1401602D0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016A/FUN_14016A15/FUN_14016A150/FUN_14016A150.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14016A/FUN_14016A19/FUN_14016A190/FUN_14016A190.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140173/FUN_1401735F/FUN_1401735F0/FUN_1401735F0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140174/FUN_1401746C/FUN_1401746C0/FUN_1401746C0.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140178/FUN_14017889/FUN_140178890/FUN_140178890.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_14017D/FUN_14017D12/FUN_14017D120/FUN_14017D120.asm`
- `recode/functions/_global/FUN_14/FUN_1401/FUN_140196/FUN_14019604/FUN_140196040/FUN_140196040.asm`

### Unaligned vector access

The JSON parser has an unaligned stack local, but the recovered instruction used alignment-requiring `MOVAPS`. The artifact substitutes the semantics-preserving unaligned `MOVUPS` form.

- `recode/functions/_global/FUN_14/FUN_1400/FUN_140056/FUN_1400563C/FUN_1400563C0/FUN_1400563C0.asm`

### Missing shared tail entry

The owning recovered body lacked bytes at a shared original tail entry. The fix restores the tail thunk; the nested mirror also contains context artifacts, which are not counted as marked fixes unless they carry the marker.

- `recode/functions/_global/FUN_14/FUN_1401/FUN_140156/FUN_14015612/FUN_140156120/FUN_140156120.asm`

### TLS data present but not registered with the PE linker

The existing TLS directory bytes were not exported as `_tls_used`, so the loader did not initialize TLS for recovered code. The marker is in the `.inc` data owner.

- `recode/asm/rdata_part_18.inc`

### Diagnostic-only build title change

This same-size UTF-16 title edit distinguishes the rebuilt game from the original; it is not a correctness fix.

- `recode/asm/rdata_part_2.inc`

### Mirror coverage

The mirror search found 506 marked `.asm`/`.inc` artifacts across `build/courier_shift_fixes`, including root-level direct fixes and nested project snapshots (`callback-global-resolution` and `shared-tail-entry`). The source-tree grouping above names all 504 marked files at their project-relative locations. The extra mirror hits are snapshot copies/context, not additional distinct root causes. Not every file in a nested snapshot is itself marked; the counts above include marker-bearing files only.
