# Bulk Migration Linkage Audit

## Task Statement

Perform a read-only bulk audit in `C:/RE/re`. Do not build or launch. Use the baseline `%TEMP%/re-real-migration-0sZnkN/recode` and inspect `tasks/2026-11-26_00-57-38_migration_asm_build.md` as validator-owned; do not edit that report. Use the original Ghidra export or an existing SQLite database accessed through Python `sqlite3` in read-only mode, together with generated C++ marker files, to map every distinct missing LNK identity to its original address, memory region, and storage eligibility. Focus on `xdatasym*`, `_edata`, `_load_config_used`, switch tables, functions absent from `PUBLIC`, and blocks in `.text` or `.bss`. The validator is addressing main `.data`/`.rdata` generation failures and will test those; identify the remaining non-`.data`/`.rdata` problems and propose a compact correction. Maintain a unique execution report for this audit.

## Execution Timeline

- 2026-11-26 01:19:45 UTC: Started read-only artifact and source evidence audit; checked the shared task board for related validator and implementation activity.
- 2026-11-26 01:21 UTC: Read the validator-owned baseline report and identified the existing project SQLite projection under `%TEMP%\re-real-migration-0sZnkN\.recode\runtime`.
- 2026-11-26 01:24-01:29 UTC: Queried the projection read-only for symbols, memory regions, data-object extents, and function ranges. Cross-checked special identities against generated C++ and MASM marker files, especially `pdata.asm`, `Headers.asm`, and the `globals/*/default.cpp`/`.asm` companions.
- 2026-11-26 01:25-01:29 UTC: Sent the coordinator early evidence, then corrected a preliminary switch-table offset arithmetic error. Later messages supplied the exact `.rdata` addresses, `.text` table span, zero-fill `.data` range, and PDATA function/PUBLIC mismatch.
- 2026-11-26 01:32-01:37 UTC: Completed the report tables and compact correction proposal; repeated the SQLite open/integrity probe with `%TEMP%` path resolution and reviewed the final report.
- 2026-11-26 01:37-01:38 UTC: Queried `_data`/`_bss` symbols explicitly, corrected the report to distinguish the `_bss` anchor from a `.bss` memory region, and rechecked worktree status.
- 2026-11-26 01:38:45 UTC: Finished the audit. Did not build, launch, or modify the validator-owned report or any baseline/project files.

## Implementation Details

- No source, baseline, database, or validator-owned report changes are in scope. This file is the only intended write, as required for a distinct task execution report.
- Baseline root: `%TEMP%/re-real-migration-0sZnkN/recode`.
- Validator-owned report: [`2026-11-26_00-57-38_migration_asm_build.md`](2026-11-26_00-57-38_migration_asm_build.md); do not edit.
- Database: `%TEMP%/re-real-migration-0sZnkN/.recode/runtime/projection.sqlite`, opened with a `file:...?...mode=ro` URI and `PRAGMA query_only=ON`; `PRAGMA quick_check` returned `ok`.
- Section metadata from SQLite: `.text` is `[0x140001000, 0x14000B9FF]` (readable, executable, file-backed, not writable); `.rdata` is `[0x14000C000, 0x1400163FF]` (readable, file-backed, not writable); `.data` has a file-backed range `[0x140017000, 0x140017BFF]` followed by a writable, non-file-backed range `[0x140017C00, 0x1400189C7]`; there is no region named `.bss`. `.pdata` is `[0x140019000, 0x140019BFF]`; `.fptable` is `[0x14001A000, 0x14001A1FF]`; custom `_RDATA` is `[0x14001B000, 0x14001B1FF]`.

### Focused Missing-Identity Map

The validator report records 138 unique unresolved external identities. This audit isolates the requested section-boundary/table families and the additional PDATA relocation risk; ordinary global data identities in `.data`/`.rdata` remain with the main data-section fix and its validator. The following are the exact focused identities, using original Ghidra-projection symbol addresses:

