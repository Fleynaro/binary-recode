# CourierShift Regenerated Artifact Evidence

## Task Statement

Compare the CourierShift project's committed artifacts at `HEAD` (base commit `bf5e9016` plus the build-configuration change) with the on-disk regenerated artifacts for each distinct `COURIERSHIFT_FIX` family identified by `tasks/2026-12-05_01-02-31_courier-shift-runtime-fix-catalog.md`. Include TLS, callback, text tables, guarded indexed operand, SIMD, and shared-tail families. Report concisely which families appear equivalent or not, with specific lines or expressions and likely practical remaining differences. This is a read-only evidence task: do not run builds and do not edit code, project files, or backup files. The only permitted write is this execution report in the current backend `tasks/` directory. Do not investigate the separate runtime crash at `FUN_1400e2ff0`; do not use UI automation.

## Execution Timeline

- 2026-12-05 20:22 UTC — Began read-only inspection of task catalog and repository status.
- 2026-12-05 20:22 UTC — Confirmed CourierShift `HEAD` is `e46ce4f9` (`build config`), its merge-base is `bf5e9016`, and the commit delta is `.gitignore` plus five `recode/build` configuration/manifest files. The project worktree already contained extensive modified regenerated artifacts.
- 2026-12-05 20:23–20:25 UTC — Compared targeted current `.asm`/`.inc` sections with `HEAD` and the catalog's fix mirror. Checked table operands/data, callback offsets, TLS directory, guard table offsets, SIMD instruction, shared-tail bytes, and title data. No build or runtime process was run.
- 2026-12-05 20:25 UTC — Completed the source comparisons and verified the inspected project files remained in their initially dirty state.
- 2026-12-05 20:26 UTC — Finalized this report and confirmed it is the sole new backend-worktree file.

## Implementation Details

No code, project, or backup files were changed. The only write was this report. Comparison is from the tracked `HEAD` artifacts to the already regenerated project worktree, with the `COURIERSHIFT_FIX` mirror/catalog used to identify expected intent. The unrelated `FUN_1400e2ff0` crash was not inspected.

### Findings

| Fix family | Assessment and evidence |
|---|---|
| Switch/text dispatch tables and omitted cases | **Looks equivalent statically.** Current `FUN_14002CF60.asm` dispatches through `IMAGEREL _recode_jt_ram_14002d21c` at line 160; the second dispatch is emitted at lines 172–181, and local `DD IMAGEREL` tables include the restored targets at lines 784–856. Current `FUN_140058AC0.asm` has local table operands and image-relative targets at lines 163, 188, 379, 407, and 472, with tables at 714–772. Current `FUN_140070270.asm` similarly has local table operands (e.g. line 277) and `DD IMAGEREL` entries from line 2938. The formerly omitted `FUN_14002CF60` blocks remain at labels `L_ram_14002cfe4` and `L_ram_14002cff6`. Regeneration changes generated labels/comments and instruction-length scaffolding, not the visible target-binding scheme. |
| Executable-resident byte lookup tables | **Looks equivalent statically.** In current `FUN_14003D210.asm`, the guarded lookup at line 348 uses `IMAGEREL L_rdata_ram_14003db04`; the `0x00..0xF5` bound is enforced immediately before it at lines 337–341, and the 246-byte table is present at lines 2070–2097. The current source also emits the related byte table at `L_rdata_ram_14003dc24` (line 2100) and indexes it at line 434. Current `FUN_140060F70.asm` indexes `IMAGEREL L_rdata_ram_14006190c` at line 266 and emits the local byte table at line 2278. The generated names differ from the fix mirror's `_recode_switchdata...`/`recode_masm_json...` names, but the table data is embedded and references are relocated locally. |
| Callback-table slots | **Looks address-equivalent, with a maintainability delta.** The catalog's exported `recode_dat_14028f948`…`968` labels are absent in the regenerated owner `recode/asm/data_rva_140288200_part_8.inc`; the zero-filled slots remain at source addresses `0x14028F948`–`0x14028F968` (lines 43–60). Regenerated callers instead use `recode_data_virtual_start + 7748h`, `+7750h`, `+7758h`, `+7760h`, or `+7770h`; for example `FUN_140154240.asm:29` and `FUN_14007E440.asm:100`. These are the exact source offsets from the data section origin `0x140288200`, so the slot identity is preserved if that section-start symbol remains correctly mapped. Practical difference: explicit linker-visible slot symbols and fix rationale were lost; the repeated numeric addends are more fragile if section ownership/layout assumptions change. |
| Guard indexed operand/table | **Looks address-equivalent statically.** Regenerated `FUN_14015D8C0.asm` replaces the RTTI-relative references with indexed forms based on `IMAGEREL recode_data_virtual_start`: the `+166e0h` table is read/written at lines 66, 75 and repeated loop sites, while the guard fallback table is read/written at `+18b00h` (lines 80, 89 and repeated sites). The latter is the section-relative offset of original `0x1402A0D00` from `0x140288200`, matching the catalog correction; the regenerated expression covers the repeated indexed reads/writes rather than just one observed access. Runtime watchpoint evidence in the catalog applies to the prior manual fix, not this exact regenerated output. |
| SIMD alignment | **Equivalent instruction at the reported fault site.** Current `FUN_1400563C0.asm:734` uses `MOVUPS XMM0, xmmword ptr [RBP + -20h]`, the same unaligned-safe 128-bit load as the catalog fix. Nearby `MOVAPS` instructions remain, as expected for unrelated operands; this is a site-specific substitution, not a blanket rewrite. |
| Shared tail entry | **Looks equivalent statically.** Current `FUN_140156120.asm:144–151` includes label `L_ram_1400f97c0`, `XOR ECX, ECX`, and `JMP NEAR PTR ?FUN_140156290@@YA_KXZ`; the earlier address-taking thunk at lines 118–119 jumps to that label. This preserves the tail bytes and target behavior while regeneration gives the thunk a private helper-procedure owner rather than the fix mirror's standalone `?__recode_local_function_ram_1400f97c0...` name. The byte/branch content is present; cross-object linked ownership is not validated here. |
| TLS registration | **Equivalent linker-facing source declaration.** Current `recode/asm/rdata_part_18.inc:10430–10453` retains `PUBLIC _tls_used`, places `_tls_used LABEL BYTE` at the 40-byte TLS directory start, and retains the raw-data start/end, `_tls_index`, and callback-array fields as relocatable `DQ` entries. The fix comment is gone, but the symbol and directory payload remain. No link was run to re-check the emitted PE TLS data-directory for this regenerated state. |
| Diagnostic window-title text | **Not equivalent, but cosmetic.** Current `recode/asm/rdata_part_2.inc:446–449` contains UTF-16 `" Westbridge"`; tracked `HEAD` contained the same-sized `" ReCodeTest"` slot (the diff at this location removes the marker and restores `Westbridge`). The slot remains 24 bytes and later offsets are unchanged. This loses only the rebuilt-executable identification aid, not a runtime repair. |

