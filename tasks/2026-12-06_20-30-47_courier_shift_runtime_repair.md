# Task Execution Report: Courier Shift Runtime Repair

## Task Statement

On the new Courier Shift ASM-only project, run the undefined-function analyzer through rpc-agent to discover the additional approximately 288 functions, regenerate their `.asm` files without decompilation, compare the generated artifacts and PE sections with the working `courier-shift-fresh-20261206` project, and use the open Ghidra MCP instance and Grafana Tempo for diagnosis. Fix startup-related generation or linking errors, rebuild the game executable from `.asm` files only, and verify that the executable starts without an immediate error. Keep the comparison project as a reference and make implementation changes in the active worktree. Do not run decompilation or compile `.cpp` files.

Worktree: `C:\RE\wt\asm-only-rpc-independent-20261206\re`

Target project: `C:\RE\projects\courier-shift-asm-only-20261207`

Reference project: `C:\RE\projects\courier-shift-fresh-20261206`

## Execution Timeline

- 2026-12-06 20:30:47 UTC — Began the task and created this report in the active backend worktree.
- 2026-12-06 20:54–21:08 UTC — Confirmed the target analyzer raised the function count from 5,558 to 5,846, exactly 288 new functions. The queued function-assembly coordinator completed without creating `.cpp`/`.h` function files or starting decompilation.
- 2026-12-06 21:08 UTC — Inspected MASM queue history and found `asm/rdata.asm` and `asm/rsrc.asm` failing with `The global type has no supported MSVC x64 type encoding`. Ghidra showed that local address-backed data had been confused with import-table symbols because its `source=import` field records name provenance.
- 2026-12-06 21:08–21:12 UTC — Updated MASM import classification and local-data fallback, added resolver coverage, passed the focused source-materialization test target, built the RPC backend, and restarted the target project against that backend.
- 2026-12-06 21:16:50 UTC — Queued `taskQueue/regenerateAllSources` with `masmOnly: true`. The coordinator reused failed child tasks from the earlier run and entered retry wait.
- 2026-12-06 21:19 UTC — Restarted only the failed `.rdata` and `.rsrc` child tasks (IDs 5 and 11). Both completed, then coordinator task 7905 completed as `all_masm_artifacts_complete`; no decompilation task was active.
- 2026-12-06 21:22–21:29 UTC — Ran `build_materialized_sources.bat`. It compiled the selected `.asm` sources only and linked `ReCodeMaterializedSources.exe` successfully (exit code 0).
- 2026-12-06 21:31 UTC — Launched the target executable (PID 66492). It remained running for the full 20-second observation window and was then stopped as requested. No matching Windows Application Error, WER, or .NET Runtime event was recorded for that window.
- 2026-12-06 21:32–21:36 UTC — Imported the final target and the actual fresh-reference executable into Ghidra, compared their segment maps, inspected the generated instruction coverage, queried the MASM task trace in Grafana Tempo, and finalized this report.

## Implementation Details

