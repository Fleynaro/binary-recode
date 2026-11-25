# Remove Narrow MASM Address Rewrites and Validate Migration Build

## Task Statement
Remove the special-case absolute-address and `LEA` handling from `runtime/rpc/backend_source_rpc_masm.cppm`. Launch the `dev:extension:migration` profile, fully decompile its project, and compile its generated assembly. Select only `.asm` files from `recode/asm/` and `recode/functions/`; do not compile `.h` or `.cpp` files. Record every observed compilation error in this report.

## Execution Timeline
- 2026-11-25 13:52:41 UTC: Task started. Read the RPC/frontend instructions, confirmed the paired frontend checkout, and checked available space (about 22.4 GiB free on C:).
- 2026-11-25: Removed the absolute-memory-literal scan and synthetic reference resolution from the MASM RPC publication path. `git diff --check` passed; the focused diff removes 252 lines from the requested module.
- 2026-11-25: Ran `pnpm run dev:extension:migration`. Frontend compilation and the real-backend build completed; the backend reached all 316 reported build steps and linked. The migration Extension Development Host launched and imported the bundled `test_analyzers_integration.exe.gzf` fixture.
- 2026-11-25: The first `taskQueue/startDecompileAll` call was rejected while function indexing was in progress (RPC `-32000`, operation `op_f923450987ed465d9ace990a6048f7fc`, trace `83ea0bd7e2b87bb0cc2d8408c07160f7`). After backfill completed, retry created task 612 (operation `op_2cf8a27e89404a169e952a4e68259353`). Its final status was `completed`; 356 functions were indexed, the coordinator reported 355/355 work items, and the queue had zero failures or outstanding work. The project contains 356 function `.asm` companions.
- 2026-11-25: Set the generated project's `build/materialized_sources.json` to `selected`, `includeAllHeaders: false`, and `.asm` include rules for `asm/` and `functions/`. CMake selected 365 assembly files and confirmed it would compile no `.h` or `.cpp` files. The checked-in SDK template [`materialized_sources.json.in`](../sdk/patch/materialized_sources.json.in) was left unchanged.
- 2026-11-25: `build_materialized_sources.bat` failed after 6.1 seconds at `functions/FUN_140001290/FUN_140001290.asm:17` with MASM A2070; MSBuild also reported wrapper error MSB3721. No link step was reached. A separate `ml64` pass over all 365 assembly files confirmed exactly one source-level assembler error.

