# Iteration 4 Migration MASM Validation

## Task Statement

Perform iteration 4 as validation only in `C:/RE/re` and `C:/RE/re-vscode`. The implementation is ready: unresolved exact standalone memory operands can relocate through a stable section-address anchor, and the section fingerprint is v3 so providers regenerate. This is intended to fix four A2070/raw `.fptable` memory loads in `FUN_140003C30`, `FUN_140003C94`, `FUN_140003CB0`, and `FUN_140003DA4`, targeting `0x14001a0d0`, `0x14001a018`, `0x14001a090`, and `0x14001a0a0` respectively.

Immediately release task-owned backend locks, launch the tracked `pnpm run dev:extension:migration` profile without `--project-dir` (a fresh migration is required for the new section-label providers), complete full decompilation, and wait until all queues drain. Verify `.fptable.asm` exports `recode_section_14001a000_72616d`, `FUN_140003CB0` uses `[recode_section_14001a000_72616d + 090h]`, and the recursive call in `FUN_140001150` remains lowered to a local label. Compile and link all 395 ASM-only inputs with the two DEF-derived import libraries. No C++ or header compilation, force-link flags, or unresolved-symbol suppression is permitted. Do not change implementation code or generated function ASM.

Append iteration 4 to `tasks/2026-11-26_00-57-38_migration_asm_build.md`, including exact errors or, on success, the actual executable path, size, flags, and timings. After successful linking, run focused tests, at minimum `build.bat source_materialization --test --gtest_filter=MasmDataSectionMaterialization.*:MasmMaterialization.*:MsvcNameMangler.*` and the targeted `NativeFunctionReportGeneration` E2E test; also run the previously requested focused project-queue and RPC MASM tests sequentially when possible. Report failures immediately to the main agent via the board. Keep this task's separate English execution report, preserve prior history, and do not stage or commit.

## Execution Timeline

- 2026-11-26 02:30:40 UTC: Began iteration-4 validation; checked board, process list, RPC discovery, and free disk before fresh profile startup.

## Implementation Details

- No implementation changes are planned. This pass uses a fresh bundled-GZF migration because section fingerprint v3 must regenerate providers; build logs, generated source artifacts, and report updates are validation outputs.
- The existing execution history remains in [`2026-11-26_00-57-38_migration_asm_build.md`](2026-11-26_00-57-38_migration_asm_build.md), [`2026-11-26_01-56-03_iteration-2-migration-validation.md`](2026-11-26_01-56-03_iteration-2-migration-validation.md), and [`2026-11-26_02-18-07_iteration-3-migration-validation.md`](2026-11-26_02-18-07_iteration-3-migration-validation.md).

## Problems and Resolutions

- Pending validation. Record all encountered issues, causes, attempted resolutions, and final status.

## Validation

- Pre-launch state: no live ReCode RPC instances, no backend/Ninja/profile build process, and 27.11 GiB free on C:.
- Fresh profile, complete migration/decompilation queues, section/function label assertions, 395-input Ninja/MSVC link, and conditional focused tests: pending.
- No implementation edits, generated function ASM edits, staging, or commits have been made.

## Performance and Process Reflection

- Record wall-clock duration; time spent investigating, building, waiting, editing reports, and testing; command counts/durations; retries and causes; focused-test results; and concrete process improvements when finalizing.

## Final Outcome

- Pending iteration-4 fresh migration, ASM-only link, and conditional focused tests.
