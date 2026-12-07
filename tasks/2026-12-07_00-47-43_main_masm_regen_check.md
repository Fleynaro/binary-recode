# Main Checkout MASM Regeneration and Runtime Validation

## Task Statement

In the main checkout `C:\RE\re`, review recent MASM materialization merge and fix commits. Use the existing saved project `C:\RE\projects\courier-shift-fresh-20261206`; do not create a new project. Regenerate all `.asm` artifacts through RPC, compare the resulting diff with the pre-run project baseline for regressions, compile and link every MASM source selected by `materialized_sources.json`, and launch the generated executable with the original game's assets. Diagnose and fix any regeneration, compile, link, startup, or runtime failures found. Preserve unrelated changes and do not use computer or browser automation.

## Execution Timeline

- 2026-12-07 00:47 UTC: Started in the main checkout; confirmed clean main checkout and identified recent merge/fix commits.
- 2026-12-07 00:52 UTC: Reviewed merges `fa756d9c0` and `11d707a55`, plus commits `609ab11c0`, `564ade119`, `409817b31`, `7f535522b`, and `0f0bb9edc`. The changes cover source-only MASM regeneration, opaque local data/import provenance, complete runtime-function intervals, exact unwind bytes/order, and validated switch-flow reuse with bounded gap probes.
- 2026-12-07 00:52 UTC: Confirmed the saved project descriptor `migration-project-989607835139800` and its selected manifest. Recorded the pre-run Git diff: 5,883 changed paths (5,847 `.asm`, 36 `.inc`; 190,457 additions and 106,616 deletions). About 32.5 GB was free.
- 2026-12-07 00:52-00:59 UTC: First `cmd /c build.bat rpc` failed at Ninja step 363/387. The merge left a stale RPC call referencing removed identifier `source_file.relative_path` and the old `capture_masm_references` call shape.
- 2026-12-07 00:59-01:00 UTC: Corrected the call to pass the available `layout_relative_path`; `cmd /c build.bat rpc` then succeeded in about 30 seconds.
- 2026-12-07 01:02-01:04 UTC: Bumped the MASM companion input fingerprint and added/reran a focused task-queue regression test. `RuntimeTaskQueue.ChangedMasmCompanionFingerprintReplacesCompletedPayload` passed 1/1.
- 2026-12-07 01:05-01:24 UTC: Rebuilt the RPC backend after the task/fingerprint change. The configured Ninja graph rebuilt 432 steps and completed successfully.
- 2026-12-07 01:24 UTC: Opened the existing saved project through the main-checkout RPC backend. The first MASM-only regeneration ended partially; 2,184 child tasks still had schema-2 payloads rejected by the current schema-1 handler.
- 2026-12-07 01:27 UTC: Found another RPC backend from `C:\RE\wt\masm-refactor-main-20261206\re` holding the same project open. It had no active workers when inspected; closed that project's session to eliminate possible cross-version claims. Left its process and files untouched.
- 2026-12-07 01:29 UTC: A repeated regeneration request reused the existing `retry_wait` run (`newRun: false`). Restarted durable task 26455 through `taskQueue/control`.
- 2026-12-07 01:34 UTC: The restarted run completed with `all_masm_artifacts_complete`; all 5,846 MASM companion rows used schema 1 and completed.
- 2026-12-07 01:36 UTC: Diff after regeneration contained only `.asm` and `.inc`: 5,908 changed paths (5,849 `.asm`, 59 `.inc`), +25 paths versus the recorded baseline. Totals were 239,540 additions and 161,294 deletions. `git diff --check` was clean.
- 2026-12-07 01:36-01:46 UTC: Ran `cmd /c build_materialized_sources.bat` in the existing project's `recode/build`. CMake selected 6,317 source artifacts and confirmed the executable target was MASM-only; `.h` and `.cpp` were excluded. Compile and link succeeded, producing `ReCodeMaterializedSources.exe` (3,162,112 bytes).
- 2026-12-07 01:47 UTC: Confirmed the 140 shared distribution files in the asset/data/shader/license and package/readme paths matched the original distribution by SHA-256. Launched the generated executable from the project's `recode/build/bin` directory.
- 2026-12-07 01:51 UTC: The process had remained responsive for over four minutes with title `Courier Shift - Westbridge`. Its log records Direct3D 11 initialization, authored-world/model loading, a new shift, entry into the assigned hatchback, and mission `M01` starting. No crash or startup failure was observed.