| Missing identity | Original address | Region and backing | Storage eligibility / finding |
|---|---:|---|---|
| `?_xdata@@3PAEA` | `0x140014380` | `.rdata`, readable, non-writable, file-backed | Original unwind bytes are in the read-only section. `globals/rdata/_global/default.cpp` has only a one-byte `uint1 _xdata[1]` marker; expose the identity as an alias into the raw section bytes rather than treating that marker as the record contents. |
| `?xdatasym_@@3PAEA` | `0x140014698` | `.rdata`, readable, non-writable, file-backed | Typed as a `PEx64_UnwindInfo` anchor in SQLite; the section bytes are eligible for exact aliasing. The C++ marker is a one-byte array, not the full unwind payload. |
| `?xdatasym_2@@3PAEA` | `0x140014A00` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_3@@3PAEA` | `0x140014A08` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_4@@3PAEA` | `0x140014BB0` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_5@@3PAEA` | `0x140014D10` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_6@@3PAEA` | `0x140014D20` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_7@@3PAEA` | `0x140014D48` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_8@@3PAEA` | `0x140014FC0` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_9@@3PAEA` | `0x140015010` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_10@@3PAEA` | `0x140015030` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_11@@3PAEA` | `0x140015078` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?xdatasym_12@@3PAEA` | `0x1400151E0` | `.rdata`, readable, non-writable, file-backed | Same unwind-anchor eligibility. |
| `?_edata@@3UDIRECTORY_ENTRY_EXPORT@IMAGE@PE@@A` | `0x140015470` | `.rdata`, 40-byte `IMAGE_DIRECTORY_ENTRY_EXPORT` object, file-backed | Original directory object is available for byte-preserving emission and a decorated alias. `Headers.asm` references it from the export-directory RVA field at `0x140000198`. |
| `?_load_config_used@@3ULOAD_CONFIG_DIRECTORY64@IMAGE@PE@@A` | `0x140013840` | `.rdata`, 256-byte `IMAGE_LOAD_CONFIG_DIRECTORY64` object, file-backed | Original directory object is available for byte-preserving emission and a decorated alias. `Headers.asm` references offsets `0x1400001C8 + 0x140` and `0x1400001E8`. |
| `?__IMPORT_DESCRIPTOR_KERNEL32@@3IA` | `0x140015D18` | `.rdata`, four-byte data object, file-backed | This is an original section-backed symbol, not an address-less linker-only identity. SQLite and `globals/rdata/_global/default.cpp` both identify it; emitted section bytes need the exact requested name. The header reference is at `0x1400001A0`. |
| `?dispatch_icall_fptr@guard@@3PEAXEA` | `0x14000C1E8` | `.rdata`, readable, non-writable, file-backed | Original guard pointer slot; preserve the backing bytes and exact decorated symbol identity. Referenced by multiple generated function assemblies. |
| `?check_icall_fptr@guard@@3PEAXEA` | `0x14000C1E0` | `.rdata`, readable, non-writable, file-backed | Same eligible pointer-slot storage as the dispatch pointer. |
| `?__xp_a@@3PAP6AXXZA` | `0x14000C250` | `.rdata`, readable, non-writable, file-backed | CRT pre-termination table boundary; exact slot/anchor is present in the original region. The C++ global marker exists at `globals/rdata/_global/default.cpp:167`. |
| `?__xp_z@@3PAP6AXXZA` | `0x14000C270` | `.rdata`, readable, non-writable, file-backed | CRT pre-termination table boundary; C++ marker at `globals/rdata/_global/default.cpp:171`. |
| `?__xt_a@@3PAP6AXXZA` | `0x14000C278` | `.rdata`, readable, non-writable, file-backed | CRT termination table boundary; C++ marker at `globals/rdata/_global/default.cpp:175`. |
| `?__xt_z@@3PAP6AXXZA` | `0x14000C280` | `.rdata`, readable, non-writable, file-backed | CRT termination table boundary; C++ marker at `globals/rdata/_global/default.cpp:179`. |
| `?switchdataD_140001234@n_1400011f9@switchD@@3IA` | `0x140001234` | `.text`, readable, executable, file-backed, not writable | SQLite has eight adjacent `uint4` data objects from `0x140001234` through `0x140001253` (32 bytes total). `globals/text/switchD/n_1400011f9/default.cpp` defines only one `uint4` with value 4603, and its `.asm` companion has no data or public label. This is a real table embedded in executable text, not a `.data`/`.rdata` variable. Preserve the source bytes at their section-relative slot and publish the exact decorated alias; do not move it into ordinary writable C++ storage. |
| `?function_pointers_@@3PAPEAXA` | `0x140017F48` | `.data` non-file-backed writable tail | The source marker `globals/data/_global/default.cpp` defines `void_t *function_pointers_[5]`. This is eligible as zero-initialized writable storage, not as copied initialized bytes. It is distinct from `function_pointers_2` at `0x14001A000` in `.fptable`; the latter is not the missing identity. |

