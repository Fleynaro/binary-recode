# CourierShift Fix Cause Grouping Review

## Task Statement

Re-analyze all CourierShift `.asm` and `.inc` artifacts marked with `COURIERSHIFT_FIX`. Replace the flat filename appendix in the existing detailed report with a cause-based breakdown that explains the distinct failure mechanisms and groups every marked file under the relevant cause. For callback-table fixes, group files by the exact callback slot(s) they reference. Treat the runtime-fix log and fix mirror as evidence, avoid assuming repeated comment markers mean separate bugs, and clearly distinguish confirmed root causes, supporting context snapshots, and diagnostic-only edits.

## Execution Timeline

- 2026-12-05 01:08 UTC — Started the cause-based re-analysis and created this report.
- 2026-12-05 01:09 UTC — Parsed all 504 marked source files. Classified 486 callback-reference artifacts, 11 relocated-dispatch artifacts, 2 byte-lookup artifacts, and one artifact each for output-section rebasing, SIMD alignment, shared tail entry, PE TLS registration, and diagnostic title.
- 2026-12-05 01:10 UTC — Replaced the flat filename appendix in the runtime catalog with cause-grouped exhaustive file lists. Callback artifacts are grouped by their exact target slots; multi-slot files appear in each applicable slot group.

## Implementation Details

Updated [CourierShift Runtime Fix Catalog](2026-12-05_01-02-31_courier-shift-runtime-fix-catalog.md). The revised appendix explains each cause, its materializer lesson, and names every marked path. It separates root correctness fixes from the title-only diagnostic edit and warns that intermediate crash hypotheses were not proven fixes. No game artifact or materializer source changed.

## Problems and Resolutions

The previous report's appendix was a flat list, despite the cause-based narrative. It also left the large callback-global family represented only by examples. Replaced that section with exhaustive cause-grouped lists. The callback slot counts overlap because some function bodies call more than one slot; the report explains this rather than summing those counts as unique functions.

## Validation

- Exact marker: `COURIERSHIFT_FIX`.
- Project scan: `rg -l 'COURIERSHIFT_FIX' C:\RE\projects\courier-shift\recode -g '*.asm' -g '*.inc'` — 504 paths.
- Fix-mirror scan: `rg -l 'COURIERSHIFT_FIX' C:\RE\re\build\courier_shift_fixes -g '*.asm' -g '*.inc'` — 506 paths.
- Group counts cover all 504 project paths: 486 callback/global-reference, 11 dispatch/jump-table, 2 indexed lookup-data, and 5 single-file causes (global output-section rebasing, SIMD alignment, shared tail, TLS, diagnostic title).
- Callback subgroups are by exact target slots `0x14028F948`, `0x14028F950`, `0x14028F958`, `0x14028F960`, and `0x14028F968`; a file can be in multiple slot subgroups.
- No build or runtime test was run because this task analyzed existing annotated artifacts and revised documentation only.

## Performance and Process Reflection

Elapsed wall time was about 2 minutes 15 seconds (01:08:43–01:10:58 UTC). The marker search and categorization completed in under two seconds; reading oversized recursive output was avoided by collecting grouped paths directly into the Markdown file. One initial category heuristic placed the byte-dispatch map with jump tables; the final grouping separated `FUN_14003D210.asm` and `FUN_140060F70.asm` into indexed lookup data. No test/build time was spent. Maintaining a structured fix index with machine-readable cause and source path would make a future audit faster and less heuristic.

## Final Outcome

The detailed report is now cause-organized and includes every marker-bearing source path under a causal group, rather than a standalone flat file list. The report remains a handoff for a later general MASM-materializer implementation; no materializer fix was attempted here.
