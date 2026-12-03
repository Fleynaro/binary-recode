# Courier Shift Undefined-Function Comparison

## Task Statement

Run the `dev:extension:courier_shift` profile in a fresh project folder and allow its migration to finish (the expected migration duration is about one minute). Then rerun analysis with only the Undefined Functions analyzer. The resulting ReCode project is expected to contain 288 undefined functions. For every such function, compare against the currently open Courier Shift program in Ghidra using Ghidra MCP: determine whether Ghidra has an undefined function with the same entry address and identical body ranges. Create an English Markdown report documenting every discrepancy.

## Execution Timeline

- 2026-12-03 20:37:58 UTC: Started the task and created its goal and execution report.

## Implementation Details

See the completed execution addendum below.

## Problems and Resolutions

See the completed execution addendum below.

## Validation

See the completed execution addendum below.

## Performance and Process Reflection

See the completed execution addendum below.

## Final Outcome

See the completed execution addendum below.

## Final Execution Addendum

### Execution Timeline

- Used a fresh destination at `C:\RE\projects\courier-shift-undefined-compare-20261204`; the existing courier-shift project was left untouched.
- Built frontend (35.6 s total, including one 5.6 s completion wait after the first 30 s), reused the backend build (3.9 s), and prepared the extension package (8.2 s).
- Launched the equivalent of `dev:extension:courier_shift` with `C:\Users\Fleynaro\CourierShift.exe.gzf` (13,605,028 bytes), waited 60 seconds for migration, then verified the projection.
- Submitted only `undefined-function-coverage` with default settings. Task #605 completed and yielded 288 undefined ReCode functions out of 6,041 total.
- Replaced the initial FunctionManager-only comparison after the user's correction with the Ghidra source-level recognition API and tested all 288 addresses read-only.

### Implementation Details

No product source was changed. The Ghidra implementation is `GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/util/UndefinedFunction.java`. `UndefinedFunction.findFunction(Program, Address, TaskMonitor)` first calls `findFunctionUsingSimpleBlockModel`, then falls back to `findFunctionUsingIsolatedBlockModel`. The simple path walks predecessor blocks (excluding call and indirect edges) and returns a transient object at the selected block's first start address. The isolated path returns a transient object at its containing code block's first start. The constructor initializes its body to `new AddressSet(entry)`; the find methods do not calculate complete CFG body ranges.

Ghidra's decompiler calls this API when there is no FunctionManager function containing the cursor, then checks whether a real FunctionManager function exists at the recognized entry: `GHIDRA_SOURCE_DIR/Ghidra/Features/Decompiler/src/main/java/ghidra/app/decompiler/component/DecompileRunnable.java`.

The Ghidra MCP script called `UndefinedFunction.findFunction(...)` directly and made no changes to the open program. Results: 288/288 recognized, 288/288 exact entry matches, no nulls, no redirects, and no ordinary FunctionManager function at a recognized entry. The returned transient objects initially expose only their entry as body. For full ranges, each transient function was then decompiled with Ghidra's `DecompInterface`, and the decompiler's `HighFunction.getFunction().getBody()` was compared with ReCode's persisted body ranges.

ReCode body ranges were read from current function event fields `body_range.N.start/end`. Ghidra decompilation completed for 288/288 candidates. The recovered bodies match exactly for 266/288; 22 differ. Every mismatch is one of the small functions at 0x140001200 through 0x1400014A0: Ghidra includes the additional shared range 0x140146270–0x14014629F, while ReCode omits it. The entry address matches for all 288.

### Problems and Resolutions

- The initial FunctionManager lookup was invalid for transient undefined functions. After the user's correction, source inspection identified and used `UndefinedFunction.findFunction`; the earlier lookup is not used as evidence.
- The first inline Java probe used an invalid `AddressSpace.getAddress` overload. Replaced with `getAddress(Long.parseUnsignedLong(raw, 16), false)`; subsequent scripts completed.
- Ghidra MCP printed existing `GzfMigrationOracle.java` compilation and OSGi bundle diagnostics, but the inline scripts completed successfully.
- An early read-only SQL probe used incorrect projection table/column names and was corrected. A high-concurrency projection query briefly returned HTTP 503; retry at concurrency four passed with no errors.

### Validation

- `pnpm build:frontend` — passed, 35.6 s (existing Vite chunk-size notice).
- `pnpm build:real-backend` — passed by reusing existing build, 3.9 s.
- `node tools/package-extension.mjs --prepare-only --real-backend` — passed, 8.2 s.
- `node tools/launch-real-extension.mjs --migration --source "C:\Users\Fleynaro\CourierShift.exe.gzf" --project-dir "C:\RE\projects\courier-shift-undefined-compare-20261204"` — exited successfully and started the isolated extension host.
- Migration wait was 60 s; migrated projection was verified ready.
- Analysis RPC `analysis/start`, analyzerIds `["undefined-function-coverage"]`, empty settings; task #605 completed, 288 undefined rows.
- Binary identity: both input and open Ghidra executable were 2,865,664 bytes, SHA-256 `bdcb8508158d3df08e1ce146c99c8055e3a8b99357df579241b686687adbbf50`.
- Ghidra MCP recognition script: 288 recognized, exact entry 288, misses 0, redirects 0, manager functions at recognized entry 0. Body probe: all 288 returned body size 1.
- Ghidra decompiler CFG body comparison: 288/288 decompiled, 266 exact body matches, 22 body mismatches; see the corrected full audit below.
- No product tests were added or run; this was a profile execution and cross-tool audit.

### Performance and Process Reflection

Total wall-clock duration was 29 min 42 s (2026-12-03 20:37:58–21:07:40 UTC). Measured frontend/build/package durations: 35.6 s, 3.9 s, and 8.2 s; migration wait 60 s; Ghidra recognition/body probes 3.6 s and 4.0 s; CFG body probes 3.3 s (single candidate) and 6.9 s plus 5.8 s (288 candidates); bounded projection event reads 3.6 s at concurrency four. The frontend command needed one completion wait after its 30 s initial wait. Two Ghidra script compile retries fixed an address overload and missing `HighFunction` import. A high-concurrency query caused a 503; limiting concurrency to four resolved it. No parallel agents or worktree conflicts were used. Time was mainly environment setup, migration readiness, and establishing the correct Ghidra transient-object and decompiler CFG behavior.

### Final Outcome

The fresh migration and single-analyzer rerun succeeded and produced the expected 288 ReCode undefined functions. Ghidra's canonical recognizer returned every entry at the same address. Decompiling those transient results exposed complete CFG-derived bodies: 266 matched ReCode exactly; 22 differ by a shared additional Ghidra range, detailed below.

### Initial Raw-Object Probe (Superseded by the CFG Audit Below)