### Switch Tables And Text/BSS-Style Storage

- The missing `switchdataD_140001234` identity is the sole focused missing symbol backed by `.text`. It is at the start of eight adjacent four-byte data objects, while the current generated global marker emits one word and the companion assembler emits only `.code`/`END`.
- Other projected switch-data anchors are `switchdataD_140013A00` at `0x140013A00` in file-backed read-only `.rdata`, and `switchdataD_14001b000`, `switchdataD_14001b064`, `switchdataD_14001b0b0`, `switchdataD_14001b114` in file-backed read-only `_RDATA` at the named addresses. The `_RDATA` section's 0x200 bytes are present in `asm/_RDATA.asm`; these anchors are not the unresolved switch identity in this baseline.
- SQLite also has `guard::dispatch_icall` as data at `0x14000B400` in file-backed executable `.text`. It is not among the reported LNK unresolved identities; its C++ marker is in `globals/text/guard/default.cpp`. This is another section-specific marker worth retaining in the same generalized text-data rule, not an additional observed link failure.
- No memory region is named `.bss`. The projection does have a `_bss` data anchor at `0x140017AA0` (and `_data` at `0x140017000`), both inside the file-backed writable `.data` region; `_bss` is not an unresolved identity in the validator report. Separately, `[0x140017C00, 0x1400189C7]` is the `.data` region's writable, non-file-backed tail and contains zero-initialized globals. Examples among reported misses include `function_pointers_` at `0x140017F48`, `__WinRTOutOfMemoryExceptionCallback` at `0x140017EA8`, `GS_ExceptionRecord` at `0x140018010`, `GS_ContextRecord` at `0x1400180B0`, `internal_state` at `0x140018588`, `internal_pst` at `0x140018590`, `__piob` at `0x1400185A0`, `__pioinfo` at `0x1400185B0`, `_nstream` at `0x140018598`, `_nhandle` at `0x1400189B0`, and `app_type` at `0x1400189B4`. These are zero-fill storage candidates handled by the `.data` work, not `.bss`-section errors.

### PDATA Functions Without Original Public Names

The linker report does not list these as unresolved functions because `asm/pdata.asm` substitutes original raw RVA bytes for the `BeginAddress`. However, the SQLite function rows are analyzed and each body exists in generated `.asm`; the generated `PUBLIC` symbol is a hash/local name, not the original address identity. Raw RVA entries silently retain old layout assumptions and can point at the wrong function after the linker lays out the rebuilt `.text` differently. All these functions are in executable, file-backed `.text`:

