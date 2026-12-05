# CourierShift regenerated MASM diff audit

## Task Statement

Prepare a detailed English Markdown report of the differences produced by the full source regeneration in the existing `C:\RE\projects\courier-shift` project. Group differences by cause, show concrete old/new deltas, explain their implications, and give enough representative file references for another agent to fix the MASM materializer. The report should be thorough without becoming a line-by-line dump of thousands of files. The previously active implementation task is deferred. This task is report-only: do not modify the materializer, rebuild, relink, or execute the game.

## Execution Timeline

- 2026-12-05 14:25:57 UTC ? started the diff audit and created this report in the main repository.
- Confirmed the source worktree is `C:\RE\projects\courier-shift`, branch `main`, HEAD `e46ce4f9`. The comparison is committed HEAD versus its current regenerated working tree.
- Enumerated all changed paths and classified the changed content; inspected the saved runtime-fix artifacts and their rationale, then checked representative deltas against current regenerated files.
- User clarified the report should show several examples in each cause group rather than enumerate every changed file. This report follows that scope and keeps the full change counts while avoiding a 10,000-line file dump.
- 2026-12-05 14:52 UTC ? completed the grouped findings and validation summary.

## Implementation Details

This task adds only this report. No ReCode/MASM source or CourierShift project files were modified. The primary evidence is the live Git diff in `C:\RE\projects\courier-shift`; the saved direct-fix copies are used to explain why an artifact was changed and to compare whether its behavior survived regeneration.

### Diff scope

| Measure | Result |
|---|---:|
| Project checkout | `C:\RE\projects\courier-shift` |
| Branch / HEAD | `main` / `e46ce4f9` |
| Tracked files changed | 6,314 |
| Added / deleted lines | 129,314 / 65,600 |
| Changed `.asm` / `.inc` files | 6,278 / 36 |
| Files under `recode/functions` / `recode/globals` / `recode/asm` | 5,845 / 431 / 38 |
| Untracked non-ignored files | 8, all generated `.asm` files under `recode/globals` |

All tracked changes in this diff are `.asm` or `.inc` files under `recode/`. There are no tracked `.cpp` or `.h` changes in the current diff. The eight untracked `.asm` outputs are reported separately at the end; they are not part of the tracked diff.

The runtime-fix folder contains 506 copies mapping to 505 unique project targets; `FUN_1401216E0.asm` appears in two fix subfolders. Eleven source copies (ten unique targets) do not byte-match current project HEAD, so the current project diff is authoritative for the status described below. The historical comparison helper at `C:\RE\temp\couriershift_diff_audit.json` was used only to locate examples; it was not treated as current output evidence.

### Main delta patterns

These counts overlap and describe text-diff content, not unique root causes:

- 2,924 files have comment/blank-line-only deltas. This includes removal of manual-fix markers; it does not by itself imply a behavior change.
- 3,091 files have instruction-line changes (51,995 added/deleted instruction lines in aggregate).
- 2,936 files change `EXTERN` declarations: 6,378 removed and 3,867 added lines.
- `PUBLIC` declarations: 514 added and 384 removed.
- 1,254 files add data directives. Across the diff there are 64,489 added `DB`/`DD`/`DQ` lines (60,095 `DB`, 1,131 `DD`, 3,263 `DQ`) and 1,070 removed data-directive lines. There are also 4,676 added `ALIGN` lines.
- 2,666 files change warning comments: 12,044 added and 14,203 removed warning-comment lines.
- 1,048 files contain `MOVAPS`/`MOVUPS` changes. Aggregate token changes are 10,972 removed `MOVAPS`, 9,936 added `MOVUPS`, 1,154 added `MOVAPS`, and 90 removed `MOVUPS`; these are not guaranteed one-to-one pairs.
- 346 distinct `FUN_<address>` identities have changed decorated-name sets.

## Findings by Root Cause

### 1. Runtime-initialized callback slots lose exact named bindings

**Artifacts:** data owner `recode/asm/data_rva_140288200_part_8.inc` and 486 direct-fixed caller artifacts (485 unique `.asm` callers plus the owner `.inc`). The complete original caller mapping and replacement counts are in [`Modified_Artifact_Index.md`](../build/courier_shift_fixes/callback-global-resolution/Modified_Artifact_Index.md). That source index is intentionally linked instead of copying hundreds of filenames into this report.