## Implementation Details

- Fixed the stale provider call in [backend_source_rpc_masm.cppm](../runtime/rpc/backend_source_rpc_masm.cppm:735) to pass `layout_relative_path`.
- Updated the MASM companion input fingerprint to v7 in [project_session.cppm](../runtime/project/project_session.cppm:2811). This makes a changed payload schema/input create a new task run instead of reusing the persisted obsolete payload under the same logical identity.
- Added focused regression coverage in [task_queue_runtime_tests.cppm](../runtime/tests/task_queue_runtime_tests.cppm:134). The test seeds an old schema-2 payload, enqueues the same identity with a changed fingerprint and schema-1 payload, and checks that the new run stores the new payload.
- The project was not recreated. `taskQueue/regenerateAllSources` ran with `masmOnly: true`; it regenerated function companions and PE-section MASM parts without decompiling functions or publishing `.h`/`.cpp` files.
- Final target diff has 5,849 `.asm` and 59 `.inc` paths, with no `.h` or `.cpp` changes. `pdata.asm` now emits generated code-start/end label references and exact unwind-protected instruction encodings (+58,928/-27,722 lines). Resource output is split into 28 `.rsrc` include parts rather than the six checked-in files `rsrc_part_2.inc` through `rsrc_part_7.inc`. `.rdata` reference declarations and function companions also changed. These correspond to runtime-function-boundary, unwind-encoding, and section-generation work in the reviewed commits.
- The generated executable ran from the existing build directory, whose shared asset files matched the original distribution. The original `C:\RE\mini-gta\dist\CourierShift` files were not modified.
- Main checkout modifications are limited to the RPC call-site correction, task fingerprint/test, and this report. Target-project modifications are generated `.asm`/`.inc` artifacts.

## Problems and Resolutions

- **Stale RPC call after the merge:** The current provider API no longer accepted `source_file.relative_path` or the old argument count. Replaced the stale value with the available owner layout path and rebuilt successfully.
- **Persisted MASM task payloads rejected:** The first regeneration found schema-2 child payloads while the active parser accepts schema 1. Versioned the companion input fingerprint and added a regression test; restarted the durable coordinator after eliminating a second open project session. The successful run replaced all 5,846 payloads with schema 1 and completed without failed companion rows.
- **Competing open RPC session:** A different worktree backend also had the target project open. It had zero active workers when inspected, so it was not established as the cause of the first partial run. Closed that project's session to remove the possibility of concurrent cross-version task claims.
- **Launch-wrapper syntax typo:** The first `Start-Process` verification wrapper had a PowerShell parser error (about 0.1 seconds; no process launched). Corrected the conditional/pipeline syntax and launched successfully.
- No MASM compilation, link, or startup/runtime failures remained in the final run.

## Validation