| Original function start | SQLite function name/category | Generated assembly `PUBLIC` |
|---:|---|---|
| `0x14000266C` | `value` | `recode_masm_57E457F88875740F` |
| `0x140002B90` | guarded-call lambda | `recode_masm_F841F85AFC70FA7B` |
| `0x140002BD0` | guarded-call lambda | `recode_masm_DF402F19A530D9BD` |
| `0x140002F60` | guarded-call lambda | `recode_masm_0BFB21D1652EA47F` |
| `0x14000300C` | guarded-call lambda | `recode_masm_6A51D5487014F55A` |
| `0x140003288` | guarded-call lambda | `recode_masm_50434710ED2A6F50` |
| `0x1400032D0` | `get_sigabrt_handler_` | `?__recode_local_function_ram_1400032d0@@YAXXZ` |
| `0x140003E08` | guarded-call lambda | `recode_masm_54EC56B4F6373344` |
| `0x140005088` | guarded-call lambda | `recode_masm_F7F420D24FECF734` |
| `0x140005340` | `_set_new_handler` | `?__recode_local_function_ram_140005340@@YAXXZ` |
| `0x14000996C` | guarded-call lambda | `recode_masm_006B2AB0C0C433F0` |
| `0x140009A08` | guarded-call lambda | `recode_masm_D2927273CC9E4B58` |
| `0x14000A09C` | guarded-call lambda | `recode_masm_50DB9D80A6128037` |
| `0x14000AFB4` | guarded-call lambda | `recode_masm_722CD119A2DA2CBE` |

The remaining ordinary `.data`/`.rdata` misses are data objects rather than unprovided functions. Focused examples already evidenced in the markers include `engine_selector`, engine state/ticks, snapshot globals, CRT/locale/stdio tables, RTTI descriptors, PE directory objects, and runtime guard pointers. They are the main data-section fix's domain; do not interpret the PDATA raw-byte fallback as proof those functions have no generated body.

### Compact Correction

1. Keep a section-relative identity map for named data objects. In the existing section assembler, emit `PUBLIC` decorated labels at their exact original offsets into the original byte stream. For `.rdata` unwind symbols/directories, use aliases to the file-backed bytes; do not substitute one-byte zero arrays. For the 32-byte `.text` switch block, emit/retain the contiguous source bytes at its executable-section offset and alias the exact switch symbol there. For non-file-backed `.data`, emit bounded zero-initialized writable storage with the correct extent and identity. Reject unsupported extents rather than inventing stubs.
2. Have PDATA reference generated function-start and function-end labels with `IMAGEREL` relocations. Resolve the 14 analyzed functions above to their emitted `PUBLIC` aliases. Keep raw original RVA bytes only when the original code layout is deliberately preserved; otherwise report a precise unsupported mapping instead of silently baking stale addresses.
3. Keep metadata identities and their storage class explicit: original `.rdata` symbol aliases, linker-provided import-library symbols, and generated `.text` function aliases are different cases and should not be conflated by name-only heuristics.

## Problems and Resolutions

- Initial SQLite attempts failed before any database access because PowerShell/native argument quoting stripped nested quotes from the `python -c` source. A retry also pointed at `recode/.recode` instead of the actual sibling `%TEMP%\re-real-migration-0sZnkN\.recode` directory and returned `unable to open database file`. Rewrote the command with quote-safe Python literals and corrected the SQLite path; subsequent queries and `quick_check` succeeded read-only.
- A final attempt to pipe report lines through `rg` failed because `rg` is not on the PowerShell process `PATH`. No files or data changed; the report itself had already been read through the dedicated read tool, and the audit was completed using focused SQLite queries and marker-file inspection.
- Preliminary board arithmetic mistakenly added PDATA entry offsets to the wrong address base. I corrected it immediately: the `pdata.asm` rows at `0x140019174/0x140019180` use `switchdataD_140001234 + 0x105E/+0x1344`, which resolve to `.text` addresses `0x140002292/0x140002578`, not `.fptable` or `_RDATA` addresses. The reported symbol itself remains at `0x140001234`.

## Validation

