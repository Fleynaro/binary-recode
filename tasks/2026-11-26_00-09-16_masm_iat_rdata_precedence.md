# MASM IAT Reference Precedence

## Task Statement

Fix generated MASM so a PE import-address-table (IAT) slot that is also represented as read-only data is emitted through the exact import linker symbol instead of a private copied byte label. The user attached a screenshot of `snapshot::kernel_api` calling `GetTickCount` through `[L_rdata_ram_14000c008]` while the same address was copied into `recode_masm_rdata`, despite the existing `__imp_GetTickCount` global. Preserve the undecorated `__imp_*:QWORD` form, use existing project references rather than instruction-text/address-specific recovery, and validate the affected function plus every generated `.asm` after full decompilation. The user requested final validation in `dev:extension:migration`.

## Execution Timeline

- 2026-11-26 00:09 UTC: Started investigation from the reported migration output and screenshot.
- 2026-11-26 00:13 UTC: Ran the focused RPC regression against the compact fixture; it did not contain `snapshot_kernel_api`. Added the test name to the existing expanded-fixture allowlist for investigation.
- 2026-11-26 00:15 UTC: The expanded PE fixture exposed a spelling-only test mismatch (`QWORD PTR` versus rendered `qword ptr`); after correcting the assertion, the test passed with the then-current absolute-operand fallback.
- 2026-11-26 00:18 UTC: The first full migration profile reproduced the screenshot. SQLite showed the IAT symbol at `0x14000C008` as `kind=data`, `source=import`, `name=__imp_GetTickCount`.
- 2026-11-26 00:20 UTC: Excluding imported slots from `.rdata` byte copying revealed that nearest-global ownership could still replace the exact import with `guard::dispatch_icall + 0xc08`.
- 2026-11-26 00:27 UTC: A complete migration run showed the `.rdata` copy was gone but the nearest-global override remained. Inspection of `references_projection` then confirmed two existing incoming references to the IAT slot, including the `snapshot::kernel_api` call.
- 2026-11-26 00:32 UTC: Removed the instruction-text parser and synthetic-reference path to honor the existing-reference design. Also removed the PE-fixture regression test after it demonstrated that this PE fixture has no reference edge for its absolute IAT operand; retaining it would test a different input contract.
- 2026-11-26 00:34–00:40 UTC: Rebuilt the backend and launched the final `dev:extension:migration` profile.
- 2026-11-26 00:41 UTC: GZF import and function indexing completed. Started full decompilation for task 666.
- 2026-11-26 00:42 UTC: Decompilation artifacts were present for all 356 function `.cpp` and `.asm` files. Final output used the exact import external and contained no screenshot-address fallback.
- 2026-11-26 00:45 UTC: Scanned all 393 generated `.asm` files and checked the final migration database for the import symbol and its references.
- 2026-11-26 00:50 UTC: Reviewed the final diff and ran `git diff --check` successfully.

## Implementation Details