| Entry | ReCode function | ReCode body ranges | Ghidra recognized entry | Ghidra transient body |
|---|---|---|---|---|
| 0x140001170 | `FUN_140001170` | `0x140001170–0x1400011A0` | 0x140001170 | entry-only placeholder |
| 0x1400011E0 | `FUN_1400011e0` | `0x1400011E0–0x1400011F0`, `0x140146270–0x14014629F` | 0x1400011E0 | entry-only placeholder |
| 0x140001200 | `FUN_140001200` | `0x140001200–0x140001210` | 0x140001200 | entry-only placeholder |
| 0x140001220 | `FUN_140001220` | `0x140001220–0x140001230` | 0x140001220 | entry-only placeholder |
| 0x140001240 | `FUN_140001240` | `0x140001240–0x140001250` | 0x140001240 | entry-only placeholder |
| 0x140001260 | `FUN_140001260` | `0x140001260–0x140001270` | 0x140001260 | entry-only placeholder |
| 0x140001280 | `FUN_140001280` | `0x140001280–0x140001290` | 0x140001280 | entry-only placeholder |
| 0x1400012A0 | `FUN_1400012a0` | `0x1400012A0–0x1400012B0` | 0x1400012A0 | entry-only placeholder |
| 0x1400012C0 | `FUN_1400012c0` | `0x1400012C0–0x1400012D0` | 0x1400012C0 | entry-only placeholder |
| 0x1400012E0 | `FUN_1400012e0` | `0x1400012E0–0x1400012F0` | 0x1400012E0 | entry-only placeholder |
| 0x140001300 | `FUN_140001300` | `0x140001300–0x140001310` | 0x140001300 | entry-only placeholder |
| 0x140001320 | `FUN_140001320` | `0x140001320–0x140001330` | 0x140001320 | entry-only placeholder |
| 0x140001340 | `FUN_140001340` | `0x140001340–0x140001350` | 0x140001340 | entry-only placeholder |
| 0x140001360 | `FUN_140001360` | `0x140001360–0x140001370` | 0x140001360 | entry-only placeholder |
| 0x140001380 | `FUN_140001380` | `0x140001380–0x140001390` | 0x140001380 | entry-only placeholder |
| 0x1400013A0 | `FUN_1400013a0` | `0x1400013A0–0x1400013B0` | 0x1400013A0 | entry-only placeholder |
| 0x1400013C0 | `FUN_1400013c0` | `0x1400013C0–0x1400013D0` | 0x1400013C0 | entry-only placeholder |
| 0x1400013E0 | `FUN_1400013e0` | `0x1400013E0–0x1400013F0` | 0x1400013E0 | entry-only placeholder |
| 0x140001400 | `FUN_140001400` | `0x140001400–0x140001410` | 0x140001400 | entry-only placeholder |
| 0x140001420 | `FUN_140001420` | `0x140001420–0x140001430` | 0x140001420 | entry-only placeholder |
| 0x140001440 | `FUN_140001440` | `0x140001440–0x140001450` | 0x140001440 | entry-only placeholder |
| 0x140001460 | `FUN_140001460` | `0x140001460–0x140001470` | 0x140001460 | entry-only placeholder |
| 0x140001480 | `FUN_140001480` | `0x140001480–0x140001490` | 0x140001480 | entry-only placeholder |
| 0x1400014A0 | `FUN_1400014a0` | `0x1400014A0–0x1400014B0` | 0x1400014A0 | entry-only placeholder |
| 0x140001610 | `FUN_140001610` | `0x140001610–0x14000161B` | 0x140001610 | entry-only placeholder |
| 0x1400016B0 | `FUN_1400016b0` | `0x1400016B0–0x140001720` | 0x1400016B0 | entry-only placeholder |
| 0x140001760 | `FUN_140001760` | `0x140001760–0x1400017F9` | 0x140001760 | entry-only placeholder |
| 0x140001800 | `FUN_140001800` | `0x140001800–0x140001815` | 0x140001800 | entry-only placeholder |
| 0x140001820 | `FUN_140001820` | `0x140001820–0x14000182B` | 0x140001820 | entry-only placeholder |
| 0x140001830 | `FUN_140001830` | `0x140001830–0x1400018A0` | 0x140001830 | entry-only placeholder |
| 0x1400018B0 | `FUN_1400018b0` | `0x1400018B0–0x1400018CD` | 0x1400018B0 | entry-only placeholder |
| 0x1400018F0 | `FUN_1400018f0` | `0x1400018F0–0x1400018FB` | 0x1400018F0 | entry-only placeholder |
| 0x1400018FC | `FUN_1400018fc` | `0x1400018FC–0x140001907` | 0x1400018FC | entry-only placeholder |
| 0x140001928 | `FUN_140001928` | `0x140001928–0x140001933` | 0x140001928 | entry-only placeholder |
| 0x140084D20 | `FUN_140084d20` | `0x140084D20–0x140084D27` | 0x140084D20 | entry-only placeholder |
| 0x1400BFDC7 | `FUN_1400bfdc7` | `0x1400BFDC7–0x1400BFDC7` | 0x1400BFDC7 | entry-only placeholder |
| 0x1400F7E30 | `FUN_1400f7e30` | `0x1400F7E30–0x1400F7E39` | 0x1400F7E30 | entry-only placeholder |
| 0x1400F7FF0 | `FUN_1400f7ff0` | `0x1400F7FF0–0x1400F7FFA` | 0x1400F7FF0 | entry-only placeholder |
| 0x1400F80C0 | `FUN_1400f80c0` | `0x1400F80C0–0x1400F80D1` | 0x1400F80C0 | entry-only placeholder |
| 0x1400F8160 | `FUN_1400f8160` | `0x1400F8160–0x1400F816A` | 0x1400F8160 | entry-only placeholder |
| 0x1400F8460 | `FUN_1400f8460` | `0x1400F8460–0x1400F846A` | 0x1400F8460 | entry-only placeholder |
| 0x1400F84D0 | `FUN_1400f84d0` | `0x1400F84D0–0x1400F84D7` | 0x1400F84D0 | entry-only placeholder |
| 0x1400F9610 | `FUN_1400f9610` | `0x1400F9610–0x1400F9628` | 0x1400F9610 | entry-only placeholder |
| 0x1400F9F60 | `FUN_1400f9f60` | `0x1400F9F60–0x1400F9F66` | 0x1400F9F60 | entry-only placeholder |
| 0x1400FA914 | `FUN_1400fa914` | `0x1400FA914–0x1400FA91C` | 0x1400FA914 | entry-only placeholder |
| 0x1400FAC00 | `FUN_1400fac00` | `0x1400FAC00–0x1400FAC0E`, `0x14015B4A0–0x14015B4C3` | 0x1400FAC00 | entry-only placeholder |
| 0x1400FC8D0 | `FUN_1400fc8d0` | `0x1400FC8D0–0x1400FC8D5` | 0x1400FC8D0 | entry-only placeholder |
| 0x1400FD550 | `FUN_1400fd550` | `0x1400FD550–0x1400FD554` | 0x1400FD550 | entry-only placeholder |
| 0x1400FD560 | `FUN_1400fd560` | `0x1400FD560–0x1400FD580` | 0x1400FD560 | entry-only placeholder |
| 0x1400FE110 | `FUN_1400fe110` | `0x1400FE110–0x1400FE178` | 0x1400FE110 | entry-only placeholder |
| 0x1400FFFE0 | `FUN_1400fffe0` | `0x1400FFFE0–0x1400FFFED` | 0x1400FFFE0 | entry-only placeholder |
| 0x1400FFFF0 | `FUN_1400ffff0` | `0x1400FFFF0–0x140100019` | 0x1400FFFF0 | entry-only placeholder |
| 0x140100020 | `FUN_140100020` | `0x140100020–0x140100027` | 0x140100020 | entry-only placeholder |
| 0x140102070 | `FUN_140102070` | `0x140102070–0x140102076` | 0x140102070 | entry-only placeholder |
| 0x140114B80 | `FUN_140114b80` | `0x140114B80–0x140114B8A` | 0x140114B80 | entry-only placeholder |
| 0x140117D20 | `FUN_140117d20` | `0x140117D20–0x140117D35` | 0x140117D20 | entry-only placeholder |
| 0x140117D40 | `FUN_140117d40` | `0x140117D40–0x140117D55` | 0x140117D40 | entry-only placeholder |
| 0x140117D60 | `FUN_140117d60` | `0x140117D60–0x140117D75` | 0x140117D60 | entry-only placeholder |
| 0x140117D80 | `FUN_140117d80` | `0x140117D80–0x140117D95` | 0x140117D80 | entry-only placeholder |
| 0x140117DA0 | `FUN_140117da0` | `0x140117DA0–0x140117DB5` | 0x140117DA0 | entry-only placeholder |
| 0x140117DC0 | `FUN_140117dc0` | `0x140117DC0–0x140117DD5` | 0x140117DC0 | entry-only placeholder |
| 0x140117DE0 | `FUN_140117de0` | `0x140117DE0–0x140117DF5` | 0x140117DE0 | entry-only placeholder |
| 0x140117E00 | `FUN_140117e00` | `0x140117E00–0x140117E15` | 0x140117E00 | entry-only placeholder |
| 0x140117E20 | `FUN_140117e20` | `0x140117E20–0x140117E35` | 0x140117E20 | entry-only placeholder |
| 0x140117E40 | `FUN_140117e40` | `0x140117E40–0x140117E55` | 0x140117E40 | entry-only placeholder |
| 0x140117E60 | `FUN_140117e60` | `0x140117E60–0x140117E75` | 0x140117E60 | entry-only placeholder |
| 0x140117E80 | `FUN_140117e80` | `0x140117E80–0x140117E95` | 0x140117E80 | entry-only placeholder |
| 0x140117EA0 | `FUN_140117ea0` | `0x140117EA0–0x140117EB5` | 0x140117EA0 | entry-only placeholder |
| 0x140117EC0 | `FUN_140117ec0` | `0x140117EC0–0x140117ED5` | 0x140117EC0 | entry-only placeholder |
| 0x140117EE0 | `FUN_140117ee0` | `0x140117EE0–0x140117EF5` | 0x140117EE0 | entry-only placeholder |
| 0x140117F00 | `FUN_140117f00` | `0x140117F00–0x140117F15` | 0x140117F00 | entry-only placeholder |
| 0x140117F20 | `FUN_140117f20` | `0x140117F20–0x140117F35` | 0x140117F20 | entry-only placeholder |
| 0x140117F40 | `FUN_140117f40` | `0x140117F40–0x140117F55` | 0x140117F40 | entry-only placeholder |
| 0x140117F60 | `FUN_140117f60` | `0x140117F60–0x140117F75` | 0x140117F60 | entry-only placeholder |
| 0x140117F80 | `FUN_140117f80` | `0x140117F80–0x140117F95` | 0x140117F80 | entry-only placeholder |
| 0x140117FA0 | `FUN_140117fa0` | `0x140117FA0–0x140117FB5` | 0x140117FA0 | entry-only placeholder |
| 0x140117FC0 | `FUN_140117fc0` | `0x140117FC0–0x140117FD5` | 0x140117FC0 | entry-only placeholder |
| 0x140117FE0 | `FUN_140117fe0` | `0x140117FE0–0x140117FF5` | 0x140117FE0 | entry-only placeholder |
| 0x140118000 | `FUN_140118000` | `0x140118000–0x140118015` | 0x140118000 | entry-only placeholder |
| 0x1401182F0 | `FUN_1401182f0` | `0x1401182F0–0x140118302` | 0x1401182F0 | entry-only placeholder |
| 0x140118B60 | `FUN_140118b60` | `0x140118B60–0x140118B72` | 0x140118B60 | entry-only placeholder |
| 0x140118BE0 | `FUN_140118be0` | `0x140118BE0–0x140118BE7` | 0x140118BE0 | entry-only placeholder |
| 0x140118BF0 | `FUN_140118bf0` | `0x140118BF0–0x140118BF7` | 0x140118BF0 | entry-only placeholder |
| 0x140118C00 | `FUN_140118c00` | `0x140118C00–0x140118C07` | 0x140118C00 | entry-only placeholder |
| 0x140118C10 | `FUN_140118c10` | `0x140118C10–0x140118C17` | 0x140118C10 | entry-only placeholder |
| 0x140118C20 | `FUN_140118c20` | `0x140118C20–0x140118C27` | 0x140118C20 | entry-only placeholder |
| 0x140118C30 | `FUN_140118c30` | `0x140118C30–0x140118C37` | 0x140118C30 | entry-only placeholder |
| 0x140118C40 | `FUN_140118c40` | `0x140118C40–0x140118C47` | 0x140118C40 | entry-only placeholder |
| 0x140118C50 | `FUN_140118c50` | `0x140118C50–0x140118C57` | 0x140118C50 | entry-only placeholder |
| 0x140118C60 | `FUN_140118c60` | `0x140118C60–0x140118C67` | 0x140118C60 | entry-only placeholder |
| 0x140118C70 | `FUN_140118c70` | `0x140118C70–0x140118C77` | 0x140118C70 | entry-only placeholder |
| 0x140118C80 | `FUN_140118c80` | `0x140118C80–0x140118C87` | 0x140118C80 | entry-only placeholder |
| 0x140118C90 | `FUN_140118c90` | `0x140118C90–0x140118C97` | 0x140118C90 | entry-only placeholder |
| 0x140118CA0 | `FUN_140118ca0` | `0x140118CA0–0x140118CA7` | 0x140118CA0 | entry-only placeholder |
| 0x140118CB0 | `FUN_140118cb0` | `0x140118CB0–0x140118CB7` | 0x140118CB0 | entry-only placeholder |
| 0x140118CC0 | `FUN_140118cc0` | `0x140118CC0–0x140118CC7` | 0x140118CC0 | entry-only placeholder |
| 0x140118CD0 | `FUN_140118cd0` | `0x140118CD0–0x140118CD7` | 0x140118CD0 | entry-only placeholder |
| 0x140118CE0 | `FUN_140118ce0` | `0x140118CE0–0x140118CE7` | 0x140118CE0 | entry-only placeholder |
| 0x140118CF0 | `FUN_140118cf0` | `0x140118CF0–0x140118CF7` | 0x140118CF0 | entry-only placeholder |
| 0x140118D00 | `FUN_140118d00` | `0x140118D00–0x140118D07` | 0x140118D00 | entry-only placeholder |
| 0x140118D10 | `FUN_140118d10` | `0x140118D10–0x140118D17` | 0x140118D10 | entry-only placeholder |
| 0x140118D20 | `FUN_140118d20` | `0x140118D20–0x140118D27` | 0x140118D20 | entry-only placeholder |
| 0x140118D30 | `FUN_140118d30` | `0x140118D30–0x140118D37` | 0x140118D30 | entry-only placeholder |
| 0x140118D40 | `FUN_140118d40` | `0x140118D40–0x140118D47` | 0x140118D40 | entry-only placeholder |
| 0x140118D50 | `FUN_140118d50` | `0x140118D50–0x140118D57` | 0x140118D50 | entry-only placeholder |
| 0x14011AF40 | `FUN_14011af40` | `0x14011AF40–0x14011AF46` | 0x14011AF40 | entry-only placeholder |
| 0x14011B000 | `FUN_14011b000` | `0x14011B000–0x14011B028` | 0x14011B000 | entry-only placeholder |
| 0x14011BCF0 | `FUN_14011bcf0` | `0x14011BCF0–0x14011BCFA` | 0x14011BCF0 | entry-only placeholder |
| 0x14011BE20 | `FUN_14011be20` | `0x14011BE20–0x14011BE2A` | 0x14011BE20 | entry-only placeholder |
| 0x14011C750 | `FUN_14011c750` | `0x14011C750–0x14011C75A` | 0x14011C750 | entry-only placeholder |
| 0x14011CC00 | `FUN_14011cc00` | `0x14011CC00–0x14011CC0D` | 0x14011CC00 | entry-only placeholder |
| 0x14011F230 | `FUN_14011f230` | `0x14011F230–0x14011F26C` | 0x14011F230 | entry-only placeholder |
| 0x14011F510 | `FUN_14011f510` | `0x14011F510–0x14011F516` | 0x14011F510 | entry-only placeholder |
| 0x1401212B0 | `FUN_1401212b0` | `0x1401212B0–0x1401212BD` | 0x1401212B0 | entry-only placeholder |
| 0x1401212C0 | `FUN_1401212c0` | `0x1401212C0–0x1401212EC` | 0x1401212C0 | entry-only placeholder |
| 0x1401212F0 | `FUN_1401212f0` | `0x1401212F0–0x1401212F7` | 0x1401212F0 | entry-only placeholder |
| 0x1401217E0 | `FUN_1401217e0` | `0x1401217E0–0x1401217EB` | 0x1401217E0 | entry-only placeholder |
| 0x1401217F0 | `FUN_1401217f0` | `0x1401217F0–0x1401217F7` | 0x1401217F0 | entry-only placeholder |
| 0x140122190 | `FUN_140122190` | `0x140122190–0x140122198` | 0x140122190 | entry-only placeholder |
| 0x140122C40 | `FUN_140122c40` | `0x140122C40–0x140122C4D` | 0x140122C40 | entry-only placeholder |
| 0x140122C50 | `FUN_140122c50` | `0x140122C50–0x140122C5D` | 0x140122C50 | entry-only placeholder |
| 0x140122C60 | `FUN_140122c60` | `0x140122C60–0x140122C67` | 0x140122C60 | entry-only placeholder |
| 0x140122C70 | `FUN_140122c70` | `0x140122C70–0x140122C77` | 0x140122C70 | entry-only placeholder |
| 0x140135870 | `FUN_140135870` | `0x140135870–0x1401358D0` | 0x140135870 | entry-only placeholder |
| 0x1401358E0 | `FUN_1401358e0` | `0x1401358E0–0x140135946` | 0x1401358E0 | entry-only placeholder |
| 0x140135950 | `FUN_140135950` | `0x140135950–0x1401359B0` | 0x140135950 | entry-only placeholder |
| 0x140137E90 | `FUN_140137e90` | `0x140137E90–0x140137E98` | 0x140137E90 | entry-only placeholder |
| 0x140137EA0 | `FUN_140137ea0` | `0x140137EA0–0x140137EAE` | 0x140137EA0 | entry-only placeholder |
| 0x140140280 | `FUN_140140280` | `0x140140280–0x140140284` | 0x140140280 | entry-only placeholder |
| 0x140140290 | `FUN_140140290` | `0x140140290–0x140140294` | 0x140140290 | entry-only placeholder |
| 0x1401402D0 | `FUN_1401402d0` | `0x1401402D0–0x1401402DA` | 0x1401402D0 | entry-only placeholder |
| 0x140144F60 | `FUN_140144f60` | `0x140144F60–0x140144F65` | 0x140144F60 | entry-only placeholder |
| 0x140144F70 | `FUN_140144f70` | `0x140144F70–0x140144F73` | 0x140144F70 | entry-only placeholder |
| 0x140145130 | `FUN_140145130` | `0x140145130–0x140145136` | 0x140145130 | entry-only placeholder |
| 0x1401451F0 | `FUN_1401451f0` | `0x1401451F0–0x14014520C` | 0x1401451F0 | entry-only placeholder |
| 0x140146E20 | `FUN_140146e20` | `0x140146E20–0x140146E26` | 0x140146E20 | entry-only placeholder |
| 0x140146EE0 | `FUN_140146ee0` | `0x140146EE0–0x140146F57` | 0x140146EE0 | entry-only placeholder |
| 0x140154240 | `FUN_140154240` | `0x140154240–0x140154252` | 0x140154240 | entry-only placeholder |
| 0x1401549D0 | `FUN_1401549d0` | `0x1401549D0–0x1401549DF` | 0x1401549D0 | entry-only placeholder |
| 0x140154D10 | `FUN_140154d10` | `0x140154D10–0x140154D1A` | 0x140154D10 | entry-only placeholder |
| 0x140154D20 | `FUN_140154d20` | `0x140154D20–0x140154D25` | 0x140154D20 | entry-only placeholder |
| 0x140154DF0 | `FUN_140154df0` | `0x140154DF0–0x140154E02` | 0x140154DF0 | entry-only placeholder |
| 0x140154E10 | `FUN_140154e10` | `0x140154E10–0x140154E16` | 0x140154E10 | entry-only placeholder |
| 0x140154ED0 | `FUN_140154ed0` | `0x140154ED0–0x140154EF5` | 0x140154ED0 | entry-only placeholder |
| 0x140157780 | `FUN_140157780` | `0x140157780–0x140157785` | 0x140157780 | entry-only placeholder |
| 0x140157790 | `FUN_140157790` | `0x140157790–0x1401577B1` | 0x140157790 | entry-only placeholder |
| 0x1401577C0 | `FUN_1401577c0` | `0x1401577C0–0x140157835` | 0x1401577C0 | entry-only placeholder |
| 0x140157840 | `FUN_140157840` | `0x140157840–0x140157846` | 0x140157840 | entry-only placeholder |
| 0x140157900 | `FUN_140157900` | `0x140157900–0x140157A08` | 0x140157900 | entry-only placeholder |
| 0x140157A80 | `FUN_140157a80` | `0x140157A80–0x140157AC8` | 0x140157A80 | entry-only placeholder |
| 0x140157C40 | `FUN_140157c40` | `0x140157C40–0x140157C85` | 0x140157C40 | entry-only placeholder |
| 0x140158D80 | `FUN_140158d80` | `0x140158D80–0x140158D85` | 0x140158D80 | entry-only placeholder |
| 0x140158D90 | `FUN_140158d90` | `0x140158D90–0x140158DA8` | 0x140158D90 | entry-only placeholder |
| 0x140158DB0 | `FUN_140158db0` | `0x140158DB0–0x140158DF3` | 0x140158DB0 | entry-only placeholder |
| 0x140158EC0 | `FUN_140158ec0` | `0x140158EC0–0x140158EC6` | 0x140158EC0 | entry-only placeholder |
| 0x140159040 | `FUN_140159040` | `0x140159040–0x1401590CA` | 0x140159040 | entry-only placeholder |
| 0x140159590 | `FUN_140159590` | `0x140159590–0x1401595AA` | 0x140159590 | entry-only placeholder |
| 0x140159620 | `FUN_140159620` | `0x140159620–0x140159679` | 0x140159620 | entry-only placeholder |
| 0x14015C240 | `FUN_14015c240` | `0x14015C240–0x14015C24D` | 0x14015C240 | entry-only placeholder |
| 0x14015C250 | `FUN_14015c250` | `0x14015C250–0x14015C257` | 0x14015C250 | entry-only placeholder |
| 0x14015C260 | `FUN_14015c260` | `0x14015C260–0x14015C27B` | 0x14015C260 | entry-only placeholder |
| 0x14015C280 | `FUN_14015c280` | `0x14015C280–0x14015C291` | 0x14015C280 | entry-only placeholder |
| 0x140161410 | `FUN_140161410` | `0x140161410–0x14016141B` | 0x140161410 | entry-only placeholder |
| 0x1401619B0 | `FUN_1401619b0` | `0x1401619B0–0x1401619BB` | 0x1401619B0 | entry-only placeholder |
| 0x14016A460 | `FUN_14016a460` | `0x14016A460–0x14016A49A` | 0x14016A460 | entry-only placeholder |
| 0x14016A4A0 | `FUN_14016a4a0` | `0x14016A4A0–0x14016A4A9` | 0x14016A4A0 | entry-only placeholder |
| 0x14016A5D0 | `FUN_14016a5d0` | `0x14016A5D0–0x14016A5E0` | 0x14016A5D0 | entry-only placeholder |
| 0x14016A7D0 | `FUN_14016a7d0` | `0x14016A7D0–0x14016A7D7` | 0x14016A7D0 | entry-only placeholder |
| 0x14016B7D0 | `FUN_14016b7d0` | `0x14016B7D0–0x14016B7D5` | 0x14016B7D0 | entry-only placeholder |
| 0x14016B7E0 | `FUN_14016b7e0` | `0x14016B7E0–0x14016B829` | 0x14016B7E0 | entry-only placeholder |
| 0x14016B830 | `FUN_14016b830` | `0x14016B830–0x14016B851` | 0x14016B830 | entry-only placeholder |
| 0x14016B860 | `FUN_14016b860` | `0x14016B860–0x14016B866` | 0x14016B860 | entry-only placeholder |
| 0x14016B920 | `FUN_14016b920` | `0x14016B920–0x14016B931` | 0x14016B920 | entry-only placeholder |
| 0x14016B940 | `FUN_14016b940` | `0x14016B940–0x14016B95B` | 0x14016B940 | entry-only placeholder |
| 0x14016B960 | `FUN_14016b960` | `0x14016B960–0x14016B9DA` | 0x14016B960 | entry-only placeholder |
| 0x14016B9E0 | `FUN_14016b9e0` | `0x14016B9E0–0x14016BA9A` | 0x14016B9E0 | entry-only placeholder |
| 0x14016BAA0 | `FUN_14016baa0` | `0x14016BAA0–0x14016BB15` | 0x14016BAA0 | entry-only placeholder |
| 0x14016BD80 | `FUN_14016bd80` | `0x14016BD80–0x14016BE14` | 0x14016BD80 | entry-only placeholder |
| 0x14016C280 | `FUN_14016c280` | `0x14016C280–0x14016C2F3` | 0x14016C280 | entry-only placeholder |
| 0x14016D0D0 | `FUN_14016d0d0` | `0x14016D0D0–0x14016D155` | 0x14016D0D0 | entry-only placeholder |
| 0x14016D590 | `FUN_14016d590` | `0x14016D590–0x14016D5A2` | 0x14016D590 | entry-only placeholder |
| 0x14016D5B0 | `FUN_14016d5b0` | `0x14016D5B0–0x14016D5C2` | 0x14016D5B0 | entry-only placeholder |
| 0x14016D5D0 | `FUN_14016d5d0` | `0x14016D5D0–0x14016D5D6` | 0x14016D5D0 | entry-only placeholder |
| 0x14016D690 | `FUN_14016d690` | `0x14016D690–0x14016D6A1` | 0x14016D690 | entry-only placeholder |
| 0x14016D900 | `FUN_14016d900` | `0x14016D900–0x14016D90E` | 0x14016D900 | entry-only placeholder |
| 0x14016D910 | `FUN_14016d910` | `0x14016D910–0x14016D9AE` | 0x14016D910 | entry-only placeholder |
| 0x140170240 | `FUN_140170240` | `0x140170240–0x14017024A` | 0x140170240 | entry-only placeholder |
| 0x140170250 | `FUN_140170250` | `0x140170250–0x140170255` | 0x140170250 | entry-only placeholder |
| 0x140170260 | `FUN_140170260` | `0x140170260–0x140170278` | 0x140170260 | entry-only placeholder |
| 0x140170280 | `FUN_140170280` | `0x140170280–0x1401702D7` | 0x140170280 | entry-only placeholder |
| 0x140170390 | `FUN_140170390` | `0x140170390–0x140170396` | 0x140170390 | entry-only placeholder |
| 0x140170450 | `FUN_140170450` | `0x140170450–0x140170513` | 0x140170450 | entry-only placeholder |
| 0x140170520 | `FUN_140170520` | `0x140170520–0x1401705AB` | 0x140170520 | entry-only placeholder |
| 0x140171A40 | `FUN_140171a40` | `0x140171A40–0x140171A6A` | 0x140171A40 | entry-only placeholder |
| 0x140171A70 | `FUN_140171a70` | `0x140171A70–0x140171A75` | 0x140171A70 | entry-only placeholder |
| 0x140171A80 | `FUN_140171a80` | `0x140171A80–0x140171A98` | 0x140171A80 | entry-only placeholder |
| 0x140171AA0 | `FUN_140171aa0` | `0x140171AA0–0x140171AEF` | 0x140171AA0 | entry-only placeholder |
| 0x140171D60 | `FUN_140171d60` | `0x140171D60–0x140171D66` | 0x140171D60 | entry-only placeholder |
| 0x140171E20 | `FUN_140171e20` | `0x140171E20–0x140171E31` | 0x140171E20 | entry-only placeholder |
| 0x140172E90 | `FUN_140172e90` | `0x140172E90–0x140172EC0` | 0x140172E90 | entry-only placeholder |
| 0x140179F60 | `FUN_140179f60` | `0x140179F60–0x140179F7D` | 0x140179F60 | entry-only placeholder |
| 0x140179F80 | `FUN_140179f80` | `0x140179F80–0x140179FF9` | 0x140179F80 | entry-only placeholder |
| 0x14017A000 | `FUN_14017a000` | `0x14017A000–0x14017A006` | 0x14017A000 | entry-only placeholder |
| 0x14017A650 | `FUN_14017a650` | `0x14017A650–0x14017A65B` | 0x14017A650 | entry-only placeholder |
| 0x14017CD20 | `FUN_14017cd20` | `0x14017CD20–0x14017CD2F` | 0x14017CD20 | entry-only placeholder |
| 0x14017CD90 | `FUN_14017cd90` | `0x14017CD90–0x14017CDAF` | 0x14017CD90 | entry-only placeholder |
| 0x140185290 | `FUN_140185290` | `0x140185290–0x140185298` | 0x140185290 | entry-only placeholder |
| 0x1401852A0 | `FUN_1401852a0` | `0x1401852A0–0x1401852B8` | 0x1401852A0 | entry-only placeholder |
| 0x1401852C0 | `FUN_1401852c0` | `0x1401852C0–0x140185327` | 0x1401852C0 | entry-only placeholder |
| 0x140185330 | `FUN_140185330` | `0x140185330–0x140185336` | 0x140185330 | entry-only placeholder |
| 0x140185790 | `FUN_140185790` | `0x140185790–0x1401857F7` | 0x140185790 | entry-only placeholder |
| 0x140185800 | `FUN_140185800` | `0x140185800–0x140185866` | 0x140185800 | entry-only placeholder |
| 0x140186D50 | `FUN_140186d50` | `0x140186D50–0x140186D58` | 0x140186D50 | entry-only placeholder |
| 0x1401975A0 | `FUN_1401975a0` | `0x1401975A0–0x1401975ED` | 0x1401975A0 | entry-only placeholder |
| 0x140197790 | `FUN_140197790` | `0x140197790–0x140197796` | 0x140197790 | entry-only placeholder |
| 0x140197850 | `FUN_140197850` | `0x140197850–0x14019789D` | 0x140197850 | entry-only placeholder |
| 0x1401978A0 | `FUN_1401978a0` | `0x1401978A0–0x1401978CA` | 0x1401978A0 | entry-only placeholder |
| 0x1401996F0 | `FUN_1401996f0` | `0x1401996F0–0x1401996FF` | 0x1401996F0 | entry-only placeholder |
| 0x140199850 | `FUN_140199850` | `0x140199850–0x14019986F` | 0x140199850 | entry-only placeholder |
| 0x14019BE70 | `FUN_14019be70` | `0x14019BE70–0x14019BE76` | 0x14019BE70 | entry-only placeholder |
| 0x14019BF30 | `FUN_14019bf30` | `0x14019BF30–0x14019BF41` | 0x14019BF30 | entry-only placeholder |
| 0x1401A4310 | `FUN_1401a4310` | `0x1401A4310–0x1401A4316` | 0x1401A4310 | entry-only placeholder |
| 0x1401A43D0 | `FUN_1401a43d0` | `0x1401A43D0–0x1401A43F9` | 0x1401A43D0 | entry-only placeholder |
| 0x1401A4DE0 | `FUN_1401a4de0` | `0x1401A4DE0–0x1401A4E15` | 0x1401A4DE0 | entry-only placeholder |
| 0x1401A4E20 | `FUN_1401a4e20` | `0x1401A4E20–0x1401A4E26` | 0x1401A4E20 | entry-only placeholder |
| 0x1401A5120 | `FUN_1401a5120` | `0x1401A5120–0x1401A5126` | 0x1401A5120 | entry-only placeholder |
| 0x1401A79F0 | `FUN_1401a79f0` | `0x1401A79F0–0x1401A7A54` | 0x1401A79F0 | entry-only placeholder |
| 0x1401A96D0 | `FUN_1401a96d0` | `0x1401A96D0–0x1401A96D6` | 0x1401A96D0 | entry-only placeholder |
| 0x1401A9790 | `FUN_1401a9790` | `0x1401A9790–0x1401A97D2` | 0x1401A9790 | entry-only placeholder |
| 0x1401A97E0 | `FUN_1401a97e0` | `0x1401A97E0–0x1401A9810` | 0x1401A97E0 | entry-only placeholder |
| 0x1401A9820 | `FUN_1401a9820` | `0x1401A9820–0x1401A9846` | 0x1401A9820 | entry-only placeholder |
| 0x1401A99C0 | `FUN_1401a99c0` | `0x1401A99C0–0x1401A99C4` | 0x1401A99C0 | entry-only placeholder |
| 0x1401A9BE0 | `FUN_1401a9be0` | `0x1401A9BE0–0x1401A9BF3` | 0x1401A9BE0 | entry-only placeholder |
| 0x1401A9F70 | `FUN_1401a9f70` | `0x1401A9F70–0x1401A9F86` | 0x1401A9F70 | entry-only placeholder |
| 0x1401AE250 | `FUN_1401ae250` | `0x1401AE250–0x1401AE256` | 0x1401AE250 | entry-only placeholder |
| 0x1401AE310 | `FUN_1401ae310` | `0x1401AE310–0x1401AE315` | 0x1401AE310 | entry-only placeholder |
| 0x1401AE320 | `FUN_1401ae320` | `0x1401AE320–0x1401AE434` | 0x1401AE320 | entry-only placeholder |
| 0x1401B4C10 | `FUN_1401b4c10` | `0x1401B4C10–0x1401B4C16` | 0x1401B4C10 | entry-only placeholder |
| 0x1401B4CD0 | `FUN_1401b4cd0` | `0x1401B4CD0–0x1401B4CD5` | 0x1401B4CD0 | entry-only placeholder |
| 0x1401B4CE0 | `FUN_1401b4ce0` | `0x1401B4CE0–0x1401B4D48` | 0x1401B4CE0 | entry-only placeholder |
| 0x1401B8550 | `FUN_1401b8550` | `0x1401B8550–0x1401B8556` | 0x1401B8550 | entry-only placeholder |
| 0x1401B8610 | `FUN_1401b8610` | `0x1401B8610–0x1401B8615` | 0x1401B8610 | entry-only placeholder |
| 0x1401B8620 | `FUN_1401b8620` | `0x1401B8620–0x1401B86A4` | 0x1401B8620 | entry-only placeholder |
| 0x1401BACC0 | `FUN_1401bacc0` | `0x1401BACC0–0x1401BACC6` | 0x1401BACC0 | entry-only placeholder |
| 0x1401BAD80 | `FUN_1401bad80` | `0x1401BAD80–0x1401BAD85` | 0x1401BAD80 | entry-only placeholder |
| 0x1401BAD90 | `FUN_1401bad90` | `0x1401BAD90–0x1401BAD9E` | 0x1401BAD90 | entry-only placeholder |
| 0x1401BAF90 | `FUN_1401baf90` | `0x1401BAF90–0x1401BAF94` | 0x1401BAF90 | entry-only placeholder |
| 0x1401BB0E0 | `FUN_1401bb0e0` | `0x1401BB0E0–0x1401BB1D8` | 0x1401BB0E0 | entry-only placeholder |
| 0x1401BD0F0 | `FUN_1401bd0f0` | `0x1401BD0F0–0x1401BD0F6` | 0x1401BD0F0 | entry-only placeholder |
| 0x1401BD250 | `FUN_1401bd250` | `0x1401BD250–0x1401BD2C2` | 0x1401BD250 | entry-only placeholder |
| 0x1401BFDB0 | `FUN_1401bfdb0` | `0x1401BFDB0–0x1401BFDB6` | 0x1401BFDB0 | entry-only placeholder |
| 0x1401BFE70 | `FUN_1401bfe70` | `0x1401BFE70–0x1401BFEB9` | 0x1401BFE70 | entry-only placeholder |
| 0x1401C0AB0 | `FUN_1401c0ab0` | `0x1401C0AB0–0x1401C0B88` | 0x1401C0AB0 | entry-only placeholder |
| 0x1401C1990 | `FUN_1401c1990` | `0x1401C1990–0x1401C1996` | 0x1401C1990 | entry-only placeholder |
| 0x1401C1A50 | `FUN_1401c1a50` | `0x1401C1A50–0x1401C1A55` | 0x1401C1A50 | entry-only placeholder |
| 0x1401C1A60 | `FUN_1401c1a60` | `0x1401C1A60–0x1401C1A94` | 0x1401C1A60 | entry-only placeholder |
| 0x1401C3FF0 | `FUN_1401c3ff0` | `0x1401C3FF0–0x1401C3FFA` | 0x1401C3FF0 | entry-only placeholder |
| 0x1401C4000 | `FUN_1401c4000` | `0x1401C4000–0x1401C4022` | 0x1401C4000 | entry-only placeholder |
| 0x1401C4030 | `FUN_1401c4030` | `0x1401C4030–0x1401C405E` | 0x1401C4030 | entry-only placeholder |
| 0x1401C4060 | `FUN_1401c4060` | `0x1401C4060–0x1401C4066` | 0x1401C4060 | entry-only placeholder |
| 0x1401C4120 | `FUN_1401c4120` | `0x1401C4120–0x1401C4125` | 0x1401C4120 | entry-only placeholder |
| 0x1401C4130 | `FUN_1401c4130` | `0x1401C4130–0x1401C4179` | 0x1401C4130 | entry-only placeholder |
| 0x1401C4230 | `FUN_1401c4230` | `0x1401C4230–0x1401C42BA` | 0x1401C4230 | entry-only placeholder |
| 0x1401C4D30 | `FUN_1401c4d30` | `0x1401C4D30–0x1401C4D34` | 0x1401C4D30 | entry-only placeholder |
| 0x1401C6830 | `FUN_1401c6830` | `0x1401C6830–0x1401C6863` | 0x1401C6830 | entry-only placeholder |
| 0x1401C6B40 | `FUN_1401c6b40` | `0x1401C6B40–0x1401C6B46` | 0x1401C6B40 | entry-only placeholder |
| 0x1401C7930 | `FUN_1401c7930` | `0x1401C7930–0x1401C7936` | 0x1401C7930 | entry-only placeholder |
| 0x1401C7940 | `FUN_1401c7940` | `0x1401C7940–0x1401C7946` | 0x1401C7940 | entry-only placeholder |
| 0x1401C9120 | `FUN_1401c9120` | `0x1401C9120–0x1401C9126` | 0x1401C9120 | entry-only placeholder |
| 0x1401CB070 | `FUN_1401cb070` | `0x1401CB070–0x1401CB076` | 0x1401CB070 | entry-only placeholder |
| 0x1401CB130 | `FUN_1401cb130` | `0x1401CB130–0x1401CB135` | 0x1401CB130 | entry-only placeholder |
| 0x1401CB140 | `FUN_1401cb140` | `0x1401CB140–0x1401CB149` | 0x1401CB140 | entry-only placeholder |
| 0x1401CBCC0 | `FUN_1401cbcc0` | `0x1401CBCC0–0x1401CBD38` | 0x1401CBCC0 | entry-only placeholder |
| 0x1401CC730 | `FUN_1401cc730` | `0x1401CC730–0x1401CC736` | 0x1401CC730 | entry-only placeholder |
| 0x1401CC7F0 | `FUN_1401cc7f0` | `0x1401CC7F0–0x1401CC7F5` | 0x1401CC7F0 | entry-only placeholder |
| 0x1401CD1D0 | `FUN_1401cd1d0` | `0x1401CD1D0–0x1401CD21D` | 0x1401CD1D0 | entry-only placeholder |
| 0x1401CE090 | `FUN_1401ce090` | `0x1401CE090–0x1401CE096` | 0x1401CE090 | entry-only placeholder |
| 0x1401CE150 | `FUN_1401ce150` | `0x1401CE150–0x1401CE155` | 0x1401CE150 | entry-only placeholder |
| 0x1401CE160 | `FUN_1401ce160` | `0x1401CE160–0x1401CE169` | 0x1401CE160 | entry-only placeholder |
| 0x1401D08E0 | `FUN_1401d08e0` | `0x1401D08E0–0x1401D08E6` | 0x1401D08E0 | entry-only placeholder |
| 0x1401DF6C0 | `FUN_1401df6c0` | `0x1401DF6C0–0x1401DF6CA` | 0x1401DF6C0 | entry-only placeholder |
| 0x1401E00A0 | `FUN_1401e00a0` | `0x1401E00A0–0x1401E00AA` | 0x1401E00A0 | entry-only placeholder |
| 0x1401E3F30 | `FUN_1401e3f30` | `0x14015B3E0–0x14015B497`, `0x1401E3F30–0x1401E3F42` | 0x1401E3F30 | entry-only placeholder |
| 0x14020ACF8 | `FUN_14020acf8` | `0x14020ACF8–0x14020AD08` | 0x14020ACF8 | entry-only placeholder |
| 0x14020AD80 | `FUN_14020ad80` | `0x14020AD80–0x14020AD86` | 0x14020AD80 | entry-only placeholder |
| 0x140211A54 | `FUN_140211a54` | `0x140211A54–0x140211AA2` | 0x140211A54 | entry-only placeholder |
| 0x1402172DC | `FUN_1402172dc` | `0x1402172DC–0x1402172F1` | 0x1402172DC | entry-only placeholder |
| 0x140219D20 | `FUN_140219d20` | `0x140219D20–0x140219D2A` | 0x140219D20 | entry-only placeholder |

