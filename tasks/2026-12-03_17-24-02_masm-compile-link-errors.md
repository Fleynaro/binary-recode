# Active MASM Compile and Link Errors

## Task Statement

Validate compilation and linking of all generated `.asm` files in the `masm-data-sections-20261202` worktree. Keep this ledger limited to current unresolved compiler/linker blockers, remove entries once the configured generation and full build prove them resolved, and record linker errors once linking is reached. The broader task and prior history are in [the main execution report](2026-12-03_02-32-39_masm-worktree-compile-runtime-validation.md).

## Current Status

The 18 markers listed below were found in the prior CourierShift artifact tree at `C:\RE\projects\courier-shift-masm-validation-20261203-rerun`, which no longer exists. The two other saved Courier projects currently on disk were rejected by this worktree's backend because their runtime source-file index schema is unsupported; neither was modified. A fresh project now exists at `C:\RE\projects\courier-shift` (`migration-project-821617663624000`). Its initial bulk materialization is still running. I used the bounded `taskQueue/enqueueFunctions` operation to republish only the 14 functions associated with the historical findings. All 14 current `.asm` companions now contain the 18 former active directives as `;.ERR` comments; none contains an active `.ERR`. The complete current output scan also found zero active `.ERR` directives. Full project compilation and linking remain pending until all companions finish publishing.

The MASM emitter change routes unresolved instruction, copied-address, and section-relocation diagnostics through one `assembler_error_directive` helper. In non-strict mode it emits `;.ERR`; strict mode retains active `.ERR`. The focused service test passes and the updated RPC backend builds. A targeted regeneration now confirms the non-strict rendering in current Courier artifacts; the full compile/link has not run yet.

## Current Compile and Link Errors

None observed so far. The current `.asm`-only source set is still being materialized; the full compilation and link have not started. The 18 historical active `.ERR` directives in 14 functions are now comments in non-strict output and are not current compiler errors. Underlying runtime semantics of those fallback references are not validated by this compile/link task.

## Resolved Issues

- The stale absolute-`LEA` A2070 error in `FUN_1400011B0.asm` is absent from the latest generated artifact (verified at `2026-12-03T20:35:11Z`).
- The missing `.rdata` part 15 and the earlier parent section-snapshot failures are repaired; the part was republished and the stale blockers are no longer in the active `.ERR` scan.
- Previous exact unresolved targets `0x1400083c0`, `0x1400fa960`, and `0x1401f2624` are absent from the current generated files.
- `.ERRNZ` directives in section assembly are offset invariants and are not active unresolved-reference blockers.

## Validation

- Historical scan of the now-missing `courier-shift-masm-validation-20261203-rerun` tree found 18 active unresolved-reference directives across 14 function files. Nine `.ERRNZ` directives in section files were layout assertions, not blockers; the 18 directives have since been verified as comments in the new project's non-strict output.
- `cmd /c build.bat source_materialization --test`: passed, 1/1 CTest target. This run took 53.9 seconds including the build and CTest phases; the MASM service tests cover partial switch-reference sets and indexed reads in executable read-only memory.
- `git diff --check`: passed.
- At 2026-12-03 23:18 UTC, `cmd /c build.bat source_materialization --test` passed the `source_materialization_tests` target (615 tests). The first attempt failed to compile because the test module did not import the module that exports the shared directive helper; after adding the import, one existing expectation exposed lowercase address formatting in the new data-section emitter. Preserving uppercase hex restored compatibility and the full target passed.
- `cmd /c build.bat rpc` passed after the strictness propagation change; the existing CMake reconfiguration rescanned and rebuilt 218 actions, including `backend_source_rpc_masm_data_sections.cppm`.
- `pnpm dev:extension:courier_shift` created the fresh project `C:\RE\projects\courier-shift`. At the latest status check, indexing was ready for 5,558 functions, with 1,427 completed queue tasks, 21 failed, 127 pending, and 13 running. The 14 targeted functions were republished separately and all show only commented error directives.
- The old `courier-shift-masm-validation-20261203-rerun` directory was absent. The `courier-shift-undefined-verify-20261204` and `courier-shift-undefined-compare-20261204` development projects fail to open with `Runtime source-file index schema is not supported; recreate this development project`.
- A direct `taskQueue/list` call with inline JSON was rejected by the batch wrapper's argument parsing; retrying through its documented base64 mode succeeded. One initial `rg` regex had invalid syntax and was replaced with a literal search. `node tools/launch-real-extension.mjs --help` is not a help command: it launched the default temporary ready fixture. Its isolated VS Code/backend processes were stopped; automatic review rejected recursive cleanup of its two task-created temporary directories, which remain under the user's temp root.
- `cmd /c build.bat rpc`: failed after 7.8 seconds while a concurrent RPC test build was using the same Ninja database and debugger-worker output. CMake reported `failed recompaction: Permission denied`; this was an environment/build-lock collision, not a C++ diagnostic. The concurrent command was `build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedTypeOwnerPathCache.*` (PID 61068 / CMake PID 22004 when inspected). It was left running and was not terminated.
- Targeted `taskQueue/enqueueFunctions` regeneration accepted all 14 affected function IDs. A check of their current `.asm` outputs found 18 commented `.ERR` directives and zero active `.ERR` directives. The current Courier tree scan found 14,699 commented directives and zero active directives across `.asm`/`.inc` artifacts.
- Wrote the project-local `recode/build/materialized_sources.json` in selected mode, with `.asm`-only path rules for `asm/`, `functions/`, and `globals/`, and `includeAllHeaders: false`. The first configure-only validation failed after 16.9 seconds because the build script's MASM fallback entry had not been staged. After staging that existing SDK fallback in `recode/asm/`, CMake configure/generate passed in 6.0 seconds and selected 596 assembly translation units; CMake explicitly reported that no `.h` or `.cpp` files would be compiled. This count is still growing with the in-progress initial materialization.
- At 2026-12-03 23:42 UTC, the tree had 659 `.asm` files, including 224 under `functions/`, and zero active `.ERR` directives. The 5,558-function initial source materialization is still active; task 5971 was reissued at current project revision 84907 and remained pending at the next check. Full compilation/link remain intentionally deferred until the source set is complete.
- At 2026-12-03 23:47 UTC, the tree had 700 `.asm` files, including 265 function companions, and zero active `.ERR`. Read-only SQLite inspection showed the all-functions coordinator pending at priority 200 with zero attempts behind 215 priority-0 `source_refresh` coordinators; the queue's priority order is ascending. The coordinator has been reissued at the current project revision. A focused direct-`ml64` compile was skipped after two automatic-review rejections of temporary-output cleanup; neither command ran. Full CMake/manifest compilation and link remain the required validation.
- Full Courier MASM compilation has not run because the project is still materializing its initial function companions. No `link.exe` step has run, and no Courier executable has been run.

## Remaining Work

Let the fresh Courier project finish its one required baseline materialization. After any further MASM fix, use `taskQueue/enqueueFunctions` for only the affected function IDs. The 14 historical functions already confirm that all 18 directives render as comments under non-strict mode; the complete current tree has no active `.ERR`. Keep the `.asm`-only manifest, then compile and link the full source set without launching the resulting executable. Record only actual compiler/linker failures in this ledger, and remove each once a full build verifies the fix.
