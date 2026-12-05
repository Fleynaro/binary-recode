# CourierShift Fresh-Migration Validation

## Task Statement

Run a clean-from-scratch validation in the main checkout `C:\RE\re` using a new CourierShift project folder, without modifying the previously validated `C:\RE\projects\courier-shift` project. Launch the `dev:extension:courier_shift` development profile against the new folder and wait for migration to complete. Run the `services/analyzers/undefined_function` analyzer and verify that it creates 288 functions. Then run full `decompile all functions`, compile and link every selected MASM `.asm` artifact into `ReCodeMaterializedSources.exe`, copy the original game's assets from `C:\RE\mini-gta\dist\CourierShift` beside the executable, launch the result, and verify runtime stability. Keep build artifacts and the new project in the requested new folder. Maintain this English execution report under `tasks/`.

## Execution Timeline

- 2026-12-05 21:48:28 UTC — Created this report and began checking profile argument support, source archive availability, existing process state, and available disk space.
- 2026-12-05 21:49 UTC — Confirmed the migration archive exists, the chosen destination `C:\RE\projects\courier-shift-fresh-20261206` did not exist, original assets contain 142 files totaling about 0.03 GiB, and `C:` had 27.6 GiB free. `launch-real-extension.mjs` supports `--project-dir-override`, so the checked-in profile script can be used without editing it.
- 2026-12-05 21:50 UTC — The first profile invocation failed after about 20.7 seconds because the prior profile backend held the shared build DLLs. Closed the previous project's in-memory session and stopped only its isolated backend PID; no project files were changed by this step.
- 2026-12-05 21:51 UTC — Re-ran `pnpm run dev:extension:courier_shift -- --project-dir-override "C:\RE\projects\courier-shift-fresh-20261206"`. The backend build passed and launcher reported `Prepared empty migration destination` for the new folder, then started the migration Extension Development Host. The prior `C:\RE\projects\courier-shift` directory was not selected.
- 2026-12-05 21:52 UTC — New RPC project is open and migration-ready as `migration-project-989607835139800`, revision 84195; `workspace/load` reports 5,753 functions before the requested analyzer. Catalog confirms analyzer ID `undefined-function-coverage` for `services/analyzers/undefined_function`. Started it with default settings; analysis task ID 1625 is running.
- 2026-12-05 21:53 UTC — Analyzer task 1625 completed successfully in about 25 seconds at analysis revision 84543. `workspace/load` now reports 6,041 functions, an exact increase of 288.
- 2026-12-05 21:54 UTC — Started full `taskQueue/startDecompileAll {}`; coordinator task 2926 created a new run. Initial eligible native work is 5,846 functions (5,845 in the coordinator's source-refresh progress total); the queue began processing immediately.
- 2026-12-05 21:55 UTC — Decompilation queue snapshot: 2 active workers, 2,976 completed tasks, 18 running, 3,863 native functions still pending, zero failed. The coordinator is in `retry_wait` while child tasks make progress; the pending function count decreased by 1,133 over the first ~45 seconds.
- 2026-12-05 21:57 UTC — Coordinator reached 4,000/5,845; 613 functions were still pending and zero task failures were reported.
- 2026-12-05 21:58 UTC — Coordinator reached 5,845/5,845. Native `pendingFunctions` fell to zero; related source-artifact work remains queued, so the full decompile-all task has not yet reached terminal completion.
- 2026-12-05 21:59 UTC — Queue continues draining publication work (948 pending, 14 active workers, zero failed). Queried Tempo for error spans on the decompile-all operation; none were found.
- 2026-12-05 22:00 UTC — Copied all original game files into the fresh build output directory using `robocopy ... /E /COPY:DAT /DCOPY:DAT /R:1 /W:1 /NFL /NDL /NP`; 142/142 files (32.84 MB), 0 failed. Robocopy exit code 1 indicates files were copied successfully.
- 2026-12-05 22:01 UTC — Decompile-all source publication remains active: 13 workers, 189 pending, 52 running, zero failed; all 5,845 native functions are completed. The asset copy is ready at `recode/build/bin` for the post-build launch.
- 2026-12-05 22:12 UTC — Full decompile-all task 2926/run 6331 completed with `all_internal_functions_and_sources_complete`. Final queue snapshot: 0 active workers, 0 pending/running/retry-wait tasks, 0 failures; 5,846 eligible functions, 0 pending functions, project/index revision 96382. The coordinator reported 5,845/5,845 progress units.
- 2026-12-05 22:13 UTC — Fresh project contains 6,317 `.asm` files and 136 `.inc` files before build. `materialized_sources.json` initially defaulted to mode `all`; the read-only target therefore attempted to compile `.cpp` as well. The build script will stage the standard fallback entry from its SDK template. Disk free space is 6.7 GiB; copied game assets occupy 32.84 MB.
- 2026-12-05 22:14 UTC — First build attempt exposed the manifest-selection issue and was stopped after ~30 seconds. The log contains 10,614 C++ diagnostics (including `C2679` and `C2660`); these do not represent MASM errors. Updated only the new project's manifest to `mode: selected`, `includeAllHeaders: false`, include `.asm` under `asm/`, `functions/`, `globals/`, and `sdk/`, and set `entryPoint` to recovered `?entry@@YAXXZ`. Confirmed that exact entry symbol exists in generated MASM.

## Implementation Details

No repository source changes are planned. The previously validated project is preserved; this task uses a distinct new project directory and its own generated artifacts. The profile's documented `--project-dir-override` option overrides the package script's default destination without modifying profile configuration.

## Problems and Resolutions

None confirmed yet.

## Validation

Migration, the undefined-function analyzer, and full decompile-all passed. The analyzer added exactly 288 functions; full decompile-all completed all 5,845 progress units and the queue drained to zero failures. The first build attempt found an all-sources selection issue and was stopped; the new project's manifest is now explicitly MASM-only. A clean MASM build/link retry, asset staging verification, and runtime verification remain pending.

## Performance and Process Reflection

Task start: 2026-12-05 21:48:28 UTC. Initial project/profile inspection took under two minutes. One profile attempt failed after 20.7 seconds from a loaded DLL; stopping the isolated old backend and retrying required roughly 25 seconds of incremental backend build plus profile startup. Migration completed in under one minute. The undefined-function analyzer took about 25 seconds. Full decompile-all plus dependent publication took about 16.6 minutes and completed without failed tasks. The project has 6.7 GiB free before MASM build; monitor disk during build. Record MASM build, asset staging, and runtime timings as they complete.

## Final Outcome

Pending.