The direct fix introduced exact QWORD labels for five runtime-initialized callback slots:

| Slot VA | Offset from `recode_data_virtual_start` | Direct-fix symbol |
|---|---:|---|
| `0x14028F948` | `0x7748` | `recode_dat_14028f948` |
| `0x14028F950` | `0x7750` | `recode_dat_14028f950` |
| `0x14028F958` | `0x7758` | `recode_dat_14028f958` |
| `0x14028F960` | `0x7760` | `recode_dat_14028f960` |
| `0x14028F968` | `0x7768` | `recode_dat_14028f968` |

**Before/direct-fix form:** the owner exports `PUBLIC recode_dat_14028f950` and defines `recode_dat_14028f950 LABEL QWORD`; a caller declares `EXTERN recode_dat_14028f950:QWORD` and reads `[recode_dat_14028f950]`.

**Current regenerated form:** the exact per-slot `PUBLIC`/`LABEL` exports are gone, while the slot bytes remain at asserted section offsets. Callers now use `[recode_data_virtual_start + 7750h]` (and equivalent offsets for the other slots). Thus the generated expression may compute the same VA, but cross-file references no longer use an exact named slot symbol. The fix index records 958 replaced operands across 486 copies.

**Why it matters:** these slots are runtime-initialized. Correctness requires the generated references to land on the writable slot storage, not merely on a nearby symbol or on a copied initial value. The exact-label patch made ownership and identity explicit. Section-base-plus-RVA can be equivalent, but only if the base, RVA, section placement, and linked image agree.

**Materializer direction:** preserve data-object identity across section chunking and expose a stable label for a referenced object even when it is a runtime-initialized pointer. If the intended generic representation is base-plus-RVA, verify its effective linked VA and keep the object writable. Do not copy pointer bytes as an alternative to referring to the runtime object.

**Representative callers:** `recode/functions/_global/FUN_14/FUN_1400/FUN_14007E/FUN_14007E44/FUN_14007E440/FUN_14007E440.asm` (two operands), `.../FUN_14007E6F0/FUN_14007E6F0.asm`, and other callers listed by exact slot in the linked index. The data owner is the critical paired artifact.

**Current status:** representation changed broadly; the slot offsets/bytes remain. This is a material linkage/addressing delta, but this inspection alone does not establish that the final linked address is wrong.

### 2. Two switch dispatches reference jump-table bytes that regeneration omits

The direct-fixed artifacts contain 60 switch tables across 13 functions (667 DWORD entries). In current output, 57 local tables match their expected target sequences; one additional table is emitted as global data (`recode/globals/text/switchD/n_1400f1255/default.asm`, 9 DWORDs). Two 10-entry tables (20 DWORDs total) are absent from both local and global generated output.

#### Missing table at `0x14002D244`

- Function: `recode/functions/_global/FUN_14/FUN_1400/FUN_14002C/FUN_14002CF6/FUN_14002CF60/FUN_14002CF60.asm`.
- Direct-fix table label: `_recode_jt_ram_14002d244`.
- Direct-fix entries: `L_ram_14002d000`, `L_ram_14002d005`, `L_ram_14002cff6`, then `L_ram_14002d000` seven times.
- Current dispatch at `L_ram_14002cfe9` loads `dword ptr [R9 + RDX*4h + 2D244h]`, adds the image base in `R9`, then jumps. The regenerated function contains the dispatch but emits no corresponding table/global.
- The case body at `0x14002CFF6` is present, so the demonstrated missing content is table data, not that case?s code.

#### Missing table at `0x140070FF0`

- Function: `recode/functions/_global/FUN_14/FUN_1400/FUN_140070/FUN_14007027/FUN_140070270/FUN_140070270.asm`.
- Direct-fix label: `_recode_jt_ram_140070ff0`.
- Direct-fix entries: `L_ram_1400704c3`, `L_ram_1400704a0`, `L_ram_1400704b1`, then `L_ram_1400704c3` seven times.
- Current dispatch at `L_ram_140070494` reads `[RSI + RDX*4h + 70FF0h]`; no local table/global is emitted. The case bodies at `0x14007048f`, `0x1400707c2`, and `0x140070a98` are present.