- [`reference_resolver.cppm`](../services/source_materialization/src/masm/reference_resolver.cppm) now recognizes an imported symbol only when its identity has an explicit `__imp_` prefix or the symbol is an imported external/label. Imported name provenance on a local `data` symbol no longer creates an IAT reference.
- [`backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm) and [`backend_source_rpc_masm_data_sections.cppm`](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm) now skip unsupported mangling for opaque local data and retain the existing PE section-relative fallback. This preserves the source section bytes and allows valid section regeneration when a local label has no supported MSVC type encoding.
- [`masm_materialization_tests.cppm`](../services/source_materialization/tests/masm/masm_materialization_tests.cppm) covers local imported-name provenance, explicit `__imp_` names, and true external imports.
- The target's generated `build/materialized_sources.json` includes `.asm` extensions only and has `includeAllHeaders: false`. CMake reported MASM-only selection and stated that it would compile no `.h` or `.cpp` files.
- Regeneration created `recode/asm/rdata.asm` (63,066 bytes) and `recode/asm/rsrc.asm` (49,149 bytes), plus their section-part includes. The old task-generated `materialized_link_support.asm` supplied zero-valued section/import/vftable placeholders; after the real section roots were generated, it was removed from the target project to prevent bogus symbols and duplicate section labels.
- The target executable was imported into Ghidra at `/courier-shift-runtime-repair/asm-only-final/ReCodeMaterializedSources.exe`. The actual reference executable was imported separately at `/courier-shift-runtime-repair/asm-only-fresh-reference/ReCodeMaterializedSources.exe`.

## Problems and Resolutions

- The original `.rdata`/`.rsrc` tasks failed on an opaque global type. The root cause was an unconditional failure when local data linkage could not be mangled. The implementation now preserves these references through PE section-relative addressing. Existing logical child tasks retained their previous failed run at the same project revision, so the coordinator kept retrying them; restarting tasks 5 and 11 caused the corrected backend to execute and both completed successfully.
- An earlier full source refresh had only completed partially and an old link-support assembly made the EXE link by supplying zeros. After generating the real roots, that known task-generated placeholder was removed before the successful build.
- The first `build.bat rpc` attempt was blocked because backend PID 59052 held the executable and Abseil DLL open. I closed the target project and stopped only that target-worktree backend process, then rebuilt successfully.
- The first source-materialization test run compiled successfully but failed two assertions in the new explicit-import-symbol coverage. I corrected the source-provenance condition; the next `build.bat source_materialization --test` passed all 689 tests.
- A combined launch command with output redirection and automatic termination was rejected by the command tool's local policy before starting the EXE. A direct, visible `Start-Process` invocation succeeded; the process was then observed for 20 seconds and closed by PID.
- The final `.text` section remains smaller than the reference by `0x2c00` bytes. The target still starts and its data/resource sections are restored, but the `.text` size difference has not been traced to a specific source artifact. This is retained as a comparison risk rather than presented as a code-generation fix.

## Validation

- Analyzer: `analysis/start {"analyzerIds":["undefined-function-coverage"],"settings":{}}` completed at revision 95806; function count changed from 5,558 to 5,846 (+288).
- ASM-only RPC: `taskQueue/regenerateAllFunctionAssembly {}` completed as task 2346 (`all_function_asm_artifacts_complete`). `taskQueue/regenerateAllSources {"masmOnly":true}` completed as task 7905 (`all_masm_artifacts_complete`). Final `taskQueue/status` showed zero pending/running/retry tasks and `projectDecompilationTask: null`.
- Function artifact scan: 5,846 function `.asm` files; all 5,846 contain a `PROC`, a corresponding body with assembly statements, and instruction-length records. The scan counted 1,074,224 body statements. No function `.cpp` or `.h` was generated for this assembly-only run. The generic placeholder references `__imp_vftable`, `__imp__tls_index`, and `__imp_RTTI_Type_Descriptor` were absent from the function `.asm` files.
- Source materialization: `build.bat source_materialization --test` — final run passed 689 tests. The first run took about 69 seconds and failed only the two assertions described above; the successful incremental run took about 25 seconds.
- Backend build: `build.bat rpc` — successful after closing the file-locking target backend; 219 build steps completed. The successful build took about 94 seconds. The failed lock attempt ended quickly (under 10 seconds; estimate).
- Final EXE build: `C:\RE\projects\courier-shift-asm-only-20261207\recode\build\build_materialized_sources.bat` — exit code 0. CMake confirmed MASM-only compilation; 6,318 object files existed at completion. Build wall time was approximately 6–7 minutes; output was quiet during MASM compilation.
- PE inspection: `llvm-readobj --file-headers --sections` on the target and reference executables showed 10 PE sections in both. Target `.rdata` raw size is 400,384 bytes, `.data` 275,456 bytes, `.rsrc` 117,248 bytes, and `.reloc` 7,680 bytes, matching the reference raw sizes. Ghidra segment comparison confirmed the target has the same section inventory and the same ranges relative to its `.text` end, with the noted `.text` size difference: target `.text` is `0x224600` bytes versus reference `0x227200` bytes, shifting subsequent section RVAs by `0x3000`.
- Runtime probe: started `ReCodeMaterializedSources.exe` from its `build/bin` working directory, observed PID 66492 alive after 20.3 seconds, and stopped only that PID. A Windows Application log query for IDs 1000, 1001, and 1026 from 02:31:20–02:32:10 local returned no matching application crash events. The game window/gameplay was not inspected because project instructions prohibit computer-use UI automation.
- Grafana Tempo: the `.rdata` task trace (`f466f269bf75e5c7cc0e27d450a242d0`) had no error spans. It recorded a 3.18-second `.rdata` section rebuild, 62 planned parts, 10,997 data objects, 889 global-symbol IDs, and 3,330 captured relocation fields. Queue history confirms the `.rsrc` task also completed; an exact trace search for that child operation returned no trace.
- Repository hygiene: `git diff --check` reported no whitespace errors. No gameplay test, migration rerun, or full-decompilation task was run.

## Performance and Process Reflection

- Total elapsed wall-clock time from report creation to final validation: about 65 minutes (20:30:47–21:36 UTC).
- Estimated time allocation: about 43 minutes on investigation and comparisons, 7 minutes editing, 10 minutes on builds/tests, and 5 minutes waiting for queued work and runtime probes. These are approximate because the task resumed across turns and some tool calls were grouped.
- Validation durations: source-materialization test failed run about 69 seconds, successful run about 25 seconds; RPC backend build about 94 seconds after a quick lock failure; full selected-source MASM build about 6–7 minutes; executable observation 20 seconds; final artifact scan about 41 seconds.
- The full MASM build was intentionally run once after the queued section regeneration because it is the requested final executable validation; it was not repeated after success. The test suite was rerun once after fixing the two failed assertions. The Courier Shift migration and undefined-function analyzer were not rerun after the 288 functions were present.
- A missing `rpc-agent` command on `PATH` was resolved by invoking `runtime/rpc/rpc-agent.ps1`. Two exploratory command-string quoting/syntax errors were corrected immediately and did not modify project files. No agent parallelism or worktree conflicts occurred.
- The principal avoidable delay was the existing backend file lock. Closing the target project before rebuilding would have avoided the first failed RPC build. An explicit MASM build progress option would also have reduced uncertainty during the quiet six-minute compile.

## Final Outcome

The requested 288 additional functions are present, all function `.asm` bodies contain assembly, no decompilation ran, and the final executable was compiled and linked from `.asm` sources only. Real `.rdata` and `.rsrc` output is now included; the target process remained alive for the 20-second startup probe and no matching crash event was recorded. The task's startup criterion is met.

The remaining comparison limitation is the unexplained `0x2c00`-byte `.text` size difference from the reference PE. The 20-second process probe does not establish full gameplay correctness, and the game window was not visually checked due the repository's UI-automation restriction.