## Implementation Details
- Removed absolute hexadecimal bracket-operand parsing, its instruction/file bounds and captured target lists, LEA-specific exact-function/body-owner lookup, memory-region candidate expansion, and synthetic rewrites to `__ImageBase`, function symbols/addends, executable image RVAs, or generated data-section anchors. Existing indexed project-reference processing remains unchanged in [`runtime/rpc/backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm).
- Changed only the generated migration project's `build/materialized_sources.json` for the validation run. Its source template and checked-in build rules remain unchanged. The selected paths cover `.asm` under `recode/asm/` and `recode/functions/` only.

## Problems and Resolutions
- `scripts/setup_multi_workspace.bat` found an existing multi-workspace setup and prompted about a workspace/template difference. The interactive response was empty/invalid; the script kept the existing workspace and reported it ready. No setup files were replaced.
- The initial decompile-all admission was rejected because function-index backfill was still running. Waiting for the index and retrying resolved that admission error; the task completed with no queue failures.
- One direct JSON argument to `rpc-agent.bat call` failed PowerShell parsing (`Invalid JSON primitive: decompilation`); a parameterless `taskQueue/list {}` invocation printed usage. Using the documented `call-file` form resolved the quoting issue. Neither command changed project state.
- Complete source-level compile-error list: `recode/functions/FUN_140001290/FUN_140001290.asm:17` contains `LEA RCX, [140013A00h]`; MSVC MASM reports `error A2070: invalid instruction operands`. After the requested absolute-address rewrite removal, this absolute memory operand is not accepted by x64 MASM. MSBuild `MSB3721` is the wrapper reporting that `ml64.exe` exited with code 1, not an additional source-level failure. No special-case rewrite was restored.
- MSBuild emitted warning MSB8029 twice because the disposable migration/build tree is under Windows `%TEMP%`; the warning did not cause the failure. The profile also printed a Vite large-chunk advisory and existing MSVC C4251 warnings; frontend and backend builds still succeeded.
- A recursive cleanup command for the separate diagnostic object directory was rejected by command policy. Its 364 small object files remain in the generated temporary project's build tree; generated sources and validation logs were preserved.

## Validation
- `git diff --check` - passed after the source edit. Target-file diff: 252 deletions, no additions.
- `pnpm run dev:extension:migration` (`C:\RE\re-vscode`) - passed overall. The frontend built, the backend linked `recode-backend.exe`, the host launched, and GZF migration completed. `project/status` reported `analysisStatus: ready`. Elapsed command time was about 171 seconds, estimated from the runner wait chunks.
- RPC `taskQueue/startDecompileAll` - first attempt rejected during backfill; retry accepted task 612. Final `taskQueue/status` reported task status `completed`, 356 indexed eligible functions, 355/355 coordinator work items, and zero failed/pending/running/retry-wait queue entries. There are 356 function `.asm` companions.
- `recode/build/build_materialized_sources.bat` - failed once in 6.1 seconds, exit code 1. CMake configured `ASM_MASM`, selected 365 inputs, and confirmed MASM-only mode. Root diagnostic: `functions/FUN_140001290/FUN_140001290.asm(17): error A2070: invalid instruction operands`. MSB3721 reported the same failing `ml64.exe` invocation. The linker did not run and no `ReCodeMaterializedSources.exe` was produced.
- Direct `ml64` validation over all 365 `.asm` inputs - completed once in 3.4 seconds: 364 assembled successfully and the sole error was the A2070 above. The complete short log is `recode/build/materialized-sources-asm-all-input-validation.log` in the temporary migration project. This pass assembled only `.asm` files under the two requested trees (including the staged fallback entry in `asm/`).
- Build warnings: MSB8029 appeared twice in the generated-source build. No linker diagnostics were observed because compilation did not complete.

## Performance and Process Reflection
- The report was created at task start. Total wall-clock duration was about 12 minutes 39 seconds (13:52:41-14:05:20 UTC).
- `pnpm run dev:extension:migration` ran once and took about 171 seconds. The generated-source CMake/MSBuild command ran once and failed in 6.1 seconds. The direct all-input `ml64` pass ran once and took 3.4 seconds. `git diff --check` passed. No tests were added or run because the requested validation was compilation of generated assembly.
- Migration setup/import and RPC completion took roughly 1-2 minutes. The first bulk-decompile request was sent before backfill completed and had to be retried. The CMake build compiled 27 objects before stopping; the direct pass checked every remaining assembly input without repeating CMake configuration.
- Two RPC CLI invocation attempts had quoting/usage errors and two attempts to clean the generated diagnostic object directory were rejected by command policy; each took under a second. No agents or additional worktrees were used.
- For similar runs, wait for `taskQueue/status.decompilationWork.ready` before starting project-wide decompilation, and use an error-aggregating assembler pass to enumerate all file diagnostics after the first build failure.

## Final Outcome
- Removed the absolute-address/LEA special-case code from `backend_source_rpc_masm.cppm`; launched the migration profile; completed project-wide decompilation; and checked all 365 requested `.asm` files without compiling `.h` or `.cpp` sources.
- There is exactly one source-level compile error: MASM A2070 at `recode/functions/FUN_140001290/FUN_140001290.asm:17` (`LEA RCX, [140013A00h]`). MSB3721 is the build-tool wrapper for the same failure. No linker errors were observed because linking never started.
- The generated `.exe` was not produced. The absolute-address operand is rejected by x64 MASM after the requested rewrite removal. Any further fix needs a general instruction/reference materialization strategy; this task did not add a one-off workaround.