## Corrected Full CFG Body Comparison

The raw `UndefinedFunction.getBody()` probe above was only the initial transient placeholder. The body comparison below uses the meaningful CFG-derived ranges after decompiling each recognized transient object with `DecompInterface.decompileFunction` and reading `HighFunction.getFunction().getBody()`. This completed for all 288 candidates. The comparison normalizes case and checks exact inclusive address ranges.

Summary: 288/288 exact entry matches; 288/288 decompilations completed; 266 exact body-range matches; 22 body-range mismatches.

### Body-Range Mismatches

All 22 mismatches are sequential stub-like entries from 0x140001200 through 0x1400014A0. Ghidra adds the same separate range, `0x140146270-0x14014629F`, to each recovered body; that range is absent in ReCode. This report records the observed difference without assuming why the CFG models include the shared range.

| Entry | ReCode function | ReCode body ranges | Ghidra decompiled body ranges |
|---|---|---|---|
| 0x140001200 | `FUN_140001200` | `0x140001200-0x140001210` | `0x140001200-0x140001210`, `0x140146270-0x14014629F` |
| 0x140001220 | `FUN_140001220` | `0x140001220-0x140001230` | `0x140001220-0x140001230`, `0x140146270-0x14014629F` |
| 0x140001240 | `FUN_140001240` | `0x140001240-0x140001250` | `0x140001240-0x140001250`, `0x140146270-0x14014629F` |
| 0x140001260 | `FUN_140001260` | `0x140001260-0x140001270` | `0x140001260-0x140001270`, `0x140146270-0x14014629F` |
| 0x140001280 | `FUN_140001280` | `0x140001280-0x140001290` | `0x140001280-0x140001290`, `0x140146270-0x14014629F` |
| 0x1400012A0 | `FUN_1400012a0` | `0x1400012A0-0x1400012B0` | `0x1400012A0-0x1400012B0`, `0x140146270-0x14014629F` |
| 0x1400012C0 | `FUN_1400012c0` | `0x1400012C0-0x1400012D0` | `0x1400012C0-0x1400012D0`, `0x140146270-0x14014629F` |
| 0x1400012E0 | `FUN_1400012e0` | `0x1400012E0-0x1400012F0` | `0x1400012E0-0x1400012F0`, `0x140146270-0x14014629F` |
| 0x140001300 | `FUN_140001300` | `0x140001300-0x140001310` | `0x140001300-0x140001310`, `0x140146270-0x14014629F` |
| 0x140001320 | `FUN_140001320` | `0x140001320-0x140001330` | `0x140001320-0x140001330`, `0x140146270-0x14014629F` |
| 0x140001340 | `FUN_140001340` | `0x140001340-0x140001350` | `0x140001340-0x140001350`, `0x140146270-0x14014629F` |
| 0x140001360 | `FUN_140001360` | `0x140001360-0x140001370` | `0x140001360-0x140001370`, `0x140146270-0x14014629F` |
| 0x140001380 | `FUN_140001380` | `0x140001380-0x140001390` | `0x140001380-0x140001390`, `0x140146270-0x14014629F` |
| 0x1400013A0 | `FUN_1400013a0` | `0x1400013A0-0x1400013B0` | `0x1400013A0-0x1400013B0`, `0x140146270-0x14014629F` |
| 0x1400013C0 | `FUN_1400013c0` | `0x1400013C0-0x1400013D0` | `0x1400013C0-0x1400013D0`, `0x140146270-0x14014629F` |
| 0x1400013E0 | `FUN_1400013e0` | `0x1400013E0-0x1400013F0` | `0x1400013E0-0x1400013F0`, `0x140146270-0x14014629F` |
| 0x140001400 | `FUN_140001400` | `0x140001400-0x140001410` | `0x140001400-0x140001410`, `0x140146270-0x14014629F` |
| 0x140001420 | `FUN_140001420` | `0x140001420-0x140001430` | `0x140001420-0x140001430`, `0x140146270-0x14014629F` |
| 0x140001440 | `FUN_140001440` | `0x140001440-0x140001450` | `0x140001440-0x140001450`, `0x140146270-0x14014629F` |
| 0x140001460 | `FUN_140001460` | `0x140001460-0x140001470` | `0x140001460-0x140001470`, `0x140146270-0x14014629F` |
| 0x140001480 | `FUN_140001480` | `0x140001480-0x140001490` | `0x140001480-0x140001490`, `0x140146270-0x14014629F` |
| 0x1400014A0 | `FUN_1400014a0` | `0x1400014A0-0x1400014B0` | `0x1400014A0-0x1400014B0`, `0x140146270-0x14014629F` |