**Likely general cause:** analysis knows the indirect branch/code destinations but the data materialization path fails to carry the complete switch-table object into the output. A dispatch that computes image-base + table RVA + scaled index is not self-contained if the table bytes were omitted.

**Materializer direction:** use analyzed indirect-branch/table ranges to materialize every entry and preserve relative-entry interpretation and default/repeated targets. Add tests for tables addressed through a base register plus scaled index, tables outside ordinary `.rdata`, repeated case targets, and tables whose target functions already exist. Verify the table bytes and resolved destination sequence, not merely that the source assembles.

**Other representative table files:** `FUN_14003D210.asm` and `FUN_140060F70.asm` retain their tables and associated lookup data; `FUN_1400F1130.asm` resolves through a generated global. The other manually touched switch files include `FUN_1400587C0.asm`, `FUN_140058AC0.asm`, `FUN_14008F830.asm`, and `FUN_14009BE00.asm`. The full direct-fix source catalog is [`2026-12-05_01-02-31_courier-shift-runtime-fix-catalog.md`](2026-12-05_01-02-31_courier-shift-runtime-fix-catalog.md).

**Current status:** two tables are confirmed missing; the other 58 table payloads/target sequences were found in current local or global output.

### 3. Byte lookup tables: data now exists under generated local labels

Two manual byte-table restorations survive regeneration as local generated data; labels changed, but payload bytes were compared exactly:

- `FUN_14003D210.asm`: the 246-byte map at `0x14003DB04` is addressed through `IMAGEREL L_rdata_ram_14003db04`; the current 246-byte payload matches the hand-fixed bytes.
- `FUN_140060F70.asm`: the 246-byte classification/JSON lookup map at `0x14006190C` is addressed through `IMAGEREL L_rdata_ram_14006190c`; all 246 bytes match.

**Interpretation:** these are successful generic materializations of previously copied data. Do not require manual label spellings; test content, source address, and effective operand address.

### 4. Address resolution and local rdata copies changed representation

This group includes both cases where a global/section-relative expression appears to preserve the address and cases where bytes are moved into a function-local MASM data fragment. These need linked-address/data-identity validation.

- `FUN_14015D8C0.asm`: the direct fix resolves references to `DAT_1402A0D00` through `IMAGEREL recode_data_virtual_start + 18B00h`. Current regeneration uses the same base-plus-offset form for those references. Separate `+29E8E0h` references target another table and must not be conflated with this object.
- `FUN_140001000.asm`: a direct form references `?RTTI_Type_Descriptor + 50h` with a nearby-global fallback annotation; regenerated output uses `recode_data_start + 40E8h` and a section-start fallback annotation. These may calculate the same VA, but that equivalence has to be proved from the final section base and source RVA.
- `FUN_14007E440.asm`: some mangled vftable-plus-offset references are replaced by local `L_rdata_ram_...` labels and appended `DB` payload. Even when bytes match, this changes ownership and can duplicate data or break pointer identity/shared references. Check alignment, relocation fields, object extent, and references from other functions.

**Materializer direction:** resolve references to known globals as references to the global object; preserve true data-object identity. For genuinely unresolved addresses, retain the requested strict error behavior instead of silently substituting copied zero bytes or an unjustified nearest symbol. For fallbacks that remain valid by design, emit diagnostics and verify their computed effective address. Distinguish an address-only `LEA` target from a memory read when determining required bytes, but never invent a local duplicate when a matching global exists.

### 5. SIMD alignment: retain unaligned-safe instructions

- `FUN_1400563C0.asm`: the manual correction changes the access at RAM `0x140056660`, `[RBP-20h]`, from `MOVAPS` to `MOVUPS`. Current output still has `MOVUPS XMM0, xmmword ptr [RBP + -20h]`, so this known correction survives.
- `FUN_14007E440.asm`: the regenerated diff also changes stack SIMD save/restore operands; inspect the exact stack alignment and prologue before accepting any `MOVUPS`?`MOVAPS` transition.
- The broad diff contains SIMD mnemonic movement in 1,048 files. `MOVAPS` requires aligned memory operands; `MOVUPS` supports unaligned operands. These counts are broad deltas, not paired replacements, so each changed instruction needs its own alignment evidence.