- `git log -8 --oneline --decorate` and targeted `git show` reviews: reviewed the commits listed in the timeline.
- `cmd /c build.bat rpc`: first run failed after about 7 minutes at step 363/387 on the stale caller; corrected run succeeded in about 30 seconds.
- `cmd /c build.bat runtime --test --gtest_filter=RuntimeTaskQueue.ChangedMasmCompanionFingerprintReplacesCompletedPayload`: passed, 1/1 test, exit 0.
- `cmd /c build.bat rpc`: post-test build succeeded after 432 Ninja steps; approximately 19 minutes.
- Existing-project `project/create` through the main-checkout RPC instance returned `state: open`, `analysisStatus: ready`; no project was created.
- First `taskQueue/regenerateAllSources {"masmOnly":true}` run returned `all_masm_artifacts_partial`, with 2,184 stale child payloads. After closing the other session and restarting task 26455, the run returned `all_masm_artifacts_complete` in about 3 minutes 7 seconds. Read-only SQLite inspection confirmed all 5,846 companion rows were schema 1/completed.
- Target `git diff --numstat`: 5,908 paths, 239,540 additions, 161,294 deletions; 5,849 `.asm`, 59 `.inc`; top-level families `recode/asm` (62 paths) and `recode/functions` (5,846 paths). Baseline was 5,883 paths, 190,457 additions, 106,616 deletions. Largest current changes: `pdata.asm` (+58,928/-27,722), `rsrc_part_6.inc` (+259/-4,657), `rdata_part_15.inc` (+2,141/-2,141). Target `git diff --check` returned 0 with no findings.
- `cmd /c build_materialized_sources.bat` from `C:\RE\projects\courier-shift-fresh-20261206\recode\build`: exit 0; compile and link succeeded; executable size 3,162,112 bytes. CMake reported MASM-only and no `.h`/`.cpp` compilation.
- Asset verification: 140 shared distribution files (including `assets`, `data`, `shaders`, `licenses`, `package-manifest.json`, and `README.md`) matched by SHA-256 between the original distribution and target build directory.
- Runtime: launched `C:\RE\projects\courier-shift-fresh-20261206\recode\build\bin\ReCodeMaterializedSources.exe` with `recode/build/bin` as working directory. After more than four minutes, PID 75240 remained responsive with title `Courier Shift - Westbridge`. `CourierShift.log` recorded renderer/world/model initialization, starting a shift, entering the hatchback, and starting M01.
- Main-checkout `git diff --check` returned 0. Main status contains only the three implementation/test files and this report. No UI/browser automation was used.
- One inspection emitted a very large `pdata.asm` diff; later comparisons used aggregated numstat and bounded samples. An initial incorrect build-output lookup and one PowerShell search/parse command failed before being corrected; neither changed project data.

## Performance and Process Reflection

- Task start was 2026-12-07 00:47:43 UTC; at 01:51:49 UTC, approximately 64 minutes had elapsed. Estimated time: 5 minutes for commit/baseline review; 7 minutes for the failed backend build; 30 seconds for its corrected build; 2 minutes for the focused runtime test; 19 minutes for the final RPC build; about 10 minutes diagnosing/restarting durable RPC work; 3 minutes for successful MASM regeneration; 10 minutes for MASM compile/link; and 4 minutes observing the launched game. Estimates use tool checkpoints; coordinator runtime comes from persisted timestamps.
- Validation was staged: focused runtime test, one complete MASM-only regeneration, aggregated diff plus bounded samples, one manifest build/link, then runtime observation. Full regeneration and full MASM build were not repeated after success.
- A stale worktree RPC session held the same project open. Closing it prevented possible cross-version task claims. Several broad diff commands were unnecessarily noisy; aggregation by Python was more effective. A future run would be faster if RPC ownership were explicit and the initial baseline included a saved per-path/numstat snapshot.
- No parallel agents, source conflicts, worktree edits, or duplicated implementation work occurred.

## Final Outcome

- Completed. Reviewed recent MASM merges/fixes; fixed and tested the RPC task integration; regenerated all function and PE-section MASM artifacts in the existing project; compiled and linked the manifest-selected MASM executable; and launched it with byte-identical original game assets. The game remained responsive for over four minutes and logged successful D3D11/world initialization and mission M01 start. No compilation, linking, startup, or runtime failure was observed during this validation window. The regenerated diff is larger than the recorded baseline, especially in `.pdata` and PE-section partitioning; it builds and reaches the initial mission, but this run did not simulate full gameplay or every game path.