- Read-only audit only. No build, launch, or project/database mutation was performed.
- Read `tasks/2026-11-26_00-57-38_migration_asm_build.md` without editing it; confirmed the build report's unresolved count and focused `Headers.asm`/`pdata.asm` external identities.
- Opened the projection with Python `sqlite3.connect('file:<path>?mode=ro', uri=True)` and set `PRAGMA query_only=ON`; checked `sqlite_master`, table columns, relevant `symbols`, `functions`, `memory_regions`, and `data_objects`, including `_data`/`_bss` anchors; `PRAGMA quick_check` returned `ok`.
- Final repeat command (run once, read-only, result `('ok',)`): `python -c "import os,sqlite3; p=os.path.join(os.environ['TEMP'],'re-real-migration-0sZnkN','.recode','runtime','projection.sqlite').replace(chr(92),'/'); c=sqlite3.connect('file:'+p+'?mode=ro',uri=True); c.execute('PRAGMA query_only=ON'); print(c.execute('PRAGMA quick_check').fetchone())"`.
- Inspected generated baseline markers using focused `read`, `glob`, and `grep` calls: `asm/pdata.asm`, `asm/Headers.asm`, `asm/rdata.asm`, `asm/_RDATA.asm`, `asm/fptable.asm`, `globals/rdata/_global/default.cpp`, `globals/data/_global/default.cpp`, `globals/text/switchD/n_1400011f9/default.cpp`, `globals/text/switchD/n_1400011f9/default.asm`, `globals/text/guard/default.cpp`, and the 14 PDATA-referenced generated function `.asm` files.
- Reviewed `git status --short` at the end. The validator-owned task report and concurrent implementation/validation changes were present; this audit did not modify them. The only audit-owned change is the new task report.
- Failed inspection commands (each failure was immediate, estimated under one second): two `python -c` attempts with Python quote errors; one symbol-query command rejected by PowerShell parsing; one SQLite attempt using the mistaken `recode/.recode` path; and one `rg ... | python -c ...` pipeline because `rg` was unavailable in PowerShell. Corrected database queries succeeded; no build/test was run because it would violate the requested read-only/no-launch boundary.

## Performance and Process Reflection

- Total wall-clock duration: 19 minutes (01:19:45-01:38:45 UTC).
- Estimated time: 14 minutes investigation, 4 minutes 20 seconds report writing/review, and 40 seconds final validation/coordination. No build or test duration applies; waiting/build time was zero.
- Fourteen distinct Python/SQLite schema, symbol, section, data-object, and function query invocations succeeded. `PRAGMA quick_check` ran twice and passed both times. No build/test was intentionally run because the user explicitly prohibited building or launching.
- Five early quoting/path/tool-discovery retries consumed under 5 seconds total (estimate); no dependency setup, build wait, disk output, or process lock was incurred.
- No agents/worktrees were started by this auditor. The shared task has concurrent implementation and validation changes; they were left untouched. The validator-owned report showed concurrent activity and was not edited.
- The focused baseline inspection was materially faster and safer than relaunching/rebuilding. A preflight check of the exact sibling `.recode` path plus a tiny quote-safe Python/SQLite probe would have avoided the initial quoting/path retries. Keeping section symbols, marker files, and PDATA function aliases in one query/exportable evidence sheet would further reduce manual cross-referencing.

## Final Outcome

- Confirmed that `_xdata`, all 12 `xdatasym*` names, `_edata`, `_load_config_used`, `__IMPORT_DESCRIPTOR_KERNEL32`, and CRT range markers are backed by file-backed read-only `.rdata` and should be addressed by exact section labels/aliases in the `.rdata` assembly path. Their precise source addresses are in the focused map above.
- Identified the missing `switchdataD_140001234` as a 32-byte table embedded at `0x140001234` in executable `.text`; current C++ emits only a one-word marker and the ASM companion emits no table. This is the remaining focused link-time identity outside `.data`/`.rdata`.
- Identified 14 `.pdata` raw-RVA function entries whose functions have analyzed rows and generated bodies but do not export their original identities. They do not fail linking today, but leave stale-layout/unrelocated unwind metadata; PDATA needs generated function-label relocations.
- Found no `.bss` region; `_bss` is a file-backed anchor at `0x140017AA0` inside `.data`, not an unresolved identity. BSS-like globals live in the writable, non-file-backed tail of `.data` and must be treated as zero-fill storage, distinct from copied initialized bytes.
- Proposed a compact section-relative alias/storage map plus PDATA start/end relocation mapping. No code, generated baseline data, SQLite contents, or validator-owned report was changed. No build or launch was run.