**Materializer direction:** preserve the decoded mnemonic and operand semantics. If instruction normalization changes aligned/unaligned variants, base that decision on proven effective-address alignment and test stack adjustments/prologues that establish or break alignment.

### 6. Shared-tail thunk correction remains in generated code

- `FUN_140156120.asm`: the thunk at original address `0x1400F97C0` still jumps to `?FUN_140156290@@YA_KXZ` in current output; the semantic correction survives, though the manual marker/comment is gone.
- `FUN_1401216E0.asm` occurs in both callback and shared-tail fix folders. The shared-tail index says its independent export adjustment was superseded; it is not two separate runtime fixes.
- `FUN_140218EB0.asm` from the shared-tail folder has a comment-only change and no separate tail-export repair.

**Current status:** the representative tail thunk persists. Treat the duplicate/superseded artifact as provenance, not as an additional independent defect.

### 7. TLS directory fix persists; diagnostic title change is intentionally reverted

- `recode/asm/rdata_part_18.inc` still has `PUBLIC _tls_used`, `_tls_used LABEL BYTE`, and `CHECK_OFFSET recode_rdata_start, 2EF00h`. This part of the manual TLS layout fix survives regeneration.
- `recode/asm/rdata_part_2.inc` changes a 24-byte UTF-16 title from `" Westbridge"` to `" ReCodeTest"` in the direct artifact. Regeneration restores `" Westbridge"`. This was a diagnostic window-title marker, not a game-runtime repair; its removal is expected and should not be ported into ordinary materialization.

The same `rdata_part_18.inc` has separate mangled function-symbol changes, discussed below; do not attribute those to the TLS declaration.

### 8. Decorated function names and external symbol declarations changed broadly

There are 346 distinct function-address identities with different decorated-name sets between committed and regenerated artifacts. Examples include:

- `?FUN_14020ad30@@YAEXZ` ? `?FUN_14020ad30@@YA_KXZ`
- `?FUN_14020b550@@YA_KXZ` ? `?FUN_14020b550@@YAIXZ`
- Related declarations/records change in `recode/asm/pdata.asm`, `rdata.asm`, and `rdata_part_18.inc`.

The suffix encodes return/parameter types and calling-convention signature information. A name change changes the linker identity; depending on the real signature, it can also signal an ABI mismatch. Verify against original code/data, recovered C++ prototypes, call-site register use, stack cleanup, and return-value use. Do not assume the names are cosmetic or that every newly inferred prototype is correct.

Across 2,936 files there are 6,378 removed and 3,867 added `EXTERN` lines. `PUBLIC` declarations have 514 additions and 384 removals. Some churn is explained by changed decorated names or moving data local; some changes visibility/resolution directly. Review call-symbol renames separately from global-data ownership changes.

### 9. Broad data, alignment, warning-comment, and provenance churn

The generated representation moves substantial data among section files and per-function local rdata. The diff adds 64,489 `DB`/`DD`/`DQ` lines, removes 1,070 data directive lines, and adds 4,676 `ALIGN` lines. These are line counts, not net byte counts: directives can change section placement and alignment even when payload bytes are unchanged. Compare source VA coverage and final section layout before calling them equivalent.

Warning-comment deltas are also broad: 12,044 warning lines added and 14,203 removed across 2,666 files. A comment is not executable logic, but a new/removed warning often accompanies a changed resolver path. Inspect the instruction/data expression next to it. In 2,924 files the diff itself is comment/blank-only, including removal of `COURIERSHIFT_FIX` markers; those individual files do not show instruction or data changes in the textual diff.

### 10. Untracked generated global assembly files

These eight files are reported by `git ls-files --others --exclude-standard`; they are not part of the tracked 6,314-file diff:

- `recode/globals/data/Concurrency/details/stl_condition_variable_interface/default.asm`
- `recode/globals/data/JPH/BodyLockInterfaceLocking/default.asm`
- `recode/globals/data/nlohmann/json_abi_v3_12_0/detail/invalid_iterator/default.asm`
- `recode/globals/data/std/_Ref_count_obj2_std/mutex/default.asm`
- `recode/globals/data/std/basic_ios_char_std/char_traits_char__/default.asm`
- `recode/globals/data/std/logic_error/default.asm`
- `recode/globals/rdata/_global/default.asm`
- `recode/globals/text/switchD/n_140094537/default.asm`

