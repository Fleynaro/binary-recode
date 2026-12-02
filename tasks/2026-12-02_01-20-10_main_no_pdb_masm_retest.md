# Main Checkout No-PDB MASM Retest

## Task Statement

In the main checkout, retest the prepared and fully decompiled `dev:extension:test_analyzers_integration_no_pdb` project after the recent changes. Compile all generated `.asm` files and link them into an `.exe`; do not rerun project migration or decompilation if the saved project is ready. If assembly or linking fails, document the errors in detail in this report. If an executable is produced, rerun the same selective runtime cases as the previous MASM runtime report and document which pass, which fail, and the observed cause. The cases are the four `filler_engine_*` functions, `resource_lookup`, `system_calls`, the three `abort_path_*` functions, `engine_tick`, `invoke_callback`, `snapshot_eight_argument_caller`, `snapshot_damage`, `memset`, and the `Ped` constructor/vtable case.

## Execution Timeline

- 2026-12-02 01:20:10 UTC: Created this report before inspecting the current checkout, project state, or attempting a build.
- 01:21 UTC: Confirmed main checkout HEAD is `d96b7f0a4` (`refactor(masm): unify reference resolution across generated artifacts`). The prepared project contains 343 generated function source entries and 368 generated `.asm` artifacts before staging the SDK fallback entry (343 function companions, 9 section assemblies, and 16 global companions). Its ordinary materialization config is `mode: all`.
- 01:22 UTC: The first MASM-only CMake configure failed in 14.41 s because the prepared project lacked the required staged `recode/asm/recode_materialized_entry.asm`. Copied the SDK template into that generated-project path and retried.
- 01:22 UTC: CMake selected 369 assembly files and explicitly excluded `.h` and `.cpp` files. The full assembly/import-library/link build passed in 7.98 s and produced `ReCodeMaterializedSources.exe` (171,008 bytes). `kernel32.lib` and `user32.lib` were generated from the project `.def` files.
- 01:24 UTC: A temporary argument-dispatch test harness produced the same exit code for every case. A separate `main` diagnostic showed the dispatch read an unexpected byte (`'8'`) when passed case `1`; those initial runtime results were discarded. A grouped replacement harness then hit MASM A2008 syntax errors in the test driver, so it too was discarded.
- 01:25–01:40 UTC: Replaced the dispatcher with independent, argument-free MASM `main` harnesses. All 15 harness variants assembled and linked; each executable was run as a separate process. Fourteen passed and `resource_lookup` returned through the function but failed its resource-result assertion.
- 01:41 UTC: Restored the SDK fallback entry and rebuilt/linked the final executable. Restored the project's original `materialized_sources.json` (`mode: all`). Confirmed the staged entry is byte-identical to the SDK template.

## Implementation Details

No implementation source code was changed. The profile project was already populated and decompiled, so neither the profile nor migration/decompilation was run. Its saved `.function-generation.json` lists 343 function source records, and the generated tree contains all 343 function `.asm` companions.

The build used a temporary selected-source configuration with `.asm` extensions only under `asm/`, `functions/`, `classes/`, `globals/`, and `types/`, as supported by the generated project's [`recode_materialized_sources.cmake`](../sdk/patch/recode_materialized_sources.cmake). Runtime harnesses temporarily replaced `recode/asm/recode_materialized_entry.asm`; after testing, the SDK fallback entry was restored and the standard executable was rebuilt. The ordinary materialization JSON was restored after the final build.

The latest reference materializer now emits `recode_code_ref_ram_14000c000_1400020b0` for the code-pointer target used by `engine_tick`. The data-table slot at original address `0x14000C368` points to that helper; the helper returns the corresponding `.rdata` string address. This is the generated reference representation exercised by the passing `engine_tick` runtime case.

Runtime logs and per-probe build logs are in the generated project's `recode/build/masm-probe-results-20261202/` directory. The final executable is linked with the SDK placeholder entry, not one of the temporary test mains.

## Problems and Resolutions

### Build and link diagnostics

- **Missing staged fallback entry:** CMake stopped during configuration with `The MASM-only manifest build requires the staged recode/asm/recode_materialized_entry.asm fallback.` No generated assembly was compiled in that attempt. Staged the existing SDK template and reran; this is normal read-only build setup.
- **`LNK1104: cannot open file 'user32.lib'` on an incremental harness link:** The initial full link had already succeeded and the generated import library existed. The incremental `cmake --build` was invoked directly from PowerShell without the Visual Studio developer environment, so the Windows SDK `LIB` search paths were missing. Re-running the build through `VsDevCmd.bat` fixed the environment and subsequent harness links passed.
- **Harness-only MASM errors:** A grouped temporary harness hit `A2008: syntax error : mov` and, after revision, `A2008: syntax error : ,`. These errors were in the test-driver entry assembly, not in generated function or data artifacts. The grouped driver was replaced with independent small harnesses; all 15 assembled and linked successfully.
- **Invalid first runtime harness:** The first dispatcher misread the runtime arguments; the diagnostic returned ASCII `56` (`'8'`) when the test was launched with argument `1`. All 15 identical exit-code results from that harness were invalid and discarded. Independent harnesses without argument parsing were used for the reported results.

### Function-level results

