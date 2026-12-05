# CourierShift Fix Marker Inventory

## Task Statement

Audit all CourierShift `.asm` files for the inline fix marker used during runtime diagnosis, enumerate every matching filename, and update the detailed runtime fix catalog with the complete list. Search both the project materialized sources and the dedicated `build/courier_shift_fixes` mirror, include `.inc` markers too, and identify any marked source artifact without a mirrored copy. Preserve the existing report's cause-grouped explanation and add a complete filename appendix.

## Execution Timeline

- 2026-12-05 01:07 UTC — Created this task report and began marker inventory.
- 2026-12-05 01:08 UTC — Searched the entire project `recode` tree and the entire mirror using exact marker `COURIERSHIFT_FIX`; the searches found 504 and 506 marked ASM/INC files, respectively.
- 2026-12-05 01:09 UTC — Added a 504-path appendix to the detailed cause-grouped report. The fix mirror includes root-level artifacts plus nested callback-global-resolution and shared-tail snapshots; the earlier report's representative-only list was not enough, so the appendix now enumerates the complete source-path set.

## Implementation Details

Updated [CourierShift Runtime Fix Catalog](2026-12-05_01-02-31_courier-shift-runtime-fix-catalog.md) with an exhaustive appendix of source `.asm`/`.inc` paths containing `COURIERSHIFT_FIX`. The report retains cause-level explanation and clearly separates the diagnostic title change from correctness repairs. No game artifact or materializer source was edited.

## Problems and Resolutions

The first audit report listed representative artifacts, not every marked file. Recursive marker search showed many additional call sites, chiefly callback-global replacements in generated function artifacts. Replaced that incomplete inventory with a complete path appendix. The mirror contains 506 matches versus 504 in the project source tree because it includes nested snapshots; the report explains the two roots and the mapping convention.

## Validation

- `rg -l 'COURIERSHIFT_FIX' C:\RE\projects\courier-shift\recode -g '*.asm' -g '*.inc'` — 504 paths.
- `rg -l 'COURIERSHIFT_FIX' C:\RE\re\build\courier_shift_fixes -g '*.asm' -g '*.inc'` — 506 paths.
- Generated the appendix directly from the source search results and counted the emitted list: 504 entries.
- No build or runtime test was run because this task only audited existing comments and updated documentation.

## Performance and Process Reflection

Elapsed time was approximately 4 minutes from 01:07 to 01:11 UTC. Two recursive searches completed in under one second; the initial terminal output was too large because it printed every filename, so later output was captured directly into the Markdown appendix instead. One PowerShell aggregate command failed on a variable interpolation syntax error and made no changes. No build/test reruns were appropriate. A better workflow is to capture recursive search paths directly to a report file and emit only counts to the console.

## Final Outcome

The detailed report now includes every marked source `.asm`/`.inc` path found under the project `recode` directory, plus counts and mapping notes for the fix mirror. The materializer remains unchanged.
