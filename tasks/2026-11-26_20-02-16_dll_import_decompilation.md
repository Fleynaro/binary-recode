# Execution Report: DLL Import Decompilation Regression

## Task Statement

Compare how DLL imports and the function `FUN_1400014B0` are represented in `dev:extension:migration` and `dev:extension:test_analyzers_integration_no_pdb`. Investigate why the DLL call now decompiles incorrectly and why the corresponding `.asm` companion is empty or incorrect. Use the attached screenshots as evidence: one shows `FUN_1400014B0.cpp` calling a synthetic `func_0x00014000c008()` instead of `GetTickCount`; the other shows the `.asm` call targeting `[14000C008h]` with a comment naming `KERNEL32_DLL::__imp_GetTickCount`. Compare the import/global/function metadata between profiles, identify whether the recent import/IAT change caused the regression, fix it, and validate the result.

## Execution Timeline

- **2026-11-26 20:02 UTC** — Started comparison and inspected the supplied screenshots and launch-profile definitions.
- **Comparison** — Ran the standard `dev:extension:migration` profile on its bundled PDB GZF in a fresh folder and compared it with the completed no-PDB migration. Verified both staged EXEs have SHA-256 `0eb606fc5b1ffbeb8aae32a240ce764c8cf731deefb6a31afc3c7f23db9e5532`.
- **Root cause** — Baseline `__imp_GetTickCount` is a RAM/global-namespace symbol, while the no-PDB synthesized IAT symbol had been placed in `KERNEL32_DLL`. The import function itself correctly belongs to `KERNEL32_DLL`. Before the change, the same caller decompiled as `func_0x00014000c008()`; baseline resolves it as `KERNEL32_DLL::GetTickCount()`.
- **Fix** — Changed synthesized IAT globals to the empty/global namespace, matching the PDB profile's archived `__imp_*` symbol convention; retained the imported function in its DLL namespace. Rebuilt, ran the GZF tests, and migrated the no-PDB GZF into a fresh folder.
- **2026-11-26 20:14 UTC** — Confirmed the regenerated no-PDB decompiler result resolves the call and finalized the report.

## Implementation Details

[`gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) now emits a synthesized `__imp_<name>` RAM `GLOBAL_VAR` with an empty namespace. The external imported function remains in the library namespace. This matches the baseline where `__imp_GetTickCount` is global and `GetTickCount` is `KERNEL32_DLL::GetTickCount`; it also allows the decompiler to resolve an indirect call through the IAT to the import function name.

## Problems and Resolutions

- The first attempt to rebuild after the source edit failed because the two comparison backends launched for this task still held `recode-backend.exe` and `abseil_dll.dll` open. Stopped only those task-owned backend processes and reran the profile successfully.
- A first unsupported exploratory `function/get`/table query and a direct unauthenticated HTTP call failed; switched to the documented bearer-authenticated local RPC endpoint and the actual SQLite schema. No project data was deleted.

## Validation

- `cmd /c build.bat migration --test` — passed; 1/1 `ghidra_gzf_migrator_tests`, CTest 4.47 s, whole command about 45 s including incremental C++ module rebuild.
- `pnpm run dev:extension:migration` — launched the standard migration profile against its bundled GZF into `C:\RE\projects\test_analyzers_integration_migration_compare_20261127`; migration completed. It produced 414 functions and 4,828 symbols.
- `pnpm run dev:extension:migration` with the existing no-PDB project selected in ready mode confirmed the pre-fix decompiler output. The `decompiler/get` API returned `uVar1 = func_0x00014000c008();`.
- `pnpm run dev:extension:test_analyzers_integration_no_pdb` — passed after the fix, with its project path temporarily redirected to `C:\RE\projects\test_analyzers_integration_no_pdb_iat_namespacefix_20261127`. The GZF migration completed. SQLite confirms `__imp_GetTickCount` at `0x14000c008`, namespace `''`, kind `data`; `GetTickCount` remains an imported function in `KERNEL32_DLL` at that address. The global search index includes the `__imp_GetTickCount` row.
- Authenticated `decompiler/get` against the fresh no-PDB project now returns `uVar1 = KERNEL32_DLL::GetTickCount();`, matching the PDB migration output. The identical EXE SHA-256 in the two project folders confirms this was a GZF import-record difference, not a binary difference.
- The attached ASM screenshot is populated: it shows `CALL qword ptr [14000C008h]` and the `KERNEL32_DLL::__imp_GetTickCount` comment. This is the correct indirect call through the IAT, so no ASM rewrite was needed.
- `package.json` was restored byte-for-byte after profile path overrides (SHA-256 `8CA2CB4C531455879A5AACA4C05CAB6A51861324D340BDDA1D693C06E51D04F8`).
- `git diff --check` and `git diff --cached --check` passed.

## Performance and Process Reflection

- Total elapsed wall time was approximately 12 min 35 s from task start through final validation. Investigation included two-profile SQLite inspection and authenticated backend requests; exact editing versus investigation time is not measurable independently across turns.
- Focused GZF test command ran once after the edit (45 s total, 4.47 s in CTest). The no-PDB profile ran once after the edit. Its frontend launcher rebuilt 206 backend steps because the migration source module changed; elapsed launch/build was about 80 s.
- One backend rebuild retry was necessary because task-owned VS Code profile backends held the binary and a DLL open. One unauthenticated RPC attempt was rejected with HTTP 401; subsequent requests used the local discovery token without printing it. No agent/worktree conflicts occurred.
- The focused migration suite plus the requested real profile check gave coverage for this narrow import-namespace change; the full test suite was not run.

## Final Outcome

The cause was the namespace assigned to the synthesized IAT global: it was incorrectly nested under the imported DLL. The synthesized pointer now matches Ghidra/PDB migration by residing in the executable's global namespace; the imported function keeps its DLL namespace. Both migration profiles contain the same EXE, the pre-fix no-PDB caller used a synthetic function name, and the post-fix `decompiler/get` result resolves to `KERNEL32_DLL::GetTickCount()`. ASM already contained the correct indirect IAT call and required no change.