- In [`runtime/rpc/backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm), imported symbols are recognized both as ordinary external imports and as GZF `data/import` symbols whose linker name starts with `__imp_`. Exact references to those symbols take precedence over local read-only byte copies and nearest-global ownership.
- The MASM renderer in [`services/source_materialization/src/masm/masm_materialization.cppm`](../services/source_materialization/src/masm/masm_materialization.cppm) retains the existing import-pointer rendering: undecorated `EXTERN __imp_Name:QWORD` and indirect `CALL/JMP qword ptr [__imp_Name]`.
- No absolute-operand parser or address-specific fallback remains in the RPC MASM path. The GZF target already has exact reference rows; the fix preserves that identity through symbol resolution.
- An initially added regression test targeted a PE fixture with no projected reference from the instruction to its IAT slot. That test was removed instead of introducing instruction-text parsing to make it pass. The final end-to-end GZF migration run is the acceptance check for this specific case.

## Problems and Resolutions

- **GZF symbol classification differed from PE-loader output.** GZF records this IAT entry as `data/import`, while the resolver initially considered only `external/import`. The import predicate now covers both representations while requiring the conventional `__imp_` name for imported data, avoiding unrelated imported data aliases.
- **Nearest-global resolution shadowed the exact IAT symbol.** The exact import reference now bypasses both the local read-only copy and the nearest-owner fallback.
- **The focused PE fixture lacked an address reference edge.** After removing the absolute-operand parser, the test correctly emitted the raw absolute operand for that fixture. The GZF project has the reference rows needed by the requested behavior, so the nonrepresentative test was removed rather than used to justify a special case.
- **Assembly-only link validation did not produce an executable.** The migration project selected 393 `.asm` files with headers and C++ excluded. Visual Studio's MASM task failed before compiling because it did not create nested object directories for sources outside its CMake source directory. A Ninja attempt assembled all selected MASM files, but its default MASM linker invocation failed; a temporary C++ linker-driver experiment reached `link.exe` and reported 133 unresolved symbols, including globals intentionally left in C++ files and PE metadata symbols. No repository change was kept for this unrelated build path. Under the stated ASM-only selection, a linked executable remains unverified/unavailable.
- A cleanup command for the temporary short-path assembly build copy was rejected by command review. The generated validation copy remains outside the repository; its source copy was about 6 MB before build intermediates.

## Validation

- `cmd /c build.bat rpc`: passed; 10.6 seconds on the first incremental validation build. The final `dev:extension:migration` command also rebuilt the backend successfully.
- `pnpm run dev:extension:migration`: final run succeeded in preparing and launching the extension host and importing the bundled GZF fixture. The project reached `analysisStatus=ready`; indexing reported 356 total and 356 eligible functions. `taskQueue/status` reached `pendingFunctions=0`, and all 356 function `.cpp` and `.asm` files were present. The parent run snapshot still reported `retry_wait/yielded` even though there were no pending functions and artifacts were present.
- Final `snapshot/FUN_1400014B0/FUN_1400014B0.asm` contains:
  - `EXTERN __imp_GetTickCount:QWORD`
  - `CALL qword ptr [__imp_GetTickCount]`
  - no `L_rdata_ram_14000c008` copy and no `guard::dispatch_icall + 0xc08` substitution.
- Read-only SQLite inspection of the final project confirmed `__imp_GetTickCount` at `0x14000C008` as `data/import`, with two incoming reference rows, including one from the `snapshot::kernel_api` call site.
- PowerShell audit over all 393 generated `.asm` files: 114 `__imp_*:QWORD` declarations, 123 indirect `CALL`/`JMP` operands using `__imp_*`, zero decorated `?__imp_` declarations, and zero instances of the two screenshot fallback forms.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotImportedCallDoesNotCopyItsIatSlotIntoMasmReadOnlyData` first failed quickly because the active backend held build DLLs open. After closing the task-owned migration host, the build completed, but the PE-fixture test failed because its instruction had no reference edge; the generated output retained `[14000C008h]`. This was a fixture mismatch, not a regression in the GZF reference path.
- Intermediate direct execution of the focused test passed before removing the text parser, but it is not counted as final validation because that code path was later removed.
- Assembly-only build experiments: the Visual Studio batch failed at the first MASM object-directory creation; two Ninja attempts assembled all 393 MASM inputs but did not link a valid executable (see Problems and Resolutions).
- `git diff --check`: passed.

## Performance and Process Reflection

- Total wall-clock time was approximately 41 minutes (start 00:09 UTC, final review 00:50 UTC). Estimated effort: 12 minutes investigation, 7 minutes editing/review, 15 minutes builds and profile launch, and 7 minutes waiting for full rebuilds, migration, and decompilation.
- The focused RPC build/test was attempted several times because the fixture selection and reference coverage changed during diagnosis. One full test build recompiled roughly 500 CMake steps and took about 2.5 minutes; the migration profile then performed a separate backend build. The full profile was retained for final acceptance because it imports the actual GZF data and references absent from the PE fixture.
- Assembly-only experiments ran only after the complete generated source set was available. Visual Studio and Ninja were compared to distinguish source syntax from generator/linker limitations. No unrelated linker workaround was committed.
- No parallel agents or worktree operations were used. A faster future path is to inspect the imported reference rows before adding a PE-fixture regression and to avoid building the unrelated assembly-only executable when the active acceptance criterion is the GZF IAT reference.

## Final Outcome

- The reported `snapshot::kernel_api` IAT call now resolves through the existing reference to `__imp_GetTickCount`; the private byte-copy and neighboring-global substitution are absent. All 393 generated `.asm` files passed the import-form and screenshot-fallback scan after full GZF decompilation.
- The final migration profile remains launched for inspection. The assembly-only executable was not produced: strict `.asm`-only linking still has unresolved global and metadata symbols, as detailed above. This task therefore validates the IAT-reference fix and generated MASM output, not an executable image.