| Function/case | Observed issue | General resolution or relevant behavior | Fix status | Retest result |
|---|---|---|---|---|
| `filler_engine_a` | None. | No fix needed. | Pass. | State incremented by `0x11`; exit 0. |
| `filler_engine_b` | None. | No fix needed. | Pass. | State incremented by `0x22`; exit 0. |
| `filler_engine_c` | None. | No fix needed. | Pass. | State incremented by `0x33`; exit 0. |
| `filler_engine_d` | None. | No fix needed. | Pass. | State incremented by `0x44`; exit 0. |
| `resource_lookup` | `LoadStringW` calls return without crashing, but the resulting `engine_state` is zero; the harness exits 1. The imports link and execute. The generated original resource data remains in `rsrc.asm` under a segment aliased to `.rdata`; the PE's `.rsrc` section/resource-directory entry is present, but that is not evidence that the fixture's string-table IDs 101 and 102 are in its resource tree. | Map the original resource-tree bytes and offsets into the PE resource directory so Windows resource APIs can find the recovered string tables. This needs a general PE resource-section/materialization fix. | Not fixed in this task. | Failed semantic assertion, exit 1. |
| `system_calls` | None after import resolution. | IAT imports are resolved as `__imp_*` and execute. | Pass. | `OutputDebugStringA` and `GetTickCount` execute; the global tick count changes; exit 0. |
| `abort_path_one` | None for the fixture's normal selector value. | No fix needed. | Pass. | State increment verified; exit 0. |
| `abort_path_two` | None for the fixture's normal selector value. | No fix needed. | Pass. | State increment verified; exit 0. |
| `abort_path_three` | None for the fixture's normal selector value. | No fix needed. | Pass. | State increment verified; exit 0. |
| `engine_tick` | Previously crashed on a function pointer stored in the Player vtable. | The latest generic code-reference materializer emits a callable helper for the referenced code target; it returns the associated `.rdata` address and the virtual-call path completes. No address-specific runtime patch was used. | Resolved by current materializer changes. | Passed with selector 3 and the generated `engine_banner` pointer; exit 0. |
| `invoke_callback` | None. The callback table points to the generated functions. | No fix needed. | Pass. | Table indices 0–3 returned the expected values; exit 0. |
| `snapshot_eight_argument_caller` | None. | No fix needed. | Pass. | Arguments 1–8 returned 37; exit 0. |
| `snapshot_damage` | None in valid and null paths. | No fix needed. | Pass. | Valid object returned 43; null input returned -1; exit 0. |
| `memset` (`FUN_140005C60`) | None. | No fix needed. | Pass. | Filled eight bytes with `0x5A` and returned the sentinel; exit 0. |
| `Ped` constructor/vtable (`FUN_140001ED0`) | This version resolves the constructor's vtable pointer through the nearest named global plus `0x88`, with an explicit warning comment. | Keep nearest-global-plus-offset as a warned fallback when no exact global start is available. The runtime object must contain the same pointer and initialized field. | Pass for this generated case. | Vtable pointer matched `engine_format + 0x88`; field value 50; exit 0. |

## Validation

- Project artifact inspection: 343 function source entries and 343 function `.asm` companions were present; no decompilation or profile launch was needed.
- Full MASM-only CMake build: selected 369 `.asm` files including the staged fallback, compiled no `.h` or `.cpp`, generated `kernel32.lib` and `user32.lib`, and linked `ReCodeMaterializedSources.exe` successfully.
- Selective runtime checks: all 15 individual harness variants compiled and linked. 14 executions passed; `resource_lookup` returned exit 1 after its nonzero-resource assertion failed. Per-case results and build/run times are in `recode/build/masm-probe-results-20261202/summary.json` in the generated project.
- PE inspection with `dumpbin /headers`: the executable has a resource-directory entry and `.rsrc` section. The generated project's `recode/asm/rsrc.asm` declares the recovered section as `ALIAS(".rdata")`; resource string lookup still fails, which is why the presence of a PE `.rsrc` section alone was not treated as a pass.
- Final fallback-entry build: passed; output exists at the generated project's `recode/build/bin/ReCodeMaterializedSources.exe`.
- Cleanup: the generated project's `materialized_sources.json` is restored to `mode: all`; `recode/asm/recode_materialized_entry.asm` hashes identically to `recode/sdk/patch/recode_materialized_entry.asm`. The external build directory and small temporary helper files remain because cleanup was blocked by tool policy.
- `git diff --check` and a report trailing-whitespace scan: passed. The only checkout change is this report.

## Performance and Process Reflection

Wall-clock time from report creation at 01:20:10 UTC to final checks at approximately 01:43 UTC was about 23 minutes. The first CMake configure took 14.41 s and failed on the absent staged fallback; the corrected complete MASM build took 7.98 s. Each of the 15 per-case harness builds took about 5.1–12.0 s (the first was 12 s; subsequent builds were about 5.1–6.9 s, including Visual Studio environment setup and incremental CMake/Ninja work). Runtime executions took about 0.11–0.19 s. The final fallback build was a single incremental assembly/link pass.

There was one direct incremental link failure because the Windows SDK library search path was absent outside `VsDevCmd.bat`; rerunning through the developer environment resolved it. Two harness-authoring iterations failed with MASM syntax errors, and the initial argument dispatcher was invalid; all were test-harness issues and were replaced before recording runtime results. Cleanup of the external 2.9 MB CMake build tree and small temporary helpers was rejected by the tool policy before execution. The CMake resource-directory inspection was limited to PE headers and generated section text; Ghidra migration was not repeated because the profile data was already generated and the task asked for compile/link/runtime validation. No agents, worktrees, code edits, or repository changes beyond this report were involved. For a faster repeat, use a known-good per-case harness generator and invoke every incremental build through one validated Visual Studio developer command wrapper.

## Final Outcome

The prepared no-PDB project produced a linked MASM-only executable with no generated-source compile or final link errors. Fourteen of the 15 runtime cases passed, including `engine_tick`, whose code-reference path now executes through the latest generalized materializer output. `resource_lookup` remains the only failing runtime case because the recovered resource strings are not discoverable through the executable's resource tree. The temporary test entry and source-selection manifest were restored, and the final `.exe` uses the SDK fallback entry.