### Full 288-Entry Audit

| Entry | ReCode function | ReCode body ranges | Ghidra decompiled body ranges | Result |
|---|---|---|---|---|
| 0x140001170 | `FUN_140001170` | `0x140001170-0x1400011A0` | `0x140001170-0x1400011A0` | Match |
| 0x1400011E0 | `FUN_1400011e0` | `0x1400011E0-0x1400011F0`, `0x140146270-0x14014629F` | `0x1400011E0-0x1400011F0`, `0x140146270-0x14014629F` | Match |
| 0x140001200 | `FUN_140001200` | `0x140001200-0x140001210` | `0x140001200-0x140001210`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001220 | `FUN_140001220` | `0x140001220-0x140001230` | `0x140001220-0x140001230`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001240 | `FUN_140001240` | `0x140001240-0x140001250` | `0x140001240-0x140001250`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001260 | `FUN_140001260` | `0x140001260-0x140001270` | `0x140001260-0x140001270`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001280 | `FUN_140001280` | `0x140001280-0x140001290` | `0x140001280-0x140001290`, `0x140146270-0x14014629F` | Mismatch |
| 0x1400012A0 | `FUN_1400012a0` | `0x1400012A0-0x1400012B0` | `0x1400012A0-0x1400012B0`, `0x140146270-0x14014629F` | Mismatch |
| 0x1400012C0 | `FUN_1400012c0` | `0x1400012C0-0x1400012D0` | `0x1400012C0-0x1400012D0`, `0x140146270-0x14014629F` | Mismatch |
| 0x1400012E0 | `FUN_1400012e0` | `0x1400012E0-0x1400012F0` | `0x1400012E0-0x1400012F0`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001300 | `FUN_140001300` | `0x140001300-0x140001310` | `0x140001300-0x140001310`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001320 | `FUN_140001320` | `0x140001320-0x140001330` | `0x140001320-0x140001330`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001340 | `FUN_140001340` | `0x140001340-0x140001350` | `0x140001340-0x140001350`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001360 | `FUN_140001360` | `0x140001360-0x140001370` | `0x140001360-0x140001370`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001380 | `FUN_140001380` | `0x140001380-0x140001390` | `0x140001380-0x140001390`, `0x140146270-0x14014629F` | Mismatch |
| 0x1400013A0 | `FUN_1400013a0` | `0x1400013A0-0x1400013B0` | `0x1400013A0-0x1400013B0`, `0x140146270-0x14014629F` | Mismatch |
| 0x1400013C0 | `FUN_1400013c0` | `0x1400013C0-0x1400013D0` | `0x1400013C0-0x1400013D0`, `0x140146270-0x14014629F` | Mismatch |
| 0x1400013E0 | `FUN_1400013e0` | `0x1400013E0-0x1400013F0` | `0x1400013E0-0x1400013F0`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001400 | `FUN_140001400` | `0x140001400-0x140001410` | `0x140001400-0x140001410`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001420 | `FUN_140001420` | `0x140001420-0x140001430` | `0x140001420-0x140001430`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001440 | `FUN_140001440` | `0x140001440-0x140001450` | `0x140001440-0x140001450`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001460 | `FUN_140001460` | `0x140001460-0x140001470` | `0x140001460-0x140001470`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001480 | `FUN_140001480` | `0x140001480-0x140001490` | `0x140001480-0x140001490`, `0x140146270-0x14014629F` | Mismatch |
| 0x1400014A0 | `FUN_1400014a0` | `0x1400014A0-0x1400014B0` | `0x1400014A0-0x1400014B0`, `0x140146270-0x14014629F` | Mismatch |
| 0x140001610 | `FUN_140001610` | `0x140001610-0x14000161B` | `0x140001610-0x14000161B` | Match |
| 0x1400016B0 | `FUN_1400016b0` | `0x1400016B0-0x140001720` | `0x1400016B0-0x140001720` | Match |
| 0x140001760 | `FUN_140001760` | `0x140001760-0x1400017F9` | `0x140001760-0x1400017F9` | Match |
| 0x140001800 | `FUN_140001800` | `0x140001800-0x140001815` | `0x140001800-0x140001815` | Match |
| 0x140001820 | `FUN_140001820` | `0x140001820-0x14000182B` | `0x140001820-0x14000182B` | Match |
| 0x140001830 | `FUN_140001830` | `0x140001830-0x1400018A0` | `0x140001830-0x1400018A0` | Match |
| 0x1400018B0 | `FUN_1400018b0` | `0x1400018B0-0x1400018CD` | `0x1400018B0-0x1400018CD` | Match |
| 0x1400018F0 | `FUN_1400018f0` | `0x1400018F0-0x1400018FB` | `0x1400018F0-0x1400018FB` | Match |
| 0x1400018FC | `FUN_1400018fc` | `0x1400018FC-0x140001907` | `0x1400018FC-0x140001907` | Match |
| 0x140001928 | `FUN_140001928` | `0x140001928-0x140001933` | `0x140001928-0x140001933` | Match |
| 0x140084D20 | `FUN_140084d20` | `0x140084D20-0x140084D27` | `0x140084D20-0x140084D27` | Match |
| 0x1400BFDC7 | `FUN_1400bfdc7` | `0x1400BFDC7-0x1400BFDC7` | `0x1400BFDC7-0x1400BFDC7` | Match |
| 0x1400F7E30 | `FUN_1400f7e30` | `0x1400F7E30-0x1400F7E39` | `0x1400F7E30-0x1400F7E39` | Match |
| 0x1400F7FF0 | `FUN_1400f7ff0` | `0x1400F7FF0-0x1400F7FFA` | `0x1400F7FF0-0x1400F7FFA` | Match |
| 0x1400F80C0 | `FUN_1400f80c0` | `0x1400F80C0-0x1400F80D1` | `0x1400F80C0-0x1400F80D1` | Match |
| 0x1400F8160 | `FUN_1400f8160` | `0x1400F8160-0x1400F816A` | `0x1400F8160-0x1400F816A` | Match |
| 0x1400F8460 | `FUN_1400f8460` | `0x1400F8460-0x1400F846A` | `0x1400F8460-0x1400F846A` | Match |
| 0x1400F84D0 | `FUN_1400f84d0` | `0x1400F84D0-0x1400F84D7` | `0x1400F84D0-0x1400F84D7` | Match |
| 0x1400F9610 | `FUN_1400f9610` | `0x1400F9610-0x1400F9628` | `0x1400F9610-0x1400F9628` | Match |
| 0x1400F9F60 | `FUN_1400f9f60` | `0x1400F9F60-0x1400F9F66` | `0x1400F9F60-0x1400F9F66` | Match |
| 0x1400FA914 | `FUN_1400fa914` | `0x1400FA914-0x1400FA91C` | `0x1400FA914-0x1400FA91C` | Match |
| 0x1400FAC00 | `FUN_1400fac00` | `0x1400FAC00-0x1400FAC0E`, `0x14015B4A0-0x14015B4C3` | `0x1400FAC00-0x1400FAC0E`, `0x14015B4A0-0x14015B4C3` | Match |
| 0x1400FC8D0 | `FUN_1400fc8d0` | `0x1400FC8D0-0x1400FC8D5` | `0x1400FC8D0-0x1400FC8D5` | Match |
| 0x1400FD550 | `FUN_1400fd550` | `0x1400FD550-0x1400FD554` | `0x1400FD550-0x1400FD554` | Match |
| 0x1400FD560 | `FUN_1400fd560` | `0x1400FD560-0x1400FD580` | `0x1400FD560-0x1400FD580` | Match |
| 0x1400FE110 | `FUN_1400fe110` | `0x1400FE110-0x1400FE178` | `0x1400FE110-0x1400FE178` | Match |
| 0x1400FFFE0 | `FUN_1400fffe0` | `0x1400FFFE0-0x1400FFFED` | `0x1400FFFE0-0x1400FFFED` | Match |
| 0x1400FFFF0 | `FUN_1400ffff0` | `0x1400FFFF0-0x140100019` | `0x1400FFFF0-0x140100019` | Match |
| 0x140100020 | `FUN_140100020` | `0x140100020-0x140100027` | `0x140100020-0x140100027` | Match |
| 0x140102070 | `FUN_140102070` | `0x140102070-0x140102076` | `0x140102070-0x140102076` | Match |
| 0x140114B80 | `FUN_140114b80` | `0x140114B80-0x140114B8A` | `0x140114B80-0x140114B8A` | Match |
| 0x140117D20 | `FUN_140117d20` | `0x140117D20-0x140117D35` | `0x140117D20-0x140117D35` | Match |
| 0x140117D40 | `FUN_140117d40` | `0x140117D40-0x140117D55` | `0x140117D40-0x140117D55` | Match |
| 0x140117D60 | `FUN_140117d60` | `0x140117D60-0x140117D75` | `0x140117D60-0x140117D75` | Match |
| 0x140117D80 | `FUN_140117d80` | `0x140117D80-0x140117D95` | `0x140117D80-0x140117D95` | Match |
| 0x140117DA0 | `FUN_140117da0` | `0x140117DA0-0x140117DB5` | `0x140117DA0-0x140117DB5` | Match |
| 0x140117DC0 | `FUN_140117dc0` | `0x140117DC0-0x140117DD5` | `0x140117DC0-0x140117DD5` | Match |
| 0x140117DE0 | `FUN_140117de0` | `0x140117DE0-0x140117DF5` | `0x140117DE0-0x140117DF5` | Match |
| 0x140117E00 | `FUN_140117e00` | `0x140117E00-0x140117E15` | `0x140117E00-0x140117E15` | Match |
| 0x140117E20 | `FUN_140117e20` | `0x140117E20-0x140117E35` | `0x140117E20-0x140117E35` | Match |
| 0x140117E40 | `FUN_140117e40` | `0x140117E40-0x140117E55` | `0x140117E40-0x140117E55` | Match |
| 0x140117E60 | `FUN_140117e60` | `0x140117E60-0x140117E75` | `0x140117E60-0x140117E75` | Match |
| 0x140117E80 | `FUN_140117e80` | `0x140117E80-0x140117E95` | `0x140117E80-0x140117E95` | Match |
| 0x140117EA0 | `FUN_140117ea0` | `0x140117EA0-0x140117EB5` | `0x140117EA0-0x140117EB5` | Match |
| 0x140117EC0 | `FUN_140117ec0` | `0x140117EC0-0x140117ED5` | `0x140117EC0-0x140117ED5` | Match |
| 0x140117EE0 | `FUN_140117ee0` | `0x140117EE0-0x140117EF5` | `0x140117EE0-0x140117EF5` | Match |
| 0x140117F00 | `FUN_140117f00` | `0x140117F00-0x140117F15` | `0x140117F00-0x140117F15` | Match |
| 0x140117F20 | `FUN_140117f20` | `0x140117F20-0x140117F35` | `0x140117F20-0x140117F35` | Match |
| 0x140117F40 | `FUN_140117f40` | `0x140117F40-0x140117F55` | `0x140117F40-0x140117F55` | Match |
| 0x140117F60 | `FUN_140117f60` | `0x140117F60-0x140117F75` | `0x140117F60-0x140117F75` | Match |
| 0x140117F80 | `FUN_140117f80` | `0x140117F80-0x140117F95` | `0x140117F80-0x140117F95` | Match |
| 0x140117FA0 | `FUN_140117fa0` | `0x140117FA0-0x140117FB5` | `0x140117FA0-0x140117FB5` | Match |
| 0x140117FC0 | `FUN_140117fc0` | `0x140117FC0-0x140117FD5` | `0x140117FC0-0x140117FD5` | Match |
| 0x140117FE0 | `FUN_140117fe0` | `0x140117FE0-0x140117FF5` | `0x140117FE0-0x140117FF5` | Match |
| 0x140118000 | `FUN_140118000` | `0x140118000-0x140118015` | `0x140118000-0x140118015` | Match |
| 0x1401182F0 | `FUN_1401182f0` | `0x1401182F0-0x140118302` | `0x1401182F0-0x140118302` | Match |
| 0x140118B60 | `FUN_140118b60` | `0x140118B60-0x140118B72` | `0x140118B60-0x140118B72` | Match |
| 0x140118BE0 | `FUN_140118be0` | `0x140118BE0-0x140118BE7` | `0x140118BE0-0x140118BE7` | Match |
| 0x140118BF0 | `FUN_140118bf0` | `0x140118BF0-0x140118BF7` | `0x140118BF0-0x140118BF7` | Match |
| 0x140118C00 | `FUN_140118c00` | `0x140118C00-0x140118C07` | `0x140118C00-0x140118C07` | Match |
| 0x140118C10 | `FUN_140118c10` | `0x140118C10-0x140118C17` | `0x140118C10-0x140118C17` | Match |
| 0x140118C20 | `FUN_140118c20` | `0x140118C20-0x140118C27` | `0x140118C20-0x140118C27` | Match |
| 0x140118C30 | `FUN_140118c30` | `0x140118C30-0x140118C37` | `0x140118C30-0x140118C37` | Match |
| 0x140118C40 | `FUN_140118c40` | `0x140118C40-0x140118C47` | `0x140118C40-0x140118C47` | Match |
| 0x140118C50 | `FUN_140118c50` | `0x140118C50-0x140118C57` | `0x140118C50-0x140118C57` | Match |
| 0x140118C60 | `FUN_140118c60` | `0x140118C60-0x140118C67` | `0x140118C60-0x140118C67` | Match |
| 0x140118C70 | `FUN_140118c70` | `0x140118C70-0x140118C77` | `0x140118C70-0x140118C77` | Match |
| 0x140118C80 | `FUN_140118c80` | `0x140118C80-0x140118C87` | `0x140118C80-0x140118C87` | Match |
| 0x140118C90 | `FUN_140118c90` | `0x140118C90-0x140118C97` | `0x140118C90-0x140118C97` | Match |
| 0x140118CA0 | `FUN_140118ca0` | `0x140118CA0-0x140118CA7` | `0x140118CA0-0x140118CA7` | Match |
| 0x140118CB0 | `FUN_140118cb0` | `0x140118CB0-0x140118CB7` | `0x140118CB0-0x140118CB7` | Match |
| 0x140118CC0 | `FUN_140118cc0` | `0x140118CC0-0x140118CC7` | `0x140118CC0-0x140118CC7` | Match |
| 0x140118CD0 | `FUN_140118cd0` | `0x140118CD0-0x140118CD7` | `0x140118CD0-0x140118CD7` | Match |
| 0x140118CE0 | `FUN_140118ce0` | `0x140118CE0-0x140118CE7` | `0x140118CE0-0x140118CE7` | Match |
| 0x140118CF0 | `FUN_140118cf0` | `0x140118CF0-0x140118CF7` | `0x140118CF0-0x140118CF7` | Match |
| 0x140118D00 | `FUN_140118d00` | `0x140118D00-0x140118D07` | `0x140118D00-0x140118D07` | Match |
| 0x140118D10 | `FUN_140118d10` | `0x140118D10-0x140118D17` | `0x140118D10-0x140118D17` | Match |
| 0x140118D20 | `FUN_140118d20` | `0x140118D20-0x140118D27` | `0x140118D20-0x140118D27` | Match |
| 0x140118D30 | `FUN_140118d30` | `0x140118D30-0x140118D37` | `0x140118D30-0x140118D37` | Match |
| 0x140118D40 | `FUN_140118d40` | `0x140118D40-0x140118D47` | `0x140118D40-0x140118D47` | Match |
| 0x140118D50 | `FUN_140118d50` | `0x140118D50-0x140118D57` | `0x140118D50-0x140118D57` | Match |
| 0x14011AF40 | `FUN_14011af40` | `0x14011AF40-0x14011AF46` | `0x14011AF40-0x14011AF46` | Match |
| 0x14011B000 | `FUN_14011b000` | `0x14011B000-0x14011B028` | `0x14011B000-0x14011B028` | Match |
| 0x14011BCF0 | `FUN_14011bcf0` | `0x14011BCF0-0x14011BCFA` | `0x14011BCF0-0x14011BCFA` | Match |
| 0x14011BE20 | `FUN_14011be20` | `0x14011BE20-0x14011BE2A` | `0x14011BE20-0x14011BE2A` | Match |
| 0x14011C750 | `FUN_14011c750` | `0x14011C750-0x14011C75A` | `0x14011C750-0x14011C75A` | Match |
| 0x14011CC00 | `FUN_14011cc00` | `0x14011CC00-0x14011CC0D` | `0x14011CC00-0x14011CC0D` | Match |
| 0x14011F230 | `FUN_14011f230` | `0x14011F230-0x14011F26C` | `0x14011F230-0x14011F26C` | Match |
| 0x14011F510 | `FUN_14011f510` | `0x14011F510-0x14011F516` | `0x14011F510-0x14011F516` | Match |
| 0x1401212B0 | `FUN_1401212b0` | `0x1401212B0-0x1401212BD` | `0x1401212B0-0x1401212BD` | Match |
| 0x1401212C0 | `FUN_1401212c0` | `0x1401212C0-0x1401212EC` | `0x1401212C0-0x1401212EC` | Match |
| 0x1401212F0 | `FUN_1401212f0` | `0x1401212F0-0x1401212F7` | `0x1401212F0-0x1401212F7` | Match |
| 0x1401217E0 | `FUN_1401217e0` | `0x1401217E0-0x1401217EB` | `0x1401217E0-0x1401217EB` | Match |
| 0x1401217F0 | `FUN_1401217f0` | `0x1401217F0-0x1401217F7` | `0x1401217F0-0x1401217F7` | Match |
| 0x140122190 | `FUN_140122190` | `0x140122190-0x140122198` | `0x140122190-0x140122198` | Match |
| 0x140122C40 | `FUN_140122c40` | `0x140122C40-0x140122C4D` | `0x140122C40-0x140122C4D` | Match |
| 0x140122C50 | `FUN_140122c50` | `0x140122C50-0x140122C5D` | `0x140122C50-0x140122C5D` | Match |
| 0x140122C60 | `FUN_140122c60` | `0x140122C60-0x140122C67` | `0x140122C60-0x140122C67` | Match |
| 0x140122C70 | `FUN_140122c70` | `0x140122C70-0x140122C77` | `0x140122C70-0x140122C77` | Match |
| 0x140135870 | `FUN_140135870` | `0x140135870-0x1401358D0` | `0x140135870-0x1401358D0` | Match |
| 0x1401358E0 | `FUN_1401358e0` | `0x1401358E0-0x140135946` | `0x1401358E0-0x140135946` | Match |
| 0x140135950 | `FUN_140135950` | `0x140135950-0x1401359B0` | `0x140135950-0x1401359B0` | Match |
| 0x140137E90 | `FUN_140137e90` | `0x140137E90-0x140137E98` | `0x140137E90-0x140137E98` | Match |
| 0x140137EA0 | `FUN_140137ea0` | `0x140137EA0-0x140137EAE` | `0x140137EA0-0x140137EAE` | Match |
| 0x140140280 | `FUN_140140280` | `0x140140280-0x140140284` | `0x140140280-0x140140284` | Match |
| 0x140140290 | `FUN_140140290` | `0x140140290-0x140140294` | `0x140140290-0x140140294` | Match |
| 0x1401402D0 | `FUN_1401402d0` | `0x1401402D0-0x1401402DA` | `0x1401402D0-0x1401402DA` | Match |
| 0x140144F60 | `FUN_140144f60` | `0x140144F60-0x140144F65` | `0x140144F60-0x140144F65` | Match |
| 0x140144F70 | `FUN_140144f70` | `0x140144F70-0x140144F73` | `0x140144F70-0x140144F73` | Match |
| 0x140145130 | `FUN_140145130` | `0x140145130-0x140145136` | `0x140145130-0x140145136` | Match |
| 0x1401451F0 | `FUN_1401451f0` | `0x1401451F0-0x14014520C` | `0x1401451F0-0x14014520C` | Match |
| 0x140146E20 | `FUN_140146e20` | `0x140146E20-0x140146E26` | `0x140146E20-0x140146E26` | Match |
| 0x140146EE0 | `FUN_140146ee0` | `0x140146EE0-0x140146F57` | `0x140146EE0-0x140146F57` | Match |
| 0x140154240 | `FUN_140154240` | `0x140154240-0x140154252` | `0x140154240-0x140154252` | Match |
| 0x1401549D0 | `FUN_1401549d0` | `0x1401549D0-0x1401549DF` | `0x1401549D0-0x1401549DF` | Match |
| 0x140154D10 | `FUN_140154d10` | `0x140154D10-0x140154D1A` | `0x140154D10-0x140154D1A` | Match |
| 0x140154D20 | `FUN_140154d20` | `0x140154D20-0x140154D25` | `0x140154D20-0x140154D25` | Match |
| 0x140154DF0 | `FUN_140154df0` | `0x140154DF0-0x140154E02` | `0x140154DF0-0x140154E02` | Match |
| 0x140154E10 | `FUN_140154e10` | `0x140154E10-0x140154E16` | `0x140154E10-0x140154E16` | Match |
| 0x140154ED0 | `FUN_140154ed0` | `0x140154ED0-0x140154EF5` | `0x140154ED0-0x140154EF5` | Match |
| 0x140157780 | `FUN_140157780` | `0x140157780-0x140157785` | `0x140157780-0x140157785` | Match |
| 0x140157790 | `FUN_140157790` | `0x140157790-0x1401577B1` | `0x140157790-0x1401577B1` | Match |
| 0x1401577C0 | `FUN_1401577c0` | `0x1401577C0-0x140157835` | `0x1401577C0-0x140157835` | Match |
| 0x140157840 | `FUN_140157840` | `0x140157840-0x140157846` | `0x140157840-0x140157846` | Match |
| 0x140157900 | `FUN_140157900` | `0x140157900-0x140157A08` | `0x140157900-0x140157A08` | Match |
| 0x140157A80 | `FUN_140157a80` | `0x140157A80-0x140157AC8` | `0x140157A80-0x140157AC8` | Match |
| 0x140157C40 | `FUN_140157c40` | `0x140157C40-0x140157C85` | `0x140157C40-0x140157C85` | Match |
| 0x140158D80 | `FUN_140158d80` | `0x140158D80-0x140158D85` | `0x140158D80-0x140158D85` | Match |
| 0x140158D90 | `FUN_140158d90` | `0x140158D90-0x140158DA8` | `0x140158D90-0x140158DA8` | Match |
| 0x140158DB0 | `FUN_140158db0` | `0x140158DB0-0x140158DF3` | `0x140158DB0-0x140158DF3` | Match |
| 0x140158EC0 | `FUN_140158ec0` | `0x140158EC0-0x140158EC6` | `0x140158EC0-0x140158EC6` | Match |
| 0x140159040 | `FUN_140159040` | `0x140159040-0x1401590CA` | `0x140159040-0x1401590CA` | Match |
| 0x140159590 | `FUN_140159590` | `0x140159590-0x1401595AA` | `0x140159590-0x1401595AA` | Match |
| 0x140159620 | `FUN_140159620` | `0x140159620-0x140159679` | `0x140159620-0x140159679` | Match |
| 0x14015C240 | `FUN_14015c240` | `0x14015C240-0x14015C24D` | `0x14015C240-0x14015C24D` | Match |
| 0x14015C250 | `FUN_14015c250` | `0x14015C250-0x14015C257` | `0x14015C250-0x14015C257` | Match |
| 0x14015C260 | `FUN_14015c260` | `0x14015C260-0x14015C27B` | `0x14015C260-0x14015C27B` | Match |
| 0x14015C280 | `FUN_14015c280` | `0x14015C280-0x14015C291` | `0x14015C280-0x14015C291` | Match |
| 0x140161410 | `FUN_140161410` | `0x140161410-0x14016141B` | `0x140161410-0x14016141B` | Match |
| 0x1401619B0 | `FUN_1401619b0` | `0x1401619B0-0x1401619BB` | `0x1401619B0-0x1401619BB` | Match |
| 0x14016A460 | `FUN_14016a460` | `0x14016A460-0x14016A49A` | `0x14016A460-0x14016A49A` | Match |
| 0x14016A4A0 | `FUN_14016a4a0` | `0x14016A4A0-0x14016A4A9` | `0x14016A4A0-0x14016A4A9` | Match |
| 0x14016A5D0 | `FUN_14016a5d0` | `0x14016A5D0-0x14016A5E0` | `0x14016A5D0-0x14016A5E0` | Match |
| 0x14016A7D0 | `FUN_14016a7d0` | `0x14016A7D0-0x14016A7D7` | `0x14016A7D0-0x14016A7D7` | Match |
| 0x14016B7D0 | `FUN_14016b7d0` | `0x14016B7D0-0x14016B7D5` | `0x14016B7D0-0x14016B7D5` | Match |
| 0x14016B7E0 | `FUN_14016b7e0` | `0x14016B7E0-0x14016B829` | `0x14016B7E0-0x14016B829` | Match |
| 0x14016B830 | `FUN_14016b830` | `0x14016B830-0x14016B851` | `0x14016B830-0x14016B851` | Match |
| 0x14016B860 | `FUN_14016b860` | `0x14016B860-0x14016B866` | `0x14016B860-0x14016B866` | Match |
| 0x14016B920 | `FUN_14016b920` | `0x14016B920-0x14016B931` | `0x14016B920-0x14016B931` | Match |
| 0x14016B940 | `FUN_14016b940` | `0x14016B940-0x14016B95B` | `0x14016B940-0x14016B95B` | Match |
| 0x14016B960 | `FUN_14016b960` | `0x14016B960-0x14016B9DA` | `0x14016B960-0x14016B9DA` | Match |
| 0x14016B9E0 | `FUN_14016b9e0` | `0x14016B9E0-0x14016BA9A` | `0x14016B9E0-0x14016BA9A` | Match |
| 0x14016BAA0 | `FUN_14016baa0` | `0x14016BAA0-0x14016BB15` | `0x14016BAA0-0x14016BB15` | Match |
| 0x14016BD80 | `FUN_14016bd80` | `0x14016BD80-0x14016BE14` | `0x14016BD80-0x14016BE14` | Match |
| 0x14016C280 | `FUN_14016c280` | `0x14016C280-0x14016C2F3` | `0x14016C280-0x14016C2F3` | Match |
| 0x14016D0D0 | `FUN_14016d0d0` | `0x14016D0D0-0x14016D155` | `0x14016D0D0-0x14016D155` | Match |
| 0x14016D590 | `FUN_14016d590` | `0x14016D590-0x14016D5A2` | `0x14016D590-0x14016D5A2` | Match |
| 0x14016D5B0 | `FUN_14016d5b0` | `0x14016D5B0-0x14016D5C2` | `0x14016D5B0-0x14016D5C2` | Match |
| 0x14016D5D0 | `FUN_14016d5d0` | `0x14016D5D0-0x14016D5D6` | `0x14016D5D0-0x14016D5D6` | Match |
| 0x14016D690 | `FUN_14016d690` | `0x14016D690-0x14016D6A1` | `0x14016D690-0x14016D6A1` | Match |
| 0x14016D900 | `FUN_14016d900` | `0x14016D900-0x14016D90E` | `0x14016D900-0x14016D90E` | Match |
| 0x14016D910 | `FUN_14016d910` | `0x14016D910-0x14016D9AE` | `0x14016D910-0x14016D9AE` | Match |
| 0x140170240 | `FUN_140170240` | `0x140170240-0x14017024A` | `0x140170240-0x14017024A` | Match |
| 0x140170250 | `FUN_140170250` | `0x140170250-0x140170255` | `0x140170250-0x140170255` | Match |
| 0x140170260 | `FUN_140170260` | `0x140170260-0x140170278` | `0x140170260-0x140170278` | Match |
| 0x140170280 | `FUN_140170280` | `0x140170280-0x1401702D7` | `0x140170280-0x1401702D7` | Match |
| 0x140170390 | `FUN_140170390` | `0x140170390-0x140170396` | `0x140170390-0x140170396` | Match |
| 0x140170450 | `FUN_140170450` | `0x140170450-0x140170513` | `0x140170450-0x140170513` | Match |
| 0x140170520 | `FUN_140170520` | `0x140170520-0x1401705AB` | `0x140170520-0x1401705AB` | Match |
| 0x140171A40 | `FUN_140171a40` | `0x140171A40-0x140171A6A` | `0x140171A40-0x140171A6A` | Match |
| 0x140171A70 | `FUN_140171a70` | `0x140171A70-0x140171A75` | `0x140171A70-0x140171A75` | Match |
| 0x140171A80 | `FUN_140171a80` | `0x140171A80-0x140171A98` | `0x140171A80-0x140171A98` | Match |
| 0x140171AA0 | `FUN_140171aa0` | `0x140171AA0-0x140171AEF` | `0x140171AA0-0x140171AEF` | Match |
| 0x140171D60 | `FUN_140171d60` | `0x140171D60-0x140171D66` | `0x140171D60-0x140171D66` | Match |
| 0x140171E20 | `FUN_140171e20` | `0x140171E20-0x140171E31` | `0x140171E20-0x140171E31` | Match |
| 0x140172E90 | `FUN_140172e90` | `0x140172E90-0x140172EC0` | `0x140172E90-0x140172EC0` | Match |
| 0x140179F60 | `FUN_140179f60` | `0x140179F60-0x140179F7D` | `0x140179F60-0x140179F7D` | Match |
| 0x140179F80 | `FUN_140179f80` | `0x140179F80-0x140179FF9` | `0x140179F80-0x140179FF9` | Match |
| 0x14017A000 | `FUN_14017a000` | `0x14017A000-0x14017A006` | `0x14017A000-0x14017A006` | Match |
| 0x14017A650 | `FUN_14017a650` | `0x14017A650-0x14017A65B` | `0x14017A650-0x14017A65B` | Match |
| 0x14017CD20 | `FUN_14017cd20` | `0x14017CD20-0x14017CD2F` | `0x14017CD20-0x14017CD2F` | Match |
| 0x14017CD90 | `FUN_14017cd90` | `0x14017CD90-0x14017CDAF` | `0x14017CD90-0x14017CDAF` | Match |
| 0x140185290 | `FUN_140185290` | `0x140185290-0x140185298` | `0x140185290-0x140185298` | Match |
| 0x1401852A0 | `FUN_1401852a0` | `0x1401852A0-0x1401852B8` | `0x1401852A0-0x1401852B8` | Match |
| 0x1401852C0 | `FUN_1401852c0` | `0x1401852C0-0x140185327` | `0x1401852C0-0x140185327` | Match |
| 0x140185330 | `FUN_140185330` | `0x140185330-0x140185336` | `0x140185330-0x140185336` | Match |
| 0x140185790 | `FUN_140185790` | `0x140185790-0x1401857F7` | `0x140185790-0x1401857F7` | Match |
| 0x140185800 | `FUN_140185800` | `0x140185800-0x140185866` | `0x140185800-0x140185866` | Match |
| 0x140186D50 | `FUN_140186d50` | `0x140186D50-0x140186D58` | `0x140186D50-0x140186D58` | Match |
| 0x1401975A0 | `FUN_1401975a0` | `0x1401975A0-0x1401975ED` | `0x1401975A0-0x1401975ED` | Match |
| 0x140197790 | `FUN_140197790` | `0x140197790-0x140197796` | `0x140197790-0x140197796` | Match |
| 0x140197850 | `FUN_140197850` | `0x140197850-0x14019789D` | `0x140197850-0x14019789D` | Match |
| 0x1401978A0 | `FUN_1401978a0` | `0x1401978A0-0x1401978CA` | `0x1401978A0-0x1401978CA` | Match |
| 0x1401996F0 | `FUN_1401996f0` | `0x1401996F0-0x1401996FF` | `0x1401996F0-0x1401996FF` | Match |
| 0x140199850 | `FUN_140199850` | `0x140199850-0x14019986F` | `0x140199850-0x14019986F` | Match |
| 0x14019BE70 | `FUN_14019be70` | `0x14019BE70-0x14019BE76` | `0x14019BE70-0x14019BE76` | Match |
| 0x14019BF30 | `FUN_14019bf30` | `0x14019BF30-0x14019BF41` | `0x14019BF30-0x14019BF41` | Match |
| 0x1401A4310 | `FUN_1401a4310` | `0x1401A4310-0x1401A4316` | `0x1401A4310-0x1401A4316` | Match |
| 0x1401A43D0 | `FUN_1401a43d0` | `0x1401A43D0-0x1401A43F9` | `0x1401A43D0-0x1401A43F9` | Match |
| 0x1401A4DE0 | `FUN_1401a4de0` | `0x1401A4DE0-0x1401A4E15` | `0x1401A4DE0-0x1401A4E15` | Match |
| 0x1401A4E20 | `FUN_1401a4e20` | `0x1401A4E20-0x1401A4E26` | `0x1401A4E20-0x1401A4E26` | Match |
| 0x1401A5120 | `FUN_1401a5120` | `0x1401A5120-0x1401A5126` | `0x1401A5120-0x1401A5126` | Match |
| 0x1401A79F0 | `FUN_1401a79f0` | `0x1401A79F0-0x1401A7A54` | `0x1401A79F0-0x1401A7A54` | Match |
| 0x1401A96D0 | `FUN_1401a96d0` | `0x1401A96D0-0x1401A96D6` | `0x1401A96D0-0x1401A96D6` | Match |
| 0x1401A9790 | `FUN_1401a9790` | `0x1401A9790-0x1401A97D2` | `0x1401A9790-0x1401A97D2` | Match |
| 0x1401A97E0 | `FUN_1401a97e0` | `0x1401A97E0-0x1401A9810` | `0x1401A97E0-0x1401A9810` | Match |
| 0x1401A9820 | `FUN_1401a9820` | `0x1401A9820-0x1401A9846` | `0x1401A9820-0x1401A9846` | Match |
| 0x1401A99C0 | `FUN_1401a99c0` | `0x1401A99C0-0x1401A99C4` | `0x1401A99C0-0x1401A99C4` | Match |
| 0x1401A9BE0 | `FUN_1401a9be0` | `0x1401A9BE0-0x1401A9BF3` | `0x1401A9BE0-0x1401A9BF3` | Match |
| 0x1401A9F70 | `FUN_1401a9f70` | `0x1401A9F70-0x1401A9F86` | `0x1401A9F70-0x1401A9F86` | Match |
| 0x1401AE250 | `FUN_1401ae250` | `0x1401AE250-0x1401AE256` | `0x1401AE250-0x1401AE256` | Match |
| 0x1401AE310 | `FUN_1401ae310` | `0x1401AE310-0x1401AE315` | `0x1401AE310-0x1401AE315` | Match |
| 0x1401AE320 | `FUN_1401ae320` | `0x1401AE320-0x1401AE434` | `0x1401AE320-0x1401AE434` | Match |
| 0x1401B4C10 | `FUN_1401b4c10` | `0x1401B4C10-0x1401B4C16` | `0x1401B4C10-0x1401B4C16` | Match |
| 0x1401B4CD0 | `FUN_1401b4cd0` | `0x1401B4CD0-0x1401B4CD5` | `0x1401B4CD0-0x1401B4CD5` | Match |
| 0x1401B4CE0 | `FUN_1401b4ce0` | `0x1401B4CE0-0x1401B4D48` | `0x1401B4CE0-0x1401B4D48` | Match |
| 0x1401B8550 | `FUN_1401b8550` | `0x1401B8550-0x1401B8556` | `0x1401B8550-0x1401B8556` | Match |
| 0x1401B8610 | `FUN_1401b8610` | `0x1401B8610-0x1401B8615` | `0x1401B8610-0x1401B8615` | Match |
| 0x1401B8620 | `FUN_1401b8620` | `0x1401B8620-0x1401B86A4` | `0x1401B8620-0x1401B86A4` | Match |
| 0x1401BACC0 | `FUN_1401bacc0` | `0x1401BACC0-0x1401BACC6` | `0x1401BACC0-0x1401BACC6` | Match |
| 0x1401BAD80 | `FUN_1401bad80` | `0x1401BAD80-0x1401BAD85` | `0x1401BAD80-0x1401BAD85` | Match |
| 0x1401BAD90 | `FUN_1401bad90` | `0x1401BAD90-0x1401BAD9E` | `0x1401BAD90-0x1401BAD9E` | Match |
| 0x1401BAF90 | `FUN_1401baf90` | `0x1401BAF90-0x1401BAF94` | `0x1401BAF90-0x1401BAF94` | Match |
| 0x1401BB0E0 | `FUN_1401bb0e0` | `0x1401BB0E0-0x1401BB1D8` | `0x1401BB0E0-0x1401BB1D8` | Match |
| 0x1401BD0F0 | `FUN_1401bd0f0` | `0x1401BD0F0-0x1401BD0F6` | `0x1401BD0F0-0x1401BD0F6` | Match |
| 0x1401BD250 | `FUN_1401bd250` | `0x1401BD250-0x1401BD2C2` | `0x1401BD250-0x1401BD2C2` | Match |
| 0x1401BFDB0 | `FUN_1401bfdb0` | `0x1401BFDB0-0x1401BFDB6` | `0x1401BFDB0-0x1401BFDB6` | Match |
| 0x1401BFE70 | `FUN_1401bfe70` | `0x1401BFE70-0x1401BFEB9` | `0x1401BFE70-0x1401BFEB9` | Match |
| 0x1401C0AB0 | `FUN_1401c0ab0` | `0x1401C0AB0-0x1401C0B88` | `0x1401C0AB0-0x1401C0B88` | Match |
| 0x1401C1990 | `FUN_1401c1990` | `0x1401C1990-0x1401C1996` | `0x1401C1990-0x1401C1996` | Match |
| 0x1401C1A50 | `FUN_1401c1a50` | `0x1401C1A50-0x1401C1A55` | `0x1401C1A50-0x1401C1A55` | Match |
| 0x1401C1A60 | `FUN_1401c1a60` | `0x1401C1A60-0x1401C1A94` | `0x1401C1A60-0x1401C1A94` | Match |
| 0x1401C3FF0 | `FUN_1401c3ff0` | `0x1401C3FF0-0x1401C3FFA` | `0x1401C3FF0-0x1401C3FFA` | Match |
| 0x1401C4000 | `FUN_1401c4000` | `0x1401C4000-0x1401C4022` | `0x1401C4000-0x1401C4022` | Match |
| 0x1401C4030 | `FUN_1401c4030` | `0x1401C4030-0x1401C405E` | `0x1401C4030-0x1401C405E` | Match |
| 0x1401C4060 | `FUN_1401c4060` | `0x1401C4060-0x1401C4066` | `0x1401C4060-0x1401C4066` | Match |
| 0x1401C4120 | `FUN_1401c4120` | `0x1401C4120-0x1401C4125` | `0x1401C4120-0x1401C4125` | Match |
| 0x1401C4130 | `FUN_1401c4130` | `0x1401C4130-0x1401C4179` | `0x1401C4130-0x1401C4179` | Match |
| 0x1401C4230 | `FUN_1401c4230` | `0x1401C4230-0x1401C42BA` | `0x1401C4230-0x1401C42BA` | Match |
| 0x1401C4D30 | `FUN_1401c4d30` | `0x1401C4D30-0x1401C4D34` | `0x1401C4D30-0x1401C4D34` | Match |
| 0x1401C6830 | `FUN_1401c6830` | `0x1401C6830-0x1401C6863` | `0x1401C6830-0x1401C6863` | Match |
| 0x1401C6B40 | `FUN_1401c6b40` | `0x1401C6B40-0x1401C6B46` | `0x1401C6B40-0x1401C6B46` | Match |
| 0x1401C7930 | `FUN_1401c7930` | `0x1401C7930-0x1401C7936` | `0x1401C7930-0x1401C7936` | Match |
| 0x1401C7940 | `FUN_1401c7940` | `0x1401C7940-0x1401C7946` | `0x1401C7940-0x1401C7946` | Match |
| 0x1401C9120 | `FUN_1401c9120` | `0x1401C9120-0x1401C9126` | `0x1401C9120-0x1401C9126` | Match |
| 0x1401CB070 | `FUN_1401cb070` | `0x1401CB070-0x1401CB076` | `0x1401CB070-0x1401CB076` | Match |
| 0x1401CB130 | `FUN_1401cb130` | `0x1401CB130-0x1401CB135` | `0x1401CB130-0x1401CB135` | Match |
| 0x1401CB140 | `FUN_1401cb140` | `0x1401CB140-0x1401CB149` | `0x1401CB140-0x1401CB149` | Match |
| 0x1401CBCC0 | `FUN_1401cbcc0` | `0x1401CBCC0-0x1401CBD38` | `0x1401CBCC0-0x1401CBD38` | Match |
| 0x1401CC730 | `FUN_1401cc730` | `0x1401CC730-0x1401CC736` | `0x1401CC730-0x1401CC736` | Match |
| 0x1401CC7F0 | `FUN_1401cc7f0` | `0x1401CC7F0-0x1401CC7F5` | `0x1401CC7F0-0x1401CC7F5` | Match |
| 0x1401CD1D0 | `FUN_1401cd1d0` | `0x1401CD1D0-0x1401CD21D` | `0x1401CD1D0-0x1401CD21D` | Match |
| 0x1401CE090 | `FUN_1401ce090` | `0x1401CE090-0x1401CE096` | `0x1401CE090-0x1401CE096` | Match |
| 0x1401CE150 | `FUN_1401ce150` | `0x1401CE150-0x1401CE155` | `0x1401CE150-0x1401CE155` | Match |
| 0x1401CE160 | `FUN_1401ce160` | `0x1401CE160-0x1401CE169` | `0x1401CE160-0x1401CE169` | Match |
| 0x1401D08E0 | `FUN_1401d08e0` | `0x1401D08E0-0x1401D08E6` | `0x1401D08E0-0x1401D08E6` | Match |
| 0x1401DF6C0 | `FUN_1401df6c0` | `0x1401DF6C0-0x1401DF6CA` | `0x1401DF6C0-0x1401DF6CA` | Match |
| 0x1401E00A0 | `FUN_1401e00a0` | `0x1401E00A0-0x1401E00AA` | `0x1401E00A0-0x1401E00AA` | Match |
| 0x1401E3F30 | `FUN_1401e3f30` | `0x14015B3E0-0x14015B497`, `0x1401E3F30-0x1401E3F42` | `0x14015B3E0-0x14015B497`, `0x1401E3F30-0x1401E3F42` | Match |
| 0x14020ACF8 | `FUN_14020acf8` | `0x14020ACF8-0x14020AD08` | `0x14020ACF8-0x14020AD08` | Match |
| 0x14020AD80 | `FUN_14020ad80` | `0x14020AD80-0x14020AD86` | `0x14020AD80-0x14020AD86` | Match |
| 0x140211A54 | `FUN_140211a54` | `0x140211A54-0x140211AA2` | `0x140211A54-0x140211AA2` | Match |
| 0x1402172DC | `FUN_1402172dc` | `0x1402172DC-0x1402172F1` | `0x1402172DC-0x1402172F1` | Match |
| 0x140219D20 | `FUN_140219d20` | `0x140219D20-0x140219D2A` | `0x140219D20-0x140219D2A` | Match |