These are newly untracked outputs, not regenerated-vs-committed changes. Their owning generated `.cpp`/`.h` files are not included in this untracked list (they may be ignored or absent); check project source configuration separately before linking.

## Problems and Resolutions

- **The saved fix corpus is smaller than the live diff.** The 506 direct-fix copies explain known runtime repairs, while the worktree has 6,314 changed artifacts. **Resolution:** the report describes both the broad regenerated-output deltas and the known runtime-fix groups; it does not imply every changed line came from a manual fix.
- **A stale helper could conflate an older sibling tree with the current project.** **Resolution:** all current-state claims above are based on `C:\RE\projects\courier-shift` at `e46ce4f9` plus its live diff. Eleven non-matching saved copies are treated as provenance caveats.
- **Textual replacement can look like a semantic fix even when only a label changes.** **Resolution:** the report separates byte-for-byte preserved tables and equivalent-address candidates from confirmed missing jump-table payloads. Address/layout candidates remain unverified until final link/image comparison.
- **Large path-by-path output obscures the useful categories.** **Resolution:** per the user?s direction, this report gives representative files and exact examples per cause, preserving aggregate counts and references to existing full artifact indexes instead of generating a thousands-of-lines appendix.

## Validation

No tests, builds, links, decompilation, or game execution were run. This was an artifact-diff audit only, and the active implementation task is deferred.

| Check | Command / evidence | Result |
|---|---|---|
| Checkout identity | `git rev-parse --short HEAD`; `git branch --show-current` in `C:\RE\projects\courier-shift` | `e46ce4f9`; `main` |
| Tracked diff size | `git diff --shortstat` | 6,314 files; 129,314 additions; 65,600 deletions |
| Changed paths/types | `git diff --numstat -z` | 6,278 `.asm`; 36 `.inc`; all under `recode/` |
| Untracked output | `git ls-files --others --exclude-standard -z` | 8 untracked `.asm` files |
| Runtime-fix mapping | Parsed `Modified_Artifact_Index.md` and checked current artifacts | 506 copies / 505 unique targets; 958 callback operand replacements |
| Jump-table audit | Compared direct-fix entries with current local/global table output | 58/60 present with matching targets; two 10-entry tables absent |
| Lookup-map payloads | Compared current bytes at `0x14003DB04` and `0x14006190C` | Both 246-byte maps match exactly |
| SIMD correction | Inspected `FUN_1400563C0.asm` at `0x140056660` | `MOVUPS` remains |
| Runtime/build validation | Not requested for this report-only turn | Not run |

Representative commands:

```powershell
git -C C:\RE\projects\courier-shift rev-parse --short HEAD
git -C C:\RE\projects\courier-shift branch --show-current
git -C C:\RE\projects\courier-shift diff --shortstat
git -C C:\RE\projects\courier-shift diff --numstat -z
git -C C:\RE\projects\courier-shift ls-files --others --exclude-standard -z
```

## Performance and Process Reflection

- Wall-clock time from report creation to final audit update: approximately 26 minutes 44 seconds, including the user?s scope correction and tool interaction. The expensive repository enumeration commands completed in roughly 4?6 seconds each; no builds or tests were run.
- Investigation time was spent on aggregate Git inventory, mapping saved fixes, and checking representative function/data deltas. Report editing took several minutes. Exact per-stage durations were not captured, so finer estimates would be speculative.
- One initial `git status --short` emitted an excessively large status/warning stream. Follow-up queries used bounded counts and machine-readable `--numstat` output. This cost roughly a minute of avoidable output handling.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation work occurred.
- The report avoids repeating a full-file inventory because the user asked for a compact grouped account with several examples in each group. Existing fix indexes are linked for the original per-artifact provenance.

## Final Outcome

The report groups the observed regenerated-vs-committed differences by cause, gives concrete old/new examples, and distinguishes confirmed missing jump-table payloads from data/label changes that appear equivalent but still require final linked-address verification. It also identifies broad mangling, linkage, SIMD, data-layout, comment, TLS, diagnostic-title, and untracked-output changes. The MASM implementation task remains deferred; this report does not claim the regenerated output compiles, links, or runs successfully.