**Practical remaining differences:** regeneration strips many `COURIERSHIFT_FIX` comments and replaces some manually named symbols with section-base-plus-offset expressions. The table, byte map, callback, and guard examples inspected still point at the intended relocated bytes, but the numeric callback/guard addends depend on stable section-start semantics. The title is the only observed content-level mismatch and is diagnostic-only. Static source equivalence does not establish that the newly regenerated link has the correct PE TLS directory or that the regenerated executable runs.

## Problems and Resolutions

- The first shell search command (`rg`) failed immediately because `rg` is unavailable in the PowerShell command environment. Repeated searches used the provided repository Grep tool instead; no file was changed by the failure.
- `git diff` emitted line-ending warnings for files with LF endings, noting Git may normalize them to CRLF on a future write. The comparisons were read-only and did not trigger such writes.

## Validation

- Confirmed base relationship with `git merge-base HEAD bf5e9016`; result was `bf5e9016`. `git diff --name-only bf5e9016..HEAD` listed only `.gitignore` and five `recode/build` configuration/manifest files.
- Compared generated project files using read-only `git diff --no-ext-diff --unified=2 HEAD -- <path>` and direct source reads/searches. Exact snippets and paths are listed above.
- The project worktree was dirty at task start. A final targeted `git status --short -- <inspected paths>` showed those project artifacts remain modified, as they were on entry; no project or backup content was written by this task.
- No build, tests, PE inspection, runtime launch, crash investigation, or UI automation was run, per the user's read-only/no-build/no-runtime scope.

## Performance and Process Reflection

- Total wall-clock duration: 4 minutes 20 seconds, from the supplied 20:22:27 UTC task start to the 20:26:47 UTC final status check.
- Investigation: approximately 3 minutes 45 seconds; report edits: approximately 35 seconds. Builds, tests, runtime checks, and waiting: 0 seconds and 0 runs.
- Focused static comparison only was used because builds/runtime were expressly prohibited. One initial shell search failed (<1 second) due to missing `rg`; the specialized Grep tool avoided further setup. Git diff operations succeeded; their exact duration was not separately measured and was under the overall 4:20 wall clock.
- No agents, parallel worktrees, rebases, or blocked files were involved. The project already had numerous generated changes, so all project edits were left untouched.
- A future evidence pass could shorten review time by preserving a machine-readable index of marker locations and retaining stable generated slot labels, rather than requiring broad searches of the regenerated tree.

## Final Outcome

The requested fix families were statically compared. Tables/byte lookups, callback slot addressing, guard indexed addressing, the SIMD substitution, shared tail, and TLS source registration appear equivalent to their catalog fixes in the inspected regenerated artifacts. The diagnostic title differs and has reverted to `Westbridge`. Residual uncertainty is limited to link/runtime behavior not exercised under the requested constraints, plus the reduced robustness/readability of numeric callback/guard offsets. No work was done on `FUN_1400e2ff0`.
